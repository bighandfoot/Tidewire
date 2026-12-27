#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
namespace ui
{
// The drawn backgrounds. Everything is laid out on the 1240 x 800 window and made by code, so it stays sharp at any size.
enum SceneId { sceneNone, sceneGrid, sceneSpace, sceneAurora, sceneRain, sceneAbyss, sceneEmber, sceneSakura, scenePulsar, sceneCity, sceneSky,
               sceneKoi, sceneHole, sceneSnow, sceneLanterns, sceneSuns, sceneFireflies, sceneVinyl, sceneLasers,
               sceneSummer, sceneComet, sceneTrain, sceneTown, sceneAlley, sceneTorii, sceneIslands, sceneArcane, sceneWoodblock, sceneFestival, sceneRoom, NumScenes };
void drawStill  (juce::Graphics&, int scene);                                // the part that never changes, painted once and kept
void drawMoving (juce::Graphics&, int scene, double seconds, float level);   // level 0..1 follows the sound coming out

class Backdrop
{
public:
    void paint (juce::Graphics&, int scene, double seconds, float level);
private:
    juce::Image still; int shown = -1; float scale = 0;
};
}
