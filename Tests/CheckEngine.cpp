// Voices, MIDI, modulation and presets. Set TW_PRESET_REPORT=1 to print one measured line per preset.
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include "Checks.h"
#include <complex>
#include <tuple>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include <set>
#include <string>
#include <thread>
#include "Presets.h"
#include "PresetTraits.h"
#include "SynthEngine.h"

// ---- counts allocations made by this thread while armed ----
static thread_local bool countAllocs = false;
static thread_local int allocs = 0;
void* operator new (std::size_t n) { if (countAllocs) ++allocs; if (void* p = std::malloc (n == 0 ? 1 : n)) return p; throw std::bad_alloc(); }
void* operator new[] (std::size_t n) { return ::operator new (n); }
void operator delete (void* p) noexcept { if (countAllocs && p != nullptr) ++allocs; std::free (p); }
void operator delete[] (void* p) noexcept { ::operator delete (p); }
void operator delete (void* p, std::size_t) noexcept { ::operator delete (p); }
void operator delete[] (void* p, std::size_t) noexcept { ::operator delete (p); }

namespace
{
using namespace tw;
constexpr double sr = 48000;
int at (double seconds) { return (int) (seconds * sr); }

struct Rig
{
    Patch patch; SynthEngine engine { patch };
    std::array<float, NumParams> v {};
    juce::MidiBuffer midi; std::vector<float> l, r;
    HostInfo host;

    Rig() { for (int p = 0; p < NumParams; ++p) v[(size_t) p] = paramDefs[p].def; }
    void load (const Preset& pr) // same steps as the processor
    {
        for (int p = 0; p < NumParams; ++p) v[(size_t) p] = paramDefs[p].def;
        for (auto& [p, x] : pr.values) v[(size_t) p] = x;
        patch.reset();
        for (auto& m : pr.mods) if (const int i = patch.connect (m.src, m.dst, m.amount, m.bipolar); i >= 0) patch.mods[(size_t) i].aux = m.aux;
        for (auto& f : pr.lfos) patch.lfos[(size_t) f.lfo].setPoints (f.points);
        if (pr.fxOrder.size() == NumFx) { FxOrder::Order o; std::copy (pr.fxOrder.begin(), pr.fxOrder.end(), o.begin()); patch.fxOrder.set (o); }
        for (int o = 0; o < numOscs; ++o) engine.setTable (o, factory::table ((int) v[(size_t) oscParam (o, aTable)]));
    }
    void on (int note, double t, float vel = 0.8f) { midi.addEvent (juce::MidiMessage::noteOn (1, note, vel), at (t)); }
    void off (int note, double t) { midi.addEvent (juce::MidiMessage::noteOff (1, note), at (t)); }
    void cc (int c, int x, double t) { midi.addEvent (juce::MidiMessage::controllerEvent (1, c, x), at (t)); }
    void render (double seconds, int block = 256)
    {
        engine.prepare (sr);
        const int n = at (seconds);
        l.assign ((size_t) n, 0); r.assign ((size_t) n, 0);
        host.ppq = 0;
        for (int pos = 0; pos < n; pos += block)
        {
            const int len = std::min (block, n - pos);
            juce::MidiBuffer part; part.addEvents (midi, pos, len, -pos);
            engine.process (v.data(), host, part, l.data() + pos, r.data() + pos, len);
        }
    }
    double rms (double from, double to) const
    {
        double s = 0; const int a = at (from), b = std::min (at (to), (int) l.size());
        for (int i = a; i < b; ++i) s += 0.5 * ((double) l[(size_t) i] * l[(size_t) i] + (double) r[(size_t) i] * r[(size_t) i]);
        return b > a ? std::sqrt (s / (b - a)) : 0;
    }
    double pitch (double from, double to) const // upward zero crossings, interpolated; for near-sine signals
    {
        double first = -1, last = -1; int count = 0;
        for (int i = at (from) + 1; i < std::min (at (to), (int) l.size()); ++i)
        {
            const float a = l[(size_t) i - 1], b = l[(size_t) i];
            if (a <= 0 && b > 0) { const double x = i - b / (double) (b - a); if (first < 0) first = x; else ++count; last = x; }
        }
        return count > 0 ? count * sr / (last - first) : 0;
    }
    float maxStep (double from, double to) const
    {
        float m = 0; for (int i = at (from) + 1; i < std::min (at (to), (int) l.size()); ++i) m = std::max (m, std::abs (l[(size_t) i] - l[(size_t) i - 1]));
        return m;
    }
};
std::unique_ptr<Rig> sine() // one plain oscillator, no drift, no velocity effect
{
    auto g = std::make_unique<Rig>();
    g->v[aTable] = (float) tSineSaw; g->v[aRand] = 0; g->v[gVelo] = 0; g->v[e1Attack] = 0.01f; g->v[e1Sustain] = 1; g->v[e1Release] = 0.05f;
    g->engine.setTable (0, factory::table (tSineSaw));
    return g;
}
bool near (double a, double b, double rel) { return std::abs (a - b) <= rel * std::abs (b); }
double hzOf (double note) { return 440 * std::pow (2.0, (note - 69) / 12); }

void voicesAndMidi()
{
    {
        auto g = sine(); g->v[gVoices] = 4;
        for (int i = 0; i < 10; ++i) g->on (40 + 5 * i, 0.1 * i);
        g->render (1.3);
        check (g->engine.activeVoices == 4, "ten held notes with a limit of 4 leave 4 voices");
    }
    {
        auto g = sine(); g->v[gVoices] = 2;
        g->on (45, 0); g->on (52, 0); g->on (57, 0.5); g->render (0.8);
        check (g->maxStep (0.499, 0.53) < 1.6f * g->maxStep (0.3, 0.49), "stealing a voice does not click");
    }
    {
        auto g = sine(); g->v[gMono] = 1;
        g->on (57, 0); g->on (64, 0.4); g->off (64, 0.8); g->off (57, 1.2); g->render (1.6);
        check (near (g->pitch (0.2, 0.38), hzOf (57), 0.004) && near (g->pitch (0.5, 0.78), hzOf (64), 0.004), "mono: the last note wins");
        check (near (g->pitch (0.9, 1.18), hzOf (57), 0.004), "mono: letting go returns to the held note");
        check (g->engine.activeVoices == 0 && g->rms (1.4, 1.6) < 1e-4, "mono: silence after the last note");
    }
    for (int legato = 0; legato < 2; ++legato)
    {
        auto g = sine(); g->v[gMono] = 1; g->v[gLegato] = (float) legato; g->v[e1Decay] = 0.15f; g->v[e1Sustain] = 0.1f;
        g->on (57, 0); g->on (60, 0.8); g->render (1.2);
        double peak = 0; for (double t = 0.8; t < 0.95; t += 0.01) peak = std::max (peak, g->rms (t, t + 0.01));
        const double ratio = peak / g->rms (0.6, 0.79);
        check (legato ? ratio < 1.6 : ratio > 3, legato ? "legato: an overlapping note keeps the envelope" : "mono without legato restarts the envelope");
    }
    {
        auto g = sine(); g->v[gMono] = 1; g->v[gLegato] = 1; g->v[gGlide] = 0.4f;
        g->on (57, 0); g->on (69, 0.5); g->render (1.4);
        check (near (g->pitch (0.68, 0.72), hzOf (63), 0.03) && near (g->pitch (1.0, 1.3), hzOf (69), 0.004), "glide: half way at half time, then exactly on the note");
    }
    {
        auto g = sine(); g->on (57, 0); g->cc (64, 127, 0.1); g->off (57, 0.2); g->cc (64, 0, 0.8); g->render (1.2);
        check (near (g->rms (0.5, 0.78), g->rms (0.05, 0.19), 0.1) && g->rms (1.0, 1.2) < 1e-4, "the sustain pedal holds and releases a note");
    }
    {
        auto g = sine(); g->on (57, 0); g->midi.addEvent (juce::MidiMessage::pitchWheel (1, 16383), at (0.3)); g->midi.addEvent (juce::MidiMessage::pitchWheel (1, 0), at (0.6)); g->render (0.9);
        check (near (g->pitch (0.35, 0.58), hzOf (59), 0.004) && near (g->pitch (0.65, 0.88), hzOf (55), 0.004), "pitch bend reaches two semitones each way");
    }
    {
        bool silent = true;
        for (int mono = 0; mono < 2; ++mono)
        {
            auto g = sine(); g->v[gMono] = (float) mono; g->v[gVoices] = 5;
            juce::Random rnd (42 + mono);
            for (int i = 0; i < 400; ++i)
            {
                const double t = 0.005 * i; const int n = 48 + rnd.nextInt (12);
                if (rnd.nextInt (8) == 0) g->cc (64, rnd.nextBool() ? 127 : 0, t); else if (rnd.nextBool()) g->on (n, t); else g->off (n, t);
            }
            for (int n = 48; n < 60; ++n) g->off (n, 2.05);
            g->cc (64, 0, 2.1); g->render (2.6);
            silent = silent && g->engine.activeVoices == 0 && g->rms (2.4, 2.6) < 1e-5;
        }
        check (silent, "400 random notes and pedal moves leave nothing hanging");
    }
}

void modulation()
{
    auto live = [] (Rig& g, int p) { return g.engine.liveValues[(size_t) p].load(); };
    {
        auto g = sine(); g->v[macro1] = 0.5f; g->patch.connect (srcMacro1, aPos, 0.6f, false); g->on (60, 0); g->render (0.3);
        check (near (live (*g, aPos), 0.3, 0.01), "a macro at half adds half its amount");
        g->patch.mods[0].bipolar = true; g->v[aPos] = 0.5f; g->v[macro1] = 0; g->render (0.3);
        check (std::abs (live (*g, aPos)) < 0.01f, "bipolar: a source at zero subtracts the full amount");
        g->patch.mods[0].bipolar = false; g->v[macro1] = 1; g->v[aPos] = 0; g->patch.mods[0].aux = srcMacro2; g->v[macro2] = 0.25f; g->render (0.3);
        check (near (live (*g, aPos), 0.15, 0.01), "the second source scales the amount");
        g->v[macro2] = 0; g->render (0.3);
        check (std::abs (live (*g, aPos)) < 0.001f, "a second source at zero switches the routing off");
    }
    {
        auto g = sine(); g->v[fCutoff] = 200; g->patch.connect (srcMacro1, fCutoff, 1.0f / 3, false); g->v[macro1] = 1; g->on (60, 0); g->render (0.3);
        check (near (live (*g, fCutoff), 2000, 0.02), "cutoff modulation moves in octaves");
    }
    {
        auto g = sine(); g->patch.connect (srcVelocity, aLevel, -0.75f, false); g->on (60, 0, 1.0f); g->render (0.3);
        check (g->rms (0.1, 0.3) < 1e-4, "velocity can pull a level to zero");
    }
    // Glide is read when a note starts. An octave slide of 0.4 s is half way after 0.2 s and has landed after 0.4 s.
    auto slides = [] (Rig& g, double from) { return near (g.pitch (from + 0.18, from + 0.22), hzOf (63), 0.03) && near (g.pitch (from + 0.5, from + 0.8), hzOf (69), 0.004); };
    auto jumps = [] (Rig& g, double from) { return near (g.pitch (from + 0.02, from + 0.06), hzOf (69), 0.01); };
    const float amount = toNorm (gGlide, 0.4f);
    for (int legato = 0; legato < 2; ++legato)
    {
        auto g = sine(); g->v[gMono] = 1; g->v[gLegato] = (float) legato; g->patch.connect (srcMacro1, gGlide, amount, false);
        g->on (57, 0); g->on (69, 0.5); g->v[macro1] = 1; g->render (1.4);
        const bool up = slides (*g, 0.5);
        g->v[macro1] = 0; g->render (1.4);
        check (up && jumps (*g, 0.5), legato ? "a macro sets the glide of a legato note" : "a macro sets the glide of a restarted note");
    }
    {
        auto g = sine(); g->patch.connect (srcMacro1, gGlide, amount, false); g->v[macro1] = 1;
        g->on (57, 0); g->off (57, 0.3); g->on (69, 0.5); g->render (1.4);
        check (slides (*g, 0.5), "a macro sets the glide of a polyphonic note");
    }
    {
        auto g = sine(); g->v[gMono] = 1; g->patch.connect (srcVelocity, gGlide, amount, false);
        g->on (57, 0, 1.0f); g->on (69, 0.5, 1.0f); g->render (1.4); const bool hard = slides (*g, 0.5);
        g->midi.clear(); g->on (57, 0, 1.0f); g->on (69, 0.5, 0.01f); g->render (1.4);
        check (hard && jumps (*g, 0.5), "glide follows the velocity of the note that starts, not the one before");
    }
    {
        auto g = sine(); g->v[gMono] = 1; g->v[gGlide] = 0.4f; g->patch.connect (srcMacro1, gGlide, -1, false); g->v[macro1] = 1;
        g->on (57, 0); g->on (69, 0.5); g->render (1.4);
        check (jumps (*g, 0.5), "a macro can take the glide away");
    }
    {
        // The macro knob drops in the same block as the note: the note must not slide with the old, still smoothed value.
        auto g = sine(); g->v[gMono] = 1; g->patch.connect (srcMacro1, gGlide, amount, false); g->v[macro1] = 1; g->on (57, 0); g->render (0.5);
        g->v[macro1] = 0; juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 69, 0.8f), 0);
        g->l.assign ((size_t) at (0.2), 0); g->r = g->l; g->engine.process (g->v.data(), g->host, m, g->l.data(), g->r.data(), at (0.2));
        check (jumps (*g, 0), "a note right after a macro change uses the new glide");
    }
}

void robustness()
{
    {
        const auto& pr = factoryPresets()[2];
        double worst = 0;
        std::vector<double> ref;
        for (int block : { 256, 1, 7, 33, 2048 })
        {
            auto g = std::make_unique<Rig>(); g->load (pr);
            g->v[aRand] = g->v[bRand] = 0; g->v[nOn] = 0;
            for (int n : { 48, 55, 64 }) { g->on (n, 0.01); g->off (n, 0.5); }
            g->render (0.8, block);
            for (int i = 0; i < 16; ++i)
            {
                const double x = 20 * std::log10 (g->rms (0.05 * i, 0.05 * i + 0.05) + 1e-3);
                if (block == 256) ref.push_back (x); else worst = std::max (worst, std::abs (x - ref[(size_t) i]));
            }
        }
        std::printf ("      largest level difference between block sizes 1 to 2048: %.2f dB\n", worst);
        check (worst < 1.0, "block size does not change the sound");
    }
    {
        std::atomic<int> bad { 0 }, next { 0 }; std::atomic<float> loudest { 0 };
        std::vector<std::thread> pool;
        for (int t = 0; t < 6; ++t) pool.emplace_back ([&]
        {
            juce::ScopedNoDenormals noDenormals;
            for (int i; (i = next++) < 180;)
            {
                juce::Random rnd (1000 + i);
                auto g = std::make_unique<Rig>();
                auto randomise = [&] { for (int p = 0; p < NumParams; ++p) { const float n = rnd.nextInt (5) == 0 ? (float) rnd.nextInt (2) : rnd.nextFloat(); g->v[(size_t) p] = fromNorm (p, n); } };
                randomise();
                for (int o = 0; o < numOscs; ++o) g->engine.setTable (o, factory::table (rnd.nextInt (NumTables)));
                for (int m = 0; m < 24; ++m) { int d; do d = rnd.nextInt (NumParams); while (! isModulatable (d)); const int k = g->patch.connect (1 + rnd.nextInt (NumModSrcs - 1), d, rnd.nextFloat() * 2 - 1, rnd.nextBool()); if (k >= 0) g->patch.mods[(size_t) k].aux = rnd.nextInt (NumModSrcs); }
                g->engine.prepare (sr);
                std::vector<float> l (512), r (512);
                bool ok = true; float peak = 0;
                for (int b = 0; b < 30 && ok; ++b)
                {
                    if (b % 6 == 5) randomise();
                    juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 12 + rnd.nextInt (108), rnd.nextFloat()), rnd.nextInt (512));
                    if (rnd.nextBool()) m.addEvent (juce::MidiMessage::pitchWheel (1, rnd.nextInt (16384)), rnd.nextInt (512));
                    g->engine.process (g->v.data(), g->host, m, l.data(), r.data(), 512);
                    for (size_t s = 0; s < 512; ++s) { ok = ok && std::isfinite (l[s]) && std::isfinite (r[s]); peak = std::max ({ peak, std::abs (l[s]), std::abs (r[s]) }); }
                }
                if (! ok || peak > 1000) { ++bad; std::printf ("      random patch %d: %s\n", i, ok ? "far too loud" : "not finite"); }
                float seen = loudest.load(); while (peak > seen && ! loudest.compare_exchange_weak (seen, peak)) {}
            }
        });
        for (auto& t : pool) t.join();
        std::printf ("      loudest sample in 180 random patches: %.1f\n", loudest.load());
        check (bad == 0, "180 random patches stay finite and bounded");
    }
    {
        int total = 0;
        for (int i : { 1, 25, 45, 60, 75, 90, 95 })
        {
            auto g = std::make_unique<Rig>(); g->load (factoryPresets()[(size_t) i]); g->engine.prepare (sr);
            for (int f : fxOnParam) g->v[(size_t) f] = 1;
            std::vector<float> l (512), r (512);
            for (int b = 0; b < 40; ++b)
            {
                juce::MidiBuffer m; m.addEvent (b % 3 == 2 ? juce::MidiMessage::noteOff (1, 40 + b % 24) : juce::MidiMessage::noteOn (1, 40 + b % 24, 0.7f), 5);
                allocs = 0; countAllocs = true;
                g->engine.process (g->v.data(), g->host, m, l.data(), r.data(), 512);
                countAllocs = false; total += allocs;
            }
        }
        check (total == 0, "process() never allocates or frees");
    }
}

// ---- presets ----
enum Trait { traitBuzzy = 1, traitBright = 2, traitDark = 4, traitSoft = 8, traitPlucky = 16, traitWide = 32, traitMoving = 64 }; // the browser's filters, same order as in Pages.cpp
struct Stats { double buzz = 0, high = 0, top = 0, attack = 0, drop = 0, motion = 0; int traits = 0; double lufs = -100, peak = -100, low = 0, mono = 0, side = 0, tail = 0; double macro[4] {}; bool finite = true; };
double dB (double x) { return 20 * std::log10 (std::max (x, 1e-9)); }

struct Biquad
{
    double b0, b1, b2, a1, a2, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    double operator() (double x) { const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; }
};
Biquad kShelf() { return { 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585 }; } // ITU-R BS.1770, 48 kHz
Biquad kHigh()  { return { 1, -2, 1, -1.99004745483398, 0.99007225036621 }; }
Biquad low120() { const double w = 2 * M_PI * 120 / sr, a = std::sin (w) / std::sqrt (2.0), c = std::cos (w), n = 1 + a; return { (1 - c) / 2 / n, (1 - c) / n, (1 - c) / 2 / n, -2 * c / n, (1 - a) / n }; }

double loudest (const Rig& g, double window) // K-weighted
{
    std::vector<double> e (g.l.size());
    for (auto* ch : { &g.l, &g.r }) { auto s = kShelf(); auto h = kHigh(); for (size_t i = 0; i < e.size(); ++i) { const double x = h (s ((*ch)[i])); e[i] += x * x; } }
    double best = 0, sum = 0; const size_t w = (size_t) at (window);
    for (size_t i = 0; i < e.size(); ++i) { sum += e[i]; if (i >= w) sum -= e[i - w]; best = std::max (best, sum / (double) w); }
    return -0.691 + 10 * std::log10 (best + 1e-12);
}
// How different two renders sound: per 50 ms and per band, level change in dB, averaged where either one is audible.
double difference (const Rig& a, const Rig& b)
{
    double total = 0; int count = 0; const size_t hop = (size_t) at (0.05);
    std::vector<std::vector<double>> ea, eb;
    auto bands = [hop] (const Rig& g)
    {
        std::vector<std::vector<double>> out;
        for (int ch = 0; ch < 2; ++ch) // mid and side
        {
            double lp[6] {}; std::vector<double> e (7);
            for (size_t i = 0; i < g.l.size(); ++i)
            {
                double x = ch == 0 ? 0.5 * (g.l[i] + g.r[i]) : 0.5 * (g.l[i] - g.r[i]), prev = 0;
                for (int k = 0; k < 6; ++k) { lp[k] += (1 - std::exp (-2 * M_PI * 90 * std::pow (3.0, k) / sr)) * (x - lp[k]); e[(size_t) k] += (lp[k] - prev) * (lp[k] - prev); prev = lp[k]; }
                e[6] += (x - prev) * (x - prev);
                if (i % hop == hop - 1) { out.push_back (e); std::fill (e.begin(), e.end(), 0.0); }
            }
        }
        return out;
    };
    ea = bands (a); eb = bands (b);
    double top = 0; for (auto* e : { &ea, &eb }) for (auto& f : *e) for (double x : f) top = std::max (top, x);
    const double floor = top * 1e-4;
    for (size_t f = 0; f < ea.size(); ++f) for (size_t k = 0; k < 7; ++k) if (std::max (ea[f][k], eb[f][k]) > floor) { total += std::abs (10 * std::log10 ((ea[f][k] + floor) / (eb[f][k] + floor))); ++count; }
    return count > 0 ? total / count : 0;
}

bool is (const Preset& p, const char* category) { return std::strcmp (p.category, category) == 0; }
bool isStab (const Preset& p) { return std::strstr (p.name, "Stab") != nullptr; }
bool isSlow (const Preset& p) { return is (p, "Pad") || is (p, "Ambient") || is (p, "Atmosphere") || is (p, "Riser & FX"); }
bool isBass (const Preset& p) { return is (p, "Bass") || is (p, "Heavy Bass") || is (p, "Garage Bass") || is (p, "Hyper Bass") || is (p, "808") || (is (p, "Drum & Bass") && ! isStab (p)); }
std::vector<int> notesFor (const Preset& p, const std::array<float, NumParams>& v)
{
    if (isBass (p)) return { 29 };                       // F1, 43.7 Hz
    if (is (p, "Drums & Hits")) return { 36 };
    if (v[gMono] > 0.5f) { for (auto* c : { "Lead", "Future Bass", "Supersaw", "Voices", "Hyperpop", "Chiptune" }) if (is (p, c)) return { 72 }; return { is (p, "Drum & Bass") || is (p, "Riser & FX") ? 36 : 60 }; }
    if (is (p, "Lead")) return { 72 };
    for (auto* c : { "Pluck & Keys", "Bells & Mallets", "Strings & Plucks", "Keys & Organs", "Sequence", "Chiptune" }) if (is (p, c)) return { 60, 67 };
    return { 53, 60, 64, 69 };                           // an open Fmaj7
}
bool isShort (const Preset& p) // plucks that are gone within half a second are judged by their loudest 100 ms
{
    float sustain = paramDefs[e1Sustain].def, decay = paramDefs[e1Decay].def;
    for (auto& [id, x] : p.values) { if (id == e1Sustain) sustain = x; if (id == e1Decay) decay = x; }
    return sustain == 0 && decay < 0.5f;
}
double holdFor (const Preset& p) { return is (p, "Riser & FX") ? 8 : isSlow (p) || is (p, "Sequence") ? 4 : 2; }

// Character, taken from the held part of a sound: where its energy lies, how it starts, whether it fades, how much it moves.
void character (Stats& s, const Rig& g, double hold)
{
    constexpr int N = 4096; const size_t hop = (size_t) at (0.05); std::vector<std::array<double, 5>> frames; std::array<double, 5> sum {}; juce::dsp::FFT fft (12); std::vector<float> buf (2 * N);
    for (size_t from = 0; from + N < std::min (g.l.size(), (size_t) at (hold)); from += hop)
    {
        std::fill (buf.begin(), buf.end(), 0.0f); for (size_t i = 0; i < N; ++i) buf[i] = 0.5f * (float) (g.l[from + i] + g.r[from + i]) * (0.5f - 0.5f * (float) std::cos (2 * M_PI * (double) i / N));
        fft.performFrequencyOnlyForwardTransform (buf.data()); std::array<double, 5> e {}; for (int k = 2; k < N / 2; ++k) { const double hz = k * sr / N; e[hz < 250 ? 0 : hz < 1000 ? 1 : hz < 2500 ? 2 : hz < 6000 ? 3 : 4] += (double) buf[(size_t) k] * buf[(size_t) k]; } frames.push_back (e); for (size_t k = 0; k < 5; ++k) sum[k] += e[k];
    }
    double all = 1e-12, loud = 0; for (double x : sum) all += x; auto level = [] (const auto& f) { double x = 1e-12; for (double e : f) x += e; return x; }; for (auto& f : frames) loud = std::max (loud, level (f));
    s.buzz = (sum[2] + sum[3]) / all; s.high = sum[3] / all; s.top = 10 * std::log10 ((sum[3] + sum[4]) / all + 1e-9); s.attack = hold; for (size_t i = 0; i < frames.size(); ++i) if (level (frames[i]) > loud * 0.4) { s.attack = 0.05 * (double) i; break; }
    size_t peakAt = 0; for (size_t i = 0; i < frames.size(); ++i) if (level (frames[i]) >= loud) { peakAt = i; break; } double later = 1e-12; int n = 0; for (size_t i = std::min (frames.size() - 1, peakAt + 10); i < std::min (frames.size(), peakAt + 18); ++i) { later += level (frames[i]); ++n; } s.drop = 10 * std::log10 (loud * std::max (n, 1) / later);
    double moved = 0; int count = 0; for (size_t i = 8; i + 2 < frames.size(); ++i) for (size_t k = 0; k < 5; ++k) if (std::max (frames[i][k], frames[i + 2][k]) > loud * 3e-4) { moved += std::abs (10 * std::log10 ((frames[i + 2][k] + loud * 1e-5) / (frames[i][k] + loud * 1e-5))); ++count; } s.motion = count > 0 ? moved / count : 0;
}
int traitsOf (const Preset& p, const Stats& s)
{
    const bool bass = isBass (p), hit = is (p, "Riser & FX") || is (p, "Drums & Hits") || is (p, "Hyper FX"), airy = isSlow (p) || is (p, "Bells & Mallets"); int t = 0; // basses are played much lower, so they get their own limits
    if (! hit && s.drop < 10 && (bass ? s.buzz > 0.012 && s.buzz / std::max (0.02, 1 - s.low) > 0.08 : s.buzz > 0.22 && ! airy)) t |= traitBuzzy;
    if (s.top > (bass ? -13 : -8.5)) t |= traitBright;
    if (s.top < (bass ? -30 : -22)) t |= traitDark;
    if (! bass && ! hit && s.top < -14 && s.buzz < 0.2 && (s.attack >= 0.1 || (s.drop < 9 && s.motion < 1.8))) t |= traitSoft;
    if (s.drop > 9 && s.attack < 0.1) t |= traitPlucky;
    if (s.side > (bass ? -14 : -5)) t |= traitWide;
    if (s.motion > (bass ? 2.6 : 3.0) && s.drop < 14) t |= traitMoving;
    return t;
}
Stats measure (const Preset& p)
{
    Stats s;
    auto play = [&] (int macroIndex, float macroValue, double hold, double total)
    {
        auto g = std::make_unique<Rig>(); g->load (p);
        if (macroIndex >= 0) g->v[(size_t) (macro1 + macroIndex)] = macroValue;
        for (int n : notesFor (p, g->v)) { g->on (n, 0); g->off (n, hold); }
        g->render (total);
        return g;
    };
    const double hold = holdFor (p);
    auto g = play (-1, 0, hold, hold + 10);
    double mid = 0, side = 0, low = 0, all = 0, peak = 0;
    auto lowA = low120(), lowB = low120();
    for (size_t i = 0; i < g->l.size(); ++i)
    {
        const double L = g->l[i], R = g->r[i], m = 0.5 * (L + R), d = 0.5 * (L - R), f = lowB (lowA (m));
        s.finite = s.finite && std::isfinite (L) && std::isfinite (R);
        peak = std::max ({ peak, std::abs (L), std::abs (R) }); mid += m * m; side += d * d; low += f * f; all += m * m;
    }
    s.lufs = loudest (*g, isShort (p) ? 0.1 : 0.4); s.peak = dB (peak); s.low = low / std::max (all, 1e-12);
    s.mono = 10 * std::log10 (mid / std::max (mid + side, 1e-12) + 1e-12); s.side = 10 * std::log10 (side / std::max (mid, 1e-12) + 1e-12);
    s.tail = dB (g->rms (hold + 9.5, hold + 10)); character (s, *g, hold);
    s.traits = traitsOf (p, s);
    const double shortHold = isSlow (p) ? 4.0 : is (p, "Sequence") || is (p, "Glitch & Rhythm") ? 2.0 : 0.8; // slow movement needs time to show
    std::unique_ptr<Rig> untouched; // a macro that starts at 0 needs no render of its own for that end
    for (int m = 0; m < 4; ++m)
    {
        // Mono patches slide from one note to the next, otherwise a glide macro could not be heard.
        auto run = [&] (float x)
        {
            auto h = std::make_unique<Rig>(); h->load (p); h->v[(size_t) (macro1 + m)] = x;
            const auto ns = notesFor (p, h->v);
            for (int n : ns) { h->on (n, 0); h->off (n, shortHold); }
            if (h->v[gMono] > 0.5f) { h->on (ns[0] + 7, shortHold * 0.5); h->off (ns[0] + 7, shortHold); }
            h->render (shortHold + 0.8);
            return h;
        };
        const bool startsAtZero = g->v[(size_t) (macro1 + m)] == 0;
        if (startsAtZero && untouched == nullptr) untouched = run (0);
        s.macro[m] = difference (startsAtZero ? *untouched : *run (0), *run (1));
    }
    return s;
}

// What one held C3 sounds like: spectrum per moment in 26 bands, loudness taken out, highs lifted 3 dB per octave the way music is balanced.
void fft (std::vector<std::complex<double>>& x)
{
    const size_t n = x.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap (x[i], x[j]); }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const auto step = std::polar (1.0, -2 * M_PI / (double) len);
        for (size_t i = 0; i < n; i += len) { std::complex<double> w = 1; for (size_t k = 0; k < len / 2; ++k, w *= step) { const auto u = x[i + k], v = x[i + k + len / 2] * w; x[i + k] = u + v; x[i + k + len / 2] = u - v; } }
    }
}
constexpr float quiet = -40;
std::vector<float> fingerprint (const Preset& p)
{
    auto g = std::make_unique<Rig>(); g->load (p); g->on (48, 0); g->off (48, 3); g->render (4);
    constexpr size_t size = 4096, bands = 26; std::vector<double> raw; double top = 1e-12;
    // Moments get further apart: the attack says more about a sound than its fourth second.
    for (double t : { 0.0, 0.04, 0.08, 0.13, 0.19, 0.26, 0.35, 0.45, 0.57, 0.7, 0.85, 1.0, 1.2, 1.4, 1.65, 1.9, 2.2, 2.5, 2.8, 3.1, 3.4, 3.7 })
    {
        std::vector<std::complex<double>> x (size); const size_t from = (size_t) at (t); // mid in the real part, side in the imaginary part
        for (size_t i = 0; i < size && from + i < g->l.size(); ++i) x[i] = std::complex<double> (g->l[from + i] + g->r[from + i], g->l[from + i] - g->r[from + i]) * (0.5 - 0.5 * std::cos (2 * M_PI * (double) i / size));
        fft (x); std::vector<double> e (bands * 2);
        for (size_t k = 2; k < size / 2; ++k)
        {
            const double hz = (double) k * sr / size, band = std::log2 (hz / 40) * 3; if (band < 0 || band >= bands) continue;
            const auto u = x[k], v = std::conj (x[size - k]); e[(size_t) band] += std::norm (u + v) * hz; e[bands + (size_t) band] += std::norm (u - v) * hz;
        }
        for (double y : e) { raw.push_back (y); top = std::max (top, y); }
    }
    std::vector<float> out; for (double y : raw) out.push_back ((float) std::max ((double) quiet, 10 * std::log10 (y / top + 1e-12)));
    return out;
}
void lookalikes (const std::vector<Preset>& all, bool report)
{
    std::vector<std::vector<float>> f (all.size()); std::atomic<size_t> next { 1 }; std::vector<std::thread> pool;
    for (unsigned t = 0; t < std::max (2u, std::min (8u, std::thread::hardware_concurrency() - 2)); ++t)
        pool.emplace_back ([&] { juce::ScopedNoDenormals d; for (size_t i; (i = next++) < all.size();) f[i] = fingerprint (all[i]); });
    for (auto& t : pool) t.join();
    std::vector<std::tuple<double, size_t, size_t>> pairs;
    for (size_t i = 1; i < all.size(); ++i) for (size_t j = i + 1; j < all.size(); ++j)
    {
        double d = 0; int heard = 0; for (size_t k = 0; k < f[i].size(); ++k) if (std::max (f[i][k], f[j][k]) > quiet) { d += std::abs (f[i][k] - f[j][k]); ++heard; }
        pairs.push_back ({ d / std::max (heard, 1), i, j });
    }
    std::sort (pairs.begin(), pairs.end());
    int close = 0; for (auto& [d, i, j] : pairs) close += d < 3.0;
    for (size_t n = 0; n < (report ? 40u : (size_t) close); ++n) { auto& [d, i, j] = pairs[n]; std::printf ("      %.2f dB apart: %s (%s) / %s (%s)\n", d, all[i].name, all[i].category, all[j].name, all[j].category); }
    check (close == 0, "no two presets sound alike");
}

// Low-high basses that jump by themselves: one held low note must be heard at its own pitch and, on other steps, an octave up.
double toneAt (const Rig& g, double hz, double from, double to)
{
    std::complex<double> s; size_t n = 0;
    for (size_t i = (size_t) at (from); i < std::min ((size_t) at (to), g.l.size()); ++i, ++n) s += 0.5 * (double) (g.l[i] + g.r[i]) * std::polar (1.0, -2 * M_PI * hz * (double) i / sr);
    return dB (2 * std::abs (s) / (double) std::max<size_t> (n, 1));
}
void lowHigh (const std::vector<Preset>& all, bool report)
{
    int bad = 0, jumping = 0;
    for (auto& p : all)
    {
        if (! is (p, "Bass") || std::none_of (p.mods.begin(), p.mods.end(), [] (auto& m) { return m.src == srcLfo3 && m.dst == aSemi; })) continue;
        ++jumping; auto g = std::make_unique<Rig>(); g->load (p); g->on (36, 0); g->off (36, 2); g->render (2.2);
        double lowest = 100, highest = -100; // octave-up tone against ground tone, in windows of a 16th at 120 BPM
        for (double t = 0.02; t < 1.95; t += 0.0625) { const double lo = toneAt (*g, 65.406, t, t + 0.1), hi = toneAt (*g, 130.813, t, t + 0.1); if (std::max (lo, hi) < -34) continue; lowest = std::min (lowest, hi - lo); highest = std::max (highest, hi - lo); }
        if (report) std::printf ("      %-24s octave against ground tone: %6.1f dB on low steps, %6.1f dB on high steps\n", p.name, lowest, highest);
        if (lowest > -3 || highest < 9) { ++bad; std::printf ("      %s does not jump clearly\n", p.name); }
    }
    check (jumping == 4 && bad == 0, "low-high basses really go low and high");
}

// Garage basses: solid low end, a buzzy middle, one steady note for as long as the key is down, and an audible bright layer on top.
void garage (const std::vector<Preset>& all, bool report)
{
    int bad = 0, count = 0;
    for (auto& p : all)
    {
        if (! is (p, "Garage Bass")) continue;
        ++count; auto g = std::make_unique<Rig>(), bare = std::make_unique<Rig>(); g->load (p); bare->load (p); bare->v[bLevel] = 0; for (auto* r : { g.get(), bare.get() }) { r->on (29, 0); r->off (29, 2); r->render (2.2); }
        Stats s; character (s, *g, 2); double least = 1e9, most = 0; for (double t = 0.5; t < 1.85; t += 0.125) { const double x = g->rms (t, t + 0.125); least = std::min (least, x); most = std::max (most, x); }
        const double steady = dB (most / least), fade = dB (g->rms (0, 0.2) / g->rms (1.7, 1.9)), touch = difference (*g, *bare); bool jumps = false; for (auto& m : p.mods) jumps = jumps || (m.src >= srcLfo1 && m.src <= srcLfo4 && (m.dst == aSemi || m.dst == bSemi || m.dst == aOct || m.dst == bOct));
        const bool ok = s.buzz >= 0.06 && steady < 4 && fade < 9 && touch > 0.35 && ! jumps; if (! ok) ++bad;
        if (report || ! ok) std::printf ("      %-24s 1-6 kHz %4.1f%%  level wanders %3.1f dB  fades %4.1f dB  bright layer adds %.2f dB %s\n", p.name, s.buzz * 100, steady, fade, touch, ok ? "" : "  <-- off");
    }
    check (count == 22 && bad == 0, "garage basses buzz, hold one steady note and have a bright touch on top");
}

void presets()
{
    constexpr size_t numPresets = 549;
    const auto& all = factoryPresets();
    check (all.size() == numPresets && std::strcmp (all[0].name, "Init") == 0 && all[0].values.empty() && all[0].mods.empty(), "Init plus exactly 548 presets");
    std::set<std::string> names; int bad = 0;
    auto fail = [&] (const Preset& p, const char* what, int id = -1) { ++bad; std::printf ("      %s: %s %s\n", p.name, what, id >= 0 && id < NumParams ? paramDefs[id].id : ""); };
    for (auto& p : all)
    {
        if (! names.insert (p.name).second) fail (p, "name used twice");
        if (p.macroNames.size() != 4) fail (p, "needs four macro names");
        std::set<std::string> macroNames; for (auto* m : p.macroNames) if (m == nullptr || *m == 0 || ! macroNames.insert (m).second) fail (p, "empty or repeated macro name");
        std::set<int> ids;
        for (auto& [id, x] : p.values)
        {
            if (id < 0 || id >= NumParams) { fail (p, "unknown parameter"); continue; }
            const auto& d = paramDefs[id];
            if (! ids.insert (id).second) fail (p, "set twice:", id);
            if (! (x >= d.min && x <= d.max)) fail (p, "out of range:", id);
            if (d.kind != Kind::Float && x != std::round (x)) fail (p, "not a whole number:", id);
            if ((id == aTable || id == bTable) && (int) x >= (int) NumTables) fail (p, "no such table:", id);
        }
        auto test = std::make_unique<Patch>(); std::set<std::pair<int, int>> routes; std::set<int> lfosSet, lfosUsed;
        for (auto& m : p.mods)
        {
            if (! isModulatable (m.dst) || m.src <= srcNone || m.src >= NumModSrcs || m.aux < 0 || m.aux >= NumModSrcs || std::abs (m.amount) > 1 || m.amount == 0) fail (p, "bad modulation to", m.dst);
            if (! routes.insert ({ m.src, m.dst }).second) fail (p, "same routing twice:", m.dst);
            if (test->connect (m.src, m.dst, m.amount, m.bipolar) < 0) fail (p, "no free slot for", m.dst);
            if (m.src >= srcLfo1 && m.src <= srcLfo4) lfosUsed.insert (m.src - srcLfo1);
            for (int f = 0; f < NumFx; ++f) // an effect that is off cannot be brought in by a macro
            {
                const int first = fxOnParam[f], last = f + 1 < NumFx ? fxOnParam[f + 1] : (int) NumParams;
                if (m.dst > first && m.dst < last) { bool on = false; for (auto& [id, x] : p.values) on = on || (id == first && x > 0.5f); if (! on) fail (p, "moves an effect that is off:", m.dst); }
            }
        }
        for (auto& l : p.lfos)
        {
            if (l.lfo < 0 || l.lfo >= numLfos || ! lfosSet.insert (l.lfo).second || l.points.size() < 2) { fail (p, "bad LFO"); continue; }
            float x = 0; for (auto& q : l.points) { if (q.x < x || q.x > 1 || q.y < 0 || q.y > 1 || std::abs (q.curve) > 1) fail (p, "bad LFO point"); x = q.x; }
            if (l.points.front().x != 0 || l.points.back().x != 1) fail (p, "LFO does not span one cycle");
        }
        if (&p != &all[0]) { for (int m = 0; m < 4; ++m) { bool used = false; for (auto& x : p.mods) used = used || x.src == srcMacro1 + m || x.aux == srcMacro1 + m; if (! used) fail (p, "a macro does nothing"); }
                             if (lfosSet != lfosUsed) fail (p, "an LFO is drawn but unused, or used but not drawn"); }
    }
    check (bad == 0, "every preset has valid values, tables, routings, LFOs and four macros");

    // "TW_PRESET_ONLY=Name one|Name two" measures just those, for levelling a few changed presets.
    const auto only = juce::StringArray::fromTokens (juce::SystemStats::getEnvironmentVariable ("TW_PRESET_ONLY", ""), "|", "");
    auto wanted = [&] (size_t i) { return only.isEmpty() || only.contains (all[i].name); };
    std::vector<Stats> st (all.size()); std::atomic<size_t> next { 1 };
    for (int t = 0; t < NumTables; ++t) factory::table (t); // build once, outside the pool
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < std::max (2u, std::min (8u, std::thread::hardware_concurrency() - 2)); ++t)
        pool.emplace_back ([&] { juce::ScopedNoDenormals d; for (size_t i; (i = next++) < all.size();) if (wanted (i)) st[i] = measure (all[i]); });
    for (auto& t : pool) t.join();

    if (const auto file = juce::SystemStats::getEnvironmentVariable ("TW_WRITE_TRAITS", ""); file.isNotEmpty()) // refreshes Source/PresetTraits.h after presets changed
    {
        juce::String o ("#pragma once\n// Measured by Tests/CheckEngine.cpp (TW_WRITE_TRAITS), one number per factory preset: 1 buzzy, 2 bright, 4 dark, 8 soft, 16 plucky, 32 wide, 64 moving.\nnamespace tw\n{\ninline constexpr unsigned char presetTraits[] = {");
        for (size_t i = 0; i < all.size(); ++i) o << (i % 40 == 0 ? "\n    " : " ") << (i == 0 ? 0 : st[i].traits) << (i + 1 < all.size() ? "," : ""); o << "\n};\n}\n"; juce::File (file).replaceWithText (o, false, false, "\n");
    }
    else if (only.isEmpty())
    {
        int off = 0; if (std::size (presetTraits) == all.size()) for (size_t i = 1; i < all.size(); ++i) for (int k = 0; k < 7; ++k) off += ((presetTraits[i] ^ st[i].traits) >> k) & 1; // a few sit right on a limit and start at a random phase
        std::printf ("      %d of %d filter marks differ from the stored ones\n", off, (int) all.size() * 7); check (std::size (presetTraits) == all.size() && off <= 20, "the browser's filters match how the presets sound");
    }
    const bool report = juce::SystemStats::getEnvironmentVariable ("TW_PRESET_REPORT", "").isNotEmpty();
    int silent = 0, loudness = 0, clip = 0, noLow = 0, narrow = 0, monoLoss = 0, tails = 0, dead = 0;
    double lo = 0, hi = -100;
    for (size_t i = 1; i < all.size(); ++i)
    {
        if (! wanted (i)) continue;
        const auto& p = all[i]; const auto& s = st[i];
        std::string notes; auto flag = [&] (bool b, int& n, const char* what) { if (b) { ++n; notes += what; } };
        flag (! s.finite || s.lufs < -40, silent, " silent");
        flag (std::abs (s.lufs + 15) > 3.0, loudness, " level");
        flag (s.peak > -0.3, clip, " peak");
        flag (isBass (p) && s.low < 0.2, noLow, " low-end");
        flag ((is (p, "Future Bass") || is (p, "Supersaw")) && ! (p.name == std::string ("Chirp Theory")) && s.side < -16, narrow, " narrow");
        flag (s.mono < -4.5, monoLoss, " mono");
        flag (s.tail > -60, tails, " tail");
        for (int m = 0; m < 4; ++m) flag (s.macro[m] < 0.35, dead, (" macro" + std::to_string (m + 1)).c_str());
        lo = std::min (lo, s.lufs); hi = std::max (hi, s.lufs);
        if (report || ! notes.empty())
            std::printf ("      %-28s %-16s %6.1f LUFS  peak %5.1f  <120Hz %3.0f%%  mono %5.1f  side %6.1f  tail %6.0f  macros %.1f %.1f %.1f %.1f %s\n", p.name, p.category, s.lufs, s.peak, s.low * 100, s.mono, s.side, s.tail, s.macro[0], s.macro[1], s.macro[2], s.macro[3], notes.c_str());
    }
    std::printf ("      preset loudness from %.1f to %.1f LUFS (loudest 400 ms, short plucks 100 ms)\n", lo, hi);
    check (silent == 0, "every preset makes sound");
    check (loudness == 0, "all presets sit within 3 dB of -15 LUFS");
    check (clip == 0, "no preset clips");
    check (noLow == 0, "every bass carries real energy below 120 Hz");
    check (narrow == 0, "future bass sounds are wide");
    check (monoLoss == 0, "every preset survives a mono sum");
    check (tails == 0, "every tail dies away");
    if (only.isEmpty() || juce::SystemStats::getEnvironmentVariable ("TW_PRESET_ONLY", "").contains ("Penthouse")) { lowHigh (all, report); garage (all, report); }
    check (dead == 0, "every macro audibly changes its sound");
    }
}

// Writes WAV files of the hyperpop family into a folder: every sound alone, then a short made-up tune with several of them together.
static void demo (const juce::String& folder)
{
    constexpr double bpm = 126.6, beat = 60 / bpm; const juce::File dir (folder); dir.createDirectory();
    struct Note { int key; double from, length; }; // in beats
    auto find = [] (const char* name) -> const Preset& { for (auto& p : factoryPresets()) if (std::strcmp (p.name, name) == 0) return p; jassertfalse; return factoryPresets()[0]; };
    auto play = [&] (const Preset& p, const std::vector<Note>& notes, double beats) { auto g = std::make_unique<Rig>(); g->load (p); g->host.bpm = bpm; for (auto& n : notes) { g->on (n.key, n.from * beat); g->off (n.key, (n.from + n.length) * beat); } g->render (beats * beat); return g; };
    auto save = [&] (const juce::String& name, const std::vector<float>& l, const std::vector<float>& r)
    {
        const juce::File f = dir.getChildFile (name + ".wav"); f.deleteFile(); juce::WavAudioFormat wav; std::unique_ptr<juce::OutputStream> out = f.createOutputStream();
        if (auto w = wav.createWriterFor (out, juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2).withBitsPerSample (24))) { const float* ch[] { l.data(), r.data() }; w->writeFromFloatArrays (ch, 2, (int) l.size()); }
        check (f.getSize() > 1000, ("wrote " + f.getFileName()).toRawUTF8());
    };
    const int roots[] { 29, 31, 34, 27 }; const int chords[4][4] { { 53, 60, 69, 76 }, { 55, 62, 70, 77 }, { 53, 58, 65, 74 }, { 55, 58, 63, 74 } }; // F, G minor, B flat, E flat
    std::vector<Note> bass, stabs, tune, arp;
    for (int bar = 0; bar < 8; ++bar) for (int q = 0; q < 4; ++q)
    {
        const double t = bar * 4 + q; const int c = bar % 4; bass.push_back ({ roots[c], t, 0.74 }); for (int k : chords[c]) stabs.push_back ({ k, t, 0.74 });
        for (int s = 0; s < 4; ++s) arp.push_back ({ chords[c][(s * 3 + q) % 4] + 12, t + s * 0.25, 0.2 });
    }
    const int line[] { 72, 74, 77, 74, 81, 79, 77, 74, 72, 74, 70, 72, 74, 77, 74, 72 };
    for (int i = 0; i < 32; ++i) tune.push_back ({ line[i % 16], i * 1.0, i % 4 == 3 ? 0.6 : 1.05 });
    int number = 0;
    for (auto& p : factoryPresets())
    {
        const juce::String cat (p.category); if (! cat.startsWith ("Hyper") && cat != "Chiptune") continue;
        std::vector<Note> n; double beats = 9;
        if (cat == "Hyper Bass") n = { bass.begin(), bass.begin() + 8 };
        else if (cat == "Hyper FX") { n = { { 60, 0, 4 } }; beats = 7; }
        else if (juce::String (p.name).contains ("Runner")) n = { { 65, 0, 8 } };
        else if (juce::String (p.name).contains ("Lead")) n = { tune.begin(), tune.begin() + 8 };
        else if (std::any_of (p.values.begin(), p.values.end(), [] (auto& v) { return v.first == gMono; })) n = { tune.begin(), tune.begin() + 8 };
        else if (isShort (p)) n = { arp.begin(), arp.begin() + 32 };
        else if (cat == "Hyperpop") n = { stabs.begin(), stabs.begin() + 32 };
        else for (int i = 0; i < 8; ++i) n.push_back ({ line[i], (double) i, 0.9 });
        auto g = play (p, n, beats); save (juce::String (++number).paddedLeft ('0', 2) + " " + p.name, g->l, g->r);
    }
    for (const bool bright : { false, true })
    {
    std::vector<float> l ((size_t) at (34 * beat)), r (l.size());
    auto mix = [&] (const char* name, const std::vector<Note>& notes, float gain, double from) { std::vector<Note> n; for (auto& x : notes) if (x.from >= from) n.push_back (x); auto g = play (find (name), n, 34); for (size_t i = 0; i < l.size() && i < g->l.size(); ++i) { l[i] += gain * g->l[i]; r[i] += gain * g->r[i]; } };
    mix ("Dead Stop Sub", bass, 0.42f, 4); mix (bright ? "Sugar Crash Saws" : "Stop-Start Saws", stabs, 0.6f, 4); mix ("Plastic Raindrops", arp, 0.35f, 8); mix ("Chrome Throat", tune, 0.45f, 0); mix (bright ? "Candy Laser Lead" : "Pocket Pulse Lead", tune, 0.3f, 16); mix ("Upload Complete Riser", { { 60, 0, 4 } }, 0.35f, 0);
    float top = 0; for (auto* c : { &l, &r }) for (float x : *c) top = std::max (top, std::abs (x)); for (auto* c : { &l, &r }) for (float& x : *c) x *= 0.89f / top;
    save (bright ? "00 All together, bright" : "00 All together", l, r);
    }
}

void checkEngine()
{
    if (const auto folder = juce::SystemStats::getEnvironmentVariable ("TW_DEMO_DIR", ""); folder.isNotEmpty()) return demo (folder);
    // TW_ENGINE_PART runs one part alone, so the slow ones can go side by side.
    const auto part = juce::SystemStats::getEnvironmentVariable ("TW_ENGINE_PART", "");
    const bool report = juce::SystemStats::getEnvironmentVariable ("TW_PRESET_REPORT", "").isNotEmpty();
    if (part.isEmpty() || part == "core") { voicesAndMidi(); modulation(); robustness(); }
    if (part.isEmpty() || part == "presets") presets();
    if (part.isEmpty() || part == "alike") lookalikes (factoryPresets(), report);
}
