#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Views.h"
namespace ui
{
using DialSet = std::vector<std::unique_ptr<Dial>>;

class OscBand : public juce::Component
{
public:
    OscBand (Ctx&, int osc);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void stepTable (int by);
    Ctx& cx; const int osc;
    Valve on, filter; Chooser table, warp; Push prev, next, edit; WaveView wave; DialSet dials;
};

class SmallSource : public juce::Component // sub or noise
{
public:
    SmallSource (Ctx&, bool noise);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    Ctx& cx; const bool noise; Valve on, filter; Chooser type; DialSet dials;
};

class FilterPanel : public juce::Component
{
public:
    explicit FilterPanel (Ctx&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    Ctx& cx; Valve on; Chooser type; FilterView view; DialSet dials;
};

class SoundPage : public juce::Component
{
public:
    explicit SoundPage (Ctx&);
    void resized() override;
private:
    OscBand a, b; FilterPanel filter; SmallSource sub, noise;
};

class FxCard : public juce::Component, private Ticker
{
public:
    FxCard (Ctx&, int fx);
    void tick() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    const int fx; bool moving = false;
    std::function<void (FxCard&, float)> onMove; std::function<void()> onDrop;
private:
    Valve on; std::unique_ptr<Chooser> chooser; std::vector<std::unique_ptr<Valve>> valves; DialSet dials;
    Dial* time = nullptr; std::unique_ptr<Chooser> division; float grabX = 0;
};

class FxPage : public juce::Component, private Ticker
{
public:
    explicit FxPage (Ctx&);
    void tick() override;
    void paint (juce::Graphics&) override;
    void resized() override { place (false); }
private:
    void place (bool glide);
    float slotX (int i) const { return (float) i * ((float) getWidth() + 6.0f) / (float) tw::NumFx; }
    std::vector<std::unique_ptr<FxCard>> cards; tw::FxOrder::Order order;
};

class RoutingPage : public juce::Component
{
public:
    explicit RoutingPage (Ctx&);
    ~RoutingPage() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    struct Row;
    std::vector<std::unique_ptr<Row>> rows;
};

class CurveEditor : public juce::Component, private Ticker // the selected envelope or LFO
{
public:
    explicit CurveEditor (Ctx&);
    ~CurveEditor() override;
    void show (int src);
    void tick() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    struct LfoControls;
    EnvView env; LfoView lfo; std::array<DialSet, tw::numEnvs> envDials; std::vector<std::unique_ptr<LfoControls>> lfoControls;
    Chooser grid, shape;
};

class TablePage : public juce::Component, private juce::ChangeListener
{
public:
    explicit TablePage (Ctx&);
    ~TablePage() override;
    void setOsc (int);
    int frameCount() const { return (int) frames.size(); }
    void visibilityChanged() override { if (isVisible()) load(); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void morphAll();
    void undo();
private:
    using Frame = std::vector<float>;
    class Canvas; class Bars; class Strip;
    void changeListenerCallback (juce::ChangeBroadcaster*) override { if (isVisible() && cx.proc.table (osc).get() != mine) load(); }
    void load(); void remember(); void commit(); void refresh(); void select (int);
    Frame& now() { return frames[(size_t) current]; }
    void spectrum (std::vector<float>& bins) const; void setHarmonic (int h, float magnitude);
    void add (juce::String text, juce::String help, std::function<void()>);
    Ctx& cx; int osc = 0, current = 0; const tw::Wavetable* mine = nullptr; bool dirty = false;
    std::vector<Frame> frames; std::vector<std::vector<Frame>> history; juce::dsp::FFT fft { 11 };
    Push oscA, oscB; std::unique_ptr<Canvas> canvas; std::unique_ptr<Bars> bars; std::unique_ptr<Strip> strip; juce::Viewport view;
    std::vector<std::unique_ptr<Push>> tools; int brush = 0; std::vector<std::unique_ptr<Push>> brushes; std::unique_ptr<juce::FileChooser> files;
};

class TableBrowser : public juce::Component
{
public:
    explicit TableBrowser (Ctx&);
    void open (int osc);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override { if (! box().contains (e.getPosition())) setVisible (false); }
    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { setVisible (false); return true; } return false; }
private:
    juce::Rectangle<int> box() const { return getLocalBounds().withSizeKeepingCentre (980, 352); }
    void mark();
    Ctx& cx; int osc = 0; std::vector<std::unique_ptr<Push>> items; Push import, close; std::unique_ptr<juce::FileChooser> files;
};

class ThemeBrowser : public juce::Component
{
public:
    ThemeBrowser();
    ~ThemeBrowser() override;
    void show (bool moving); void showMotion (bool);
    void paint (juce::Graphics&) override; void resized() override; void visibilityChanged() override;
    std::function<void (int)> pick; std::function<void (bool)> setMotion;
private:
    struct Card;
    static constexpr int perPage = 12; int pageCount() const { return ((int) cards.size() + perPage - 1) / perPage; } void turn (int by);
    std::vector<std::unique_ptr<Card>> cards; Push motion, close, back, next; std::vector<std::unique_ptr<Push>> numbers; bool moving = true; int page = 0;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { const auto now = juce::Time::getMillisecondCounter(); if (std::abs (w.deltaY) > 0.05f && now - turned > 250) { turned = now; turn (w.deltaY < 0 ? 1 : -1); } } juce::uint32 turned = 0;
};

class PresetBrowser : public juce::Component, private juce::ListBoxModel, private juce::ChangeListener
{
public:
    explicit PresetBrowser (Ctx&);
    ~PresetBrowser() override;
    void open();
    int count() const { return (int) shown.size(); } juce::String title (int row) const { return shown[(size_t) row].name; } juce::String kind (int row) const { return shown[(size_t) row].category; }
    bool isFavorite (int row) const { return favorites.contains (key (shown[(size_t) row])); } void toggleFavorite (int row);
    juce::File favoritesFile; // one line per favorite, shared by all Tidewire windows
    void step (int by); // next or previous sound in the current filter
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
private:
    struct Entry { juce::String name, category, section, label; int factory; juce::File file; int traits = 0; };
    struct Row;
    void changeListenerCallback (juce::ChangeBroadcaster*) override { list.repaint(); showFavorite(); }
    static juce::String key (const Entry& e) { return (e.factory >= 0 ? "factory: " : "mine: ") + e.name; }
    const Entry* loaded() const; void readFavorites(); void toggleFavorite (const Entry&); void showFavorite(); void rowMenu (int row, juce::Point<int> screen);
    void rescan(); void filter(); void saveNamed(); void load (int row); int currentRow() const;
    int getNumRows() override { return (int) shown.size(); }
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override;
    juce::Component* refreshComponentForRow (int row, bool selected, juce::Component* old) override;
    void selectedRowsChanged (int row) override { if (row >= 0 && row != currentRow()) load (row); }
    Ctx& cx; std::vector<Entry> all, shown; juce::String section, category; int traits = 0; /* chosen section, sub-section and filters */ juce::TextEditor search, name; juce::ListBox list;
    struct Tab { std::unique_ptr<Push> button; juce::String section, category; }; std::vector<Tab> tabs; std::vector<std::unique_ptr<Push>> filters; juce::Rectangle<int> countBox; juce::StringArray favorites; Push save, favorite, openFile, folder, close; std::unique_ptr<juce::FileChooser> files; juce::File confirm; // set while Save asks before replacing this file
};
}
