#pragma once
#include "HostKeys.h"
#include "Pages.h"
namespace ui
{
class Root;
}
// Where the Support button sends people.
inline constexpr const char* tidewireSupportUrl = "https://ko-fi.com/bighandfoot";
class TidewireEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int baseW = 1240, baseH = 800; // size at 100 %
    explicit TidewireEditor (TidewireProcessor&);
    ~TidewireEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (ui::th().back); }
    void resized() override;
    void visibilityChanged() override { updateTimer(); }
    void parentHierarchyChanged() override { updateTimer(); }
    void mouseDown (const juce::MouseEvent& e) override { ui::HostKeys::clicked (e); } void mouseUp (const juce::MouseEvent& e) override { ui::HostKeys::released (e); } // hears every click in the window
    void setTheme (int); void setMotion (bool); bool moving() const { return motion; }
    void setScale (float s) { setSize (juce::roundToInt (baseW * s), juce::roundToInt (baseH * s)); }
    // ---- also used by the screenshot tool ----
    ui::Root& root() { return *content; }
    void frame(); // one round of screen updates
    bool remember = true; // write size and theme to the settings file
private:
    void timerCallback() override;
    void updateTimer(); void applyTheme();
    juce::PropertiesFile& settings();
    std::unique_ptr<juce::PropertiesFile> props; ui::Look look; std::unique_ptr<ui::Root> content; int pendingSave = 0, themeShown = 0; bool motion = true; ui::HostKeys hostKeys;
};
namespace ui
{
class WireLayer : public juce::Component
{
public:
    explicit WireLayer (Ctx& c) : cx (c) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
    juce::Point<float> from, to;
private:
    Ctx& cx;
};
class Wheel : public juce::Component, private Ticker
{
public:
    Wheel (Ctx&, bool bend);
    void tick() override; void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); } void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
private:
    void send (float v); const bool bend; float value = 0; bool held = false;
};
class Root : public juce::Component
{
public:
    enum Page { Sound, Effects, Routing, Tables, NumPages };
    Root (TidewireProcessor&, TidewireEditor&);
    ~Root() override;
    void showPage (int); void frame(); void restyle();
    void pianoKeys(); // standalone only: letters play notes unless text is being typed
    void paint (juce::Graphics&) override; void paintOverChildren (juce::Graphics&) override; void resized() override;
    Ctx cx; PresetBrowser presets; TableBrowser tables; TablePage tablePage; ThemeBrowser looks;
    double seconds = 0; float level = 0; // the background's clock, and how loud the sound is
private:
    void animate(); void menu(); Dial* dialAt (juce::Point<float>);
    TidewireEditor& editor; int page = Sound; juce::String hint, presetShown; int voicesShown = -1;
    std::array<std::unique_ptr<Push>, NumPages> tabs; Push prev, next, name, options, themeButton, support; Meter meter; Dial master;
    std::vector<std::unique_ptr<Plug>> plugs; DialSet macros, voice; Valve mono, legato;
    SoundPage sound; FxPage effects; RoutingPage routing; CurveEditor curves; Backdrop backdrop; double lastFrame = 0, paintStart = 0; float paintMs = 0; int framesLeft = 0; Wheel bend, mod; juce::MidiKeyboardComponent keys; WireLayer wire;
};
}
