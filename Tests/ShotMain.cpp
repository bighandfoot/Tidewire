// TidewireShot <out.png> [presetIndex] [scale]     plays a chord, checks the saved state reloads, renders the editor
// TidewireShot --pages <folder> [preset] [scale]   renders every page and browser, night colours, plus the sound page by day
// TidewireShot --drive                             works the editor with simulated mouse input and checks the patch
// TidewireShot --keys                              checks that the keyboard goes back to the host unless text is typed
// TidewireShot --memory                            checks that opening and closing the editor leaves nothing behind
#include <cstdio>
#include <cstring>
#include <windows.h>
#include "PluginProcessor.h"
#include "ui/PluginEditor.h"
#include "ui/HostKeys.h"
#include "OwnDesktop.h"

static int failures = 0;
static void check (bool ok, const char* what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what); if (! ok) ++failures; }
static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }

static void play (TidewireProcessor& p, int blocks, float* peak = nullptr)
{
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
    for (int n : { 48, 60, 67 }) m.addEvent (juce::MidiMessage::noteOn (1, n, 0.8f), 0);
    for (int i = 0; i < blocks; ++i) { b.clear(); p.processBlock (b, m); if (peak != nullptr) *peak = std::max (*peak, b.getMagnitude (0, 512)); }
}
static void save (juce::Component& c, const juce::File& f, float scale = 1.0f)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, scale);
    f.getParentDirectory().createDirectory(); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
}
static juce::Component* find (juce::Component& c, const juce::String& id)
{
    if (c.getComponentID() == id) return &c;
    for (auto* k : c.getChildren()) if (k->isVisible()) if (auto* r = find (*k, id)) return r;
    return nullptr;
}
struct Mouse // sends one gesture to one component, positions in its own coordinates
{
    juce::Component& c; juce::Point<float> down; int clicks = 1;
    juce::MouseEvent event (juce::Point<float> at, bool moved, juce::ModifierKeys k = juce::ModifierKeys::leftButtonModifier) const
    {
        const auto now = juce::Time::getCurrentTime();
        return { juce::Desktop::getInstance().getMainMouseSource(), at, k, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &c, &c, now, down, now, clicks, moved };
    }
    void drag (juce::Point<float> to, int steps = 8)
    {
        c.mouseDown (event (down, false));
        for (int i = 1; i <= steps; ++i) c.mouseDrag (event (down + (to - down) * ((float) i / (float) steps), true));
        c.mouseUp (event (to, true));
    }
};

static int pages (const juce::File& dir, int preset, float scale)
{
    const auto owned = std::make_unique<TidewireProcessor>(); auto& p = *owned; p.loadPreset (preset); p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512);
    if (preset == 0) // something to look at
    {
        for (int q : { (int) tw::bOn, (int) tw::sOn, (int) tw::nOn, (int) tw::fOn, (int) tw::dsOn, (int) tw::dlOn, (int) tw::rvOn }) p.setValue (q, 1);
        p.setValue (tw::bTable, 19); p.setValue (tw::aPos, 0.4f); p.setValue (tw::aUnison, 7); p.setValue (tw::e2Sustain, 0.3f); p.setValue (tw::e1Attack, 0.08f);
        p.patch.connect (tw::srcLfo1, tw::aPos, 0.35f, true); p.patch.connect (tw::srcEnv2, tw::fCutoff, 0.4f, false); p.patch.connect (tw::srcLfo2, tw::fCutoff, -0.2f, false); p.patch.connect (tw::srcMacro1, tw::rvMix, 0.5f, false);
        p.patch.mods[2].aux = tw::srcModWheel;
    }
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); auto& e = dynamic_cast<TidewireEditor&> (*ed); e.remember = false; e.setTheme (0); e.setScale (scale);
    play (p, 40); pump (150);
    auto shot = [&] (const char* name) { e.frame(); save (e, dir.getChildFile (juce::String (name) + ".png")); };
    auto& r = e.root();
    r.showPage (ui::Root::Sound); shot ("sound");
    r.cx.editSource (tw::srcEnv1); shot ("sound-envelope"); r.cx.editSource (tw::srcLfo1);
    r.showPage (ui::Root::Effects); shot ("effects"); r.showPage (ui::Root::Routing); shot ("routing"); r.showPage (ui::Root::Tables); shot ("wavetable");
    r.showPage (ui::Root::Sound); r.tables.open (0); shot ("table-browser"); r.tables.setVisible (false); r.presets.open(); shot ("preset-browser"); r.presets.setVisible (false);
    if (auto* plug = find (r, "src:" + juce::String ((int) tw::srcLfo3))) if (auto* d = find (r, "bWarp"))
    { const auto at = r.getLocalPoint (d, juce::Point<float> (27, 30)); r.cx.wireBegin (tw::srcLfo3, r.getLocalPoint (plug, juce::Point<float> (11, 12))); r.cx.wireMove (at); shot ("wiring"); r.cx.wireEnd (at, false); }
    e.setTheme (1); shot ("sound-day"); r.showPage (ui::Root::Effects); shot ("effects-day"); e.setTheme (0);
    return 0;
}

static bool seen (juce::Component& r, const char* id) { auto* c = find (r, id); return c != nullptr && c->isVisible(); }
// TidewireShot --themes <folder> [preset]          every theme on the sound page, plus the picker; checks readability and drawing time
static double luminance (juce::Colour c) { auto f = [] (float v) { return v <= 0.04045f ? v / 12.92 : std::pow ((v + 0.055) / 1.055, 2.4); }; return 0.2126 * f (c.getFloatRed()) + 0.7152 * f (c.getFloatGreen()) + 0.0722 * f (c.getFloatBlue()); }
static double contrast (juce::Colour a, juce::Colour b) { const double x = luminance (a), y = luminance (b); return (std::max (x, y) + 0.05) / (std::min (x, y) + 0.05); }
static int themeShots (const juce::File& dir, int preset)
{
    const auto owned = std::make_unique<TidewireProcessor>(); auto& p = *owned; p.loadPreset (preset); p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); auto& e = dynamic_cast<TidewireEditor&> (*ed); e.remember = false; e.setMotion (true); e.setScale (1); auto& r = e.root(); play (p, 40); pump (50);
    for (int i = 0; i < (int) ui::themes().size(); ++i)
    {
        e.setTheme (i); r.showPage (ui::Root::Sound); r.seconds = 5; r.level = 0.35f; e.frame(); const auto& t = ui::theme(); const juce::String id (t.id); save (e, dir.getChildFile (id + ".png"));
        // Behind the panels, take the brightest and darkest spots the moving picture reaches while loud, and see whether the lettering still stands out.
        double text = 99, dim = 99;
        if (t.scene != ui::sceneNone) for (double s : { 0.0, 3.3, 7.7, 12.1 })
        {
            juce::Image img (juce::Image::RGB, 1240, 800, true); { juce::Graphics g (img); ui::drawStill (g, t.scene); ui::drawMoving (g, t.scene, s, 1.0f); }
            std::vector<std::pair<double, juce::Colour>> px; for (int y = 60; y < 770; y += 6) for (int x = 10; x < 1230; x += 6) { const auto c = img.getPixelAt (x, y).overlaidWith (t.colours.back.withAlpha (ui::sceneDim)).overlaidWith (t.colours.panel.withAlpha (t.panelAlpha)); px.push_back ({ luminance (c), c }); }
            std::sort (px.begin(), px.end(), [] (auto& a, auto& b) { return a.first < b.first; });
            for (size_t k : { px.size() / 100, px.size() - 1 - px.size() / 100 }) { text = std::min (text, contrast (t.colours.text, px[k].second)); dim = std::min (dim, contrast (t.colours.dim, px[k].second)); }
        }
        else { text = contrast (t.colours.text, t.colours.panel); dim = contrast (t.colours.dim, t.colours.panel); }
        double accent = 99, apart = 999; const juce::Colour a[] = { t.colours.copper, t.colours.glass, t.colours.straw, t.colours.stone }; for (auto& c : a) accent = std::min (accent, contrast (c, t.colours.well));
        apart = std::abs (a[0].getFloatRed() - a[1].getFloatRed()) + std::abs (a[0].getFloatGreen() - a[1].getFloatGreen()) + std::abs (a[0].getFloatBlue() - a[1].getFloatBlue());
        const double on = contrast (t.colours.well, t.colours.copper); juce::Image img (juce::Image::ARGB, 1240, 800, true); const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int k = 0; k < 5; ++k) { juce::Graphics g (img); e.paintEntireComponent (g, true); r.seconds += 0.04; } const double ms = (juce::Time::getMillisecondCounterHiRes() - t0) / 5;
        const bool ok = text >= 6 && dim >= 3.6 && accent >= 3 && on >= 4 && apart > 0.35; std::printf ("      text %4.1f  small text %4.1f  accents %4.1f  lit button %4.1f  A against B %.2f  whole window drawn in %.1f ms\n", text, dim, accent, on, apart, ms); check (ok, t.name);
    }
    e.setTheme (3); r.showPage (ui::Root::Sound); r.looks.show (true); e.frame(); save (e, dir.getChildFile ("picker.png"));
    if (auto* c = find (r, "theme:6")) { c->mouseUp (Mouse { *c, { 20, 20 } }.event ({ 20, 20 }, false)); check (ui::themeIndex() == 6, "clicking a theme uses it"); } else check (false, "theme cards found");
    for (int page = 1; page < 3; ++page) { e.setTheme (page * 12); r.looks.show (true); e.frame(); save (e, dir.getChildFile ("picker" + juce::String (page + 1) + ".png")); auto* c = find (r, "theme:" + juce::String (page * 12)); check (c != nullptr && c->isVisible() && ! seen (r, "theme:0"), "the picker opens on the page of the current theme"); }
    if (auto* b = find (r, "themeback")) { for (int k = 0; k < 3; ++k) b->mouseUp (Mouse { *b, { 8, 8 } }.event ({ 8, 8 }, false)); check (seen (r, "theme:0") && ! seen (r, "theme:12"), "the arrows turn the pages"); } else check (false, "picker arrows found");
    e.setTheme (6); r.presets.open(); if (auto* b = find (r, "section:Bass")) b->mouseUp (Mouse { *b, { 8, 8 } }.event ({ 8, 8 }, false)); e.frame(); save (e, dir.getChildFile ("ember-presets.png")); r.showPage (ui::Root::Effects); e.frame(); save (e, dir.getChildFile ("ember-effects.png")); e.setTheme (0);
    std::printf ("%d failed\n", failures); return failures == 0 ? 0 : 1;
}
// TidewireShot --scenes <folder> <first> <last> [seconds] [level]   the bare backgrounds, full size, to judge the drawing itself
static int sceneShots (const juce::File& dir, int first, int last, double seconds, float level)
{
    for (int i = first; i <= last; ++i)
    {
        juce::Image img (juce::Image::RGB, 1240, 800, true); { juce::Graphics g (img); ui::drawStill (g, i); } const auto t0 = juce::Time::getMillisecondCounterHiRes(); { juce::Graphics g (img); ui::drawMoving (g, i, seconds, level); }
        std::printf ("scene %d: moving part %.1f ms\n", i, juce::Time::getMillisecondCounterHiRes() - t0); const auto f = dir.getChildFile ("scene" + juce::String (i) + ".png"); dir.createDirectory(); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
    }
    return 0;
}
static int drive()
{
    const auto owned = std::make_unique<TidewireProcessor>(); auto& p = *owned; p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); auto& e = dynamic_cast<TidewireEditor&> (*ed); e.remember = false; auto& r = e.root(); pump (100); e.frame();
    auto wire = [&] (int src, const char* dial)
    {
        auto *a = find (r, "src:" + juce::String (src)), *b = find (r, dial); if (a == nullptr || b == nullptr) return false;
        Mouse m { *a, { 11, 12 } }; m.drag (a->getLocalPoint (b, juce::Point<float> ((float) b->getWidth() * 0.5f, 30.0f))); e.frame(); return true;
    };
    auto route = [&] (int s, int d) -> tw::ModSlot* { for (auto& m : p.patch.mods) if (m.used() && m.src == s && m.dst == d) return &m; return nullptr; };

    check (wire (tw::srcLfo1, "aPos") && route (tw::srcLfo1, tw::aPos) != nullptr, "dragging LFO 1 onto Position makes a routing");
    check (wire (tw::srcLfo2, "aPan") && route (tw::srcLfo2, tw::aPan) != nullptr && route (tw::srcLfo2, tw::aPan)->bipolar, "a routing onto Pan moves both ways");
    wire (tw::srcEnv1, "gVoices"); check (route (tw::srcEnv1, tw::gVoices) == nullptr, "Voices refuses a wire");
    if (auto* m = route (tw::srcLfo1, tw::aPos)) { m->amount = 0.6f; wire (tw::srcLfo1, "aPos"); check (std::abs (m->amount - 0.6f) < 1e-6f, "wiring the same pair again keeps its amount"); }

    auto* pos = find (r, "aPos"); const float before = p.value (tw::aPos);
    Mouse { *pos, { 27, 30 } }.drag ({ 27, -20 }); check (p.value (tw::aPos) > before + 0.2f, "dragging a dial up raises its value");
    { auto* m = route (tw::srcLfo1, tw::aPos); const float a = m->amount, v = p.value (tw::aPos), edge = (float) juce::jmin (pos->getWidth(), pos->getHeight() - 15) * 0.5f - 4.0f;
      Mouse { *pos, { (float) pos->getWidth() * 0.5f + edge, (float) (pos->getHeight() - 15) * 0.5f } }.drag ({ (float) pos->getWidth(), 70 });
      check (m->amount < a - 0.1f && p.value (tw::aPos) == v, "dragging the ring changes the amount and not the value"); }
    { Mouse m { *pos, { 27, 30 }, 2 }; pos->mouseDoubleClick (m.event ({ 27, 30 }, false)); check (p.value (tw::aPos) == tw::paramDefs[tw::aPos].def, "double-click resets"); }

    if (auto* v = dynamic_cast<ui::LfoView*> (find (r, "lfoView")))
    {
        auto& c = p.patch.lfos[0]; const auto n = c.points().size(); const auto top = v->toScreen (c.points()[1]);
        Mouse { *v, top }.drag (v->toScreen ({ 0.25f, 0.5f, 0 })); check (std::abs (c.points()[1].x - 0.25f) < 1e-4f && std::abs (c.points()[1].y - 0.5f) < 1e-4f, "an LFO point follows the mouse and snaps to the grid");
        const auto at = v->toScreen ({ 0.75f, 0.9f, 0 }); Mouse m { *v, at, 2 }; v->mouseDoubleClick (m.event (at, false)); check (c.points().size() == n + 1, "double-click adds an LFO point");
        const auto again = v->toScreen (c.points()[2]); Mouse m2 { *v, again, 2 }; v->mouseDoubleClick (m2.event (again, false)); check (c.points().size() == n, "double-click removes it again");
        const auto mid = v->toScreen ({ 0.6f, 0.05f, 0 }); Mouse { *v, mid }.drag (mid.translated (0, -40)); check (c.points()[1].curve != 0, "dragging a line bends it");
        for (int s = 0; s < ui::LfoView::shapeNames().size(); ++s) { v->setShape (s); for (auto& q : c.points()) if (q.x < 0 || q.x > 1 || q.y < 0 || q.y > 1) { check (false, "starter shapes stay in range"); break; } }
    }
    else check (false, "LFO view found");
    r.cx.editSource (tw::srcEnv2); e.frame();
    if (auto* v = find (r, "envView")) { const float d = p.value (tw::e2Decay), s = p.value (tw::e2Sustain); // default: no hold, sustain 0, so the decay bead sits on the floor
        const float w = (float) v->getWidth() - 24, h = (float) v->getHeight() - 24, x = 12 + (p.value (tw::e2Attack) + p.value (tw::e2Hold) + d) * w * 0.84f / 0.8f;
        Mouse { *v, { x, 12 + h } }.drag ({ x + 60, 12 + h * 0.5f }); check (p.value (tw::e2Decay) > d && p.value (tw::e2Sustain) > s + 0.4f, "the decay bead sets time and sustain"); }

    r.showPage (ui::Root::Effects); e.frame();
    { auto* card = find (r, "fx:" + juce::String ((int) tw::fxReverb)); Mouse { *card, { 60, 40 } }.drag ({ 60.0f - (float) card->getX(), 40 }, 1); const auto o = p.patch.fxOrder.get(); check (o[0] == tw::fxReverb && o[1] == tw::fxDrive && o[8] == tw::fxDelay, "dragging Reverb to the front reorders the effects"); }
    { auto* s = find (r, "dlOn"); s->mouseDown (Mouse { *s, { 5, 5 } }.event ({ 5, 5 }, false)); check (p.value (tw::dlOn) > 0.5f, "clicking Delay's switch turns it on"); }

    r.cx.editTable (0); e.frame();
    if (auto* c = find (r, "tableCanvas")) { Mouse { *c, { 100, 40 } }.drag ({ 300, 200 }); check (p.hasUserTable (0) && p.tableName (0).endsWith ("(edited)"), "drawing in the wavetable editor changes the oscillator's table"); r.tablePage.morphAll(); check (p.table (0)->numFrames() >= 16, "morph fills the table with frames"); }
    else check (false, "wavetable canvas found");
    {
        auto click = [&] (const char* id) { auto* c = find (r, id); if (c != nullptr) c->mouseUp (Mouse { *c, { 8, 8 } }.event ({ 8, 8 }, false)); return c != nullptr; }; auto only = [&] (std::initializer_list<const char*> kinds) { for (int i = 0; i < r.presets.count(); ++i) if (std::none_of (kinds.begin(), kinds.end(), [&] (auto* k) { return r.presets.kind (i) == k; })) return false; return r.presets.count() > 0; };
        r.presets.open(); const int every = r.presets.count(); check (every >= (int) tw::factoryPresets().size(), "the browser lists every preset, none lost between sections");
        check (click ("section:Bass") && only ({ "Garage Bass", "Heavy Bass", "808", "Drum & Bass", "Bass" }) && seen (r, "part:808") && ! seen (r, "part:Lead"), "Bass opens with its own sub-sections"); const int basses = r.presets.count();
        check (click ("part:Garage Bass") && only ({ "Garage Bass" }) && r.presets.count() == 22, "a sub-section narrows the list"); click ("trait:0"); const int buzzy = r.presets.count(); check (buzzy > 15 && buzzy <= 22, "the Buzzy filter keeps nearly all garage basses");
        click ("part:Garage Bass"); check (r.presets.count() > buzzy && r.presets.count() < basses, "clicking a sub-section again goes back to the whole family"); click ("trait:0"); check (r.presets.count() == basses, "a filter switches off again"); click ("section:All"); check (r.presets.count() == every, "All shows everything again"); r.presets.setVisible (false);
    }
    {
        const auto file = juce::File::createTempFile ("favorites.txt"); r.presets.favoritesFile = file; r.presets.open(); const int every = r.presets.count(); p.loadPreset (0); pump (50); // never the user's own list
        auto press = [&] (const juce::String& id, juce::Point<float> at, juce::ModifierKeys k = juce::ModifierKeys::leftButtonModifier) { auto* c = find (r, id); if (c == nullptr) return false; Mouse q { *c, at }; juce::Component::SafePointer<juce::Component> safe (c); c->mouseDown (q.event (at, false, k)); if (safe != nullptr) c->mouseUp (q.event (at, false, k)); pump (60); return true; };
        const auto three = r.presets.title (3), five = r.presets.title (5);
        check (press ("section:Favorites", { 8, 8 }) && r.presets.count() == 0, "Favorites starts empty"); e.frame(); press ("section:All", { 8, 8 });
        check (press ("row:3", { 15, 12 }) && r.presets.isFavorite (3) && p.presetIndex == 0, "the star adds a favorite without loading it");
        check (press ("row:5", { 90, 12 }) && p.presetName == five && ! r.presets.isFavorite (5), "clicking the name still loads the sound");
        check (press ("favorite", { 8, 8 }) && r.presets.isFavorite (5), "the button beside Save adds the loaded sound");
        const int kept = p.presetIndex; press ("row:7", { 90, 12 }, juce::ModifierKeys::rightButtonModifier); auto& desk = juce::Desktop::getInstance(); auto* menu = desk.getNumComponents() > 0 ? desk.getComponent (desk.getNumComponents() - 1) : nullptr;
        if (menu != nullptr && menu != &e) { menu->keyPressed (juce::KeyPress (juce::KeyPress::downKey)); menu->keyPressed (juce::KeyPress (juce::KeyPress::returnKey)); } pump (250); check (r.presets.isFavorite (7) && p.presetIndex == kept, "right-click offers it too, without loading the sound");
        press ("section:Favorites", { 8, 8 }); check (r.presets.count() == 3 && r.presets.title (0) == three && r.presets.title (1) == five, "Favorites lists all three"); if (const auto shot = juce::SystemStats::getEnvironmentVariable ("TW_FAVORITES_SHOT", ""); shot.isNotEmpty()) { e.setTheme (6); e.frame(); save (e, juce::File (shot).getChildFile ("favorites.png")); press ("section:All", { 8, 8 }); e.frame(); save (e, juce::File (shot).getChildFile ("favorites-all.png")); press ("section:Favorites", { 8, 8 }); e.setTheme (0); }
        r.presets.step (1); check (p.presetName == r.presets.title (2), "the arrows walk through the favorites");
        { std::unique_ptr<juce::AudioProcessorEditor> other (p.createEditor()); auto& o = dynamic_cast<TidewireEditor&> (*other); o.remember = false; o.root().presets.favoritesFile = file; o.root().presets.open(); o.root().presets.toggleFavorite (0); } // a second window stars another sound meanwhile
        const auto now = p.presetName; press ("row:0", { 15, 12 }); check (r.presets.count() == 3 && r.presets.title (0) != three && p.presetName == now, "a star switched off leaves the list, and one from another window is kept");
        press ("section:All", { 8, 8 }); r.presets.open(); check (r.presets.count() == every && ! r.presets.isFavorite (3) && r.presets.isFavorite (5), "favorites are still there after reopening"); r.presets.setVisible (false); p.loadPreset (0); pump (50); file.deleteFile();
    }
    r.presets.step (1); check (p.presetIndex > 0 && p.presetName == r.presets.title (1), "next preset loads, in the order the browser shows"); pump (50);
    for (int i = 0; i < 12; ++i) { ed.reset(); ed.reset (p.createEditor()); dynamic_cast<TidewireEditor&> (*ed).remember = false; pump (5); } check (true, "opening and closing the editor 12 times");
    auto& e2 = dynamic_cast<TidewireEditor&> (*ed); const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 300; ++i) e2.frame(); std::printf ("      one idle frame takes %.3f ms\n", (juce::Time::getMillisecondCounterHiRes() - t0) / 300);
    std::printf ("%d failed\n", failures); return failures == 0 ? 0 : 1;
}

// The processor is too big for the 1 MB main stack, so every copy lives on the heap.
// TidewireShot --memory: live heap bytes and time per opening, for the whole editor and for each part of it.
static double liveKb()
{
    double sum = 0; HANDLE heaps[64]; const DWORD n = GetProcessHeaps (64, heaps);
    for (DWORD h = 0; h < std::min<DWORD> (n, 64); ++h) { PROCESS_HEAP_ENTRY e {}; HeapLock (heaps[h]); while (HeapWalk (heaps[h], &e)) if (e.wFlags & PROCESS_HEAP_ENTRY_BUSY) sum += (double) e.cbData; HeapUnlock (heaps[h]); }
    return sum / 1024.0;
}
static double growthPerOpening (const char* name, int rounds, const std::function<void()>& f)
{
    for (int i = 0; i < 5; ++i) { f(); pump (1); } // caches fill here
    pump (30); const double k0 = liveKb(); double ms = 0;
    for (int i = 0; i < rounds; ++i) { const auto t = juce::Time::getMillisecondCounterHiRes(); f(); ms += juce::Time::getMillisecondCounterHiRes() - t; pump (1); }
    pump (30); const double kb = (liveKb() - k0) / rounds; std::printf ("      %-18s %+8.2f KB  %6.1f ms\n", name, kb, ms / rounds); return kb;
}
static int memory()
{
    const auto owned = std::make_unique<TidewireProcessor>(); auto& p = *owned; p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512);
    ui::Look look; ui::Ctx cx (p); juce::Component root; cx.root = &root;
    growthPerOpening ("sound", 15, [&] { ui::SoundPage x (cx); x.setBounds (0, 0, 1068, 388); });
    growthPerOpening ("effects", 15, [&] { ui::FxPage x (cx); x.setBounds (0, 0, 1068, 388); });
    growthPerOpening ("routing", 15, [&] { ui::RoutingPage x (cx); x.setBounds (0, 0, 1068, 388); });
    growthPerOpening ("curves", 15, [&] { ui::CurveEditor x (cx); x.setBounds (0, 0, 1068, 226); });
    growthPerOpening ("wavetable", 15, [&] { ui::TablePage x (cx); x.setBounds (0, 0, 1068, 622); });
    growthPerOpening ("table browser", 15, [&] { ui::TableBrowser x (cx); x.setBounds (0, 0, 1068, 388); });
    growthPerOpening ("preset browser", 15, [&] { ui::PresetBrowser x (cx); x.setBounds (0, 0, 1068, 622); });
    growthPerOpening ("keyboard", 15, [&] { juce::MidiKeyboardComponent x (p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard); x.setBounds (0, 0, 800, 76); });
    growthPerOpening ("look", 15, [&] { ui::Look x; juce::Component c; c.setLookAndFeel (&x); c.setLookAndFeel (nullptr); });
    const double all = growthPerOpening ("whole editor", 30, [&] { std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); dynamic_cast<TidewireEditor&> (*ed).remember = false; });
    check (all < 1.0, "opening and closing the editor leaves nothing behind"); return failures == 0 ? 0 : 1;
}

// The editor inside a native window, the way a host shows it. The host window counts the letters that reach it.
static int hostLetters = 0;
static LRESULT CALLBACK hostProc (HWND h, UINT m, WPARAM w, LPARAM l) { if (m == WM_KEYDOWN) ++hostLetters; return DefWindowProcW (h, m, w, l); }
// A host like FL Studio: it reads the keys itself at the head of the queue, whichever window they were meant for, plays letters as
// notes, and takes the focus back whenever the editor gets it. This hook is older than the editor's, as a real host's would be.
static int hostNotes = 0; static bool stealFocus = false; static HWND rude = nullptr;
static LRESULT CALLBACK rudeKeys (int code, WPARAM remove, LPARAM p)
{
    auto& m = *reinterpret_cast<MSG*> (p);
    if (code == HC_ACTION && remove == PM_REMOVE && m.message == WM_KEYDOWN) { ++hostNotes; m = {}; return 0; }
    return CallNextHookEx (nullptr, code, remove, p);
}
template <typename Click> static void rudeHost (TidewireEditor& e, juce::TextEditor& search, ui::PresetBrowser& browser, TidewireProcessor& p, HWND host, HWND self, Click&& click)
{
    juce::ListBox* list = nullptr; for (auto* k : browser.getChildren()) if (list == nullptr) list = dynamic_cast<juce::ListBox*> (k);
    HHOOK h = SetWindowsHookExW (WH_GETMESSAGE, rudeKeys, nullptr, GetCurrentThreadId()); rude = host;
    struct Thief : juce::Timer { void timerCallback() override { if (stealFocus) SetFocus (rude); } } thief; thief.startTimer (1);
    auto keys = [&] (HWND to, std::initializer_list<int> vks) { hostNotes = 0; for (int vk : vks) { const auto scan = (LPARAM) MapVirtualKeyW ((UINT) vk, MAPVK_VK_TO_VSC) << 16; PostMessageW (to, WM_KEYDOWN, (WPARAM) vk, 1 | scan); PostMessageW (to, WM_KEYUP, (WPARAM) vk, (LPARAM) 0xC0000001 | scan); } pump (120); return hostNotes; };
    auto type = [&] (HWND to, const char* text) { hostNotes = 0; for (; *text != 0; ++text) { const int vk = std::toupper (*text); const auto scan = (LPARAM) MapVirtualKeyW ((UINT) vk, MAPVK_VK_TO_VSC) << 16; PostMessageW (to, WM_KEYDOWN, (WPARAM) vk, 1 | scan); PostMessageW (to, WM_KEYUP, (WPARAM) vk, (LPARAM) 0xC0000001 | scan); } pump (120); return hostNotes; };
    browser.open(); pump (50); check (type (host, "zx") == 2, "rude host: letters play notes while nothing is being typed");
    for (bool steal : { false, true })
    {
        stealFocus = steal; juce::String how = steal ? "rude host that also steals the focus: " : "rude host: "; auto say = [&] (bool ok, const char* t) { check (ok, (how + t).toRawUTF8()); };
        HWND to = steal ? host : self; click (search, search); pump (200);
        const auto had = search.getText(); const int notes = type (to, "mud dragon"); if (notes != 0 || search.getText() != "mud dragon") std::printf ("      notes %d, before \"%s\", after \"%s\"\n", notes, had.toRawUTF8(), search.getText().toRawUTF8()); say (notes == 0 && search.getText() == "mud dragon", "typing in Search writes the text and plays nothing");
        say (list->getListBoxModel()->getNumRows() == 1 && browser.isVisible(), "the list shows the one match and the browser stays open");
        keys (to, { VK_LEFT, VK_BACK, VK_DELETE, 'Q' }); say (search.getText() == "mud dragq", "arrows, Backspace and Delete edit the text"); search.setText ("mud dragon"); pump (30);
        say (keys (to, { VK_RETURN }) == 0 && p.presetName == "Mud Dragon" && browser.isVisible(), "Enter loads the match"); say (type (host, "zx") == 2, "after Enter the letters play notes again");
        click (search, search); keys (to, { VK_ESCAPE }); say (search.isEmpty() && browser.isVisible() && ui::HostKeys::typing(), "Escape clears the search first");
        {
            auto ctrl = [&] (int vk) { BYTE was[256], now[256]; GetKeyboardState (was); std::memset (now, 0, 256); now[VK_CONTROL] = now[VK_LCONTROL] = 0x80; SetKeyboardState (now); ui::HostKeys::testHoldsKeys = true; const int n = keys (to, { vk }); ui::HostKeys::testHoldsKeys = false; SetKeyboardState (was); return n; };
            type (to, "mud dragon"); const int n = ctrl ('A'); say (n == 0 && search.getHighlightedText() == "mud dragon", "Ctrl+A selects the whole search");
            if (const auto shot = juce::SystemStats::getEnvironmentVariable ("TW_SEARCH_SHOT", ""); shot.isNotEmpty()) { e.frame(); save (e, juce::File (shot).getChildFile (steal ? "search-stolen.png" : "search.png")); }
            keys (to, { VK_DELETE }); say (search.isEmpty() && list->getListBoxModel()->getNumRows() > 500, "and Delete empties it and brings every sound back");
            type (to, "mud"); ctrl ('A'); type (to, "saw"); say (search.getText() == "saw", "typing after Ctrl+A replaces the text"); ctrl ('A'); keys (to, { VK_BACK }); say (search.isEmpty() && ui::HostKeys::typing(), "Backspace empties it too");
            type (to, "mud dragon"); keys (to, { VK_RETURN }); say (search.getHighlightedText().isEmpty(), "no selection is left behind when the typing ends"); click (search, search); say (search.getHighlightedText() == "mud dragon", "coming back to the box selects the old search");
            click (search, search); say (search.getHighlightedText().isEmpty() && search.getText() == "mud dragon", "a second click places the caret"); ctrl ('A'); keys (to, { VK_DELETE }); say (search.isEmpty(), "Ctrl+A and Delete work there too");
            say (ctrl ('S') == 1, "Ctrl+S still reaches the host");
        }
        say (keys (to, { VK_F5 }) == 1, "function keys still reach the host");
        PostMessageW (host, WM_LBUTTONDOWN, 0, 0); pump (60); say (! ui::HostKeys::typing() && type (host, "zx") == 2, "a click in the host's own window ends the typing");
        const float before = p.value (tw::aPos); browser.setVisible (false); auto* dial = find (e.root(), "aPos"); Mouse m { *dial, { 27, 60 }, 2 }; // a dial's own number box
        static_cast<juce::Component&> (e).mouseDown (m.event (m.down, false)); if (auto* d = dynamic_cast<ui::Dial*> (dial)) d->typeValue(); pump (200);
        const int n2 = type (to, steal ? "62" : "37"); const int n3 = keys (to, { VK_RETURN }); say (n2 == 0 && n3 == 0 && std::abs (p.value (tw::aPos) - before) > 1e-4f, "typing a number into a dial sets it"); std::printf ("      position %.3f -> %.3f\n", before, p.value (tw::aPos));
        browser.open(); pump (50); stealFocus = false;
    }
    for (bool searching : { false, true })
    {
        browser.setVisible (false); browser.open(); p.loadPreset (3); if (searching) { click (search, search); type (host, "a"); } pump (50);
        const int a = keys (host, { VK_DOWN }); const auto one = p.presetName; const int b = keys (host, { VK_DOWN }); const auto two = p.presetName; const int c = keys (host, { VK_UP });
        check (a + b + c == 0 && one != two && p.presetName == one && browser.isVisible() && list->isRowSelected (list->getSelectedRow()) && browser.title (list->getSelectedRow()) == one, searching ? "arrows move through the matches while searching" : "arrows move through the sounds");
    }
    {
        browser.setVisible (false); search.clear(); browser.open(); pump (50); const int end = browser.count() - 1; list->selectRow (0); const int a = keys (host, { VK_UP }); const bool top = p.presetName == browser.title (0) && list->getSelectedRow() == 0;
        list->selectRow (end); const int b = keys (host, { VK_DOWN }); check (end > 500 && a + b == 0 && top && p.presetName == browser.title (end) && list->getSelectedRow() == end, "the arrows stop at the first and the last sound");
    }
    PostMessageW (host, WM_LBUTTONDOWN, 0, 0); pump (60); check (keys (host, { VK_DOWN }) == 1, "after a click in the host the arrows are the host's again");
    browser.setVisible (false); browser.open(); browser.setVisible (false); check (keys (host, { VK_DOWN, VK_UP }) == 2, "and when the browser is closed");
    UnhookWindowsHookEx (h); pump (50); SetFocus (host); pump (50);
}
static int keyboardTest()
{
    WNDCLASSW wc {}; wc.lpfnWndProc = hostProc; wc.hInstance = GetModuleHandleW (nullptr); wc.lpszClassName = L"TidewireFakeHost"; RegisterClassW (&wc);
    HWND host = CreateWindowExW (WS_EX_TOOLWINDOW, wc.lpszClassName, L"host", WS_POPUP, -4000, 0, 1300, 900, nullptr, nullptr, wc.hInstance, nullptr);
    ShowWindow (host, SW_SHOWNOACTIVATE); ui::HostKeys::underTest = true;
    {
        const auto owned = std::make_unique<TidewireProcessor>(); auto& p = *owned; p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); auto& e = dynamic_cast<TidewireEditor&> (*ed); e.remember = false; e.setScale (1.0f);
        e.addToDesktop (0, host); e.setVisible (true); SetFocus (host); pump (200);
        HWND self = (HWND) e.getPeer()->getNativeHandle(); auto& browser = e.root().presets;
        auto type = [&] { hostLetters = 0; SendMessageW (GetFocus(), WM_KEYDOWN, 'Z', 0x002C0001); SendMessageW (GetFocus(), WM_KEYUP, 'Z', (LPARAM) 0xC02C0001); return hostLetters; };
        juce::TextEditor* search = nullptr; for (auto* k : browser.getChildren()) if (search == nullptr) search = dynamic_cast<juce::TextEditor*> (k);
        juce::ListBox* list = nullptr; for (auto* k : browser.getChildren()) if (list == nullptr) list = dynamic_cast<juce::ListBox*> (k);
        // Windows only delivers clicks to visible windows, and this one stays off screen. So each part of a click is done by hand:
        // the editor hears it first (it listens to every child), then the control gets it, then focus moves where JUCE would move it.
        auto click = [&] (juce::Component& c, juce::Component& wantsFocus)
        {
            Mouse m { c, c.getLocalBounds().getCentre().toFloat() };
            static_cast<juce::Component&> (e).mouseDown (m.event (m.down, false));
            c.mouseDown (m.event (m.down, false)); if (! ui::HostKeys::typing()) wantsFocus.grabKeyboardFocus(); c.mouseUp (m.event (m.down, false)); static_cast<juce::Component&> (e).mouseUp (m.event (m.down, false)); pump (150);
        };
        auto clickRow = [&] (int row)
        {
            auto* rows = list->getViewport()->getViewedComponent(); auto* r = rows->getComponentAt (20, row * list->getRowHeight() + 5);
            if (r != nullptr && r != rows) click (*r, *list); else check (false, "the list shows its rows");
        };
        check (type() == 1, "letters reach the host when the window opens");
        browser.open(); pump (150); check (type() == 1, "they still do with the preset browser open");
        clickRow (5); check (type() == 1 && p.presetIndex > 0 && p.presetName == browser.title (5), "and after clicking a preset in the list");
        click (*search, *search); check (GetFocus() == self && search->hasKeyboardFocus (true), "clicking Search takes the keyboard");
        pump (300); check (GetFocus() == self && type() == 0, "and keeps it while typing");
        search->clear(); clickRow (7); { const HWND f = GetFocus(); const int n = type(); if (f == self || n != 1) { wchar_t cl[80] {}; GetClassNameW (f, cl, 80); std::printf ("      focus %p (%ls), editor %p, host %p, letters %d, typing %d, modal %d\n", (void*) f, cl, (void*) self, (void*) host, n, (int) ui::HostKeys::typing(), (int) (juce::Component::getCurrentlyModalComponent() != nullptr)); } check (f != self && n == 1, "clicking away from Search gives it back"); }
        click (*search, *search); browser.setVisible (false); pump (150); search->clear(); check (GetFocus() != self && type() == 1, "closing the browser from Search gives it back");
        rudeHost (e, *search, browser, p, host, self, click);
        e.root().tables.open (0); pump (150); e.root().tables.setVisible (false); pump (150); check (type() == 1, "the wavetable browser never takes it");
        SetFocus (self); pump (150); check (GetFocus() == host, "stray focus goes back to the host by itself");
    }
    DestroyWindow (host); std::printf ("%d failed\n", failures); return failures == 0 ? 0 : 1;
}

int main (int argc, char** argv)
{
    if (! useOwnDesktop()) { std::printf ("no desktop for the tests\n"); return 2; }
    std::setvbuf (stdout, nullptr, _IONBF, 0); // keep what was printed if something crashes
    juce::SystemStats::setApplicationCrashHandler ([] (void*) { std::printf ("CRASH\n%s\n", juce::SystemStats::getStackBacktrace().toRawUTF8()); std::_Exit (3); });
    juce::ScopedJuceInitialiser_GUI gui; const auto cwd = juce::File::getCurrentWorkingDirectory();
    if (argc > 1 && std::strcmp (argv[1], "--drive") == 0) { std::printf ("processor size %d KB\n", (int) (sizeof (TidewireProcessor) / 1024)); return drive(); }
    if (argc > 1 && std::strcmp (argv[1], "--memory") == 0) return memory();
    if (argc > 1 && std::strcmp (argv[1], "--keys") == 0) return keyboardTest();
    if (argc > 4 && std::strcmp (argv[1], "--scenes") == 0) return sceneShots (cwd.getChildFile (juce::String (argv[2])), std::atoi (argv[3]), std::atoi (argv[4]), argc > 5 ? std::atof (argv[5]) : 6.0, argc > 6 ? (float) std::atof (argv[6]) : 0.4f);
    if (argc > 2 && std::strcmp (argv[1], "--themes") == 0) return themeShots (cwd.getChildFile (juce::String (argv[2])), argc > 3 ? std::atoi (argv[3]) : 1);
    if (argc > 2 && std::strcmp (argv[1], "--pages") == 0) return pages (cwd.getChildFile (juce::String (argv[2])), argc > 3 ? std::atoi (argv[3]) : 0, argc > 4 ? (float) std::atof (argv[4]) : 1.0f);
    const auto owned = std::make_unique<TidewireProcessor>(); auto& p = *owned; p.loadPreset (argc > 2 ? std::atoi (argv[2]) : 0); p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512); float peak = 0; play (p, 60, &peak);
    juce::MemoryBlock s1; p.getStateInformation (s1); const auto ownedCopy = std::make_unique<TidewireProcessor>(); auto& q = *ownedCopy; q.setStateInformation (s1.getData(), (int) s1.getSize());
    bool same = p.presetName == q.presetName && p.macroNames == q.macroNames && p.patch.fxOrder.get() == q.patch.fxOrder.get(); // values may move by a float rounding step
    for (int i = 0; i < tw::NumParams; ++i) if (std::abs (tw::toNorm (i, p.value (i)) - tw::toNorm (i, q.value (i))) > 1.0e-4f) { same = false; std::printf ("  %s: %g -> %g\n", tw::paramDefs[i].id, p.value (i), q.value (i)); }
    auto routes = [] (const tw::Patch& t) { juce::StringArray a; for (auto& m : t.mods) if (m.used()) a.add (juce::String (m.src.load()) + ">" + juce::String (m.dst.load()) + ":" + juce::String (m.amount.load(), 3) + (m.bipolar.load() ? "b" : "u") + juce::String (m.aux.load())); a.sort (false); return a; };
    same = same && routes (p.patch) == routes (q.patch);
    for (size_t l = 0; l < tw::numLfos; ++l) for (float x = 0; x < 1; x += 0.01f) same = same && std::abs (p.patch.lfos[l].lookup (x) - q.patch.lfos[l].lookup (x)) < 0.01f;
    std::printf ("%s: peak %.3f, state round trip %s\n", p.presetName.toRawUTF8(), peak, same ? "ok" : "DIFFERS");
    if (argc > 1) { std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); auto& e = dynamic_cast<TidewireEditor&> (*ed); e.remember = false; e.setScale (argc > 3 ? (float) std::atof (argv[3]) : 1.0f); pump (200); e.frame(); save (e, cwd.getChildFile (juce::String (argv[1]))); }
    return same && peak > 0.001f ? 0 : 1;
}
