#include "SynthEngine.h"

namespace tw
{
static float onePole (double seconds, double sr, int n) { return 1.0f - (float) std::exp (-n / (seconds * sr)); }
static float hz (float midiPitch) { return 440.0f * std::pow (2.0f, (midiPitch - 69.0f) / 12.0f); }

void SynthEngine::prepare (double s)
{
    sr = s;
    for (auto& v : voices)
    {
        for (auto& o : v.osc) o.prepare (sr);
        v.sub.prepare (sr); v.noise.prepare (sr); v.filter.prepare (sr);
        for (auto& e : v.env) e.prepare (sr);
        for (auto& l : v.lfo) l.prepare (sr);
        v.active = false;
    }
    heldNotes.reserve (256);
    heldNotes.clear();
    effects.prepare (sr);
    for (int o = 0; o < numOscs; ++o) if (getTable (o) == nullptr) setTable (o, factory::table (0));
    primed = false; lastPitch = -1; resetPending = false;
}

// The audio thread only ever sees raw pointers. A replaced table stays alive until it is neither pending nor in use
// and has been retired for a few seconds, so freeing always happens here on the message side.
void SynthEngine::setTable (int o, WavetablePtr t)
{
    if (t == nullptr) return;
    const std::lock_guard lock (tableMutex);
    const auto now = juce::Time::getMillisecondCounter();
    if (current[(size_t) o] != nullptr) retained.push_back ({ current[(size_t) o], now });
    current[(size_t) o] = t;
    pending[(size_t) o].store (t.get());
    std::erase_if (retained, [&] (const Retained& r)
    {
        for (int i = 0; i < numOscs; ++i) if (inUse[(size_t) i].load() == r.table.get() || pending[(size_t) i].load() == r.table.get()) return false;
        return now - r.retiredAt > 5000;
    });
}
WavetablePtr SynthEngine::getTable (int o) const { const std::lock_guard lock (tableMutex); return current[(size_t) o]; }

OscParams SynthEngine::oscParams (const Voice& vc, int o) const
{
    const auto& v = vc.v; auto g = [&] (int p) { return v[(size_t) oscParam (o, p)]; };
    OscParams p;
    p.table = inUse[(size_t) o].load (std::memory_order_relaxed);
    p.freqHz = std::min (hz (vc.pitch + bend * v[gBend] + 12.0f * g (aOct) + g (aSemi) + 0.01f * g (aFine)), (float) sr * 0.45f);
    p.pos = g (aPos); p.warpMode = (int) g (aWarpMode); p.warp = g (aWarp);
    p.unison = (int) g (aUnison); p.detune = g (aDetune); p.blend = g (aBlend); p.width = g (aWidth);
    p.level = g (aLevel); p.pan = g (aPan); p.phase = g (aPhase); p.phaseRand = g (aRand);
    return p;
}
EnvParams SynthEngine::envParams (const std::array<float, NumParams>& v, int e) const
{
    auto g = [&] (int p) { return v[(size_t) envParam (e, p)]; };
    return { g (e1Attack), g (e1Hold), g (e1Decay), g (e1Sustain), g (e1Release), g (e1Curve) };
}
LfoParams SynthEngine::lfoParams (const std::array<float, NumParams>& v, int l) const
{
    auto g = [&] (int p) { return v[(size_t) lfoParam (l, p)]; };
    LfoParams p { &patch.lfos[(size_t) l], g (l1Rate), (int) g (l1Mode), g (l1Phase), g (l1Rise), g (l1Smooth) };
    if (g (l1Sync) > 0.5f)
    {
        const double beats = divBeats[(int) g (l1Div)];
        p.rateHz = (float) (host.bpm / 60.0 / beats);
        if (host.playing) { const double x = host.ppq / beats; p.songPhase = x - std::floor (x); }
    }
    return p;
}

void SynthEngine::resolve (const std::array<float, NumModSrcs>& src, const std::array<float, numLfos>& rise, std::array<float, NumParams>& out) const
{
    out = base;
    int dsts[Patch::numSlots]; float sums[Patch::numSlots]; int count = 0;
    for (auto& m : patch.mods)
    {
        const int d = m.dst.load (std::memory_order_relaxed), s = m.src.load (std::memory_order_relaxed);
        if (s <= srcNone || s >= NumModSrcs || ! isModulatable (d)) continue;
        float x = src[(size_t) s];
        if (m.bipolar.load (std::memory_order_relaxed)) x = 2.0f * x - (s >= srcLfo1 && s <= srcLfo4 ? rise[(size_t) (s - srcLfo1)] : 1.0f); // a rising LFO grows out of the centre
        x *= m.amount.load (std::memory_order_relaxed);
        if (const int a = m.aux.load (std::memory_order_relaxed); a > srcNone && a < NumModSrcs) x *= src[(size_t) a];
        int i = 0; while (i < count && dsts[i] != d) ++i;
        if (i == count) { dsts[count] = d; sums[count++] = 0.0f; }
        sums[i] += x;
    }
    for (int i = 0; i < count; ++i)
    {
        const int d = dsts[i]; const float n = toNorm (d, base[(size_t) d]) + sums[i];
        const bool pitch = d == aOct || d == aSemi || d == bOct || d == bSemi || d == sOct; // knobs step, modulation glides
        out[(size_t) d] = pitch ? paramDefs[d].min + (paramDefs[d].max - paramDefs[d].min) * std::clamp (n, 0.0f, 1.0f) : fromNorm (d, n);
    }
}

// The glide time is read once, when a note starts. It takes the macros where the knobs stand now, not smoothed, so that a
// note right after a preset change does not slide with the old preset's macros.
float SynthEngine::glideTime (const Voice& v) const
{
    auto src = v.src;
    src[srcModWheel] = wheel; src[srcPressure] = pressure;
    for (int m = 0; m < numMacros; ++m) src[(size_t) (srcMacro1 + m)] = macroNow[(size_t) m];
    std::array<float, NumParams> now;
    resolve (src, v.rise, now);
    return now[gGlide];
}

void SynthEngine::startVoice (Voice& v, int note, float vel, bool retrigger, float from)
{
    v.note = note; v.target = (float) note; v.held = true; v.sustained = false; v.age = ++ageCounter;
    auto startGlide = [&]
    {
        const float glide = glideTime (v);
        v.pitch = glide > 0.001f && from >= 0 ? from : v.target;
        v.glideStep = glide > 0.001f ? std::abs (v.target - v.pitch) / (glide * (float) sr) : 0.0f;
    };
    if (! retrigger) { startGlide(); return; }
    rng = rng * 1664525u + 1013904223u;
    const bool wasActive = v.active;
    v.active = true; v.fade = -1; v.velocity = vel; v.random = (float) (rng >> 8) / 16777216.0f;
    v.src[srcVelocity] = vel; v.src[srcNote] = (float) note / 127.0f; v.src[srcRandom] = v.random;
    v.src[srcModWheel] = wheel; v.src[srcPressure] = pressure;
    for (int m = 0; m < numMacros; ++m) v.src[(size_t) (srcMacro1 + m)] = base[(size_t) (macro1 + m)];
    if (! wasActive) { for (auto& e : v.env) e.reset(); v.filter.reset(); }
    for (int e = 0; e < numEnvs; ++e) { v.env[(size_t) e].noteOn(); v.src[(size_t) (srcEnv1 + e)] = v.env[(size_t) e].value(); }
    resolve (v.src, v.rise, v.v);
    for (int l = 0; l < numLfos; ++l)
    {
        auto p = lfoParams (v.v, l);
        v.lfo[(size_t) l].noteOn (p, p.songPhase >= 0 ? p.songPhase : freePhase[(size_t) l]);
        v.src[(size_t) (srcLfo1 + l)] = v.lfo[(size_t) l].value(); v.rise[(size_t) l] = v.lfo[(size_t) l].riseGain();
    }
    resolve (v.src, v.rise, v.v);
    startGlide(); // needs this note's velocity, random and LFO values, and sets the pitch the oscillators start on
    if (! wasActive) // a retriggered mono voice keeps its phases, so it does not click
    {
        for (int o = 0; o < numOscs; ++o) { v.osc[(size_t) o].noteOn (oscParams (v, o), rng ^ (uint32_t) (o * 7919)); std::fill_n (v.mono[o], chunk, 0.0f); }
        v.sub.noteOn(); v.noise.noteOn (rng);
    }
}

void SynthEngine::stealIfNeeded()
{
    for (;;)
    {
        int sounding = 0; Voice* victim = nullptr;
        for (auto& v : voices)
        {
            if (! v.active || v.fade >= 0) continue;
            ++sounding;
            const bool rel = ! v.held && ! v.sustained;
            const bool best = victim != nullptr && ! victim->held && ! victim->sustained;
            if (victim == nullptr || (rel && ! best) || (rel == best && v.age < victim->age)) victim = &v;
        }
        if (sounding < std::clamp ((int) base[gVoices], 1, 24)) return;
        victim->fade = (int) (0.004 * sr);
    }
}

void SynthEngine::noteOn (int note, float vel)
{
    std::erase (heldNotes, note);
    if (heldNotes.size() < heldNotes.capacity()) heldNotes.push_back (note);
    const float from = lastPitch;
    lastPitch = (float) note;
    if (base[gMono] > 0.5f)
    {
        Voice* cur = nullptr;
        for (auto& v : voices) if (v.active && v.fade < 0 && (cur == nullptr || v.age > cur->age)) cur = &v;
        for (auto& v : voices) if (v.active && v.fade < 0 && &v != cur) v.fade = (int) (0.004 * sr);
        if (cur != nullptr) { startVoice (*cur, note, vel, ! (base[gLegato] > 0.5f && cur->held), cur->pitch); return; }
    }
    else
    {
        for (auto& v : voices) if (v.active && v.fade < 0 && v.note == note) release (v);
        stealIfNeeded();
    }
    Voice* slot = nullptr;
    for (auto& v : voices) if (! v.active) { slot = &v; break; }
    if (slot == nullptr) // every spare voice is still fading: take the one closest to silence
    {
        for (auto& v : voices) if (v.fade >= 0 && (slot == nullptr || v.fade < slot->fade)) slot = &v;
        if (slot == nullptr) return;
        slot->active = false;
    }
    startVoice (*slot, note, vel, true, from);
}

void SynthEngine::release (Voice& v) { v.held = v.sustained = false; for (auto& e : v.env) e.noteOff(); }

void SynthEngine::noteOff (int note)
{
    std::erase (heldNotes, note);
    for (auto& v : voices)
    {
        if (! v.active || v.fade >= 0 || ! v.held || v.note != note) continue;
        if (base[gMono] > 0.5f && ! heldNotes.empty())
        {
            lastPitch = (float) heldNotes.back();
            startVoice (v, heldNotes.back(), v.velocity, base[gLegato] < 0.5f, v.pitch);
        }
        else if (pedal) { v.held = false; v.sustained = true; }
        else release (v);
    }
}

void SynthEngine::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn()) noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff()) noteOff (m.getNoteNumber());
    else if (m.isPitchWheel()) bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
    else if (m.isChannelPressure()) pressure = (float) m.getChannelPressureValue() / 127.0f;
    else if (m.isControllerOfType (1)) wheel = (float) m.getControllerValue() / 127.0f;
    else if (m.isSustainPedalOn()) pedal = true;
    else if (m.isSustainPedalOff()) { pedal = false; for (auto& v : voices) if (v.active && v.sustained) release (v); }
    else if (m.isAllNotesOff()) { heldNotes.clear(); for (auto& v : voices) if (v.active) release (v); }
    else if (m.isAllSoundOff()) { heldNotes.clear(); for (auto& v : voices) if (v.active && v.fade < 0) v.fade = (int) (0.004 * sr); }
}

void SynthEngine::renderVoice (Voice& v, float* L, float* R, int n)
{
    v.src[srcModWheel] = wheel; v.src[srcPressure] = pressure;
    for (int m = 0; m < numMacros; ++m) v.src[(size_t) (srcMacro1 + m)] = base[(size_t) (macro1 + m)];
    resolve (v.src, v.rise, v.v);
    const auto& x = v.v;
    if (v.pitch != v.target)
    {
        const float step = v.glideStep * (float) n;
        v.pitch = step <= 0 ? v.target : v.pitch < v.target ? std::min (v.target, v.pitch + step) : std::max (v.target, v.pitch - step);
    }

    float dryL[chunk] {}, dryR[chunk] {}, wetL[chunk] {}, wetR[chunk] {}, tl[chunk], tr[chunk], amp[chunk];
    const bool filterOn = x[fOn] > 0.5f;
    auto add = [&] (bool toFilter) { auto* dl = toFilter && filterOn ? wetL : dryL; auto* dr = toFilter && filterOn ? wetR : dryR;
                                     for (int i = 0; i < n; ++i) { dl[i] += tl[i]; dr[i] += tr[i]; } };
    // An oscillator that is modulated by the other one renders second. If both are, A hears B one chunk late.
    const bool aNeedsB = (int) x[aWarpMode] >= 7;
    for (int k = 0; k < numOscs; ++k)
    {
        const int o = aNeedsB ? 1 - k : k;
        if (x[(size_t) oscParam (o, aOn)] < 0.5f) { std::fill_n (v.mono[o], chunk, 0.0f); continue; }
        float mono[chunk];
        v.osc[(size_t) o].process (oscParams (v, o), v.mono[1 - o], tl, tr, mono, n);
        std::copy_n (mono, n, v.mono[o]);
        add (x[(size_t) oscParam (o, aFilter)] > 0.5f);
    }
    const float notePitch = v.pitch + bend * x[gBend];
    if (x[sOn] > 0.5f) { v.sub.process ((int) x[sShape], std::min (hz (notePitch + 12.0f * x[sOct]), (float) sr * 0.45f), x[sLevel], x[sPan], tl, tr, n); add (x[sFilter] > 0.5f); }
    if (x[nOn] > 0.5f) { v.noise.process ((int) x[nType], x[nColor], x[nLevel], x[nPan], tl, tr, n); add (x[nFilter] > 0.5f); }
    if (filterOn)
    {
        const float cut = x[fCutoff] * std::pow (2.0f, x[fKey] * (notePitch - 60.0f) / 12.0f);
        v.filter.process ({ (int) x[fType], std::clamp (cut, 20.0f, std::min (20000.0f, (float) sr * 0.45f)), x[fReso], x[fDrive], x[fMix] }, wetL, wetR, n);
    }

    v.env[0].process (envParams (x, 0), amp, n);
    v.src[srcEnv1] = amp[n - 1];
    for (int e = 1; e < numEnvs; ++e) v.src[(size_t) (srcEnv1 + e)] = v.env[(size_t) e].process (envParams (x, e), nullptr, n);
    for (int l = 0; l < numLfos; ++l) { v.src[(size_t) (srcLfo1 + l)] = v.lfo[(size_t) l].process (lfoParams (x, l), n); v.rise[(size_t) l] = v.lfo[(size_t) l].riseGain(); }

    const float vel = 1.0f - x[gVelo] * (1.0f - v.velocity * v.velocity), fadeLen = (float) (0.004 * sr);
    for (int i = 0; i < n; ++i)
    {
        float g = amp[i] * vel * 0.35f;
        if (v.fade >= 0) { g *= (float) v.fade / fadeLen; if (v.fade > 0) --v.fade; }
        L[i] += g * (dryL[i] + wetL[i]); R[i] += g * (dryR[i] + wetR[i]);
    }
    if (v.fade == 0 || ! v.env[0].isActive()) { v.active = false; v.fade = -1; v.note = -1; v.held = v.sustained = false; }
}

void SynthEngine::renderChunk (float* L, float* R, int n)
{
    std::fill_n (L, n, 0.0f); std::fill_n (R, n, 0.0f);
    Voice* newest = nullptr;
    for (auto& v : voices) if (v.active && (newest == nullptr || v.age > newest->age)) newest = &v;
    for (auto& v : voices) if (v.active) renderVoice (v, L, R, n);
    for (int l = 0; l < numLfos; ++l)
    {
        const double x = freePhase[(size_t) l] + lfoParams (base, l).rateHz * n / sr;
        freePhase[(size_t) l] = x - std::floor (x);
    }
    // Effects and master are shared by all voices, so they follow the newest voice's modulation.
    if (newest != nullptr) { lastSrc = newest->src; lastRise = newest->rise; }
    lastSrc[srcModWheel] = wheel; lastSrc[srcPressure] = pressure;
    for (int m = 0; m < numMacros; ++m) lastSrc[(size_t) (srcMacro1 + m)] = base[(size_t) (macro1 + m)];
    resolve (lastSrc, lastRise, globals);
    effects.process (globals.data(), patch.fxOrder.get(), host.bpm, L, R, n);
    const float target = globals[gMaster] * globals[gMaster] * 2.0f, step = (target - masterGain) / (float) n;
    // Safety ceiling: untouched below 0.9, rounded off so nothing ever leaves above full scale.
    auto limit = [] (float x) { const float a = std::abs (x); return a <= 0.9f ? x : std::copysign (0.9f + 0.1f * std::tanh ((a - 0.9f) * 10.0f), x); };
    for (int i = 0; i < n; ++i) { masterGain += step; L[i] = limit (L[i] * masterGain); R[i] = limit (R[i] * masterGain); }
    if (newest != nullptr) for (int l = 0; l < numLfos; ++l) lfoPhases[(size_t) l].store (newest->lfo[(size_t) l].phaseNow(), std::memory_order_relaxed);
}

void SynthEngine::process (const float* target, const HostInfo& h, const juce::MidiBuffer& midi, float* L, float* R, int n)
{
    host = h;
    for (int o = 0; o < numOscs; ++o) inUse[(size_t) o].store (pending[(size_t) o].load());
    if (resetPending.exchange (false)) { for (auto& v : voices) v.active = false; heldNotes.clear(); effects.reset(); pedal = primed = false; lastPitch = -1; }

    auto it = midi.begin();
    int pos = 0;
    while (pos < n)
    {
        // Continuous controls glide over a few milliseconds; switches and choices jump. So does the glide time, which is only
        // read when a note starts: a note right after a preset change must not slide with the old preset's glide.
        const int limit = std::min (chunk, n - pos);
        const float k = primed ? onePole (0.005, sr, limit) : 1.0f;
        for (int p = 0; p < NumParams; ++p)
            base[(size_t) p] = paramDefs[p].kind == Kind::Float && p != gGlide ? base[(size_t) p] + k * (target[p] - base[(size_t) p]) : target[p];
        for (int m = 0; m < numMacros; ++m) macroNow[(size_t) m] = target[macro1 + m];
        if (! primed) masterGain = base[gMaster] * base[gMaster] * 2.0f;
        primed = true;

        while (it != midi.end() && (*it).samplePosition <= pos) { handleMidi ((*it).getMessage()); ++it; }
        int len = limit;
        if (it != midi.end()) len = std::min (len, std::max (1, (*it).samplePosition - pos));
        renderChunk (L + pos, R + pos, len);
        if (host.playing) host.ppq += len / sr * host.bpm / 60.0;
        pos += len;
    }
    while (it != midi.end()) { handleMidi ((*it).getMessage()); ++it; }

    int count = 0; for (auto& v : voices) count += v.active ? 1 : 0;
    activeVoices = count;
    for (int s = 0; s < NumModSrcs; ++s) srcMeters[(size_t) s].store (lastSrc[(size_t) s], std::memory_order_relaxed);
    for (int p = 0; p < NumParams; ++p) liveValues[(size_t) p].store (globals[(size_t) p], std::memory_order_relaxed);
    float pl = 0, pr = 0;
    for (int i = 0; i < n; ++i) { pl = std::max (pl, std::abs (L[i])); pr = std::max (pr, std::abs (R[i])); }
    peakL = std::max (pl, peakL.load() * 0.9f); peakR = std::max (pr, peakR.load() * 0.9f);
}
}
