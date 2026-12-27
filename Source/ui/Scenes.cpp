#include "SceneTools.h"
namespace ui
{
namespace
{
using namespace scenes;
// ---- neon grid ----
constexpr float horizon = 452;
void gridStill (Graphics& g)
{
    sky (g, { { 0, hex (0x0c0420) }, { 0.45, hex (0x3b0b5c) }, { 0.85, hex (0xb01e78) }, { 1, hex (0xff6f61) } }, 0, horizon); stars (g, 150, 11, 260, 0.8f);
    const P c { 760, 330 }; const float r = 210; glow (g, c, 420, hex (0xff3d9a), 0.55f);
    { Graphics::ScopedSaveState s (g); juce::Path cut; for (int i = 0; i < 9; ++i) { const float y = c.y - r + 2 * r * (float) i / 9; cut.addRectangle (c.x - r, y, 2 * r, 2 * r / 9 - (float) i * 2.1f); } g.reduceClipRegion (cut);
      g.setGradientFill (juce::ColourGradient (hex (0xffe066), c.x, c.y - r, hex (0xff2e88), c.x, c.y + r * 0.7f, false)); dot (g, c, r); }
    ridge (g, horizon + 6, 70, 5, hex (0x1b0838), 2.2f); g.setColour (hex (0x060010)); sky (g, { { 0, hex (0x2a0a4a) }, { 0.3, hex (0x14052a) }, { 1, hex (0x0a0218) } }, horizon, H);
    glow (g, { 760, horizon }, 380, hex (0xff3d9a), 0.28f);
}
void gridMoving (Graphics& g, float t, float level)
{
    glow (g, { 760, 330 }, 330 + 60 * level, hex (0xff6fae), 0.12f + 0.4f * level);
    Graphics::ScopedSaveState s (g); g.reduceClipRegion (0, (int) horizon, (int) W, (int) (H - horizon)); const Colour c = hex (0x35e0ff);
    for (int i = -26; i <= 26; ++i) { g.setColour (c.withAlpha (0.32f + 0.35f * level)); g.drawLine (760 + (float) i * 14, horizon, 760 + (float) i * 150, H, 1.2f); }
    for (int i = 0; i < 15; ++i) { const float z = ((float) i + wrap (t * 0.55f)) / 15, y = horizon + (H - horizon) * std::pow (z, 2.4f); g.setColour (c.withAlpha ((0.12f + 0.6f * z) * (0.65f + 0.35f * level))); g.fillRect (0.0f, y, W, 0.8f + 1.6f * z); }
}
// ---- deep space ----
void planetRing (Graphics& g, P c, bool front) // the half behind the planet first, the half in front afterwards
{
    Graphics::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::rotation (-0.35f, c.x, c.y)); g.reduceClipRegion (juce::Rectangle<float> (c.x - 260, front ? c.y : c.y - 90, 520, 90).toNearestInt());
    for (int i = 0; i < 9; ++i) { const float w = 330 + (float) i * 16; g.setColour (hex (i % 3 == 1 ? 0x8f7bd8 : 0xe8c9a0, 0.5f - 0.035f * (float) i)); g.drawEllipse (juce::Rectangle<float> (w, w * 0.2f).withCentre (c), 5.5f); }
}
void spaceStill (Graphics& g)
{
    sky (g, { { 0, hex (0x05060f) }, { 0.6, hex (0x0a0e22) }, { 1, hex (0x070815) } });
    glow (g, { 300, 260 }, 430, hex (0x5b2bb8), 0.5f); glow (g, { 520, 420 }, 360, hex (0xb83a8f), 0.32f); glow (g, { 160, 560 }, 330, hex (0x1f6fc0), 0.4f); glow (g, { 700, 120 }, 300, hex (0x2a53b8), 0.35f); glow (g, { 1120, 640 }, 380, hex (0x6a2fb0), 0.35f);
    stars (g, 620, 21, H); const P c { 985, 300 }; glow (g, c, 240, hex (0x8fa8ff), 0.35f); planetRing (g, c, false);
    g.setGradientFill (juce::ColourGradient (hex (0xffd9a8), c.x - 70, c.y - 80, hex (0x2c1c4a), c.x + 75, c.y + 85, true)); dot (g, c, 118);
    { Graphics::ScopedSaveState s (g); juce::Path disc; disc.addEllipse (c.x - 118, c.y - 118, 236, 236); g.reduceClipRegion (disc); g.addTransform (juce::AffineTransform::rotation (-0.35f, c.x, c.y));
      for (int i = 0; i < 9; ++i) { g.setColour (hex (i % 2 ? 0x7a4a6a : 0xffe9c8, 0.16f)); g.fillRect (c.x - 140, c.y - 112 + (float) i * 25 + 8 * rnd (i, 7), 280.0f, 7 + 11 * rnd (i, 8)); }
      g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, c.x - 60, c.y - 40, hex (0x05060f, 0.85f), c.x + 120, c.y + 50, false)); g.fillRect (c.x - 160, c.y - 160, 320.0f, 320.0f); }
    planetRing (g, c, true);
}
void spaceMoving (Graphics& g, float t, float level)
{
    glow (g, { 420, 340 }, 420, hex (0xc26bff), 0.05f + 0.3f * level);
    for (int i = 0; i < 46; ++i) { const float a = 0.5f + 0.5f * std::sin (t * (0.5f + 1.6f * rnd (i, 33)) + 6.28f * rnd (i, 34)); g.setColour (hex (i % 4 == 0 ? 0xffd9a8 : 0xdfe6ff, a * a)); const P c { wrap (rnd (i, 31) + t * 0.0006f) * W, rnd (i, 32) * H }; dot (g, c, 1.0f + 1.4f * rnd (i, 35)); }
    const float cycle = wrap (t / 9.0f) * 9.0f; const int n = (int) (t / 9.0f); // now and then a shooting star
    if (cycle < 0.9f) { const P a { 150 + 800 * rnd (n, 36), 60 + 300 * rnd (n, 37) }, b = a + P (420 * cycle, 150 * cycle); g.setGradientFill (juce::ColourGradient (juce::Colours::transparentWhite, a.x, a.y, hex (0xffffff, 0.9f - cycle), b.x, b.y, false)); g.drawLine ({ b - P (150, 53.6f) * juce::jmin (1.0f, cycle * 3), b }, 2.0f); }
}
// ---- northern lights ----
void auroraStill (Graphics& g) { sky (g, { { 0, hex (0x030a18) }, { 0.5, hex (0x07283a) }, { 0.8, hex (0x0d4a4e) }, { 1, hex (0x0a2a30) } }); stars (g, 320, 41, 520); }
void auroraMoving (Graphics& g, float t, float level)
{
    const juce::uint32 low[] = { 0x38ffa0, 0x2fe0d0, 0x9a6bff }, high[] = { 0x1a7dff, 0x7a4dff, 0xff5fc0 };
    for (int k = 0; k < 3; ++k)
    {
        const float base = 300 + (float) k * 95, tall = 250 + 40 * (float) k + 90 * level; juce::Path p; std::vector<P> top;
        for (float x = -10; x <= W + 20; x += 20)
        {
            const float q = x * 0.0042f + (float) k * 2.1f, y = base + 62 * std::sin (q + t * 0.13f) + 30 * std::sin (q * 2.3f - t * 0.21f) + 12 * std::sin (q * 5.1f + t * 0.4f);
            x < 0 ? p.startNewSubPath (x, y) : p.lineTo (x, y); top.push_back ({ x, y - tall * (0.65f + 0.35f * std::sin (q * 3.7f + t * 0.3f)) });
        }
        for (auto i = top.rbegin(); i != top.rend(); ++i) p.lineTo (*i);
        p.closeSubPath(); juce::ColourGradient f (hex (high[k], 0), 0, base - tall - 40, hex (low[k], 0.05f), 0, base + 80, false); f.addColour (0.55, hex (high[k], 0.16f + 0.15f * level)); f.addColour (0.82, hex (low[k], 0.42f + 0.35f * level)); g.setGradientFill (f); g.fillPath (p);
    }
    ridge (g, 640, 170, 43, hex (0x06222b), 1.4f); ridge (g, 725, 130, 47, hex (0x03141b), 2.0f);
}
// ---- acid rain ----
void rainStill (Graphics& g)
{
    sky (g, { { 0, hex (0x060a03) }, { 0.7, hex (0x0e1a06) }, { 1, hex (0x1c3306) } }); glow (g, { 620, 860 }, 620, hex (0xa6f03c), 0.3f); glow (g, { 1050, 120 }, 300, hex (0x3cd98a), 0.14f);
    const float r = 26, dx = r * 1.732f, dy = r * 1.5f; g.setColour (hex (0xb6f03c, 0.075f)); // honeycomb
    for (int row = 0; (float) row * dy < H + r; ++row) for (int col = 0; (float) col * dx < W + dx; ++col) { juce::Path p; p.addPolygon ({ (float) col * dx + (row % 2 ? dx / 2 : 0), (float) row * dy }, 6, r - 1.5f, 0); g.strokePath (p, juce::PathStrokeType (1)); }
}
void rainMoving (Graphics& g, float t, float level)
{
    for (int i = 0; i < 74; ++i)
    {
        const float speed = 0.16f + 0.4f * rnd (i, 52), y = wrap (rnd (i, 53) + t * speed) * (H + 220) - 60, x = ((float) i + rnd (i, 54)) * W / 74, len = 50 + 130 * speed, a = (0.2f + 0.55f * rnd (i, 55)) * (0.75f + 0.5f * level); const Colour c = hex (i % 7 == 0 ? 0x3cffb0 : 0xb6f03c);
        g.setGradientFill (juce::ColourGradient (c.withAlpha (0.0f), x, y - len, c.withAlpha (juce::jmin (1.0f, a)), x, y, false)); g.fillRect (x, y - len, 1.8f, len); g.setColour (hex (0xf4ffd0, a)); dot (g, { x + 0.9f, y }, 1.8f);
        if (const float s = wrap (rnd (i, 56) + t * speed * 2); s < 0.35f) { g.setColour (c.withAlpha ((0.35f - s) * (0.8f + level))); g.drawEllipse (juce::Rectangle<float> (70 * s + 3, 18 * s + 1).withCentre ({ x, 788 - 20 * rnd (i, 57) }), 1); }
    }
    glow (g, { 620, 860 }, 520, hex (0xb6f03c), 0.32f * level);
}
// ---- abyss ----
void abyssStill (Graphics& g)
{
    sky (g, { { 0, hex (0x0f6a94) }, { 0.28, hex (0x0a4166) }, { 0.65, hex (0x051d36) }, { 1, hex (0x020a16) } });
    for (int i = 0; i < 9; ++i) { const float x = 60 + (float) i * 150 + 70 * rnd (i, 61), w = 22 + 50 * rnd (i, 62); juce::Path p; p.addQuadrilateral (x, 0, x + w, 0, x + w * 3 - 120, 640, x - w - 160, 640); g.setGradientFill (juce::ColourGradient (hex (0x9fe8ff, 0.2f), 0, 0, hex (0x9fe8ff, 0), 0, 620, false)); g.fillPath (p); }
    ridge (g, 790, 110, 63, hex (0x020c18), 2.6f);
}
void jelly (Graphics& g, P c, float r, float t, Colour col, float a)
{
    const float beat = 0.5f + 0.5f * std::sin (t * 1.7f), w = r * (1.0f - 0.14f * beat), h = r * (0.85f + 0.16f * beat); glow (g, c, r * 2.6f, col, 0.35f * a);
    for (int k = 0; k < 9; ++k) { juce::Path p; const float x = c.x + w * (-0.8f + 0.2f * (float) k); p.startNewSubPath (x, c.y); const float len = r * (1.8f + 1.5f * rnd (k, 65)); for (int j = 1; j <= 8; ++j) p.lineTo (x + r * 0.14f * (float) j * 0.5f * std::sin (t * 1.3f - (float) j * 0.7f + (float) k), c.y + len * (float) j / 8); g.setColour (col.withAlpha (0.4f * a)); g.strokePath (p, juce::PathStrokeType (1.3f)); }
    juce::Path bell; bell.startNewSubPath (c.x - w, c.y); bell.cubicTo (c.x - w * 1.05f, c.y - h * 1.25f, c.x + w * 1.05f, c.y - h * 1.25f, c.x + w, c.y);
    for (int k = 5; k >= 0; --k) bell.quadraticTo (c.x - w + w * 2 * ((float) k + 0.5f) / 6, c.y + r * 0.13f, c.x - w + w * 2 * (float) k / 6, c.y);
    bell.closeSubPath(); g.setGradientFill (juce::ColourGradient (hex (0xffffff, 0.75f * a), c.x, c.y - h, col.withAlpha (0.22f * a), c.x, c.y + r * 0.1f, false)); g.fillPath (bell); g.setColour (col.brighter (0.6f).withAlpha (0.7f * a)); g.strokePath (bell, juce::PathStrokeType (1.2f));
}
void abyssMoving (Graphics& g, float t, float level)
{
    const float a = 0.75f + 0.25f * level;
    jelly (g, { 905 + 26 * std::sin (t * 0.13f), 200 + 34 * std::sin (t * 0.21f) }, 88, t, hex (0x3fd0ff), a); jelly (g, { 420 + 30 * std::sin (t * 0.11f + 2), 360 + 30 * std::sin (t * 0.17f + 1) }, 56, t + 1.3f, hex (0xff8fd8), a); jelly (g, { 1140 + 16 * std::sin (t * 0.15f + 4), 560 + 26 * std::sin (t * 0.19f + 3) }, 42, t + 2.1f, hex (0x6ff0c8), a);
    for (int i = 0; i < 42; ++i) { const float q = wrap (rnd (i, 67) + t * (0.018f + 0.045f * rnd (i, 68))), y = H - q * (H + 30), x = rnd (i, 69) * W + 9 * std::sin (t * 1.2f + (float) i), r = 1.2f + 4.2f * rnd (i, 70) * rnd (i, 71); g.setColour (hex (0xcdf4ff, 0.55f)); g.drawEllipse (x - r, y - r, 2 * r, 2 * r, 1); }
    for (int i = 0; i < 26; ++i) { const float s = 0.5f + 0.5f * std::sin (t * 0.9f + 6.28f * rnd (i, 72)); g.setColour (hex (0x6ff0c8, s * (0.4f + 0.6f * level))); dot (g, { rnd (i, 73) * W, 480 + 310 * rnd (i, 74) }, 1.8f); }
}
// ---- ember ----
void emberStill (Graphics& g)
{
    sky (g, { { 0, hex (0x0d0706) }, { 0.45, hex (0x2b0f0a) }, { 0.8, hex (0x7a2410) }, { 1, hex (0xd2501a) } }); glow (g, { 820, 300 }, 420, hex (0xff6a1f), 0.4f);
    juce::Path v; v.startNewSubPath (330, H); v.cubicTo (560, 640, 690, 420, 765, 262); v.lineTo (790, 276); v.lineTo (822, 268); v.lineTo (850, 280); v.lineTo (882, 260); v.cubicTo (960, 430, 1080, 650, 1330, H); v.closeSubPath();
    g.setGradientFill (juce::ColourGradient (hex (0x35130c), 820, 270, hex (0x0b0403), 820, 700, false)); g.fillPath (v);
    for (int k = 0; k < 4; ++k) { juce::Path l; P q { 795 + (float) k * 22, 274 }; l.startNewSubPath (q); for (int j = 0; j < 14; ++j) { q += P ((rnd (j, 80 + k) - 0.5f) * 40 + ((float) k - 1.5f) * 9, 15 + 14 * rnd (j, 90 + k)); l.lineTo (q); } g.setColour (hex (0xff5a14, 0.28f)); g.strokePath (l, juce::PathStrokeType (9, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (hex (0xffc04d, 0.95f)); g.strokePath (l, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    ridge (g, 760, 90, 77, hex (0x080302), 3.0f);
}
void emberMoving (Graphics& g, float t, float level)
{
    glow (g, { 822, 262 }, 170 + 130 * level, hex (0xffa040), 0.4f + 0.1f * std::sin (t * 2.3f) + 0.4f * level);
    for (int i = 0; i < 80; ++i)
    {
        const float q = wrap (rnd (i, 82) + t * (0.03f + 0.09f * rnd (i, 83))), from = i % 3 == 0 ? 822.0f : rnd (i, 84) * W, start = i % 3 == 0 ? 262.0f : H, y = start - q * (start + 40), x = from + (rnd (i, 85) - 0.5f) * 420 * q + 16 * std::sin (t * 1.1f + (float) i);
        const float a = (1 - q) * (0.55f + 0.45f * std::sin (t * 7 + (float) i * 1.7f)) * (0.8f + 0.5f * level); g.setColour (hex (0xff6a1f, a * 0.35f)); dot (g, { x, y }, 4.5f); g.setColour (hex (0xffd27a, a)); dot (g, { x, y }, 1.1f + 1.3f * rnd (i, 86));
    }
}
// ---- sakura ----
void blossom (Graphics& g, P c, float r, float turn, float a)
{ for (int k = 0; k < 5; ++k) { const float q = turn + (float) k * 1.2566f; g.setColour (hex (k % 2 ? 0xffc4dc : 0xffa9cb, a)); dot (g, c + P (std::cos (q), std::sin (q)) * r * 0.62f, r * 0.52f); } g.setColour (hex (0xe8457f, a)); dot (g, c, r * 0.24f); }
void branch (Graphics& g, P from, float angle, float len, float w, int depth, int seed)
{
    const P to = from + P (std::cos (angle), std::sin (angle)) * len; g.setColour (hex (0x2a0f1e)); g.drawLine ({ from, to }, w); dot (g, to, w * 0.42f);
    if (depth > 0) { branch (g, to, angle - 0.28f - 0.4f * rnd (seed, 91), len * 0.78f, w * 0.66f, depth - 1, seed * 2 + 1); branch (g, to, angle + 0.24f + 0.45f * rnd (seed, 92), len * 0.72f, w * 0.6f, depth - 1, seed * 2 + 2); }
    if (depth < 4) for (int i = 0; i < 4; ++i) blossom (g, from + (to - from) * rnd (seed, 93 + i) + P (rnd (seed, 97 + i) - 0.5f, rnd (seed, 101 + i) - 0.5f) * 34, 6 + 7 * rnd (seed, 105 + i), rnd (seed, 109 + i) * 6, 0.95f);
}
void sakuraStill (Graphics& g)
{
    sky (g, { { 0, hex (0x2a1238) }, { 0.45, hex (0x7a2f63) }, { 0.8, hex (0xe07a92) }, { 1, hex (0xffc3a0) } }); stars (g, 120, 111, 260, 0.7f); glow (g, { 470, 250 }, 330, hex (0xffe3d0), 0.45f); g.setColour (hex (0xfff1e2)); dot (g, { 470, 250 }, 112);
    for (int i = 0; i < 6; ++i) { g.setColour (hex (0xe8c4b8, 0.35f)); dot (g, { 420 + 95 * rnd (i, 112), 200 + 100 * rnd (i, 113) }, 8 + 15 * rnd (i, 114)); }
    ridge (g, 700, 150, 115, hex (0x6a2a55, 0.75f)); ridge (g, 770, 120, 117, hex (0x3a1534), 1.7f); branch (g, { 1260, 90 }, 2.85f, 170, 17, 5, 3); branch (g, { 1250, 560 }, 3.5f, 110, 11, 4, 9); branch (g, { -20, 640 }, -0.5f, 100, 11, 4, 5);
}
void sakuraMoving (Graphics& g, float t, float level)
{
    glow (g, { 470, 250 }, 240, hex (0xfff1e2), 0.35f * level);
    for (int i = 0; i < 52; ++i)
    {
        const float q = wrap (rnd (i, 121) + t * (0.02f + 0.035f * rnd (i, 122))), x = wrap (rnd (i, 123) - q * 0.5f + 0.02f * std::sin (t * 0.8f + (float) i)) * (W + 40) - 20, y = q * (H + 40) - 20, s = 5 + 6 * rnd (i, 124), flip = std::cos (t * (0.8f + rnd (i, 125)) + (float) i);
        juce::Path p; p.startNewSubPath (0, -s); p.quadraticTo (s * 0.9f * flip, -s * 0.2f, 0, s); p.quadraticTo (-s * 0.6f, 0, 0, -s); g.setColour (hex (i % 3 ? 0xffb3cf : 0xffd9e6, 0.9f)); g.fillPath (p, juce::AffineTransform::rotation (t * 0.5f + (float) i).translated (x, y));
    }
}
// ---- pulsar ----
void pulsarStill (Graphics& g) { sky (g, { { 0, hex (0x0d0d0f) }, { 1, hex (0x050506) } }); }
void pulsarMoving (Graphics& g, float t, float level)
{
    for (int k = 0; k < 27; ++k) // far to near, each line hides the ones behind it
    {
        const float base = 78 + (float) k * 27; juce::Path p; p.startNewSubPath (-4, base);
        for (float x = 0; x <= W + 10; x += 10)
        {
            const float d = (x - 640) / 330, env = std::exp (-d * d * 1.4f), q = x * 0.021f + (float) k * 1.9f;
            const float wave = std::abs (std::sin (q + t * 0.5f) + 0.8f * std::sin (q * 2.17f - t * 0.83f + (float) k) + 0.5f * std::sin (q * 4.3f + t * 1.4f)); p.lineTo (x, base - env * wave * (16 + 34 * level) - 1.2f * std::sin (q * 3 + t));
        }
        auto fill = p; fill.lineTo (W + 10, base + 40); fill.lineTo (-4, base + 40); fill.closeSubPath(); g.setColour (hex (0x09090a)); g.fillPath (fill); g.setColour (k == 13 ? hex (0xff4b3e, 0.95f) : hex (0xe6e8ea, 0.22f + 0.5f * (float) k / 27)); g.strokePath (p, juce::PathStrokeType (k == 13 ? 2.0f : 1.3f));
    }
}
// ---- midnight city ----
void towers (Graphics& g, int seed, float base, float tall, float width, Colour wall, float lit)
{
    int n = 0; for (float x = -20; x < W; ++n)
    {
        const float w = width * (0.6f + 0.9f * rnd (n, seed)), h = tall * (0.35f + 0.65f * rnd (n, seed + 1)); g.setColour (wall); g.fillRect (x, base - h, w, h + 200); if (rnd (n, seed + 2) > 0.6f) g.fillRect (x + w * 0.5f - 1.5f, base - h - 34, 3.0f, 36.0f);
        for (float yy = base - h + 10; yy < base + 60; yy += 13) for (float xx = x + 7; xx < x + w - 9; xx += 11) if (const float r = rnd ((int) (xx * 7 + yy * 131), seed + 3); r < lit) { g.setColour (hex (r < lit * 0.2f ? 0x7fd8ff : r < lit * 0.75f ? 0xffd08a : 0xff9ac0, 0.35f + 0.6f * rnd ((int) (xx * 13 + yy), seed + 4))); g.fillRect (xx, yy, 5.0f, 7.0f); }
        x += w + 3;
    }
}
void cityStill (Graphics& g)
{
    sky (g, { { 0, hex (0x070a1c) }, { 0.5, hex (0x1d1a4a) }, { 0.85, hex (0x6a2f6e) }, { 1, hex (0xc2567a) } }); stars (g, 140, 131, 300, 0.7f); glow (g, { 620, 640 }, 620, hex (0xff7aa8), 0.35f); g.setColour (hex (0xfdf3d8, 0.95f)); dot (g, { 1010, 120 }, 42); glow (g, { 1010, 120 }, 170, hex (0xfdf3d8), 0.35f);
    towers (g, 140, 560, 380, 74, hex (0x241f52), 0.2f); towers (g, 150, 660, 360, 92, hex (0x14153a), 0.34f); towers (g, 160, 770, 300, 116, hex (0x080a1c), 0.42f);
}
void cityMoving (Graphics& g, float t, float level)
{
    for (int i = 0; i < 60; ++i) { const float a = std::sin (t * (0.25f + 0.5f * rnd (i, 171)) + 6.28f * rnd (i, 172)); if (a > 0.1f) { g.setColour (hex (i % 3 ? 0xffd08a : 0x7fd8ff, a * (0.6f + 0.4f * level))); g.fillRect (rnd (i, 173) * W, 470 + 320 * rnd (i, 174), 5.0f, 7.0f); } }
    for (int i = 0; i < 5; ++i) { const float a = std::max (0.0f, std::sin (t * 2.1f + (float) i * 1.4f)); const P c { 120 + 245 * (float) i, 230 + 90 * rnd (i, 175) }; g.setColour (hex (0xff4060, a)); dot (g, c, 2.4f); glow (g, c, 22, hex (0xff4060), 0.5f * a); }
    for (int i = 0; i < 110; ++i) { const float y = wrap (rnd (i, 176) + t * (0.9f + 0.5f * rnd (i, 177))) * (H + 60) - 40, x = wrap (rnd (i, 178) - t * 0.02f) * (W + 40) - y * 0.1f; g.setColour (hex (0xbfd4ff, 0.14f + 0.2f * rnd (i, 179))); g.drawLine (x, y, x - 3.4f, y + 26, 1.0f); }
    glow (g, { 620, 760 }, 560, hex (0xff5fa0), 0.35f * level);
}
// ---- cotton sky, the light one ----
void cloud (Graphics& g, P c, float s, float a, int seed)
{ for (int i = 0; i < 11; ++i) { const float q = -1 + 2 * (float) i / 10, r = s * (0.24f + 0.26f * (1 - q * q) + 0.08f * rnd (i, seed)); const P at { c.x + q * s, c.y - r * 0.35f }; g.setGradientFill (juce::ColourGradient (hex (0xffffff, a), at.x, at.y - r, hex (0xffd9e8, a * 0.6f), at.x, at.y + r, false)); dot (g, at, r); } }
void cottonStill (Graphics& g) { sky (g, { { 0, hex (0xa9c8f5) }, { 0.45, hex (0xd9c8f2) }, { 0.8, hex (0xffd3de) }, { 1, hex (0xffe8cf) } }); glow (g, { 880, 180 }, 420, hex (0xfff6d8), 0.9f); g.setColour (hex (0xfffbea)); dot (g, { 880, 180 }, 74); }
void cottonMoving (Graphics& g, float t, float level)
{
    glow (g, { 880, 180 }, 260, hex (0xffffff), 0.5f * level);
    for (int i = 0; i < 8; ++i) cloud (g, { wrap (rnd (i, 191) + t * (0.0022f + 0.0035f * rnd (i, 192))) * (W + 500) - 250, 90 + 95 * (float) i }, 90 + 80 * rnd (i, 193), 0.72f, 200 + i);
}
}

void drawStill (Graphics& g, int scene)
{
    switch (scene) { case sceneGrid: gridStill (g); break; case sceneSpace: spaceStill (g); break; case sceneAurora: auroraStill (g); break; case sceneRain: rainStill (g); break; case sceneAbyss: abyssStill (g); break; case sceneEmber: emberStill (g); break;
                     case sceneSakura: sakuraStill (g); break; case scenePulsar: pulsarStill (g); break; case sceneCity: cityStill (g); break; case sceneSky: cottonStill (g); break;
                     default: for (auto p : { painterB (scene), painterC (scene) }) if (p.still != nullptr) p.still (g); break; }
}
void drawMoving (Graphics& g, int scene, double seconds, float level)
{
    const float t = (float) std::fmod (seconds, 7200.0); level = juce::jlimit (0.0f, 1.0f, level);
    switch (scene) { case sceneGrid: gridMoving (g, t, level); break; case sceneSpace: spaceMoving (g, t, level); break; case sceneAurora: auroraMoving (g, t, level); break; case sceneRain: rainMoving (g, t, level); break; case sceneAbyss: abyssMoving (g, t, level); break; case sceneEmber: emberMoving (g, t, level); break;
                     case sceneSakura: sakuraMoving (g, t, level); break; case scenePulsar: pulsarMoving (g, t, level); break; case sceneCity: cityMoving (g, t, level); break; case sceneSky: cottonMoving (g, t, level); break;
                     default: for (auto p : { painterB (scene), painterC (scene) }) if (p.moving != nullptr) p.moving (g, t, level); break; }
}
void Backdrop::paint (Graphics& g, int scene, double seconds, float level)
{
    if (scene == sceneNone) { still = {}; shown = -1; return; }
    const float now = juce::jlimit (0.5f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (shown != scene || std::abs (now - scale) > 0.01f)
    {
        shown = scene; scale = now; still = juce::Image (juce::Image::RGB, juce::roundToInt (W * scale), juce::roundToInt (H * scale), true);
        Graphics s (still); s.addTransform (juce::AffineTransform::scale (scale)); drawStill (s, scene);
    }
    g.drawImage (still, juce::Rectangle<float> (W, H)); drawMoving (g, scene, seconds, level);
}
}
