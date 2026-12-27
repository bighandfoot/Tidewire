#pragma once
// Small helpers shared by Filter.cpp and Effects.cpp.
#include <algorithm>
#include <bit>
#include <cmath>
#include <vector>

namespace tw::util
{
inline constexpr float pi = 3.14159265358979f;

inline float fastTanh (float x) // rational approximation, exact at the clamp points
{
    x = std::clamp (x, -3.0f, 3.0f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// Linear up to +-4, then bends towards +-8. Keeps feedback loops bounded without touching normal levels.
inline float limit (float x)
{
    if (x > 4.0f)  return 4.0f + 4.0f * fastTanh ((x - 4.0f) * 0.25f);
    if (x < -4.0f) return -4.0f + 4.0f * fastTanh ((x + 4.0f) * 0.25f);
    return x;
}

// Third-order Lagrange weights for a read between tap 1 and tap 2 of four. The gain never exceeds 1.
inline void lagrange (float f, float (&c)[4])
{
    const float a = f + 1.0f, b = f - 1.0f, d = f - 2.0f;
    c[0] = -f * b * d / 6.0f; c[1] = a * b * d * 0.5f; c[2] = -a * f * d * 0.5f; c[3] = a * f * b / 6.0f;
}

// Fractional delay. Read before write: read (1) is the last sample written. reset() is instant whatever the length.
class DelayLine
{
public:
    void prepare (int maxDelay) { b.assign (std::bit_ceil ((size_t) maxDelay + 8), 0.0f); mask = (int) b.size() - 1; w = valid = 0; }
    void reset() { valid = 0; }
    void write (float x) { b[(size_t) w] = x; w = (w + 1) & mask; if (valid <= mask) ++valid; }
    float at (int d) const { return d <= valid ? b[(size_t) ((w - d) & mask)] : 0.0f; }
    float read (float d) const // d >= 2
    {
        const int i = (int) d;
        if (i > valid) return 0.0f;
        float c[4]; lagrange (d - (float) i, c);
        return c[0] * at (i - 1) + c[1] * at (i) + c[2] * at (i + 1) + c[3] * at (i + 2);
    }
private:
    std::vector<float> b; int mask = 0, w = 0, valid = 0;
};

// Straight line from the previous target to the new one over a block. The first target after reset() is taken at once.
struct Ramp
{
    float v = 0, d = 0; bool snap = true;
    void reset() { snap = true; }
    void to (float target, int n) { if (snap) { v = target; d = 0; snap = false; } else d = (target - v) / (float) n; }
    float next() { return v += d; }
};
}
