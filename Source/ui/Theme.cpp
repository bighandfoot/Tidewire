#include "Theme.h"
#include "HostKeys.h"
namespace ui
{
static int current = 0;
static juce::Colour c (juce::uint32 rgb) { return juce::Colour (0xff000000u | rgb); }

const std::vector<Theme>& themes()
{
    static const std::vector<Theme> all {
        { "tidewater", "Tidewater", "Petrol water, sand and copper.", true, sceneNone, 1.00f, 1.00f, { c (0x15211f), c (0x20302d), c (0x111a19), c (0x31463f), c (0x456057), c (0xf3ead8), c (0xb3c0b0), c (0xfff8ea), c (0xe8925a), c (0x92cf9f), c (0xe6c766), c (0xb9b3cf), c (0xf0705f), c (0xdcd3c0), c (0x17211f) } },
        { "sandbar", "Sandbar", "The same shore by day.", false, sceneNone, 1.00f, 1.00f, { c (0xdcd5c5), c (0xf1ece0), c (0xfbf8f1), c (0xcabfa6), c (0x9a917c), c (0x20302d), c (0x566159), c (0x14211f), c (0xb3531c), c (0x2f7d52), c (0x8f6b00), c (0x665b8c), c (0xb8321f), c (0xfdfaf3), c (0x34433f) } },
        { "neon-grid", "Neon Grid", "A pink sun over an endless road.", true, sceneGrid, 0.63f, 0.80f, { c (0x120720), c (0x1d0f33), c (0x0d0518), c (0x43216a), c (0x7a46ab), c (0xf8edff), c (0xccb2e4), c (0xffffff), c (0xff4fa3), c (0x35e0e8), c (0xffd166), c (0xb794ff), c (0xff5a5a), c (0xeadcf5), c (0x1a0b2e) } },
        { "deep-space", "Deep Space", "Nebulas, a ringed planet, shooting stars.", true, sceneSpace, 0.61f, 0.80f, { c (0x080b18), c (0x131a30), c (0x070a15), c (0x2a3763), c (0x4b5c96), c (0xe9eeff), c (0xaab6da), c (0xffffff), c (0x8fa8ff), c (0x63d8d2), c (0xf5c979), c (0xc79bf2), c (0xff6f7d), c (0xdfe3f2), c (0x0d1224) } },
        { "aurora", "Aurora", "Northern lights over black hills.", true, sceneAurora, 0.61f, 0.80f, { c (0x07151c), c (0x10262e), c (0x061117), c (0x1f4d54), c (0x3f757a), c (0xe6fbf4), c (0xa8cfc7), c (0xffffff), c (0x5cf0a8), c (0x5ec8ff), c (0xe5e37a), c (0xc79cff), c (0xff7a7a), c (0xdcefe9), c (0x0a1d23) } },
        { "acid-rain", "Acid Rain", "Glowing drops on a wet black street.", true, sceneRain, 0.65f, 0.82f, { c (0x070b05), c (0x121a0c), c (0x060904), c (0x283a15), c (0x4d7030), c (0xeffbd9), c (0xafc893), c (0xffffff), c (0xb6f03c), c (0x3cd9a0), c (0xf2e14a), c (0x9ad0b0), c (0xff6a4d), c (0xe6eed6), c (0x0f160a) } },
        { "abyss", "Abyss", "Jellyfish in the deep, rising bubbles.", true, sceneAbyss, 0.61f, 0.80f, { c (0x04121f), c (0x0b2236), c (0x030d18), c (0x173f64), c (0x336c97), c (0xe0f4ff), c (0x9dc2dc), c (0xffffff), c (0x3fd0ff), c (0x6ff0c8), c (0xffd98a), c (0xb9a4ff), c (0xff7d8c), c (0xdbeaf4), c (0x081a2b) } },
        { "ember", "Ember", "A volcano throwing sparks.", true, sceneEmber, 0.65f, 0.82f, { c (0x140b08), c (0x24140f), c (0x0f0705), c (0x4b281c), c (0x85493a), c (0xffeee2), c (0xd8b4a1), c (0xffffff), c (0xff7a33), c (0xf5cf5a), c (0xf0e4cc), c (0xd3a2a8), c (0xff4d4d), c (0xf3e3d6), c (0x1c0f0b) } },
        { "sakura", "Sakura Dusk", "Petals drifting past a full moon.", true, sceneSakura, 0.67f, 0.82f, { c (0x23121f), c (0x3a2033), c (0x1a0c17), c (0x5f3856), c (0x9a6389), c (0xffeef6), c (0xe2bbd2), c (0xffffff), c (0xff8fb8), c (0x9fd8c0), c (0xffd9a0), c (0xc7b0f5), c (0xff6b6b), c (0xfbe9ef), c (0x2c1626) } },
        { "pulsar", "Pulsar", "A dead star's signal, line by line.", true, scenePulsar, 0.59f, 0.78f, { c (0x0b0b0c), c (0x191a1c), c (0x080809), c (0x323438), c (0x60636a), c (0xf4f4f2), c (0xb6b8bb), c (0xffffff), c (0xff4b3e), c (0xcfd3d8), c (0xf0e6c8), c (0x9aa6b5), c (0xff8a5c), c (0xeeeeec), c (0x101012) } },
        { "midnight-city", "Midnight City", "Rain, windows and red beacons.", true, sceneCity, 0.65f, 0.82f, { c (0x0a0f1e), c (0x161d33), c (0x080c18), c (0x2d395c), c (0x516196), c (0xf0efff), c (0xb0b9db), c (0xffffff), c (0xffb347), c (0x5fd0ff), c (0xf2ec8c), c (0xd59cff), c (0xff5c7a), c (0xe6e4f0), c (0x10162a) } },
        { "cotton-sky", "Cotton Sky", "Soft clouds, soft colours.", false, sceneSky, 0.65f, 0.80f, { c (0xf3dfe6), c (0xfff7fa), c (0xffffff), c (0xefd3e0), c (0xb98fa6), c (0x3a2440), c (0x6a4f70), c (0x2a1630), c (0xc23a78), c (0x2a7a94), c (0x946400), c (0x7554b8), c (0xc22f2f), c (0xfffdfb), c (0x5a4166) } },
        // the second set
        { "summer-sky", "Summer Sky", "Huge clouds, tall grass, a road out of town.", false, sceneSummer, 0.68f, 0.82f, { c (0xd6e7f5), c (0xf3f8fc), c (0xffffff), c (0xcadcec), c (0x8a9fb2), c (0x16263b), c (0x3e536f), c (0x0d1726), c (0x1f66c2), c (0x1f7d4c), c (0x9a6200), c (0x7b52b8), c (0xc22f2f), c (0xfffdfb), c (0x364963) } },
        { "comet-night", "Comet Night", "A comet over a sleeping lake town.", true, sceneComet, 0.64f, 0.82f, { c (0x080817), c (0x11122c), c (0x05060f), c (0x262755), c (0x4c4e8a), c (0xe9eafb), c (0xb0b1e3), c (0xffffff), c (0xff9ad0), c (0x7fd4ff), c (0xffd79a), c (0xb9a6ff), c (0xff6a6a), c (0xe2e3f3), c (0x0b0b1e) } },
        { "sea-train", "Sea Train", "A train crossing still water at sunset.", true, sceneTrain, 0.72f, 0.84f, { c (0x0e0915), c (0x1c1429), c (0x09060e), c (0x382b50), c (0x655384), c (0xf0e9fb), c (0xc4b5de), c (0xffffff), c (0xffb27a), c (0x8fdcf0), c (0xffe49a), c (0xf0a0c8), c (0xff6a6a), c (0xe8e2f3), c (0x120d1c) } },
        { "snow-town", "Snow Town", "Warm windows and quiet snow at dusk.", true, sceneTown, 0.68f, 0.83f, { c (0x090a15), c (0x141629), c (0x06070e), c (0x2b2d50), c (0x535684), c (0xe9ebfb), c (0xb5b8de), c (0xffffff), c (0xffc46a), c (0x9fc4ff), c (0xffe9b0), c (0xf2a6b8), c (0xff6a6a), c (0xe2e4f3), c (0x0d0e1c) } },
        { "first-snow", "First Snow", "A cabin in the pines under a full moon.", true, sceneSnow, 0.69f, 0.83f, { c (0x080c17), c (0x11192c), c (0x05080f), c (0x253356), c (0x4b5e8b), c (0xe9effb), c (0xafbfe4), c (0xffffff), c (0xffb45e), c (0x9ad4ff), c (0xf4e6b0), c (0xb8b6ff), c (0xff6a6a), c (0xe2e7f3), c (0x0a101f) } },
        { "torii-dusk", "Torii Dusk", "A red gate standing in the bay.", true, sceneTorii, 0.70f, 0.83f, { c (0x16090f), c (0x2a131e), c (0x0e060a), c (0x52293c), c (0x865069), c (0xfbe9f2), c (0xe0b3c8), c (0xffffff), c (0xff7a5c), c (0xffd08a), c (0xf7e2b8), c (0xe29ac8), c (0xff5470), c (0xf3e2ea), c (0x1d0c14) } },
        { "sky-islands", "Sky Islands", "Waterfalls pouring into the clouds.", false, sceneIslands, 0.68f, 0.82f, { c (0xd7eaf4), c (0xf3f9fc), c (0xffffff), c (0xcce1eb), c (0x8ba4b1), c (0x162c3b), c (0x3e5b6f), c (0x0d1c26), c (0xc2482f), c (0x1a7466), c (0x8a6400), c (0x5f5cc0), c (0xc22f2f), c (0xfffdfb), c (0x365063) } },
        { "late-session", "Late Session", "Rain on the window, the cat on the sill.", true, sceneRoom, 0.68f, 0.83f, { c (0x130a14), c (0x241627), c (0x0c070d), c (0x482e4d), c (0x795780), c (0xf8e9fb), c (0xd5b8db), c (0xffffff), c (0xff9d6a), c (0x62f0c8), c (0xffd890), c (0xc8a0f0), c (0xff6a6a), c (0xf0e2f3), c (0x190e1b) } },
        { "fireworks", "Festival Night", "Fireworks over the river, lanterns below.", true, sceneFestival, 0.65f, 0.82f, { c (0x080917), c (0x11132c), c (0x05060f), c (0x252856), c (0x4b4f8b), c (0xe9ebfb), c (0xafb2e4), c (0xffffff), c (0xff7a52), c (0xffd76a), c (0xffeec0), c (0xa8a0ff), c (0xff6a6a), c (0xe2e4f3), c (0x0a0c1f) } },
        { "neon-alley", "Neon Alley", "Signs, puddles and a red umbrella.", true, sceneAlley, 0.67f, 0.83f, { c (0x110816), c (0x21122b), c (0x0b060f), c (0x422754), c (0x714e89), c (0xf4e9fb), c (0xceb1e2), c (0xffffff), c (0xff5fa8), c (0x54e0ff), c (0xffd24a), c (0xb48aff), c (0xff6a6a), c (0xece2f3), c (0x160b1e) } },
        { "koi-pond", "Koi Pond", "Koi gliding under the lily pads.", true, sceneKoi, 0.67f, 0.83f, { c (0x071718), c (0x0f2c2e), c (0x050f10), c (0x225558), c (0x488a8e), c (0xe9fafb), c (0xace3e7), c (0xffffff), c (0xff8248), c (0x8fe08a), c (0xffe0a8), c (0xff9ec4), c (0xff6a6a), c (0xe2f2f3), c (0x091e20) } },
        { "woodblock", "Woodblock Sea", "Printed waves rolling past a red sun.", false, sceneWoodblock, 0.70f, 0.82f, { c (0xf4ebd7), c (0xfcf9f3), c (0xffffff), c (0xebe2cc), c (0xb1a68b), c (0x16283b), c (0x3e556f), c (0x0d1926), c (0xbc3222), c (0x1f5f8c), c (0x8a6200), c (0x6a5a92), c (0xc22f2f), c (0xfffdfb), c (0x364b63) } },
        { "lanterns", "Lanterns", "Paper lanterns rising over a lake.", true, sceneLanterns, 0.65f, 0.82f, { c (0x0d0817), c (0x1b112c), c (0x09050f), c (0x372655), c (0x634c8a), c (0xf0e9fb), c (0xc3b0e3), c (0xffffff), c (0xffa548), c (0xff86b4), c (0xffe08a), c (0xb0a0ff), c (0xff6a6a), c (0xe8e2f3), c (0x120b1e) } },
        { "fireflies", "Fireflies", "A deep green forest after dark.", true, sceneFireflies, 0.66f, 0.82f, { c (0x081712), c (0x112c24), c (0x050f0c), c (0x255647), c (0x4b8b78), c (0xe9fbf6), c (0xafe4d4), c (0xffffff), c (0xd8f05a), c (0x5ce8c0), c (0xffe08a), c (0x9cc8ff), c (0xff6a6a), c (0xe2f3ee), c (0x0a1f18) } },
        { "spell-circle", "Spell Circle", "Turning runes that answer the sound.", true, sceneArcane, 0.62f, 0.81f, { c (0x0c0717), c (0x19102d), c (0x080510), c (0x332457), c (0x5e4a8d), c (0xefe9fb), c (0xbeaee5), c (0xffffff), c (0xffd074), c (0x7fe4ff), c (0xffeec4), c (0xff9ae0), c (0xff6a6a), c (0xe7e2f3), c (0x100a1f) } },
        { "event-horizon", "Event Horizon", "Light falling around a black hole.", true, sceneHole, 0.63f, 0.82f, { c (0x160d08), c (0x2b1b12), c (0x0f0906), c (0x533727), c (0x88634e), c (0xfbf0e9), c (0xe2c3b1), c (0xffffff), c (0xff9a48), c (0x8fb8ff), c (0xffe2b0), c (0xd8a0c0), c (0xff6a6a), c (0xf3e8e2), c (0x1e120b) } },
        { "twin-suns", "Twin Suns", "Two suns over endless dunes.", true, sceneSuns, 0.72f, 0.84f, { c (0x16090c), c (0x2a1319), c (0x0e0608), c (0x522933), c (0x86505e), c (0xfbe9ee), c (0xe0b3be), c (0xffffff), c (0xffa04e), c (0xffdf94), c (0xf8ecd0), c (0xf09ab0), c (0xff5a5a), c (0xf3e2e7), c (0x1d0c10) } },
        { "side-a", "Side A", "A record turning on a wooden deck.", true, sceneVinyl, 0.66f, 0.82f, { c (0x150d09), c (0x291a14), c (0x0e0906), c (0x50362b), c (0x846153), c (0xfbefe9), c (0xdec1b5), c (0xffffff), c (0xff6a45), c (0xf2c668), c (0xf6ead2), c (0xc0aa98), c (0xff4a5a), c (0xf3e7e2), c (0x1c110d) } },
        { "main-stage", "Main Stage", "Lasers over the crowd, moving with you.", true, sceneLasers, 0.62f, 0.81f, { c (0x0e0717), c (0x1c102d), c (0x090510), c (0x382457), c (0x644a8d), c (0xf0e9fb), c (0xc4aee5), c (0xffffff), c (0xff5ad8), c (0x48e6f0), c (0xffe070), c (0x9a90ff), c (0xff6a6a), c (0xe9e2f3), c (0x120a1f) } },
    };
    return all;
}
int themeIndex() { return current; }
void setTheme (int i) { current = juce::jlimit (0, (int) themes().size() - 1, i); }
int findTheme (const juce::String& id) { for (int i = 0; i < (int) themes().size(); ++i) if (id == themes()[(size_t) i].id) return i; return -1; }

juce::Colour srcColour (int s)
{
    using namespace tw;
    juce::Colour k;
    if (s >= srcEnv1 && s <= srcEnv3)        k = juce::Colour::fromHSV (0.985f + 0.03f * (float) (s - srcEnv1), 0.52f, 0.95f, 1.0f);
    else if (s >= srcLfo1 && s <= srcLfo4)   k = juce::Colour::fromHSV (0.20f + 0.055f * (float) (s - srcLfo1), 0.48f, 0.88f, 1.0f);
    else if (s >= srcMacro1 && s <= srcMacro4) k = juce::Colour::fromHSV (0.70f + 0.045f * (float) (s - srcMacro1), 0.35f, 0.97f, 1.0f);
    else                                     k = juce::Colour::fromHSV (0.12f, 0.42f, 0.93f, 1.0f);
    return theme().dark ? k : k.withMultipliedSaturation (1.6f).withMultipliedBrightness (0.58f);
}
juce::Font font (float size, bool bold)
{
    return juce::Font (juce::FontOptions ("Segoe UI", size * 1.12f, bold ? juce::Font::bold : juce::Font::plain));
}

void Look::refresh()
{
    const auto& t = th();
    setColour (juce::PopupMenu::backgroundColourId, t.panel);
    setColour (juce::PopupMenu::textColourId, t.text);
    setColour (juce::PopupMenu::headerTextColourId, t.dim);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, t.raised);
    setColour (juce::PopupMenu::highlightedTextColourId, t.foam);
    setColour (juce::TextEditor::backgroundColourId, t.well);
    setColour (juce::TextEditor::textColourId, t.text);
    setColour (juce::TextEditor::highlightColourId, t.copper.withAlpha (0.45f));
    setColour (juce::TextEditor::highlightedTextColourId, t.foam);
    setColour (juce::CaretComponent::caretColourId, t.copper);
    setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::ScrollBar::thumbColourId, t.line);
}
void Look::drawPopupMenuBackgroundWithOptions (juce::Graphics& g, int w, int h, const juce::PopupMenu::Options&)
{
    g.fillAll (th().panel);
    g.setColour (th().line);
    g.drawRect (0, 0, w, h);
}
void Look::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int start, int size, bool over, bool)
{
    auto r = (vertical ? juce::Rectangle<int> (x, start, w, size) : juce::Rectangle<int> (start, y, size, h)).toFloat().reduced (2.0f);
    g.setColour (th().line.withAlpha (over ? 1.0f : 0.7f));
    g.fillRoundedRectangle (r, juce::jmin (r.getWidth(), r.getHeight()) * 0.5f);
}
void Look::drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& e)
{
    g.setColour (HostKeys::typingIn (&e) || e.hasKeyboardFocus (true) ? th().copper : th().line);
    g.drawRoundedRectangle (juce::Rectangle<int> (w, h).toFloat().reduced (0.5f), 4.0f, 1.0f);
}
void Look::fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor&)
{
    g.setColour (th().well);
    g.fillRoundedRectangle (juce::Rectangle<int> (w, h).toFloat().reduced (0.5f), 4.0f);
}
// The caret follows typing rather than keyboard focus, which a host may keep for itself.
juce::CaretComponent* Look::createCaretComponent (juce::Component* box)
{
    struct Caret : juce::CaretComponent
    {
        explicit Caret (juce::Component* b) : CaretComponent (nullptr), owner (b) {}
        void paint (juce::Graphics& g) override { if (HostKeys::typingIn (owner) || (owner != nullptr && owner->hasKeyboardFocus (true))) CaretComponent::paint (g); }
        juce::Component* owner;
    };
    return new Caret (box);
}
void Look::drawCornerResizer (juce::Graphics& g, int w, int h, bool over, bool)
{
    g.setColour (th().dim.withAlpha (over ? 1.0f : 0.6f));
    for (float k : { 0.35f, 0.65f }) g.drawLine ((float) w * k, (float) h - 2.0f, (float) w - 2.0f, (float) h * k, 1.2f);
}
void panel (juce::Graphics& g, juce::Rectangle<float> r, bool live, bool solid)
{
    g.setColour (th().panel.withAlpha (solid ? 1.0f : theme().panelAlpha * (live ? 1.0f : theme().scene == sceneNone ? 0.6f : 0.85f)));
    g.fillRoundedRectangle (r, 9.0f);
}
void well (juce::Graphics& g, juce::Rectangle<float> r, bool solid)
{
    g.setColour (th().well.withAlpha (solid ? 1.0f : theme().wellAlpha));
    g.fillRoundedRectangle (r, 6.0f);
}
}
