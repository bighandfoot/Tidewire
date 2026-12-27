#pragma once
#include "../Patch.h"
namespace tw
{
struct EnvParams { float attack, hold, decay, sustain, release, curve; }; // seconds; curve 0 = linear, 1 = strongly exponential

class Envelope
{
public:
    void prepare (double sampleRate) { sr = sampleRate; reset(); }
    void reset();
    void noteOn();            // restarts the attack from the current level (no click)
    void noteOff();
    // Fills out (or only advances if out is null) and returns the last value, 0..1.
    float process (const EnvParams&, float* out, int n);
    float value() const { return level; }
    bool isActive() const { return stage != Stage::Idle; }
private:
    enum class Stage { Idle, Attack, Hold, Decay, Sustain, Release };
    double sr = 44100; Stage stage = Stage::Idle; float level = 0, startLevel = 0, sustainNow = -1; double pos = 0; // pos: 0..1 within the stage
};

struct LfoParams
{
    const LfoCurve* curve; float rateHz; int mode; // 0 free, 1 retrigger, 2 one-shot (stops at the end of the curve)
    float phase, rise, smooth;                     // rise: fade-in seconds
    double songPhase = -1;                         // >= 0: absolute phase locked to the song (free mode only), before the phase offset
};

class Lfo
{
public:
    void prepare (double sampleRate) { sr = sampleRate; }
    void noteOn (const LfoParams&, double freePhase); // freePhase: engine-wide running phase used in free mode
    float process (const LfoParams&, int n);          // advances n samples, returns 0..1
    float value() const { return out; }
    float riseGain() const { return fade; }     // how far the rise has come, 0..1 (already applied to the output)
    float phaseNow() const { return readPos; }  // 0..1, for the UI playhead
private:
    float read (const LfoParams&);
    double sr = 44100, phase = 0, age = 0; float out = 0, readPos = 0, fade = 1;
};
}
