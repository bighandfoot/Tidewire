// TidewireHost vst3 <path>       loads the plugin like a DAW: scan, play, automate, save, reload, open the window
// TidewireHost presets <from> <to> plays factory presets through the processor: sound, saved state, CPU time
#include <cstdio>
#include <cstring>
#include "OwnDesktop.h"
#include "PluginProcessor.h"
#include "ui/PluginEditor.h"
static int bad = 0;
static void check (bool ok, const juce::String& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); if (! ok) ++bad; }

static float play (juce::AudioProcessor& p, std::vector<int> notes, int blocks, bool stop, double* ms = nullptr)
{
    juce::AudioBuffer<float> b (2, 256); float peak = 0;
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    for (int i = 0; i < blocks; ++i)
    {
        juce::MidiBuffer m; b.clear();
        if (i == 0) for (int n : notes) m.addEvent (juce::MidiMessage::noteOn (1, n, 0.8f), 0);
        if (stop && i == blocks - 1) for (int n : notes) m.addEvent (juce::MidiMessage::noteOff (1, n), 0);
        p.processBlock (b, m);
        for (int c = 0; c < 2; ++c) for (int s = 0; s < 256; ++s) { const float x = std::abs (b.getSample (c, s)); if (! (x <= 1.001f)) return -1; peak = std::max (peak, x); }
    }
    if (ms != nullptr) *ms = juce::Time::getMillisecondCounterHiRes() - t0;
    return peak;
}

static void hostTest (const juce::String& path)
{
    juce::VST3PluginFormat format; juce::OwnedArray<juce::PluginDescription> found;
    format.findAllTypesForFile (found, path);
    check (found.size() == 1, "scan finds one plugin");
    if (found.isEmpty()) return;
    check (found[0]->isInstrument, "it is listed as an instrument: " + found[0]->name + ", " + found[0]->category);
    juce::String error;
    auto a = format.createInstanceFromDescription (*found[0], 48000, 256, error);
    check (a != nullptr, "it loads " + error);
    if (a == nullptr) return;
    a->prepareToPlay (48000, 256);
    check (a->getParameters().size() >= tw::NumParams, juce::String (a->getParameters().size()) + " parameters visible to the host");
    const float peak = play (*a, { 48, 60, 67 }, 100, true);
    check (peak > 0.01f, "a chord plays, peak " + juce::String (peak, 3));
    auto named = [] (juce::AudioProcessor& p, const char* n) -> juce::AudioProcessorParameter* { for (auto* q : p.getParameters()) if (q->getName (64) == n) return q; return nullptr; };
    auto* cut = named (*a, "Filter Cutoff");
    check (cut != nullptr, "parameters have their names");
    if (cut != nullptr) cut->setValue (0.3f);
    play (*a, {}, 20, false);
    juce::MemoryBlock state; a->getStateInformation (state);
    auto b = format.createInstanceFromDescription (*found[0], 44100, 256, error);
    check (b != nullptr, "a second copy loads next to the first");
    if (b != nullptr)
    {
        b->setStateInformation (state.getData(), (int) state.getSize());
        b->prepareToPlay (44100, 256); play (*b, { 60 }, 20, true);
        auto* c = named (*b, "Filter Cutoff");
        check (c != nullptr && std::abs (c->getValue() - 0.3f) < 0.001f, "the saved project restores an automated value");
    }
    for (double sr : { 44100.0, 96000.0, 192000.0 }) { a->releaseResources(); a->prepareToPlay (sr, 256); check (play (*a, { 60 }, 60, true) > 0.01f, "plays at " + juce::String (sr) + " Hz"); }
    for (int i = 0; i < 3; ++i)
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (a->createEditorIfNeeded());
        check (ed != nullptr && ed->getWidth() > 400, "window opens, " + (ed != nullptr ? juce::String (ed->getWidth()) + "x" + juce::String (ed->getHeight()) : juce::String()));
        if (ed == nullptr) break;
        ed->setOpaque (true); ed->addToDesktop (0); ed->setTopLeftPosition (-4000, 0); ed->setVisible (true); // a real window, off screen
        for (int k = 0; k < 10; ++k) { play (*a, { 60 + k }, 4, true); juce::MessageManager::getInstance()->runDispatchLoopUntil (30); }
    }
    check (true, "window closed three times while playing");
}

static void presetTest (int from, int to)
{
    auto p = std::make_unique<TidewireProcessor>(); auto q = std::make_unique<TidewireProcessor>();
    p->setPlayConfigDetails (0, 2, 48000, 256); p->prepareToPlay (48000, 256);
    double worst = 0; juce::String worstName; int count = 0;
    for (int i = from; i < std::min (to, (int) tw::factoryPresets().size()); ++i, ++count)
    {
        p->loadPreset (i); p->reset();
        const juce::String name = p->presetName;
        const juce::String cat (tw::factoryPresets()[(size_t) i].category);
        const bool low = cat.contains ("Bass") && cat != "Future Bass";
        double ms = 0; const int blocks = 375; // 2 s
        const float peak = play (*p, low ? std::vector<int> { 36 } : std::vector<int> { 48, 55, 60, 64, 67, 71 }, blocks, true, &ms);
        if (peak < 0.02f) check (false, name + ": silent, too loud or not finite, peak " + juce::String (peak, 3));
        const double load = ms / (blocks * 256 / 48.0) * 100.0;
        if (load > worst) { worst = load; worstName = name; }
        juce::MemoryBlock s; p->getStateInformation (s); q->setStateInformation (s.getData(), (int) s.getSize());
        bool same = q->presetName == name && q->patch.fxOrder.get() == p->patch.fxOrder.get() && q->macroNames == p->macroNames;
        for (int k = 0; k < tw::NumParams; ++k) same = same && std::abs (tw::toNorm (k, p->value (k)) - tw::toNorm (k, q->value (k))) < 1.0e-4f;
        int mp = 0, mq = 0; for (auto& m : p->patch.mods) mp += m.used(); for (auto& m : q->patch.mods) mq += m.used();
        if (! same || mp != mq) check (false, name + ": saved state differs");
    }
    check (count > 0 && bad == 0, juce::String (count) + " presets play and reload; heaviest " + worstName + " at " + juce::String (worst, 1) + " % of one core");
    if (from == 0)
    {
        // Leave a gliding mono patch without a reset, as a user does, then play one note on Init: it must start on pitch.
        p->loadPreset (0); p->setValue (tw::gMono, 1); p->setValue (tw::gGlide, 1.5f); play (*p, { 36 }, 40, true); play (*p, {}, 60, false);
        p->loadPreset (0);
        {
            juce::AudioBuffer<float> b (2, 9600); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 69, 0.8f), 0); p->processBlock (b, m);
            int cross = 0; for (int s = 1; s < 9600; ++s) cross += b.getSample (0, s - 1) <= 0 && b.getSample (0, s) > 0;
            check (std::abs (cross - 88) <= 2, "first note after a preset change is on pitch: " + juce::String (cross * 5) + " Hz (expect 440)");
        }
        // The on-screen wheel: vibrato aside, a full bend up with the default range is two semitones.
        p->loadPreset (0); p->reset(); p->setValue (tw::e1Sustain, 1);
        p->postMidi (juce::MidiMessage::pitchWheel (1, 16383));
        juce::AudioBuffer<float> b (2, 48000); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 69, 0.8f), 0); p->processBlock (b, m);
        int cross = 0; for (int s = 1; s < 48000; ++s) cross += b.getSample (0, s - 1) <= 0 && b.getSample (0, s) > 0;
        check (std::abs (cross - 494) < 4, "on-screen pitch wheel bends A4 to " + juce::String (cross) + " Hz (expect 494)");
    }
}

int main (int argc, char** argv)
{
    if (! useOwnDesktop()) { std::printf ("no desktop for the tests\n"); return 2; }
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && std::strcmp (argv[1], "vst3") == 0) hostTest (juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[2])).getFullPathName());
    else if (argc > 3) presetTest (std::atoi (argv[2]), std::atoi (argv[3]));
    else return 2;
    std::printf ("%d failed\n", bad);
    return bad == 0 ? 0 : 1;
}
