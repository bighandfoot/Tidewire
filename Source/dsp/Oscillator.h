#pragma once
#include <array>
#include <cstdint>
#include "Wavetable.h"

namespace tw
{
// Targets for the END of the block: process() ramps from the previous call's values so nothing zippers.
struct OscParams
{
    const Wavetable* table = nullptr; // may change between calls; never null when process() is called
    float freqHz = 440, pos = 0;      // pos 0..1 morphs smoothly between neighbouring frames
    int warpMode = 0; float warp = 0; // order of TW_WARPS
    int unison = 1; float detune = 0, blend = 0, width = 0;
    float level = 1, pan = 0;         // pan -1..1
    float phase = 0, phaseRand = 0;   // start phase, used by noteOn only
};

class WavetableOscillator
{
public:
    static constexpr int maxUnison = 16;
    void prepare (double sampleRate);
    void noteOn (const OscParams&, uint32_t seed); // resets phases and ramps
    // Overwrites L, R and monoOut. n <= 32. modIn: the other oscillator's monoOut (for FM/AM/RM), or null = silence.
    // monoOut: centre signal before level and pan, so a silent oscillator can still modulate the other one.
    void process (const OscParams&, const float* modIn, float* L, float* R, float* monoOut, int n);
private:
    // Runs at twice the sample rate below 70 kHz, then through a polyphase all-pass half-band filter.
    static constexpr int maxBlock = 64, halfbandStages = 10;
    struct Line { uint32_t phase = 0; float inc = 0, gainL = 0, gainR = 0, fromL = 0, fromR = 0, mip = -1; }; // one unison voice
    struct Layout { std::array<float, maxUnison> ratio {}, gainL {}, gainR {}; };
    void updateLayout (const OscParams&);
    void renderLine (Line&, const OscParams&, float incEnd, float gainLEnd, float gainREnd, float reach, int n);

    double sr = 44100, rate = 88200;
    int os = 2;
    float maxPartial = 0;                  // highest partial allowed, in cycles per sample at the internal rate
    std::array<Line, maxUnison> lines {};
    Layout layout {};
    float layoutKey[4] { -1, -1, -1, -1 }; // unison, detune, blend, width the layout was made for
    int slew = 0;                          // samples left of the glide after a unison change
    int slewLength = 1;
    bool fresh = true;
    const Wavetable* lastTable = nullptr;  // compared, never read: it may be gone
    int lastWarpMode = 0;
    float lastPos = 0, lastWarp = 0, lastLevel = 0, lastPanL = 1, lastPanR = 1, fmReach = 0;
    float lastL = 0, lastR = 0, declickL = 0, declickR = 0;
    float dcIn = 0, dcOut = 0, sideLow = 0;
    float modHistory[3] {};
    float halfbandX[halfbandStages][2] {}, halfbandY[halfbandStages][2] {};

    float ramp[maxBlock], framePos[maxBlock], warpAt[maxBlock], mod[maxBlock], bufL[maxBlock], bufR[maxBlock], line[maxBlock], frac[maxBlock], mipMix[maxBlock];
    uint32_t phaseAt[maxBlock], fmOffset[maxBlock]; int index[maxBlock];
};

class SubOscillator
{
public:
    void prepare (double sampleRate);
    void noteOn();
    void process (int shape, float freqHz, float level, float pan, float* L, float* R, int n); // overwrites, band-limited
private:
    WavetablePtr shapes; double sr = 44100, phase = 0;
    float gainL = 0, gainR = 0, inc = 0, last = 0, declick = 0; int lastShape = -1;
};

class NoiseSource
{
public:
    void prepare (double sampleRate);
    void noteOn (uint32_t seed);
    // color 0..1: dark..bright tilt (0.5 = neutral). For Digital it is the sample-hold rate, for Crackle the density.
    void process (int type, float color, float level, float pan, float* L, float* R, int n); // overwrites
private:
    float white();
    struct Side { float pole[4] {}, brown = 0, tilt = 0, crackle = 0, held = 0; };
    double sr = 44100; uint32_t rng = 1; Side side[2]; double holdPhase = 1; float gainL = 0, gainR = 0; bool fresh = true;
};
}
