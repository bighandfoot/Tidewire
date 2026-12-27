#include "Pages.h"
#include "HostKeys.h"
#include "../PresetTraits.h"
using namespace tw;
namespace ui
{
static juce::Colour copper() { return th().copper; }
static juce::Colour glass()  { return th().glass; }
static juce::Colour straw()  { return th().straw; }
static juce::Colour stone()  { return th().stone; }
static void heading (juce::Graphics& g, const juce::String& s, juce::Rectangle<int> r, juce::Colour c)
{ g.setColour (c); g.setFont (font (14.0f, true)); g.drawText (s, r, juce::Justification::centredLeft, false); }

static void addDials (juce::Component& owner, Ctx& cx, DialSet& set, std::initializer_list<std::pair<int, const char*>> list, juce::Colour (*accent)())
{ for (auto& [p, name] : list) { set.push_back (std::make_unique<Dial> (cx, p, name, accent)); owner.addAndMakeVisible (*set.back()); } }

// ------------------------------------------------------------------ Sound page
OscBand::OscBand (Ctx& x, int o)
    : cx (x), osc (o),
      on (x, oscParam (o, aOn), o == 0 ? "Osc A" : "Osc B", "Switches this oscillator on."),
      filter (x, oscParam (o, aFilter), "To filter", "Sends this oscillator through the filter."),
      table (x, [this] { return cx.proc.tableName (osc); }, [] { return juce::PopupMenu(); }, [] (int) {}, "The wavetable.  Click to browse."),
      warp (x, oscParam (o, aWarpMode), "Warp mode: how the Warp control reshapes the wave.  FM, AM and RM use the other oscillator."),
      prev ({}, [this] { stepTable (-1); }, "Previous wavetable.", Push::Icon::Left), next ({}, [this] { stepTable (1); }, "Next wavetable.", Push::Icon::Right),
      edit ("Edit", [this] { cx.editTable (osc); }, "Opens this wavetable in the editor."), wave (x, o, o == 0 ? copper : glass)
{
    for (juce::Component* k : { (juce::Component*) &on, (juce::Component*) &filter, (juce::Component*) &table, (juce::Component*) &warp, (juce::Component*) &prev, (juce::Component*) &next, (juce::Component*) &edit, (juce::Component*) &wave }) addAndMakeVisible (k);
    table.open = [this] { cx.browseTables (osc); };
    auto p = [o] (int q) { return oscParam (o, q); };
    addDials (*this, x, dials, { { p (aPos), "Position" }, { p (aLevel), "Level" }, { p (aPan), "Pan" }, { p (aUnison), "Unison" }, { p (aDetune), "Detune" }, { p (aBlend), "Blend" }, { p (aWidth), "Width" },
                                 { p (aWarp), "Warp" }, { p (aOct), "Octave" }, { p (aSemi), "Semi" }, { p (aFine), "Fine" }, { p (aPhase), "Phase" }, { p (aRand), "Random" } }, o == 0 ? copper : glass);
}
void OscBand::stepTable (int by) { const int n = factory::numTables(); cx.proc.pickFactoryTable (osc, ((int) cx.proc.value (oscParam (osc, aTable)) + by + n) % n); }
void OscBand::paint (juce::Graphics& g) { panel (g, getLocalBounds().toFloat(), cx.proc.value (oscParam (osc, aOn)) > 0.5f); }
void OscBand::resized()
{
    auto r = getLocalBounds().reduced (10, 7); auto top = r.removeFromTop (22);
    on.setBounds (top.removeFromLeft (84)); prev.setBounds (top.removeFromLeft (20)); top.removeFromLeft (3);
    table.setBounds (top.removeFromLeft (150)); top.removeFromLeft (3); next.setBounds (top.removeFromLeft (20)); top.removeFromLeft (8);
    edit.setBounds (top.removeFromLeft (48)); filter.setBounds (top.removeFromRight (82));
    r.removeFromTop (6); wave.setBounds (r.removeFromLeft (212)); r.removeFromLeft (8);
    const int w = r.getWidth() / 7, h = r.getHeight() / 2;
    for (int i = 0; i < 13; ++i)
    {
        const int cell = i < 8 ? i : i + 1; // cell 8 holds the warp mode
        dials[(size_t) i]->setBounds (r.getX() + (cell % 7) * w, r.getY() + (cell / 7) * h, w, h - 2);
    }
    warp.setBounds (r.getX() + w - 2, r.getY() + h + 18, w + 4, 22);
}

SmallSource::SmallSource (Ctx& x, bool n)
    : cx (x), noise (n), on (x, n ? nOn : sOn, n ? "Noise" : "Sub", n ? "Switches the noise source on." : "Switches the sub oscillator on."),
      filter (x, n ? nFilter : sFilter, "To filter", "Sends this source through the filter."), type (x, n ? nType : sShape, n ? "Type of noise." : "Shape of the sub oscillator.")
{
    addAndMakeVisible (on); addAndMakeVisible (filter); addAndMakeVisible (type);
    if (n) addDials (*this, x, dials, { { nColor, "Color" }, { nLevel, "Level" }, { nPan, "Pan" } }, stone);
    else   addDials (*this, x, dials, { { sOct, "Octave" }, { sLevel, "Level" }, { sPan, "Pan" } }, straw);
}
void SmallSource::paint (juce::Graphics& g) { panel (g, getLocalBounds().toFloat(), cx.proc.value (noise ? nOn : sOn) > 0.5f); }
void SmallSource::resized()
{
    auto r = getLocalBounds().reduced (10, 7); auto top = r.removeFromTop (22); on.setBounds (top.removeFromLeft (80)); filter.setBounds (top.removeFromRight (82));
    r.removeFromTop (5); type.setBounds (r.removeFromTop (22)); r.removeFromTop (5);
    const int w = r.getWidth() / 3; for (auto& d : dials) d->setBounds (r.removeFromLeft (w));
}

FilterPanel::FilterPanel (Ctx& x) : cx (x), on (x, fOn, "Filter", "Switches the filter on."), type (x, fType, "Filter type."), view (x)
{
    addAndMakeVisible (on); addAndMakeVisible (type); addAndMakeVisible (view);
    addDials (*this, x, dials, { { fCutoff, "Cutoff" }, { fReso, "Resonance" }, { fDrive, "Drive" }, { fKey, "Key track" }, { fMix, "Mix" } }, glass);
}
void FilterPanel::paint (juce::Graphics& g) { panel (g, getLocalBounds().toFloat(), cx.proc.value (fOn) > 0.5f); }
void FilterPanel::resized()
{
    auto r = getLocalBounds().reduced (10, 7); auto top = r.removeFromTop (22); on.setBounds (top.removeFromLeft (90)); type.setBounds (top.removeFromRight (130));
    auto low = r.removeFromBottom (76); r.removeFromTop (6); r.removeFromBottom (5); view.setBounds (r);
    const int w = low.getWidth() / 5; for (auto& d : dials) d->setBounds (low.removeFromLeft (w));
}

SoundPage::SoundPage (Ctx& x) : a (x, 0), b (x, 1), filter (x), sub (x, false), noise (x, true)
{ for (juce::Component* k : { (juce::Component*) &a, (juce::Component*) &b, (juce::Component*) &filter, (juce::Component*) &sub, (juce::Component*) &noise }) addAndMakeVisible (k); }
void SoundPage::resized()
{
    auto r = getLocalBounds(); auto left = r.removeFromLeft (640); r.removeFromLeft (8);
    a.setBounds (left.removeFromTop ((left.getHeight() - 8) / 2)); left.removeFromTop (8); b.setBounds (left);
    auto low = r.removeFromBottom (138); r.removeFromBottom (8); filter.setBounds (r);
    sub.setBounds (low.removeFromLeft ((low.getWidth() - 8) / 2)); low.removeFromLeft (8); noise.setBounds (low);
}

// ------------------------------------------------------------------ Effects page
FxCard::FxCard (Ctx& x, int f) : Ticker (x), fx (f), on (x, fxOnParam[f], fxNames[f], juce::String ("Switches ") + fxNames[f] + " on.  Drag the card sideways to change the order.")
{
    setComponentID ("fx:" + juce::String (f)); setHelpText ("Drag sideways to change the order of the effects."); addAndMakeVisible (on);
    auto pick = [&] (int p, const char* help) { chooser = std::make_unique<Chooser> (x, p, help); addAndMakeVisible (*chooser); };
    auto valve = [&] (int p, const char* name, const char* help) { valves.push_back (std::make_unique<Valve> (x, p, name, help)); addAndMakeVisible (*valves.back()); };
    switch (f)
    {
        case fxDrive:  pick (dsMode, "Kind of distortion."); addDials (*this, x, dials, { { dsDrive, "Drive" }, { dsTone, "Tone" }, { dsMix, "Mix" } }, copper); break;
        case fxPhaser: addDials (*this, x, dials, { { phRate, "Rate" }, { phDepth, "Depth" }, { phFreq, "Centre" }, { phFeed, "Feedback" }, { phMix, "Mix" } }, glass); break;
        case fxChorus: addDials (*this, x, dials, { { chRate, "Rate" }, { chDepth, "Depth" }, { chDelay, "Delay" }, { chFeed, "Feedback" }, { chMix, "Mix" } }, glass); break;
        case fxSpread: addDials (*this, x, dials, { { spVoices, "Voices" }, { spDetune, "Detune" }, { spSize, "Size" }, { spMix, "Mix" } }, glass); break;
        case fxEq:     addDials (*this, x, dials, { { eqLoFreq, "Low freq" }, { eqLoGain, "Low gain" }, { eqHiFreq, "High freq" }, { eqHiGain, "High gain" } }, straw); break;
        case fxComp:   valve (coMulti, "3 bands", "Compresses low, middle and high separately."); addDials (*this, x, dials, { { coThresh, "Threshold" }, { coRatio, "Ratio" }, { coAttack, "Attack" }, { coRelease, "Release" }, { coGain, "Gain" }, { coMix, "Mix" } }, straw); break;
        case fxFilter: pick (ffType, "Filter type."); addDials (*this, x, dials, { { ffCutoff, "Cutoff" }, { ffReso, "Reso" }, { ffDrive, "Drive" }, { ffMix, "Mix" } }, copper); break;
        case fxDelay:
            valve (dlSync, "Sync", "Locks the delay time to the song tempo."); valve (dlPing, "Ping-pong", "Bounces the echoes left and right.");
            addDials (*this, x, dials, { { dlTime, "Time" }, { dlFeed, "Feedback" }, { dlTone, "Tone" }, { dlMix, "Mix" } }, stone); time = dials[0].get();
            division = std::make_unique<Chooser> (x, dlDiv, "Delay time as a note length."); addChildComponent (*division); break;
        default:       addDials (*this, x, dials, { { rvSize, "Size" }, { rvDecay, "Decay" }, { rvDamp, "Damping" }, { rvPre, "Pre-delay" }, { rvWidth, "Width" }, { rvMix, "Mix" } }, stone); break;
    }
    tick();
}
void FxCard::tick() { if (time != nullptr) { const bool sync = cx.proc.value (dlSync) > 0.5f; time->setVisible (! sync); division->setVisible (sync); } }
void FxCard::paint (juce::Graphics& g)
{
    const auto& t = th(); const bool live = cx.proc.value (fxOnParam[fx]) > 0.5f; panel (g, getLocalBounds().toFloat(), true);
    if (! live) { g.setColour (t.back.withAlpha (0.45f)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 9.0f); }
    if (moving) { g.setColour (t.copper); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1), 8.0f, 2.0f); }
    g.setColour (t.dim.withAlpha (isMouseOver (true) ? 0.9f : 0.5f)); // grip
    for (int i = 0; i < 3; ++i) g.fillRoundedRectangle ((float) getWidth() * 0.5f - 11 + (float) i * 8, (float) getHeight() - 8.0f, 5, 2.5f, 1);
}
void FxCard::resized()
{
    auto r = getLocalBounds().reduced (5, 7); on.setBounds (r.removeFromTop (22).withTrimmedLeft (2)); r.removeFromTop (8);
    if (chooser != nullptr) { chooser->setBounds (r.removeFromTop (22).reduced (2, 0)); r.removeFromTop (8); }
    for (auto& v : valves) { v->setBounds (r.removeFromTop (20).withTrimmedLeft (2)); r.removeFromTop (6); }
    const int w = r.getWidth() / 2, h = 80;
    for (int i = 0; i < (int) dials.size(); ++i) dials[(size_t) i]->setBounds (r.getX() + (i % 2) * w, r.getY() + (i / 2) * h, w, h - 4);
    if (division != nullptr) division->setBounds (time->getBounds().withSizeKeepingCentre (w - 4, 22).translated (0, -8));
}
void FxCard::mouseDown (const juce::MouseEvent& e) { grabX = e.position.x; }
void FxCard::mouseDrag (const juce::MouseEvent& e) { if (moving || std::abs (e.getDistanceFromDragStartX()) > 4) { moving = true; onMove (*this, (float) getX() + e.position.x - grabX); } }
void FxCard::mouseUp (const juce::MouseEvent&) { if (moving) { moving = false; onDrop(); repaint(); } }

FxPage::FxPage (Ctx& x) : Ticker (x), order (x.proc.patch.fxOrder.get())
{
    for (int f = 0; f < NumFx; ++f)
    {
        cards.push_back (std::make_unique<FxCard> (x, f)); auto& c = *cards.back(); addAndMakeVisible (c);
        c.onMove = [this] (FxCard& card, float left)
        {
            left = juce::jlimit (0.0f, (float) (getWidth() - card.getWidth()), left); card.toFront (false); card.setTopLeftPosition ((int) left, 0);
            const int want = juce::jlimit (0, NumFx - 1, juce::roundToInt (left / slotX (1))); auto o = order;
            const auto at = std::find (o.begin(), o.end(), card.fx); const int from = (int) (at - o.begin());
            if (from < want) std::rotate (at, at + 1, o.begin() + want + 1); else if (from > want) std::rotate (o.begin() + want, at, at + 1);
            if (o != order) { order = o; cx.proc.patch.fxOrder.set (o); place (true); }
        };
        c.onDrop = [this] { place (true); };
    }
}
void FxPage::tick() { if (const auto o = cx.proc.patch.fxOrder.get(); o != order) { order = o; place (false); } }
void FxPage::place (bool glide)
{
    if (getWidth() == 0) return;
    auto& an = juce::Desktop::getInstance().getAnimator();
    for (int i = 0; i < NumFx; ++i)
    {
        auto& c = *cards[(size_t) order[(size_t) i]]; const juce::Rectangle<int> r ((int) slotX (i), 0, (int) slotX (1) - 6, getHeight());
        if (c.moving) continue;
        if (glide && isShowing()) an.animateComponent (&c, r, 1.0f, 130, false, 1.0, 1.0); else { an.cancelAnimation (&c, false); c.setBounds (r); }
    }
}
void FxPage::paint (juce::Graphics& g) // the wire the cards hang on
{ g.setColour (th().copper.withAlpha (0.8f)); g.drawLine (0, 18, (float) getWidth(), 18, 2.0f); }

// ------------------------------------------------------------------ Routing page
struct RoutingPage::Row : juce::Component, Ticker
{
    Row (Ctx& x, int i) : Ticker (x), slot (x.proc.patch.mods[(size_t) i]),
        src (x, [this] { return slot.src == srcNone ? juce::String ("Source") : name (slot.src); }, [this] { return sourceMenu (slot.src, 1, true); }, [this] (int r) { slot.src = r - 1; }, "What moves the control."),
        dst (x, [this] { const int d = slot.dst; return d < 0 ? juce::String ("Destination") : juce::String (paramDefs[d].name); }, [this] { return destinationMenu (slot.dst, 1); }, [this] (int r) { slot.dst = r - 1; }, "The control that is moved."),
        aux (x, [this] { return slot.aux == srcNone ? juce::String ("Scaled by") : name (slot.aux); }, [this] { return sourceMenu (slot.aux, 1, true); }, [this] (int r) { slot.aux = r - 1; }, "Optional second source that scales the amount, such as the mod wheel."),
        amount (x, i), both ("+/-", [this] { slot.bipolar = ! slot.bipolar; }, "On: moves the control both ways.  Off: one way only."),
        clear ({}, [this] { slot.clear(); }, "Removes this routing.", Push::Icon::Cross)
    {
        for (juce::Component* k : { (juce::Component*) &src, (juce::Component*) &amount, (juce::Component*) &both, (juce::Component*) &dst, (juce::Component*) &aux, (juce::Component*) &clear }) addAndMakeVisible (k);
        src.textColour = [this] { return slot.src == srcNone ? th().dim : srcColour (slot.src); };
        dst.textColour = [this] { return slot.dst < 0 ? th().dim : th().text; };
        aux.textColour = [this] { return slot.aux == srcNone ? th().dim : srcColour (slot.aux); };
    }
    juce::String name (int s) const { return s >= srcMacro1 ? cx.proc.macroNames[s - srcMacro1] : juce::String (modSrcNames[s]); }
    void tick() override { both.setOn (slot.bipolar); }
    void resized() override
    {
        auto r = getLocalBounds(); src.setBounds (r.removeFromLeft (94)); r.removeFromLeft (4); clear.setBounds (r.removeFromRight (20)); r.removeFromRight (4);
        aux.setBounds (r.removeFromRight (94)); r.removeFromRight (4); dst.setBounds (r.removeFromRight (164)); r.removeFromRight (4); both.setBounds (r.removeFromRight (32)); r.removeFromRight (4); amount.setBounds (r);
    }
    ModSlot& slot; Chooser src, dst, aux; AmountBar amount; Push both, clear;
};
RoutingPage::RoutingPage (Ctx& x) { for (int i = 0; i < Patch::numSlots; ++i) { rows.push_back (std::make_unique<Row> (x, i)); addAndMakeVisible (*rows.back()); } }
RoutingPage::~RoutingPage() = default;
void RoutingPage::paint (juce::Graphics& g) { panel (g, getLocalBounds().toFloat()); }
void RoutingPage::resized()
{
    auto r = getLocalBounds().reduced (12, 9); const int w = (r.getWidth() - 20) / 2; const float h = (float) r.getHeight() / 16.0f;
    for (int i = 0; i < Patch::numSlots; ++i) rows[(size_t) i]->setBounds (r.getX() + (i / 16) * (w + 20), r.getY() + (int) ((float) (i % 16) * h), w, (int) h - 3);
}

// ------------------------------------------------------------------ Curve editor
struct CurveEditor::LfoControls : juce::Component, Ticker
{
    LfoControls (Ctx& x, int l) : Ticker (x), lfo (l), sync (x, lfoParam (l, l1Sync), "Sync to song", "Locks the speed to the song tempo."),
        mode (x, lfoParam (l, l1Mode), "Free runs on its own, Retrigger restarts with every note, One-shot plays once like an envelope."),
        division (x, lfoParam (l, l1Div), "Length of one cycle."), rate (x, lfoParam (l, l1Rate), "Rate", stub)
    {
        addAndMakeVisible (sync); addAndMakeVisible (mode); addChildComponent (division); addChildComponent (rate);
        addDials (*this, x, dials, { { lfoParam (l, l1Phase), "Phase" }, { lfoParam (l, l1Rise), "Rise" }, { lfoParam (l, l1Smooth), "Smooth" } }, stub); tick();
    }
    static juce::Colour stub() { return srcColour (srcLfo2); }
    void tick() override { const bool s = cx.proc.value (lfoParam (lfo, l1Sync)) > 0.5f; division.setVisible (s); rate.setVisible (! s); }
    void resized() override
    {
        auto r = getLocalBounds(); auto top = r.removeFromTop (24); sync.setBounds (top.removeFromLeft (112)); mode.setBounds (top.removeFromRight (110)); r.removeFromTop (8);
        auto row = r.removeFromTop (82); const int w = row.getWidth() / 4; auto first = row.removeFromLeft (w); rate.setBounds (first); division.setBounds (first.withSizeKeepingCentre (w - 4, 24).translated (0, -8));
        for (auto& d : dials) d->setBounds (row.removeFromLeft (w));
    }
    const int lfo; Valve sync; Chooser mode, division; Dial rate; DialSet dials;
};
static juce::Colour envAccent() { return srcColour (srcEnv2); }

CurveEditor::CurveEditor (Ctx& x) : Ticker (x), env (x), lfo (x),
    grid (x, [this] { return lfo.grid == 0 ? juce::String ("Grid off") : "Grid 1/" + juce::String (lfo.grid); },
          [this] { juce::PopupMenu m; m.addItem (1, "Off", true, lfo.grid == 0); for (int g : { 3, 4, 6, 8, 12, 16, 24, 32 }) m.addItem (1 + g, "1/" + juce::String (g), true, lfo.grid == g); return m; },
          [this] (int r) { lfo.grid = r - 1; lfo.repaint(); }, "Points snap to this grid.  Hold Alt to ignore it."),
    shape (x, [] { return juce::String ("Shapes"); }, [] { juce::PopupMenu m; int i = 1; for (auto& s : LfoView::shapeNames()) m.addItem (i++, s); return m; }, [this] (int r) { lfo.setShape (r - 1); }, "Starts from a ready-made curve.")
{
    addChildComponent (env); addChildComponent (lfo); addChildComponent (grid); addChildComponent (shape);
    for (int e = 0; e < numEnvs; ++e)
    {
        auto p = [e] (int q) { return envParam (e, q); };
        addDials (*this, x, envDials[(size_t) e], { { p (e1Attack), "Attack" }, { p (e1Hold), "Hold" }, { p (e1Decay), "Decay" }, { p (e1Sustain), "Sustain" }, { p (e1Release), "Release" }, { p (e1Curve), "Curve" } }, envAccent);
    }
    for (int l = 0; l < numLfos; ++l) { lfoControls.push_back (std::make_unique<LfoControls> (x, l)); addChildComponent (*lfoControls.back()); }
    show (x.editing);
}
CurveEditor::~CurveEditor() = default;
void CurveEditor::show (int src)
{
    cx.editing = src; const bool isEnv = src <= srcEnv3; const int e = src - srcEnv1, l = src - srcLfo1;
    env.setVisible (isEnv); for (juce::Component* k : { (juce::Component*) &lfo, (juce::Component*) &grid, (juce::Component*) &shape }) k->setVisible (! isEnv);
    if (isEnv) env.setEnv (e); else lfo.setLfo (l);
    for (int i = 0; i < numEnvs; ++i) for (auto& d : envDials[(size_t) i]) d->setVisible (isEnv && i == e);
    for (int i = 0; i < numLfos; ++i) lfoControls[(size_t) i]->setVisible (! isEnv && i == l);
    repaint();
}
void CurveEditor::tick() {}
void CurveEditor::paint (juce::Graphics& g)
{
    panel (g, getLocalBounds().toFloat()); auto r = getLocalBounds().reduced (12, 9).removeFromTop (22).removeFromRight (346);
    heading (g, modSrcNames[cx.editing], r, srcColour (cx.editing));
    if (cx.editing == srcEnv1) { g.setFont (font (12.0f)); g.setColour (th().dim); g.drawText ("also shapes the volume", r.withTrimmedLeft (58), juce::Justification::centredLeft, false); }
}
void CurveEditor::resized()
{
    auto r = getLocalBounds().reduced (10, 9); auto right = r.removeFromRight (348); r.removeFromRight (12); env.setBounds (r); lfo.setBounds (r);
    auto top = right.removeFromTop (22); shape.setBounds (top.removeFromRight (92)); top.removeFromRight (6); grid.setBounds (top.removeFromRight (92)); right.removeFromTop (12);
    for (auto& set : envDials) for (int i = 0; i < (int) set.size(); ++i) set[(size_t) i]->setBounds (right.getX() + (i % 3) * right.getWidth() / 3, right.getY() + (i / 3) * 86, right.getWidth() / 3, 82);
    for (auto& c : lfoControls) c->setBounds (right);
}

// ------------------------------------------------------------------ Wavetable editor
static constexpr int N = Wavetable::frameSize;
class TablePage::Canvas : public juce::Component
{
public:
    explicit Canvas (TablePage& o) : page (o) { setComponentID ("tableCanvas"); setHelpText ("One cycle of the selected frame.  Draw with the mouse.  Choose a brush on the right."); }
    void paint (juce::Graphics& g) override
    {
        const auto& t = th(); auto r = getLocalBounds().toFloat(); well (g, r); g.setColour (t.line.withAlpha (0.4f));
        for (int i = 1; i < 8; ++i) g.drawVerticalLine (getWidth() * i / 8, 4, (float) getHeight() - 4); for (int i = 1; i < 4; ++i) g.drawHorizontalLine (getHeight() * i / 4, 4, (float) getWidth() - 4);
        if (page.frames.empty()) return;
        juce::Path p; auto& f = page.now(); for (int i = 0; i < N; i += 2) { const juce::Point<float> q { (float) i / N * r.getWidth(), y (f[(size_t) i]) }; i == 0 ? p.startNewSubPath (q) : p.lineTo (q); }
        g.setColour (page.osc == 0 ? t.copper : t.glass); g.strokePath (p, juce::PathStrokeType (2.0f));
    }
    void mouseDown (const juce::MouseEvent& e) override { page.remember(); last = e.position; mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        auto& f = page.now(); int a = index (last.x), b = index (e.position.x); float va = value (last.y), vb = value (e.position.y); if (a > b) { std::swap (a, b); std::swap (va, vb); }
        if (page.brush == 0) for (int i = a; i <= b; ++i) f[(size_t) i] = a == b ? vb : juce::jmap ((float) i, (float) a, (float) b, va, vb);
        else if (page.brush == 1) { const int w = N / 32; for (int i = a / w * w; i < juce::jmin (N, (b / w + 1) * w); ++i) f[(size_t) i] = std::round (value (e.position.y) * 8) / 8; }
        else { const int c = index (e.position.x); auto old = f; for (int d = -90; d <= 90; ++d) { float s = 0; for (int k = -24; k <= 24; ++k) s += old[(size_t) ((c + d + k + N) % N)]; const auto i = (size_t) ((c + d + N) % N); const float w = 1.0f - std::abs ((float) d) / 91.0f; f[i] += w * (s / 49.0f - f[i]); } }
        last = e.position; page.dirty = true; page.refresh();
    }
    void mouseUp (const juce::MouseEvent&) override { page.commit(); }
private:
    float y (float v) const { return (float) getHeight() * (0.5f - 0.46f * v); }
    float value (float py) const { return juce::jlimit (-1.0f, 1.0f, (0.5f - py / (float) getHeight()) / 0.46f); }
    int index (float x) const { return juce::jlimit (0, N - 1, (int) (x / (float) getWidth() * N)); }
    TablePage& page; juce::Point<float> last;
};
class TablePage::Bars : public juce::Component
{
public:
    explicit Bars (TablePage& o) : page (o) { setComponentID ("tableBars"); setHelpText ("The first 64 harmonics.  Drag across them to set their levels, right-drag to remove them."); }
    static constexpr int count = 64;
    void paint (juce::Graphics& g) override
    {
        const auto& t = th(); well (g, getLocalBounds().toFloat()); if (page.frames.empty()) return;
        std::vector<float> s; page.spectrum (s); const float w = (float) (getWidth() - 12) / count, h = (float) getHeight() - 20;
        g.setFont (font (10.5f));
        for (int i = 0; i < count; ++i)
        {
            const float mag = std::hypot (s[(size_t) (2 * i + 2)], s[(size_t) (2 * i + 3)]) * 2 / N, n = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (mag, -72.0f) + 72) / 72), x = 6 + (float) i * w;
            g.setColour (t.line.withAlpha (0.25f)); g.fillRect (x, 5.0f, w - 2, h); g.setColour (page.osc == 0 ? t.copper : t.glass); g.fillRect (x, 5 + h * (1 - n), w - 2, h * n);
            if (i == 0 || (i + 1) % 8 == 0) { g.setColour (t.dim); g.drawText (juce::String (i + 1), juce::Rectangle<float> (x - 8, (float) getHeight() - 14, w + 16, 12), juce::Justification::centred, false); }
        }
    }
    void mouseDown (const juce::MouseEvent& e) override { page.remember(); last = -1; mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const int i = juce::jlimit (0, count - 1, (int) ((e.position.x - 6) / ((float) (getWidth() - 12) / count))); const float n = e.mods.isRightButtonDown() ? 0.0f : juce::jlimit (0.0f, 1.0f, 1 - (e.position.y - 5) / ((float) getHeight() - 20));
        const float mag = n <= 0.01f ? 0.0f : juce::Decibels::decibelsToGain (n * 72 - 72); if (last < 0) last = i;
        for (int k = juce::jmin (i, last); k <= juce::jmax (i, last); ++k) page.setHarmonic (k + 1, mag);
        last = i; page.dirty = true; page.refresh();
    }
    void mouseUp (const juce::MouseEvent&) override { page.commit(); }
private:
    TablePage& page; int last = -1;
};
class TablePage::Strip : public juce::Component
{
public:
    explicit Strip (TablePage& o) : page (o) { setHelpText ("All frames in order.  Click one to edit it, drag it sideways to move it."); }
    static constexpr int w = 62;
    void paint (juce::Graphics& g) override
    {
        const auto& t = th(); const auto clip = g.getClipBounds();
        for (int i = juce::jmax (0, clip.getX() / w); i < juce::jmin (page.frameCount(), clip.getRight() / w + 1); ++i)
        {
            auto r = juce::Rectangle<int> (i * w, 0, w - 4, getHeight()).toFloat(); const bool sel = i == page.current; g.setColour (sel ? t.raised : t.well); g.fillRoundedRectangle (r, 5.0f);
            if (sel) { g.setColour (t.copper); g.drawRoundedRectangle (r.reduced (0.75f), 5.0f, 1.5f); }
            juce::Path p; auto& f = page.frames[(size_t) i]; const float mid = 26, amp = 19;
            for (int k = 0; k <= 48; ++k) { const juce::Point<float> q { r.getX() + 4 + (float) k / 48 * (r.getWidth() - 8), mid - amp * f[(size_t) juce::jmin (N - 1, k * N / 48)] }; k == 0 ? p.startNewSubPath (q) : p.lineTo (q); }
            g.setColour (sel ? t.foam : t.dim); g.strokePath (p, juce::PathStrokeType (1.3f)); g.setFont (font (11.0f)); g.drawText (juce::String (i + 1), r.removeFromBottom (15), juce::Justification::centred, false);
        }
    }
    void mouseDown (const juce::MouseEvent& e) override { page.select (e.x / w); moved = false; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const int to = juce::jlimit (0, page.frameCount() - 1, e.x / w); if (to == page.current) return;
        if (! moved) { page.remember(); moved = true; }
        auto f = std::move (page.frames[(size_t) page.current]); page.frames.erase (page.frames.begin() + page.current); page.frames.insert (page.frames.begin() + to, std::move (f)); page.current = to; page.dirty = true; page.refresh();
    }
    void mouseUp (const juce::MouseEvent&) override { page.commit(); }
private:
    TablePage& page; bool moved = false;
};

TablePage::TablePage (Ctx& x) : cx (x), oscA ("Osc A", [this] { setOsc (0); }, "Edit the wavetable of oscillator A."), oscB ("Osc B", [this] { setOsc (1); }, "Edit the wavetable of oscillator B.")
{
    canvas = std::make_unique<Canvas> (*this); bars = std::make_unique<Bars> (*this); strip = std::make_unique<Strip> (*this);
    for (juce::Component* k : { (juce::Component*) &oscA, (juce::Component*) &oscB, (juce::Component*) canvas.get(), (juce::Component*) bars.get(), (juce::Component*) &view }) addAndMakeVisible (k);
    view.setViewedComponent (strip.get(), false); view.setScrollBarsShown (false, true); view.setScrollBarThickness (9);
    int b = 0; for (auto [n, h] : { std::pair { "Pencil", "Draws freely." }, { "Steps", "Draws flat steps on a grid." }, { "Smooth", "Softens the wave where you drag." } })
    { brushes.push_back (std::make_unique<Push> (n, [this, b] { brush = b; refresh(); }, h)); addAndMakeVisible (*brushes.back()); ++b; }
    auto edit = [this] (std::function<void()> f) { return [this, f] { if (frames.empty()) return; remember(); f(); dirty = true; commit(); refresh(); }; };
    auto normalise = [] (Frame& f) { float mean = 0, peak = 0; for (float v : f) mean += v / N; for (float& v : f) { v -= mean; peak = juce::jmax (peak, std::abs (v)); } if (peak > 1.0e-4f) for (float& v : f) v /= peak; };
    add ("Add sine", "Adds a sine frame after this one.", edit ([this] { if (frameCount() >= Wavetable::maxFrames) return; Frame f ((size_t) N); for (int i = 0; i < N; ++i) f[(size_t) i] = std::sin (juce::MathConstants<float>::twoPi * (float) i / N); frames.insert (frames.begin() + ++current, f); }));
    add ("Duplicate", "Adds a copy of this frame after it.", edit ([this] { if (frameCount() >= Wavetable::maxFrames) return; auto f = now(); frames.insert (frames.begin() + ++current, f); }));
    add ("Remove", "Removes this frame.", edit ([this] { if (frameCount() < 2) return; frames.erase (frames.begin() + current); current = juce::jmin (current, frameCount() - 1); }));
    add ("Keep only this", "Removes every other frame.", edit ([this] { frames = { now() }; current = 0; }));
    add ("Morph to next", "Adds seven blended frames between this one and the next.", edit ([this]
    {
        if (current + 1 >= frameCount() || frameCount() + 7 > Wavetable::maxFrames) return; const auto a = now(), b2 = frames[(size_t) current + 1];
        for (int k = 7; k >= 1; --k) { Frame f ((size_t) N); for (size_t i = 0; i < f.size(); ++i) f[i] = a[i] + (b2[i] - a[i]) * (float) k / 8; frames.insert (frames.begin() + current + 1, f); }
    }));
    add ("Morph first to last", "Replaces everything between the first and last frame with a smooth blend.", [this] { morphAll(); });
    add ("Normalise", "Centres this frame and brings it to full level.", edit ([this, normalise] { normalise (now()); }));
    add ("Normalise all", "Centres every frame and brings each to full level.", edit ([this, normalise] { for (auto& f : frames) normalise (f); }));
    add ("Reverse order", "Turns the order of the frames around.", edit ([this] { std::reverse (frames.begin(), frames.end()); current = frameCount() - 1 - current; }));
    add ("Undo", "Takes back the last change.", [this] { undo(); });
    add ("Import audio...", "Loads an audio file as a wavetable.", [this]
    {
        files = std::make_unique<juce::FileChooser> ("Load a wavetable", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg");
        files->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe = juce::Component::SafePointer<TablePage> (this)] (const juce::FileChooser& c) { if (safe != nullptr && c.getResult().existsAsFile()) safe->cx.proc.loadUserTable (safe->osc, c.getResult()); });
    });
    add ("Export WAV...", "Saves all frames as one audio file, 2048 samples per frame.", [this]
    {
        files = std::make_unique<juce::FileChooser> ("Save the wavetable", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (cx.proc.tableName (osc) + ".wav"), "*.wav");
        files->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [safe = juce::Component::SafePointer<TablePage> (this)] (const juce::FileChooser& c)
        {
            if (safe == nullptr || c.getResult() == juce::File()) return; const auto file = c.getResult().withFileExtension ("wav"); file.deleteFile(); std::unique_ptr<juce::OutputStream> out = file.createOutputStream(); if (out == nullptr) return;
            juce::WavAudioFormat wav; if (auto w = wav.createWriterFor (out, juce::AudioFormatWriterOptions{}.withSampleRate (44100.0).withNumChannels (1).withBitsPerSample (24))) { for (auto& f : safe->frames) { const float* ch[] = { f.data() }; w->writeFromFloatArrays (ch, 1, N); } }
        });
    });
    cx.proc.patchChanged.addChangeListener (this);
}
TablePage::~TablePage() { cx.proc.patchChanged.removeChangeListener (this); }
void TablePage::add (juce::String t, juce::String h, std::function<void()> f) { tools.push_back (std::make_unique<Push> (t, std::move (f), h)); addAndMakeVisible (*tools.back()); }
void TablePage::setOsc (int o) { osc = o; load(); }
void TablePage::load()
{
    const auto t = cx.proc.table (osc); if (t == nullptr) return; mine = t.get(); frames.clear(); history.clear(); dirty = false;
    for (int i = 0; i < t->numFrames(); ++i) frames.emplace_back (t->frame (0, i), t->frame (0, i) + N);
    current = juce::jlimit (0, frameCount() - 1, juce::roundToInt (cx.proc.value (oscParam (osc, aPos)) * (float) (frameCount() - 1))); refresh(); select (current);
}
void TablePage::remember() { history.push_back (frames); if (history.size() > 24) history.erase (history.begin()); }
void TablePage::undo() { if (history.empty()) return; frames = std::move (history.back()); history.pop_back(); current = juce::jmin (current, frameCount() - 1); dirty = true; commit(); refresh(); }
void TablePage::commit()
{
    if (! dirty) return; dirty = false; auto name = cx.proc.tableName (osc); if (! name.endsWith (" (edited)")) name << " (edited)";
    cx.proc.setUserFrames (osc, name, frames); mine = cx.proc.table (osc).get();
}
void TablePage::morphAll()
{
    if (frameCount() < 1) return; remember(); const auto a = frames.front(), b = frames.back(); const int n = juce::jmax (16, frameCount()); frames.assign ((size_t) n, Frame ((size_t) N));
    for (int k = 0; k < n; ++k) for (size_t i = 0; i < (size_t) N; ++i) frames[(size_t) k][i] = a[i] + (b[i] - a[i]) * (float) k / (float) (n - 1);
    dirty = true; commit(); refresh();
}
void TablePage::select (int i)
{
    current = juce::jlimit (0, juce::jmax (0, frameCount() - 1), i); const int p = oscParam (osc, aPos);
    if (frameCount() > 1 && isShowing()) cx.proc.setValue (p, (float) current / (float) (frameCount() - 1)); // so you hear the frame you edit
    if (const int x = current * Strip::w; x < view.getViewPositionX() || x + Strip::w > view.getViewPositionX() + view.getViewWidth()) view.setViewPosition (juce::jmax (0, x - view.getViewWidth() / 2), 0);
    refresh();
}
void TablePage::refresh()
{
    strip->setSize (juce::jmax (1, frameCount() * Strip::w), juce::jmax (1, view.getMaximumVisibleHeight())); oscA.setOn (osc == 0); oscB.setOn (osc == 1); for (int i = 0; i < 3; ++i) brushes[(size_t) i]->setOn (i == brush);
    for (juce::Component* k : { (juce::Component*) canvas.get(), (juce::Component*) bars.get(), (juce::Component*) strip.get() }) k->repaint(); repaint (0, 0, getWidth(), 40);
}
void TablePage::spectrum (std::vector<float>& s) const { s.assign ((size_t) (2 * N), 0.0f); std::copy (frames[(size_t) current].begin(), frames[(size_t) current].end(), s.begin()); fft.performRealOnlyForwardTransform (s.data()); }
void TablePage::setHarmonic (int h, float mag)
{
    std::vector<float> s; spectrum (s); const float re = s[(size_t) (2 * h)], im = s[(size_t) (2 * h + 1)], old = std::hypot (re, im) * 2 / N, dr = old > 1.0e-5f ? re / (old * N / 2) : 0.0f, di = old > 1.0e-5f ? im / (old * N / 2) : -1.0f;
    auto& f = now(); for (int i = 0; i < N; ++i) { const float w = juce::MathConstants<float>::twoPi * (float) ((i * h) % N) / N; f[(size_t) i] += (mag - old) * (dr * std::cos (w) - di * std::sin (w)); }
    float peak = 0; for (float v : f) peak = juce::jmax (peak, std::abs (v)); if (peak > 1.0f) for (float& v : f) v /= peak;
}
void TablePage::paint (juce::Graphics& g)
{
    panel (g, getLocalBounds().toFloat()); auto r = getLocalBounds().reduced (12, 10).removeFromTop (24).withTrimmedLeft (150); heading (g, cx.proc.tableName (osc), r, th().text);
    g.setFont (font (12.0f)); g.setColour (th().dim); g.drawText ("Frame " + juce::String (current + 1) + " of " + juce::String (frameCount()), r.withTrimmedLeft (260), juce::Justification::centredLeft, false);
}
void TablePage::resized()
{
    auto r = getLocalBounds().reduced (12, 10); auto top = r.removeFromTop (24); oscA.setBounds (top.removeFromLeft (66)); top.removeFromLeft (4); oscB.setBounds (top.removeFromLeft (66)); r.removeFromTop (8);
    view.setBounds (r.removeFromBottom (84)); r.removeFromBottom (8); auto side = r.removeFromRight (250); r.removeFromRight (10); bars->setBounds (r.removeFromBottom (150)); r.removeFromBottom (8); canvas->setBounds (r);
    auto row = side.removeFromTop (28); for (auto& b : brushes) b->setBounds (row.removeFromLeft (side.getWidth() / 3).withTrimmedRight (4)); side.removeFromTop (14);
    for (int i = 0; i < (int) tools.size(); ++i) tools[(size_t) i]->setBounds (side.getX() + (i % 2) * 125, side.getY() + (i / 2) * 36, 121, 30);
    refresh();
}

// ------------------------------------------------------------------ Wavetable browser
TableBrowser::TableBrowser (Ctx& x) : cx (x), import ("Import audio...", [this]
    {
        files = std::make_unique<juce::FileChooser> ("Load a wavetable", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg");
        files->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe = juce::Component::SafePointer<TableBrowser> (this)] (const juce::FileChooser& c)
        { if (safe != nullptr && c.getResult().existsAsFile() && safe->cx.proc.loadUserTable (safe->osc, c.getResult())) safe->setVisible (false); });
    }, "Uses your own audio file as a wavetable."), close ({}, [this] { setVisible (false); }, "Closes the list.", Push::Icon::Cross)
{
    setWantsKeyboardFocus (true); addAndMakeVisible (import); addAndMakeVisible (close);
    for (int i = 0; i < factory::numTables(); ++i) { items.push_back (std::make_unique<Push> (factory::tableName (i), [this, i] { cx.proc.pickFactoryTable (osc, i); mark(); }, juce::String ("Loads ") + factory::tableName (i) + ".")); addAndMakeVisible (*items.back()); }
}
void TableBrowser::mark() { for (int i = 0; i < (int) items.size(); ++i) items[(size_t) i]->setOn (! cx.proc.hasUserTable (osc) && i == (int) cx.proc.value (oscParam (osc, aTable))); }
void TableBrowser::open (int o) { osc = o; mark(); setVisible (true); toFront (false); repaint(); }
static juce::StringArray tableCategories() { juce::StringArray c; for (int i = 0; i < factory::numTables(); ++i) c.addIfNotAlreadyThere (factory::tableCategory (i)); return c; }
void TableBrowser::paint (juce::Graphics& g)
{
    g.fillAll (th().back.withAlpha (0.72f)); panel (g, box().toFloat(), true, true); g.setColour (th().line); g.drawRoundedRectangle (box().toFloat(), 9.0f, 1.0f); auto r = box().reduced (16, 12);
    heading (g, osc == 0 ? "Wavetable for osc A" : "Wavetable for osc B", r.removeFromTop (26), osc == 0 ? th().copper : th().glass); r.removeFromTop (6);
    const auto cats = tableCategories(); const int w = r.getWidth() / cats.size(); g.setFont (font (12.5f, true)); g.setColour (th().dim); for (auto& c : cats) g.drawText (c, r.removeFromLeft (w).removeFromTop (20), juce::Justification::centredLeft, false);
}
void TableBrowser::resized()
{
    auto r = box().reduced (16, 12); auto top = r.removeFromTop (26); close.setBounds (top.removeFromRight (26)); top.removeFromRight (8); import.setBounds (top.removeFromRight (120)); r.removeFromTop (28);
    const auto cats = tableCategories(); const int w = r.getWidth() / juce::jmax (1, cats.size()); std::vector<int> used ((size_t) cats.size(), 0);
    for (int i = 0; i < (int) items.size(); ++i) { const int c = cats.indexOf (factory::tableCategory (i)); items[(size_t) i]->setBounds (r.getX() + c * w, r.getY() + used[(size_t) c]++ * 24, w - 8, 21); }
}

// ------------------------------------------------------------------ Themes
struct ThemeBrowser::Card : juce::Component
{
    Card (ThemeBrowser& b, int i) : browser (b), index (i) { setComponentID ("theme:" + juce::String (i)); setHelpText (juce::String (themes()[(size_t) i].name) + ".  " + themes()[(size_t) i].about); }
    void paint (juce::Graphics& g) override
    {
        const auto& t = themes()[(size_t) index]; const auto& c = t.colours; const auto r = getLocalBounds().toFloat().reduced (2); const float zoom = juce::jmax (r.getWidth() / 1240.0f, r.getHeight() / 800.0f); // fills the card
        const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        if (! picture.isValid() || std::abs (scale - pictureScale) > 0.01f) // a small window in this theme's own colours
        {
            pictureScale = scale; picture = juce::Image (juce::Image::ARGB, juce::roundToInt ((float) getWidth() * scale), juce::roundToInt ((float) getHeight() * scale), true);
            juce::Graphics p (picture); p.addTransform (juce::AffineTransform::scale (scale)); juce::Path edge; edge.addRoundedRectangle (r, 8); p.reduceClipRegion (edge); p.setColour (c.back); p.fillRect (r);
            { juce::Graphics::ScopedSaveState s (p); p.addTransform (juce::AffineTransform::scale (zoom).translated (r.getCentreX() - 620 * zoom, r.getY())); drawStill (p, t.scene); drawMoving (p, t.scene, 4.0 + index, 0.25f); }
            auto box = [&] (float x, float y, float w, float h, juce::Colour k) { p.setColour (k); p.fillRoundedRectangle (r.getX() + x * r.getWidth(), r.getY() + y * r.getHeight(), w * r.getWidth(), h * r.getHeight(), 4); };
            const auto glassy = c.panel.withAlpha (juce::jmin (0.85f, t.panelAlpha)); box (0.04f, 0.60f, 0.92f, 0.33f, glassy); box (0.04f, 0.07f, 0.12f, 0.46f, glassy);
            float x = 0.80f; for (auto k : { c.copper, c.glass, c.straw, c.stone }) { p.setColour (k); p.fillEllipse (juce::Rectangle<float> (9, 9).withCentre ({ r.getX() + x * r.getWidth() - 14, r.getY() + 0.765f * r.getHeight() })); x += 0.052f; }
        }
        g.drawImage (picture, getLocalBounds().toFloat());
        g.setColour (c.text); g.setFont (font (14.0f, true)); g.drawText (t.name, r.withTrimmedLeft (r.getWidth() * 0.075f).withTrimmedTop (r.getHeight() * 0.60f).withHeight (r.getHeight() * 0.33f), juce::Justification::centredLeft, false);
        const bool on = index == themeIndex(); g.setColour (on ? th().copper : isMouseOver() ? th().text : th().line); g.drawRoundedRectangle (r, 8, on ? 3.0f : 1.2f);
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && browser.pick) browser.pick (index); }
    ThemeBrowser& browser; const int index; juce::Image picture; float pictureScale = 0;
};
ThemeBrowser::ThemeBrowser() : motion ("Moving background", [this] { if (setMotion) setMotion (! moving); }, "Animates the background.  Turn it off to save a little processor time."), close ({}, [this] { setVisible (false); }, "Closes the themes.", Push::Icon::Cross),
    back ({}, [this] { turn (-1); }, "Previous page of themes.", Push::Icon::Left), next ({}, [this] { turn (1); }, "Next page of themes.", Push::Icon::Right)
{
    for (int i = 0; i < (int) themes().size(); ++i) { cards.push_back (std::make_unique<Card> (*this, i)); addAndMakeVisible (*cards.back()); }
    for (int i = 0; i < pageCount(); ++i) { numbers.push_back (std::make_unique<Push> (juce::String (i + 1), [this, i] { turn (i - page); }, "Shows this page of themes.")); numbers.back()->setComponentID ("themepage:" + juce::String (i)); addAndMakeVisible (*numbers.back()); }
    for (auto* k : { &motion, &close, &back, &next }) addAndMakeVisible (k); back.setComponentID ("themeback"); next.setComponentID ("themenext");
}
ThemeBrowser::~ThemeBrowser() = default;
void ThemeBrowser::turn (int by) { page = juce::jlimit (0, pageCount() - 1, page + by); resized(); repaint(); }
void ThemeBrowser::show (bool m) { page = themeIndex() / perPage; turn (0); showMotion (m); setVisible (true); toFront (false); }
void ThemeBrowser::showMotion (bool m) { moving = m; motion.setOn (m); }
void ThemeBrowser::visibilityChanged() { if (! isVisible()) for (auto& c : cards) c->picture = {}; } // the small pictures are only kept while shown
void ThemeBrowser::paint (juce::Graphics& g)
{
    g.setColour (th().back); g.fillRect (getLocalBounds()); panel (g, getLocalBounds().toFloat(), true, true); g.setColour (th().line); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 9.0f, 1.0f);
    heading (g, "Themes", getLocalBounds().reduced (16, 12).removeFromTop (28), th().text);
}
void ThemeBrowser::resized()
{
    auto r = getLocalBounds().reduced (14, 12); auto top = r.removeFromTop (28); close.setBounds (top.removeFromRight (28)); top.removeFromRight (8); motion.setBounds (top.removeFromRight (150)); r.removeFromTop (10);
    auto turnRow = top.withSizeKeepingCentre (0, 28).withX (getWidth() / 2 - (28 + 17 * (int) numbers.size() + 4)).withWidth (2 * (28 + 17 * (int) numbers.size() + 4)); back.setBounds (turnRow.removeFromLeft (28)); next.setBounds (turnRow.removeFromRight (28)); turnRow.reduce (4, 0); for (int i = 0; i < (int) numbers.size(); ++i) { numbers[(size_t) i]->setBounds (turnRow.removeFromLeft (34).reduced (2, 0)); numbers[(size_t) i]->setOn (i == page); } back.setEnabled (page > 0); next.setEnabled (page + 1 < pageCount());
    const int w = r.getWidth() / 4, h = r.getHeight() / 3; for (int i = 0; i < (int) cards.size(); ++i) { const int k = i - page * perPage; auto& c = *cards[(size_t) i]; c.setVisible (k >= 0 && k < perPage); c.setBounds (r.getX() + (k % 4) * w + 4, r.getY() + (k / 4) * h + 4, w - 8, h - 8); }
}

// ------------------------------------------------------------------ Preset browser
namespace
{
// A few big sections, each with its sub-sections in this order: { category written in the preset, name shown }.
struct Section { const char* name; std::vector<std::pair<const char*, const char*>> parts; };
const std::vector<Section>& sections()
{
    static const std::vector<Section> s {
        { "Bass", { { "Garage Bass", "Garage & Buzz" }, { "Heavy Bass", "Heavy" }, { "808", "808" }, { "Drum & Bass", "Drum & Bass" }, { "Bass", "Classic" } } },
        { "Saws & Leads", { { "Future Bass", "Future Bass" }, { "Supersaw", "Supersaws" }, { "Lead", "Leads" } } },
        { "Hyperpop & Chip", { { "Hyperpop", "Hyperpop" }, { "Chiptune", "Chiptune" }, { "Hyper Bass", "Basses" }, { "Hyper FX", "Hits & Risers" } } },
        { "Keys & Plucks", { { "Pluck & Keys", "Plucks" }, { "Keys & Organs", "Keys & Organs" }, { "Strings & Plucks", "Strings" }, { "Bells & Mallets", "Bells & Mallets" } } },
        { "Pads & Space", { { "Pad", "Pads" }, { "Ambient", "Ambient" }, { "Atmosphere", "Atmospheres" }, { "Voices", "Voices" } } },
        { "Rhythm & FX", { { "Sequence", "Sequences" }, { "Glitch & Rhythm", "Glitch" }, { "Drums & Hits", "Drums & Hits" }, { "Riser & FX", "Risers & FX" } } } };
    return s;
}
const std::pair<const char*, const char*> traitNames[] = { { "Buzzy", "Raspy, forward sounds with plenty of edge." }, { "Bright", "Sparkling, lots of treble." }, { "Dark", "Little treble." }, { "Soft", "Gentle and smooth." }, { "Plucky", "Short, fades while the key is held." }, { "Wide", "Spreads across the speakers." }, { "Moving", "Changes by itself while a key is held." } };
}
static const char* const favoritesTab = "Favorites";
struct PresetBrowser::Row : juce::Component // takes the mouse for one line of the list, so that the star and the right button do not load the sound
{
    explicit Row (PresetBrowser& b) : browser (b) { setHelpText ("Click to load, double-click to load and close.  The star adds the sound to your favorites, and so does a right-click."); }
    static bool onStar (const juce::MouseEvent& e) { return e.x < 30; }
    void paint (juce::Graphics& g) override
    {
        if (row >= browser.count()) return;
        const auto star = starPath ({ 16.0f, (float) getHeight() * 0.5f }, 7); const bool mine = browser.isFavorite (row);
        if (mine) { g.setColour (th().straw); g.fillPath (star); } g.setColour (mine ? th().straw : over ? th().text : th().dim.withAlpha (0.45f)); g.strokePath (star, juce::PathStrokeType (1.2f));
    }
    void hover (bool b) { if (b != over) { over = b; repaint(); } }
    void mouseMove (const juce::MouseEvent& e) override { hover (onStar (e)); } void mouseExit (const juce::MouseEvent&) override { hover (false); }
    void mouseDown (const juce::MouseEvent& e) override // the list may drop this line while it handles the click, so nothing here is touched afterwards
    {
        if (row >= browser.count()) return;
        if (e.mods.isPopupMenu()) browser.rowMenu (row, e.getScreenPosition()); else if (onStar (e)) browser.toggleFavorite (row); else { auto& b = browser; const int r = row; b.load (r); b.list.selectRow (r); }
    }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (! onStar (e) && ! e.mods.isPopupMenu()) browser.setVisible (false); }
    PresetBrowser& browser; int row = 0; bool over = false;
};
juce::Component* PresetBrowser::refreshComponentForRow (int row, bool, juce::Component* old)
{
    if (row < 0 || row >= count()) { delete old; return nullptr; }
    auto* r = static_cast<Row*> (old); if (r == nullptr) r = new Row (*this); r->row = row; r->setComponentID ("row:" + juce::String (row)); r->repaint(); return r;
}
void PresetBrowser::readFavorites() { favorites.clear(); if (favoritesFile.existsAsFile()) { favorites.addLines (favoritesFile.loadFileAsString()); favorites.removeEmptyStrings(); } }
void PresetBrowser::toggleFavorite (int row) { if (row >= 0 && row < count()) { const auto e = shown[(size_t) row]; toggleFavorite (e); } }
void PresetBrowser::toggleFavorite (const Entry& e)
{
    readFavorites(); const auto k = key (e); if (favorites.contains (k)) favorites.removeString (k); else favorites.add (k); // read first: another window may have added some
    favoritesFile.getParentDirectory().createDirectory(); if (! favoritesFile.replaceWithText (favorites.joinIntoString ("\n") + "\n", false, false, "\n")) readFavorites(); // show what is really stored
    if (section == favoritesTab) filter(); else { list.repaint(); showFavorite(); }
}
const PresetBrowser::Entry* PresetBrowser::loaded() const { for (auto& e : all) if (cx.proc.presetIndex >= 0 ? e.factory == cx.proc.presetIndex : e.factory < 0 && e.name == cx.proc.presetName) return &e; return nullptr; }
void PresetBrowser::showFavorite() { const auto* e = loaded(); favorite.setEnabled (e != nullptr); favorite.setOn (e != nullptr && favorites.contains (key (*e))); favorite.repaint(); }
void PresetBrowser::rowMenu (int row, juce::Point<int> screen)
{
    const auto e = shown[(size_t) row]; juce::PopupMenu m; m.addSectionHeader (e.name); m.addItem (1, favorites.contains (key (e)) ? "Remove from favorites" : "Add to favorites");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&list).withTargetScreenArea ({ screen.x, screen.y, 1, 1 }), [safe = juce::Component::SafePointer<PresetBrowser> (this), e] (int r) { if (r == 1 && safe != nullptr) safe->toggleFavorite (e); });
}
PresetBrowser::PresetBrowser (Ctx& x) : favoritesFile (juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Tidewire").getChildFile ("Favorites.txt")), cx (x),
    save ("Save", [this] { saveNamed(); }, "Saves the current sound in your own presets."),
    favorite ("Favorite", [this] { if (auto* e = loaded()) { const auto copy = *e; toggleFavorite (copy); } }, "Adds the loaded sound to your favorites, or takes it out again.", Push::Icon::Star),
    openFile ("Open file...", [this]
    {
        files = std::make_unique<juce::FileChooser> ("Open a preset", TidewireProcessor::userPresetFolder(), "*.tide");
        files->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe = juce::Component::SafePointer<PresetBrowser> (this)] (const juce::FileChooser& c) { if (safe != nullptr && c.getResult().existsAsFile()) safe->cx.proc.loadPresetFile (c.getResult()); });
    }, "Opens a preset file from anywhere."),
    folder ("Show folder", [] { TidewireProcessor::userPresetFolder().createDirectory(); TidewireProcessor::userPresetFolder().revealToUser(); }, "Shows your own presets in Explorer."), close ({}, [this] { setVisible (false); }, "Closes the browser.", Push::Icon::Cross)
{
    setWantsKeyboardFocus (true); list.setModel (this); list.setRowHeight (25);
    for (juce::Component* k : { (juce::Component*) &search, (juce::Component*) &name, (juce::Component*) &list, (juce::Component*) &save, (juce::Component*) &favorite, (juce::Component*) &openFile, (juce::Component*) &folder, (juce::Component*) &close }) addAndMakeVisible (k);
    for (auto* e : { &search, &name }) { e->setFont (font (13.0f)); e->setIndents (8, 5); } search.onTextChange = [this] { filter(); }; name.onTextChange = [this] { confirm = juce::File(); save.setText ("Save"); save.setOn (false); }; 
    search.onEscapeKey = [this] { if (search.isEmpty()) setVisible (false); else search.clear(); filter(); };
    search.onReturnKey = [this] { HostKeys::stop(); if (currentRow() < 0) load (0); filter(); }; // Enter picks the best match, and the keys play it straight away
    name.onReturnKey = [this] { saveNamed(); };
    for (int i = 0; i < (int) std::size (traitNames); ++i) { filters.push_back (std::make_unique<Push> (traitNames[i].first, [this, i] { traits ^= 1 << i; filter(); }, juce::String (traitNames[i].second) + "  Click again to switch the filter off.")); filters.back()->setComponentID ("trait:" + juce::String (i)); addAndMakeVisible (*filters.back()); }
    favorite.setComponentID ("favorite"); readFavorites(); cx.proc.patchChanged.addChangeListener (this); rescan(); filter();
}
PresetBrowser::~PresetBrowser() { cx.proc.patchChanged.removeChangeListener (this); list.setModel (nullptr); }
void PresetBrowser::saveNamed()
{
    const auto n = juce::File::createLegalFileName (name.getText().trim()); if (n.isEmpty()) { HostKeys::start (name); return; }
    const auto f = TidewireProcessor::userPresetFolder().getChildFile (n + ".tide");
    if (f.existsAsFile() && confirm != f) { confirm = f; save.setText ("Replace?"); save.setOn (true); return; }
    confirm = juce::File(); save.setText ("Save"); save.setOn (false); HostKeys::stop(); cx.proc.savePresetFile (f); rescan(); filter();
}
void PresetBrowser::rescan()
{
    // The factory list itself never changes order, because projects remember positions in it. Here related kinds sit together.
    all.clear(); const auto& bank = factoryPresets(); auto add = [&] (size_t i, const juce::String& section, const char* label) { all.push_back ({ bank[i].name, bank[i].category, section, label, (int) i, {}, i < std::size (presetTraits) ? presetTraits[i] : 0 }); };
    for (size_t i = 0; i < bank.size(); ++i) if (juce::String (bank[i].category) == "Basic") add (i, {}, "Start here");
    for (auto& s : sections()) for (auto& part : s.parts) for (size_t i = 0; i < bank.size(); ++i) if (std::strcmp (bank[i].category, part.first) == 0) add (i, s.name, part.second);
    auto found = TidewireProcessor::userPresetFolder().findChildFiles (juce::File::findFiles, true, "*.tide"); found.sort(); for (auto& f : found) all.push_back ({ f.getFileNameWithoutExtension(), "My presets", "My presets", "", -1, f });
    if (tabs.empty())
    {
        auto tab = [this] (const juce::String& text, const juce::String& s, const juce::String& c, const juce::String& id, const char* help) { tabs.push_back ({ std::make_unique<Push> (text, [this, s, c] { section = s; category = c == category ? juce::String() : c; filter(); }, help), s, c }); tabs.back().button->setComponentID (id); addAndMakeVisible (*tabs.back().button); };
        tab ("All", {}, {}, "section:All", "Shows every sound.");
        tab (favoritesTab, favoritesTab, {}, "section:Favorites", "Shows the sounds you gave a star.");
        for (auto& s : sections()) { tab (s.name, s.name, {}, "section:" + juce::String (s.name), "Shows this family and opens its sub-sections."); for (auto& part : s.parts) tab (part.second, s.name, part.first, "part:" + juce::String (part.first), "Shows only this kind of sound.  Click again for the whole family."); }
        tab ("My presets", "My presets", {}, "section:My presets", "Shows the sounds you saved.");
    }
    resized();
}
void PresetBrowser::filter()
{
    // Every typed word must occur in the name or the kind, and every filter that is on must fit. A search that finds nothing in the chosen kind looks through all of them.
    const auto words = juce::StringArray::fromTokens (search.getText().trim(), false);
    auto collect = [&] (const juce::String& inSection, const juce::String& kind)
    {
        shown.clear();
        for (auto& e : all) if ((inSection.isEmpty() || (inSection == favoritesTab ? favorites.contains (key (e)) : e.section == inSection)) && (kind.isEmpty() || e.category == kind) && (e.traits & traits) == traits && std::all_of (words.begin(), words.end(), [&e] (const juce::String& w) { return e.name.containsIgnoreCase (w) || e.category.containsIgnoreCase (w) || e.section.containsIgnoreCase (w) || e.label.containsIgnoreCase (w); })) shown.push_back (e);
    };
    collect (section, category); if (shown.empty() && ! words.isEmpty()) collect ({}, {});
    if (! words.isEmpty()) std::stable_partition (shown.begin(), shown.end(), [&words] (const Entry& e) { return e.name.startsWithIgnoreCase (words[0]); });
    for (auto& t : tabs) t.button->setOn (t.section == section && t.category == category); for (int i = 0; i < (int) filters.size(); ++i) filters[(size_t) i]->setOn ((traits >> i & 1) != 0);
    resized(); list.updateContent(); list.selectRow (currentRow(), true); list.repaint(); repaint(); showFavorite();
}
int PresetBrowser::currentRow() const
{ for (int i = 0; i < (int) shown.size(); ++i) if (auto& e = shown[(size_t) i]; cx.proc.presetIndex >= 0 ? e.factory == cx.proc.presetIndex : e.factory < 0 && e.name == cx.proc.presetName) return i; return -1; }
void PresetBrowser::load (int row) { if (row < 0 || row >= (int) shown.size()) return; const auto e = shown[(size_t) row]; if (e.factory >= 0) cx.proc.loadPreset (e.factory); else cx.proc.loadPresetFile (e.file); }
void PresetBrowser::step (int by) { if (shown.empty()) { search.clear(); section.clear(); category.clear(); traits = 0; filter(); } if (shown.empty()) return; const int n = (int) shown.size(), c = currentRow(); const int row = c < 0 ? 0 : (c + by + n) % n; load (row); list.selectRow (row, false); }
void PresetBrowser::open() { readFavorites(); rescan(); name.setText (cx.proc.presetIndex >= 0 ? juce::String() : cx.proc.presetName, false); for (auto* e : { &search, &name }) { e->applyColourToAllText (th().text); e->setTextToShowWhenEmpty (e == &search ? "Search" : "Name for a new preset", th().dim); } filter(); setVisible (true); toFront (false); HostKeys::arrows (*this, [this] (int by) { if (const int c = currentRow(); c < 0 || juce::isPositiveAndBelow (c + by, count())) step (by); }); }
bool PresetBrowser::keyPressed (const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey || k == juce::KeyPress::returnKey) { setVisible (false); return true; } return false; }
void PresetBrowser::paint (juce::Graphics& g) { g.setColour (th().back); g.fillRect (getLocalBounds()); panel (g, getLocalBounds().toFloat(), true, true); g.setColour (th().line); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 9.0f, 1.0f);
    g.setColour (th().dim); g.setFont (font (12.5f)); g.drawText (juce::String ((int) shown.size()) + (shown.size() == 1 ? " sound" : " sounds"), countBox, juce::Justification::centredRight, false);
    for (auto& t : tabs) if (t.category.isNotEmpty() && t.button->isVisible()) { g.setColour (th().line); g.fillRect (27, t.button->getY() - 2, 2, t.button->getHeight() + 4); } // a rail beside the open family's sub-sections
    if (shown.empty()) { g.setColour (th().dim); g.setFont (font (13.0f)); g.drawText (search.isEmpty() && traits == 0 && section == favoritesTab ? "No favorites yet.  Click the star beside a sound, or right-click it." : search.isEmpty() && traits == 0 ? "Nothing saved here yet.  Name a sound below and press Save." : traits != 0 ? "No preset matches.  Switch off a filter or try another word." : "No preset matches.  Try another word.", list.getBounds().removeFromTop (60), juce::Justification::centred, false); }
}
void PresetBrowser::resized()
{
    auto r = getLocalBounds().reduced (14, 12); auto top = r.removeFromTop (28); close.setBounds (top.removeFromRight (28)); search.setBounds (top.removeFromLeft (340)); r.removeFromTop (10);
    auto low = r.removeFromBottom (28); name.setBounds (low.removeFromLeft (340)); low.removeFromLeft (8); save.setBounds (low.removeFromLeft (80)); low.removeFromLeft (8); favorite.setBounds (low.removeFromLeft (100)); folder.setBounds (low.removeFromRight (104)); low.removeFromRight (8); openFile.setBounds (low.removeFromRight (104)); r.removeFromBottom (10);
    auto left = r.removeFromLeft (190); r.removeFromLeft (12);
    for (auto& t : tabs) { const bool part = t.category.isNotEmpty(); t.button->setVisible (! part || t.section == section); if (t.button->isVisible()) t.button->setBounds (left.removeFromTop (part ? 28 : 34).withTrimmedLeft (part ? 24 : 0).withTrimmedBottom (part ? 3 : 5)); }
    auto row = r.removeFromTop (26); r.removeFromTop (8); countBox = row.removeFromRight (90).withTrimmedRight (16); const int w = juce::jmin (96, row.getWidth() / juce::jmax (1, (int) filters.size())); for (auto& f : filters) f->setBounds (row.removeFromLeft (w).withTrimmedRight (6)); list.setBounds (r);
}
void PresetBrowser::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool)
{
    if (row >= (int) shown.size()) return; const auto& e = shown[(size_t) row]; const bool cur = row == currentRow(); auto r = juce::Rectangle<int> (w, h);
    if (cur) { g.setColour (th().raised); g.fillRoundedRectangle (r.toFloat().reduced (1), 5.0f); } g.setColour (cur ? th().foam : th().text); g.setFont (font (13.0f, cur)); g.drawText (e.name, r.withTrimmedLeft (32), juce::Justification::centredLeft, true);
    g.setColour (th().dim); g.setFont (font (12.0f)); g.drawText ((section.isEmpty() || section == favoritesTab) && e.section.isNotEmpty() && e.label.isNotEmpty() ? e.section + "  /  " + e.label : e.label.isNotEmpty() ? e.label : e.category, r.withTrimmedRight (16), juce::Justification::centredRight, true);
}
}
