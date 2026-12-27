#include "Filter.h"
#include "DspUtil.h"
#include <complex>
#include <cstring>

namespace tw
{
using namespace util;
namespace
{
enum Type { Low12, Low24, Ladder, High12, High24, Band12, Band24, Notch, Peak, CombPlus, CombMinus, Vowel, Phase, NumTypes };
constexpr int numCoefs = 8, phaseStages = 6;

// Average formant centres, ordered dark to bright so that raising the cutoff opens the mouth: U O A E I.
constexpr float formantHz[5][3]   = { { 300, 870, 2240 }, { 570, 840, 2410 }, { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 } };
constexpr float formantGain[5][3] = { { 1.0f, 0.45f, 0.12f }, { 1.0f, 0.7f, 0.2f }, { 1.0f, 0.8f, 0.35f }, { 1.0f, 0.65f, 0.45f }, { 1.0f, 0.5f, 0.45f } };

float expMap (float from, float to, float x) { return from * std::pow (to / from, x); }
float warp (float hz, double sr) { return std::tan (pi * std::min (hz / (float) sr, 0.49f)); }

// Everything a type needs, in a form that can be ramped linearly. Shared by the audio loop and the response curve.
void design (int type, float hz, float reso, double sr, float (&c)[numCoefs])
{
    std::fill (std::begin (c), std::end (c), 0.0f);
    hz = std::clamp (hz, 20.0f, 20000.0f); reso = std::clamp (reso, 0.0f, 1.0f);
    const float g = warp (hz, sr);
    switch (type)
    {
        case Low12: case High12: c[0] = g; c[1] = 1.0f / expMap (0.7071f, 22.0f, reso); break;
        case Low24: case High24: c[0] = g; c[1] = 1.0f / 0.5412f; c[2] = 1.0f / expMap (1.3066f, 20.0f, reso); break;
        case Band12: { const float q = expMap (0.7071f, 16.0f, reso); c[0] = g; c[1] = 1.0f / q; c[2] = c[1] * std::sqrt (q / 0.7071f); break; }
        case Band24: { const float q = expMap (0.7071f, 9.0f, reso);  c[0] = g; c[1] = 1.0f / q; c[2] = c[1] * c[1] * std::sqrt (q / 0.7071f); break; }
        case Notch: c[0] = g; c[1] = 1.0f / expMap (0.35f, 5.0f, reso); break;
        case Peak:  c[0] = g; c[1] = 1.0f / (0.8f + 3.2f * reso); c[2] = c[1] * (1.0f + 6.0f * reso); break;
        case Ladder: c[0] = g / (1.0f + g); c[1] = 4.05f * reso; c[2] = 1.0f + 0.6f * c[1]; break;
        case CombPlus: case CombMinus:
            c[0] = std::max (2.0f, (float) sr / hz); c[1] = 0.97f * std::sqrt (reso); c[2] = 0.5f * std::sqrt (1.0f - c[1] * c[1]) + 0.05f; break;
        case Vowel:
        {
            const float x = std::clamp (std::log2 (hz / 100.0f) / std::log2 (80.0f), 0.0f, 1.0f) * 4.0f; // 100 Hz .. 8 kHz spans the vowels
            const int i = std::min ((int) x, 3); const float f = x - (float) i;
            for (int k = 0; k < 3; ++k)
            {
                c[k] = warp (formantHz[i][k] * std::pow (formantHz[i + 1][k] / formantHz[i][k], f), sr);
                c[4 + k] = 1.6f * (formantGain[i][k] + f * (formantGain[i + 1][k] - formantGain[i][k]));
            }
            c[3] = 1.0f / expMap (3.0f, 16.0f, reso);
            break;
        }
        default: c[0] = g / (1.0f + g); c[1] = 0.88f * reso; c[2] = 1.0f - 0.65f * c[1]; break;
    }
}

struct Svf // trapezoidal state-variable filter; its energy never grows, whatever g and k do
{
    float a = 0, b = 0;
    struct Out { float lp, bp, hp; };
    Out tick (float x, float g, float k, float d) // d = 1 / (1 + g (g + k))
    {
        const float v1 = (a + g * (x - b)) * d, v2 = b + g * v1;
        a = limit (2.0f * v1 - a); b = limit (2.0f * v2 - b);
        return { v2, v1, x - k * v1 - v2 };
    }
};

struct Core // one filter type at work
{
    int type = -1; bool fresh = true;
    float c[numCoefs] {};
    Svf svf[2][3]; float pole[2][phaseStages] {};
    DelayLine line[2];

    void start (int t)
    {
        type = t; fresh = true;
        for (auto& ch : svf) for (auto& s : ch) s = {};
        std::memset (pole, 0, sizeof (pole));
        for (auto& l : line) l.reset();
    }

    void process (const FilterParams& p, double sr, float* const* io, int n)
    {
        float t[numCoefs], d[numCoefs];
        design (type, p.cutoffHz, p.reso, sr, t);
        if (fresh) { std::copy (std::begin (t), std::end (t), c); fresh = false; }
        for (int i = 0; i < numCoefs; ++i) d[i] = (t[i] - c[i]) / (float) n;
        auto step = [&] { for (int i = 0; i < numCoefs; ++i) c[i] += d[i]; };
        auto den = [] (float g, float k) { return 1.0f / (1.0f + g * (g + k)); };

        auto one = [&] (auto&& pick)
        {
            for (int i = 0; i < n; ++i)
            {
                step(); const float q = den (c[0], c[1]);
                for (int ch = 0; ch < 2; ++ch) io[ch][i] = pick (io[ch][i], svf[ch][0].tick (io[ch][i], c[0], c[1], q));
            }
        };
        auto two = [&] (int second, auto&& pick)
        {
            for (int i = 0; i < n; ++i)
            {
                step(); const float q1 = den (c[0], c[1]), q2 = den (c[0], c[second]);
                for (int ch = 0; ch < 2; ++ch) io[ch][i] = pick (svf[ch][1].tick (pick (svf[ch][0].tick (io[ch][i], c[0], c[1], q1)), c[0], c[second], q2));
            }
        };

        switch (type)
        {
            case Low12:  one ([] (float, Svf::Out o) { return o.lp; }); break;
            case High12: one ([] (float, Svf::Out o) { return o.hp; }); break;
            case Band12: one ([this] (float, Svf::Out o) { return c[2] * o.bp; }); break;
            case Notch:  one ([this] (float x, Svf::Out o) { return x - c[1] * o.bp; }); break;
            case Peak:   one ([this] (float x, Svf::Out o) { return x + c[2] * o.bp; }); break;
            case Low24:  two (2, [] (Svf::Out o) { return o.lp; }); break;
            case High24: two (2, [] (Svf::Out o) { return o.hp; }); break;
            case Band24:
                two (1, [] (Svf::Out o) { return o.bp; });
                for (int i = 0; i < n; ++i) { const float g = t[2] - d[2] * (float) (n - 1 - i); io[0][i] *= g; io[1][i] *= g; }
                break;
            case Ladder: // four one-pole stages, feedback solved without delay, saturation at the input of the chain
                for (int i = 0; i < n; ++i)
                {
                    step();
                    const float G = c[0], H = 1.0f - G, G2 = G * G, q = 1.0f / (1.0f + c[1] * G2 * G2);
                    for (int ch = 0; ch < 2; ++ch)
                    {
                        auto* s = pole[ch];
                        const float sum = H * (G * (G * (G * s[0] + s[1]) + s[2]) + s[3]);
                        float x = 2.0f * fastTanh (0.5f * (c[2] * io[ch][i] - c[1] * sum) * q);
                        for (int k = 0; k < 4; ++k) { const float v = (x - s[k]) * G; x = v + s[k]; s[k] = x + v; }
                        io[ch][i] = x;
                    }
                }
                break;
            case CombPlus: case CombMinus:
            {
                const float sign = type == CombPlus ? 1.0f : -1.0f;
                for (int i = 0; i < n; ++i)
                {
                    step();
                    for (int ch = 0; ch < 2; ++ch)
                    {
                        const float y = sign * line[ch].read (c[0]), w = limit (io[ch][i] + c[1] * y);
                        line[ch].write (w);
                        io[ch][i] = c[2] * (w + y);
                    }
                }
                break;
            }
            case Vowel:
                for (int i = 0; i < n; ++i)
                {
                    step();
                    float out[2] {};
                    for (int k = 0; k < 3; ++k)
                    {
                        const float q = den (c[k], c[3]), g = c[3] * c[4 + k];
                        for (int ch = 0; ch < 2; ++ch) out[ch] += g * svf[ch][k].tick (io[ch][i], c[k], c[3], q).bp;
                    }
                    io[0][i] = out[0]; io[1][i] = out[1];
                }
                break;
            default: // six first-order all-passes with delay-free feedback, mixed with the input
                for (int i = 0; i < n; ++i)
                {
                    step();
                    const float A = 2.0f * c[0] - 1.0f, B = 2.0f * (1.0f - c[0]), A2 = A * A, q = 1.0f / (1.0f - c[1] * A2 * A2 * A2);
                    for (int ch = 0; ch < 2; ++ch)
                    {
                        auto* s = pole[ch]; const float x = io[ch][i];
                        float sum = 0; for (int k = 0; k < phaseStages; ++k) sum = A * sum + B * s[k];
                        float u = limit ((x + c[1] * sum) * q);
                        for (int k = 0; k < phaseStages; ++k) { const float v = (u - s[k]) * c[0], lp = v + s[k]; s[k] = lp + v; u = 2.0f * lp - u; }
                        io[ch][i] = 0.5f * c[2] * (x + u);
                    }
                }
                break;
        }
        std::copy (std::begin (t), std::end (t), c);
    }
};
}

struct StereoFilter::Impl
{
    double sr = 44100;
    Core core[2]; int now = 0, fade = 0, fadeLen = 1; // while fade > 0, core[1 - now] is on its way out
    Ramp driveGain, mix;
};

StereoFilter::StereoFilter() : impl (std::make_unique<Impl>()) {}
StereoFilter::~StereoFilter() = default;

void StereoFilter::prepare (double s)
{
    impl->sr = s; impl->fadeLen = std::max (1, (int) (0.006 * s));
    for (auto& c : impl->core) for (auto& l : c.line) l.prepare ((int) (s / 20.0) + 4);
    reset();
}

void StereoFilter::reset()
{
    impl->core[0].type = impl->core[1].type = -1; impl->fade = 0;
    impl->driveGain.reset(); impl->mix.reset();
}

void StereoFilter::process (const FilterParams& p, float* L, float* R, int n)
{
    auto& m = *impl;
    const int type = std::clamp (p.type, 0, (int) NumTypes - 1);
    if (m.core[m.now].type < 0) m.core[m.now].start (type);
    else if (type != m.core[m.now].type && m.fade == 0) { m.now = 1 - m.now; m.core[m.now].start (type); m.fade = m.fadeLen; }

    // Saturation is level-matched at half scale. As the gain goes to 0 the formula turns into a plain wire.
    const float gain = 14.0f * p.drive * std::sqrt (std::max (p.drive, 0.0f));
    const bool driven = gain > 1.0e-3f || m.driveGain.v > 1.0e-3f;
    const float g = std::max (gain, 1.0e-3f);
    m.driveGain.to (g, n); m.mix.to (p.mix, n);

    float a[2][32], b[2][32];
    float* pa[2] { a[0], a[1] }; float* pb[2] { b[0], b[1] };
    if (driven) for (int i = 0; i < n; ++i) { const float dg = std::max (m.driveGain.next(), 1.0e-3f), dc = 0.5f / fastTanh (0.5f * dg); a[0][i] = fastTanh (dg * L[i]) * dc; a[1][i] = fastTanh (dg * R[i]) * dc; }
    else { std::copy_n (L, n, a[0]); std::copy_n (R, n, a[1]); m.driveGain.v = g; }

    if (m.fade > 0)
    {
        std::copy_n (a[0], n, b[0]); std::copy_n (a[1], n, b[1]);
        m.core[1 - m.now].process (p, m.sr, pb, n);
    }
    m.core[m.now].process (p, m.sr, pa, n);
    for (int i = 0; i < n && m.fade > 0; ++i, --m.fade)
    {
        const float w = (float) m.fade / (float) m.fadeLen;
        a[0][i] += w * (b[0][i] - a[0][i]); a[1][i] += w * (b[1][i] - a[1][i]);
    }
    for (int i = 0; i < n; ++i) { const float w = m.mix.next(); L[i] += w * (a[0][i] - L[i]); R[i] += w * (a[1][i] - R[i]); }
}

float filterResponseDb (const FilterParams& p, double sr, float hz)
{
    using C = std::complex<double>;
    float c[numCoefs];
    const int type = std::clamp (p.type, 0, (int) NumTypes - 1);
    design (type, p.cutoffHz, p.reso, sr, c);
    hz = std::min (hz, (float) sr * 0.499f);
    const double w = std::tan (3.141592653589793 * hz / sr);
    auto s = [&] (double g) { return C (0, w / g); };
    auto den = [&] (C x, double k) { return 1.0 + k * x + x * x; };
    C h;
    switch (type)
    {
        case Low12:  h = 1.0 / den (s (c[0]), c[1]); break;
        case Low24:  h = 1.0 / (den (s (c[0]), c[1]) * den (s (c[0]), c[2])); break;
        case High12: h = s (c[0]) * s (c[0]) / den (s (c[0]), c[1]); break;
        case High24: h = std::pow (s (c[0]), 4) / (den (s (c[0]), c[1]) * den (s (c[0]), c[2])); break;
        case Band12: h = (double) c[2] * s (c[0]) / den (s (c[0]), c[1]); break;
        case Band24: { const C x = s (c[0]) / den (s (c[0]), c[1]); h = (double) c[2] * x * x; break; }
        case Notch:  h = 1.0 - (double) c[1] * s (c[0]) / den (s (c[0]), c[1]); break;
        case Peak:   h = 1.0 + (double) c[2] * s (c[0]) / den (s (c[0]), c[1]); break;
        case Ladder: { const C x = std::pow (1.0 / (1.0 + s (c[0] / (1.0 - c[0]))), 4); h = (double) c[2] * x / (1.0 + (double) c[1] * x); break; }
        case CombPlus: case CombMinus:
        {
            const int i = (int) c[0]; float k[4]; lagrange (c[0] - (float) i, k);
            C z = 0; for (int t = 0; t < 4; ++t) z += (double) k[t] * std::polar (1.0, -6.283185307179586 * hz / sr * (i - 1 + t));
            if (type == CombMinus) z = -z;
            h = (double) c[2] * (1.0 + z) / (1.0 - (double) c[1] * z); break;
        }
        case Vowel: for (int k = 0; k < 3; ++k) h += (double) (c[3] * c[4 + k]) * s (c[k]) / den (s (c[k]), c[3]); break;
        default:
        {
            const C x = s (c[0] / (1.0 - c[0])), a = std::pow ((1.0 - x) / (1.0 + x), phaseStages);
            h = 0.5 * c[2] * (1.0 + a / (1.0 - (double) c[1] * a)); break;
        }
    }
    h = (1.0 - (double) p.mix) + (double) p.mix * h;
    return (float) (10.0 * std::log10 (std::max (std::norm (h), 1.0e-12)));
}
}
