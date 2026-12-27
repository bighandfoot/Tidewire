#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "Presets.h"
#include "SynthEngine.h"

class TidewireProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    TidewireProcessor();
    ~TidewireProcessor() override { stopTimer(); }

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void reset() override { engine.reset(); }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Tidewire"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- everything below is for the editor, on the message thread ----
    tw::Patch patch;
    tw::SynthEngine engine { patch };
    juce::AudioProcessorValueTreeState params; // parameter IDs are tw::paramDefs[p].id
    juce::MidiKeyboardState keyboard;          // on-screen keyboard; merged into the audio callback
    void postMidi (const juce::MidiMessage&);  // wheels and other short messages from the editor; message thread only
    juce::RangedAudioParameter* param (int p) const { return handles[(size_t) p]; }
    float value (int p) const { return raw[(size_t) p]->load(); } // real units, unmodulated
    void setValue (int p, float realValue);                       // as one host gesture

    tw::WavetablePtr table (int osc) const { return engine.getTable (osc); }
    juce::String tableName (int osc) const;
    bool hasUserTable (int osc) const { return user[(size_t) osc].audio.size() > 0; }
    void pickFactoryTable (int osc, int index);
    bool loadUserTable (int osc, const juce::File&); // false if the file cannot be read
    // Wavetable editor: read frames with table (osc)->frame (0, i), hand the edited set back (each frameSize long, -1..1).
    void setUserFrames (int osc, const juce::String& name, const std::vector<std::vector<float>>& frames);

    juce::String presetName { "Init" };
    int presetIndex = 0;                 // factory preset, or -1 for a user file
    juce::StringArray macroNames { "Macro 1", "Macro 2", "Macro 3", "Macro 4" };
    void loadPreset (int factoryIndex);
    bool savePresetFile (const juce::File&);
    bool loadPresetFile (const juce::File&);
    static juce::File userPresetFolder(); // Documents/Tidewire/Presets
    juce::ChangeBroadcaster patchChanged; // sent after a preset, state or wavetable change (not for knob moves)

private:
    struct UserTable { juce::String name; std::vector<float> audio; int frameLen = 0; };
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void timerCallback() override { refreshTables(); }
    void refreshTables();
    std::unique_ptr<juce::XmlElement> toXml();
    bool fromXml (const juce::XmlElement&);

    juce::AbstractFifo uiMidi { 256 };
    std::array<std::array<juce::uint8, 3>, 256> uiMidiData {};
    std::array<std::atomic<float>*, tw::NumParams> raw {};
    std::array<juce::RangedAudioParameter*, tw::NumParams> handles {};
    std::array<UserTable, tw::numOscs> user;
    std::array<int, tw::numOscs> loadedTable { -1, -1 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TidewireProcessor)
};
