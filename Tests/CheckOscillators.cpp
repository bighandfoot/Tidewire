#include "Checks.h"
#include <chrono>
#include <cmath>
#include <functional>
#include <random>
#include <juce_dsp/juce_dsp.h>
#include "Params.h"
#include "dsp/Oscillator.h"
using namespace tw;

namespace
{
struct Sound { std::vector<float> l, r, m; };
using Change = std::function<void (OscParams&, int sample)>;

Sound play (OscParams p, double sr, int samples, const Change& change = {}, const float* mod = nullptr, int seed = 7)
{
    static WavetableOscillator o; // large, and reused like a voice is
    o.prepare (sr);
    Sound s; s.l.resize ((size_t) samples); s.r = s.m = s.l;
    if (change) change (p, 0);
    o.noteOn (p, (uint32_t) seed);
    for (int i = 0; i < samples; i += 32)
    {
        if (change) change (p, i);
        o.process (p, mod != nullptr ? mod + i : nullptr, &s.l[(size_t) i], &s.r[(size_t) i], &s.m[(size_t) i], std::min (32, samples - i));
    }
    return s;
}
OscParams base (int table, float hz) { OscParams p; p.table = factory::table (table).get(); p.freqHz = hz; p.pos = 1; return p; }

std::vector<float> spectrum (const std::vector<float>& x, int skip, int order = 15) // magnitudes, 4-term Blackman-Harris
{
    const int n = 1 << order; juce::dsp::FFT f (order); std::vector<float> w ((size_t) n * 2);
    for (int i = 0; i < n; ++i)
    {
        const double a = 2 * juce::MathConstants<double>::pi * i / n;
        w[(size_t) i] = x[(size_t) (skip + i)] * (float) (0.35875 - 0.48829 * std::cos (a) + 0.14128 * std::cos (2 * a) - 0.01168 * std::cos (3 * a));
    }
    f.performFrequencyOnlyForwardTransform (w.data()); w.resize ((size_t) n / 2); return w;
}
double db (double x) { return 20 * std::log10 (std::max (x, 1.0e-12)); }
double rms (const std::vector<float>& x, int from = 0) { double s = 0; for (size_t i = (size_t) from; i < x.size(); ++i) s += x[i] * x[i]; return std::sqrt (s / (double) (x.size() - (size_t) from)); }

double worstAlias (const std::vector<float>& x, double sr, double hz) // loudest bin below 18 kHz that is not a harmonic, dB under the loudest harmonic
{
    auto s = spectrum (x, 4000); const double bin = sr / (2.0 * (double) s.size()); double top = 0, bad = 0;
    for (size_t i = 4; i < s.size() && (double) i * bin < 18000; ++i)
    {
        const double f = (double) i * bin, off = std::abs (f - hz * std::round (f / hz));
        if (off > 6 * bin) { if (f > 20) bad = std::max (bad, (double) s[i]); } else top = std::max (top, (double) s[i]);
    }
    return db (bad / top);
}
// Largest second difference in a window around the change, compared with the rest of the sound. A click sticks out.
double clickRatio (const std::vector<float>& x, int at, int len = 600)
{
    double in = 0, out = 0;
    for (int i = 2000; i + 1 < (int) x.size(); ++i) { const double d = std::abs (x[(size_t) i + 1] - 2 * x[(size_t) i] + x[(size_t) i - 1]); (i >= at - 2 && i < at + len ? in : out) = std::max (i >= at - 2 && i < at + len ? in : out, d); }
    return in / std::max (out, 1.0e-9);
}
void report (bool ok, const char* what, double v, const char* unit) { char b[200]; std::snprintf (b, sizeof b, "osc: %s (%.4g %s)", what, v, unit); check (ok, b); }
bool allFinite (const std::vector<float>& x, float limit) { for (float v : x) if (! std::isfinite (v) || std::abs (v) > limit) return false; return true; }
}

void checkOscillators()
{
    using Clock = std::chrono::steady_clock;
    auto ms = [] (Clock::time_point a) { return std::chrono::duration<double, std::milli> (Clock::now() - a).count(); };

    // ---- tables
    double slowest = 0, quietest = 9, loudest = 0, jump = 0, dc = 0; std::string slowName, jumpName, quietName;
    for (int i = 0; i < factory::numTables(); ++i)
    {
        const auto t0 = Clock::now(); auto t = factory::table (i); const double took = ms (t0);
        if (took > slowest) { slowest = took; slowName = t->name; }
        double prev = 0;
        for (int f = 0; f < t->numFrames(); ++f)
        {
            double s = 0, sum = 0;
            for (int m = 0; m < Wavetable::numMips; ++m) for (int k = -1; k < Wavetable::frameSize + 3; ++k) loudest = std::max (loudest, std::isfinite (t->frame (m, f)[k]) ? (double) std::abs (t->frame (m, f)[k]) : 99.0);
            for (int k = 0; k < Wavetable::frameSize; ++k) { const double v = t->frame (0, f)[k]; s += v * v; sum += v; }
            s = std::sqrt (s / Wavetable::frameSize); dc = std::max (dc, std::abs (sum / Wavetable::frameSize));
            if (s < quietest) { quietest = s; quietName = t->name; }
            if (f > 0 && std::abs (db (s / prev)) > jump) { jump = std::abs (db (s / prev)); jumpName = t->name; }
            prev = s;
        }
    }
    report (slowest < 200, ("slowest table build, " + slowName).c_str(), slowest, "ms");
    report (quietest > 0.05, ("quietest frame, " + quietName).c_str(), quietest, "rms");
    report (loudest < 1.4, "highest sample in any table and mip", loudest, "");
    report (jump < 2.0, ("largest level step between frames, " + jumpName).c_str(), jump, "dB");
    report (dc < 1.0e-4, "largest DC offset", dc, "");
    {
        auto t = factory::table (tSineSaw); bool guards = true;
        for (int m = 0; m < Wavetable::numMips; ++m) { auto* x = t->frame (m, 5); guards = guards && x[-1] == x[2047] && x[2048] == x[0] && x[2050] == x[2]; }
        check (guards, "osc: guard samples wrap");
    }

    // ---- audio import
    {
        std::vector<float> x (30000); for (size_t i = 0; i < x.size(); ++i) { const double a = 2 * juce::MathConstants<double>::pi * (double) i / 337.4; x[i] = (float) (0.5 * std::sin (a) + 0.3 * std::sin (2 * a + 1) + 0.1 * std::sin (5 * a)); }
        auto t = Wavetable::fromAudio ("x", x.data(), (int) x.size());
        double e = 0; for (int i = 0; i < 2048; ++i) { const double a = 2 * juce::MathConstants<double>::pi * i / 2048; e = std::max (e, std::abs (t->frame (0, 0)[i] - (0.5 * std::sin (a) + 0.3 * std::sin (2 * a + 1) + 0.1 * std::sin (5 * a)))); }
        report (t->numFrames() == 88 && e < 0.02, "a 337.4-sample cycle is found and cut out, worst error", e, "");
        check (Wavetable::fromAudio ("x", x.data(), 8192)->numFrames() == 4 && Wavetable::fromAudio ("x", x.data(), 600)->numFrames() == 1 && Wavetable::fromAudio ("x", x.data(), 10240, 1024)->numFrames() == 10, "osc: 2048 multiples, single cycles and given lengths");
        std::vector<std::vector<float>> quiet { std::vector<float> (2048) }; for (size_t i = 0; i < 2048; ++i) quiet[0][i] = 0.25f * factory::table (tSineSaw)->frame (0, 0)[i];
        auto q = Wavetable::fromFrames ("q", quiet); double d = 0; for (int i = 0; i < 2048; ++i) d = std::max (d, (double) std::abs (q->frame (0, 0)[i] - quiet[0][(size_t) i]));
        report (d < 1.0e-4, "edited frames come back unchanged, worst error", d, "");
    }

    // ---- pitch
    double cents = 0;
    for (double sr : { 44100.0, 48000.0, 96000.0 }) for (float hz : { 41.2f, 440.0f, 3520.0f })
    {
        auto p = base (tSineSaw, hz); p.pos = 0; auto s = play (p, sr, (int) sr * 2);
        double first = -1, last = 0; int count = 0;
        for (size_t i = 30000; i < s.l.size(); ++i) if (s.l[i - 1] <= 0 && s.l[i] > 0) { last = (double) i - s.l[i] / (s.l[i] - s.l[i - 1]); if (first < 0) first = last; else ++count; }
        cents = std::max (cents, std::abs (1200 * std::log2 (count * sr / (last - first) / hz)));
    }
    report (cents < 0.05, "worst pitch error", cents, "cents");

    // ---- aliasing and brightness
    double alias = -200, plain = -200;
    for (double sr : { 44100.0, 48000.0, 96000.0 }) for (float hz : { 987.77f, 2093.0f, 4186.0f }) plain = std::max (plain, worstAlias (play (base (tSineSaw, hz), sr, 40000).l, sr, hz));
    report (plain < -70, "saw aliasing below 18 kHz, 1 to 4 kHz notes", plain, "dB");
    for (int mode : { 1, 2, 3, 4, 5 }) { auto p = base (tSineSaw, 987.77f); p.warpMode = mode; p.warp = 0.45f; const double a = worstAlias (play (p, 48000, 40000).l, 48000, 987.77); std::printf ("      warp %d aliasing %.1f dB\n", mode, a); alias = std::max (alias, a); }
    report (alias < -35, "warped saw aliasing at B5, worst mode", alias, "dB");
    {
        double dullest = 0;
        for (float hz : { 55.0f, 233.0f, 311.0f, 440.0f, 700.0f, 1000.0f })
        {
            auto s = spectrum (play (base (tSineSaw, hz), 48000, 40000).l, 4000); auto at = [&] (int h) { double v = 0; const int c = juce::roundToInt (h * hz * 32768 / 48000); for (int k = -3; k <= 3; ++k) v = std::max (v, (double) s[(size_t) (c + k)]); return v; };
            const int h = (int) (17000 / hz); dullest = std::min (dullest, db (at (h) * h / at (1)));
        }
        report (dullest > -1.5, "saw level near 17 kHz against ideal", dullest, "dB");
    }
    {
        auto p = base (tSineSaw, 100); auto s = play (p, 48000, 96000, [] (OscParams& q, int i) { q.freqHz = 100 * std::exp2 (5.0f * (float) i / 96000); });
        double worst = 0; double prev = 0;
        for (int b = 2; b < 90; ++b) { double e = 0; for (int i = 0; i < 1000; ++i) { const double v = s.l[(size_t) (b * 1000 + i)]; e += v * v; } e = std::sqrt (e / 1000); if (b > 20) worst = std::max (worst, std::abs (db (e / prev))); prev = e; }
        report (worst < 1.0, "level step during a five-octave sweep", worst, "dB");
    }

    // ---- clicks
    const int at = 16000;
    auto click = [&] (const char* what, OscParams p, const Change& c) { const double k = clickRatio (play (p, 48000, 32000, c).l, at); report (k < 3, what, k, "x the curvature of a plain 110 Hz sine"); };
    auto sine = base (tSineSaw, 110); sine.pos = 0;
    click ("unison 1 to 9 mid-note", [&] { auto p = sine; p.detune = 0.3f; p.blend = 0.8f; p.width = 1; return p; }(), [] (OscParams& p, int i) { p.unison = i < at ? 1 : 9; });
    click ("unison 16 to 2 mid-note", [&] { auto p = sine; p.detune = 0.3f; p.blend = 0.8f; p.width = 1; return p; }(), [] (OscParams& p, int i) { p.unison = i < at ? 16 : 2; });
    {
        // A steady sine would call any new harmonic a click, so compare the jump itself: the first samples after the swap.
        auto a = factory::table (tFmSoft), b = factory::table (tSineSaw); auto p = sine;
        auto s = play (p, 48000, 32000, [&] (OscParams& q, int i) { q.table = i < at ? b.get() : a.get(); });
        double step = 0, usual = 0; for (int i = 2000; i < 30000; ++i) { auto& m = i >= at - 1 && i < at + 40 ? step : usual; m = std::max (m, (double) std::abs (s.l[(size_t) i + 1] - s.l[(size_t) i])); }
        report (step < 2.5 * usual, "table swap mid-note, step", step / usual, "x normal");
        s = play (p, 48000, 32000, [&] (OscParams& q, int i) { q.level = i < at ? 0.2f : 0.8f; q.pan = i < at ? -0.5f : 0.5f; });
        step = usual = 0; for (int i = 2000; i < 30000; ++i) { auto& m = i >= at - 1 && i < at + 40 ? step : usual; m = std::max (m, (double) std::abs (s.r[(size_t) i + 1] - s.r[(size_t) i])); }
        report (step < 4 * usual, "level and pan jump, step", step / usual, "x normal");
    }

    // ---- unison
    {
        auto p = base (tSineSaw, 220); p.detune = 0.3f; p.blend = 0.75f; p.width = 1; double lo = 99, hi = -99, one = 0;
        for (int u : { 1, 2, 3, 5, 7, 9, 12, 16 })
        {
            p.unison = u; double e = 0; for (int seed = 1; seed <= 6; ++seed) { auto s = play (p, 48000, 48000, {}, nullptr, seed); e += std::pow (rms (s.l, 2000), 2) + std::pow (rms (s.r, 2000), 2); }
            const double d = db (std::sqrt (e)); if (u == 1) one = d; lo = std::min (lo, d - one); hi = std::max (hi, d - one);
        }
        report (hi - lo < 2.5, "loudness spread over 1 to 16 voices", hi - lo, "dB");
        p.unison = 7; p.freqHz = 220; auto s = play (p, 48000, 96000); double mid = 0, sideE = 0;
        for (size_t i = 2000; i < s.l.size(); ++i) { mid += std::pow (s.l[i] + s.r[i], 2); sideE += std::pow (s.l[i] - s.r[i], 2); }
        report (sideE / mid > 0.1, "7 voices are wide, side against mid", 10 * std::log10 (sideE / mid), "dB");
        p.freqHz = 45; p.pos = 0; s = play (p, 48000, 96000); mid = sideE = 0;
        for (size_t i = 2000; i < s.l.size(); ++i) { mid += std::pow (s.l[i] + s.r[i], 2); sideE += std::pow (s.l[i] - s.r[i], 2); }
        report (sideE / mid < 0.1, "a 45 Hz fundamental stays central, side against mid", 10 * std::log10 (sideE / mid), "dB");
    }

    // ---- FM depth
    {
        std::vector<float> mod (40000); for (size_t i = 0; i < mod.size(); ++i) mod[i] = (float) std::sin (2 * juce::MathConstants<double>::pi * 110 * (double) i / 48000);
        auto p = base (tSineSaw, 55); p.pos = 0; p.warpMode = 7; p.warp = 1; auto s = spectrum (play (p, 48000, 40000, {}, mod.data()).l, 4000);
        double top = 0; for (float v : s) top = std::max (top, (double) v); int highest = 0; for (size_t i = 0; i < s.size(); ++i) if (s[i] > top * 0.1) highest = (int) i;
        report (highest * 48000.0 / 32768 > 1500, "full FM reaches up to", highest * 48000.0 / 32768, "Hz from 55 Hz");
    }

    // ---- anything goes
    std::mt19937 g (5); auto u = [&] (float a, float b) { return std::uniform_real_distribution<float> (a, b) (g); }; bool ok = true; float biggest = 0;
    for (double sr : { 44100.0, 96000.0, 192000.0 })
        for (int run = 0; run < 25; ++run)
        {
            std::vector<WavetablePtr> keep; std::vector<float> mod (6400); for (auto& v : mod) v = u (-1.5f, 1.5f);
            auto s = play ({}, sr, 6400, [&] (OscParams& p, int i)
            {
                if (i % 640 == 0 || p.table == nullptr) { keep.push_back (factory::table (run % 6 * 7 + (int) u (0, 1.99f))); p.table = keep.back().get(); p.warpMode = (int) u (0, 9.99f); p.unison = (int) u (1, 16.99f); }
                p.freqHz = std::exp2 (u (3, 14.2f)); p.pos = u (0, 1); p.warp = u (0, 1); p.detune = u (0, 1); p.blend = u (0, 1); p.width = u (0, 1); p.level = u (0, 1); p.pan = u (-1, 1); p.phaseRand = u (0, 1);
            }, mod.data(), run + 1);
            for (auto* x : { &s.l, &s.r, &s.m }) { ok = ok && allFinite (*x, 24); for (float v : *x) biggest = std::max (biggest, std::abs (v)); }
        }
    report (ok, "random parameters every 32 samples stay finite, peak", biggest, "");

    // ---- sub and noise
    {
        SubOscillator sub; sub.prepare (48000); std::vector<float> l (48000), r (48000); double worst = -200;
        for (int shape = 0; shape < 6; ++shape) { sub.noteOn(); for (int i = 0; i < 48000; i += 32) sub.process (shape, 1046.5f, 1, 0, &l[(size_t) i], &r[(size_t) i], 32); ok = ok && allFinite (l, 1.5f); worst = std::max (worst, worstAlias (l, 48000, 1046.5)); }
        report (ok && worst < -60, "sub aliasing at C6, worst shape", worst, "dB");
        sub.noteOn(); for (int i = 0; i < 48000; i += 32) sub.process (0, 43.65f, 1, 0, &l[(size_t) i], &r[(size_t) i], 32);
        auto s = spectrum (l, 4000); double top = 0, rest = 0; for (size_t i = 0; i < s.size(); ++i) { const bool near = std::abs ((double) i * 48000 / 32768 - 43.65) < 9; (near ? top : rest) = std::max (near ? top : rest, (double) s[i]); }
        report (db (rest / top) < -85, "sine sub at F1, loudest anything else", db (rest / top), "dB");
        NoiseSource noise; noise.prepare (48000); double low = 9, high = 0;
        for (int type = 0; type < 5; ++type) { noise.noteOn (3); for (int i = 0; i < 48000; i += 32) noise.process (type, 0.5f, 1, 0, &l[(size_t) i], &r[(size_t) i], 32); ok = ok && allFinite (l, 6) && allFinite (r, 6); const double e = rms (l); std::printf ("      noise %d rms %.3f\n", type, e); if (type != 3) { low = std::min (low, e); high = std::max (high, e); } }
        for (float c : { 0.0f, 1.0f }) for (int type = 0; type < 5; ++type) { noise.process (type, c, 1, 1, l.data(), r.data(), 32); ok = ok && allFinite (r, 8); }
        report (ok && db (high / low) < 6, "noise types are finite and similar in level, spread", db (high / low), "dB");
    }

    // ---- speed
    for (int unison : { 1, 7, 16 })
    {
        static WavetableOscillator o; o.prepare (48000); auto p = base (tReese, 220); p.pos = 0.37f; p.unison = unison; p.detune = 0.3f; p.blend = 0.75f; p.width = 1; o.noteOn (p, 1);
        float l[32], r[32], m[32]; double best = 1e9;
        for (int round = 0; round < 5; ++round) { const auto t0 = Clock::now(); for (int i = 0; i < 48000 * 2 / 32; ++i) { p.pos = 0.3f + 0.0001f * (float) (i % 1000); o.process (p, nullptr, l, r, m, 32); } best = std::min (best, ms (t0) / 20.0); }
        char what[80]; std::snprintf (what, sizeof what, "CPU of one core at 48 kHz, %d voices, moving position", unison);
        report (best < (unison == 7 ? 1.5 : 3.5), what, best, "%");
    }
}
