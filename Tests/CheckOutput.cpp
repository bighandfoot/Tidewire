#include "Checks.h"
#include "SynthEngine.h"
using namespace tw;
namespace
{
struct Rig
{
    Patch patch; std::unique_ptr<SynthEngine> engine = std::make_unique<SynthEngine> (patch);
    float v[NumParams]; std::vector<float> l, r;
    Rig() { engine->prepare (48000); for (int p = 0; p < NumParams; ++p) v[p] = paramDefs[p].def; v[e1Sustain] = 1; }
    void play (std::vector<int> notes, int n)
    {
        juce::MidiBuffer m; for (int k : notes) m.addEvent (juce::MidiMessage::noteOn (1, k, 1.0f), 0);
        l.assign ((size_t) n, 0); r = l; engine->process (v, {}, m, l.data(), r.data(), n);
    }
    float live (int p) const { return engine->liveValues[(size_t) p].load(); }
};
}
void checkOutput()
{
    {
        Rig q; q.v[gVoices] = 24; q.v[gMaster] = 1; q.v[aLevel] = 1; q.v[aRand] = 0; q.v[aUnison] = 16; q.v[aTable] = tFour; q.v[aPos] = 1;
        q.v[eqOn] = 1; q.v[eqLoGain] = 24; q.v[eqHiGain] = 24;
        std::vector<int> all; for (int i = 0; i < 24; ++i) all.push_back (36 + 2 * i);
        q.play (all, 48000);
        float peak = 0; bool finite = true;
        for (size_t i = 0; i < q.l.size(); ++i) { finite = finite && std::isfinite (q.l[i]) && std::isfinite (q.r[i]); peak = std::max ({ peak, std::abs (q.l[i]), std::abs (q.r[i]) }); }
        std::printf ("      24 loud voices with boosted EQ: peak %.4f\n", peak);
        check (finite && peak > 0.9f && peak <= 1.0f, "output never exceeds full scale");
    }
    {
        Rig q; q.v[macro1] = 1; q.patch.connect (srcMacro1, aSemi, 3.5f / 24.0f, false);
        q.play ({ 69 }, 48000);
        int cross = 0; for (size_t i = 1; i < q.l.size(); ++i) cross += q.l[i - 1] <= 0 && q.l[i] > 0;
        std::printf ("      +3.5 semitones from A4: %d Hz (expect 539)\n", cross);
        check (std::abs (cross - 538.6f) < 2.5f, "pitch modulation lands between semitones");
    }
    {
        Rig q; q.v[l1Sync] = 0; q.v[l1Rate] = 0.01f; q.v[l1Rise] = 1;
        q.patch.lfos[0].setPoints ({ { 0, 0, 0 }, { 1, 0, 0 } }); // held at 0, so bipolar means full negative and only the rise moves
        q.patch.connect (srcLfo1, aSemi, 0.5f, true);
        q.play ({ 69 }, 480); const float start = q.live (aSemi);
        q.play ({}, 24000);   const float half = q.live (aSemi);
        q.play ({}, 48000);   const float full = q.live (aSemi);
        std::printf ("      bipolar LFO with 1 s rise: %.2f, %.2f, %.2f semitones\n", start, half, full);
        check (std::abs (start) < 0.3f && std::abs (half + 6) < 0.6f && std::abs (full + 12) < 0.6f, "a rising bipolar LFO grows out of the centre");
    }
}
