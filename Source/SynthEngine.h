#pragma once
#include <array>
#include <atomic>
#include <mutex>
#include <juce_audio_basics/juce_audio_basics.h>
#include "Patch.h"
#include "dsp/Oscillator.h"
#include "dsp/Filter.h"
#include "dsp/Modulators.h"
#include "dsp/Effects.h"

namespace tw
{
struct HostInfo { double bpm = 120, ppq = 0; bool playing = false; };

class SynthEngine
{
public:
    static constexpr int chunk = 32, physicalVoices = 32; // more than gVoices allows, so a stolen voice can fade out
    explicit SynthEngine (const Patch& p) : patch (p) {}

    void prepare (double sampleRate);
    void reset() { resetPending = true; }
    void setTable (int osc, WavetablePtr); // message thread
    WavetablePtr getTable (int osc) const; // message thread, for display
    // base: NumParams real values. Overwrites L and R.
    void process (const float* base, const HostInfo&, const juce::MidiBuffer&, float* L, float* R, int n);

    // ---- read by the UI at frame rate ----
    std::array<std::atomic<float>, NumModSrcs> srcMeters {};   // newest voice's sources, 0..1
    std::array<std::atomic<float>, NumParams> liveValues {};   // newest voice's modulated values, real units
    std::array<std::atomic<float>, numLfos> lfoPhases {};
    std::atomic<int> activeVoices { 0 };
    std::atomic<float> peakL { 0 }, peakR { 0 };

private:
    struct Voice
    {
        bool active = false, held = false, sustained = false; int note = -1, fade = -1; // fade: samples left of a steal fade-out
        uint64_t age = 0; float velocity = 0, random = 0, pitch = 60, glideStep = 0, target = 60;
        std::array<WavetableOscillator, numOscs> osc; SubOscillator sub; NoiseSource noise; StereoFilter filter;
        std::array<Envelope, numEnvs> env; std::array<Lfo, numLfos> lfo;
        std::array<float, NumModSrcs> src {}; std::array<float, NumParams> v {}; std::array<float, numLfos> rise { 1, 1, 1, 1 };
        float mono[numOscs][chunk] {};
        bool fresh = false;
    };
    void handleMidi (const juce::MidiMessage&);
    void noteOn (int note, float velocity);
    void noteOff (int note);
    void startVoice (Voice&, int note, float velocity, bool retrigger, float fromPitch);
    void stealIfNeeded();
    void release (Voice&);
    void resolve (const std::array<float, NumModSrcs>& src, const std::array<float, numLfos>& rise, std::array<float, NumParams>& out) const;
    float glideTime (const Voice&) const;
    void renderVoice (Voice&, float* L, float* R, int n);
    void renderChunk (float* L, float* R, int n);
    OscParams oscParams (const Voice&, int osc) const;
    EnvParams envParams (const std::array<float, NumParams>&, int env) const;
    LfoParams lfoParams (const std::array<float, NumParams>&, int lfo) const;

    const Patch& patch;
    double sr = 44100;
    std::array<Voice, physicalVoices> voices;
    std::array<float, NumParams> base {}, globals {};
    std::array<float, numMacros> macroNow {}; // macro knobs without the smoothing in base
    std::array<float, NumModSrcs> lastSrc {};
    std::array<float, numLfos> lastRise { 1, 1, 1, 1 };
    std::array<double, numLfos> freePhase {};
    EffectsRack effects;
    HostInfo host;
    uint64_t ageCounter = 0; uint32_t rng = 0x1234567;
    std::vector<int> heldNotes; float lastPitch = -1, bend = 0, wheel = 0, pressure = 0; bool pedal = false, primed = false;
    float masterGain = 0;
    std::atomic<bool> resetPending { false };

    struct Retained { WavetablePtr table; juce::uint32 retiredAt = 0; };
    mutable std::mutex tableMutex; // message-side only; the audio thread never locks it
    std::vector<Retained> retained;
    std::array<WavetablePtr, numOscs> current;
    std::array<std::atomic<const Wavetable*>, numOscs> pending {}, inUse {};
};
}
