#pragma once
// The language factory presets are written in, shared by the Presets*.cpp files.
#include <initializer_list>
#include "Presets.h"
#include "dsp/FactoryTables.h"
namespace tw::recipes
{
enum Osc { A = 0, B = 1 };
enum Warp { wOff, wBendUp, wBendDown, wSync, wMirror, wSqueeze, wQuantize, wFm, wAm, wRm };
enum FilterType { low12, low24, ladder, high12, high24, band12, band24, notch, peak, combUp, combDown, vowel, phase };
enum Div { bars8, bars4, bars2, bar1, d2, d2t, d4dot, d4, d4t, d8dot, d8, d8t, d16, d16t, d32 };
enum Mode { freeRun, retrig, oneShot };
enum SubShape { subSine, subTri, subSaw, subSquare, subPulse, subRound };
enum NoiseType { white, pink, brown, crackle, digital };
enum DriveMode { soft, hard, tube, fold, sineShape, crush };

using Points = std::vector<LfoPoint>;
using Targets = std::vector<std::pair<int, float>>;

// ---- drawn LFO shapes, one cycle each ----
inline Points triangle()  { return { { 0, 0, 0 }, { 0.5f, 1, 0 }, { 1, 0, 0 } }; }
inline Points round()     { return { { 0, 0, 0.3f }, { 0.25f, 0.5f, -0.3f }, { 0.5f, 1, 0.3f }, { 0.75f, 0.5f, -0.3f }, { 1, 0, 0 } }; }
inline Points duck()      { return { { 0, 1, 0 }, { 0.08f, 1, -0.25f }, { 0.7f, 0, 0 }, { 1, 0, 0 } }; }            // 1 = ducked, recovers like a side-chain
inline Points fall()      { return { { 0, 1, -0.35f }, { 1, 0, 0 } }; }
inline Points rise()      { return { { 0, 0, 0.25f }, { 1, 1, 0 } }; }
inline Points climb()     { return { { 0, 0, 0 }, { 1, 1, 0 } }; }
inline Points gate (float width) { return { { 0, 1, 0 }, { width, 1, 0 }, { width + 0.04f, 0, 0 }, { 0.98f, 0, 0 }, { 1, 1, 0 } }; }
inline Points gateTriple() { return { { 0, 1, 0 }, { 0.2f, 1, 0 }, { 0.23f, 0, 0 }, { 0.37f, 0, 0 }, { 0.38f, 1, 0 }, { 0.55f, 1, 0 }, { 0.58f, 0, 0 }, { 0.74f, 0, 0 }, { 0.75f, 0.85f, 0 }, { 0.95f, 0.85f, 0 }, { 0.98f, 0, 0 }, { 1, 1, 0 } }; }
inline Points gateSkip()  { return { { 0, 1, 0 }, { 0.3f, 1, 0 }, { 0.33f, 0, 0 }, { 0.49f, 0, 0 }, { 0.5f, 0.9f, 0 }, { 0.6f, 0.9f, 0 }, { 0.62f, 0, 0 }, { 0.74f, 0, 0 }, { 0.75f, 1, 0 }, { 0.96f, 1, 0 }, { 0.99f, 0, 0 }, { 1, 1, 0 } }; }
inline Points wobble()    { return { { 0, 0, -0.3f }, { 0.35f, 1, 0.3f }, { 1, 0, 0 } }; }
inline Points doubleBite() { return { { 0, 0.1f, -0.4f }, { 0.12f, 1, 0.2f }, { 0.4f, 0.15f, -0.3f }, { 0.55f, 0.8f, 0.3f }, { 0.8f, 0.05f, 0 }, { 1, 0.1f, 0 } }; }
inline Points stagger()   { return { { 0, 0.9f, 0 }, { 0.2f, 0.2f, 0 }, { 0.25f, 0.7f, 0.3f }, { 0.5f, 0, -0.3f }, { 0.62f, 1, 0 }, { 0.75f, 0.35f, 0 }, { 0.88f, 0.6f, 0 }, { 1, 0.9f, 0 } }; }
inline Points steps()     { return { { 0, 0.1f, 0 }, { 0.245f, 0.1f, 0 }, { 0.25f, 0.7f, 0 }, { 0.495f, 0.7f, 0 }, { 0.5f, 0.35f, 0 }, { 0.745f, 0.35f, 0 }, { 0.75f, 1, 0 }, { 0.995f, 1, 0 }, { 1, 0.1f, 0 } }; }
inline Points talk()      { return { { 0, 0.05f, 0.2f }, { 0.18f, 0.9f, 0 }, { 0.3f, 0.6f, -0.2f }, { 0.52f, 0.25f, 0.3f }, { 0.7f, 1, 0 }, { 1, 0.05f, 0 } }; }

inline std::vector<int> squashThenDrive() { return { fxComp, fxDrive, fxPhaser, fxChorus, fxSpread, fxEq, fxFilter, fxDelay, fxReverb }; }

struct Recipe
{
    Preset p;
    Recipe& set (int id, float v)
    {
        for (auto& x : p.values) if (x.first == id) { x.second = v; return *this; }
        p.values.emplace_back (id, v);
        return *this;
    }
    // ---- sources ----
    Recipe& osc (int o, int table, float pos, float level, int octave = 0, int semi = 0, float fine = 0)
    {
        set (oscParam (o, aOn), 1).set (oscParam (o, aTable), (float) table).set (oscParam (o, aPos), pos).set (oscParam (o, aLevel), level);
        return set (oscParam (o, aOct), (float) octave).set (oscParam (o, aSemi), (float) semi).set (oscParam (o, aFine), fine);
    }
    Recipe& uni (int o, int voices, float detune, float blend = 0.75f, float width = 1)
    {
        return set (oscParam (o, aUnison), (float) voices).set (oscParam (o, aDetune), detune).set (oscParam (o, aBlend), blend).set (oscParam (o, aWidth), width);
    }
    Recipe& warp (int o, Warp mode, float amount) { return set (oscParam (o, aWarpMode), (float) mode).set (oscParam (o, aWarp), amount); }
    Recipe& tight (int o, float startPhase = 0) { return set (oscParam (o, aRand), 0).set (oscParam (o, aPhase), startPhase); } // same attack every time
    Recipe& dry (int o) { return set (oscParam (o, aFilter), 0); }
    Recipe& sub (int shape, int octave, float level) { return set (sOn, 1).set (sShape, (float) shape).set (sOct, (float) octave).set (sLevel, level); }
    Recipe& noise (int type, float color, float level, bool filtered = true) { return set (nOn, 1).set (nType, (float) type).set (nColor, color).set (nLevel, level).set (nFilter, filtered ? 1.0f : 0.0f); }
    Recipe& filter (int type, float hz, float reso = 0.1f, float drive = 0, float key = 0, float mix = 1)
    {
        return set (fOn, 1).set (fType, (float) type).set (fCutoff, hz).set (fReso, reso).set (fDrive, drive).set (fKey, key).set (fMix, mix);
    }
    // ---- shape and movement ----
    Recipe& env (int e, float a, float d, float s, float r, float hold = 0, float curve = 0.6f)
    {
        const int i = e - 1;
        set (envParam (i, e1Attack), a).set (envParam (i, e1Hold), hold).set (envParam (i, e1Decay), d);
        return set (envParam (i, e1Sustain), s).set (envParam (i, e1Release), r).set (envParam (i, e1Curve), curve);
    }
    Recipe& lfo (int l, int div, Points shape, int mode = retrig, float smooth = 0.05f)
    {
        const int i = l - 1;
        set (lfoParam (i, l1Sync), 1).set (lfoParam (i, l1Div), (float) div).set (lfoParam (i, l1Mode), (float) mode).set (lfoParam (i, l1Smooth), smooth);
        draw (i, std::move (shape));
        return *this;
    }
    Recipe& lfoHz (int l, float hz, Points shape, float riseSeconds = 0, int mode = retrig)
    {
        const int i = l - 1;
        set (lfoParam (i, l1Sync), 0).set (lfoParam (i, l1Rate), hz).set (lfoParam (i, l1Mode), (float) mode).set (lfoParam (i, l1Rise), riseSeconds);
        draw (i, std::move (shape));
        return *this;
    }
    Recipe& mod (int src, int dst, float amount, bool bipolar = false, int aux = srcNone) 
    {
        for (auto& m : p.mods) if (m.src == src && m.dst == dst) { m = { src, dst, amount, bipolar, aux }; return *this; } // a later line wins
        p.mods.push_back ({ src, dst, amount, bipolar, aux });
        return *this;
    }
    Recipe& vibrato (float hz = 5.2f, float amount = 0.09f) // on the mod wheel, uses LFO 4
    {
        lfoHz (4, hz, round(), 0.15f).mod (srcLfo4, aFine, amount, true, srcModWheel);
        return mod (srcLfo4, bFine, amount, true, srcModWheel);
    }
    Recipe& mono (float glide = 0, bool legato = true) { return set (gMono, 1).set (gLegato, legato ? 1.0f : 0.0f).set (gGlide, glide); }
    Recipe& voices (int n) { return set (gVoices, (float) n); }
    Recipe& velo (float amount) { return set (gVelo, amount); }
    // ---- macros ----
    Recipe& macro (int m, const char* name, const Targets& targets, float start = 0) // the macro moves these controls directly
    {
        nameMacro (m, name, start);
        for (auto& t : targets) mod (srcMacro1 + m - 1, t.first, t.second);
        return *this;
    }
    Recipe& depth (int m, const char* name, float start, int src, const Targets& targets, bool bipolar = false) // the macro scales how far src moves them
    {
        nameMacro (m, name, start);
        for (auto& t : targets) mod (src, t.first, t.second, bipolar, srcMacro1 + m - 1);
        return *this;
    }
    // LFO 1 moves something, macro 2 says how far.
    Recipe& move (int div, Points shape, const char* name, float start, const Targets& targets, int mode = retrig, float smooth = 0.05f)
    {
        return lfo (1, div, std::move (shape), mode, smooth).depth (2, name, start, srcLfo1, targets);
    }
    // An LFO that steps through notes, so one held key plays a phrase. Both oscillators follow unless told otherwise.
    Recipe& phrase (int l, int div, std::initializer_list<int> semitones, bool onA = true, bool onB = true, int mode = retrig)
    {
        Points pts; const float w = 1.0f / (float) semitones.size(); float x = 0;
        for (int s : semitones) { const float y = std::clamp ((float) s / 12.0f, 0.0f, 1.0f); pts.push_back ({ x, y, 0 }); x += w; pts.push_back ({ std::min (x - 0.002f, 1.0f), y, 0 }); }
        pts.back().x = 1;
        lfo (l, div, std::move (pts), mode, 0);
        if (onA) mod (srcLfo1 + l - 1, aSemi, 0.5f);
        if (onB) mod (srcLfo1 + l - 1, bSemi, 0.5f);
        return *this;
    }
    Recipe& still (int src) { std::erase_if (p.mods, [&] (auto& m) { return m.src == src; }); return *this; } // drops a movement the family set up
    // ---- effects ----
    Recipe& drive (int mode, float amount, float mix = 1, float tone = 1) { return set (dsOn, 1).set (dsMode, (float) mode).set (dsDrive, amount).set (dsMix, mix).set (dsTone, tone); }
    Recipe& phaser (float hz, float amount, float centre, float feed, float mix) { return set (phOn, 1).set (phRate, hz).set (phDepth, amount).set (phFreq, centre).set (phFeed, feed).set (phMix, mix); }
    Recipe& chorus (float hz, float amount, float mix) { return set (chOn, 1).set (chRate, hz).set (chDepth, amount).set (chMix, mix); }
    Recipe& spread (int n, float detune, float size, float mix) { return set (spOn, 1).set (spVoices, (float) n).set (spDetune, detune).set (spSize, size).set (spMix, mix); }
    Recipe& eq (float loHz, float loDb, float hiHz, float hiDb) { return set (eqOn, 1).set (eqLoFreq, loHz).set (eqLoGain, loDb).set (eqHiFreq, hiHz).set (eqHiGain, hiDb); }
    Recipe& comp (float thresh, float ratio, float gain, float mix = 1, bool multi = false) { return set (coOn, 1).set (coThresh, thresh).set (coRatio, ratio).set (coGain, gain).set (coAttack, 2).set (coMix, mix).set (coMulti, multi ? 1.0f : 0.0f); }
    Recipe& fxFilterAt (int type, float hz, float reso, float mix = 1) { return set (ffOn, 1).set (ffType, (float) type).set (ffCutoff, hz).set (ffReso, reso).set (ffMix, mix); }
    Recipe& delay (int div, float feed, float mix, float tone = 0.6f) { return set (dlOn, 1).set (dlDiv, (float) div).set (dlFeed, feed).set (dlMix, mix).set (dlTone, tone); }
    Recipe& reverb (float size, float decay, float mix, float damp = 0.4f) { return set (rvOn, 1).set (rvSize, size).set (rvDecay, decay).set (rvMix, mix).set (rvDamp, damp); }
    Recipe& order (std::vector<int> o) { p.fxOrder = std::move (o); return *this; }
private:
    void draw (int i, Points shape)
    {
        std::erase_if (p.lfos, [&] (auto& l) { return l.lfo == i; });
        p.lfos.push_back ({ i, std::move (shape) });
    }
    void nameMacro (int m, const char* name, float start)
    {
        const int src = srcMacro1 + m - 1; // naming a macro again replaces what the family gave it
        std::erase_if (p.mods, [&] (auto& x) { return x.src == src || x.aux == src; });
        set (macro1 + m - 1, 0);
        if ((int) p.macroNames.size() < m) p.macroNames.resize ((size_t) m, "");
        p.macroNames[(size_t) m - 1] = name;
        if (start > 0) set (macro1 + m - 1, start);
    }
};

struct Bank
{
    std::vector<Recipe> all;
    Recipe& add (const char* name, const char* category, float trim)
    {
        all.emplace_back();
        auto& r = all.back();
        r.p.name = name; r.p.category = category;
        return r.set (gMaster, trim);
    }
};

// ---- starting points shared by a family; every preset then goes its own way ----
inline Recipe& sawStack (Recipe& r, int uniA, float detA, int octB, int uniB, float detB, float levelB)
{
    return r.osc (A, tSineSaw, 1, 0.7f).uni (A, uniA, detA).osc (B, tSineSaw, 0.92f, levelB, octB).uni (B, uniB, detB).voices (8).velo (0.35f).env (1, 0.004f, 1, 0.9f, 0.18f);
}
inline Recipe& bassLine (Recipe& r, float glide, float subLevel) // mono, clean sine underneath that skips the filter
{
    return r.sub (subSine, 0, subLevel).mono (glide).velo (0.25f).env (1, 0.003f, 0.6f, 1, 0.07f);
}
inline Recipe& pluck (Recipe& r, float decay, float release, float filterHz, float filterEnv)
{
    return r.env (1, 0.001f, decay, 0, release).env (2, 0.001f, decay * 0.55f, 0, release).filter (low24, filterHz, 0.15f, 0, 0.5f).mod (srcEnv2, fCutoff, filterEnv).mod (srcVelocity, fCutoff, 0.12f).voices (12).velo (0.6f);
}

// ---- the other files ----
void supersaws (Bank&);
void moreFutureBass (Bank&);
void heavyBasses (Bank&);
void ambient (Bank&);
void atmospheres (Bank&);
void voicesAndTalk (Bank&);
void bellsAndMallets (Bank&);
void stringsAndPlucks (Bank&);
void keysAndOrgans (Bank&);
void eightOhEights (Bank&);
void drumsAndHits (Bank&);
void sequences (Bank&);
void glitches (Bank&);
void oddLeads (Bank&);
void moreEffects (Bank&);
void lowHighBasses (Bank&);
void hyperpop (Bank&);
}
