#pragma once
// Patch data that is not a host parameter: modulation slots and drawn LFO curves.
// The message thread writes, the audio thread reads. Every shared value is a relaxed atomic.
#include <array>
#include <atomic>
#include <vector>
#include "Params.h"

namespace tw
{
struct ModSlot
{
    std::atomic<int> src { srcNone }, dst { -1 };
    std::atomic<int> aux { srcNone };     // optional second source, 0..1, that scales the amount
    std::atomic<float> amount { 0.0f };   // -1..1, in normalised parameter units
    std::atomic<bool> bipolar { false };  // false: source 0..1, true: source remapped to -1..1
    void set (int s, int d, float a, bool bi, int x = srcNone) { dst = -1; src = s; amount = a; bipolar = bi; aux = x; dst = d; }
    void clear() { set (srcNone, -1, 0.0f, false); }
    bool used() const { return src.load() != srcNone && dst.load() >= 0; }
};

struct LfoPoint { float x, y, curve; }; // x,y in 0..1; curve -1..1 bends the segment that STARTS here (0 = straight)

// One LFO cycle. Points are message-thread only and sorted by x, first at x=0 and last at x=1.
class LfoCurve
{
public:
    static constexpr int tableSize = 512;
    LfoCurve() { setPoints ({ { 0, 0, 0 }, { 0.5f, 1, 0 }, { 1, 0, 0 } }); }
    const std::vector<LfoPoint>& points() const { return pts; }
    void setPoints (std::vector<LfoPoint> p)
    {
        if (p.size() < 2) return;
        std::stable_sort (p.begin(), p.end(), [] (auto& a, auto& b) { return a.x < b.x; });
        p.front().x = 0.0f; p.back().x = 1.0f;
        pts = std::move (p);
        for (int i = 0; i <= tableSize; ++i) table[(size_t) i].store (evaluate ((float) i / tableSize), std::memory_order_relaxed);
    }
    float evaluate (float x) const // message thread
    {
        size_t i = 0;
        while (i + 2 < pts.size() && x >= pts[i + 1].x) ++i;
        const auto &a = pts[i], &b = pts[i + 1];
        const float w = b.x - a.x;
        float t = w > 1.0e-6f ? std::clamp ((x - a.x) / w, 0.0f, 1.0f) : 1.0f;
        if (a.curve != 0.0f) t = std::pow (t, std::pow (2.0f, a.curve * 4.0f));
        return a.y + (b.y - a.y) * t;
    }
    float lookup (float phase) const // any thread, phase 0..1, returns 0..1
    {
        const float f = std::clamp (phase, 0.0f, 1.0f) * tableSize;
        const int i = std::min ((int) f, tableSize - 1);
        const float a = table[(size_t) i].load (std::memory_order_relaxed), b = table[(size_t) i + 1].load (std::memory_order_relaxed);
        return a + (b - a) * (f - (float) i);
    }
private:
    std::vector<LfoPoint> pts;
    std::array<std::atomic<float>, tableSize + 1> table {};
};

// Order of the effects, first to last. One atomic word, so the audio thread never sees a half-changed order.
class FxOrder
{
public:
    using Order = std::array<int, NumFx>;
    FxOrder() { reset(); }
    void reset() { Order o; for (int i = 0; i < NumFx; ++i) o[(size_t) i] = i; set (o); }
    void set (const Order& o) // ignored unless it is a permutation of all effects
    {
        uint64_t w = 0; uint32_t seen = 0;
        for (int i = 0; i < NumFx; ++i) { if (o[(size_t) i] < 0 || o[(size_t) i] >= NumFx) return; seen |= 1u << o[(size_t) i]; w |= (uint64_t) o[(size_t) i] << (4 * i); }
        if (seen == (1u << NumFx) - 1) word = w;
    }
    Order get() const { const auto w = word.load (std::memory_order_relaxed); Order o; for (int i = 0; i < NumFx; ++i) o[(size_t) i] = (int) ((w >> (4 * i)) & 15); return o; }
private:
    std::atomic<uint64_t> word { 0 };
};

struct Patch
{
    static constexpr int numSlots = 32;
    std::array<ModSlot, numSlots> mods;
    std::array<LfoCurve, numLfos> lfos;
    FxOrder fxOrder;

    // Message thread. Adds a routing, or changes the amount of an existing one. Returns the slot, or -1 when full.
    int connect (int src, int dst, float amount, bool bipolar)
    {
        if (src <= srcNone || src >= NumModSrcs || ! isModulatable (dst)) return -1;
        int freeSlot = -1;
        for (int i = 0; i < numSlots; ++i)
        {
            auto& m = mods[(size_t) i];
            if (m.used() && m.src == src && m.dst == dst) { m.amount = amount; m.bipolar = bipolar; return i; }
            if (! m.used() && freeSlot < 0) freeSlot = i;
        }
        if (freeSlot >= 0) mods[(size_t) freeSlot].set (src, dst, amount, bipolar);
        return freeSlot;
    }
    void reset()
    {
        fxOrder.reset();
        for (auto& m : mods) m.clear();
        for (auto& l : lfos) l.setPoints ({ { 0, 0, 0 }, { 0.5f, 1, 0 }, { 1, 0, 0 } });
    }
};
}
