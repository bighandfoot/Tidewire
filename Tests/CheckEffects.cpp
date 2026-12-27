// Filter, envelopes, LFOs and effects, all measured from their output.
#include "Checks.h"
#include <chrono>
#include <complex>
#include <random>
#include <string>
#include <juce_audio_basics/juce_audio_basics.h>
#include "dsp/Effects.h"
#include "dsp/Filter.h"
#include "dsp/Modulators.h"
using namespace tw;

namespace
{
constexpr int block = 32;
using Buf = std::vector<float>;
std::mt19937 rng (7);
float rnd (float a, float b) { return std::uniform_real_distribution<float> (a, b) (rng); }
const char* filterNames[13] = { "Low 12", "Low 24", "Ladder", "High 12", "High 24", "Band 12", "Band 24", "Notch", "Peak", "Comb +", "Comb -", "Vowel", "Phase" };

double level (const Buf& x, double hz, double sr, size_t from = 0, size_t to = 0) // amplitude of one frequency (Hann window)
{
    if (to == 0) to = x.size();
    std::complex<double> s = 0; double w = 0; const double n = (double) (to - from);
    for (size_t i = from; i < to; ++i) { const double h = 0.5 - 0.5 * std::cos (6.283185307179586 * (double) (i - from) / n); s += h * x[i] * std::polar (1.0, -6.283185307179586 * hz * (double) i / sr); w += h; }
    return 2.0 * std::abs (s) / w;
}
double db (double x) { return 20.0 * std::log10 (std::max (x, 1.0e-12)); }
float peak (const Buf& x) { float p = 0; for (float v : x) p = std::max (p, std::isfinite (v) ? std::abs (v) : 1.0e30f); return p; }
double rms (const Buf& x, size_t a, size_t b) { double s = 0; for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i]; return std::sqrt (s / (double) (b - a)); }
Buf sine (double hz, double sr, size_t n, float amp) { Buf b (n); for (size_t i = 0; i < n; ++i) b[i] = amp * (float) std::sin (6.283185307179586 * hz * (double) i / sr); return b; }
Buf noise (size_t n, float amp) { Buf b (n); for (auto& v : b) v = rnd (-amp, amp); return b; }
// Largest third difference: tiny for a low sine, large for a step.
float click (const Buf& x, size_t from) { float m = 0; for (size_t i = std::max<size_t> (from, 3); i < x.size(); ++i) m = std::max (m, std::abs (x[i] - 3 * x[i - 1] + 3 * x[i - 2] - x[i - 3])); return m; }
void report (bool ok, const std::string& s) { check (ok, s.c_str()); }
std::string f (const char* fmt, double a, double b = 0, double c = 0, double d = 0) { char t[200]; std::snprintf (t, sizeof (t), fmt, a, b, c, d); return t; }

struct Rack
{
    float v[NumParams]; FxOrder order; EffectsRack fx; double sr, bpm = 120;
    explicit Rack (double s) : sr (s) { for (int p = 0; p < NumParams; ++p) v[p] = paramDefs[p].def; fx.prepare (s); }
    template <class F> void run (Buf& l, Buf& r, F&& each) { for (size_t i = 0; i < l.size(); i += block) { each (i); fx.process (v, order.get(), bpm, &l[i], &r[i], (int) std::min<size_t> (block, l.size() - i)); } }
    void run (Buf& l, Buf& r) { run (l, r, [] (size_t) {}); }
};

void filters()
{
    double worst = 0; std::string where;
    for (int t = 0; t < 13; ++t) for (float cut : { 200.0f, 1000.0f, 6000.0f }) for (float reso : { 0.0f, 0.6f })
    {
        FilterParams p { t, cut, reso, 0, 1 };
        StereoFilter flt; flt.prepare (48000);
        Buf l (24000, 0.0f), r (24000, 0.0f); l[0] = r[0] = 0.01f;
        for (size_t i = 0; i < l.size(); i += block) flt.process (p, &l[i], &r[i], block);
        for (double hz = 30; hz < 20000; hz *= 1.31)
        {
            std::complex<double> s = 0, z = std::polar (1.0, -6.283185307179586 * hz / 48000), w = 1;
            for (float x : l) { s += (double) x * w; w *= z; }
            const double got = db (std::abs (s) * 100), want = filterResponseDb (p, 48000, (float) hz);
            if (want < -60) continue;
            if (std::abs (got - want) > worst) { worst = std::abs (got - want); where = std::string (filterNames[t]) + f (" cutoff %.0f reso %.1f at %.0f Hz", cut, reso, hz); }
        }
    }
    report (worst < 0.5, f ("filter curve matches the audio, worst error %.3f dB (", worst) + where + ")");

    for (double sr : { 44100.0, 96000.0, 192000.0 })
    {
        float top = 0; int badType = -1;
        for (int t = 0; t < 14; ++t) // 13 = random type as well
        {
            StereoFilter flt; flt.prepare (sr);
            Buf l = noise ((size_t) sr / 2 / block * block, 1), r = noise (l.size(), 1);
            for (size_t i = 0; i < l.size(); i += block)
                flt.process ({ t < 13 ? t : (int) rnd (0, 12.99f), 20.0f * std::pow (1000.0f, rnd (0, 1)), rnd (0, 1) > 0.5f ? 1.0f : rnd (0, 1), rnd (0, 1), rnd (0, 1) }, &l[i], &r[i], block);
            const float p = std::max (peak (l), peak (r)); if (p > top) { top = p; badType = t; }
        }
        report (top < 25.0f, f ("filter stays bounded with random jumps at %.0f Hz, peak %.1f (type %.0f)", sr, top, badType));
    }

    Buf l = sine (220, 48000, 48000 * 3, 0.5f), r = l; StereoFilter flt; flt.prepare (48000);
    for (size_t i = 0; i < l.size(); i += block) flt.process ({ (int) (i / 2400) % 13, 900, 0.3f, 0, 1 }, &l[i], &r[i], block);
    Buf hard = sine (220, 48000, 4800, 0.5f); for (size_t i = 2430; i < hard.size(); ++i) hard[i] *= 0.5f;
    report (click (l, 4800) < 0.1f * click (hard, 100), f ("changing the filter type does not click (%.4f, a hard cut is %.4f)", click (l, 4800), click (hard, 100)));

    double lo = 1.0e9, hi = -1.0e9;
    for (float d = 0; d <= 1.001f; d += 0.1f)
    {
        Buf a = sine (110, 48000, 24000, 0.5f), b = a; StereoFilter x; x.prepare (48000);
        for (size_t i = 0; i < a.size(); i += block) x.process ({ 0, 5000, 0, d, 1 }, &a[i], &b[i], block);
        const double q = db (rms (a, 12000, 24000)); lo = std::min (lo, q); hi = std::max (hi, q);
    }
    report (hi - lo < 4.0, f ("filter drive is level-matched within %.1f dB", hi - lo));
}

void modulators()
{
    const double sr = 48000;
    double worst = 0;
    for (float curve : { 0.0f, 0.6f, 1.0f }) for (float a : { 0.001f, 0.01f, 0.25f }) for (int n : { 32, 7 })
    {
        Envelope e; e.prepare (sr); e.noteOn();
        const EnvParams p { a, 0.02f, 0.1f, 0.5f, 0.05f, curve };
        Buf o; float t[32]; auto run = [&] (double s) { const size_t stop = o.size() + (size_t) std::llround (s * sr); while (o.size() < stop) { const int k = (int) std::min<size_t> ((size_t) n, stop - o.size()); e.process (p, t, k); o.insert (o.end(), t, t + k); } };
        run (a + 0.02 + 0.1 + 0.05);
        size_t top = 0; while (o[top] < 1.0f) ++top;
        size_t drop = top; while (o[drop] >= 1.0f) ++drop;
        size_t flat = drop; while (o[flat] > 0.5f + 1.0e-6f) ++flat;
        const size_t rel = o.size(); e.noteOff(); run (0.06);
        size_t end = rel; while (end < o.size() && o[end] > 0) ++end;
        const double err[4] = { (double) (top + 1) - a * sr, (double) (drop - top - 1) - 0.02 * sr, (double) (flat - drop + 1) - 0.1 * sr, (double) (end - rel + 1) - 0.05 * sr };
        for (double x : err) worst = std::max (worst, std::abs (x));
        if (e.isActive()) worst = 1.0e9;
    }
    report (worst <= 2, f ("envelope stages last as long as set, worst error %.0f samples", worst));

    Envelope a, b; a.prepare (sr); b.prepare (sr); float diff = 0, t[32];
    for (int i = 0; i < 3000; ++i)
    {
        const EnvParams p { 0.03f, 0.01f, 0.08f, 0.4f, 0.06f, 0.6f };
        if (i % 250 == 0) { a.noteOn(); b.noteOn(); } if (i % 250 == 170) { a.noteOff(); b.noteOff(); }
        diff = std::max (diff, std::abs (a.process (p, t, 32) - b.process (p, nullptr, 32)));
    }
    report (diff < 1.0e-4f, f ("control-rate and audio-rate envelopes agree (%.6f)", diff));

    Envelope r; r.prepare (sr); r.noteOn(); Buf o; const EnvParams p { 0.005f, 0, 0.2f, 0.7f, 0.1f, 0.6f };
    for (int i = 0; i < 600; ++i) { if (i % 60 == 40) r.noteOff(); if (i % 60 == 50) r.noteOn(); r.process (p, t, 32); o.insert (o.end(), t, t + 32); }
    float step = 0; for (size_t i = 1; i < o.size(); ++i) step = std::max (step, std::abs (o[i] - o[i - 1]));
    report (step < 0.02f, f ("retriggering continues from the current level, largest step %.4f", step));

    LfoCurve saw; saw.setPoints ({ { 0, 0, 0 }, { 1, 1, 0 } });
    Lfo l; l.prepare (sr); LfoParams q { &saw, 7.3f, 1, 0, 0, 0 }; l.noteOn (q, 0);
    int wraps = 0; float last = 0; for (int i = 0; i < 15000; ++i) { const float x = l.process (q, 32); wraps += x < last; last = x; }
    report (std::abs (wraps - 73) <= 0, f ("LFO at 7.3 Hz makes %.0f cycles in 10 s", wraps));
    q.mode = 2; q.rateHz = 8; l.noteOn (q, 0); float at = 0, end = 0;
    for (int i = 1; i <= 400; ++i) { const float x = l.process (q, 32); at = std::max (at, std::abs (x - std::min (1.0f, (float) i * 32 * 8 / 48000))); end = x; }
    report (at < 1.0e-3f && end == 1.0f, f ("a 1/16-note one-shot follows its curve within %.5f and holds its end", at));
    q.mode = 0; q.rateHz = 2; float e = 0; l.noteOn (q, 0.3);
    for (int i = 0; i < 3000; ++i) { const double ph = 0.3 + i * 32 * 2 / sr; q.songPhase = ph - std::floor (ph); const float x = l.process (q, 32); double w = ph + 64 / sr; w -= std::floor (w); e = std::max (e, std::abs (x - (float) w)); }
    report (e < 1.0e-3f, f ("a song-locked LFO stays on the song position within %.5f", e));
    q = { &saw, 1, 1, 0.999f, 0.5f, 0 }; saw.setPoints ({ { 0, 1, 0 }, { 1, 1, 0 } }); l.noteOn (q, 0); float half = 0;
    for (int i = 0; i < 375; ++i) half = l.process (q, 32);
    report (std::abs (half - 0.5f) < 0.01f, f ("LFO rise reaches %.3f half way", half));
}

void effects()
{
    const double sr = 48000;
    {
        Rack k (sr); Buf l = noise (9600, 1), r = noise (9600, 1), l0 = l, r0 = r; k.run (l, r);
        report (l == l0 && r == r0, "with everything off the effects pass audio through bit for bit");
        const int mixes[] = { dsMix, phMix, chMix, spMix, coMix, dlMix, rvMix }, sw[] = { dsOn, phOn, chOn, spOn, coOn, dlOn, rvOn };
        double worst = 0;
        for (int i = 1; i < 7; ++i) { Rack m (sr); m.v[sw[i]] = 1; m.v[mixes[i]] = 0; Buf a = l0, b = r0; m.run (a, b); for (size_t s = 0; s < a.size(); ++s) worst = std::max (worst, (double) std::abs (a[s] - l0[s])); }
        report (worst < 1.0e-5, f ("mix at 0 leaves the dry sound alone (%.7f)", worst));
        Rack e (sr); e.v[eqOn] = 1; Buf a = l0, b = r0; e.run (a, b); double d = 0; for (size_t s = 0; s < a.size(); ++s) d = std::max (d, (double) std::abs (a[s] - l0[s]));
        report (d < 1.0e-4, f ("a flat EQ changes nothing (%.7f)", d));
        Rack g (sr); g.v[eqOn] = 1; g.v[eqLoGain] = 9; g.v[eqHiGain] = -12; g.v[eqLoFreq] = 200; g.v[eqHiFreq] = 4000;
        double got[2]; int n = 0; for (double hz : { 40.0, 18000.0 }) { Buf x = sine (hz, sr, 48000, 0.1f), y = x; g.run (x, y); got[n++] = db (level (x, hz, sr, 24000) / 0.1); }
        report (std::abs (got[0] - 9) < 0.7 && std::abs (got[1] + 12) < 0.7, f ("EQ shelves reach +9 / -12 dB: %.2f / %.2f", got[0], got[1]));
    }
    for (double rate : { 44100.0, 96000.0, 192000.0 })
    {
        Rack k (rate); for (int p : fxOnParam) k.v[p] = 1;
        Buf l = noise ((size_t) rate * 2 / block * block, 1), r = noise (l.size(), 1);
        k.run (l, r, [&] (size_t i)
        {
            if (i % (block * 4) != 0) return;
            for (int p = dsOn; p < NumParams; ++p) if (rnd (0, 1) < 0.25f) k.v[p] = fromNorm (p, rnd (0, 1) < 0.2f ? 1.0f : rnd (0, 1));
            if (rnd (0, 1) < 0.02f) { auto o = k.order.get(); std::shuffle (o.begin(), o.end(), rng); k.order.set (o); }
        });
        // Up to 24 dB of EQ and 24 dB of make-up gain are legitimate, so the bound is generous.
        report (std::max (peak (l), peak (r)) < 5000.0f, f ("the whole rack stays bounded under random settings at %.0f Hz, peak %.0f", rate, std::max (peak (l), peak (r))));
    }
    {
        double lo = 1.0e9, hi = -1.0e9;
        for (int mode = 0; mode < 6; ++mode) for (float d : { 0.0f, 0.3f, 0.7f, 1.0f })
        {
            Rack k (sr); k.v[dsOn] = 1; k.v[dsMode] = (float) mode; k.v[dsDrive] = d; Buf l = sine (110, sr, 24000, 0.4f), r = l; k.run (l, r);
            const double q = db (rms (l, 12000, 24000) / 0.2828); lo = std::min (lo, q); hi = std::max (hi, q);
        }
        report (lo > -7 && hi < 7, f ("drive modes keep the level between %.1f and +%.1f dB", lo, hi));
        Rack k (sr); k.v[dsOn] = 1; k.v[dsDrive] = 0.7f; Buf l = sine (5000, sr, 48000, 0.4f), r = l; k.run (l, r);
        const double al = db (std::max (level (l, 13000, sr, 24000), level (l, 3000, sr, 24000)) / level (l, 5000, sr, 24000));
        report (al < -45, f ("drive aliasing on a 5 kHz tone is %.0f dB below it", al));
    }
    {
        Rack k (sr); k.v[dlOn] = 1; k.v[dlDiv] = 9; k.v[dlTone] = 1; k.v[dlFeed] = 0.5f; // dotted 1/8 at 120 = 375 ms
        Buf l (96000, 0.0f), r = l; for (size_t i = 0; i < 64; ++i) l[i] = r[i] = 0.5f; k.run (l, r);
        auto energy = [&] (const Buf& b, size_t at) { return rms (b, at, at + 80); };
        size_t first = 200; while (first < l.size() && std::abs (l[first]) < 0.02f) ++first;
        report (std::abs ((int) first - 18000) <= 2, f ("a dotted 1/8 delay at 120 BPM lands after %.2f ms (375)", (double) first / 48));
        report (energy (r, 36000) > 5 * energy (l, 36000) && energy (l, 54000) > 5 * energy (r, 54000) && energy (l, 18000) > 5 * energy (r, 18000), "ping-pong echoes alternate left, right, left");
        report (std::abs (energy (r, 36000) / energy (l, 18000) - 0.5) < 0.06, f ("delay feedback of 0.5 measures %.3f", energy (r, 36000) / energy (l, 18000)));
    }
    for (float t60 : { 0.8f, 2.0f, 6.0f })
    {
        Rack k (sr); k.v[rvOn] = 1; k.v[rvMix] = 1; k.v[rvDecay] = t60; k.v[rvDamp] = 0.2f;
        const size_t n = (size_t) (sr * (1.0 + t60)) / block * block; Buf l (n, 0.0f), r (n, 0.0f);
        for (size_t i = 0; i < 2400; ++i) l[i] = r[i] = 0.5f * (float) std::sin (6.283185307 * 500 * (double) i / sr) * (float) std::sin (3.14159 * (double) i / 2400);
        k.run (l, r);
        const size_t a = 9600, b = a + (size_t) (0.5 * t60 * sr), w = (size_t) (0.1 * t60 * sr);
        const double slope = db (rms (l, b, b + w) / rms (l, a, a + w)) / (0.5 * t60);
        report (std::abs (-60 / slope / t60 - 1) < 0.15, f ("reverb decay set to %.1f s measures %.2f s", t60, -60 / slope));
    }
    {
        // Echo density: in dense, Gaussian-like reverb 31.7 % of samples lie outside one standard deviation. Ringing or sparse tails do not.
        Rack k (sr); k.v[rvOn] = 1; k.v[rvMix] = 1; k.v[rvDecay] = 4; k.v[rvDamp] = 0; k.v[rvPre] = 0; Buf l (96000, 0.0f), r = l; l[0] = r[0] = 1; k.run (l, r);
        auto density = [&] (size_t at) { const double s = rms (l, at, at + 1920); int c = 0; for (size_t i = at; i < at + 1920; ++i) c += std::abs (l[i]) > s; return c / 1920.0 / 0.3173; };
        report (density (7200) > 0.85 && density (48000) > 0.9, f ("reverb echo density is %.2f after 150 ms and %.2f after 1 s (1 = ideal)", density (7200), density (48000)));
        double top = 0, sum = 0; int c = 0; for (double hz = 300; hz < 3000; hz += 2.3) { const double q = level (l, hz, sr, 24000, 72000); top = std::max (top, q); sum += q * q; ++c; }
        report (db (top / std::sqrt (sum / c)) < 13, f ("no ringing: the strongest tail resonance is %.1f dB above average", db (top / std::sqrt (sum / c))));
        double corr = 0, ll = 0, rr = 0; for (size_t i = 9600; i < 48000; ++i) { corr += l[i] * r[i]; ll += l[i] * l[i]; rr += r[i] * r[i]; }
        report (std::abs (corr / std::sqrt (ll * rr)) < 0.2, f ("a mono input gives a wide tail, correlation %.2f", corr / std::sqrt (ll * rr)));
    }
    {
        Rack k (sr); k.v[coOn] = 1; k.v[coAttack] = 1; Buf l = sine (300, sr, 48000, 0.7f), r = l; k.run (l, r);
        const double in = db (0.7), want = -18 + (in + 18) / 4, got = db (level (l, 300, sr, 24000));
        report (std::abs (got - want) < 1.2, f ("compressor 4:1 at -18 dB: %.1f dB in gives %.1f (expected %.1f)", in, got, want));
        double out[2]; int n = 0;
        for (float amp : { 0.02f, 0.5f }) { Rack m (sr); m.v[coOn] = m.v[coMulti] = 1; m.v[coThresh] = -30; m.v[coRatio] = 10; m.v[coAttack] = 3; Buf a = noise (96000, amp), b = a; m.run (a, b); out[n++] = db (rms (a, 48000, 96000)); }
        report (out[1] - out[0] < 9, f ("multiband mode squashes a 28 dB level difference to %.1f dB", out[1] - out[0]));
        double worst = 0; for (double hz = 40; hz < 18000; hz *= 1.6) { Rack m (sr); m.v[coOn] = m.v[coMulti] = 1; m.v[coMix] = 0; Buf a = sine (hz, sr, 24000, 0.3f), b = a; m.run (a, b); worst = std::max (worst, std::abs (db (level (a, hz, sr, 12000) / 0.3))); }
        report (worst < 0.1, f ("the three bands add up flat within %.3f dB", worst));
    }
    {
        double lo = 9, hi = -99; for (int voices = 1; voices <= 7; ++voices) { Rack k (sr); k.v[spOn] = 1; k.v[spMix] = 1; k.v[spVoices] = (float) voices; Buf l = noise (96000, 0.3f), r = noise (96000, 0.3f); const double a = rms (l, 24000, 96000); k.run (l, r); const double q = db (rms (l, 24000, 96000) / a); lo = std::min (lo, q); hi = std::max (hi, q); }
        report (hi - lo < 5 && std::abs (hi) < 5, f ("spread keeps its level for 1 to 7 voices: %.1f to %.1f dB", lo, hi));
    }
    {
        // Each effect is switched, and the order changed, over a quiet low sine. A hard edit of the same tone is the yardstick.
        Buf hard = sine (110, sr, 4800, 0.4f); for (size_t i = 2500; i < hard.size(); ++i) hard[i] = 0; const float ref = click (hard, 100);
        for (int x = 0; x < NumFx; ++x)
        {
            Rack k (sr), still (sr); still.v[fxOnParam[x]] = 1; k.v[eqLoGain] = still.v[eqLoGain] = 6;
            Buf l = sine (110, sr, 96000, 0.4f), r = l, a = l, b = l; still.run (a, b);
            k.run (l, r, [&] (size_t i) { k.v[fxOnParam[x]] = (float) ((i / 9600) & 1); });
            report (click (l, 100) < 0.05f * ref + 1.5f * click (a, 9600), std::string (fxNames[x]) + f (" switches without a click (%.4f, steady %.4f, hard cut %.4f)", click (l, 100), click (a, 9600), ref));
        }
        Rack k (sr); k.v[eqOn] = k.v[phOn] = k.v[chOn] = 1; Buf l = sine (110, sr, 96000, 0.4f), r = l;
        k.run (l, r, [&] (size_t i) { if (i % 9600 == 0) { auto o = k.order.get(); std::swap (o[fxPhaser], o[fxEq]); std::swap (o[fxChorus], o[0]); k.order.set (o); } });
        report (click (l, 4800) < 0.05f * ref, f ("reordering does not click (%.4f, hard cut %.4f)", click (l, 4800), ref));
        Rack d (sr); d.v[dlOn] = 1; d.v[dlTone] = 0.5f; l = sine (110, sr, 96000, 0.4f); r = l; d.run (l, r, [&] (size_t i) { d.v[dlDiv] = (i / 19200) & 1 ? 10.0f : 12.0f; });
        report (click (l, 4800) < 0.05f * ref, f ("changing the delay note value does not click (%.4f)", click (l, 4800)));
    }
}

void speed()
{
    using Clock = std::chrono::steady_clock;
    // Best of five short runs, so other work on the machine does not count. Result: share of one core at 48 kHz.
    auto cost = [] (auto&& one) { double best = 1.0e9; for (int k = 0; k < 5; ++k) { const auto t = Clock::now(); for (int i = 0; i < 1500; ++i) one(); best = std::min (best, std::chrono::duration<double> (Clock::now() - t).count()); } return 100.0 * best; };
    Buf l = noise (block, 0.3f), r = l, a, b; double worst = 0; int slow = 0;
    for (int t = 0; t < 13; ++t) { StereoFilter x; x.prepare (48000); const double c = cost ([&] { a = l; b = r; x.process ({ t, 1000, 0.5f, 0.3f, 1 }, a.data(), b.data(), block); }); if (c > worst) { worst = c; slow = t; } }
    report (worst < 1.5, f ("one voice's filter costs at most %.2f %% of a core (", worst) + filterNames[slow] + ")");
    Rack off (48000); const double idle = cost ([&] { off.fx.process (off.v, off.order.get(), 120, a.data(), b.data(), block); });
    Rack on (48000); std::string parts;
    for (int x = 0; x < NumFx; ++x) { Rack k (48000); k.v[fxOnParam[x]] = 1; k.v[coMulti] = 1; on.v[fxOnParam[x]] = 1; parts += std::string (x ? ", " : "") + fxNames[x] + f (" %.2f", cost ([&] { a = l; b = r; k.fx.process (k.v, k.order.get(), 120, a.data(), b.data(), block); })); }
    on.v[coMulti] = 1; const double all = cost ([&] { a = l; b = r; on.fx.process (on.v, on.order.get(), 120, a.data(), b.data(), block); });
    report (all < 12 && idle < 0.05, f ("the full rack costs %.2f %% of a core, %.3f %% when off (", all, idle) + parts + ")");
}
}

void checkEffects()
{
    juce::ScopedNoDenormals noDenormals;
    filters(); modulators(); effects(); speed();
}
