#include "Controls.h"
#include "HostKeys.h"
using namespace tw;
namespace ui
{
static constexpr float pi = juce::MathConstants<float>::pi;

bool visibleIn (const juce::Component& comp, const juce::Component* root)
{
    for (auto* k = &comp; k != nullptr; k = k->getParentComponent()) { if (! k->isVisible()) return false; if (k == root) return true; }
    return false;
}

juce::String destinationGroup (int p)
{
    if (p < bOn) return "Osc A";
    if (p < sOn) return "Osc B";
    if (p < nOn) return "Sub";
    if (p < fOn) return "Noise";
    if (p < e1Attack) return "Filter";
    if (p < l1Rate) return "Env " + juce::String (1 + (p - e1Attack) / (e2Attack - e1Attack));
    if (p < macro1) return "LFO " + juce::String (1 + (p - l1Rate) / (l2Rate - l1Rate));
    if (p < dsOn) return "Voice and master";
    int best = -1;
    for (int f = 0; f < NumFx; ++f) if (fxOnParam[f] <= p && (best < 0 || fxOnParam[f] > fxOnParam[best])) best = f;
    return best >= 0 ? "FX " + juce::String (fxNames[best]) : juce::String();
}
juce::PopupMenu sourceMenu (int current, int firstId, bool withNone)
{
    juce::PopupMenu m;
    for (int s = withNone ? 0 : 1; s < NumModSrcs; ++s)
    {
        if (s == srcLfo1 || s == srcVelocity || s == srcMacro1) m.addSeparator();
        m.addItem (firstId + s, modSrcNames[s], true, s == current);
    }
    return m;
}
juce::PopupMenu destinationMenu (int current, int firstId)
{
    juce::PopupMenu m, sub; juce::String group;
    auto flush = [&] { if (sub.getNumItems() > 0) m.addSubMenu (group, sub, true, nullptr, current >= 0 && destinationGroup (current) == group); sub.clear(); };
    for (int p = 0; p < NumParams; ++p)
    {
        if (! isModulatable (p)) continue;
        if (const auto g = destinationGroup (p); g != group) { flush(); group = g; }
        sub.addItem (firstId + p, paramDefs[p].name, true, p == current);
    }
    flush();
    return m;
}

std::unique_ptr<juce::TextEditor> inlineEntry (juce::Component& owner, juce::Rectangle<int> r, const juce::String& text,
                                               std::function<void (juce::String)> done, std::function<void()> close)
{
    auto e = std::make_unique<juce::TextEditor>();
    e->setBounds (r);
    e->setFont (font (12.0f));
    e->setIndents (4, 2);
    e->setText (text, false);
    owner.addAndMakeVisible (*e);
    e->selectAll();
    auto finish = [owner = juce::Component::SafePointer<juce::Component> (&owner), done, close, ed = juce::Component::SafePointer<juce::TextEditor> (e.get()), over = std::make_shared<bool> (false)] (bool ok)
    {
        if (*over || ed == nullptr) return;
        *over = true; const auto t = ed->getText(); HostKeys::stop();
        // Deleting the box from inside its own callback is not allowed, so it goes on the next message.
        juce::MessageManager::callAsync ([owner, done, close, t, ok] { if (owner != nullptr) { if (ok) done (t); close(); } });
    };
    e->onReturnKey = [finish] { finish (true); };
    e->onEscapeKey = [finish] { finish (false); };
    HostKeys::start (*e, [finish] { finish (true); });
    return e;
}

// ------------------------------------------------------------------ Dial
static juce::Colour copperAccent() { return th().copper; }

Dial::Dial (Ctx& x, int p, juce::String l, juce::Colour (*a)()) : Ticker (x), param (p), label (std::move (l)), accent (a != nullptr ? a : copperAccent)
{
    setComponentID (paramDefs[p].id);
    setHelpText (juce::String (paramDefs[p].name) + ".  Drag to change, Shift for fine, double-click to reset, right-click for more."
                 + (isModulatable (p) ? "  Drop a wire here to modulate it." : ""));
}
juce::Point<float> Dial::centre() const { return { (float) getWidth() * 0.5f, (float) (getHeight() - 15) * 0.5f }; }
float Dial::radius() const { return (float) juce::jmin (getWidth(), getHeight() - 15) * 0.5f - 7.0f; }

void Dial::setNorm (float n)
{
    n = juce::jlimit (0.0f, 1.0f, n);
    cx.proc.param (param)->setValueNotifyingHost (toNorm (param, fromNorm (param, n)));
}

void Dial::tick()
{
    if (! visibleIn (*this, cx.root)) return;
    juce::uint32 h = 17; bool routed = false;
    forRoutes (cx.proc.patch, param, [&] (int i, ModSlot& m)
    {
        routed = true;
        h = h * 31 + (juce::uint32) (i * 64 + m.src.load() * 2 + (m.bipolar ? 1 : 0)); h = h * 31 + (juce::uint32) juce::roundToInt (m.amount * 500 + 500);
    });
    const float n = norm();
    const float lv = routed && cx.proc.engine.activeVoices > 0 ? toNorm (param, cx.proc.engine.liveValues[(size_t) param].load()) : -1.0f;
    const bool target = cx.wireTarget == this, wiring = cx.wireSrc != srcNone;
    bool changed = std::abs (n - shown) > 1.0e-5f || std::abs (lv - shownLive) > 0.003f || h != routeHash || target != wasTarget || wiring != wasWiring;
    if (wheelFrames > 0 && --wheelFrames == 0) changed = true;
    if (! changed) return;
    shown = n; shownLive = lv; routeHash = h; wasTarget = target; wasWiring = wiring;
    repaint();
}

void Dial::paint (juce::Graphics& g)
{
    const auto& t = th();
    const auto c = centre(); const float r = radius(), n = norm();
    const auto disc = juce::Rectangle<float> (r * 2, r * 2).withCentre (c);
    const auto col = accent();
    const bool hot = isMouseOver() || dragging || wheelFrames > 0;

    g.setColour (t.well);
    g.fillEllipse (disc);
    {
        juce::Graphics::ScopedSaveState s (g);
        juce::Path clip; clip.addEllipse (disc.reduced (1.5f)); g.reduceClipRegion (clip);
        const float y = c.y + (r - 1.5f) * std::cos (n * pi);
        juce::Path water; water.startNewSubPath (c.x - r, c.y + r + 1);
        for (float x = -r; x <= r; x += 2.0f) water.lineTo (c.x + x, y + 1.1f * std::sin (x * 0.33f + (float) param));
        water.lineTo (c.x + r, c.y + r + 1); water.closeSubPath();
        g.setColour (col.withAlpha (hot ? 0.85f : 0.68f)); g.fillPath (water);
        if (centred (param) && paramDefs[param].kind != Kind::Int) { g.setColour (t.dim.withAlpha (0.5f)); g.drawLine (c.x - r, c.y, c.x + r, c.y, 1.0f); }
    }
    g.setColour (hot ? t.text : t.line.brighter (0.25f));
    g.drawEllipse (disc, 1.3f);
    if (paramDefs[param].kind == Kind::Int)
    {
        const auto txt = juce::String ((int) cx.proc.value (param));
        const auto box = disc.toNearestInt();
        g.setFont (font (15.0f, true));
        g.setColour (t.well.withAlpha (0.8f));
        for (auto d : { juce::Point<int> (1, 0), { -1, 0 }, { 0, 1 }, { 0, -1 } }) g.drawText (txt, box + d, juce::Justification::centred, false);
        g.setColour (t.foam); g.drawText (txt, box, juce::Justification::centred, false);
    }

    // Wires: right side for the first routing, left for the second, then a second pair further out.
    int k = 0;
    auto arc = [&] (bool right, float rad, float a, float b)
    {
        a = juce::jlimit (0.0f, 1.0f, a); b = juce::jlimit (0.0f, 1.0f, b);
        juce::Path p; const float s = right ? 1.0f : -1.0f;
        p.addCentredArc (c.x, c.y, rad, rad, 0, s * (pi - a * pi), s * (pi - b * pi), true);
        return p;
    };
    forRoutes (cx.proc.patch, param, [&] (int, ModSlot& m)
    {
        if (k >= 4) return;
        const bool right = k % 2 == 0; const float rad = r + 3.0f + 2.6f * (float) (k / 2);
        const auto sc = srcColour (m.src); const float a = m.amount;
        g.setColour (sc.withAlpha (0.25f)); g.strokePath (arc (right, rad, 0, 1), juce::PathStrokeType (1.4f));
        g.setColour (sc); g.strokePath (arc (right, rad, m.bipolar ? n - a : n, n + a), juce::PathStrokeType (2.6f));
        ++k;
    });
    if (k > 0 && shownLive >= 0)
    {
        const float ang = pi - shownLive * pi;
        g.setColour (t.foam);
        for (float s : { 1.0f, -1.0f }) if (s > 0 || k > 1)
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ c.x + s * (r + 3.0f) * std::sin (ang), c.y - (r + 3.0f) * std::cos (ang) }));
    }
    if (cx.wireSrc != srcNone && canModulate())
    {
        const bool target = cx.wireTarget == this;
        g.setColour (srcColour (cx.wireSrc).withAlpha (target ? 1.0f : 0.45f));
        g.drawEllipse (disc.expanded (4.5f), target ? 2.6f : 1.2f);
    }
    g.setFont (font (11.5f, hot));
    g.setColour (hot ? t.foam : t.dim);
    g.drawText ((hot && paramDefs[param].kind != Kind::Int) || label.isEmpty() ? cx.proc.param (param)->getCurrentValueAsText() : label,
                getLocalBounds().removeFromBottom (15), juce::Justification::centred, false);
}

void Dial::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { menu(); return; }
    lastY = e.position.y;
    ringSlot = -1;
    const auto d = e.position - centre();
    if (d.getDistanceFromOrigin() > radius() + 1.0f && e.position.y < (float) (getHeight() - 15))
    {
        int k = 0;
        forRoutes (cx.proc.patch, param, [&] (int i, ModSlot&) { if ((k % 2 == 0) == (d.x >= 0) && ringSlot < 0) ringSlot = i; ++k; });
    }
    dragging = true;
    if (ringSlot < 0) { dragNorm = norm(); cx.proc.param (param)->beginChangeGesture(); }
    e.source.enableUnboundedMouseMovement (true);
    repaint();
}
void Dial::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    const float dy = (lastY - e.position.y) / (e.mods.isShiftDown() ? 1600.0f : 170.0f);
    lastY = e.position.y;
    if (ringSlot >= 0)
    {
        auto& m = cx.proc.patch.mods[(size_t) ringSlot];
        m.amount = juce::jlimit (-1.0f, 1.0f, m.amount + dy);
        return;
    }
    dragNorm = juce::jlimit (0.0f, 1.0f, dragNorm + dy);
    setNorm (dragNorm);
}
void Dial::mouseUp (const juce::MouseEvent&)
{
    if (! dragging) return;
    dragging = false;
    if (ringSlot < 0) cx.proc.param (param)->endChangeGesture();
    ringSlot = -1;
    repaint();
}
void Dial::mouseDoubleClick (const juce::MouseEvent&) { cx.proc.setValue (param, paramDefs[param].def); }
void Dial::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const float d = w.deltaY * (w.isReversed ? -1.0f : 1.0f);
    if (d == 0) return;
    const auto& def = paramDefs[param];
    if (def.kind == Kind::Int) cx.proc.setValue (param, juce::jlimit (def.min, def.max, cx.proc.value (param) + (d > 0 ? 1.0f : -1.0f)));
    else { auto* h = cx.proc.param (param); h->beginChangeGesture(); setNorm (norm() + d * (e.mods.isShiftDown() ? 0.015f : 0.12f)); h->endChangeGesture(); }
    wheelFrames = 50;
}
void Dial::typeValue()
{
    entry = inlineEntry (*this, getLocalBounds().removeFromBottom (19), cx.proc.param (param)->getCurrentValueAsText(),
        [this] (juce::String t) { auto* h = cx.proc.param (param); h->beginChangeGesture(); h->setValueNotifyingHost (h->getValueForText (t)); h->endChangeGesture(); },
        [this] { entry.reset(); });
}
void Dial::menu()
{
    juce::PopupMenu m;
    m.addSectionHeader (juce::String (paramDefs[param].name) + ": " + cx.proc.param (param)->getCurrentValueAsText());
    m.addItem (1, "Type a value...");
    m.addItem (2, "Reset");
    int routes = 0;
    if (canModulate())
    {
        m.addSeparator();
        forRoutes (cx.proc.patch, param, [&] (int i, ModSlot& s)
        {
            juce::PopupMenu r;
            r.addItem (1000 + i, "Remove");
            r.addItem (2000 + i, "Both directions", true, s.bipolar);
            r.addItem (3000 + i, "Invert");
            m.addSubMenu (juce::String (modSrcNames[s.src]) + "  " + juce::String (juce::roundToInt (s.amount * 100)) + " %", r);
            ++routes;
        });
        if (routes > 0) m.addItem (3, "Remove all modulation");
        m.addSubMenu ("Modulate with", sourceMenu (-1, 100, false));
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe = juce::Component::SafePointer<Dial> (this)] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& d = *safe; auto& patch = d.cx.proc.patch;
        if (r == 1) d.typeValue();
        else if (r == 2) d.cx.proc.setValue (d.param, paramDefs[d.param].def);
        else if (r == 3) forRoutes (patch, d.param, [] (int, ModSlot& s) { s.clear(); });
        else if (r >= 3000) { auto& s = patch.mods[(size_t) (r - 3000)]; s.amount = -s.amount; }
        else if (r >= 2000) { auto& s = patch.mods[(size_t) (r - 2000)]; s.bipolar = ! s.bipolar; }
        else if (r >= 1000) patch.mods[(size_t) (r - 1000)].clear();
        else if (r > 100) patch.connect (r - 100, d.param, 0.3f, centred (d.param));
    });
}

// ------------------------------------------------------------------ Chooser
Chooser::Chooser (Ctx& x, int p, juce::String help) : Ticker (x), param (p)
{
    setComponentID (paramDefs[p].id);
    setHelpText (help);
    text = [this] { return cx.proc.param (param)->getCurrentValueAsText(); };
    menu = [this]
    {
        juce::PopupMenu m; int i = 0;
        for (auto& s : juce::StringArray::fromTokens (paramDefs[param].choices, "|", "")) { m.addItem (i + 1, s, true, i == (int) cx.proc.value (param)); ++i; }
        return m;
    };
    picked = [this] (int r) { cx.proc.setValue (param, (float) (r - 1)); };
}
Chooser::Chooser (Ctx& x, std::function<juce::String()> t, std::function<juce::PopupMenu()> m, std::function<void (int)> p, juce::String help)
    : Ticker (x), text (std::move (t)), menu (std::move (m)), picked (std::move (p)) { setHelpText (help); }
void Chooser::tick() { if (visibleIn (*this, cx.root)) if (const auto t = text(); t != shown) { shown = t; repaint(); } }
void Chooser::paint (juce::Graphics& g)
{
    const auto& t = th(); auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (isMouseOver() ? t.raised : t.well); g.fillRoundedRectangle (r, 4.0f);
    g.setColour (t.line); g.drawRoundedRectangle (r, 4.0f, 1.0f);
    const float x = r.getRight() - 9, y = r.getCentreY();
    juce::Path v; v.startNewSubPath (x - 3.5f, y - 1.8f); v.lineTo (x, y + 1.8f); v.lineTo (x + 3.5f, y - 1.8f);
    g.setColour (t.dim); g.strokePath (v, juce::PathStrokeType (1.3f));
    g.setFont (font (12.0f)); g.setColour (textColour ? textColour() : t.text);
    g.drawFittedText (text(), getLocalBounds().withTrimmedLeft (6).withTrimmedRight (15), juce::Justification::centredLeft, 1, 0.8f);
}
void Chooser::mouseDown (const juce::MouseEvent&)
{
    if (open) { open(); return; }
    menu().showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
        [safe = juce::Component::SafePointer<Chooser> (this)] (int r) { if (safe != nullptr && r != 0) safe->picked (r); });
}
void Chooser::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (param < 0) return;
    wheel += w.deltaY * (w.isReversed ? -1.0f : 1.0f);
    if (std::abs (wheel) < 0.1f) return;
    const float v = cx.proc.value (param) + (wheel > 0 ? -1.0f : 1.0f); wheel = 0;
    if (v >= paramDefs[param].min && v <= paramDefs[param].max) cx.proc.setValue (param, v);
}

// ------------------------------------------------------------------ Valve
Valve::Valve (Ctx& x, int p, juce::String l, juce::String help) : Ticker (x), param (p), label (std::move (l))
{ setComponentID (paramDefs[p].id); setHelpText (help); shown = cx.proc.value (p) > 0.5f; }
void Valve::tick() { const bool v = cx.proc.value (param) > 0.5f; if (v != shown) { shown = v; repaint(); if (auto* q = getParentComponent()) q->repaint(); } }
void Valve::paint (juce::Graphics& g)
{
    const auto& t = th(); const bool on = cx.proc.value (param) > 0.5f;
    auto r = juce::Rectangle<float> (1.0f, (float) getHeight() * 0.5f - 6.0f, 22.0f, 12.0f);
    g.setColour (on ? t.copper : t.well); g.fillRoundedRectangle (r, 6.0f);
    g.setColour (on ? t.copper : t.line.brighter (0.2f)); g.drawRoundedRectangle (r, 6.0f, 1.0f);
    g.setColour (on ? t.well : t.dim); g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ on ? r.getRight() - 6 : r.getX() + 6, r.getCentreY() }));
    g.setFont (font (12.0f)); g.setColour (on ? t.text : t.dim);
    g.drawText (label, getLocalBounds().withTrimmedLeft (28), juce::Justification::centredLeft, false);
}
void Valve::mouseDown (const juce::MouseEvent&) { cx.proc.setValue (param, cx.proc.value (param) > 0.5f ? 0.0f : 1.0f); tick(); }

// ------------------------------------------------------------------ Push
Push::Push (juce::String t, std::function<void()> f, juce::String help, Icon i) : onClick (std::move (f)), text (std::move (t)), icon (i) { setHelpText (help); }
juce::Path starPath (juce::Point<float> centre, float radius) { juce::Path p; p.addStar (centre, 5, radius * 0.45f, radius); return p.createPathWithRoundedCorners (radius * 0.14f); }
static juce::Path heartPath (juce::Point<float> c, float r)
{
    juce::Path p; p.startNewSubPath (c.x, c.y - r * 0.45f);
    p.cubicTo (c.x + r * 0.35f, c.y - r * 1.25f, c.x + r * 1.7f, c.y - r * 0.55f, c.x, c.y + r * 0.95f);
    p.cubicTo (c.x - r * 1.7f, c.y - r * 0.55f, c.x - r * 0.35f, c.y - r * 1.25f, c.x, c.y - r * 0.45f);
    p.closeSubPath(); return p;
}
void Push::paint (juce::Graphics& g)
{
    const auto& t = th(); auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool down = isMouseButtonDown(), over = isMouseOver();
    g.setColour (on ? t.copper : down ? t.line : over ? t.raised.brighter (0.12f) : t.raised.withAlpha (isEnabled() ? 1.0f : 0.4f));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (on ? t.well : ! isEnabled() ? t.dim.withAlpha (0.5f) : icon == Icon::Heart ? t.copper : t.text);
    const auto c = r.getCentre(); juce::Path p;
    if (icon == Icon::Left)       { p.startNewSubPath (c.x + 2.5f, c.y - 5); p.lineTo (c.x - 2.5f, c.y); p.lineTo (c.x + 2.5f, c.y + 5); }
    else if (icon == Icon::Right) { p.startNewSubPath (c.x - 2.5f, c.y - 5); p.lineTo (c.x + 2.5f, c.y); p.lineTo (c.x - 2.5f, c.y + 5); }
    else if (icon == Icon::Cross) { p.startNewSubPath (c.x - 3.5f, c.y - 3.5f); p.lineTo (c.x + 3.5f, c.y + 3.5f); p.startNewSubPath (c.x + 3.5f, c.y - 3.5f); p.lineTo (c.x - 3.5f, c.y + 3.5f); }
    if (! p.isEmpty()) g.strokePath (p, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (icon == Icon::Star) { const auto s = starPath ({ r.getX() + 16, c.y }, 7); on ? g.fillPath (s) : g.strokePath (s, juce::PathStrokeType (1.3f)); }
    if (icon == Icon::Heart) g.fillPath (heartPath ({ r.getX() + 16, c.y + 0.5f }, 5.5f));
    g.setFont (font (12.5f, on));
    if (text.isNotEmpty()) g.drawFittedText (text, getLocalBounds().withTrimmedLeft (icon == Icon::Star || icon == Icon::Heart ? 20 : 0).reduced (6, 0), juce::Justification::centred, 1, 0.8f);
}
void Push::mouseUp (const juce::MouseEvent& e) { repaint(); if (isEnabled() && getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }

// ------------------------------------------------------------------ Plug
Plug::Plug (Ctx& x, int s) : Ticker (x), src (s)
{
    setComponentID ("src:" + juce::String (s));
    juce::String h = juce::String (modSrcNames[s]) + ".  Drag its wire onto any control to modulate it.";
    if (s <= srcLfo4) h << "  Click to edit its curve.";
    if (s >= srcMacro1) h << "  Double-click to rename.";
    setHelpText (h);
    setMouseCursor (juce::MouseCursor::PointingHandCursor); // JUCE 8.0.9 rebuilds and leaks its DraggingHandCursor on every use
}
juce::String Plug::title() const { return src >= srcMacro1 ? cx.proc.macroNames[src - srcMacro1] : juce::String (modSrcNames[src]); }
void Plug::tick()
{
    if (! visibleIn (*this, cx.root)) return;
    const float l = cx.proc.engine.activeVoices > 0 || src >= srcMacro1 || src == srcModWheel ? cx.proc.engine.srcMeters[(size_t) src].load() : 0.0f;
    int n = 0; for (auto& m : cx.proc.patch.mods) n += m.used() && (m.src == src || m.aux == src) ? 1 : 0;
    const bool sel = cx.editing == src; const auto t = title();
    if (std::abs (l - level) < 0.01f && n == routes && sel == selected && t == shownTitle) return;
    level = l; routes = n; selected = sel; shownTitle = t; repaint();
}
void Plug::paint (juce::Graphics& g)
{
    const auto& t = th(); const auto col = srcColour (src);
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (selected ? t.raised : isMouseOver() ? t.raised.withAlpha (0.7f) : t.well.withAlpha (0.65f)); g.fillRoundedRectangle (r, 5.0f);
    if (selected) { g.setColour (col); g.drawRoundedRectangle (r, 5.0f, 1.2f); }
    const juce::Point<float> c { 11.0f, r.getCentreY() };
    g.setColour (col); g.drawEllipse (juce::Rectangle<float> (10, 10).withCentre (c), 1.8f);
    if (routes > 0) g.fillEllipse (juce::Rectangle<float> (5, 5).withCentre (c));
    g.setColour (col.withAlpha (0.9f)); g.fillRoundedRectangle (20.0f, r.getBottom() - 3.5f, (r.getWidth() - 26.0f) * juce::jlimit (0.0f, 1.0f, level), 2.0f, 1.0f);
    g.setFont (font (12.0f, selected)); g.setColour (t.text);
    g.drawFittedText (title(), getLocalBounds().withTrimmedLeft (21).withTrimmedRight (routes > 0 && src < srcMacro1 ? 18 : 3).withTrimmedBottom (2), juce::Justification::centredLeft, 1, 0.75f);
    if (routes > 0 && src < srcMacro1) { g.setColour (col); g.setFont (font (11.0f, true)); g.drawText (juce::String (routes), getLocalBounds().withTrimmedRight (6).withTrimmedBottom (2), juce::Justification::centredRight, false); }
}
void Plug::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() && src >= srcMacro1) { rename(); return; }
    if (src <= srcLfo4 && cx.editSource) cx.editSource (src);
}
void Plug::mouseDrag (const juce::MouseEvent& e)
{
    const auto p = cx.root->getLocalPoint (this, e.position);
    if (! wiring && e.getDistanceFromDragStart() > 4 && ! e.mods.isPopupMenu()) { wiring = true; cx.wireBegin (src, cx.root->getLocalPoint (this, juce::Point<float> (11.0f, (float) getHeight() * 0.5f))); }
    if (wiring) cx.wireMove (p);
}
void Plug::mouseUp (const juce::MouseEvent& e) { if (wiring) { wiring = false; cx.wireEnd (cx.root->getLocalPoint (this, e.position), true); } }
void Plug::mouseDoubleClick (const juce::MouseEvent&) { if (src >= srcMacro1) rename(); }
void Plug::rename()
{
    entry = inlineEntry (*this, getLocalBounds(), title(), [this] (juce::String t) { t = t.trim().substring (0, 24); if (t.isNotEmpty()) cx.proc.macroNames.set (src - srcMacro1, t); }, [this] { entry.reset(); });
}

// ------------------------------------------------------------------ AmountBar
AmountBar::AmountBar (Ctx& x, int i) : Ticker (x), slot (x.proc.patch.mods[(size_t) i])
{ setComponentID ("amount:" + juce::String (i)); setHelpText ("Amount of modulation.  Drag sideways, Shift for fine, double-click for zero."); }
void AmountBar::tick() { if (visibleIn (*this, cx.root) && (slot.amount != shown || slot.src != shownSrc)) { shown = slot.amount; shownSrc = slot.src; repaint(); } }
void AmountBar::paint (juce::Graphics& g)
{
    const auto& t = th(); auto r = getLocalBounds().toFloat().reduced (0.5f); const float a = slot.amount, mid = r.getCentreX();
    g.setColour (t.well); g.fillRoundedRectangle (r, 4.0f);
    g.setColour (srcColour (slot.src).withAlpha (slot.used() ? 0.55f : 0.2f));
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (mid, mid + a * r.getWidth() * 0.5f), r.getY() + 2, juce::jmax (mid, mid + a * r.getWidth() * 0.5f), r.getBottom() - 2));
    g.setColour (t.line); g.drawRoundedRectangle (r, 4.0f, 1.0f); g.fillRect (mid - 0.5f, r.getY(), 1.0f, r.getHeight());
    g.setColour (slot.used() ? t.text : t.dim); g.setFont (font (12.0f)); g.drawText (juce::String (juce::roundToInt (a * 100)) + " %", getLocalBounds().withTrimmedLeft (6), juce::Justification::centredLeft, false);
}
void AmountBar::mouseDown (const juce::MouseEvent& e) { lastX = e.position.x; }
void AmountBar::mouseDrag (const juce::MouseEvent& e)
{
    slot.amount = juce::jlimit (-1.0f, 1.0f, slot.amount + (e.position.x - lastX) / ((float) getWidth() * (e.mods.isShiftDown() ? 5.0f : 0.5f)));
    lastX = e.position.x;
}
void AmountBar::mouseDoubleClick (const juce::MouseEvent&) { slot.amount = 0.0f; }
void AmountBar::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { slot.amount = juce::jlimit (-1.0f, 1.0f, slot.amount + w.deltaY * 0.1f); }
}
