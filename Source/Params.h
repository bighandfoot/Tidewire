#pragma once
// The single list of every parameter. Pure C++, safe on any thread. IDs are the enum names ("aPos", "fCutoff").
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace tw
{
enum class Kind : uint8_t { Float, Int, Choice, Bool };

// skew: value = min + (max-min) * n^skew.  skew == 0 means logarithmic (min must be > 0).
struct ParamDef { const char* id; const char* name; Kind kind; float min, max, def, skew; const char* unit; const char* choices; };

#define TW_WARPS   "Off|Bend +|Bend -|Sync|Mirror|Squeeze|Quantize|FM|AM|RM"
#define TW_FILTERS "Low 12|Low 24|Ladder|High 12|High 24|Band 12|Band 24|Notch|Peak|Comb +|Comb -|Vowel|Phase"
#define TW_DIVS    "8 bars|4 bars|2 bars|1 bar|1/2|1/2T|1/4.|1/4|1/4T|1/8.|1/8|1/8T|1/16|1/16T|1/32"

#define TW_OSC(X, p, N, ON) \
 X(p##On,       "Osc " N " On",        Bool,   0, 1, ON, 1, "", "") \
 X(p##Table,    "Osc " N " Table",     Int,    0, 63, 0, 1, "", "") \
 X(p##Pos,      "Osc " N " Position",  Float,  0, 1, 0, 1, "%", "") \
 X(p##WarpMode, "Osc " N " Warp Mode", Choice, 0, 9, 0, 1, "", TW_WARPS) \
 X(p##Warp,     "Osc " N " Warp",      Float,  0, 1, 0, 1, "%", "") \
 X(p##Oct,      "Osc " N " Octave",    Int,   -4, 4, 0, 1, "oct", "") \
 X(p##Semi,     "Osc " N " Semitone",  Int,   -12, 12, 0, 1, "st", "") \
 X(p##Fine,     "Osc " N " Fine",      Float, -100, 100, 0, 1, "ct", "") \
 X(p##Phase,    "Osc " N " Phase",     Float,  0, 1, 0, 1, "%", "") \
 X(p##Rand,     "Osc " N " Phase Random", Float, 0, 1, 1, 1, "%", "") \
 X(p##Unison,   "Osc " N " Unison",    Int,    1, 16, 1, 1, "", "") \
 X(p##Detune,   "Osc " N " Detune",    Float,  0, 1, 0.25f, 1, "%", "") \
 X(p##Blend,    "Osc " N " Blend",     Float,  0, 1, 0.75f, 1, "%", "") \
 X(p##Width,    "Osc " N " Width",     Float,  0, 1, 1, 1, "%", "") \
 X(p##Level,    "Osc " N " Level",     Float,  0, 1, 0.75f, 1, "%", "") \
 X(p##Pan,      "Osc " N " Pan",       Float, -1, 1, 0, 1, "pan", "") \
 X(p##Filter,   "Osc " N " To Filter", Bool,   0, 1, 1, 1, "", "")

#define TW_ENV(X, p, N, S) \
 X(p##Attack,  "Env " N " Attack",  Float, 0, 10, 0.002f, 4, "s", "") \
 X(p##Hold,    "Env " N " Hold",    Float, 0, 5, 0, 4, "s", "") \
 X(p##Decay,   "Env " N " Decay",   Float, 0.001f, 15, 0.5f, 4, "s", "") \
 X(p##Sustain, "Env " N " Sustain", Float, 0, 1, S, 1, "%", "") \
 X(p##Release, "Env " N " Release", Float, 0.002f, 15, 0.05f, 4, "s", "") \
 X(p##Curve,   "Env " N " Curve",   Float, 0, 1, 0.6f, 1, "%", "")

#define TW_LFO(X, p, N) \
 X(p##Rate,   "LFO " N " Rate",   Float, 0.01f, 40, 1, 0, "Hz", "") \
 X(p##Sync,   "LFO " N " Sync",   Bool, 0, 1, 1, 1, "", "") \
 X(p##Div,    "LFO " N " Division", Choice, 0, 14, 7, 1, "", TW_DIVS) \
 X(p##Mode,   "LFO " N " Mode",   Choice, 0, 2, 1, 1, "", "Free|Retrigger|One-shot") \
 X(p##Phase,  "LFO " N " Phase",  Float, 0, 1, 0, 1, "%", "") \
 X(p##Rise,   "LFO " N " Rise",   Float, 0, 5, 0, 3, "s", "") \
 X(p##Smooth, "LFO " N " Smooth", Float, 0, 1, 0, 1, "%", "")

#define TW_PARAMS(X) \
 TW_OSC(X, a, "A", 1) TW_OSC(X, b, "B", 0) \
 X(sOn, "Sub On", Bool, 0, 1, 0, 1, "", "") \
 X(sShape, "Sub Shape", Choice, 0, 5, 0, 1, "", "Sine|Triangle|Saw|Square|Pulse|Round") \
 X(sOct, "Sub Octave", Int, -4, 0, -1, 1, "oct", "") \
 X(sLevel, "Sub Level", Float, 0, 1, 0.6f, 1, "%", "") \
 X(sPan, "Sub Pan", Float, -1, 1, 0, 1, "pan", "") \
 X(sFilter, "Sub To Filter", Bool, 0, 1, 0, 1, "", "") \
 X(nOn, "Noise On", Bool, 0, 1, 0, 1, "", "") \
 X(nType, "Noise Type", Choice, 0, 4, 0, 1, "", "White|Pink|Brown|Crackle|Digital") \
 X(nColor, "Noise Color", Float, 0, 1, 0.5f, 1, "%", "") \
 X(nLevel, "Noise Level", Float, 0, 1, 0.4f, 1, "%", "") \
 X(nPan, "Noise Pan", Float, -1, 1, 0, 1, "pan", "") \
 X(nFilter, "Noise To Filter", Bool, 0, 1, 1, 1, "", "") \
 X(fOn, "Filter On", Bool, 0, 1, 0, 1, "", "") \
 X(fType, "Filter Type", Choice, 0, 12, 1, 1, "", TW_FILTERS) \
 X(fCutoff, "Filter Cutoff", Float, 20, 20000, 1000, 0, "Hz", "") \
 X(fReso, "Filter Resonance", Float, 0, 1, 0.1f, 1, "%", "") \
 X(fDrive, "Filter Drive", Float, 0, 1, 0, 1, "%", "") \
 X(fKey, "Filter Key Track", Float, 0, 1, 0, 1, "%", "") \
 X(fMix, "Filter Mix", Float, 0, 1, 1, 1, "%", "") \
 TW_ENV(X, e1, "1", 0.8f) TW_ENV(X, e2, "2", 0) TW_ENV(X, e3, "3", 0) \
 TW_LFO(X, l1, "1") TW_LFO(X, l2, "2") TW_LFO(X, l3, "3") TW_LFO(X, l4, "4") \
 X(macro1, "Macro 1", Float, 0, 1, 0, 1, "%", "") \
 X(macro2, "Macro 2", Float, 0, 1, 0, 1, "%", "") \
 X(macro3, "Macro 3", Float, 0, 1, 0, 1, "%", "") \
 X(macro4, "Macro 4", Float, 0, 1, 0, 1, "%", "") \
 X(gVoices, "Voices", Int, 1, 24, 12, 1, "", "") \
 X(gMono, "Mono", Bool, 0, 1, 0, 1, "", "") \
 X(gLegato, "Legato", Bool, 0, 1, 0, 1, "", "") \
 X(gGlide, "Glide", Float, 0, 2, 0, 3, "s", "") \
 X(gBend, "Bend Range", Int, 0, 24, 2, 1, "st", "") \
 X(gVelo, "Velocity Amount", Float, 0, 1, 0.5f, 1, "%", "") \
 X(gMaster, "Master Volume", Float, 0, 1, 0.7f, 1, "%", "") \
 X(dsOn, "Drive On", Bool, 0, 1, 0, 1, "", "") \
 X(dsMode, "Drive Mode", Choice, 0, 5, 0, 1, "", "Soft|Hard|Tube|Fold|Sine|Crush") \
 X(dsDrive, "Drive Amount", Float, 0, 1, 0.3f, 1, "%", "") \
 X(dsTone, "Drive Tone", Float, 0, 1, 1, 1, "%", "") \
 X(dsMix, "Drive Mix", Float, 0, 1, 1, 1, "%", "") \
 X(phOn, "Phaser On", Bool, 0, 1, 0, 1, "", "") \
 X(phRate, "Phaser Rate", Float, 0.01f, 10, 0.3f, 0, "Hz", "") \
 X(phDepth, "Phaser Depth", Float, 0, 1, 0.6f, 1, "%", "") \
 X(phFreq, "Phaser Frequency", Float, 50, 8000, 700, 0, "Hz", "") \
 X(phFeed, "Phaser Feedback", Float, 0, 0.95f, 0.5f, 1, "%", "") \
 X(phMix, "Phaser Mix", Float, 0, 1, 0.5f, 1, "%", "") \
 X(chOn, "Chorus On", Bool, 0, 1, 0, 1, "", "") \
 X(chRate, "Chorus Rate", Float, 0.01f, 10, 0.5f, 0, "Hz", "") \
 X(chDepth, "Chorus Depth", Float, 0, 1, 0.4f, 1, "%", "") \
 X(chDelay, "Chorus Delay", Float, 1, 30, 8, 1, "ms", "") \
 X(chFeed, "Chorus Feedback", Float, 0, 0.95f, 0.1f, 1, "%", "") \
 X(chMix, "Chorus Mix", Float, 0, 1, 0.4f, 1, "%", "") \
 X(spOn, "Spread On", Bool, 0, 1, 0, 1, "", "") \
 X(spVoices, "Spread Voices", Int, 1, 7, 4, 1, "", "") \
 X(spDetune, "Spread Detune", Float, 0, 1, 0.3f, 1, "%", "") \
 X(spSize, "Spread Size", Float, 0, 1, 0.4f, 1, "%", "") \
 X(spMix, "Spread Mix", Float, 0, 1, 0.4f, 1, "%", "") \
 X(eqOn, "EQ On", Bool, 0, 1, 0, 1, "", "") \
 X(eqLoFreq, "EQ Low Frequency", Float, 20, 2000, 120, 0, "Hz", "") \
 X(eqLoGain, "EQ Low Gain", Float, -24, 24, 0, 1, "dB", "") \
 X(eqHiFreq, "EQ High Frequency", Float, 500, 20000, 6000, 0, "Hz", "") \
 X(eqHiGain, "EQ High Gain", Float, -24, 24, 0, 1, "dB", "") \
 X(coOn, "Compressor On", Bool, 0, 1, 0, 1, "", "") \
 X(coMulti, "Compressor Multiband", Bool, 0, 1, 0, 1, "", "") \
 X(coThresh, "Compressor Threshold", Float, -60, 0, -18, 1, "dB", "") \
 X(coRatio, "Compressor Ratio", Float, 1, 20, 4, 0, ":1", "") \
 X(coAttack, "Compressor Attack", Float, 0.1f, 200, 10, 0, "ms", "") \
 X(coRelease, "Compressor Release", Float, 5, 1000, 100, 0, "ms", "") \
 X(coGain, "Compressor Gain", Float, 0, 24, 0, 1, "dB", "") \
 X(coMix, "Compressor Mix", Float, 0, 1, 1, 1, "%", "") \
 X(ffOn, "FX Filter On", Bool, 0, 1, 0, 1, "", "") \
 X(ffType, "FX Filter Type", Choice, 0, 12, 1, 1, "", TW_FILTERS) \
 X(ffCutoff, "FX Filter Cutoff", Float, 20, 20000, 2000, 0, "Hz", "") \
 X(ffReso, "FX Filter Resonance", Float, 0, 1, 0.1f, 1, "%", "") \
 X(ffDrive, "FX Filter Drive", Float, 0, 1, 0, 1, "%", "") \
 X(ffMix, "FX Filter Mix", Float, 0, 1, 1, 1, "%", "") \
 X(dlOn, "Delay On", Bool, 0, 1, 0, 1, "", "") \
 X(dlSync, "Delay Sync", Bool, 0, 1, 1, 1, "", "") \
 X(dlTime, "Delay Time", Float, 1, 2000, 350, 0, "ms", "") \
 X(dlDiv, "Delay Division", Choice, 0, 14, 9, 1, "", TW_DIVS) \
 X(dlFeed, "Delay Feedback", Float, 0, 0.98f, 0.4f, 1, "%", "") \
 X(dlTone, "Delay Tone", Float, 0, 1, 0.7f, 1, "%", "") \
 X(dlPing, "Delay Ping-pong", Bool, 0, 1, 1, 1, "", "") \
 X(dlMix, "Delay Mix", Float, 0, 1, 0.3f, 1, "%", "") \
 X(rvOn, "Reverb On", Bool, 0, 1, 0, 1, "", "") \
 X(rvSize, "Reverb Size", Float, 0, 1, 0.5f, 1, "%", "") \
 X(rvDecay, "Reverb Decay", Float, 0.1f, 20, 2, 0, "s", "") \
 X(rvDamp, "Reverb Damping", Float, 0, 1, 0.4f, 1, "%", "") \
 X(rvPre, "Reverb Pre-delay", Float, 0, 200, 10, 2, "ms", "") \
 X(rvWidth, "Reverb Width", Float, 0, 1, 1, 1, "%", "") \
 X(rvMix, "Reverb Mix", Float, 0, 1, 0.25f, 1, "%", "")

enum P : int {
#define X(id, name, kind, mn, mx, df, sk, unit, ch) id,
    TW_PARAMS(X)
#undef X
    NumParams
};

inline constexpr ParamDef paramDefs[NumParams] = {
#define X(id, name, kind, mn, mx, df, sk, unit, ch) { #id, name, Kind::kind, (float) (mn), (float) (mx), (float) (df), (float) (sk), unit, ch },
    TW_PARAMS(X)
#undef X
};

// Blocks repeat in the same order: oscParam (1, aPos) == bPos, envParam (2, e1Decay) == e3Decay, lfoParam (3, l1Rate) == l4Rate.
inline constexpr int numOscs = 2, numEnvs = 3, numLfos = 4, numMacros = 4;
constexpr int oscParam (int osc, int pA)  { return pA + osc * (bOn - aOn); }
constexpr int envParam (int env, int pE1) { return pE1 + env * (e2Attack - e1Attack); }
constexpr int lfoParam (int lfo, int pL1) { return pL1 + lfo * (l2Rate - l1Rate); }
static_assert (oscParam (1, aFilter) == bFilter && envParam (2, e1Curve) == e3Curve && lfoParam (3, l1Smooth) == l4Smooth);

inline float toNorm (int p, float v)
{
    const auto& d = paramDefs[p];
    v = std::clamp (v, d.min, d.max);
    if (d.skew == 0.0f) return std::log (v / d.min) / std::log (d.max / d.min);
    const float n = (v - d.min) / (d.max - d.min);
    return d.skew == 1.0f ? n : std::pow (n, 1.0f / d.skew);
}
inline float fromNorm (int p, float n)
{
    const auto& d = paramDefs[p];
    n = std::clamp (n, 0.0f, 1.0f);
    float v;
    if (d.skew == 0.0f)      v = d.min * std::pow (d.max / d.min, n);
    else if (d.skew == 1.0f) v = d.min + (d.max - d.min) * n;
    else                     v = d.min + (d.max - d.min) * std::pow (n, d.skew);
    return d.kind == Kind::Float ? v : std::round (v);
}

// Which parameters a modulation source can be dropped on.
constexpr bool isModulatable (int p)
{
    if (p < 0 || p >= NumParams) return false;
    const auto k = paramDefs[p].kind;
    return (k == Kind::Float || k == Kind::Int) && p != aTable && p != bTable && p != gVoices && p != gBend
           && ! (p >= macro1 && p <= macro4);
}

// Effects, in their default order. The on/off switch of each is fxOnParam[id].
enum Fx : int { fxDrive, fxPhaser, fxChorus, fxSpread, fxEq, fxComp, fxFilter, fxDelay, fxReverb, NumFx };
inline constexpr const char* fxNames[NumFx] = { "Drive", "Phaser", "Chorus", "Spread", "EQ", "Compressor", "Filter", "Delay", "Reverb" };
inline constexpr int fxOnParam[NumFx] = { dsOn, phOn, chOn, spOn, eqOn, coOn, ffOn, dlOn, rvOn };

// Length in quarter notes of each TW_DIVS entry.
inline constexpr double divBeats[15] = { 32, 16, 8, 4, 2, 4.0 / 3, 1.5, 1, 2.0 / 3, 0.75, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125 };

enum ModSrc : int { srcNone, srcEnv1, srcEnv2, srcEnv3, srcLfo1, srcLfo2, srcLfo3, srcLfo4, srcVelocity, srcNote,
                    srcModWheel, srcPressure, srcRandom, srcMacro1, srcMacro2, srcMacro3, srcMacro4, NumModSrcs };
inline constexpr const char* modSrcNames[NumModSrcs] = { "None", "Env 1", "Env 2", "Env 3", "LFO 1", "LFO 2", "LFO 3", "LFO 4",
    "Velocity", "Note", "Mod Wheel", "Pressure", "Random", "Macro 1", "Macro 2", "Macro 3", "Macro 4" };
}
