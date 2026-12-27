#include "Wavetable.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <functional>
#include <mutex>
#include <juce_dsp/juce_dsp.h>

namespace tw
{
namespace
{
constexpr int N = Wavetable::frameSize;
constexpr int H = N / 2;           // harmonics 1 .. H-1 are usable
constexpr double twoPi = 6.283185307179586;
using Frame = std::vector<float>;
using Frames = std::vector<Frame>;

const juce::dsp::FFT& fft() { static const juce::dsp::FFT f (11); return f; }

// 4-point, 3rd-order Hermite read from a plain array with clamped ends.
float readClamped (const float* x, int num, double pos)
{
    const int i = (int) std::floor (pos);
    const float f = (float) (pos - i);
    auto at = [&] (int k) { return x[std::clamp (k, 0, num - 1)]; };
    const float a = at (i - 1), b = at (i), c = at (i + 1), d = at (i + 2);
    const float c1 = 0.5f * (c - a), c2 = a - 2.5f * b + 2.0f * c - 0.5f * d, c3 = 0.5f * (d - a) + 1.5f * (b - c);
    return ((c3 * f + c2) * f + c1) * f + b;
}

// Period of a pitched recording in samples (cumulative-mean normalised difference), or 0 if it is not periodic.
double estimatePeriod (const float* x, int num)
{
    const int window = std::min (4096, num / 2), maxLag = std::min (4096, num - window - 1), minLag = 16;
    if (maxLag <= minLag + 2) return 0;
    const int start = std::min ((num - window - maxLag) / 4, num - window - maxLag - 1);
    const float* s = x + std::max (0, start);
    std::vector<double> d ((size_t) maxLag + 1, 1.0);
    double sum = 0;
    for (int lag = 1; lag <= maxLag; ++lag)
    {
        double e = 0;
        for (int i = 0; i < window; ++i) { const double v = s[i] - s[i + lag]; e += v * v; }
        sum += e;
        d[(size_t) lag] = sum > 0 ? e * lag / sum : 1.0;
    }
    for (int lag = minLag; lag < maxLag; ++lag)
    {
        if (d[(size_t) lag] > 0.15) continue;
        while (lag + 1 < maxLag && d[(size_t) lag + 1] < d[(size_t) lag]) ++lag;
        const double a = d[(size_t) lag - 1], b = d[(size_t) lag], c = d[(size_t) lag + 1], den = a - 2 * b + c;
        return lag + (den > 1.0e-12 ? std::clamp (0.5 * (a - c) / den, -0.5, 0.5) : 0.0);
    }
    return 0;
}
}

std::shared_ptr<const Wavetable> Wavetable::fromFrames (std::string n, const std::vector<std::vector<float>>& in)
{
    auto t = std::make_shared<Wavetable>();
    t->name = std::move (n);
    t->frames = std::clamp ((int) in.size(), 1, maxFrames);
    t->data.assign ((size_t) (numMips * t->frames) * stride, 0.0f);
    std::vector<float> spec ((size_t) N * 2), work ((size_t) N * 2);

    for (int f = 0; f < t->frames && f < (int) in.size(); ++f)
    {
        std::fill (spec.begin(), spec.end(), 0.0f);
        const auto& src = in[(size_t) f];
        for (size_t i = 0; i < std::min (src.size(), (size_t) N); ++i) spec[i] = std::isfinite (src[i]) ? src[i] : 0.0f;
        fft().performRealOnlyForwardTransform (spec.data(), true);
        spec[0] = spec[1] = 0.0f; // DC
        for (int m = 0; m < numMips; ++m)
        {
            const int top = std::min (H >> m, H - 1); // highest harmonic kept
            std::fill (work.begin(), work.end(), 0.0f);
            std::copy_n (spec.begin(), 2 * (top + 1), work.begin());
            for (int h = 1; h <= top; ++h) { work[(size_t) (2 * (N - h))] = work[(size_t) (2 * h)]; work[(size_t) (2 * (N - h) + 1)] = -work[(size_t) (2 * h + 1)]; }
            fft().performRealOnlyInverseTransform (work.data());
            float* out = t->data.data() + (size_t) (m * t->frames + f) * stride + 1;
            std::copy_n (work.begin(), N, out);
        }
    }

    // One gain for the whole table, and only ever downwards: relative frame levels and edited frames stay as they were.
    float peak = 0;
    for (int f = 0; f < t->frames; ++f) for (int i = 0; i < N; ++i) peak = std::max (peak, std::abs (t->frame (0, f)[i]));
    const float gain = peak > 1.0f ? 1.0f / peak : 1.0f;
    for (int k = 0; k < numMips * t->frames; ++k)
    {
        float* x = t->data.data() + (size_t) k * stride + 1;
        if (gain != 1.0f) for (int i = 0; i < N; ++i) x[i] *= gain;
        x[-1] = x[N - 1]; x[N] = x[0]; x[N + 1] = x[1]; x[N + 2] = x[2];
    }
    return t;
}

std::shared_ptr<const Wavetable> Wavetable::fromAudio (std::string n, const float* x, int num, int frameLen)
{
    Frames out;
    if (x == nullptr || num <= 0) { out.emplace_back ((size_t) N, 0.0f); return fromFrames (std::move (n), out); }

    double period = frameLen;
    bool estimated = false;
    if (frameLen <= 0)
    {
        if (num % N == 0) period = N;
        else if (num < N) period = num;                 // a short file is one cycle
        else
        {
            period = estimatePeriod (x, num);
            estimated = period > 0;
            if (! estimated) period = N;
        }
    }
    period = std::min (period, (double) num);

    const int cycles = std::max (1, (int) std::floor ((num + 0.5) / period)), count = std::min (cycles, maxFrames);
    for (int f = 0; f < count; ++f)
    {
        const int cycle = count == cycles ? f : (int) ((juce::int64) f * (cycles - 1) / std::max (1, count - 1));
        const double start = cycle * period;
        Frame fr ((size_t) N);
        if (period == N) std::copy_n (x + (int) start, N, fr.begin());
        else for (int i = 0; i < N; ++i) fr[(size_t) i] = readClamped (x, num, start + period * i / N);
        if (estimated) // the ends of a cycle cut from a recording never quite meet: tilt the difference away
        {
            const float gap = readClamped (x, num, start + period) - fr[0];
            for (int i = 0; i < N; ++i) fr[(size_t) i] -= gap * ((float) i / N - 0.5f);
        }
        out.push_back (std::move (fr));
    }
    return fromFrames (std::move (n), out);
}

// ------------------------------------------------------------------------------------------------------------------
namespace
{
double smooth (double x) { x = std::clamp (x, 0.0, 1.0); return x * x * (3 - 2 * x); }
double mix (double a, double b, double t) { return a + (b - a) * t; }
double fract (double x) { return x - std::floor (x); }
double tri (double x) { x = fract (x + 0.25); return 1 - 4 * std::abs (x - 0.5); } // starts at 0, rising
double noiseAt (int seed, int k) // repeatable, 0..1
{
    uint32_t h = (uint32_t) k * 0x9E3779B1u ^ (uint32_t) seed * 0x85EBCA77u;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
    return h / 4294967296.0;
}
bool isPrime (int n) { if (n < 2) return false; for (int i = 2; i * i <= n; ++i) if (n % i == 0) return false; return true; }

Frames shape (int count, const std::function<double (double t, double x)>& fn) // waveform value at phase x
{
    Frames r;
    for (int f = 0; f < count; ++f)
    {
        const double t = count > 1 ? (double) f / (count - 1) : 0.0;
        Frame y ((size_t) N);
        for (int i = 0; i < N; ++i) y[(size_t) i] = (float) fn (t, (double) i / N);
        r.push_back (std::move (y));
    }
    return r;
}

struct Partial { double amp, phase = 0; }; // phase in cycles, relative to a sine
Frames partials (int count, int top, const std::function<Partial (double t, int h)>& fn)
{
    Frames r;
    std::vector<float> w ((size_t) N * 2);
    for (int f = 0; f < count; ++f)
    {
        const double t = count > 1 ? (double) f / (count - 1) : 0.0;
        std::fill (w.begin(), w.end(), 0.0f);
        for (int h = 1; h <= std::min (top, H - 1); ++h)
        {
            const auto p = fn (t, h);
            const float re = (float) (p.amp * H * std::sin (twoPi * p.phase)), im = (float) (-p.amp * H * std::cos (twoPi * p.phase));
            w[(size_t) (2 * h)] = re; w[(size_t) (2 * h + 1)] = im;
            w[(size_t) (2 * (N - h))] = re; w[(size_t) (2 * (N - h) + 1)] = -im;
        }
        fft().performRealOnlyInverseTransform (w.data());
        r.emplace_back (w.begin(), w.begin() + N);
    }
    return r;
}

Frames filtered (Frames in, const std::function<double (double t, int h)>& gain) // zero-phase harmonic gains
{
    std::vector<float> w ((size_t) N * 2);
    for (size_t f = 0; f < in.size(); ++f)
    {
        const double t = in.size() > 1 ? (double) f / (double) (in.size() - 1) : 0.0;
        std::fill (w.begin(), w.end(), 0.0f);
        std::copy (in[f].begin(), in[f].end(), w.begin());
        fft().performRealOnlyForwardTransform (w.data());
        w[0] = w[1] = w[(size_t) N] = w[(size_t) N + 1] = 0;
        for (int h = 1; h < H; ++h)
        {
            const float g = (float) gain (t, h);
            w[(size_t) (2 * h)] *= g; w[(size_t) (2 * h + 1)] *= g;
            w[(size_t) (2 * (N - h))] = w[(size_t) (2 * h)]; w[(size_t) (2 * (N - h) + 1)] = -w[(size_t) (2 * h + 1)];
        }
        fft().performRealOnlyInverseTransform (w.data());
        std::copy_n (w.begin(), N, in[f].begin());
    }
    return in;
}

double bump (double x, double centre, double width) { const double d = (x - centre) / width; return std::exp (-d * d); }
double octaveBump (double h, double centre, double octaves) { return bump (std::log2 (h), std::log2 (centre), octaves); }

// Rough average formant positions in Hz for A E I O U, heard as if the cycle were played at 110 Hz.
struct Vowel { double f[3], g[3]; };
constexpr Vowel vowels[5] = { { { 780, 1180, 2700 }, { 1, 0.6, 0.25 } }, { { 430, 1850, 2550 }, { 1, 0.5, 0.3 } }, { { 290, 2250, 3000 }, { 1, 0.4, 0.3 } },
                              { { 470, 840, 2600 }, { 1, 0.55, 0.12 } }, { { 330, 700, 2400 }, { 1, 0.35, 0.08 } } };
double vowelGain (const int* seq, int num, double t, double h, double scale, double bandwidth)
{
    const double x = std::clamp (t, 0.0, 1.0) * (num - 1);
    const int i = std::min ((int) x, num - 2);
    const double m = smooth (x - i), hz = h * 110.0 / scale;
    const auto &a = vowels[seq[i]], &b = vowels[seq[i + 1]];
    double g = 0.02;
    for (int k = 0; k < 3; ++k)
    {
        const double c = a.f[k] * std::pow (b.f[k] / a.f[k], m), bw = bandwidth * (60 + 0.06 * c), d = (hz - c) / bw;
        g += mix (a.g[k], b.g[k], m) / (1 + d * d);
    }
    return g;
}

Frames build (int id)
{
    switch (id)
    {
        case tSineSaw: return partials (48, H, [] (double t, int h) { return Partial { (h == 1 ? 1.0 : smooth (t * 11 - std::log2 (h)) / h) }; });
        case tFour: return partials (49, H, [] (double t, int h)
        {
            const double odd = h & 1, sine = h == 1, triangle = odd * ((h / 2) & 1 ? -1.0 : 1.0) * 0.81 / ((double) h * h), saw = 0.6 / h, square = odd * 1.1 / h;
            const double c[4] = { sine, triangle, saw, square }, x = t * 3; const int i = std::min ((int) x, 2);
            return Partial { mix (c[i], c[i + 1], x - i) };
        });
        case tPulse: return partials (48, H, [] (double t, int h) { const double d = 0.5 * std::pow (0.05, t); return Partial { std::sin (twoPi * 0.5 * h * d) / h, 0.25 }; });
        case tClimb: return partials (64, 48, [] (double t, int h) { return Partial { 0.4 * (h == 1) + bump (h, 1 + t * 31, 0.75) }; });
        case tOddEven: return partials (32, H, [] (double t, int h) { return Partial { h == 1 ? 1.0 : ((h & 1) ? 1 - t : t) / h * 1.2 }; });
        case tOctaves: return partials (48, 256, [] (double t, int h)
        {
            const int k = (int) std::lround (std::log2 (h));
            return Partial { (1 << k) == h ? std::pow (0.82, k) * smooth (t * 8 - k + 1) : 0.0 };
        });
        case tFifths: return partials (32, 512, [] (double t, int h)
        {
            const double saw = (h == 1 ? 1.0 : 1 - 0.75 * t) / h, fifth = h % 3 == 0 ? 2.6 * t / h : 0.0, twelfth = h % 6 == 0 ? 2.0 * t * t / h : 0.0;
            return Partial { saw + fifth + twelfth };
        });
        case tOrgan: return partials (32, 16, [] (double t, int h)
        {
            static constexpr int bars[9] = { 1, 2, 3, 4, 6, 8, 10, 12, 16 };
            static constexpr double reg[4][9] = { { 1, 0.35, 0.1, 0, 0, 0, 0, 0, 0 }, { 1, 0.7, 0.7, 0.15, 0, 0.1, 0, 0, 0 },
                                                  { 1, 0.6, 0.5, 0.6, 0.3, 0.5, 0.1, 0.1, 0.3 }, { 1, 0.9, 0.9, 0.85, 0.75, 0.8, 0.6, 0.6, 0.75 } };
            const double x = t * 3; const int i = std::min ((int) x, 2);
            for (int b = 0; b < 9; ++b) if (bars[b] == h) return Partial { mix (reg[i][b], reg[i + 1][b], x - i) };
            return Partial { 0.0 };
        });

        case tFmSoft:  return shape (48, [] (double t, double x) { return std::sin (twoPi * x + 3.0 * t * std::sin (twoPi * x)); });
        case tFmHard:  return shape (64, [] (double t, double x) { return std::sin (twoPi * x + 7.0 * t * std::sin (2 * twoPi * x) + 4.5 * t * t * std::sin (3 * twoPi * x)); });
        case tFmGlass: return shape (48, [] (double t, double x) { return std::sin (twoPi * x + 2.4 * t * std::sin (7 * twoPi * x)); });
        case tSteps:   return shape (61, [] (double t, double x)
        {
            const double s = std::sin (twoPi * (x + 0.5 / N)), at = t * 5; const int i = std::min ((int) at, 4); // 64 levels, halved five times
            auto stepped = [s] (int k) { const double l = 32 >> k; return (std::floor (s * l) + 0.5) / l; };
            return mix (stepped (i), stepped (i + 1), at - i);
        });
        case tFold:    return shape (64, [] (double t, double x) { return std::sin (0.25 * twoPi * (1 + 8 * t) * std::sin (twoPi * x)); });
        case tCrease:  return shape (64, [] (double t, double x) { return tri (0.25 * ((1 + 6 * t) * tri (x) + 0.9 * t)); });
        case tPhaseBend: return shape (48, [] (double t, double x)
        {
            const double d = 0.5 * std::pow (0.05, t);
            return -std::cos (twoPi * (x < d ? 0.5 * x / d : 0.5 + 0.5 * (x - d) / (1 - d)));
        });
        case tSyncSaw:  return shape (64, [] (double t, double x) { return 1 - 2 * fract (x * (1 + 5 * t)); });
        case tSyncSine: return shape (64, [] (double t, double x) { return std::sin (twoPi * x * (1 + 9 * t)) * (0.5 + 0.5 * std::cos (0.5 * twoPi * x)); });
        case tLogic: return shape (57, [] (double t, double x)
        {
            const int a = (int) (x * 256), i = std::min ((int) (t * 14), 13); // 15 bit patterns, cross-faded
            auto pattern = [a] (int m) { const int b = (a * m) & 255; return ((m % 3 == 0 ? (a & b) : m % 3 == 1 ? (a ^ (b >> 1)) : (a | (b >> 2))) & 255) / 127.5 - 1; };
            return mix (pattern (1 + i), pattern (2 + i), t * 14 - i);
        });
        case tRing: return shape (49, [] (double t, double x)
        {
            const double p = 1 + t * 12; const int i = std::min ((int) p, 12);
            return std::sin (twoPi * x) * (0.25 + mix (std::cos (twoPi * i * x), std::cos (twoPi * (i + 1) * x), p - i));
        });

        case tVowels: return partials (64, 128, [] (double t, int h) { static constexpr int s[] = { 0, 1, 2, 3, 4 }; return Partial { vowelGain (s, 5, t, h, 1.0, 1.0) / std::pow (h, 0.45) }; });
        case tThroat: return partials (48, 96, [] (double t, int h) { static constexpr int s[] = { 4, 3, 0 }; return Partial { vowelGain (s, 3, t, h, 0.72, 0.8) / std::pow (h, 0.75) }; });
        case tChoir:  return partials (48, 160, [] (double t, int h)
        {
            static constexpr int s[] = { 4, 3, 0, 1 };
            return Partial { vowelGain (s, 4, t, h, 1.25, 2.2) / std::pow (h, 0.7) * (0.55 + 0.9 * noiseAt (22, h)), noiseAt (23, h) };
        });
        case tTalker: return partials (64, 128, [] (double t, int h) { static constexpr int s[] = { 0, 2, 3, 1, 4, 0, 4, 2, 0 }; return Partial { vowelGain (s, 9, t, h, 0.95, 0.75) / std::pow (h, 0.35) }; });
        case tFormant: return partials (64, 512, [] (double t, int h) { return Partial { (0.35 + 6 * octaveBump (h, 2 * std::pow (45.0, t), 0.22)) / h }; });

        case tGrit: return filtered (shape (64, [] (double t, double x)
            { return std::sin (twoPi * x + (1.2 + 4 * t) * std::sin (2 * twoPi * x + 1.5 * std::sin (twoPi * x)) + 1.4 * t * std::sin (5 * twoPi * x)); }),
            [] (double t, int h) { const double w = 0.5 - 0.5 * std::cos (twoPi * 1.5 * t); return (h == 1 ? 0.9 : 0.25) + 1.8 * octaveBump (h, 4 + 9 * w, 0.4) + 1.2 * octaveBump (h, 30 - 16 * w, 0.3); });
        case tEngine: return partials (64, 64, [] (double t, int h)
        {
            const double beat = std::cos (0.5 * twoPi * (h * (0.13 + 0.22 * t) + t)), cluster = 0.35 + bump (h, 6, 3) + 0.8 * bump (h, 15 + 6 * t, 4);
            return Partial { (h == 1 ? 1.0 : cluster * beat * beat) / std::pow (h, 0.55), 0.31 * noiseAt (26, h) };
        });
        case tRubber: return filtered (shape (64, [] (double t, double x) { return std::sin (0.25 * twoPi * (2 + 4 * t) * std::sin (twoPi * x) + 0.6 * t); }),
            [] (double t, int h) { return (h <= 2 ? 0.8 : 0.18) + 2.2 * octaveBump (h, 3 * std::pow (8.0, 0.5 - 0.5 * std::cos (twoPi * t)), 0.45); });
        case tReese: return partials (64, 512, [] (double t, int h)
        {
            const double turns = h == 1 ? 0.0 : std::floor (noiseAt (28, h) * 5) - 2, notch = std::abs (std::cos (0.5 * twoPi * (h * 0.09 + 2 * t)));
            return Partial { (h == 1 ? 1.0 : 0.2 + 0.95 * notch) / h, turns * t + (h > 1 ? 0.12 * noiseAt (29, h) : 0.0) };
        });
        case tHull: return partials (48, 80, [] (double t, int h)
        {
            if (h <= 3) return Partial { h == 1 ? 1.0 : h == 2 ? 0.25 : 0.12 };
            return Partial { isPrime (h) && h % 4 == 3 ? 1.9 * smooth (t * 1.6 - 0.008 * h) / std::pow (h, 0.75) : 0.0, noiseAt (30, h) };
        });
        case tSiren: return shape (64, [] (double t, double x)
        {
            const double r = 3 + 13 * t, w = std::pow (1 - x, 1.2);
            return std::tanh ((1.2 + 3 * t) * (std::sin (twoPi * r * x) * w + 0.35 * std::sin (2 * twoPi * r * x) * w * w * t + 0.45 * std::sin (twoPi * x)));
        });

        case tComb: return partials (64, 512, [] (double t, int h) { const double c = std::cos (0.5 * twoPi * (h - 1) / (2 * std::pow (16.0, t))); return Partial { (0.04 + c * c) / h }; });
        case tNotch: return partials (64, 512, [] (double t, int h)
        {
            const double up = 2 * std::pow (60.0, t), down = 2 * std::pow (60.0, 1 - t);
            return Partial { (1 - 0.98 * octaveBump (h, up, 0.45)) * (1 - 0.98 * octaveBump (h, down, 0.45)) / h };
        });
        case tBand: return partials (64, 512, [] (double t, int h) { return Partial { 0.3 * (h == 1) + octaveBump (h, 1.5 * std::pow (90.0, t), 0.28) / std::sqrt (h) * std::sqrt (1.5 * std::pow (90.0, t)) * 0.5, 0.5 * noiseAt (33, h) }; });
        case tSheet: return partials (48, 200, [] (double t, int h)
        {
            if (h == 1) return Partial { 0.8 };
            return Partial { isPrime (h) ? (0.3 + 0.7 * noiseAt (34, h)) * std::pow (h, -1.1 + 0.8 * t) : 0.0, noiseAt (35, h) };
        });
        case tScatter: return partials (64, 128, [] (double t, int h)
        {
            const double x = t * 7; const int i = std::min ((int) x, 6);
            auto a = [h] (int k) { return std::pow (noiseAt (40 + k, h), 4.0); };
            return Partial { (h == 1 ? 0.7 : mix (a (i), a (i + 1), smooth (x - i))) / std::pow (h, 0.4), noiseAt (36, h) };
        });
        case tTilt: return partials (48, H, [] (double t, int h) { return Partial { std::pow (h, -3.2 + 2.6 * t), h > 1 ? noiseAt (37, h) : 0.0 }; });
        case tStretch:
        {
            Frames r;
            for (int f = 0; f < 64; ++f)
            {
                std::array<double, 257> a {};
                for (int k = 1; k <= 28; ++k)
                {
                    const double at = 1 + (k - 1) * (1 + 6.0 * f / 63); const int i = (int) at;
                    if (i + 1 <= 256) { a[(size_t) i] += (1 - at + i) / std::pow (k, 0.9); a[(size_t) i + 1] += (at - i) / std::pow (k, 0.9); }
                }
                r.push_back (partials (1, 256, [&] (double, int h) { return Partial { a[(size_t) h], h > 1 ? 0.4 * noiseAt (38, h) : 0.0 }; })[0]);
            }
            return r;
        }

        case tString: return partials (48, 300, [] (double t, int h) { return Partial { std::sin (0.5 * twoPi * h * 0.23) / h * std::exp (-(h - 1) * 0.35 * t * t) }; });
        case tReed: return partials (48, 200, [] (double t, int h)
        {
            const double body = 1 / (1 + std::pow (h / (4 + 26 * t), 3.0));
            return Partial { ((h & 1) ? 1.0 : 0.06 + 0.3 * t) / std::pow (h, 0.75) * body * (1 + 0.8 * octaveBump (h, 9, 0.4) * t) };
        });
        case tBrass: return partials (48, 256, [] (double t, int h)
        {
            const double cut = 1.6 * std::pow (28.0, t);
            return Partial { std::pow (h, -0.65) / (1 + std::pow (h / cut, 3.0)) * (1 + 0.7 * octaveBump (h, 5, 0.6)), 0.03 * h * (1 - t) / (1 + 0.1 * h) };
        });
        case tBell: return partials (48, 64, [] (double t, int h)
        {
            static constexpr int at[] = { 1, 2, 3, 5, 7, 9, 13, 18, 24, 31, 41, 53 };
            static constexpr double lv[] = { 0.55, 1, 0.65, 0.8, 0.45, 0.55, 0.45, 0.4, 0.35, 0.3, 0.25, 0.2 };
            for (int k = 0; k < 12; ++k) if (at[k] == h) return Partial { lv[k] * std::exp (-t * k * 0.75) * (k == 0 ? 1 + t : 1.0), noiseAt (41, h) };
            return Partial { 0.0 };
        });
        case tPipe: return partials (48, 48, [] (double t, int h)
        {
            const double body[6] = { 1 - 0.55 * t, 0.06 + 0.9 * t, 0.09 + 0.25 * t, 0.02 + 0.3 * t, 0.015 + 0.08 * t, 0.01 + 0.12 * t };
            return Partial { h <= 6 ? body[h - 1] : 0.012 * (0.4 + t) * noiseAt (42, h), h <= 6 ? 0.0 : noiseAt (43, h) };
        });
        default: // tStruck
            return partials (48, 256, [] (double t, int h) { return Partial { (std::sin (0.5 * twoPi * h / 7.3) + 0.03) / std::pow (h, 0.85) * std::exp (-(h - 1) * (0.015 + 0.22 * t)) }; });
    }
}

// Even out loudness between frames (half way between equal peak and equal power), then scale the table to a peak of 1.
void level (Frames& fr)
{
    float top = 0;
    for (auto& f : fr)
    {
        double mean = 0, power = 0, peak = 0;
        for (float v : f) mean += v;
        mean /= N;
        for (float v : f) { const double d = v - mean; power += d * d; peak = std::max (peak, std::abs (d)); }
        const double rms = std::sqrt (power / N), g = peak > 1.0e-9 ? 1.0 / std::sqrt (peak * rms) : 0.0;
        for (float& v : f) { v = (float) ((v - mean) * g); top = std::max (top, std::abs (v)); }
    }
    if (top > 0) for (auto& f : fr) for (float& v : f) v /= top;
}
}

namespace factory
{
#define X(id, name, category, what) name,
    static const char* const names[] = { TW_TABLES(X) };
#undef X
#define X(id, name, category, what) category,
    static const char* const categories[] = { TW_TABLES(X) };
#undef X
    const char* tableName (int i) { return names[std::clamp (i, 0, NumTables - 1)]; }
    const char* tableCategory (int i) { return categories[std::clamp (i, 0, NumTables - 1)]; }

    // The most recent tables stay in memory; older ones live only as long as something still plays them.
    WavetablePtr table (int index)
    {
        static std::mutex mutex;
        static std::array<std::weak_ptr<const Wavetable>, NumTables> known;
        static std::deque<WavetablePtr> recent;
        index = std::clamp (index, 0, NumTables - 1);
        const std::lock_guard lock (mutex);
        auto t = known[(size_t) index].lock();
        if (t == nullptr)
        {
            auto fr = build (index);
            level (fr);
            t = Wavetable::fromFrames (names[index], fr);
            known[(size_t) index] = t;
        }
        std::erase (recent, t);
        recent.push_front (t);
        if (recent.size() > 8) recent.pop_back();
        return t;
    }
}
}
