#include "Effects.h"
#include "DspUtil.h"
#include "Filter.h"
#include <juce_dsp/juce_dsp.h>

namespace tw
{
using namespace util;
namespace
{
constexpr int maxBlock = 32;
constexpr float twoPi = 2.0f * pi;
float wrap (float x) { return x - std::floor (x); }
float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }
float onePoleCoef (double seconds, double sr) { return 1.0f - (float) std::exp (-1.0 / (seconds * sr)); }
float divSeconds (int div, double bpm) { return (float) (divBeats[std::clamp (div, 0, 14)] * 60.0 / std::max (bpm, 1.0)); }

struct Pole // trapezoidal one-pole low pass; G = g / (1 + g)
{
    float s = 0;
    float lp (float x, float G) { const float v = (x - s) * G, y = v + s; s = y + v; return y; }
};
float poleG (float hz, double sr) { const float g = std::tan (pi * std::min (hz / (float) sr, 0.49f)); return g / (1.0f + g); }

struct Svf
{
    float a = 0, b = 0;
    struct Out { float lp, bp; };
    Out tick (float x, float g, float d) { const float v1 = (a + g * (x - b)) * d, v2 = b + g * v1; a = 2.0f * v1 - a; b = 2.0f * v2 - b; return { v2, v1 }; }
};

// gate: 0..1 per sample, how far the effect is switched in. Delay and reverb use it to fade their input.
struct Effect
{
    virtual ~Effect() = default;
    virtual void prepare (double sampleRate) { sr = sampleRate; }
    virtual void reset() = 0;
    virtual void process (const float* v, double bpm, const float* gate, float* const* io, int n) = 0;
    double sr = 44100;
};

//==============================================================================
struct DriveFx : Effect
{
    static constexpr int factorLog2 = 2, factor = 1 << factorLog2;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    int mode = 0, oldMode = 0, fade = 0, fadeLen = 1;
    Ramp gain, comp, tone, mix, amount; Pole lp[2][2], dc[2]; float held[2] {}, holdPos = 1;

    void prepare (double s) override
    {
        sr = s; fadeLen = (int) (0.01 * s) * factor;
        os = std::make_unique<juce::dsp::Oversampling<float>> ((size_t) 2, (size_t) factorLog2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
        os->initProcessing (maxBlock);
    }
    void reset() override
    {
        os->reset(); fade = 0; mode = -1; held[0] = held[1] = 0; holdPos = 1;
        for (auto* r : { &gain, &comp, &tone, &mix, &amount }) r->reset();
        for (int c = 0; c < 2; ++c) { lp[c][0] = lp[c][1] = {}; dc[c] = {}; }
    }
    static float shape (int m, float x)
    {
        switch (m)
        {
            case 0: return fastTanh (x);
            case 1: return std::clamp (x, -1.0f, 1.0f);
            case 2: return x >= 0 ? fastTanh (x) : 0.75f * fastTanh (x * 0.6f) + 0.25f * x / (1.0f - x); // harder on top than below
            case 3: { const float t = wrap (0.25f * x + 0.25f); return 1.0f - 4.0f * std::abs (t - 0.5f); }  // triangle folding, unity slope at 0
            default: return std::sin (x * 1.5707963f);
        }
    }
    void process (const float* v, double, const float*, float* const* io, int n) override
    {
        const int want = (int) v[dsMode];
        if (mode < 0) mode = want;
        else if (want != mode && fade == 0) { oldMode = mode; mode = want; fade = fadeLen; }

        const double osr = sr * factor;
        const int m = n * factor;
        const float g = dbToGain (36.0f * v[dsDrive]);
        gain.to (g, m); comp.to (0.4f / fastTanh (0.4f * g), m); mix.to (v[dsMix], m); amount.to (v[dsDrive], m);
        tone.to (poleG (std::min (400.0f * std::pow (2.0f, 7.3f * v[dsTone]), (float) osr * 0.45f), osr), m);
        const float dcG = poleG (8.0f, osr);

        juce::dsp::AudioBlock<float> block (io, 2, (size_t) n);
        auto up = os->processSamplesUp (block);
        float* ch[2] { up.getChannelPointer (0), up.getChannelPointer (1) };
        const bool crush = mode == 5 || (fade > 0 && oldMode == 5);
        for (int i = 0; i < m; ++i)
        {
            const float gn = gain.next(), cp = comp.next(), tn = tone.next(), mx = mix.next(), am = amount.next();
            bool take = false; float levels = 0;
            if (crush)
            {
                holdPos += std::pow (2.0f, -5.5f * am) / (float) factor; // down to 1/45 of the sample rate
                if (holdPos >= 1.0f) { holdPos -= std::floor (holdPos); take = true; }
                levels = std::pow (2.0f, 11.0f - 9.0f * am);
            }
            const float w = fade > 0 ? (float) fade-- / (float) fadeLen : 0.0f;
            for (int c = 0; c < 2; ++c)
            {
                const float x = ch[c][i];
                if (take) held[c] = std::round (std::clamp (x, -2.0f, 2.0f) * levels) / levels;
                auto wet = [&] (int md) { return md == 5 ? held[c] : shape (md, x * gn) * cp; };
                float y = wet (mode);
                if (w > 0.0f) y += w * (wet (oldMode) - y);
                y -= dc[c].lp (y, dcG);
                y = lp[c][1].lp (lp[c][0].lp (y, tn), tn);
                ch[c][i] = x + mx * (y - x); // mixing up here keeps dry and wet in phase
            }
        }
        os->processSamplesDown (block);
    }
};

//==============================================================================
struct PhaserFx : Effect
{
    static constexpr int stages = 6;
    float s[2][stages] {}, phase = 0; Ramp G[2], fb, mix;
    void reset() override { for (auto& c : s) std::fill (std::begin (c), std::end (c), 0.0f); G[0].reset(); G[1].reset(); fb.reset(); mix.reset(); }
    void process (const float* v, double, const float*, float* const* io, int n) override
    {
        phase = wrap (phase + v[phRate] * (float) (n / sr));
        for (int c = 0; c < 2; ++c)
            G[c].to (poleG (std::clamp (v[phFreq] * std::pow (2.0f, 2.2f * v[phDepth] * std::sin (twoPi * (phase + 0.25f * (float) c))), 20.0f, 18000.0f), sr), n);
        fb.to (v[phFeed] * 0.9f, n); mix.to (v[phMix], n);
        for (int i = 0; i < n; ++i)
        {
            const float f = fb.next(), m = mix.next(), norm = 1.0f - 0.6f * f;
            for (int c = 0; c < 2; ++c)
            {
                const float g = G[c].next(), A = 2.0f * g - 1.0f, B = 2.0f * (1.0f - g), A2 = A * A, x = io[c][i];
                float sum = 0; for (float z : s[c]) sum = A * sum + B * z;
                float u = limit ((x - f * sum) / (1.0f + f * A2 * A2 * A2));
                for (float& z : s[c]) { const float d = (u - z) * g, lp = d + z; z = lp + d; u = 2.0f * lp - u; }
                io[c][i] = x + m * (norm * u - x);
            }
        }
    }
};

//==============================================================================
struct ChorusFx : Effect
{
    DelayLine line[2]; float phase = 0; Ramp delay[2][2], fb, mix;
    void prepare (double s) override { sr = s; for (auto& l : line) l.prepare ((int) (0.05 * s)); }
    void reset() override { for (auto& l : line) l.reset(); for (auto& c : delay) for (auto& d : c) d.reset(); fb.reset(); mix.reset(); }
    void process (const float* v, double, const float*, float* const* io, int n) override
    {
        phase = wrap (phase + v[chRate] * (float) (n / sr));
        const float swing = v[chDepth] * std::min (7.0f, 0.85f * v[chDelay]);
        for (int c = 0; c < 2; ++c) for (int t = 0; t < 2; ++t)
        {
            const float ms = v[chDelay] * (t == 0 ? 1.0f : 1.31f) + swing * std::sin (twoPi * (phase + 0.25f * (float) c + 0.5f * (float) t));
            delay[c][t].to (std::max (2.0f, ms * 0.001f * (float) sr), n);
        }
        fb.to (v[chFeed] * 0.95f, n); mix.to (v[chMix], n);
        for (int i = 0; i < n; ++i)
        {
            const float f = fb.next(), m = mix.next();
            for (int c = 0; c < 2; ++c)
            {
                const float a = line[c].read (delay[c][0].next()), b = line[c].read (delay[c][1].next()), x = io[c][i];
                line[c].write (limit (x + f * 0.5f * (a + b)));
                io[c][i] = x + m * (0.65f * (a + b) - x);
            }
        }
    }
};

//==============================================================================
// Each voice reads the input through two cross-faded, steadily sliding taps, which shifts its pitch by a constant amount.
struct SpreadFx : Effect
{
    static constexpr int maxVoices = 7;
    DelayLine line[2]; float pos[maxVoices] {}, gain[maxVoices] {}; Ramp base[maxVoices], window, mix, norm; bool fresh = true;
    void prepare (double s) override { sr = s; for (auto& l : line) l.prepare ((int) (0.12 * s)); }
    void reset() override
    {
        for (auto& l : line) l.reset();
        for (int i = 0; i < maxVoices; ++i) { pos[i] = wrap ((float) i * 0.618034f); base[i].reset(); }
        window.reset(); mix.reset(); norm.reset(); fresh = true;
    }
    void process (const float* v, double, const float*, float* const* io, int n) override
    {
        static constexpr float cents[maxVoices] = { -1.0f, 1.0f, -0.62f, 0.57f, -0.33f, 0.29f, 0.08f }, pans[maxVoices] = { -1, 1, 0.7f, -0.7f, -0.4f, 0.4f, 0 },
                               spots[maxVoices] = { 0.11f, 0.17f, 0.43f, 0.37f, 0.71f, 0.83f, 1.0f };
        const int voices = (int) v[spVoices];
        const float win = (0.018f + 0.022f * v[spSize]) * (float) sr, k = 1.0f - (float) std::exp (-1.0 / (0.01 * sr));
        window.to (win, n); mix.to (v[spMix], n); norm.to (1.15f / std::sqrt ((float) voices), n);
        float slide[maxVoices], pl[maxVoices], pr[maxVoices];
        for (int i = 0; i < maxVoices; ++i)
        {
            base[i].to ((0.0015f + 0.03f * v[spSize] * spots[i]) * (float) sr, n);
            slide[i] = -(std::pow (2.0f, cents[i] * 35.0f * v[spDetune] * v[spDetune] / 1200.0f) - 1.0f);
            const float a = (pans[i] + 1.0f) * 0.25f * pi; pl[i] = std::cos (a) * 1.414f; pr[i] = std::sin (a) * 1.414f;
            if (fresh) gain[i] = i < voices ? 1.0f : 0.0f;
        }
        fresh = false;
        for (int s = 0; s < n; ++s)
        {
            const float w = window.next(), m = mix.next(), nm = norm.next();
            float outL = 0, outR = 0;
            for (int i = 0; i < maxVoices; ++i)
            {
                gain[i] += k * ((i < voices ? 1.0f : 0.0f) - gain[i]);
                const float b = base[i].next();
                if (gain[i] < 1.0e-4f) continue;
                pos[i] = wrap (pos[i] + slide[i] / w);
                const float p2 = wrap (pos[i] + 0.5f), f = 2.0f * std::min (pos[i], 1.0f - pos[i]), g1 = f * f * (3.0f - 2.0f * f); // g1 + g2 == 1
                const float d1 = b + pos[i] * w, d2 = b + p2 * w;
                outL += gain[i] * pl[i] * (g1 * line[0].read (d1) + (1.0f - g1) * line[0].read (d2));
                outR += gain[i] * pr[i] * (g1 * line[1].read (d1) + (1.0f - g1) * line[1].read (d2));
            }
            const float l = io[0][s], r = io[1][s];
            line[0].write (l); line[1].write (r);
            io[0][s] = l + m * (nm * outL - l); io[1][s] = r + m * (nm * outR - r);
        }
    }
};

//==============================================================================
struct EqFx : Effect
{
    Svf f[2][2]; Ramp c[2][4]; // per shelf: g, and the weights of input, band and low outputs
    static constexpr float k = 1.4142f;
    void reset() override { for (auto& x : f) x[0] = x[1] = {}; for (auto& x : c) for (auto& r : x) r.reset(); }
    void process (const float* v, double, const float*, float* const* io, int n) override
    {
        const float lo = std::pow (10.0f, v[eqLoGain] / 40.0f), hi = std::pow (10.0f, v[eqHiGain] / 40.0f);
        auto g = [&] (float hz) { return std::tan (pi * std::min (hz / (float) sr, 0.45f)); };
        const float t[2][4] = { { g (v[eqLoFreq]) / std::sqrt (lo), 1.0f, k * (lo - 1.0f), lo * lo - 1.0f },
                                { g (v[eqHiFreq]) * std::sqrt (hi), hi * hi, k * (1.0f - hi) * hi, 1.0f - hi * hi } };
        for (int b = 0; b < 2; ++b) for (int i = 0; i < 4; ++i) c[b][i].to (t[b][i], n);
        for (int i = 0; i < n; ++i)
            for (int b = 0; b < 2; ++b)
            {
                const float gg = c[b][0].next(), m0 = c[b][1].next(), m1 = c[b][2].next(), m2 = c[b][3].next(), d = 1.0f / (1.0f + gg * (gg + k));
                for (int ch = 0; ch < 2; ++ch) { const float x = io[ch][i]; const auto o = f[ch][b].tick (x, gg, d); io[ch][i] = m0 * x + m1 * o.bp + m2 * o.lp; }
            }
    }
};

//==============================================================================
struct CompFx : Effect
{
    static constexpr float k = 1.4142136f, lowHz = 140, highHz = 2800;
    static constexpr int hop = 8; // the gain curve is evaluated every 8 samples and interpolated
    struct Split { Svf lp1, lp2, hp1, hp2; } split[2][2]; Svf align[2];
    struct Band { float env = 0, db = 0, gain = 1, step = 0; } band[3];
    int count = 0; Ramp makeup, mix, multi;
    void reset() override
    {
        for (auto& c : split) for (auto& s : c) s = {};
        align[0] = align[1] = {}; for (auto& b : band) b = {};
        count = 0; makeup.reset(); mix.reset(); multi.reset();
    }
    // Fourth-order crossover. low + high adds up to an all-pass, so an untouched signal keeps its level.
    static void cross (Split& s, float x, float g, float d, float& low, float& high)
    {
        low = s.lp2.tick (s.lp1.tick (x, g, d).lp, g, d).lp;
        auto o = s.hp1.tick (x, g, d); const float h = x - k * o.bp - o.lp;
        o = s.hp2.tick (h, g, d); high = h - k * o.bp - o.lp;
    }
    void process (const float* v, double, const float*, float* const* io, int n) override
    {
        const bool mb = v[coMulti] > 0.5f;
        multi.to (mb ? 1.0f : 0.0f, n * 8); // a switch spreads over several blocks
        const float thresh = v[coThresh], slope = 1.0f - 1.0f / v[coRatio], upSlope = slope * 0.8f, upThresh = thresh - 4.0f;
        const float att = onePoleCoef (v[coAttack] * 0.001, sr), rel = onePoleCoef (v[coRelease] * 0.001, sr);
        makeup.to (dbToGain (v[coGain] + (mb ? -0.4f * thresh * slope : 0.0f)), n); mix.to (v[coMix], n);
        const float g1 = std::tan (pi * lowHz / (float) sr), d1 = 1.0f / (1.0f + g1 * (g1 + k)), g2 = std::tan (pi * highHz / (float) sr), d2 = 1.0f / (1.0f + g2 * (g2 + k));

        auto curve = [&] (Band& b, bool upward)
        {
            const float lev = 20.0f * std::log10 (std::max (b.env, 1.0e-6f)), over = lev - thresh;
            float db = over <= -3.0f ? 0.0f : over < 3.0f ? -slope * (over + 3.0f) * (over + 3.0f) / 12.0f : -slope * over; // 6 dB soft knee
            if (upward && lev < upThresh) db = std::min (32.0f, (upThresh - lev) * upSlope) * std::clamp ((lev + 78.0f) / 18.0f, 0.0f, 1.0f); // fades out near silence
            b.step = (dbToGain (db) - b.gain) / (float) hop;
        };
        const bool needMulti = mb || multi.v > 1.0e-4f, needSingle = ! mb || multi.v < 0.9999f;
        for (int i = 0; i < n; ++i)
        {
            const float w = std::clamp (multi.next(), 0.0f, 1.0f), mk = makeup.next(), m = mix.next(), x[2] { io[0][i], io[1][i] };
            float lo[2] {}, mid[2] {}, hi[2] {};
            if (needMulti) for (int c = 0; c < 2; ++c)
            {
                float rest;
                cross (split[c][0], x[c], g1, d1, lo[c], rest); cross (split[c][1], rest, g2, d2, mid[c], hi[c]);
                lo[c] -= 2.0f * k * align[c].tick (lo[c], g2, d2).bp; // same phase as the other two bands
            }
            auto detect = [&] (Band& b, float l, float r) { const float a = std::max (std::abs (l), std::abs (r)); b.env += (a > b.env ? att : rel) * (a - b.env); };
            // The single band shares band[1]; blending while switching hides the hand-over.
            if (mb) { detect (band[0], lo[0], lo[1]); detect (band[1], mid[0], mid[1]); detect (band[2], hi[0], hi[1]); }
            else detect (band[1], x[0], x[1]);
            if (count == 0) for (int b = 0; b < 3; ++b) if (mb || b == 1) curve (band[b], mb);
            count = (count + 1) % hop;
            for (int b = 0; b < 3; ++b) if (mb || b == 1) band[b].gain += band[b].step;
            for (int c = 0; c < 2; ++c)
            {
                const float single = needSingle ? x[c] * band[1].gain : 0.0f;
                const float many = lo[c] * band[0].gain * 1.25f + mid[c] * band[1].gain + hi[c] * band[2].gain * 1.25f;
                const float dry = x[c] + w * (lo[c] + mid[c] + hi[c] - x[c]);
                io[c][i] = dry + m * ((single + w * (many - single)) * mk - dry);
            }
        }
    }
};

//==============================================================================
struct FilterFx : Effect
{
    StereoFilter filter;
    void prepare (double s) override { sr = s; filter.prepare (s); }
    void reset() override { filter.reset(); }
    void process (const float* v, double, const float*, float* const* io, int n) override
    {
        filter.process ({ (int) v[ffType], std::clamp (v[ffCutoff], 20.0f, std::min (20000.0f, (float) sr * 0.45f)), v[ffReso], v[ffDrive], v[ffMix] }, io[0], io[1], n);
    }
};

//==============================================================================
struct DelayFx : Effect
{
    static constexpr float maxSeconds = 8;
    DelayLine line[2]; Pole tone[2], cut[2]; Ramp fb, toneG, ping, dry, wet;
    float time = -1, oldTime = 0; int fade = 0, fadeLen = 1;
    void prepare (double s) override { sr = s; fadeLen = (int) (0.04 * s); for (auto& l : line) l.prepare ((int) (maxSeconds * s) + 8); }
    void reset() override
    {
        for (int c = 0; c < 2; ++c) { line[c].reset(); tone[c] = {}; cut[c] = {}; }
        for (auto* r : { &fb, &toneG, &ping, &dry, &wet }) r->reset();
        time = -1; fade = 0;
    }
    void process (const float* v, double bpm, const float* gate, float* const* io, int n) override
    {
        const bool synced = v[dlSync] > 0.5f;
        float seconds = synced ? divSeconds ((int) v[dlDiv], bpm) : v[dlTime] * 0.001f;
        while (seconds > maxSeconds) seconds *= 0.5f; // very long divisions fall back to a shorter one that still fits the grid
        const float target = std::max (2.0f, seconds * (float) sr);
        if (time < 0) time = target;
        // Jumps between note values cross-fade between two taps. Free time glides like tape, so it can be modulated.
        if (synced && fade == 0 && std::abs (target - time) > 1.0f) { oldTime = time; time = target; fade = fadeLen; }
        else if (synced && fade == 0) time = target;
        const float glide = synced ? 0.0f : onePoleCoef (0.05, sr);

        fb.to (v[dlFeed], n); ping.to (v[dlPing] > 0.5f ? 1.0f : 0.0f, n * 8);
        toneG.to (poleG (std::min (300.0f * std::pow (2.0f, 6.3f * v[dlTone]), (float) sr * 0.45f), sr), n);
        dry.to (std::min (1.0f, 2.0f * (1.0f - v[dlMix])), n); wet.to (std::min (1.0f, 2.0f * v[dlMix]), n);
        const float cutG = poleG (30.0f, sr);
        for (int i = 0; i < n; ++i)
        {
            time += glide * (target - time);
            const float x[2] { io[0][i], io[1][i] }, p = std::clamp (ping.next(), 0.0f, 1.0f), f = fb.next(), t = toneG.next(), d = dry.next(), w = wet.next();
            const float a = fade > 0 ? (float) fade-- / (float) fadeLen : 0.0f;
            float y[2];
            for (int c = 0; c < 2; ++c)
            {
                y[c] = line[c].read (time);
                if (a > 0.0f) y[c] += a * (line[c].read (oldTime) - y[c]);
                y[c] = tone[c].lp (y[c], t); y[c] -= cut[c].lp (y[c], cutG);
            }
            const float mono = 0.5f * (x[0] + x[1]);
            line[0].write (limit (gate[i] * (x[0] + p * (mono - x[0])) + f * (y[0] + p * (y[1] - y[0]))));
            line[1].write (limit (gate[i] * x[1] * (1.0f - p) + f * (y[1] + p * (y[0] - y[1]))));
            io[0][i] = d * x[0] + w * y[0]; io[1][i] = d * x[1] + w * y[1];
        }
    }
};

//==============================================================================
// Feedback delay network: 16 slowly wandering lines mixed by a Hadamard matrix. Each line has the gain and the
// high-frequency loss that its own length needs, so all of them decay at the requested rate.
struct ReverbFx : Effect
{
    static constexpr int lines = 16, diffusers = 4;
    static constexpr float ms[lines] = { 31.3f, 34.9f, 37.1f, 41.7f, 44.3f, 47.9f, 52.1f, 55.7f, 59.3f, 63.1f, 67.9f, 71.3f, 76.7f, 81.1f, 86.3f, 92.9f };
    static constexpr float diffMs[2][diffusers] = { { 2.3f, 3.7f, 6.1f, 9.7f }, { 2.6f, 3.4f, 6.7f, 9.1f } };
    static constexpr float maxScale = 1.6f, wanderMs = 0.38f;
    DelayLine line[lines], pre[2], diff[2][diffusers]; float damp[lines] {}, wander[lines] {}, scale = -1; int diffLen[2][diffusers] {};
    Ramp len[lines], gain[lines], pole[lines], preLen, width, dry, wet; Pole low[2];

    void prepare (double s) override
    {
        sr = s;
        for (int i = 0; i < lines; ++i) { line[i].prepare ((int) ((ms[i] * maxScale + 2.0f) * 0.001 * s)); wander[i] = wrap ((float) i * 0.618034f); }
        for (int c = 0; c < 2; ++c)
        {
            pre[c].prepare ((int) (0.21 * s));
            for (int d = 0; d < diffusers; ++d) { diffLen[c][d] = std::max (2, (int) (diffMs[c][d] * 0.001 * s)); diff[c][d].prepare (diffLen[c][d] + 2); }
        }
    }
    void reset() override
    {
        for (int i = 0; i < lines; ++i) { line[i].reset(); damp[i] = 0; len[i].reset(); gain[i].reset(); pole[i].reset(); }
        for (int c = 0; c < 2; ++c) { pre[c].reset(); low[c] = {}; for (auto& d : diff[c]) d.reset(); }
        for (auto* r : { &preLen, &width, &dry, &wet }) r->reset();
        scale = -1;
    }
    void process (const float* v, double, const float* gate, float* const* io, int n) override
    {
        const float want = 0.25f + (maxScale - 0.25f) * v[rvSize];
        scale = scale < 0 ? want : scale + (want - scale) * (1.0f - (float) std::exp (-n / (0.15 * sr))); // slow, or the tail would swoop
        const float highRatio = 0.8f - 0.68f * v[rvDamp];
        float energy = 0;
        for (int i = 0; i < lines; ++i)
        {
            wander[i] = wrap (wander[i] + (0.11f + 0.043f * (float) i) * (float) (n / sr));
            const float base = ms[i] * scale * 0.001f, g = std::pow (10.0f, -3.0f * base / v[rvDecay]);
            const float r = std::pow (g, 1.0f / highRatio - 1.0f); // extra loss per pass at the top of the spectrum
            len[i].to (std::max (2.0f, (base + wanderMs * 0.001f * std::sin (twoPi * wander[i])) * (float) sr), n);
            gain[i].to (g, n); pole[i].to ((1.0f - r) / (1.0f + r), n); energy += g * g / (float) lines;
        }
        const float level = 0.5f * std::pow (std::max (1.0f - energy, 1.0e-4f), 0.3f);
        preLen.to (std::max (2.0f, v[rvPre] * 0.001f * (float) sr), n); width.to (v[rvWidth], n);
        dry.to (std::min (1.0f, 2.0f * (1.0f - v[rvMix])), n); wet.to (std::min (1.0f, 2.0f * v[rvMix]) * level, n);
        const float lowG = poleG (45.0f, sr);

        for (int s = 0; s < n; ++s)
        {
            const float pl = preLen.next();
            float in[2];
            for (int c = 0; c < 2; ++c)
            {
                float y = pre[c].read (pl); pre[c].write (gate[s] * io[c][s]);
                y -= low[c].lp (y, lowG);
                for (int d = 0; d < diffusers; ++d) { const float z = diff[c][d].at (diffLen[c][d]), u = limit (y + 0.62f * z); diff[c][d].write (u); y = z - 0.62f * u; }
                in[c] = y;
            }
            float x[lines], out[2] {};
            for (int i = 0; i < lines; ++i)
            {
                const float p = pole[i].next();
                damp[i] = line[i].read (len[i].next()) * (1.0f - p) + damp[i] * p;
                x[i] = damp[i] * gain[i].next();
                out[i & 1] += (i & 2) != 0 ? -x[i] : x[i];
            }
            for (int h = 1; h < lines; h *= 2)
                for (int i = 0; i < lines; i += 2 * h)
                    for (int j = i; j < i + h; ++j) { const float a = x[j], b = x[j + h]; x[j] = a + b; x[j + h] = a - b; }
            for (int i = 0; i < lines; ++i) line[i].write (limit (0.25f * x[i] + ((i & 4) != 0 ? -0.5f : 0.5f) * in[i & 1]));
            const float mid = 0.5f * (out[0] + out[1]), side = 0.5f * (out[0] - out[1]) * width.next(), d = dry.next(), w = wet.next();
            io[0][s] = d * io[0][s] + w * (mid + side); io[1][s] = d * io[1][s] + w * (mid - side);
        }
    }
};
}

//==============================================================================
struct EffectsRack::Impl
{
    DriveFx drive; PhaserFx phaser; ChorusFx chorus; SpreadFx spread; EqFx eq; CompFx comp; FilterFx filter; DelayFx delay; ReverbFx reverb;
    Effect* fx[NumFx] { &drive, &phaser, &chorus, &spread, &eq, &comp, &filter, &delay, &reverb };
    float amount[NumFx] {}; bool first = true;
    FxOrder::Order order {}; float duck = 1; // a new order waits until the output has dipped to 0
    double sr = 44100;
};
EffectsRack::EffectsRack() : impl (std::make_unique<Impl>()) {}
EffectsRack::~EffectsRack() = default;
void EffectsRack::prepare (double s) { impl->sr = s; for (auto* f : impl->fx) f->prepare (s); reset(); }
void EffectsRack::reset()
{
    for (auto* f : impl->fx) f->reset();
    std::fill (std::begin (impl->amount), std::end (impl->amount), 0.0f);
    impl->first = true; impl->duck = 1;
}

void EffectsRack::process (const float* v, const FxOrder::Order& order, double bpm, float* L, float* R, int n)
{
    auto& m = *impl;
    const float fadeStep = (float) (1.0 / (0.01 * m.sr));
    if (m.first) { m.order = order; for (int f = 0; f < NumFx; ++f) m.amount[f] = v[fxOnParam[f]] > 0.5f ? 1.0f : 0.0f; m.first = false; }

    bool waiting = false;
    if (order != m.order)
    {
        // Moving effects that are off, or past ones that are off, changes nothing you can hear.
        auto audible = [&] (const FxOrder::Order& o) { FxOrder::Order a; a.fill (-1); size_t c = 0; for (int f : o) if (m.amount[f] > 0.0f || v[fxOnParam[f]] > 0.5f) a[c++] = f; return a; };
        if (m.duck <= 0.0f || audible (order) == audible (m.order)) m.order = order; else waiting = true;
    }

    // During a dip every effect's input is faded too, so nothing stored in a delay line has an edge in it.
    const bool ducking = waiting || m.duck < 1.0f;
    float dip[maxBlock];
    if (ducking) for (int i = 0; i < n; ++i) { m.duck = std::clamp (m.duck + (waiting ? -2.0f : 2.0f) * fadeStep, 0.0f, 1.0f); dip[i] = m.duck * m.duck * (3.0f - 2.0f * m.duck); }
    auto applyDip = [&] { if (ducking) for (int i = 0; i < n; ++i) { L[i] *= dip[i]; R[i] *= dip[i]; } };

    float* io[2] { L, R };
    for (int f : m.order)
    {
        const float target = v[fxOnParam[f]] > 0.5f ? 1.0f : 0.0f;
        float& a = m.amount[f];
        if (target == 0.0f && a == 0.0f) continue;
        if (a == 0.0f) m.fx[f]->reset(); // it was off: start clean
        applyDip();
        float gate[maxBlock];
        if (a == target) { std::fill_n (gate, n, a); m.fx[f]->process (v, bpm, gate, io, n); continue; }
        float tl[maxBlock], tr[maxBlock]; float* t[2] { tl, tr };
        std::copy_n (L, n, tl); std::copy_n (R, n, tr);
        for (int i = 0; i < n; ++i) { a = target > a ? std::min (target, a + fadeStep) : std::max (target, a - fadeStep); gate[i] = a; }
        m.fx[f]->process (v, bpm, gate, t, n);
        for (int i = 0; i < n; ++i) { L[i] += gate[i] * (tl[i] - L[i]); R[i] += gate[i] * (tr[i] - R[i]); }
    }
    applyDip();

    float sum = 0; for (int i = 0; i < n; ++i) sum += std::abs (L[i]) + std::abs (R[i]);
    if (! (sum < 1.0e9f)) { reset(); std::fill_n (L, n, 0.0f); std::fill_n (R, n, 0.0f); } // last resort against a broken input
}
}
