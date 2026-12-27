#include "Oscillator.h"
#include <algorithm>
#include <cmath>
#include <emmintrin.h>
#include <xmmintrin.h>

namespace tw
{
namespace
{
enum Warp { wOff, wBendUp, wBendDown, wSync, wMirror, wSqueeze, wQuantize, wFm, wAm, wRm };
constexpr double pi = 3.141592653589793;
constexpr float toUnit = 1.0f / 4294967296.0f; // 32-bit phase -> cycles
constexpr int fracBits = 21;                   // 2^32 / 2048 samples per frame
constexpr float fracScale = 1.0f / (float) (1 << fracBits);

float finite (float x, float lo, float hi, float fallback) { return std::isfinite (x) ? std::clamp (x, lo, hi) : fallback; }

// Elliptic half-band as two all-pass chains. Coefficients from the classic closed-form design (Valenzuela & Constantinides).
template <int stages> std::array<float, stages> designHalfband (double transition)
{
    double k = std::tan ((1 - transition * 2) * pi / 4); k *= k;
    const double kk = std::pow (1 - k * k, 0.25), e = 0.5 * (1 - kk) / (1 + kk), e4 = e * e * e * e;
    const double q = e * (1 + e4 * (2 + e4 * (15 + 150 * e4)));
    std::array<float, stages> c {};
    const int order = stages * 2 + 1;
    for (int s = 0; s < stages; ++s)
    {
        double num = 0, den = 0.5;
        for (int i = 0; i < 8; ++i) num += (i & 1 ? -1 : 1) * std::pow (q, i * (i + 1)) * std::sin ((2 * i + 1) * (s + 1) * pi / order);
        for (int i = 1; i < 8; ++i) den += (i & 1 ? -1 : 1) * std::pow (q, i * i) * std::cos (2 * i * (s + 1) * pi / order);
        const double w = num * std::pow (q, 0.25) / den, w2 = w * w, x = std::sqrt ((1 - w2 * k) * (1 - w2 / k)) / (1 + w2);
        c[(size_t) s] = (float) ((1 - x) / (1 + x));
    }
    return c;
}

// Four output samples at a time: blend the four neighbours of each read point between frames (and mips), then Hermite.
template <bool twoFrames, bool twoMips>
void readBlock (const Wavetable& t, int mip, const int* index, const float* frac, const float* framePos, const float* mipMix, float* out, int n)
{
    const int lastPair = std::max (0, t.numFrames() - 2);
    const __m128 half = _mm_set1_ps (0.5f), oneHalf = _mm_set1_ps (1.5f), twoHalf = _mm_set1_ps (2.5f), two = _mm_set1_ps (2.0f);
    for (int g = 0; g < n; g += 4)
    {
        const int f = std::min ((int) framePos[g], lastPair);
        const float *a0 = t.frame (mip, f) - 1, *a1 = twoFrames ? t.frame (mip, f + 1) - 1 : a0;
        const float *b0 = twoMips ? t.frame (mip + 1, f) - 1 : a0, *b1 = twoMips && twoFrames ? t.frame (mip + 1, f + 1) - 1 : b0;
        __m128 r[4];
        for (int k = 0; k < 4; ++k)
        {
            const int i = index[g + k];
            __m128 v = _mm_loadu_ps (a0 + i);
            const __m128 fm = _mm_set1_ps (framePos[g + k] - (float) f);
            if constexpr (twoFrames) v = _mm_add_ps (v, _mm_mul_ps (fm, _mm_sub_ps (_mm_loadu_ps (a1 + i), v)));
            if constexpr (twoMips)
            {
                __m128 u = _mm_loadu_ps (b0 + i);
                if constexpr (twoFrames) u = _mm_add_ps (u, _mm_mul_ps (fm, _mm_sub_ps (_mm_loadu_ps (b1 + i), u)));
                v = _mm_add_ps (v, _mm_mul_ps (_mm_set1_ps (mipMix[g + k]), _mm_sub_ps (u, v)));
            }
            r[k] = v;
        }
        _MM_TRANSPOSE4_PS (r[0], r[1], r[2], r[3]);
        const __m128 x = _mm_loadu_ps (frac + g);
        const __m128 c1 = _mm_mul_ps (half, _mm_sub_ps (r[2], r[0]));
        const __m128 c2 = _mm_sub_ps (_mm_add_ps (r[0], _mm_mul_ps (two, r[2])), _mm_add_ps (_mm_mul_ps (twoHalf, r[1]), _mm_mul_ps (half, r[3])));
        const __m128 c3 = _mm_add_ps (_mm_mul_ps (half, _mm_sub_ps (r[3], r[0])), _mm_mul_ps (oneHalf, _mm_sub_ps (r[1], r[2])));
        _mm_storeu_ps (out + g, _mm_add_ps (_mm_mul_ps (_mm_add_ps (_mm_mul_ps (_mm_add_ps (_mm_mul_ps (c3, x), c2), x), c1), x), r[1]));
    }
}

float readOne (const Wavetable& t, int mip, float framePos, float phase) // linear, for step heights
{
    const int f = std::min ((int) framePos, std::max (0, t.numFrames() - 2)), g = std::min (f + 1, t.numFrames() - 1);
    const float x = phase * (float) Wavetable::frameSize, m = framePos - (float) f;
    const int i = std::min ((int) x, Wavetable::frameSize - 1);
    const float* a = t.frame (mip, f); const float* b = t.frame (mip, g);
    const float u = a[i] + (b[i] - a[i]) * m, v = a[i + 1] + (b[i + 1] - a[i + 1]) * m;
    return u + (v - u) * (x - (float) i);
}

// Continuous mip position: whole numbers are pure mips, and only the last 30 % of each octave cross-fades.
float mipFor (float inc, float maxPartial)
{
    const float x = std::log2 (std::max (inc, 1.0e-7f) * (float) (Wavetable::frameSize / 2) / maxPartial);
    if (x <= -1.0f) return 0.0f;
    const float m = std::ceil (x), f = std::clamp ((x - (m - 1.0f) - 0.7f) / 0.3f, 0.0f, 1.0f);
    return std::clamp (m + f * f * (3 - 2 * f), 0.0f, (float) (Wavetable::numMips - 1));
}
uint32_t nextRandom (uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
}

// ---------------------------------------------------------------------------------------------- wavetable oscillator
void WavetableOscillator::prepare (double s)
{
    sr = s; os = sr < 70000 ? 2 : 1; rate = sr * os;
    // Partials may pass Nyquist as long as they fold back above 20 kHz.
    maxPartial = (float) (std::clamp (rate - 20000.0, 0.5 * rate, 0.9 * rate) / rate);
    fresh = true;
}

void WavetableOscillator::updateLayout (const OscParams& p)
{
    const int u = std::clamp (p.unison, 1, maxUnison);
    const float detune = finite (p.detune, 0, 1, 0), blend = finite (p.blend, 0, 1, 0), width = finite (p.width, 0, 1, 0);
    if (layoutKey[0] == (float) u && layoutKey[1] == detune && layoutKey[2] == blend && layoutKey[3] == width) return;
    if (! fresh && layoutKey[0] != (float) u) { slew = slewLength = (int) (0.015 * sr); for (auto& l : lines) { l.fromL = l.gainL; l.fromR = l.gainR; } }
    layoutKey[0] = (float) u; layoutKey[1] = detune; layoutKey[2] = blend; layoutKey[3] = width;

    // Uneven spacing keeps the voices from lining up again at a regular beat, which is what makes a stack sound static.
    static constexpr float nudge[8] = { 0.0f, 0.07f, -0.11f, 0.05f, 0.09f, -0.06f, 0.10f, -0.04f };
    const float cents = 100.0f * detune * std::sqrt (detune), centre = 1.0f - 0.5f * blend;
    float power = 0;
    std::array<float, maxUnison> weight {}, place {};
    for (int i = 0; i < u; ++i)
    {
        const int pair = std::min (i, u - 1 - i);                         // 0 = outermost
        const float x = u > 1 ? 2.0f * (float) i / (float) (u - 1) - 1.0f : 0.0f, away = std::abs (x), step = 2.0f / (float) std::max (1, u - 1);
        const float spread = away < 0.001f ? 0.0f : std::pow (away, 1.15f) + (pair > 0 ? nudge[pair & 7] * step : 0.0f);
        layout.ratio[(size_t) i] = std::exp2 ((x < 0 ? -spread : spread) * cents / 1200.0f);
        const bool middle = u <= 2 || away < step * 0.75f;
        weight[(size_t) i] = middle ? centre : blend;
        if (u <= 2) weight[(size_t) i] = 1.0f;
        place[(size_t) i] = ((pair & 1) != 0 ? -x : x) * width;           // alternate, so sharp and flat voices sit on both sides
        power += weight[(size_t) i] * weight[(size_t) i];
    }
    const float g = 1.0f / std::sqrt (std::max (power, 1.0e-6f));
    for (int i = 0; i < maxUnison; ++i)
    {
        const float w = i < u ? weight[(size_t) i] * g : 0.0f;
        layout.gainL[(size_t) i] = w * std::sqrt (1.0f - place[(size_t) i]);
        layout.gainR[(size_t) i] = w * std::sqrt (1.0f + place[(size_t) i]);
    }
}

void WavetableOscillator::noteOn (const OscParams& p, uint32_t seed)
{
    uint32_t s = seed * 2654435761u ^ 0x5bd1e995u; if (s == 0) s = 1;
    for (int i = 0; i < 4; ++i) nextRandom (s);
    const float start = finite (p.phase, 0, 1, 0), rnd = finite (p.phaseRand, 0, 1, 0);
    for (auto& l : lines)
    {
        const double x = start + rnd * (nextRandom (s) * (double) toUnit);
        l = {}; l.phase = (uint32_t) (uint64_t) ((x - std::floor (x)) * 4294967296.0);
    }
    fresh = true; slew = 0;
    layoutKey[0] = -1;
    lastL = lastR = declickL = declickR = dcIn = dcOut = sideLow = fmReach = 0;
    std::fill_n (modHistory, 3, 0.0f);
    for (auto& a : halfbandX) a[0] = a[1] = 0;
    for (auto& a : halfbandY) a[0] = a[1] = 0;
}

void WavetableOscillator::renderLine (Line& l, const OscParams& p, float incEnd, float gainLEnd, float gainREnd, float reach, int n)
{
    const auto& t = *p.table;
    const float incMax = std::max (l.inc, incEnd);
    {
        // Integer phase: exact wrap and no drift. The increment ramps to its target over the block.
        uint32_t ph = l.phase; double inc = l.inc * 4294967296.0; const double d = (incEnd - l.inc) * 4294967296.0 / n;
        for (int i = 0; i < n; ++i) { phaseAt[i] = ph; inc += d; ph += (uint32_t) (int64_t) inc; }
        l.phase = ph;
    }
    const int padded = (n + 3) & ~3;
    auto fromInteger = [&] (uint32_t x, int i) { index[i] = (int) (x >> fracBits); frac[i] = (float) (int) (x & ((1u << fracBits) - 1)) * fracScale; };
    auto fromFloat = [&] (float x, int i) { const float y = x * (float) Wavetable::frameSize; const int k = std::min ((int) y, Wavetable::frameSize); index[i] = k; frac[i] = y - (float) k; };
    float stretch = 1.0f;
    const float w = std::max (warpAt[0], warpAt[n - 1]);
    switch (lastWarpMode)
    {
        case wBendUp: case wBendDown:
        {
            const bool up = lastWarpMode == wBendUp;
            for (int i = 0; i < n; ++i)
            {
                const float k = std::exp2 (3.6f * warpAt[i]) - 1.0f, x = 2.0f * ((float) (phaseAt[i] >> 8) * (1.0f / 16777216.0f)) - 1.0f, a = std::abs (x);
                fromFloat (0.5f + 0.5f * (up ? x * (1 + k) / (1 + k * a) : x / (1 + k * (1 - a))), i);
            }
            stretch = std::exp2 (3.6f * w * (up ? 0.65f : 1.0f)); // going down, the seam of the wave is the fastest part
            break;
        }
        case wSync:
            for (int i = 0; i < n; ++i) fromInteger ((uint32_t) (((uint64_t) phaseAt[i] * (uint64_t) (std::exp2 (4.0f * warpAt[i]) * 65536.0f)) >> 16), i);
            stretch = std::exp2 (4.0f * w);
            break;
        case wMirror:
        {
            // Turn just short of the seam. Otherwise a wave that jumps there (a saw) gets a one-sample notch at every turn.
            const float minBack = std::min (0.4f, 6.0f * incMax), edge = std::min (0.25f, std::exp2 (std::max (0.0f, l.mip)) * 0.9f / 1024.0f);
            for (int i = 0; i < n; ++i)
            {
                const float x = (float) (phaseAt[i] >> 8) * (1.0f / 16777216.0f), back = std::max (0.5f * warpAt[i], minBack), turn = 1.0f - back;
                fromFloat (edge + (1.0f - 2.0f * edge) * std::min (1.0f, x < turn ? x / turn : (1.0f - x) / back), i);
            }
            stretch = 1.0f / (1.0f - std::max (0.5f * w, minBack));
            break;
        }
        case wSqueeze:
            for (int i = 0; i < n; ++i)
            {
                const float x = (float) (phaseAt[i] >> 8) * (1.0f / 16777216.0f);
                fromFloat (std::clamp ((x - 0.5f) * std::exp2 (4.2f * warpAt[i]) + 0.5f, 0.0f, 1.0f), i);
            }
            stretch = std::exp2 (4.2f * w + 0.6f * std::min (1.0f, 4.0f * w)); // a little extra for the corners where the hold begins
            break;
        case wQuantize:
            for (int i = 0; i < n; ++i)
            {
                // Hold each step, then slide to the next one over about two samples, which softens the aliasing.
                const float steps = 2.0f + 254.0f * std::exp2 (-7.5f * warpAt[i]), x = (float) (phaseAt[i] >> 8) * (1.0f / 16777216.0f) * steps, base = std::floor (x);
                const float slide = std::min (1.0f, 2.0f * incMax * steps), f = std::max (0.0f, (x - base - (1.0f - slide)) / slide);
                fromFloat (std::min (1.0f, (base + f) / steps), i);
            }
            break;
        case wFm: for (int i = 0; i < n; ++i) fromInteger (phaseAt[i] + fmOffset[i], i); break;
        default:  for (int i = 0; i < n; ++i) fromInteger (phaseAt[i], i); break;
    }
    for (int i = n; i < padded; ++i) { index[i] = index[n - 1]; frac[i] = frac[n - 1]; }

    const float mipEnd = mipFor (incMax * stretch + reach, maxPartial), mipStart = l.mip < 0 ? mipEnd : l.mip;
    const float low = std::min (mipStart, mipEnd);
    const int mip = std::min ((int) low, Wavetable::numMips - 1);
    const bool twoMips = mip < Wavetable::numMips - 1 && std::max (mipStart, mipEnd) > (float) mip + 0.0005f;
    if (twoMips) for (int i = 0; i < padded; ++i) mipMix[i] = std::clamp (mipStart + (mipEnd - mipStart) * ramp[i] - (float) mip, 0.0f, 1.0f);
    l.mip = twoMips ? std::min (mipEnd, (float) mip + 1.0f) : mipEnd;

    const bool twoFrames = t.numFrames() > 1 && ! (framePos[0] == framePos[n - 1] && framePos[0] == std::floor (framePos[0]) && framePos[0] <= (float) (t.numFrames() - 2));
    if (twoFrames) { if (twoMips) readBlock<true, true> (t, mip, index, frac, framePos, mipMix, line, padded); else readBlock<true, false> (t, mip, index, frac, framePos, mipMix, line, padded); }
    else           { if (twoMips) readBlock<false, true> (t, mip, index, frac, framePos, mipMix, line, padded); else readBlock<false, false> (t, mip, index, frac, framePos, mipMix, line, padded); }

    if (lastWarpMode == wSync) // round off the jump back to the start of the cycle (polynomial band-limited step)
    {
        const uint32_t step = (uint32_t) (int64_t) (incMax * 4294967296.0);
        for (int i = 0; i < n; ++i)
        {
            const bool after = phaseAt[i] < step, before = phaseAt[i] >= 0u - step;
            if (! after && ! before) continue;
            const float r = std::exp2 (4.0f * warpAt[i]), jump = readOne (t, mip, framePos[i], 0) - readOne (t, mip, framePos[i], r - std::floor (r));
            const float d = 1.0f - (float) (after ? phaseAt[i] : 0u - phaseAt[i]) / (float) step;
            line[i] += (after ? -0.5f : 0.5f) * jump * d * d;
        }
    }

    const float dl = gainLEnd - l.gainL, dr = gainREnd - l.gainR;
    for (int i = 0; i < padded; ++i) { bufL[i] += line[i] * (l.gainL + dl * ramp[i]); bufR[i] += line[i] * (l.gainR + dr * ramp[i]); }
    l.inc = incEnd; l.gainL = gainLEnd; l.gainR = gainREnd;
}

void WavetableOscillator::process (const OscParams& p, const float* modIn, float* L, float* R, float* monoOut, int numOut)
{
    static const auto coefs = designHalfband<halfbandStages> (0.028);
    if (numOut <= 0) return;
    const int n = std::min (numOut, 32) * os, padded = (n + 3) & ~3;
    numOut = n / os;
    const int mode = std::clamp (p.warpMode, 0, 9);
    const float frames = (float) (p.table->numFrames() - 1), pos = finite (p.pos, 0, 1, 0), warp = finite (p.warp, 0, 1, 0), level = finite (p.level, 0, 4, 0), pan = finite (p.pan, -1, 1, 0);
    const float panL = std::sqrt (1.0f - pan), panR = std::sqrt (1.0f + pan);
    const float inc = (float) (finite (p.freqHz, 0.01f, (float) sr * 0.49f, 440.0f) / rate);
    const bool wasFresh = fresh;
    updateLayout (p);
    bool jump = false;
    if (fresh)
    {
        lastPos = pos; lastWarp = warp; lastLevel = level; lastPanL = panL; lastPanR = panR;
        for (int u = 0; u < maxUnison; ++u) { auto& l = lines[(size_t) u]; l.inc = inc * layout.ratio[(size_t) u]; l.gainL = layout.gainL[(size_t) u]; l.gainR = layout.gainR[(size_t) u]; }
        if (modIn != nullptr) std::fill_n (modHistory, 3, modIn[0]);
        fresh = false;
    }
    else jump = p.table != lastTable || mode != lastWarpMode;
    if (jump) for (auto& l : lines) l.mip = -1;
    lastTable = p.table; lastWarpMode = mode;

    for (int i = 0; i < padded; ++i)
    {
        ramp[i] = std::min (1.0f, (float) (i + 1) / (float) n);
        framePos[i] = std::clamp ((lastPos + (pos - lastPos) * ramp[i]) * frames, 0.0f, frames);
        warpAt[i] = lastWarp + (warp - lastWarp) * ramp[i];
        bufL[i] = bufR[i] = 0.0f;
    }

    float reach = 0;
    if (mode >= wFm)
    {
        // Bring the modulator up to the internal rate; the midpoints use a 4-point cubic, one sample late.
        float h0 = modHistory[0], h1 = modHistory[1], h2 = modHistory[2];
        for (int i = 0; i < numOut; ++i)
        {
            const float x = modIn != nullptr ? finite (modIn[i], -8, 8, 0) : 0.0f;
            if (os == 2) { mod[2 * i] = h1; mod[2 * i + 1] = 0.5625f * (h1 + h2) - 0.0625f * (h0 + x); }
            else mod[i] = h2;
            h0 = h1; h1 = h2; h2 = x;
        }
        const float before = os == 2 ? modHistory[0] : modHistory[1];
        modHistory[0] = h0; modHistory[1] = h1; modHistory[2] = h2;
        if (mode == wFm)
        {
            float slope = 0, prev = before;
            for (int i = 0; i < n; ++i)
            {
                const float depth = 3.0f * warpAt[i] * warpAt[i]; // up to three cycles, a modulation index of about 19
                slope = std::max (slope, depth * std::abs (mod[i] - prev)); prev = mod[i];
                fmOffset[i] = (uint32_t) (int64_t) (depth * mod[i] * 4294967296.0f);
            }
            fmReach = std::max (0.6f * slope, fmReach * 0.85f);
            reach = std::min (fmReach, 0.5f);
        }
    }

    slew = std::max (0, slew - numOut);
    const float done = 1.0f - (float) slew / (float) slewLength, glide = slew > 0 ? done * done * (3.0f - 2.0f * done) : 1.0f;
    for (int u = 0; u < maxUnison; ++u)
    {
        auto& l = lines[(size_t) u];
        const float tl = layout.gainL[(size_t) u], tr = layout.gainR[(size_t) u];
        if (l.gainL == 0 && l.gainR == 0 && tl == 0 && tr == 0) continue;
        const float target = u < (int) layoutKey[0] ? inc * layout.ratio[(size_t) u] : l.inc;
        if (l.inc <= 0) l.inc = target;
        renderLine (l, p, std::min (target, 0.49f), slew > 0 ? l.fromL + (tl - l.fromL) * glide : tl, slew > 0 ? l.fromR + (tr - l.fromR) * glide : tr, reach, n);
    }
    if (mode == wAm) for (int i = 0; i < n; ++i) { const float g = (1.0f + warpAt[i] * mod[i]) / (1.0f + 0.25f * warpAt[i]); bufL[i] *= g; bufR[i] *= g; }
    if (mode == wRm) for (int i = 0; i < n; ++i) { const float g = 1.0f + warpAt[i] * (1.4f * mod[i] - 1.0f); bufL[i] *= g; bufR[i] *= g; }

    // A new table or warp mode starts somewhere else in the wave: carry the difference over and let it die away.
    if (jump) { declickL = lastL - bufL[0]; declickR = lastR - bufR[0]; }
    if (declickL != 0 || declickR != 0)
    {
        const float k = 1.0f - (float) (1.0 / (0.0012 * rate));
        for (int i = 0; i < n; ++i) { bufL[i] += declickL; bufR[i] += declickR; declickL *= k; declickR *= k; }
        if (std::abs (declickL) + std::abs (declickR) < 1.0e-6f) declickL = declickR = 0;
    }
    lastL = bufL[n - 1]; lastR = bufR[n - 1];

    if (os == 2)
    {
        __m128 xs[halfbandStages], ys[halfbandStages], cs[halfbandStages];
        const __m128 zero = _mm_setzero_ps();
        for (int s = 0; s < halfbandStages; ++s) { xs[s] = _mm_loadl_pi (zero, (const __m64*) halfbandX[s]); ys[s] = _mm_loadl_pi (zero, (const __m64*) halfbandY[s]); cs[s] = _mm_set1_ps (coefs[(size_t) s]); }
        for (int i = 0; i < numOut; ++i)
        {
            __m128 a = _mm_setr_ps (bufL[2 * i + 1], bufR[2 * i + 1], 0, 0), b = _mm_setr_ps (bufL[2 * i], bufR[2 * i], 0, 0);
            for (int s = 0; s < halfbandStages; s += 2)
            {
                const __m128 ya = _mm_add_ps (_mm_mul_ps (cs[s], _mm_sub_ps (a, ys[s])), xs[s]);
                const __m128 yb = _mm_add_ps (_mm_mul_ps (cs[s + 1], _mm_sub_ps (b, ys[s + 1])), xs[s + 1]);
                xs[s] = a; ys[s] = ya; a = ya;
                xs[s + 1] = b; ys[s + 1] = yb; b = yb;
            }
            alignas (16) float o[4];
            _mm_store_ps (o, _mm_mul_ps (_mm_set1_ps (0.5f), _mm_add_ps (a, b)));
            L[i] = o[0]; R[i] = o[1];
        }
        for (int s = 0; s < halfbandStages; ++s) { _mm_storel_pi ((__m64*) halfbandX[s], xs[s]); _mm_storel_pi ((__m64*) halfbandY[s], ys[s]); }
    }
    else { std::copy_n (bufL, numOut, L); std::copy_n (bufR, numOut, R); }

    // Below roughly 150 Hz the unison image folds to the centre, so basses keep their weight in mono.
    const float dcK = 1.0f - (float) (2 * pi * 3.0 / sr), sideK = 1.0f - (float) std::exp (-2 * pi * 150.0 / sr), step = 1.0f / (float) numOut;
    if (wasFresh) { dcIn = 0.5f * (L[0] + R[0]); dcOut = dcIn; }
    for (int i = 0; i < numOut; ++i)
    {
        const float m = 0.5f * (L[i] + R[i]); float s = 0.5f * (L[i] - R[i]);
        dcOut = m - dcIn + dcK * dcOut; dcIn = m;
        sideLow += sideK * (s - sideLow); s -= sideLow;
        const float r = (float) (i + 1) * step, g = lastLevel + (level - lastLevel) * r;
        monoOut[i] = dcOut;
        L[i] = (dcOut + s) * g * (lastPanL + (panL - lastPanL) * r);
        R[i] = (dcOut - s) * g * (lastPanR + (panR - lastPanR) * r);
    }
    lastPos = pos; lastWarp = warp; lastLevel = level; lastPanL = panL; lastPanR = panR;
}

// ------------------------------------------------------------------------------------------------------ sub oscillator
void SubOscillator::prepare (double s)
{
    static const WavetablePtr shared = []
    {
        std::vector<std::vector<float>> f (6, std::vector<float> ((size_t) Wavetable::frameSize));
        for (int i = 0; i < Wavetable::frameSize; ++i)
        {
            const double x = (i + 0.5) / Wavetable::frameSize, s1 = std::sin (2 * pi * x); const auto k = (size_t) i;
            f[0][k] = (float) (0.9 * s1);
            f[1][k] = (float) (0.9 * (x < 0.25 ? 4 * x : x < 0.75 ? 2 - 4 * x : 4 * x - 4));
            f[2][k] = (float) (0.8 * (1 - 2 * x));
            f[3][k] = x < 0.5 ? 0.7f : -0.7f;
            f[4][k] = x < 0.25 ? 0.95f : -0.95f / 3;
            f[5][k] = (float) (0.85 * std::tanh (2.2 * s1) / std::tanh (2.2));
        }
        return Wavetable::fromFrames ("Sub", f);
    }();
    shapes = shared; sr = s; noteOn();
}
void SubOscillator::noteOn() { phase = 0; lastShape = -1; last = declick = 0; }

void SubOscillator::process (int shape, float f, float level, float pan, float* L, float* R, int n)
{
    if (n <= 0) return;
    shape = std::clamp (shape, 0, 5);
    const float target = (float) (finite (f, 0.01f, (float) sr * 0.49f, 50) / sr), g = finite (level, 0, 4, 0), p = finite (pan, -1, 1, 0);
    const float tl = g * std::sqrt (1 - p), tr = g * std::sqrt (1 + p);
    const bool fresh = lastShape < 0, jump = ! fresh && shape != lastShape;
    if (fresh) { inc = target; gainL = tl; gainR = tr; }
    lastShape = shape;
    // Not oversampled, so no partial may pass Nyquist by more than folds back above 20 kHz.
    const float m = mipFor (std::max (inc, target), (float) (std::max (sr - 20000.0, 0.5 * sr) / sr));
    const int mip = std::min ((int) m, Wavetable::numMips - 1), next = std::min (mip + 1, Wavetable::numMips - 1);
    const float mm = m - (float) mip, dInc = (target - inc) / (float) n, dl = (tl - gainL) / (float) n, dr = (tr - gainR) / (float) n, k = 1.0f - (float) (1.0 / (0.002 * sr));
    const float *a = shapes->frame (mip, shape), *b = shapes->frame (next, shape);
    for (int i = 0; i < n; ++i)
    {
        const double x = phase * Wavetable::frameSize; const int j = std::min ((int) x, Wavetable::frameSize - 1); const float t = (float) (x - j);
        float y[4]; for (int q = 0; q < 4; ++q) y[q] = a[j + q - 1] + mm * (b[j + q - 1] - a[j + q - 1]);
        const float c1 = 0.5f * (y[2] - y[0]), c2 = y[0] - 2.5f * y[1] + 2 * y[2] - 0.5f * y[3], c3 = 0.5f * (y[3] - y[0]) + 1.5f * (y[1] - y[2]);
        float v = ((c3 * t + c2) * t + c1) * t + y[1];
        if (jump && i == 0) declick = last - v;
        v += declick; declick *= k; last = v;
        gainL += dl; gainR += dr; L[i] = v * gainL; R[i] = v * gainR;
        inc += dInc; phase += inc; phase -= std::floor (phase);
    }
    if (std::abs (declick) < 1.0e-6f) declick = 0;
    inc = target; gainL = tl; gainR = tr;
}

// ------------------------------------------------------------------------------------------------------ noise
void NoiseSource::prepare (double s) { sr = s; noteOn (1); }
void NoiseSource::noteOn (uint32_t seed) { rng = seed * 2654435761u ^ 0x9E3779B9u; if (rng == 0) rng = 1; side[0] = side[1] = {}; holdPhase = 1; fresh = true; }
float NoiseSource::white() { return (float) (int32_t) nextRandom (rng) * (1.0f / 2147483648.0f); }

void NoiseSource::process (int type, float color, float level, float pan, float* L, float* R, int n)
{
    if (n <= 0) return;
    type = std::clamp (type, 0, 4); color = finite (color, 0, 1, 0.5f);
    const float g = finite (level, 0, 4, 0), p = finite (pan, -1, 1, 0), tl = g * std::sqrt (1 - p), tr = g * std::sqrt (1 + p);
    if (fresh) { gainL = tl; gainR = tr; fresh = false; }
    const float dl = (tl - gainL) / (float) n, dr = (tr - gainR) / (float) n;

    // Pink: four one-pole low-passes two octaves apart, each a quarter of the way down the slope.
    static constexpr double corners[4] = { 40, 250, 1600, 10000 };
    float pole[4]; for (int i = 0; i < 4; ++i) pole[i] = 1.0f - (float) std::exp (-2 * pi * std::min (corners[i], 0.45 * sr) / sr);
    static constexpr float share[4] = { 5.2f, 2.1f, 0.85f, 0.42f };
    const float brownK = 1.0f - (float) std::exp (-2 * pi * 60.0 / sr), brownGain = 0.45f / std::sqrt (brownK / 2);
    const float tiltK = 1.0f - (float) std::exp (-2 * pi * 900.0 / sr), tilt = std::exp2 (6.0f * (color - 0.5f)), low = type >= 3 ? 1.0f : 1.0f / tilt, high = type >= 3 ? 1.0f : tilt;
    const float trim = 1.0f / std::sqrt (std::max (low, high));
    const float density = (float) (std::exp2 (2 + 9 * color) / sr), crackleK = (float) std::exp (-1.0 / (0.0006 * sr));
    const double holdRate = std::min (1.0, 200.0 * std::exp2 (7.0 * color) / sr);
    for (int i = 0; i < n; ++i)
    {
        holdPhase += holdRate;
        const bool renew = holdPhase >= 1; if (renew) holdPhase -= std::floor (holdPhase);
        float out[2];
        for (int c = 0; c < 2; ++c)
        {
            auto& s = side[c]; const float w = white(); float v = 0;
            if (type == 0) v = 0.6f * w;
            else if (type == 1) { v = 0.1f * w; for (int k = 0; k < 4; ++k) { s.pole[k] += pole[k] * (w - s.pole[k]); v += share[k] * s.pole[k]; } v *= 0.75f; }
            else if (type == 2) { s.brown += brownK * (w - s.brown); v = brownGain * s.brown; }
            else if (type == 3) { if (0.5f + 0.5f * white() < density) s.crackle += w; s.crackle *= crackleK; v = std::clamp (2.0f * s.crackle * (0.4f + 0.6f * w), -1.0f, 1.0f); }
            else { if (renew) s.held = w; v = 0.6f * s.held; }
            s.tilt += tiltK * (v - s.tilt);
            out[c] = trim * (low * s.tilt + high * (v - s.tilt));
        }
        gainL += dl; gainR += dr; L[i] = out[0] * gainL; R[i] = out[1] * gainR;
    }
    gainL = tl; gainR = tr;
}
}
