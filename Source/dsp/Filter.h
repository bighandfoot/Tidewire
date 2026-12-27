#pragma once
#include <memory>
namespace tw
{
struct FilterParams { int type = 1; float cutoffHz = 1000, reso = 0, drive = 0, mix = 1; }; // type: order of TW_FILTERS; targets for the end of the block

// One per voice. process() must not allocate; prepare() may. Stable for any cutoff 20..20000 and reso 0..1, even modulated every block.
class StereoFilter
{
public:
    StereoFilter(); ~StereoFilter();
    void prepare (double sampleRate);
    void reset();                                                      // silence state; next process() starts at its targets
    void process (const FilterParams&, float* L, float* R, int n);    // in place, n <= 32
private:
    struct Impl; std::unique_ptr<Impl> impl;
};

// Magnitude in dB of the linear response at freqHz, for the UI curve. Any thread, stateless.
float filterResponseDb (const FilterParams&, double sampleRate, float freqHz);
}
