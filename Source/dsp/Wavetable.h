#pragma once
#include <memory>
#include <string>
#include <vector>
#include "FactoryTables.h"

namespace tw
{
// Immutable once built. Building allocates and runs FFTs: message/background thread only.
class Wavetable
{
public:
    static constexpr int frameSize = 2048, maxFrames = 256, numMips = 11;
    std::string name;
    int numFrames() const { return frames; }
    // Band-limited copy. Mip m keeps at most (frameSize/2 >> m) harmonics. Points at frameSize samples plus
    // guard samples: index -1 and frameSize .. frameSize+2 are readable (wrapped) for 4-point interpolation.
    const float* frame (int mip, int f) const { return data.data() + ((size_t) (mip * frames + f)) * stride + 1; }

    static std::shared_ptr<const Wavetable> fromFrames (std::string name, const std::vector<std::vector<float>>& frames);
    // Slices audio into single cycles. frameLen 0 = 2048 if the length divides evenly, otherwise the best guess.
    static std::shared_ptr<const Wavetable> fromAudio (std::string name, const float* mono, int numSamples, int frameLen = 0);
private:
    static constexpr size_t stride = frameSize + 4;
    int frames = 0;
    std::vector<float> data;
};
using WavetablePtr = std::shared_ptr<const Wavetable>;

// Factory tables, all generated from maths at run time. Built on first use and cached (thread-safe, not real-time safe).
namespace factory
{
    inline int numTables() { return NumTables; }
    const char* tableName (int index);
    const char* tableCategory (int index);
    WavetablePtr table (int index); // index is clamped
}
}
