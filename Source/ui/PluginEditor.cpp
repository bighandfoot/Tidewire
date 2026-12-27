#include "PluginEditor.h"
using namespace tw;
namespace ui
{
void WireLayer::paint (juce::Graphics& g)
{
    if (cx.wireSrc == srcNone) return;
    const auto col = srcColour (cx.wireSrc); const float sag = 30.0f + 0.22f * from.getDistanceFrom (to); juce::Path p; p.startNewSubPath (from); p.cubicTo (from.translated (10, sag), to.translated (-10, sag), to);
    g.setColour (th().back.withAlpha (0.6f)); g.strokePath (p, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (col); g.strokePath (p, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.fillEllipse (juce::Rectangle<float> (12, 12).withCentre (to)); g.setColour (th().well); g.fillEllipse (juce::Rectangle<float> (5, 5).withCentre (to));
}

// The processor has no way in for wheel messages yet; this uses postMidi (const juce::MidiMessage&) as soon as it exists.
template <typename Proc> static void postMidi (Proc& p, const juce::MidiMessage& m) { if constexpr (requires { p.postMidi (m); }) p.postMidi (m); }
Wheel::Wheel (Ctx& x, bool b) : Ticker (x), bend (b), value (b ? 0.5f : 0.0f) { setHelpText (b ? "Pitch bend.  Springs back when you let go." : "Mod wheel.  Drag its wire from the list on the left to use it."); }
void Wheel::send (float v)
{
    value = juce::jlimit (0.0f, 1.0f, v); repaint();
    postMidi (cx.proc, bend ? juce::MidiMessage::pitchWheel (1, juce::jlimit (0, 16383, juce::roundToInt (value * 16384.0f))) : juce::MidiMessage::controllerEvent (1, 1, juce::roundToInt (value * 127.0f)));
}
void Wheel::tick() { if (! bend && ! held) if (const float v = cx.proc.engine.srcMeters[srcModWheel]; std::abs (v - value) > 0.005f) { value = v; repaint(); } }
void Wheel::mouseDrag (const juce::MouseEvent& e) { held = true; send (1.0f - (e.position.y - 8) / ((float) getHeight() - 16)); }
void Wheel::mouseUp (const juce::MouseEvent&) { held = false; if (bend) send (0.5f); }
void Wheel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1); well (g, r); g.setColour (th().line); g.drawRoundedRectangle (r, 6, 1); const float y = r.getBottom() - 8 - value * (r.getHeight() - 16), z = bend ? r.getCentreY() : r.getBottom() - 3;
    g.setColour (th().copper.withAlpha (0.3f)); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (r.getX() + 4, juce::jmin (y, z), r.getRight() - 4, juce::jmax (y, z))); g.setColour (th().copper); g.fillRoundedRectangle (r.getX() + 3, y - 3, r.getWidth() - 6, 6, 3);
}

Root::Root (TidewireProcessor& p, TidewireEditor& ed)
    : cx (p), presets (cx), tables (cx), tablePage (cx), editor (ed),
      prev ({}, [this] { presets.step (-1); }, "Previous preset.", Push::Icon::Left), next ({}, [this] { presets.step (1); }, "Next preset.", Push::Icon::Right),
      name ({}, [this] { if (presets.isVisible()) presets.setVisible (false); else { looks.setVisible (false); presets.open(); } }, "Current preset.  Click to browse, search and save."), options ("Options", [this] { menu(); }, "Window size and a fresh start."), themeButton ("Themes", [this] { if (looks.isVisible()) looks.setVisible (false); else { showPage (page); looks.show (editor.moving()); } }, "Colours and backgrounds."),
      support ("Support", [] { juce::URL (tidewireSupportUrl).launchInDefaultBrowser(); }, "Tidewire is free.  If it helps your music, you can support its development (opens your web browser).", Push::Icon::Heart),
      meter (cx), master (cx, gMaster, "Master"), mono (cx, gMono, "Mono", "Plays one note at a time."), legato (cx, gLegato, "Legato", "In mono, overlapping notes slide without restarting the envelopes."),
      sound (cx), effects (cx), routing (cx), curves (cx), bend (cx, true), mod (cx, false), keys (p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard), wire (cx)
{
    cx.root = this; const char* names[] = { "Sound", "Effects", "Routing", "Wavetable" };
    const char* help[] = { "Oscillators, filter, sub and noise.", "All nine effects, in the order they run.", "Every modulation in one list.", "Draw and edit wavetables." };
    for (int i = 0; i < NumPages; ++i) { tabs[(size_t) i] = std::make_unique<Push> (names[i], [this, i] { showPage (i); }, help[i]); addAndMakeVisible (*tabs[(size_t) i]); }
    for (int s = 1; s < NumModSrcs; ++s) { plugs.push_back (std::make_unique<Plug> (cx, s)); addAndMakeVisible (*plugs.back()); }
    static juce::Colour (*const macroColour)() = [] { return srcColour (srcMacro2); };
    for (int m = 0; m < numMacros; ++m) { macros.push_back (std::make_unique<Dial> (cx, macro1 + m, "", macroColour)); addAndMakeVisible (*macros.back()); }
    for (auto& [q, n] : { std::pair<int, const char*> { gVoices, "Voices" }, { gGlide, "Glide" }, { gBend, "Bend" }, { gVelo, "Velocity" } }) { voice.push_back (std::make_unique<Dial> (cx, q, n)); addAndMakeVisible (*voice.back()); }
    for (juce::Component* k : { (juce::Component*) &prev, (juce::Component*) &next, (juce::Component*) &name, (juce::Component*) &options, (juce::Component*) &themeButton, (juce::Component*) &support, (juce::Component*) &meter, (juce::Component*) &master, (juce::Component*) &mono, (juce::Component*) &legato,
                                (juce::Component*) &sound, (juce::Component*) &effects, (juce::Component*) &routing, (juce::Component*) &curves, (juce::Component*) &bend, (juce::Component*) &mod, (juce::Component*) &keys }) addAndMakeVisible (k);
    addChildComponent (tablePage); addChildComponent (tables); addChildComponent (presets); addChildComponent (looks); looks.pick = [this] (int i) { editor.setTheme (i); }; looks.setMotion = [this] (bool b) { editor.setMotion (b); looks.showMotion (b); }; addAndMakeVisible (wire);
    const bool standalone = p.wrapperType == juce::AudioProcessor::wrapperType_Standalone; // in a host, typing must keep reaching the host
    // On its own there is no host to play the notes, so the same layout as FL Studio's typing keyboard is built in: Z = C4, Q = C5.
    keys.clearKeyMappings(); keys.setKeyPressBaseOctave (4); int step = 0; for (char k : { 'z','s','x','d','c','v','g','b','h','n','j','m' }) keys.setKeyPressForNote (juce::KeyPress (k), step++);
    for (char k : { 'q','2','w','3','e','r','5','t','6','y','7','u','i','9','o','0','p' }) keys.setKeyPressForNote (juce::KeyPress (k), step++);
    keys.setOctaveForMiddleC (5); // FL Studio's names: middle C is C5
    keys.setWantsKeyboardFocus (standalone); keys.setAvailableRange (24, 108); keys.setLowestVisibleKey (36); keys.setScrollButtonsVisible (false); keys.setHelpText ("Click to play.  Clicking lower on a key plays it harder.");
    cx.editSource = [this] (int s) { curves.show (s); if (page == Tables) showPage (Sound); }; cx.browseTables = [this] (int o) { tables.open (o); }; cx.editTable = [this] (int o) { showPage (Tables); tablePage.setOsc (o); };
    cx.wireBegin = [this] (int s, juce::Point<float> at) { cx.wireSrc = s; cx.wireTarget = nullptr; wire.from = wire.to = at; wire.toFront (false); wire.repaint(); };
    cx.wireMove = [this] (juce::Point<float> at)
    {
        wire.to = at; cx.wireTarget = dialAt (at); for (int i = 0; i < NumPages; ++i) if (i != page && i != Tables && tabs[(size_t) i]->getBounds().toFloat().contains (at)) showPage (i); // hold the wire over a tab to reach another page
        wire.repaint();
    };
    cx.wireEnd = [this] (juce::Point<float> at, bool ok)
    {
        if (auto* d = dialAt (at); ok && d != nullptr)
        {
            bool exists = false; forRoutes (cx.proc.patch, d->param, [&] (int, ModSlot& m) { exists = exists || m.src == cx.wireSrc; });
            if (! exists) cx.proc.patch.connect (cx.wireSrc, d->param, 0.3f, centred (d->param));
        }
        cx.wireSrc = srcNone; cx.wireTarget = nullptr; wire.repaint();
    };
    restyle(); showPage (Sound);
}
Root::~Root() = default;
void Root::pianoKeys()
{
    if (! keys.getWantsKeyboardFocus() || keys.hasKeyboardFocus (true) || HostKeys::typing() || juce::Component::getCurrentlyModalComponent() != nullptr) return;
    if (auto* p = getPeer(); p != nullptr && p->isFocused()) keys.grabKeyboardFocus();
}
Dial* Root::dialAt (juce::Point<float> at)
{ for (auto* k = getComponentAt (at.toInt()); k != nullptr && k != this; k = k->getParentComponent()) if (auto* d = dynamic_cast<Dial*> (k)) return d->canModulate() ? d : nullptr; return nullptr; }
void Root::showPage (int p)
{
    page = p; sound.setVisible (p == Sound); effects.setVisible (p == Effects); routing.setVisible (p == Routing); tablePage.setVisible (p == Tables); curves.setVisible (p != Tables);
    presets.setVisible (false); tables.setVisible (false); looks.setVisible (false); for (int i = 0; i < NumPages; ++i) tabs[(size_t) i]->setOn (i == p); frame();
}
void Root::restyle()
{
    const auto& t = th(); using K = juce::MidiKeyboardComponent; keys.setColour (K::whiteNoteColourId, t.ivory); keys.setColour (K::blackNoteColourId, t.ebony); keys.setColour (K::keySeparatorLineColourId, t.ivory.interpolatedWith (t.ebony, 0.45f)); keys.setColour (K::mouseOverKeyOverlayColourId, t.copper.withAlpha (0.35f)); keys.setColour (K::keyDownOverlayColourId, t.copper);
    keys.setColour (K::textLabelColourId, t.ivory.interpolatedWith (t.ebony, 0.75f)); keys.setColour (K::shadowColourId, juce::Colours::transparentBlack); sendLookAndFeelChange(); repaint();
}
void Root::frame()
{
    animate(); for (size_t i = 0; i < cx.tickers.size(); ++i) cx.tickers[i]->tick();
    auto title = cx.proc.presetName; if (title != presetShown) { presetShown = title; name.setText (title); }
    if (const int v = cx.proc.engine.activeVoices; v != voicesShown) { voicesShown = v; repaint (1068, 22, 76, 18); }
    juce::String h; if (isShowing()) for (auto* k = getComponentAt (getMouseXYRelative()); k != nullptr && k != this && h.isEmpty(); k = k->getParentComponent()) h = k->getHelpText();
    if (cx.wireSrc != srcNone) h = cx.wireTarget != nullptr ? juce::String (modSrcNames[cx.wireSrc]) + " to " + paramDefs[cx.wireTarget->param].name : juce::String ("Drop the wire on a control.  Hold it over Sound, Effects or Routing to change page.");
    if (h.isEmpty()) h = "Drag a wire from the list on the left onto any control to modulate it.";
    if (h != hint) { hint = h; repaint (0, 778, getWidth(), 22); }
}
void Root::menu()
{
    juce::PopupMenu m, s; const int now = juce::roundToInt (100.0f * (float) editor.getWidth() / (float) TidewireEditor::baseW); for (int z : { 75, 100, 125, 150, 175, 200 }) s.addItem (z, juce::String (z) + " %", true, z == now);
    m.addSubMenu ("Window size", s); m.addSeparator(); m.addItem (3, "Start from an empty sound"); m.addSeparator();
    juce::PopupMenu a; a.addItem (90, "Tidewire " + juce::String (TW_VERSION), false); a.addItem (91, "Copyright (C) 2026 bighandfoot", false); a.addItem (92, "Free software under the GNU AGPLv3, without any warranty.", false); a.addItem (93, "You may share and change it under that licence.", false); a.addItem (4, "Source code and licence (opens your browser)"); m.addSubMenu ("About", a);
    m.addItem (5, juce::String::fromUTF8 ("\xe2\x99\xa5 Support Tidewire"));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (options), [safe = juce::Component::SafePointer<Root> (this)] (int r)
    { if (safe == nullptr || r == 0) return; if (r == 3) safe->cx.proc.loadPreset (0); else if (r == 4) juce::URL ("https://github.com/bighandfoot/Tidewire").launchInDefaultBrowser(); else if (r == 5) juce::URL (tidewireSupportUrl).launchInDefaultBrowser(); else safe->editor.setScale ((float) r / 100.0f); });
}
// The background moves 20 times a second while there is sound and 12 in silence, and less often where drawing the window takes long.
void Root::animate()
{
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001, step = juce::jlimit (0.0, 0.1, now - lastFrame); lastFrame = now;
    if (theme().scene == sceneNone || ! editor.moving()) { level = 0; return; }
    const float loud = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (juce::jmax ((float) cx.proc.engine.peakL, (float) cx.proc.engine.peakR), -60.0f) + 30.0f) / 30.0f);
    level += (loud - level) * (loud > level ? 0.35f : 0.05f); seconds += step;
    if (--framesLeft <= 0) { framesLeft = juce::jmax (level > 0.02f ? 3 : 5, paintMs < 12 ? 3 : paintMs < 25 ? 6 : 12); repaint(); }
}
void Root::paintOverChildren (juce::Graphics& g)
{ if (g.getClipBounds().getWidth() > getWidth() * 9 / 10 && g.getClipBounds().getHeight() > getHeight() * 9 / 10) paintMs += 0.1f * ((float) (juce::Time::getMillisecondCounterHiRes() - paintStart) - paintMs); }
void Root::paint (juce::Graphics& g)
{
    paintStart = juce::Time::getMillisecondCounterHiRes(); backdrop.paint (g, theme().scene, seconds, level);
    if (theme().scene != sceneNone) { g.setColour (th().back.withAlpha (sceneDim)); g.fillRect (getLocalBounds()); g.setColour (th().back.withAlpha (0.42f)); g.fillRect (0, 0, getWidth(), 48); g.fillRect (0, 779, getWidth(), 21); } // the lettering up here and down there stays readable
    const auto& t = th(); g.setColour (t.text); g.setFont (font (20.0f, true)); g.drawText ("Tidewire", 14, 8, 110, 30, juce::Justification::centredLeft, false);
    juce::Path w; w.startNewSubPath (15, 38); for (int i = 1; i <= 80; ++i) w.lineTo (15 + (float) i, 38 + 2.2f * std::sin ((float) i * 0.24f)); g.setColour (t.copper); g.strokePath (w, juce::PathStrokeType (1.6f));
    g.setFont (font (12.0f)); g.setColour (t.dim); g.drawText (juce::String (juce::jmax (0, voicesShown)) + (voicesShown == 1 ? " voice" : " voices"), 1068, 22, 76, 18, juce::Justification::centredLeft, false);
    panel (g, { 8, 54, 148, 622 }); panel (g, { 8, 684, 1224, 92 }); g.setColour (t.dim); g.setFont (font (12.0f)); g.drawText (hint, 14, 779, 1190, 18, juce::Justification::centredLeft, true);
}
void Root::resized()
{
    int x = 142; for (auto& b : tabs) { b->setBounds (x, 11, 84, 26); x += 88; }
    prev.setBounds (506, 11, 26, 26); name.setBounds (536, 11, 258, 26); next.setBounds (798, 11, 26, 26); options.setBounds (836, 11, 68, 26); themeButton.setBounds (908, 11, 68, 26); support.setBounds (980, 11, 78, 26); meter.setBounds (1068, 10, 100, 11); master.setBounds (1176, 0, 56, 52);
    int y = 62; for (int s = 1; s < srcMacro1; ++s) { plugs[(size_t) s - 1]->setBounds (16, y, 132, 25); y += 28; if (s == srcEnv3 || s == srcLfo4) y += 7; } y += 10;
    for (int m = 0; m < numMacros; ++m) { const int cx0 = 16 + (m % 2) * 67, cy = y + (m / 2) * 114; macros[(size_t) m]->setBounds (cx0, cy, 65, 82); plugs[(size_t) (srcMacro1 - 1 + m)]->setBounds (cx0, cy + 82, 65, 24); }
    for (juce::Component* k : { (juce::Component*) &sound, (juce::Component*) &effects, (juce::Component*) &routing }) k->setBounds (164, 54, 1068, 388); curves.setBounds (164, 450, 1068, 226); tablePage.setBounds (164, 54, 1068, 622); tables.setBounds (164, 54, 1068, 388); presets.setBounds (164, 54, 1068, 622); looks.setBounds (164, 54, 1068, 622);
    bend.setBounds (18, 692, 24, 76); mod.setBounds (48, 692, 24, 76); keys.setBounds (82, 692, 800, 76); keys.setKeyWidth (800.0f / 50.0f);
    int vx = 892; for (auto& d : voice) { d->setBounds (vx, 692, 62, 78); vx += 62; } mono.setBounds (1148, 702, 78, 22); legato.setBounds (1148, 734, 78, 22); wire.setBounds (getLocalBounds());
}
}

TidewireEditor::TidewireEditor (TidewireProcessor& p) : AudioProcessorEditor (p)
{
    addMouseListener (this, true);
    if (const int saved = ui::findTheme (settings().getValue ("theme")); saved >= 0) ui::setTheme (saved); else if (! settings().getBoolValue ("night", true)) ui::setTheme (1); // "night" is from before there were themes
    motion = settings().getBoolValue ("motion", true); themeShown = ui::themeIndex(); look.refresh(); setLookAndFeel (&look);
    content = std::make_unique<ui::Root> (p, *this); addAndMakeVisible (*content); content->setBounds (0, 0, baseW, baseH);
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) baseW / baseH); setResizeLimits (baseW * 3 / 4, baseH * 3 / 4, baseW * 2, baseH * 2);
    setScale (juce::jlimit (0.75f, 2.0f, (float) settings().getDoubleValue ("scale", 1.0))); pendingSave = 0; updateTimer();
}
TidewireEditor::~TidewireEditor() { stopTimer(); if (pendingSave > 0 && remember) { settings().setValue ("scale", (double) getWidth() / baseW); settings().saveIfNeeded(); } content = nullptr; setLookAndFeel (nullptr); }
juce::PropertiesFile& TidewireEditor::settings()
{
    if (props == nullptr) { juce::PropertiesFile::Options o; o.applicationName = "Tidewire"; o.filenameSuffix = "settings"; o.folderName = "Tidewire"; o.osxLibrarySubFolder = "Application Support"; props = std::make_unique<juce::PropertiesFile> (o); }
    return *props;
}
void TidewireEditor::resized() { if (content != nullptr) { content->setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW)); pendingSave = 60; } }
void TidewireEditor::setTheme (int i) { ui::setTheme (i); applyTheme(); if (remember) { settings().setValue ("theme", ui::theme().id); settings().saveIfNeeded(); } }
void TidewireEditor::setMotion (bool b) { motion = b; repaint(); if (remember) { settings().setValue ("motion", b); settings().saveIfNeeded(); } }
void TidewireEditor::applyTheme() { themeShown = ui::themeIndex(); look.refresh(); content->restyle(); repaint(); }
void TidewireEditor::updateTimer() { if (isShowing()) startTimerHz (60); else stopTimer(); }
void TidewireEditor::frame() { content->frame(); }
void TidewireEditor::timerCallback()
{
    if (! isShowing()) { startTimerHz (4); return; } // minimised: just look out for coming back
    if (getTimerInterval() > 100) startTimerHz (60);
    if (themeShown != ui::themeIndex()) applyTheme(); /* picked in another Tidewire window */ hostKeys.tick (*this); content->pianoKeys(); frame(); if (pendingSave > 0 && --pendingSave == 0 && remember) { settings().setValue ("scale", (double) getWidth() / baseW); settings().saveIfNeeded(); }
}
