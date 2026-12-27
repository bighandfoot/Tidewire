#pragma once
// Brushes shared by the drawn backgrounds (Scenes*.cpp).
#include "Scenes.h"
namespace ui::scenes
{
constexpr float W = 1240, H = 800; using P = juce::Point<float>; using juce::Colour; using juce::Graphics;
inline Colour hex (juce::uint32 rgb, float a = 1) { return Colour (0xff000000u | rgb).withAlpha (juce::jlimit (0.0f, 1.0f, a)); }
inline float rnd (int i, int k) { juce::uint32 h = (juce::uint32) i * 374761393u + (juce::uint32) k * 668265263u + 1274126177u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffffff) / 16777216.0f; } // the same picture every time
inline float wrap (float x) { return x - std::floor (x); }
inline void sky (Graphics& g, std::initializer_list<std::pair<double, Colour>> stops, float top = 0, float bottom = H)
{
    juce::ColourGradient f (stops.begin()->second, 0, top, (stops.end() - 1)->second, 0, bottom, false); for (auto& s : stops) f.addColour (s.first, s.second);
    g.setGradientFill (f); g.fillRect (0.0f, top, W, bottom - top);
}
inline void glow (Graphics& g, P c, float r, Colour col, float a)
{
    juce::ColourGradient f (col.withAlpha (juce::jlimit (0.0f, 1.0f, a)), c.x, c.y, col.withAlpha (0.0f), c.x + r, c.y, true); f.addColour (0.45, col.withAlpha (juce::jlimit (0.0f, 1.0f, a) * 0.35f));
    g.setGradientFill (f); g.fillEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (c));
}
inline void dot (Graphics& g, P c, float r) { g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r); }
inline void stars (Graphics& g, int n, int seed, float bottom, float strength = 1)
{ for (int i = 0; i < n; ++i) { const float s = rnd (i, seed + 2); g.setColour (hex (0xffffff, (0.2f + 0.7f * s * s) * strength)); dot (g, { rnd (i, seed) * W, rnd (i, seed + 1) * bottom }, 0.5f + 1.1f * s * s * s); } }
inline void ridge (Graphics& g, float base, float height, int seed, Colour col, float rough = 1) // a line of hills
{
    juce::Path p; p.startNewSubPath (0, H);
    for (float x = 0; x <= W + 8; x += 8) { float y = 0; for (int k = 1; k <= 6; ++k) y += std::sin (x * 0.0021f * (float) (k * k) * rough + rnd (k, seed) * 6.28f) / (float) k; p.lineTo (x, base - height * (0.5f + 0.25f * y)); }
    p.lineTo (W, H); p.closeSubPath(); g.setColour (col); g.fillPath (p);
}

inline void haze (Graphics& g, P c, float rx, float ry, Colour col, float a) { Graphics::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::scale (1, ry / rx, c.x, c.y)); glow (g, c, rx, col, a); } // a soft flat glow
inline juce::PathStrokeType brush (float w) { return juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); }
struct Painter { void (*still) (Graphics&); void (*moving) (Graphics&, float t, float level); };
Painter painterB (int scene); // ScenesB.cpp, nulls when it is not one of its own
Painter painterC (int scene); // ScenesC.cpp
}
