#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Params.h"
#include "Scenes.h"

// Tidewire's looks. Every theme is a palette plus a drawn background; the first two are the plain ones.
namespace ui
{
struct Palette
{
    juce::Colour back, panel, well, raised, line, text, dim, foam, copper, glass, straw, stone, warn; // copper = main accent, glass, straw and stone = the others
    juce::Colour ivory { 0xffdcd3c0 }, ebony { 0xff17211f }; // piano keys
};
struct Theme { const char *id, *name, *about; bool dark; int scene; float panelAlpha, wellAlpha; Palette colours; }; // see-through panels let the background show
constexpr float sceneDim = 0.32f; // every background is toned down by this much behind the controls
const std::vector<Theme>& themes();
int themeIndex();
void setTheme (int);
int findTheme (const juce::String& id); // -1 when there is none
inline const Theme& theme() { return themes()[(size_t) themeIndex()]; }
inline const Palette& th() { return theme().colours; }
juce::Colour srcColour (int modSrc);
juce::Font font (float size, bool bold = false);

class Look : public juce::LookAndFeel_V4
{
public:
    Look() { refresh(); }
    void refresh();
    juce::Font getPopupMenuFont() override { return font (14.0f); }
    juce::Font getLabelFont (juce::Label& l) override { return l.getFont(); }
    void drawPopupMenuBackgroundWithOptions (juce::Graphics&, int, int, const juce::PopupMenu::Options&) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int, int, int, int, bool, int, int, bool, bool) override;
    void drawTextEditorOutline (juce::Graphics&, int, int, juce::TextEditor&) override;
    void fillTextEditorBackground (juce::Graphics&, int, int, juce::TextEditor&) override;
    juce::CaretComponent* createCaretComponent (juce::Component*) override;
    void drawCornerResizer (juce::Graphics&, int, int, bool, bool) override;
};

void panel (juce::Graphics&, juce::Rectangle<float>, bool live = true, bool solid = false);
void well (juce::Graphics&, juce::Rectangle<float>, bool solid = false);
}
