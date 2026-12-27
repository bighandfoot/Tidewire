#pragma once
#include "Controls.h"
namespace ui
{
// The table drawn as swells rolling towards you; the bright one in front is what is playing now. Drag up/down to move the position.
class WaveView : public juce::Component, public juce::FileDragAndDropTarget, private Ticker
{
public:
    WaveView (Ctx&, int osc, juce::Colour (*accent)());
    void tick() override;
    void paint (juce::Graphics&) override;
    void resized() override { backdrop = {}; }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { over = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { over = false; repaint(); }
    void filesDropped (const juce::StringArray&, int, int) override;
private:
    float position() const;
    void drawBackdrop (float scale);
    const int osc; juce::Colour (*accent)(); tw::WavetablePtr table; float shown = -1, lastY = 0, dragNorm = 0; bool over = false; int look = -1;
    juce::Image backdrop; float backdropScale = 0;
};

class FilterView : public juce::Component, private Ticker
{
public:
    explicit FilterView (Ctx&);
    void tick() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    tw::FilterParams params (bool live) const;
    juce::Path curve (const tw::FilterParams&) const;
    std::array<float, 8> shown {};
    juce::Point<float> grab;
};

class EnvView : public juce::Component, private Ticker
{
public:
    explicit EnvView (Ctx&);
    void setEnv (int);
    void tick() override;
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    enum { Attack, Hold, Decay, Release, Curve };
    float v (int e1) const { return cx.proc.value (tw::envParam (env, e1)); }
    void change (int e1, float value);
    void fit();
    std::array<juce::Point<float>, 5> points() const; // start, attack, hold, decay, end of release
    int hit (juce::Point<float>) const;
    int env = 0, hover = -1, drag = -1; float window = 1, meter = 0; std::array<float, 6> shown {}, start {}; juce::Point<float> from;
};

class LfoView : public juce::Component, private Ticker
{
public:
    explicit LfoView (Ctx&);
    void setLfo (int);
    void setShape (int);
    static juce::StringArray shapeNames();
    static std::vector<tw::LfoPoint> shape (int);
    juce::Point<float> toScreen (tw::LfoPoint) const;
    int grid = 8;
    void tick() override;
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { drag = -1; bend = -1; repaint(); }
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    tw::LfoCurve& curve() const { return cx.proc.patch.lfos[(size_t) lfo]; }
    juce::Rectangle<float> area() const { return getLocalBounds().toFloat().reduced (10.0f, 12.0f); }
    int hit (juce::Point<float>) const;
    tw::LfoPoint fromScreen (juce::Point<float>, bool snap) const;
    int lfo = 0, hover = -1, drag = -1, bend = -1; float bendStart = 0, playhead = -1; juce::uint32 hash = 0;
};

class Meter : public juce::Component, private Ticker
{
public:
    explicit Meter (Ctx& x) : Ticker (x) { setHelpText ("Output level.  Red means it goes over full scale."); }
    void tick() override;
    void paint (juce::Graphics&) override;
private:
    float l = 0, r = 0; int hot = 0;
};
}
