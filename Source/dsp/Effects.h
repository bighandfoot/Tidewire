#pragma once
#include <memory>
#include "../Patch.h"
namespace tw
{
// Runs the effects in the given order. On/off switches and order changes cross-fade (about 10 ms) instead of clicking.
class EffectsRack
{
public:
    EffectsRack(); ~EffectsRack();
    void prepare (double sampleRate); // allocates
    void reset();
    // values: NumParams entries, targets for the end of the block. In place, n <= 32. Never allocates.
    void process (const float* values, const FxOrder::Order& order, double bpm, float* L, float* R, int n);
private:
    struct Impl; std::unique_ptr<Impl> impl;
};
}
