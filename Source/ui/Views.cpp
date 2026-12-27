#include "Views.h"
using namespace tw;
namespace ui
{
static float dbToY (float db, juce::Rectangle<float> a) { return juce::jmap (juce::jlimit (-60.0f, 30.0f, db), 30.0f, -60.0f, a.getY(), a.getBottom()); }

// ------------------------------------------------------------------ WaveView
WaveView::WaveView (Ctx& x, int o, juce::Colour (*a)()) : Ticker (x), osc (o), accent (a)
{
    setComponentID ("wave:" + juce::String (o));
    setHelpText ("The wavetable.  Drag up or down to move through it.  Drop an audio file here to use it as a table.");
}
float WaveView::position() const
{
    const int p = oscParam (osc, aPos); bool routed = false;
    forRoutes (cx.proc.patch, p, [&] (int, ModSlot&) { routed = true; });
    return routed && cx.proc.engine.activeVoices > 0 ? cx.proc.engine.liveValues[(size_t) p].load() : cx.proc.value (p);
}
void WaveView::tick()
{
    if (! visibleIn (*this, cx.root)) return;
    if (auto t = cx.proc.table (osc); t != table || look != themeIndex()) { table = t; look = themeIndex(); backdrop = {}; shown = -1; }
    const float p = position() + (cx.proc.value (oscParam (osc, aOn)) > 0.5f ? 0.0f : 10.0f);
    if (std::abs (p - shown) > 0.0015f) { shown = p; repaint(); }
}
void WaveView::drawBackdrop (float scale)
{
    backdropScale = scale;
    backdrop = juce::Image (juce::Image::ARGB, juce::jmax (1, juce::roundToInt ((float) getWidth() * scale)), juce::jmax (1, juce::roundToInt ((float) getHeight() * scale)), true);
    juce::Graphics g (backdrop); g.addTransform (juce::AffineTransform::scale (scale));
    well (g, getLocalBounds().toFloat(), true);
    if (table == nullptr) return;
    const int lines = juce::jmin (18, table->numFrames());
    const float w = (float) getWidth(), h = (float) getHeight();
    for (int k = 0; k < lines; ++k) // far (last frame) to near (first frame)
    {
        const float z = lines > 1 ? 1.0f - (float) k / (float) (lines - 1) : 0.0f;
        const float inset = 10.0f + 26.0f * z, y = h * (0.52f - 0.36f * z), amp = h * (0.13f - 0.05f * z);
        const float* f = table->frame (2, juce::roundToInt (z * (float) (table->numFrames() - 1)));
        juce::Path p;
        for (int i = 0; i <= 160; ++i)
        {
            const juce::Point<float> q { juce::jmap ((float) i / 160.0f, inset, w - inset), y - amp * f[juce::jmin (i * Wavetable::frameSize / 160, Wavetable::frameSize - 1)] };
            i == 0 ? p.startNewSubPath (q) : p.lineTo (q);
        }
        auto fill = p; fill.lineTo (w - inset, y + amp * 1.4f); fill.lineTo (inset, y + amp * 1.4f); fill.closeSubPath();
        g.setColour (th().well); g.fillPath (fill);
        g.setColour (th().dim.interpolatedWith (accent(), 0.35f).withAlpha (0.75f - 0.45f * z)); g.strokePath (p, juce::PathStrokeType (1.0f));
    }
}
void WaveView::paint (juce::Graphics& g)
{
    const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (! backdrop.isValid() || std::abs (scale - backdropScale) > 0.01f) drawBackdrop (scale);
    const bool on = cx.proc.value (oscParam (osc, aOn)) > 0.5f;
    g.setOpacity (on ? 1.0f : 0.45f);
    g.drawImage (backdrop, getLocalBounds().toFloat());
    if (table != nullptr)
    {
        const float pos = position() * (float) (table->numFrames() - 1); const int f = juce::jlimit (0, table->numFrames() - 1, (int) pos);
        const float *a = table->frame (1, f), *b = table->frame (1, juce::jmin (f + 1, table->numFrames() - 1)), mix = pos - (float) f;
        const float w = (float) getWidth(), h = (float) getHeight(), y = h * 0.77f, amp = h * 0.17f;
        juce::Path p;
        for (int i = 0; i <= 256; ++i)
        {
            const int k = juce::jmin (i * 8, Wavetable::frameSize - 1);
            const juce::Point<float> q { juce::jmap ((float) i / 256.0f, 8.0f, w - 8.0f), y - amp * juce::jlimit (-1.1f, 1.1f, a[k] + mix * (b[k] - a[k])) };
            i == 0 ? p.startNewSubPath (q) : p.lineTo (q);
        }
        auto fill = p; fill.lineTo (w - 8, h - 5); fill.lineTo (8, h - 5); fill.closeSubPath();
        g.setColour (accent().withAlpha (on ? 0.30f : 0.1f)); g.fillPath (fill);
        g.setColour (accent().withAlpha (on ? 1.0f : 0.4f)); g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved));
        g.setFont (font (11.0f)); g.setColour (th().dim);
        g.drawText (juce::String (juce::roundToInt (pos) + 1) + " / " + juce::String (table->numFrames()), getLocalBounds().reduced (7, 4), juce::Justification::topRight, false);
    }
    if (over)
    {
        g.setColour (th().well.withAlpha (0.8f)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);
        g.setColour (th().foam); g.setFont (font (14.0f, true)); g.drawText ("Drop to load as a wavetable", getLocalBounds(), juce::Justification::centred, false);
    }
}
void WaveView::mouseDown (const juce::MouseEvent& e) { lastY = e.position.y; auto* h = cx.proc.param (oscParam (osc, aPos)); dragNorm = h->getValue(); h->beginChangeGesture(); }
void WaveView::mouseDrag (const juce::MouseEvent& e)
{
    dragNorm = juce::jlimit (0.0f, 1.0f, dragNorm + (lastY - e.position.y) / (e.mods.isShiftDown() ? 1500.0f : (float) getHeight())); lastY = e.position.y;
    cx.proc.param (oscParam (osc, aPos))->setValueNotifyingHost (dragNorm);
}
void WaveView::mouseUp (const juce::MouseEvent&) { cx.proc.param (oscParam (osc, aPos))->endChangeGesture(); }
bool WaveView::isInterestedInFileDrag (const juce::StringArray& f) { return f.size() == 1 && juce::File (f[0]).hasFileExtension ("wav;aif;aiff;flac;ogg"); }
void WaveView::filesDropped (const juce::StringArray& f, int, int) { over = false; cx.proc.loadUserTable (osc, juce::File (f[0])); repaint(); }

// ------------------------------------------------------------------ FilterView
FilterView::FilterView (Ctx& x) : Ticker (x) { setComponentID ("filterView"); setHelpText ("Filter response.  Drag sideways for cutoff, up and down for resonance."); }
FilterParams FilterView::params (bool live) const
{
    auto v = [&] (int p) { return live ? cx.proc.engine.liveValues[(size_t) p].load() : cx.proc.value (p); };
    return { (int) cx.proc.value (fType), v (fCutoff), v (fReso), v (fDrive), v (fMix) };
}
void FilterView::tick()
{
    if (! visibleIn (*this, cx.root)) return;
    const auto a = params (false), b = params (true);
    const bool voices = cx.proc.engine.activeVoices > 0;
    const std::array<float, 8> now { (float) a.type, a.cutoffHz, a.reso, a.mix, voices ? b.cutoffHz : 0, voices ? b.reso : 0, cx.proc.value (fOn), voices ? b.mix : 0 };
    if (now != shown) { shown = now; repaint(); }
}
juce::Path FilterView::curve (const FilterParams& p) const
{
    juce::Path path; const auto a = getLocalBounds().toFloat().reduced (1.0f, 5.0f);
    for (int i = 0; i <= 140; ++i)
    {
        const float n = (float) i / 140.0f, db = filterResponseDb (p, 48000.0, 20.0f * std::pow (1000.0f, n));
        const juce::Point<float> q { a.getX() + n * a.getWidth(), dbToY (std::isfinite (db) ? db : -60.0f, a) };
        i == 0 ? path.startNewSubPath (q) : path.lineTo (q);
    }
    return path;
}
void FilterView::paint (juce::Graphics& g)
{
    const auto& t = th(); auto r = getLocalBounds().toFloat(); well (g, r);
    const auto a = r.reduced (1.0f, 5.0f); const bool on = cx.proc.value (fOn) > 0.5f;
    g.setFont (font (10.5f));
    for (auto [f, name] : { std::pair { 100.0f, "100" }, { 1000.0f, "1k" }, { 10000.0f, "10k" } })
    {
        const float x = a.getX() + a.getWidth() * toNorm (fCutoff, f);
        g.setColour (t.line.withAlpha (0.45f)); g.drawVerticalLine ((int) x, a.getY(), a.getBottom());
        g.setColour (t.dim); g.drawText (name, juce::Rectangle<float> (x + 3, r.getBottom() - 15, 30, 12), juce::Justification::centredLeft, false);
    }
    g.setColour (t.line.withAlpha (0.45f)); g.drawHorizontalLine ((int) dbToY (0, a), a.getX(), a.getRight());
    bool routed = false;
    for (int p : { (int) fCutoff, (int) fReso, (int) fDrive, (int) fMix }) forRoutes (cx.proc.patch, p, [&] (int, ModSlot&) { routed = true; });
    const auto set = params (false); auto main = curve (set), fill = main;
    fill.lineTo (a.getRight(), a.getBottom()); fill.lineTo (a.getX(), a.getBottom()); fill.closeSubPath();
    g.setColour (t.glass.withAlpha (on ? 0.24f : 0.08f)); g.fillPath (fill);
    g.setColour (t.glass.withAlpha (on ? 1.0f : 0.4f)); g.strokePath (main, juce::PathStrokeType (2.0f));
    if (on && routed && cx.proc.engine.activeVoices > 0) { g.setColour (t.foam.withAlpha (0.7f)); g.strokePath (curve (params (true)), juce::PathStrokeType (1.2f)); }
    const auto c = juce::Point<float> (a.getX() + a.getWidth() * toNorm (fCutoff, set.cutoffHz), juce::jmap (set.reso, a.getBottom() - 14.0f, a.getY() + 10.0f));
    g.setColour (t.well); g.fillEllipse (juce::Rectangle<float> (12, 12).withCentre (c));
    g.setColour (on ? t.copper : t.dim); g.drawEllipse (juce::Rectangle<float> (12, 12).withCentre (c), 2.2f);
}
void FilterView::mouseDown (const juce::MouseEvent& e)
{
    for (int p : { (int) fCutoff, (int) fReso }) cx.proc.param (p)->beginChangeGesture();
    grab = e.position; mouseDrag (e);
}
void FilterView::mouseDrag (const juce::MouseEvent& e)
{
    const float k = e.mods.isShiftDown() ? 0.12f : 1.0f; const auto a = getLocalBounds().toFloat().reduced (1.0f, 5.0f);
    grab += (e.position - grab) * k;
    cx.proc.param (fCutoff)->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (grab.x - a.getX()) / a.getWidth()));
    cx.proc.param (fReso)->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, juce::jmap (grab.y, a.getBottom() - 14.0f, a.getY() + 10.0f, 0.0f, 1.0f)));
}
void FilterView::mouseUp (const juce::MouseEvent&) { for (int p : { (int) fCutoff, (int) fReso }) cx.proc.param (p)->endChangeGesture(); }
void FilterView::mouseDoubleClick (const juce::MouseEvent&) { cx.proc.setValue (fCutoff, paramDefs[fCutoff].def); cx.proc.setValue (fReso, paramDefs[fReso].def); }

// ------------------------------------------------------------------ EnvView
EnvView::EnvView (Ctx& x) : Ticker (x) { setComponentID ("envView"); setHelpText ("Envelope.  Drag the beads to set the times and the sustain level.  Drag a slope up or down to bend it."); }
void EnvView::setEnv (int e) { env = e; drag = hover = -1; fit(); repaint(); }
void EnvView::fit()
{
    const float total = v (e1Attack) + v (e1Hold) + v (e1Decay) + v (e1Release);
    window = 45.0f;
    for (float w : { 0.1f, 0.2f, 0.4f, 0.8f, 1.5f, 3.0f, 6.0f, 12.0f, 24.0f }) if (total <= w) { window = w; break; }
}
void EnvView::tick()
{
    if (! visibleIn (*this, cx.root)) return;
    std::array<float, 6> now; for (int i = 0; i < 6; ++i) now[(size_t) i] = v (e1Attack + i);
    const float m = cx.proc.engine.activeVoices > 0 ? cx.proc.engine.srcMeters[(size_t) (srcEnv1 + env)].load() : 0.0f;
    if (now == shown && std::abs (m - meter) < 0.003f) return;
    if (now != shown && drag < 0) { shown = now; fit(); }
    shown = now; meter = m; repaint();
}
std::array<juce::Point<float>, 5> EnvView::points() const
{
    const auto a = getLocalBounds().toFloat().reduced (12.0f, 12.0f); const float s = a.getWidth() * 0.84f / window, sus = a.getBottom() - a.getHeight() * v (e1Sustain);
    const float xa = a.getX() + v (e1Attack) * s, xh = xa + v (e1Hold) * s, xd = xh + v (e1Decay) * s, xr = xd + a.getWidth() * 0.16f + v (e1Release) * s;
    return { { { a.getX(), a.getBottom() }, { xa, a.getY() }, { xh, a.getY() }, { xd, sus }, { xr, a.getBottom() } } };
}
void EnvView::paint (juce::Graphics& g)
{
    const auto& t = th(); const auto r = getLocalBounds().toFloat(), a = r.reduced (12.0f, 12.0f); well (g, r);
    const auto col = srcColour (srcEnv1 + env); const float s = a.getWidth() * 0.84f / window;
    float step = window / 5.0f; { const float mag = std::pow (10.0f, std::floor (std::log10 (step))); step = step / mag < 1.5f ? mag : step / mag < 3.5f ? 2 * mag : 5 * mag; }
    g.setFont (font (10.5f));
    for (float x = step; x * s < a.getWidth(); x += step)
    {
        g.setColour (t.line.withAlpha (0.4f)); g.drawVerticalLine ((int) (a.getX() + x * s), a.getY(), a.getBottom());
        g.setColour (t.dim); g.drawText (x < 1 ? juce::String (juce::roundToInt (x * 1000)) + " ms" : juce::String (x, x < 10 && std::abs (x - std::round (x)) > 0.01f ? 1 : 0) + " s",
                                         juce::Rectangle<float> (a.getX() + x * s + 3, r.getBottom() - 14, 50, 12), juce::Justification::centredLeft, false);
    }
    const auto p = points(); juce::Path path; path.startNewSubPath (p[0]);
    auto bend = [&] (juce::Point<float> from2, juce::Point<float> to, float steep) // same slopes as Envelope::process
    {
        const float k = v (e1Curve) * steep;
        for (int i = 1; i <= 40; ++i)
        {
            const float x = (float) i / 40.0f, y = k < 0.05f ? x : (1.0f - std::exp (-k * x)) / (1.0f - std::exp (-k));
            path.lineTo (from2.x + x * (to.x - from2.x), from2.y + y * (to.y - from2.y));
        }
    };
    const juce::Point<float> hold { p[3].x + a.getWidth() * 0.16f, p[3].y };
    bend (p[0], p[1], 3.0f); path.lineTo (p[2]); bend (p[2], p[3], 6.5f); path.lineTo (hold); bend (hold, p[4], 6.5f);
    juce::Graphics::ScopedSaveState clip (g); g.reduceClipRegion (getLocalBounds().reduced (2));
    auto fill = path; fill.lineTo (p[4].x, a.getBottom()); fill.closeSubPath();
    g.setColour (col.withAlpha (0.2f)); g.fillPath (fill);
    g.setColour (col); g.strokePath (path, juce::PathStrokeType (hover == Curve ? 3.0f : 2.0f, juce::PathStrokeType::curved));
    if (meter > 0.001f)
    {
        const float y = a.getBottom() - meter * a.getHeight();
        g.setColour (t.foam.withAlpha (0.55f)); g.drawLine (a.getX(), y, a.getRight(), y, 1.0f); g.fillEllipse (juce::Rectangle<float> (6, 6).withCentre ({ a.getX(), y }));
    }
    for (int i = 1; i < 5; ++i)
    {
        const bool h = hover == i - 1 || drag == i - 1; const auto b = juce::Rectangle<float> (h ? 12.0f : 9.0f, h ? 12.0f : 9.0f).withCentre (p[(size_t) i]);
        g.setColour (t.well); g.fillEllipse (b); g.setColour (h ? t.foam : col); g.drawEllipse (b, 2.0f);
    }
}
int EnvView::hit (juce::Point<float> q) const
{
    const auto p = points(); int best = -1; float d = 13.0f;
    for (int i = 4; i >= 1; --i) if (const float x = q.getDistanceFrom (p[(size_t) i]); x < d) { d = x; best = i - 1; }
    if (best >= 0) return best;
    const bool slope = (q.x < p[1].x) || (q.x > p[2].x && q.x < p[3].x) || (q.x > p[3].x + (float) getWidth() * 0.15f && q.x < p[4].x);
    return slope ? (int) Curve : -1;
}
void EnvView::mouseMove (const juce::MouseEvent& e) { if (const int h = hit (e.position); h != hover) { hover = h; repaint(); } }
void EnvView::change (int e1, float value) { const int p = envParam (env, e1); cx.proc.param (p)->setValueNotifyingHost (toNorm (p, value)); }
void EnvView::mouseDown (const juce::MouseEvent& e)
{
    drag = hit (e.position); from = e.position;
    for (int i = 0; i < 6; ++i) { start[(size_t) i] = v (e1Attack + i); if (drag >= 0) cx.proc.param (envParam (env, e1Attack + i))->beginChangeGesture(); }
}
void EnvView::mouseDrag (const juce::MouseEvent& e)
{
    if (drag < 0) return;
    const auto a = getLocalBounds().toFloat().reduced (12.0f, 12.0f); const float k = e.mods.isShiftDown() ? 0.1f : 1.0f;
    const float dt = (e.position.x - from.x) * k * window / (a.getWidth() * 0.84f), dy = (from.y - e.position.y) * k / a.getHeight();
    if (drag == Attack)       change (e1Attack, start[0] + dt);
    else if (drag == Hold)    change (e1Hold, start[1] + dt);
    else if (drag == Decay)   { change (e1Decay, start[2] + dt); change (e1Sustain, start[3] + dy); }
    else if (drag == Release) change (e1Release, start[4] + dt);
    else                      change (e1Curve, start[5] + (from.x < points()[1].x ? dy : -dy));
}
void EnvView::mouseUp (const juce::MouseEvent&)
{
    if (drag >= 0) for (int i = 0; i < 6; ++i) cx.proc.param (envParam (env, e1Attack + i))->endChangeGesture();
    drag = -1; fit(); repaint();
}

// ------------------------------------------------------------------ LfoView
LfoView::LfoView (Ctx& x) : Ticker (x)
{
    setComponentID ("lfoView");
    setHelpText ("LFO curve.  Drag beads, double-click to add or remove one, drag a line up or down to bend it.  Hold Alt to ignore the grid.");
}
void LfoView::setLfo (int l) { lfo = l; hover = drag = bend = -1; repaint(); }
juce::StringArray LfoView::shapeNames() { return { "Triangle", "Rise", "Fall", "Square", "Sine", "Swell and drop", "Four steps", "Eight pulses", "Scattered steps", "Flat" }; }
std::vector<LfoPoint> LfoView::shape (int s)
{
    std::vector<LfoPoint> p;
    auto steps = [&] (std::initializer_list<float> ys) { const float n = (float) ys.size(); float i = 0; for (float y : ys) { p.push_back ({ i / n, y, 0 }); p.push_back ({ (i + 1) / n, y, 0 }); ++i; } };
    switch (s)
    {
        case 0: return { { 0, 0, 0 }, { 0.5f, 1, 0 }, { 1, 0, 0 } };
        case 1: return { { 0, 0, 0 }, { 1, 1, 0 } };
        case 2: return { { 0, 1, 0 }, { 1, 0, 0 } };
        case 3: return { { 0, 1, 0 }, { 0.5f, 1, 0 }, { 0.5f, 0, 0 }, { 1, 0, 0 } };
        case 4: for (int i = 0; i <= 16; ++i) p.push_back ({ (float) i / 16.0f, 0.5f - 0.5f * std::cos ((float) i / 8.0f * juce::MathConstants<float>::pi), 0 }); return p;
        case 5: return { { 0, 0, 0.45f }, { 0.75f, 1, -0.4f }, { 1, 0, 0 } };
        case 6: steps ({ 0.25f, 1.0f, 0.5f, 0.75f }); return p;
        case 7: for (int i = 0; i < 8; ++i) { p.push_back ({ (float) i / 8.0f, 1, -0.3f }); p.push_back ({ ((float) i + 0.98f) / 8.0f, 0, 0 }); } p.push_back ({ 1, 0, 0 }); return p;
        case 8: steps ({ 0.62f, 0.1f, 0.88f, 0.35f, 1.0f, 0.22f, 0.7f, 0.48f }); return p;
        default: return { { 0, 0.5f, 0 }, { 1, 0.5f, 0 } };
    }
}
void LfoView::setShape (int s) { curve().setPoints (shape (s)); repaint(); }
void LfoView::tick()
{
    if (! visibleIn (*this, cx.root)) return;
    juce::uint32 h = 7; for (auto& p : curve().points()) for (float x : { p.x, p.y, p.curve }) h = h * 31 + (juce::uint32) juce::roundToInt (x * 10000 + 20000);
    const float ph = cx.proc.engine.activeVoices > 0 ? cx.proc.engine.lfoPhases[(size_t) lfo].load() : -1.0f;
    if (h == hash && std::abs (ph - playhead) < 0.001f) return;
    hash = h; playhead = ph; repaint();
}
juce::Point<float> LfoView::toScreen (LfoPoint p) const { const auto a = area(); return { a.getX() + p.x * a.getWidth(), a.getBottom() - p.y * a.getHeight() }; }
LfoPoint LfoView::fromScreen (juce::Point<float> q, bool snap) const
{
    const auto a = area(); LfoPoint p { juce::jlimit (0.0f, 1.0f, (q.x - a.getX()) / a.getWidth()), juce::jlimit (0.0f, 1.0f, (a.getBottom() - q.y) / a.getHeight()), 0 };
    if (snap && grid > 0) { p.x = std::round (p.x * (float) grid) / (float) grid; p.y = std::round (p.y * 8.0f) / 8.0f; }
    return p;
}
void LfoView::paint (juce::Graphics& g)
{
    const auto& t = th(); const auto r = getLocalBounds().toFloat(), a = area(); well (g, r); const auto col = srcColour (srcLfo1 + lfo);
    const int cols = grid > 0 ? grid : 4;
    for (int i = 0; i <= cols; ++i) { g.setColour (t.line.withAlpha (i % juce::jmax (1, cols / 4) == 0 ? 0.6f : 0.28f)); g.drawVerticalLine ((int) (a.getX() + a.getWidth() * (float) i / (float) cols), a.getY(), a.getBottom()); }
    for (int i = 0; i <= 4; ++i) { g.setColour (t.line.withAlpha (i % 2 == 0 ? 0.6f : 0.28f)); g.drawHorizontalLine ((int) (a.getY() + a.getHeight() * (float) i / 4.0f), a.getX(), a.getRight()); }
    const auto& pts = curve().points(); juce::Path p; p.startNewSubPath (toScreen (pts.front()));
    for (size_t i = 0; i + 1 < pts.size(); ++i)
    {
        if (pts[i].curve != 0 && pts[i + 1].x > pts[i].x)
            for (int k = 1; k < 32; ++k) { const float f = (float) k / 32.0f; p.lineTo (toScreen ({ pts[i].x + f * (pts[i + 1].x - pts[i].x), pts[i].y + (pts[i + 1].y - pts[i].y) * std::pow (f, std::pow (2.0f, pts[i].curve * 4.0f)), 0 })); }
        p.lineTo (toScreen (pts[i + 1]));
    }
    auto fill = p; fill.lineTo (a.getBottomRight()); fill.lineTo (a.getBottomLeft()); fill.closeSubPath();
    g.setColour (col.withAlpha (0.18f)); g.fillPath (fill);
    g.setColour (col); g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved));
    if (playhead >= 0)
    {
        const float off = cx.proc.value (lfoParam (lfo, l1Phase)); float x = playhead + off; if ((int) cx.proc.value (lfoParam (lfo, l1Mode)) != 2) x -= std::floor (x);
        const auto q = toScreen ({ juce::jlimit (0.0f, 1.0f, x), curve().evaluate (juce::jlimit (0.0f, 1.0f, x)), 0 });
        g.setColour (t.foam.withAlpha (0.35f)); g.drawLine (q.x, a.getY(), q.x, a.getBottom(), 1.0f);
        g.setColour (t.foam); g.fillEllipse (juce::Rectangle<float> (8, 8).withCentre (q));
    }
    for (int i = 0; i < (int) pts.size(); ++i)
    {
        const bool h = i == hover || i == drag; const float d = h ? 12.0f : pts.size() > 24 ? 6.0f : 8.5f; const auto b = juce::Rectangle<float> (d, d).withCentre (toScreen (pts[(size_t) i]));
        g.setColour (t.well); g.fillEllipse (b); g.setColour (h ? t.foam : col); g.drawEllipse (b, 1.8f);
    }
}
int LfoView::hit (juce::Point<float> q) const
{
    int best = -1; float d = 10.0f; const auto& p = curve().points();
    for (int i = 0; i < (int) p.size(); ++i) if (const float x = q.getDistanceFrom (toScreen (p[(size_t) i])); x < d) { d = x; best = i; }
    return best;
}
void LfoView::mouseMove (const juce::MouseEvent& e) { if (const int h = hit (e.position); h != hover) { hover = h; repaint(); } }
void LfoView::mouseDown (const juce::MouseEvent& e)
{
    drag = hit (e.position); bend = -1;
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu m; const int target = drag; const int n = (int) curve().points().size(); drag = -1;
        if (target > 0 && target < n - 1) { m.addItem (100, "Remove this point"); m.addSeparator(); }
        m.addSectionHeader ("Shapes"); int i = 1; for (auto& s : shapeNames()) m.addItem (i++, s);
        m.addSeparator(); m.addItem (101, "Flip upside down"); m.addItem (102, "Reverse in time");
        m.showMenuAsync (juce::PopupMenu::Options().withMousePosition().withTargetComponent (this).withTargetScreenArea ({ e.getScreenX(), e.getScreenY(), 1, 1 }),
            [safe = juce::Component::SafePointer<LfoView> (this), target] (int r)
        {
            if (safe == nullptr || r == 0) return;
            auto pts = safe->curve().points();
            if (r < 100) { safe->setShape (r - 1); return; }
            if (r == 100 && target < (int) pts.size()) pts.erase (pts.begin() + target);
            if (r == 101) for (auto& p : pts) p.y = 1.0f - p.y;
            if (r == 102)
            {
                std::vector<LfoPoint> q;
                for (size_t k = pts.size(); k-- > 0;) q.push_back ({ 1.0f - pts[k].x, pts[k].y, k > 0 ? -pts[k - 1].curve : 0.0f });
                pts = q;
            }
            safe->curve().setPoints (std::move (pts)); safe->repaint();
        });
        return;
    }
    if (drag < 0)
    {
        const float x = fromScreen (e.position, false).x; const auto& p = curve().points();
        for (int i = 0; i + 1 < (int) p.size(); ++i) if (x >= p[(size_t) i].x && x < p[(size_t) i + 1].x) bend = i;
        if (bend >= 0) bendStart = p[(size_t) bend].curve;
    }
    repaint();
}
void LfoView::mouseDrag (const juce::MouseEvent& e)
{
    auto pts = curve().points();
    if (drag >= 0 && drag < (int) pts.size())
    {
        auto q = fromScreen (e.position, ! e.mods.isAltDown()); const auto i = (size_t) drag; q.curve = pts[i].curve;
        if (i == 0) q.x = 0; else if (i == pts.size() - 1) q.x = 1; else q.x = juce::jlimit (pts[i - 1].x, pts[i + 1].x, q.x);
        pts[i] = q; curve().setPoints (std::move (pts));
    }
    else if (bend >= 0 && bend + 1 < (int) pts.size())
    {
        const auto i = (size_t) bend; const float up = (float) -e.getDistanceFromDragStartY() / 90.0f, dir = pts[i + 1].y >= pts[i].y ? -1.0f : 1.0f;
        pts[i].curve = juce::jlimit (-1.0f, 1.0f, bendStart + up * dir); curve().setPoints (std::move (pts));
    }
    repaint();
}
void LfoView::mouseDoubleClick (const juce::MouseEvent& e)
{
    auto pts = curve().points(); const int h = hit (e.position); drag = bend = -1;
    if (h > 0 && h < (int) pts.size() - 1) pts.erase (pts.begin() + h);
    else if (h < 0 && pts.size() < 64)
    {
        const auto q = fromScreen (e.position, ! e.mods.isAltDown()); size_t at = 1;
        while (at < pts.size() - 1 && pts[at].x <= q.x) ++at;
        pts.insert (pts.begin() + (long) at, q);
    }
    curve().setPoints (std::move (pts)); hover = -1; repaint();
}

// ------------------------------------------------------------------ Meter
void Meter::tick()
{
    const float a = cx.proc.engine.peakL, b = cx.proc.engine.peakR;
    if (a > 1.0f || b > 1.0f) hot = 60; else if (hot > 0 && --hot == 0) repaint();
    if (std::abs (a - l) + std::abs (b - r) > 0.002f) { l = a; r = b; repaint(); }
}
void Meter::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat(); int k = 0;
    for (float v : { l, r })
    {
        const auto bar = b.withHeight (b.getHeight() * 0.5f - 1.5f).translated (0, (float) k++ * (b.getHeight() * 0.5f + 1.5f));
        g.setColour (th().well); g.fillRoundedRectangle (bar, 2.0f);
        const float n = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (v, -60.0f) + 60.0f) / 63.0f);
        g.setColour (hot > 0 ? th().warn : v > 0.7f ? th().straw : th().glass); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * n), 2.0f);
    }
}
}
