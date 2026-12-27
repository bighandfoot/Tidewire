#include "SceneTools.h"
// Second page of backgrounds.
namespace ui::scenes
{
namespace
{
constexpr float tau = 6.2831853f;
juce::Rectangle<float> around (P c, float w, float h) { return juce::Rectangle<float> (w, h).withCentre (c); }
juce::PathStrokeType smooth (float w) { return juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); }

// ---- koi pond ----
void lilyPads (Graphics& g)
{
    for (int i = 0; i < 13; ++i)
    {
        const P c { 90 + 1080 * rnd (i, 203), 90 + 640 * rnd (i, 204) }; const float r = 30 + 30 * rnd (i, 205), turn = tau * rnd (i, 206); g.setColour (hex (0x03141a, 0.4f)); dot (g, c + P (5, 9), r);
        juce::Path pad; pad.addPieSegment (around (c, 2 * r, 2 * r), turn, turn + 5.8f, 0); g.setGradientFill (juce::ColourGradient (hex (0x7cc46a), c.x - r * 0.4f, c.y - r * 0.4f, hex (0x2c7050), c.x + r, c.y + r, true)); g.fillPath (pad);
        g.setColour (hex (0xc8f0a0, 0.25f)); for (int k = 1; k < 9; ++k) { const float a = turn + 5.8f * (float) k / 9 - tau / 4; g.drawLine (c.x, c.y, c.x + r * 0.85f * std::cos (a), c.y + r * 0.85f * std::sin (a), 1); }
        if (i % 4 == 0) for (int k = 0; k < 10; ++k) { const float a = tau * (float) k / 10; juce::Path leaf; leaf.addEllipse (-5, -20, 10, 20); g.setColour (hex (k % 2 ? 0xffc6de : 0xffa3c8)); g.fillPath (leaf, juce::AffineTransform::rotation (a).translated (c.x, c.y)); if (k == 9) { g.setColour (hex (0xffe08a)); dot (g, c, 5); } }
    }
}
void koiStill (Graphics& g)
{
    sky (g, { { 0, hex (0x0d4a4c) }, { 0.5, hex (0x0a3540) }, { 1, hex (0x061f2b) } }); glow (g, { 700, 260 }, 520, hex (0x3fb8a0), 0.25f);
    for (int i = 0; i < 46; ++i) { const float a = tau * (float) i / 46; const P c { 620 + 660 * std::cos (a), 400 + 430 * std::sin (a) }; g.setColour (hex (i % 3 ? 0x24363a : 0x2f464a)); g.fillEllipse (around (c, 90 + 60 * rnd (i, 201), 62 + 44 * rnd (i, 202))); g.setColour (hex (0x5f8078, 0.3f)); g.fillEllipse (around (c - P (8, 12), 44, 18)); }
}
void koiMoving (Graphics& g, float t, float level)
{
    for (int i = 0; i < 7; ++i)
    {
        auto at = [&] (float s) { const float a = s * (0.11f + 0.05f * rnd (i, 211)) * (i % 2 ? 1.0f : -1.0f) + tau * rnd (i, 212); return P (620 + (300 + 220 * rnd (i, 213)) * std::cos (a) + 60 * std::sin (a * 3), 400 + (150 + 150 * rnd (i, 214)) * std::sin (a) + 34 * std::sin (a * 2.3f + 1)); };
        const float size = 15 + 9 * rnd (i, 215); const Colour skin = hex (i % 3 == 0 ? 0xfff3e6 : i % 3 == 1 ? 0xff7a2e : 0xffb45a), patch = hex (i % 3 == 0 ? 0xff5a26 : 0xfff3e6);
        std::vector<P> spine; for (int k = 0; k < 15; ++k) { const P a = at (t - (float) k * 0.23f), d = a - at (t - (float) k * 0.23f - 0.05f); const float l = juce::jmax (0.001f, d.getDistanceFromOrigin()); spine.push_back (a + P (-d.y, d.x) / l * std::sin (t * 3.1f - (float) k * 0.55f + (float) i) * (float) k * 0.45f); }
        auto side = [&] (int k) { const P d = spine[(size_t) juce::jmax (0, k - 1)] - spine[(size_t) juce::jmin (14, k + 1)]; return P (-d.y, d.x) / juce::jmax (0.001f, d.getDistanceFromOrigin()); };
        auto width = [&] (int k) { const float u = (float) k / 12; return size * std::pow (juce::jmax (0.0f, std::sin (3.14159f * std::pow (juce::jmin (1.0f, 0.10f + 0.9f * u), 0.62f))), 0.8f) * (1 - 0.35f * u) + 0.8f; };
        juce::Path body; std::vector<P> rim; for (int k = 0; k <= 12; ++k) rim.push_back (spine[(size_t) k] + side (k) * width (k)); const P nose = spine[0] + (spine[0] - spine[1]) * 0.35f; rim.push_back (spine[12]); for (int k = 12; k >= 0; --k) rim.push_back (spine[(size_t) k] - side (k) * width (k)); rim.push_back (nose);
        body.startNewSubPath ((rim.back() + rim[0]) * 0.5f); for (size_t k = 0; k < rim.size(); ++k) body.quadraticTo (rim[k], (rim[k] + rim[(k + 1) % rim.size()]) * 0.5f); body.closeSubPath();
        auto fin = [&] (P root, P out, P along, float a) { juce::Path f; f.startNewSubPath (root); f.quadraticTo (root + out * 0.9f, root + out + along); f.quadraticTo (root + out * 0.35f + along * 0.9f, root + along * 0.55f); f.closeSubPath(); g.setColour (skin.brighter (0.3f).withAlpha (a)); g.fillPath (f); };
        g.setColour (hex (0x03141a, 0.35f)); g.fillPath (body, juce::AffineTransform::translation (9, 16)); const P back = spine[14] - spine[11], bs = side (12); const float flap = 1 + 0.12f * std::sin (t * 3.1f + (float) i);
        { juce::Path tail; const P b = spine[12]; tail.startNewSubPath (b + bs * 1.5f); tail.quadraticTo (b + back * 0.7f + bs * size * 0.5f, b + back * 1.9f + bs * size * 1.15f * flap); tail.quadraticTo (b + back * 1.25f + bs * size * 0.15f, b + back * 1.1f); tail.quadraticTo (b + back * 1.25f - bs * size * 0.15f, b + back * 1.9f - bs * size * 1.15f * flap); tail.quadraticTo (b + back * 0.7f - bs * size * 0.5f, b - bs * 1.5f); tail.closeSubPath(); g.setColour (skin.withAlpha (0.8f)); g.fillPath (tail); }
        { const P along = spine[6] - spine[3]; fin (spine[3] + side (3) * width (3) * 0.8f, side (3) * size * 1.05f * flap, along, 0.75f); fin (spine[3] - side (3) * width (3) * 0.8f, side (3) * -size * 1.05f * flap, along, 0.75f); }
        g.setColour (skin); g.fillPath (body);
        { Graphics::ScopedSaveState clip (g); g.reduceClipRegion (body); g.setColour (patch); for (int k = 0; k < 4; ++k) { const int at0 = 1 + k * 3; const P m = spine[(size_t) juce::jmin (12, at0)] + side (juce::jmin (12, at0)) * size * (rnd (i * 5 + k, 220) - 0.5f) * 1.2f; if (rnd (i * 5 + k, 221) > 0.25f) for (int b = 0; b < 3; ++b) dot (g, m + P (rnd (b + k * 3, 222 + i) - 0.5f, rnd (b + k * 3, 230 + i) - 0.5f) * size * 0.9f, size * (0.42f + 0.3f * rnd (b + k, 240 + i))); } }
        juce::Path ridgeLine; ridgeLine.startNewSubPath (spine[2]); for (int k = 3; k < 11; ++k) ridgeLine.lineTo (spine[(size_t) k]); g.setColour (hex (0xffffff, 0.28f)); g.strokePath (ridgeLine, smooth (size * 0.16f)); g.setColour (hex (0x1a1010)); for (float e : { 1.0f, -1.0f }) dot (g, spine[0] + side (0) * width (0) * 0.85f * e, size * 0.09f + 0.6f);
    }
    lilyPads (g);
    for (int i = 0; i < 9; ++i) { const float q = wrap (t * 0.16f + rnd (i, 217)); const int n = (int) (t * 0.16f + rnd (i, 217)); const P c { 100 + 1040 * rnd (n * 9 + i, 218), 80 + 640 * rnd (n * 9 + i, 219) }; for (int k = 0; k < 3; ++k) if (const float r = q * 90 - (float) k * 14; r > 0) { g.setColour (hex (0xd8fff0, (1 - q) * (0.35f + 0.4f * level))); g.drawEllipse (around (c, 2 * r, 1.7f * r), 1.4f); } }
}
// ---- black hole ----
const P hole { 760, 330 }; constexpr float holeSize = 118, holeTilt = -0.2f;
void holeDisc (Graphics& g, bool front)
{
    Graphics::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::rotation (holeTilt, hole.x, hole.y));
    for (int i = 0; i < 90; ++i) { const float q = (float) i / 90, w = 158 + 312 * q; juce::Path p; p.addCentredArc (hole.x, hole.y, w, w * 0.19f, 0, front ? tau / 4 : -tau / 4, front ? tau * 0.75f : tau / 4, true); g.setColour (Colour::fromHSV (0.12f - 0.095f * q, 0.18f + 0.74f * q, 1, (0.55f - 0.55f * q) * (0.7f + 0.3f * rnd (i, 225)))); g.strokePath (p, juce::PathStrokeType (5.2f)); }
}
void holeStill (Graphics& g)
{
    sky (g, { { 0, hex (0x040308) }, { 1, hex (0x0a0610) } }); stars (g, 700, 221, H); glow (g, { 250, 640 }, 420, hex (0x3a1f7a), 0.35f); glow (g, hole, 620, hex (0x8a3210), 0.5f); glow (g, hole, 330, hex (0xff8a2e), 0.4f); holeDisc (g, false);
    for (int k = 0; k < 16; ++k) { juce::Path arc; const float r = holeSize + 12 + (float) k * 3.2f; arc.addCentredArc (hole.x, hole.y, r, r - 1, holeTilt, -1.62f, 1.62f, true); g.setColour (hex (0xfff0d0).interpolatedWith (hex (0xff7a2a), (float) k / 15).withAlpha (0.6f * (1 - (float) k / 16))); g.strokePath (arc, juce::PathStrokeType (5)); }
    g.setColour (hex (0x000000)); dot (g, hole, holeSize + 8); g.setColour (hex (0xffe9c4, 0.25f)); g.drawEllipse (around (hole, 2 * holeSize + 17, 2 * holeSize + 17), 7); g.setColour (hex (0xfff4dc)); g.drawEllipse (around (hole, 2 * holeSize + 17, 2 * holeSize + 17), 2.2f); holeDisc (g, true);
}
void holeMoving (Graphics& g, float t, float level)
{
    { Graphics::ScopedSaveState holeDark (g); juce::Path around1; around1.addRectangle (0.0f, 0.0f, W, H); around1.addEllipse (around (hole, 2 * holeSize + 16, 2 * holeSize + 16)); around1.setUsingNonZeroWinding (false); g.reduceClipRegion (around1); glow (g, hole, 300 + 160 * level, hex (0xff9a3e), 0.10f + 0.4f * level); }
    Graphics::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::rotation (holeTilt, hole.x, hole.y));
    for (int i = 0; i < 130; ++i) // sparks with short trails, hidden while they pass behind the hole
    {
        const float q = rnd (i, 222), w = 162 + 300 * q, speed = 1.3f - 0.95f * q, a = tau * rnd (i, 223) + t * speed; const P c { hole.x + w * std::cos (a), hole.y + w * 0.19f * std::sin (a) }; if (std::sin (a) < 0 && c.getDistanceFrom (hole) < holeSize + 10) continue;
        juce::Path p; p.addCentredArc (hole.x, hole.y, w, w * 0.19f, 0, a + tau / 4 - 0.16f, a + tau / 4, true); g.setColour (hex (0xffe2b0, 0.5f * (1 - 0.7f * q))); g.strokePath (p, smooth (1.4f)); g.setColour (hex (0xfffaf0, 0.95f - 0.5f * q)); dot (g, c, 1.0f + 1.3f * rnd (i, 224) + level);
    }
}
// ---- first snow ----
void pine (Graphics& g, P foot, float h, Colour c, float snow, int seed) // drooping branches in tiers, snow lying on the lit side
{
    g.setColour (c.darker (0.5f)); g.fillRect (foot.x - h * 0.022f, foot.y - h * 0.12f, h * 0.044f, h * 0.14f); constexpr int tiers = 7;
    for (int k = 0; k < tiers; ++k)
    {
        const float u = (float) k / tiers, y = foot.y - h * (0.09f + 0.80f * u), w = h * 0.27f * std::pow (1 - u, 0.85f) * (0.9f + 0.2f * rnd (k, seed)), up = h * (0.24f - 0.05f * u); const float top = juce::jmax (foot.y - h, y - up);
        juce::Path p; p.startNewSubPath (foot.x, top); p.quadraticTo (foot.x + w * 0.32f, y - up * 0.35f, foot.x + w, y); for (int j = 4; j >= -4; --j) p.quadraticTo (foot.x + w * ((float) j + 0.5f) / 5, y + h * (0.012f + 0.022f * rnd (k * 9 + j, seed + 1)), foot.x + w * (float) j / 5, y - h * 0.004f); p.quadraticTo (foot.x - w * 0.32f, y - up * 0.35f, foot.x, top); p.closeSubPath();
        g.setGradientFill (juce::ColourGradient (c.brighter (0.18f), foot.x, top, c.darker (0.35f), foot.x, y + 6, false)); g.fillPath (p);
        if (snow > 0) { juce::Path s; s.startNewSubPath (foot.x, top); s.quadraticTo (foot.x + w * 0.3f, y - up * 0.36f, foot.x + w * 0.97f, y - 1); s.quadraticTo (foot.x + w * 0.45f, y - up * 0.12f, foot.x + w * 0.1f, y - up * 0.42f); s.quadraticTo (foot.x - w * 0.2f, y - up * 0.16f, foot.x - w * 0.75f, y - up * 0.07f); s.quadraticTo (foot.x - w * 0.26f, y - up * 0.4f, foot.x, top); s.closeSubPath(); g.setGradientFill (juce::ColourGradient (hex (0xffffff, snow), foot.x + w, top, hex (0x9fb6e6, snow), foot.x - w, y, false)); g.fillPath (s); }
    }
}
void snowStill (Graphics& g)
{
    sky (g, { { 0, hex (0x070f2c) }, { 0.45, hex (0x1b3168) }, { 0.72, hex (0x5a78b8) }, { 1, hex (0xb8cbec) } }, 0, 640); stars (g, 420, 271, 420); haze (g, { 420, 210 }, 620, 130, hex (0x6f8fe0), 0.28f); glow (g, { 930, 140 }, 330, hex (0xdfe9ff), 0.5f); g.setColour (hex (0xfdfcf2)); dot (g, { 930, 140 }, 50); g.setColour (hex (0xd6dcea, 0.7f)); dot (g, { 915, 128 }, 9); dot (g, { 945, 156 }, 13); dot (g, { 948, 122 }, 5);
    for (int k = 0; k < 3; ++k) // mountains with a lit and a shaded face
    { const float base = 520 + 45 * (float) k; for (int i = -1; i < 7; ++i) { const float x = (float) i * 215 + 120 * rnd (i + 9, 272 + k), h = (250 - 55 * (float) k) * (0.6f + 0.5f * rnd (i + 9, 276 + k)), w = h * 1.25f; const P top { x, base - h }; juce::Path m, lit; m.addTriangle (x - w, base + 40, x + w, base + 40, top.x, top.y); g.setGradientFill (juce::ColourGradient (hex (k == 0 ? 0x5d79b4 : k == 1 ? 0x45619c : 0x314a80), x, top.y, hex (k == 0 ? 0x9db4de : k == 1 ? 0x7f99cc : 0x6681b6), x, base + 40, false)); g.fillPath (m);
        lit.startNewSubPath (top); for (int j = 1; j <= 5; ++j) lit.lineTo (x + w * 0.62f * (float) j / 5, base - h + h * 0.62f * (float) j / 5); for (int j = 5; j > 0; --j) lit.lineTo (x + w * 0.10f * (float) j / 5 + (j % 2 ? 16.0f : -12.0f), base - h + h * (0.16f + 0.52f * (float) j / 5) * (j % 2 ? 1.0f : 0.88f)); lit.closeSubPath(); g.setColour (hex (0xeaf2ff, 0.75f - 0.15f * (float) k)); g.fillPath (lit); } haze (g, { 620, base + 40 }, 900, 70, hex (0xc4d6f6), 0.4f); }
    for (int i = 0; i < 44; ++i) pine (g, { (float) i * 29 - 10 + 12 * rnd (i, 280), 652 + 14 * rnd (i, 281) }, 80 + 60 * rnd (i, 282), hex (0x2a4478), 0.35f, 290 + i);
    juce::Path field; field.startNewSubPath (0, 662); field.cubicTo (300, 622, 520, 690, 760, 656); field.cubicTo (930, 634, 1090, 668, W, 640); field.lineTo (W, H); field.lineTo (0, H); field.closeSubPath(); g.setGradientFill (juce::ColourGradient (hex (0xd3e1f8), 0, 640, hex (0x8ea9dc), 0, H, false)); g.fillPath (field);
    const P c { 640, 668 }; haze (g, { c.x + 70, c.y + 26 }, 260, 60, hex (0xffb65a), 0.75f); // light from the windows on the snow
    g.setGradientFill (juce::ColourGradient (hex (0x4a2e34), c.x, c.y - 80, hex (0x2c1a24), c.x, c.y, false)); g.fillRect (c.x, c.y - 74, 168.0f, 76.0f); g.setColour (hex (0x1c1018, 0.5f)); for (int k = 1; k < 7; ++k) g.fillRect (c.x, c.y - 74 + 11 * (float) k, 168.0f, 1.6f);
    g.setColour (hex (0x33202a)); g.fillRect (c.x + 122, c.y - 158, 20.0f, 50.0f); juce::Path roof; roof.startNewSubPath (c.x - 26, c.y - 66); roof.quadraticTo (c.x - 16, c.y - 82, c.x + 6, c.y - 96); roof.lineTo (c.x + 70, c.y - 142); roof.quadraticTo (c.x + 84, c.y - 152, c.x + 98, c.y - 142); roof.lineTo (c.x + 164, c.y - 96); roof.quadraticTo (c.x + 186, c.y - 82, c.x + 194, c.y - 66); for (int k = 9; k >= 0; --k) roof.quadraticTo (c.x - 26 + 22 * ((float) k + 0.5f), c.y - 58 + 7 * rnd (k, 340), c.x - 26 + 22 * (float) k, c.y - 66); roof.closeSubPath(); g.setGradientFill (juce::ColourGradient (hex (0xffffff), c.x + 160, c.y - 150, hex (0x9fb6e8), c.x - 10, c.y - 66, false)); g.fillPath (roof); g.setColour (hex (0xf6faff)); g.fillRoundedRectangle (c.x + 117, c.y - 165, 30, 12, 5);
    g.setColour (hex (0x5a3626)); g.fillRect (c.x + 68, c.y - 50, 30.0f, 52.0f);
    for (int i = 0; i < 9; ++i) { static const float x[] = { 40, 150, 270, 400, 510, 880, 985, 1105, 1215 }; pine (g, { x[i], 735 + 26 * rnd (i, 341) }, 210 + 130 * rnd (i, 342), hex (0x14284f), 0.95f, 360 + i * 3); }
    juce::Path near; near.startNewSubPath (0, 748); near.cubicTo (260, 716, 480, 772, 700, 744); near.cubicTo (900, 720, 1080, 768, W, 734); near.lineTo (W, H); near.lineTo (0, H); near.closeSubPath(); g.setGradientFill (juce::ColourGradient (hex (0xf4f8ff), 0, 726, hex (0xa9c0ea), 0, H, false)); g.fillPath (near);
}
void snowMoving (Graphics& g, float t, float level)
{
    const float f = 0.8f + 0.1f * std::sin (t * 5) + 0.08f * std::sin (t * 8.3f); for (float x : { 656.0f, 754.0f }) { g.setGradientFill (juce::ColourGradient (hex (0xfff0b0, f), x + 16, 625, hex (0xffa43a, f), x + 16, 652, false)); g.fillRect (x, 620.0f, 34.0f, 28.0f); g.setColour (hex (0x3a2028)); g.fillRect (x + 16, 620.0f, 2.4f, 28.0f); g.fillRect (x, 633.0f, 34.0f, 2.4f); glow (g, { x + 17, 634 }, 90 + 80 * level, hex (0xffb040), 0.5f * f); }
    for (int i = 0; i < 9; ++i) { const float q = wrap (t * 0.07f + (float) i / 9); haze (g, { 772 + 90 * q * q + 9 * std::sin (t * 0.8f + 6 * q), 506 - 170 * q }, 14 + 42 * q, 12 + 34 * q, hex (0xdfe8fb), 0.45f * (1 - q) * juce::jmin (1.0f, q * 8)); }
    for (int i = 0; i < 190; ++i) { const float z = rnd (i, 281), y = wrap (rnd (i, 282) + t * (0.03f + 0.075f * z)) * (H + 20) - 10, x = wrap (rnd (i, 283) + 0.012f * std::sin (t * 0.7f + (float) i) + t * 0.006f) * W; g.setColour (hex (0xffffff, 0.35f + 0.6f * z)); dot (g, { x, y }, 0.9f + 2.6f * z * z); }
}
// ---- lanterns ----
void lanternStill (Graphics& g)
{
    sky (g, { { 0, hex (0x0e1034) }, { 0.5, hex (0x3a2060) }, { 0.76, hex (0xa8486a) }, { 0.8, hex (0xe08a5a) }, { 1, hex (0xe08a5a) } }, 0, 610); stars (g, 200, 291, 380); ridge (g, 600, 150, 292, hex (0x2a1a4a)); ridge (g, 640, 90, 293, hex (0x1b1236), 1.9f);
    sky (g, { { 0, hex (0x6a3560) }, { 0.3, hex (0x2c1a4a) }, { 1, hex (0x0c0a24) } }, 622, H); for (int i = 0; i < 130; ++i) { const float y = 626 + 170 * rnd (i, 294), x = W * rnd (i, 295); g.setColour (hex (0xffc07a, 0.22f)); g.drawLine (x, y, x + 16 + 50 * rnd (i, 296), y, 1.3f); }
}
void lanternMoving (Graphics& g, float t, float level)
{
    for (int i = 0; i < 32; ++i)
    {
        const float z = (float) i / 32, q = wrap (rnd (i, 297) + t * (0.007f + 0.017f * z)), s = 8 + 25 * z * z, y = 640 - q * 720, x = rnd (i, 298) * W + 26 * std::sin (t * 0.23f + (float) i * 1.7f), f = 0.85f + 0.15f * std::sin (t * 4.1f + (float) i * 2.3f); const P c { x, y };
        glow (g, c, s * 3.2f, hex (0xff9a3a), (0.42f + 0.4f * level) * f * juce::jmin (1.0f, q * 8)); juce::Path b; b.startNewSubPath (x - s * 0.56f, y + s * 0.7f); b.quadraticTo (x - s * 0.95f, y - s * 0.4f, x - s * 0.5f, y - s * 0.85f); b.quadraticTo (x, y - s * 1.1f, x + s * 0.5f, y - s * 0.85f); b.quadraticTo (x + s * 0.95f, y - s * 0.4f, x + s * 0.56f, y + s * 0.7f); b.closeSubPath();
        g.setGradientFill (juce::ColourGradient (hex (0xff7a2a, 0.95f), x, y - s, hex (0xffe9a0), x, y + s * 0.7f, false)); g.fillPath (b); g.setColour (hex (0x8a3010, 0.5f)); g.drawLine (x - s * 0.56f, y + s * 0.7f, x + s * 0.56f, y + s * 0.7f, 1.5f);
        g.setColour (hex (0xffa850, 0.2f * z)); g.fillEllipse (around ({ x, 640 + (640 - y) * 0.24f }, s * 1.2f, s * 0.5f));
    }
}
// ---- twin suns ----
void sunsStill (Graphics& g)
{
    sky (g, { { 0, hex (0x4a1f4e) }, { 0.35, hex (0xb8455a) }, { 0.62, hex (0xf5914a) }, { 0.75, hex (0xffd28a) }, { 1, hex (0xffd28a) } }); glow (g, { 520, 330 }, 420, hex (0xfff0b8), 0.6f); g.setColour (hex (0xfff6d6)); dot (g, { 520, 330 }, 92); glow (g, { 905, 205 }, 210, hex (0xff7a4a), 0.7f); g.setColour (hex (0xffb48a)); dot (g, { 905, 205 }, 46);
    for (int i = 0; i < 4; ++i) { const float x = 700 + (float) i * 120 + 60 * rnd (i, 331), h = 70 + 80 * rnd (i, 332), w = 60 + 50 * rnd (i, 333); juce::Path m; m.startNewSubPath (x - w, 600); m.lineTo (x - w * 0.7f, 590 - h); m.lineTo (x + w * 0.6f, 586 - h); m.lineTo (x + w, 600); m.closeSubPath(); g.setColour (hex (0xb0503e)); g.fillPath (m); }
    const juce::uint32 lit[] = { 0xe08a4a, 0xc96a3a, 0xa04a34, 0x6e2f30 }, dark[] = { 0xc46a3e, 0x9a4430, 0x6c2e2a, 0x3c1a24 };
    for (int k = 0; k < 4; ++k) { juce::Path d; const float y = 560 + 62 * (float) k; auto top = [&] (float x) { return y + 34 * std::sin (x * 0.0045f + (float) k * 2.2f) + 18 * std::sin (x * 0.011f + (float) k * 1.1f); }; d.startNewSubPath (0, H); for (float x = 0; x <= W + 10; x += 10) d.lineTo (x, top (x)); d.lineTo (W, H); d.closeSubPath(); g.setGradientFill (juce::ColourGradient (hex (lit[k]), 0, y - 40, hex (dark[k]), 0, y + 150, false)); g.fillPath (d);
        for (int j = 1; j < 9; ++j) { juce::Path r; for (float x = 0; x <= W + 10; x += 12) { const float yy = top (x) + (float) j * 11 + 3 * std::sin (x * 0.03f + (float) j); x == 0 ? r.startNewSubPath (x, yy) : r.lineTo (x, yy); } g.setColour (hex (0x2a0f1a, 0.09f)); g.strokePath (r, juce::PathStrokeType (1.6f)); } }
}
void sunsMoving (Graphics& g, float t, float level)
{
    glow (g, { 520, 330 }, 190 + 130 * level, hex (0xffffff), 0.25f + 0.45f * level);
    for (int i = 0; i < 130; ++i) { const float z = rnd (i, 334), x = wrap (rnd (i, 335) + t * (0.05f + 0.13f * z)) * (W + 80) - 40, y = 470 + 330 * rnd (i, 336) + 9 * std::sin (t * 1.4f + (float) i); g.setColour (hex (0xffe2b0, (0.15f + 0.4f * z) * (0.7f + 0.6f * level))); g.drawLine (x, y, x + 8 + 24 * z, y - 1, 1.2f); }
}
// ---- firefly forest ----
void fireflyStill (Graphics& g)
{
    sky (g, { { 0, hex (0x06181c) }, { 0.5, hex (0x0f3a36) }, { 0.8, hex (0x1c5a48) }, { 1, hex (0x08201a) } }); glow (g, { 640, 330 }, 460, hex (0x8fe8b8), 0.38f);
    for (int layer = 0; layer < 3; ++layer) for (int i = 0; i < 17 - layer * 3; ++i)
    {
        const int s = 340 + layer * 12; const float x = rnd (i, s) * W, w = (9 + 14 * rnd (i, s + 1)) * (1 + 0.8f * (float) layer), lean = 26 * (rnd (i, s + 2) - 0.5f); g.setColour (hex (layer == 0 ? 0x1f5548 : layer == 1 ? 0x113a33 : 0x06201d)); juce::Path p; p.startNewSubPath (x - w * 0.42f + lean, 0); p.lineTo (x + w * 0.42f + lean, 0); p.lineTo (x + w * 0.5f, 700); p.quadraticTo (x + w * 0.7f, 760, x + w * 1.5f, H); p.lineTo (x - w * 1.5f, H); p.quadraticTo (x - w * 0.7f, 760, x - w * 0.5f, 700); p.closeSubPath(); g.fillPath (p);
        for (int k = 0; k < 3; ++k) { const float y = 90 + 330 * rnd (i * 3 + k, s + 3), d = rnd (i * 3 + k, s + 4) > 0.5f ? 1.0f : -1.0f; juce::Path b; b.startNewSubPath (x + lean * (1 - y / 700), y); b.quadraticTo (x + d * 40, y - 12, x + d * (70 + 50 * rnd (i, s + 5)), y - 55); g.strokePath (b, smooth (w * 0.22f)); }
    }
    for (int i = 0; i < 260; ++i) { const float x = rnd (i, 380) * W, h = 26 + 62 * rnd (i, 381); juce::Path b; b.startNewSubPath (x - 3, H); b.quadraticTo (x, H - h * 0.6f, x + 26 * (rnd (i, 382) - 0.5f), H - h); b.quadraticTo (x + 4, H - h * 0.5f, x + 4, H); b.closeSubPath(); g.setColour (hex (i % 3 ? 0x04160f : 0x0d3a2a)); g.fillPath (b); }
}
void fireflyMoving (Graphics& g, float t, float level)
{
    for (int i = 0; i < 4; ++i) { const float x = wrap (rnd (i, 383) + t * 0.004f) * (W + 700) - 350; haze (g, { x, 620 + 40 * (float) i }, 520, 80, hex (0xbfeedd), 0.2f); }
    for (int i = 0; i < 64; ++i)
    {
        const float a = t * (0.09f + 0.15f * rnd (i, 384)) + tau * rnd (i, 385), blink = std::pow (0.5f + 0.5f * std::sin (t * (0.7f + 0.9f * rnd (i, 386)) + tau * rnd (i, 387)), 2.0f) * (0.75f + 0.5f * level); const P c { W * rnd (i, 388) + 70 * std::cos (a) + 24 * std::sin (a * 2.7f), 170 + 590 * rnd (i, 389) + 44 * std::sin (a * 1.6f) }; const Colour k = hex (i % 5 == 0 ? 0x8affd0 : 0xe8ff7a);
        g.setColour (k.withAlpha (juce::jmin (1.0f, 0.10f * blink))); dot (g, c, 17); g.setColour (k.withAlpha (juce::jmin (1.0f, 0.22f * blink))); dot (g, c, 8); g.setColour (k.withAlpha (juce::jmin (1.0f, blink))); dot (g, c, 2.5f);
    }
}
// ---- vinyl ----
const P spindle { 690, 420 };
void vinylStill (Graphics& g)
{
    sky (g, { { 0, hex (0x3a1f16) }, { 1, hex (0x1a0d0a) } }); for (int i = 0; i < 80; ++i) { const float y = (float) i * 10 + 5 * rnd (i, 401); juce::Path p; p.startNewSubPath (0, y); for (float x = 0; x <= W; x += 40) p.lineTo (x, y + 5 * std::sin (x * 0.006f + (float) i * 0.3f)); g.setColour (hex (rnd (i, 402) > 0.5f ? 0x5a3020 : 0x140806, 0.35f)); g.strokePath (p, juce::PathStrokeType (1.5f + 3 * rnd (i, 403))); }
    g.setColour (hex (0x000000, 0.4f)); dot (g, spindle + P (10, 16), 402); g.setColour (hex (0x0b0a0b)); dot (g, spindle, 400);
    for (int i = 0; i < 118; ++i) { const float r = 142 + 2.12f * (float) i; g.setColour (hex (0xffffff, i % 23 == 0 ? 0.0f : 0.045f + 0.05f * rnd (i, 404))); g.drawEllipse (around (spindle, 2 * r, 2 * r), 0.9f); }
}
void vinylMoving (Graphics& g, float t, float level)
{
    const float a = t * 3.49f; // 33 1/3
    { Graphics::ScopedSaveState s (g); juce::Path disc; disc.addEllipse (around (spindle, 796, 796)); disc.addEllipse (around (spindle, 270, 270)); disc.setUsingNonZeroWinding (false); g.reduceClipRegion (disc);
      for (float base : { 0.7f, 0.7f + tau / 2 }) for (int k = 0; k < 7; ++k) { const float w = 0.34f - 0.045f * (float) k, c = base + 0.03f * std::sin (a); juce::Path p; p.addPieSegment (around (spindle, 800, 800), c - w, c + w, 0.3f); g.setColour (hex (k % 2 ? 0xffc8a0 : 0xbfd8ff, 0.035f + 0.045f * level)); g.fillPath (p); } }
    g.setColour (hex (0xff5a36)); dot (g, spindle, 132); g.setColour (hex (0xffc24a)); g.drawEllipse (around (spindle, 236, 236), 5); { Graphics::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::rotation (a, spindle.x, spindle.y)); g.setColour (hex (0x2a0d08)); g.setFont (juce::Font (juce::FontOptions ("Segoe UI", 34, juce::Font::bold))); g.drawText ("TIDEWIRE", 570, 338, 240, 40, juce::Justification::centred, false); g.setFont (juce::Font (juce::FontOptions ("Segoe UI", 17, juce::Font::plain))); g.drawText ("SIDE A   33 RPM", 570, 462, 240, 24, juce::Justification::centred, false); }
    g.setColour (hex (0xe8e0d8)); dot (g, spindle, 8); const float swing = 0.03f * std::sin (t * 0.12f); juce::Path arm; arm.startNewSubPath (1150, 96); arm.lineTo (1122, 430); arm.lineTo (1010, 610); { Graphics::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::rotation (swing + 0.002f * std::sin (a * 2), 1150, 96)); g.setColour (hex (0x000000, 0.35f)); g.strokePath (arm, smooth (13), juce::AffineTransform::translation (8, 12)); g.setColour (hex (0xd8d4cf)); g.strokePath (arm, smooth (10)); g.setColour (hex (0x2a2a2c)); juce::Path head; head.addRoundedRectangle (-15, -28, 30, 56, 5); g.fillPath (head, juce::AffineTransform::rotation (0.56f).translated (1003, 622)); } g.setColour (hex (0x57504c)); dot (g, { 1150, 96 }, 34); g.setColour (hex (0xb8b0a8)); dot (g, { 1150, 96 }, 20);
}
// ---- laser show ----
void laserStill (Graphics& g)
{
    sky (g, { { 0, hex (0x05040c) }, { 0.7, hex (0x150a2e) }, { 1, hex (0x2a0f4a) } }); g.setColour (hex (0x1b1830)); g.fillRect (0, 60, (int) W, 12); for (int i = 0; i < 32; ++i) { g.setColour (hex (0x2c2848)); g.drawLine ((float) i * 40, 60, (float) i * 40 + 20, 72, 2); g.drawLine ((float) i * 40 + 20, 72, (float) i * 40 + 40, 60, 2); }
}
void laserMoving (Graphics& g, float t, float level)
{
    const float beat = 0.35f + 0.65f * level;
    for (int k = 0; k < 6; ++k)
    {
        const P from { 110 + 204 * (float) k, 70 }; const Colour c = Colour::fromHSV (0.5f + 0.085f * (float) k + 0.03f * std::sin (t * 0.2f + (float) k), 0.72f, 1, 1); const float mid = 0.5f * std::sin (t * (0.4f + 0.07f * (float) k) + (float) k);
        for (int j = -4; j <= 4; ++j) { const float a = mid + (float) j * (0.09f + 0.05f * std::sin (t * 0.6f + (float) k)); const P to = from + P (std::sin (a), std::cos (a)) * 940; g.setColour (c.withAlpha (0.10f * beat)); g.drawLine ({ from, to }, 7); g.setColour (c.withAlpha (0.65f * beat)); g.drawLine ({ from, to }, 1.4f); }
        glow (g, from, 70, c, 0.8f * beat);
    }
    for (int i = 0; i < 5; ++i) haze (g, { wrap (rnd (i, 411) + t * 0.01f) * (W + 600) - 300, 330 + 90 * (float) i }, 520, 90, hex (0xcaa8ff), 0.13f);
    for (int row = 0; row < 2; ++row) for (int i = 0; i < 30; ++i) { const int s = i + row * 40; const float x = (float) i * 43 + 20 * rnd (s, 412) + (row ? -16.0f : 0.0f), hop = (6 + 26 * level) * std::abs (std::sin (t * 4.4f + rnd (s, 413))), y = 700 + 48 * (float) row + 22 * rnd (s, 414) - hop; g.setColour (hex (row ? 0x040309 : 0x120a26)); dot (g, { x, y }, 15); g.fillRoundedRectangle (x - 23, y + 13, 46, 130, 16); if (rnd (s, 415) > 0.55f) { g.drawLine (x - 17, y + 24, x - 25, y - 38, 8); g.drawLine (x + 17, y + 24, x + 27, y - 36, 8); } }
}
}
Painter painterB (int scene)
{
    switch (scene) { case sceneKoi: return { koiStill, koiMoving }; case sceneHole: return { holeStill, holeMoving }; case sceneSnow: return { snowStill, snowMoving };
                     case sceneLanterns: return { lanternStill, lanternMoving }; case sceneSuns: return { sunsStill, sunsMoving }; case sceneFireflies: return { fireflyStill, fireflyMoving }; case sceneVinyl: return { vinylStill, vinylMoving }; case sceneLasers: return { laserStill, laserMoving }; default: return { nullptr, nullptr }; }
}
}
