#pragma once
#include <vector>
#include "Patch.h"
namespace tw
{
struct PresetMod { int src, dst; float amount; bool bipolar; int aux; }; // aux may be left out (srcNone)
struct PresetLfo { int lfo; std::vector<LfoPoint> points; };
struct Preset
{
    const char* name; const char* category;
    std::vector<std::pair<int, float>> values; // real units; everything not listed is at its default
    std::vector<PresetMod> mods;
    std::vector<PresetLfo> lfos;
    std::vector<int> fxOrder; // empty = default order, otherwise all NumFx effects
    std::vector<const char*> macroNames; // up to 4; missing ones show as "Macro N"
};
const std::vector<Preset>& factoryPresets(); // [0] is always "Init"
}
