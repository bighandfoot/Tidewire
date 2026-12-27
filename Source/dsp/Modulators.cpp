#include "Modulators.h"

namespace tw
{
void Envelope::reset() { stage = Stage::Idle; level = startLevel = 0; pos = 0; sustainNow = -1; }
void Envelope::noteOn() { stage = Stage::Attack; startLevel = level; pos = 0; sustainNow = -1; }
void Envelope::noteOff() { if (stage != Stage::Idle && stage != Stage::Release) { stage = Stage::Release; startLevel = level; pos = 0; } }

// Every timed stage follows w(t) = (e^-ct - e^-c) / (1 - e^-c), which falls from exactly 1 to exactly 0 over the stage.
float Envelope::process (const EnvParams& p, float* o, int n)
{
    if (sustainNow < 0.0f) sustainNow = p.sustain;
    const float sustainStep = (p.sustain - sustainNow) / (float) std::max (n, 1);

    while (n > 0)
    {
        if (stage == Stage::Idle || stage == Stage::Sustain)
        {
            if (stage == Stage::Idle) { level = 0; if (o != nullptr) std::fill_n (o, n, 0.0f); }
            else if (o == nullptr) { sustainNow += sustainStep * (float) n; level = sustainNow; }
            else for (int i = 0; i < n; ++i) { sustainNow += sustainStep; o[i] = level = sustainNow; }
            break;
        }

        const float seconds = stage == Stage::Attack ? std::max (p.attack, 0.0005f) : stage == Stage::Hold ? p.hold
                            : stage == Stage::Decay ? std::max (p.decay, 0.001f) : std::max (p.release, 0.002f);
        const double inc = 1.0 / std::max (1.0, (double) seconds * sr);
        if (stage == Stage::Hold && seconds <= 0.0f) { stage = Stage::Decay; startLevel = level; pos = 0; continue; }
        const int left = std::max (1, (int) std::ceil ((1.0 - pos) / inc - 1.0e-6)), m = std::min (n, left);

        const double c = std::max (0.01, (stage == Stage::Attack ? 3.0 : 6.5) * (double) p.curve); // 0.01 is a straight line in practice
        const double floorE = std::exp (-c), norm = 1.0 / (1.0 - floorE), ratio = std::exp (-c * inc);
        double e = std::exp (-c * pos);
        auto levelAt = [&] (float w)
        {
            if (stage == Stage::Attack) return 1.0f - (1.0f - startLevel) * w;
            if (stage == Stage::Hold)   return level;
            if (stage == Stage::Decay)  return sustainNow + (startLevel - sustainNow) * w;
            return startLevel * w;
        };
        if (o == nullptr)
        {
            sustainNow += sustainStep * (float) m;
            level = levelAt ((float) ((std::exp (-c * (pos + inc * m)) - floorE) * norm));
        }
        else
            for (int i = 0; i < m; ++i) { e *= ratio; sustainNow += sustainStep; o[i] = level = levelAt ((float) ((e - floorE) * norm)); }
        pos += inc * m;

        if (m == left)
        {
            const auto next = stage == Stage::Attack ? Stage::Hold : stage == Stage::Hold ? Stage::Decay : stage == Stage::Decay ? Stage::Sustain : Stage::Idle;
            if (stage == Stage::Attack) level = 1.0f;
            if (stage == Stage::Decay) level = sustainNow;
            if (stage == Stage::Release) level = 0.0f;
            if (o != nullptr) o[m - 1] = level;
            stage = next; startLevel = level; pos = 0;
        }
        if (o != nullptr) o += m;
        n -= m;
    }
    level = std::clamp (level, 0.0f, 1.0f);
    return level;
}

float Lfo::read (const LfoParams& p)
{
    const double x = phase + p.phase;
    readPos = (float) (p.mode == 2 ? std::min (x, 1.0) : x - std::floor (x));
    fade = p.rise > 0.0f ? (float) std::min (1.0, age / p.rise) : 1.0f;
    return fade * p.curve->lookup (readPos);
}

void Lfo::noteOn (const LfoParams& p, double freePhase)
{
    phase = p.mode == 0 ? freePhase - std::floor (freePhase) : 0.0;
    age = 0;
    out = read (p);
}

float Lfo::process (const LfoParams& p, int n)
{
    const double step = (double) p.rateHz * n / sr;
    if (p.mode == 0 && p.songPhase >= 0) phase = p.songPhase + step; // songPhase is the start of this block, we return its end
    else phase += step;
    if (p.mode == 2) phase = std::min (phase, 1.0); else phase -= std::floor (phase);
    age += n / sr;
    const float target = read (p);
    if (p.smooth <= 0.0f) return out = target;
    const double tau = 0.25 * (double) p.smooth * p.smooth; // up to a quarter of a second
    return out += (target - out) * (float) (1.0 - std::exp (-n / (tau * sr)));
}
}
