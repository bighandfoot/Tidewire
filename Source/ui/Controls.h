#pragma once
#include "../PluginProcessor.h"
#include "Theme.h"

namespace ui
{
class Dial;
struct Ticker;

// Shared by every part of one editor window.
juce::Path starPath (juce::Point<float> centre, float radius);
struct Ctx
{
    explicit Ctx (TidewireProcessor& p) : proc (p) {}
    TidewireProcessor& proc;
    std::vector<Ticker*> tickers;
    int wireSrc = tw::srcNone;   // source being dragged, or srcNone
    Dial* wireTarget = nullptr;  // control under the dragged wire
    int editing = tw::srcLfo1;   // modulator shown in the curve editor
    std::function<void (int, juce::Point<float>)> wireBegin; // positions are in root coordinates
    std::function<void (juce::Point<float>)> wireMove;
    std::function<void (juce::Point<float>, bool)> wireEnd;  // false = cancelled
    std::function<void (int)> editSource;
    std::function<void (int)> browseTables, editTable;
    juce::Component* root = nullptr;
};

// tick() runs once per frame. It must repaint only if something it shows has changed.
struct Ticker
{
    explicit Ticker (Ctx& x) : cx (x) { cx.tickers.push_back (this); }
    virtual ~Ticker() { std::erase (cx.tickers, this); }
    virtual void tick() = 0;
    Ctx& cx;
};
bool visibleIn (const juce::Component&, const juce::Component* root); // every parent up to root is visible

template <typename F> void forRoutes (tw::Patch& p, int dst, F&& f)
{
    for (int i = 0; i < tw::Patch::numSlots; ++i) if (auto& m = p.mods[(size_t) i]; m.used() && m.dst == dst) f (i, m);
}
juce::String destinationGroup (int p);
inline bool centred (int p) { return tw::paramDefs[p].min < 0 && tw::paramDefs[p].min == -tw::paramDefs[p].max; } // rests in the middle, like Pan
juce::PopupMenu sourceMenu (int current, int firstId, bool withNone);
juce::PopupMenu destinationMenu (int current, int firstId);

// A round porthole. The water level is the value; the wire around it carries the modulation:
// bottom of the ring = 0, top = 1, one routing on each side.
class Dial : public juce::Component, private Ticker
{
public:
    Dial (Ctx&, int param, juce::String label, juce::Colour (*accent)() = nullptr);
    const int param;
    void tick() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void typeValue();
    bool canModulate() const { return tw::isModulatable (param); }
private:
    juce::Point<float> centre() const;
    float radius() const;
    float norm() const { return tw::toNorm (param, cx.proc.value (param)); }
    void setNorm (float n);
    void menu();
    juce::String label; juce::Colour (*accent)();
    float shown = -1, shownLive = -1, dragNorm = 0, lastY = 0; juce::uint32 routeHash = 0;
    int ringSlot = -1; bool dragging = false, wasTarget = false, wasWiring = false, wheelOpen = false; int wheelFrames = 0;
    std::unique_ptr<juce::TextEditor> entry;
};

// Pick-list for a Choice parameter, or for anything else through the callbacks.
class Chooser : public juce::Component, private Ticker
{
public:
    Chooser (Ctx&, int choiceParam, juce::String help);
    Chooser (Ctx&, std::function<juce::String()> text, std::function<juce::PopupMenu()> menu, std::function<void (int)> picked, juce::String help);
    void tick() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    std::function<juce::Colour()> textColour;
    std::function<void()> open; // replaces the menu when set
private:
    int param = -1; float wheel = 0;
    std::function<juce::String()> text; std::function<juce::PopupMenu()> menu; std::function<void (int)> picked;
    juce::String shown;
};

// On/off valve bound to a Bool parameter.
class Valve : public juce::Component, private Ticker
{
public:
    Valve (Ctx&, int param, juce::String label, juce::String help);
    void tick() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    const int param; juce::String label; bool shown = false;
};

class Push : public juce::Component
{
public:
    enum class Icon { None, Left, Right, Cross, Star, Heart }; // the star stands beside the text and fills when the button is on; the heart is always filled and gives the text its colour
    Push (juce::String text, std::function<void()> click, juce::String help, Icon icon = Icon::None);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { repaint(); }
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void setOn (bool b) { if (on != b) { on = b; repaint(); } }
    void setText (const juce::String& t) { if (text != t) { text = t; repaint(); } }
    std::function<void()> onClick;
private:
    juce::String text; Icon icon; bool on = false;
};

// The end of a wire: drag it from here onto a control.
class Plug : public juce::Component, private Ticker
{
public:
    Plug (Ctx&, int src);
    void tick() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
private:
    juce::String title() const;
    void rename();
    const int src; float level = 0; int routes = 0; bool wiring = false, selected = false; juce::String shownTitle;
    std::unique_ptr<juce::TextEditor> entry;
};

// Horizontal bar for a routing amount, -100..100 %.
class AmountBar : public juce::Component, private Ticker
{
public:
    AmountBar (Ctx&, int slot);
    void tick() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    tw::ModSlot& slot; float shown = 9, lastX = 0; int shownSrc = -1;
};

std::unique_ptr<juce::TextEditor> inlineEntry (juce::Component& owner, juce::Rectangle<int>, const juce::String& text,
                                               std::function<void (juce::String)> done, std::function<void()> close);
}
