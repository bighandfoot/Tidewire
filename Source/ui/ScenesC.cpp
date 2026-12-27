#include "SceneTools.h"
// Third set: big skies, dusk light and quiet places, painted the way background art in animated films is. All compositions are our own.
namespace ui::scenes
{
namespace
{
constexpr float tau = 6.2831853f;
juce::Rectangle<float> around (P c, float w, float h) { return juce::Rectangle<float> (w, h).withCentre (c); }
juce::Font japanese (float size) { return juce::Font (juce::FontOptions ("Yu Gothic UI", size, juce::Font::bold)); }

// Heaped cloud: many round puffs, each with a shaded, a middle and a sunlit part. sun = where the light comes from.
void cumulus (Graphics& g, P base, float w, float h, int seed, Colour lit, Colour mid, Colour shade, P sun = { -0.5f, -0.8f }, int n = 90)
{
    struct Puff { P c; float r, up; }; std::vector<Puff> puffs; const float size = juce::jlimit (0.62f, 1.0f, std::sqrt (110.0f / (float) n));
    for (int i = 0; i < n; ++i)
    {
        const float x = 2 * rnd (i, seed) - 1, dome = std::pow (juce::jmax (0.0f, 1 - x * x), 0.75f) * (0.62f + 0.38f * std::sin (x * 5.3f + (float) seed) * std::sin (x * 2.1f + 0.7f * (float) seed)), v = std::pow (rnd (i, seed + 1), 0.75f) * dome;
        puffs.push_back ({ { base.x + x * w, base.y - v * h }, juce::jmin (w, h * 1.6f) * (0.10f + 0.12f * rnd (i, seed + 2)) * (1.12f - 0.5f * v) * (0.55f + 0.45f * (1 - std::abs (x))) * size, v });
    }
    for (int i = 0; i < n / 3; ++i) { auto p = puffs[(size_t) i * 3]; p.c.y = base.y - (base.y - p.c.y) * 0.72f; p.c.x = base.x + (p.c.x - base.x) * 0.85f; p.r *= 1.7f; p.up *= 0.8f; puffs.push_back (p); } // inner mass, so no sky shows through
    std::sort (puffs.begin(), puffs.end(), [] (auto& a, auto& b) { return a.up > b.up; });
    for (auto& p : puffs)
    {
        const float low = juce::jlimit (0.0f, 1.0f, 1 - p.up * 1.7f); const Colour m = lit.interpolatedWith (mid, 0.35f + 0.65f * low), s = m.interpolatedWith (mid.interpolatedWith (shade, 0.2f + 0.7f * low), 0.62f), l = m.interpolatedWith (lit.interpolatedWith (mid, 0.8f * low), 0.8f);
        g.setGradientFill (juce::ColourGradient (m, p.c.x + sun.x * p.r, p.c.y + sun.y * p.r, s, p.c.x - sun.x * p.r * 0.8f, p.c.y - sun.y * p.r * 0.8f, false)); dot (g, p.c, p.r);
        g.setGradientFill (juce::ColourGradient (l, p.c.x + sun.x * p.r, p.c.y + sun.y * p.r, l.withAlpha (0.0f), p.c.x - sun.x * p.r * 0.35f, p.c.y - sun.y * p.r * 0.35f, false)); dot (g, p.c + sun * (p.r * 0.10f), p.r * 0.9f);
    }
}
void wisp (Graphics& g, P c, float w, int seed, Colour k, float a) { for (int i = 0; i < 9; ++i) haze (g, c + P ((rnd (i, seed) - 0.5f) * w * 1.7f, (rnd (i, seed + 1) - 0.5f) * w * 0.2f), w * (0.3f + 0.35f * rnd (i, seed + 2)), w * (0.07f + 0.07f * rnd (i, seed + 3)), k, a); } // thin drifting cloud
void streaks (Graphics& g, int n, int seed, float top, float bottom, Colour c, float a) { for (int i = 0; i < n; ++i) haze (g, { W * rnd (i, seed), top + (bottom - top) * rnd (i, seed + 1) }, 130 + 260 * rnd (i, seed + 2), 5 + 13 * rnd (i, seed + 3), c, a * (0.5f + 0.5f * rnd (i, seed + 4))); }
// Paints something above the water line, then its mirror image below it.
template <typename F> void mirrored (Graphics& g, float line, float squash, Colour tint, float tintAmount, F&& above)
{
    juce::Image img (juce::Image::RGB, (int) W, (int) line, true); { juce::Graphics s (img); above (s); } g.drawImageAt (img, 0, 0); Graphics::ScopedSaveState s (g); g.reduceClipRegion (0, (int) line, (int) W, (int) (H - line));
    g.drawImageTransformed (img, juce::AffineTransform::scale (1, -squash).translated (0, line + line * squash)); g.setColour (tint.withAlpha (tintAmount)); g.fillRect (0.0f, line, W, H - line);
}
void ripples (Graphics& g, int n, int seed, float line, float t, Colour c, float a, float end = H)
{
    for (int i = 0; i < n; ++i) { const float z = rnd (i, seed), y = line + 3 + (end - line - 3) * z * z, w = 14 + 110 * z, x = rnd (i, seed + 1) * W + 12 * std::sin (t * 0.5f + (float) i), on = 0.5f + 0.5f * std::sin (t * (0.6f + rnd (i, seed + 2)) + tau * rnd (i, seed + 3)); g.setColour (c.withAlpha (juce::jlimit (0.0f, 1.0f, a * on))); g.fillRoundedRectangle (x - w / 2, y, w, 1.0f + 1.4f * z, 1); }
}
void bird (Graphics& g, P c, float s, float flap, Colour k) { juce::Path p; p.startNewSubPath (c.x - s, c.y - s * 0.45f * flap); p.quadraticTo (c.x - s * 0.4f, c.y - s * 0.35f * flap - s * 0.1f, c.x, c.y); p.quadraticTo (c.x + s * 0.4f, c.y - s * 0.35f * flap - s * 0.1f, c.x + s, c.y - s * 0.45f * flap); g.setColour (k); g.strokePath (p, brush (s * 0.16f)); }
void pole (Graphics& g, P foot, float h, Colour c, float snow = 0)
{
    const float w = h * 0.022f; g.setColour (c); juce::Path p; p.addQuadrilateral (foot.x - w * 0.6f, foot.y, foot.x + w * 0.6f, foot.y, foot.x + w * 0.4f, foot.y - h, foot.x - w * 0.4f, foot.y - h); g.fillPath (p);
    for (float y : { 0.93f, 0.84f }) { g.fillRect (foot.x - h * 0.15f, foot.y - h * y, h * 0.30f, h * 0.014f); for (float x : { -0.14f, -0.08f, 0.08f, 0.14f }) g.fillRect (foot.x + h * x - h * 0.006f, foot.y - h * y - h * 0.024f, h * 0.012f, h * 0.026f); if (snow > 0) { g.setColour (hex (0xf2f6ff, snow)); g.fillRoundedRectangle (foot.x - h * 0.15f, foot.y - h * y - h * 0.012f, h * 0.30f, h * 0.014f, h * 0.006f); g.setColour (c); } }
    g.fillRoundedRectangle (foot.x + w * 0.6f, foot.y - h * 0.76f, h * 0.055f, h * 0.10f, h * 0.012f); g.fillRect (foot.x, foot.y - h * 0.68f, h * 0.05f, h * 0.012f);
}
void wire (Graphics& g, P a, P b, float sag, Colour c, float w) { juce::Path p; p.startNewSubPath (a); p.quadraticTo ((a + b) * 0.5f + P (0, sag), b); g.setColour (c); g.strokePath (p, juce::PathStrokeType (w)); }

// ---- summer sky ----
void summerStill (Graphics& g)
{
    sky (g, { { 0, hex (0x083f9c) }, { 0.45, hex (0x1f7fdc) }, { 0.8, hex (0x7cc6f4) }, { 1, hex (0xd9f1fb) } }, 0, 690); streaks (g, 16, 501, 40, 240, hex (0xffffff), 0.45f); glow (g, { 250, 90 }, 520, hex (0xffffff), 0.45f);
    const Colour lit = hex (0xffffff), mid = hex (0xc4dff6), shade = hex (0x7ea9da); cumulus (g, { 1050, 650 }, 330, 300, 511, lit, mid, shade); cumulus (g, { 130, 660 }, 330, 250, 521, lit, mid, shade); cumulus (g, { 640, 660 }, 400, 560, 531, lit, mid, shade, { -0.5f, -0.8f }, 330); cumulus (g, { 860, 672 }, 260, 190, 541, lit, mid, shade); cumulus (g, { 370, 676 }, 240, 130, 551, lit, mid, shade);
    haze (g, { 620, 680 }, 900, 90, hex (0xeaf7ff), 0.75f); ridge (g, 700, 90, 561, hex (0x5f98c8)); ridge (g, 730, 80, 562, hex (0x3f7f8f), 1.6f);
    juce::Path hill; hill.startNewSubPath (0, 742); hill.cubicTo (320, 690, 700, 760, 960, 712); hill.cubicTo (1080, 690, 1180, 700, W, 690); hill.lineTo (W, H); hill.lineTo (0, H); hill.closeSubPath(); g.setGradientFill (juce::ColourGradient (hex (0x7fcf5a), 0, 690, hex (0x1f6a44), 0, H, false)); g.fillPath (hill);
    const P a { 1120, 722 }, b { 905, 728 }, c { 770, 734 }; const Colour k = hex (0x20304a); for (float y : { 0.93f, 0.84f }) for (float x : { -0.14f, 0.14f }) { const P pa = a + P (x * 560, -y * 560), pb = b + P (x * 300, -y * 300), pc = c + P (x * 170, -y * 170); wire (g, pa, { 1300, pa.y - 90 }, 20, k, 2); wire (g, pa, pb, 34, k, 1.6f); wire (g, pb, pc, 16, k, 1.1f); wire (g, pc, { 560, 640 - 40 * y }, 9, k, 0.7f); } pole (g, c, 170, k); pole (g, b, 300, k); pole (g, a, 560, k);
}
void summerMoving (Graphics& g, float t, float level)
{
    for (int i = 0; i < 3; ++i) wisp (g, { wrap (rnd (i, 571) + t * (0.0016f + 0.001f * (float) i)) * (W + 500) - 250, 90 + 70 * (float) i }, 150 + 40 * (float) i, 572 + i * 5, hex (0xffffff), 0.35f);
    glow (g, { 250, 90 }, 200 + 160 * level, hex (0xffffff), 0.35f + 0.4f * level); for (int i = 1; i < 6; ++i) { const P c = P (250, 90) + P (0.86f, 0.5f) * (120.0f * (float) i + 30 * (float) (i * i % 5)); g.setColour (hex (i % 2 ? 0xfff2c0 : 0xc0ffe8, 0.07f + 0.12f * level)); dot (g, c, 14 + 11 * (float) (i * 7 % 5)); }
    for (int i = 0; i < 6; ++i) bird (g, { wrap (0.2f + t * 0.011f + 0.024f * (float) i) * (W + 100) - 50, 330 + 22 * rnd (i, 581) + 14 * std::sin (t * 0.5f + (float) i) }, 11, std::sin (t * 5 + (float) i * 1.4f), hex (0x2a4a78));
    for (int i = 0; i < 260; ++i) { const float x = rnd (i, 582) * W, y = 742 + 56 * rnd (i, 583), h = 14 + 24 * (y - 740) / 56, s = (6 + 5 * level) * std::sin (t * 1.6f + x * 0.012f) + 5; juce::Path b; b.startNewSubPath (x - 1.6f, y + 6); b.quadraticTo (x, y - h * 0.5f, x + s, y - h); b.quadraticTo (x + 2, y - h * 0.4f, x + 2, y + 6); b.closeSubPath(); g.setColour (hex (i % 3 == 0 ? 0xa6e86a : i % 3 == 1 ? 0x4fae5a : 0x2f8a4e)); g.fillPath (b); }
}
// ---- comet night ----
const P comet { 770, 236 };
void cometSky (Graphics& g)
{
    sky (g, { { 0, hex (0x070a30) }, { 0.4, hex (0x1f2673) }, { 0.7, hex (0x6a3f9c) }, { 0.9, hex (0xd9709c) }, { 1, hex (0xffb79a) } }, 0, 600); { Graphics::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::rotation (-0.55f, 400, 220)); haze (g, { 400, 220 }, 760, 120, hex (0x8f9cff), 0.35f); haze (g, { 330, 210 }, 520, 60, hex (0xffc8f0), 0.3f); for (int i = 0; i < 500; ++i) { const float q = rnd (i, 601) + rnd (i, 602) + rnd (i, 603) - 1.5f; g.setColour (hex (0xffffff, 0.2f + 0.5f * rnd (i, 604))); dot (g, { 1400 * rnd (i, 605) - 300, 220 + 90 * q }, 0.4f + 0.7f * rnd (i, 606)); } } stars (g, 520, 611, 520);
    auto tail = [&] (float spread, float len, Colour c, float a, float turn) { const P d { -std::cos (0.62f + turn), -std::sin (0.62f + turn) }, n { -d.y, d.x }; for (int k = 0; k < 6; ++k) { const float w = spread * (1 - (float) k * 0.15f); juce::Path p; const P e = comet + d * len; p.startNewSubPath (comet - n * 4); p.quadraticTo (comet + d * len * 0.4f - n * w * 0.6f, e - n * w); p.lineTo (e + n * w); p.quadraticTo (comet + d * len * 0.4f + n * w * 0.6f, comet + n * 4); p.closeSubPath(); juce::ColourGradient f (c.withAlpha (a), comet.x, comet.y, c.withAlpha (0.0f), e.x, e.y, false); f.addColour (0.35, c.withAlpha (a * 0.45f)); g.setGradientFill (f); g.fillPath (p); } };
    tail (74, 900, hex (0x7fd0ff), 0.17f, 0.05f); tail (34, 760, hex (0xff9ad8), 0.2f, -0.13f); tail (12, 620, hex (0xffffff), 0.28f, 0.0f); glow (g, comet, 150, hex (0xbfe4ff), 0.8f); g.setColour (juce::Colours::white); dot (g, comet, 8);
    cumulus (g, { 190, 560 }, 290, 120, 621, hex (0xffb0b8), hex (0xa86aa8), hex (0x4a3a86), { 0.6f, -0.6f }); cumulus (g, { 1080, 560 }, 280, 150, 631, hex (0xffb8b0), hex (0xa86aa8), hex (0x4a3a86), { -0.6f, -0.6f }, 170); streaks (g, 12, 641, 420, 540, hex (0xffc0b8), 0.4f);
    auto hills = [&] (float y, float h, int seed, Colour c, float r) { ridge (g, y, h, seed, c, r); }; hills (580, 110, 651, hex (0x4a3a7c), 1.0f); hills (606, 80, 652, hex (0x2a2458), 1.8f);
    for (int i = 0; i < 170; ++i) { const float x = W * rnd (i, 653), y = 588 + 11 * rnd (i, 654); g.setColour (hex (i % 4 == 0 ? 0xffffff : 0xffcf7a, 0.5f + 0.5f * rnd (i, 655))); g.fillRect (x, y, 2.4f, 2.4f); }
}
void cometStill (Graphics& g) { mirrored (g, 602, 0.9f, hex (0x10143c), 0.42f, cometSky); haze (g, { 620, 602 }, 800, 12, hex (0xffd0c0), 0.5f); }
void cometMoving (Graphics& g, float t, float level)
{
    const float a = 0.62f; const P d { -std::cos (a), -std::sin (a) }, n { -d.y, d.x }; glow (g, comet, 90 + 130 * level + 8 * std::sin (t * 3), hex (0xe8f6ff), 0.55f + 0.35f * level);
    for (int i = 0; i < 90; ++i) { const float q = wrap (rnd (i, 661) + t * (0.05f + 0.07f * rnd (i, 662))); const P c = comet + d * (q * 740) + n * ((rnd (i, 663) - 0.5f) * 110 * q); g.setColour (hex (i % 3 ? 0xdff2ff : 0xffb8e4, (1 - q) * (0.45f + 0.5f * level))); dot (g, c, 0.8f + 1.5f * rnd (i, 664)); }
    for (int i = 0; i < 5; ++i) { const float q = wrap (t * 0.035f + 0.2f * (float) i); const P b = comet + P (40 + 300 * q + 26 * (float) i, 20 + 210 * q * (0.6f + 0.2f * (float) i)), e = b + d * (50 + 80 * q); g.setGradientFill (juce::ColourGradient (hex (0xffe8c8, (1 - q) * 0.95f), b.x, b.y, hex (0xff9ad8, 0), e.x, e.y, false)); g.drawLine ({ b, e }, 2.2f); }
    for (int i = 0; i < 60; ++i) { const float s = std::sin (t * (0.8f + 1.4f * rnd (i, 665)) + tau * rnd (i, 666)); if (s > 0) { g.setColour (hex (0xffffff, s)); dot (g, { W * rnd (i, 667), 420 * rnd (i, 668) }, 0.8f + 1.1f * rnd (i, 669)); } } ripples (g, 90, 671, 606, t, hex (0xdfe4ff), 0.35f + 0.2f * level);
}
// ---- sea train ----
constexpr float sea = 470;
void trainSky (Graphics& g)
{
    sky (g, { { 0, hex (0x2b3a86) }, { 0.35, hex (0x7d63b0) }, { 0.62, hex (0xe88aa6) }, { 0.85, hex (0xffbd8c) }, { 1, hex (0xffe6b0) } }, 0, sea); stars (g, 90, 701, 150, 0.7f); streaks (g, 22, 702, 60, 330, hex (0xffd0c8), 0.5f); glow (g, { 860, sea - 26 }, 430, hex (0xfff2c0), 0.85f); g.setColour (hex (0xfffbe4)); dot (g, { 860, sea - 26 }, 40);
    const Colour lit = hex (0xffd9b8), mid = hex (0xe08fae), shade = hex (0x6f5aa6); cumulus (g, { 250, sea + 14 }, 360, 330, 711, lit, mid, shade, { 0.8f, -0.4f }, 280); cumulus (g, { 1130, sea + 14 }, 260, 230, 721, lit, mid, shade, { -0.8f, -0.4f }, 170); cumulus (g, { 560, sea + 12 }, 240, 110, 731, lit, mid, shade, { 0.8f, -0.4f }, 60); haze (g, { 760, sea }, 760, 46, hex (0xfff0cc), 0.7f);
}
void trainStill (Graphics& g)
{
    mirrored (g, sea, 1.0f, hex (0x3a3f86), 0.24f, trainSky); g.setColour (hex (0xfff6dc, 0.5f)); g.fillRect (0.0f, sea - 0.5f, W, 1.4f); const Colour k = hex (0x3a2f66);
    for (int i = 0; i < 9; ++i) { const float x = 40 + 150 * (float) i; g.setColour (k); g.fillRect (x, 392.0f, 3.4f, 172.0f); g.fillRect (x - 14, 402.0f, 32.0f, 2.6f); g.setColour (k.withAlpha (0.35f)); g.fillRect (x, 566.0f, 3.4f, 150.0f); if (i < 8) wire (g, { x - 10, 404 }, { x + 140, 404 }, 10, k, 1.1f); }
    g.setColour (hex (0x4a3a70, 0.8f)); g.fillRect (0.0f, 562.0f, W, 3.0f); g.setColour (hex (0xffe0c0, 0.5f)); g.fillRect (0.0f, 560.4f, W, 1.2f);
}
void trainMoving (Graphics& g, float t, float level)
{
    const float x0 = wrap (0.35f + t / 70) * (W + 760) - 700; const Colour glass = hex (0xffe9a8);
    for (int pass = 0; pass < 2; ++pass) // the mirror image first
    {
        Graphics::ScopedSaveState s (g); if (pass == 0) { g.addTransform (juce::AffineTransform::scale (1, -1).translated (0, 2 * 566.0f)); g.setOpacity (0.4f); } const float o = pass == 0 ? 0.42f : 1.0f;
        for (int c = 0; c < 3; ++c) { const float x = x0 + (float) c * 214; g.setGradientFill (juce::ColourGradient (hex (0xf6e6d8, o), x, 480, hex (0xb0809c, o), x, 552, false)); g.fillRoundedRectangle (x, 484, 206, 68, 9); g.setColour (hex (0xd8485a, o)); g.fillRect (x + 1, 530.0f, 204.0f, 9.0f); g.setColour (hex (0x6a4f7c, o)); g.fillRoundedRectangle (x + 6, 477, 194, 9, 4); for (int w = 0; w < 7; ++w) { if (w == 1 || w == 5) { g.setColour (hex (0xc89aa6, o)); g.fillRoundedRectangle (x + 9 + (float) w * 27.5f, 493, 23, 57, 3); } g.setColour (glass.withAlpha (o * (0.85f + 0.15f * level))); g.fillRoundedRectangle (x + 11 + (float) w * 27.5f, 496, 19, 26, 3); } g.setColour (hex (0x3a2f55, o)); g.fillRect (x + 12, 551.0f, 182.0f, 7.0f); for (float w : { 32.0f, 58.0f, 150.0f, 176.0f }) dot (g, { x + w, 557 }, 6); if (c < 2) g.fillRect (x + 204, 500.0f, 12.0f, 46.0f); }
        if (pass == 1) haze (g, { x0 + 320, 510 }, 430, 60, hex (0xffd890), 0.28f + 0.3f * level);
    }
    ripples (g, 130, 741, sea + 6, t, hex (0xfff0d8), 0.5f + 0.2f * level); for (int i = 0; i < 26; ++i) { const float y = sea + 6 + (float) i * 12.4f, w = (26 + 5.5f * (float) i) * (0.7f + 0.3f * std::sin (t * 1.7f + (float) i * 1.9f)); g.setColour (hex (0xfff4cc, 0.5f + 0.3f * level)); g.fillRoundedRectangle (860 - w / 2 + 5 * std::sin (t + (float) i), y, w, 2.6f, 1.3f); }
    for (int i = 0; i < 5; ++i) bird (g, { wrap (0.7f - t * 0.009f + 0.03f * (float) i) * W, 250 + 16 * (float) (i % 3) + 10 * std::sin (t * 0.6f + (float) i) }, 10, std::sin (t * 4.4f + (float) i), hex (0x4a3f7c));
}
// ---- snow town ----
struct Window { float x, y, w, h; int seed; }; std::vector<Window>& townWindows() { static std::vector<Window> v; return v; } // filled by the still picture, lit by the moving one
void house (Graphics& g, float x, float base, float w, float h, Colour wall, float lit, int seed, bool keep)
{
    g.setGradientFill (juce::ColourGradient (wall.brighter (0.12f), x, base - h, wall.darker (0.3f), x, base, false)); g.fillRect (x, base - h, w, h + 60); const float eave = w * 0.12f, top = base - h - w * (0.30f + 0.12f * rnd (seed, 751)); g.setColour (wall.darker (0.55f)); juce::Path gable; gable.addTriangle (x, base - h, x + w, base - h, x + w * 0.5f, top); g.setColour (wall); g.fillPath (gable);
    juce::Path roof; roof.startNewSubPath (x - eave, base - h + eave * 0.55f); roof.quadraticTo (x - eave * 1.05f, base - h - eave * 0.2f, x - eave * 0.3f, base - h - eave * 0.75f); roof.lineTo (x + w * 0.44f, top - eave * 0.75f); roof.quadraticTo (x + w * 0.5f, top - eave * 1.15f, x + w * 0.56f, top - eave * 0.75f); roof.lineTo (x + w + eave * 0.3f, base - h - eave * 0.75f); roof.quadraticTo (x + w + eave * 1.05f, base - h - eave * 0.2f, x + w + eave, base - h + eave * 0.55f); roof.lineTo (x + w * 0.5f, top + eave * 0.35f); roof.closeSubPath(); g.setGradientFill (juce::ColourGradient (hex (0xffffff), x + w, top - eave, hex (0x8fa0d8), x, base - h + eave, false)); g.fillPath (roof);
    const int cols = juce::jmax (1, (int) (w / 38)), rows = juce::jmax (1, (int) (h / 46)); for (int r = 0; r < rows; ++r) for (int c = 0; c < cols; ++c) { const float ww = 19, wh = 22, wx = x + w * ((float) c + 0.5f) / (float) cols - ww / 2, wy = base - h + 12 + (float) r * 46; const bool on = rnd (seed * 7 + r * 5 + c, 752) < lit; g.setGradientFill (juce::ColourGradient (on ? hex (0xfff0b4) : hex (0x3a4478), wx, wy, on ? hex (0xffaa4c) : hex (0x222a58), wx, wy + wh, false)); g.fillRect (wx, wy, ww, wh); g.setColour (wall.darker (0.5f)); g.fillRect (wx + ww / 2 - 0.8f, wy, 1.6f, wh); g.fillRect (wx, wy + wh * 0.45f, ww, 1.6f); g.setColour (hex (0xf4f7ff)); g.fillRoundedRectangle (wx - 3, wy + wh - 1, ww + 6, 4.5f, 2); if (on && keep) townWindows().push_back ({ wx, wy, ww, wh, seed * 7 + r * 5 + c }); }
}
void townStill (Graphics& g)
{
    auto& keep = townWindows(); keep.clear(); sky (g, { { 0, hex (0x121945) }, { 0.4, hex (0x39407f) }, { 0.7, hex (0x8c6a9e) }, { 0.9, hex (0xe3a0a4) }, { 1, hex (0xf6c6a8) } }, 0, 560); stars (g, 130, 761, 240, 0.8f); wisp (g, { 930, 400 }, 420, 762, hex (0xf4b0b8), 0.5f); wisp (g, { 260, 360 }, 380, 772, hex (0xc890c0), 0.45f); wisp (g, { 620, 470 }, 520, 777, hex (0xffc4b4), 0.45f); streaks (g, 14, 782, 260, 440, hex (0xffc8c0), 0.35f);
    ridge (g, 560, 170, 783, hex (0x9a9cce)); ridge (g, 590, 110, 784, hex (0x7378b4), 1.7f);
    float x = -20; for (int i = 0; x < W; ++i) { const float w = 74 + 40 * rnd (i, 785); house (g, x, 640, w, 52 + 34 * rnd (i, 786), hex (0x5a5a98), 0.45f, 100 + i, true); x += w + 12; } haze (g, { 620, 640 }, 900, 60, hex (0xb8b0e0), 0.45f);
    x = -50; for (int i = 0; x < W; ++i) { const float w = 116 + 60 * rnd (i, 787); house (g, x, 712, w, 74 + 48 * rnd (i, 788), hex (0x3c3a70), 0.55f, 200 + i, true); x += w + 26 + 26 * rnd (i, 789); }
    juce::Path road; road.startNewSubPath (0, 730); road.cubicTo (300, 706, 560, 744, 800, 722); road.cubicTo (980, 706, 1120, 730, W, 712); road.lineTo (W, H); road.lineTo (0, H); road.closeSubPath(); g.setGradientFill (juce::ColourGradient (hex (0xe4e8fb), 0, 706, hex (0x7f8cc8), 0, H, false)); g.fillPath (road);
    for (int i = 0; i < 26; ++i) { g.setColour (hex (0x6a78b8, 0.5f)); g.fillEllipse (around ({ 430 + 14 * (float) i + (i % 2 ? 5.0f : -5.0f), 786 - 2.2f * (float) i + (i % 2 ? 6.0f : 0.0f) }, 9, 4.5f)); } // footprints
    const Colour k = hex (0x1a1a40); for (float y : { 0.93f, 0.84f }) for (float q : { -0.14f, 0.14f }) { wire (g, P (300 + q * 470, 760 - y * 470), P (1010 + q * 390, 744 - y * 390), 46, k, 1.7f); wire (g, P (300 + q * 470, 760 - y * 470), P (-60, 250 - 40 * y), 20, k, 1.9f); wire (g, P (1010 + q * 390, 744 - y * 390), P (1300, 330 - 40 * y), 16, k, 1.5f); } pole (g, { 1010, 744 }, 390, k, 0.9f); pole (g, { 300, 760 }, 470, k, 0.95f);
    g.setColour (k); g.fillRect (704.0f, 540.0f, 5.0f, 214.0f); g.fillRect (680.0f, 540.0f, 29.0f, 4.0f); g.fillRoundedRectangle (668, 541, 28, 9, 4); g.setColour (hex (0xf4f7ff)); g.fillRoundedRectangle (668, 536, 42, 5, 2.5f);
}
void townMoving (Graphics& g, float t, float level)
{
    const auto& wins = townWindows(); for (size_t i = 0; i < wins.size(); ++i) { const auto& w = wins[i]; const float f = 0.35f + 0.15f * std::sin (t * (0.6f + rnd (w.seed, 791)) + (float) i) + 0.5f * level; if (i % 3 == 0) glow (g, { w.x + w.w / 2, w.y + w.h / 2 }, 34, hex (0xffb860), 0.6f * f); }
    const P lamp { 682, 552 }; juce::Path cone; cone.addQuadrilateral (672, 550, 692, 550, 800, 752, 564, 752); g.setGradientFill (juce::ColourGradient (hex (0xffe2a0, 0.5f + 0.2f * level), 682, 550, hex (0xffe2a0, 0.0f), 682, 752, false)); g.fillPath (cone); haze (g, { 682, 748 }, 150, 18, hex (0xffe0a0), 0.7f); glow (g, lamp, 60 + 40 * level, hex (0xfff0c0), 0.95f);
    for (int i = 0; i < 210; ++i) { const float z = rnd (i, 792), y = wrap (rnd (i, 793) + t * (0.022f + 0.06f * z)) * (H + 20) - 10, x = wrap (rnd (i, 794) + 0.014f * std::sin (t * 0.6f + (float) i) - t * 0.004f) * W; const bool nearLamp = std::abs (x - 682) < 20 + (y - 550) * 0.55f && y > 550; if (z > 0.93f) { g.setColour (hex (0xffffff, 0.22f)); dot (g, { x, y }, 8); } else { g.setColour (hex (nearLamp ? 0xfff0c0 : 0xffffff, 0.35f + 0.6f * z)); dot (g, { x, y }, 0.9f + 2.2f * z * z); } }
}
// ---- neon alley ----
const P vanish { 700, 400 }; P alleyAt (float side, float up, float depth) { const float s = 1 / (1 + depth * 1.25f); return { vanish.x + side * 640 * s, vanish.y - up * s }; } // side -1..1, up in pixels at the front
struct Sign { float side, depth, top, height; const char* text; juce::uint32 colour; };
const std::vector<Sign>& signs() { static const std::vector<Sign> v {
    { -1, 4.2f, 330, 230, "\xE5\xA4\x9C", 0xff4f8a }, { 1, 3.9f, 360, 250, "\xE9\x9B\xBB\xE6\xB3\xA2", 0x54e0ff }, { -1, 2.7f, 350, 260, "\xE3\x83\xA9\xE3\x83\xBC\xE3\x83\xA1\xE3\x83\xB3", 0xffb03a }, { 1, 2.2f, 330, 230, "\xE9\x9F\xB3\xE6\xA5\xBD", 0xff5fd0 }, { -1, 1.55f, 380, 260, "\xE5\x96\xAB\xE8\x8C\xB6", 0x5fffc0 }, { 1, 1.15f, 360, 270, "\xE3\x82\xAB\xE3\x83\xA9\xE3\x82\xAA\xE3\x82\xB1", 0xffd24a }, { -1, 0.75f, 360, 240, "\xE6\xB3\xA2", 0xb48aff }, { 1, 0.45f, 330, 260, "\xE6\xB7\xB1\xE5\xA4\x9C", 0xff5a5a } }; return v; }
void alleyStill (Graphics& g)
{
    sky (g, { { 0, hex (0x120a30) }, { 0.35, hex (0x3a1a62) }, { 0.52, hex (0xa03a84) }, { 0.6, hex (0x2a1240) }, { 1, hex (0x07040f) } }); glow (g, vanish, 330, hex (0xff7ac0), 0.65f);
    { const P m = alleyAt (0, 0, 9); for (int i = 0; i < 7; ++i) { const float h = 60 + 90 * rnd (i, 801); g.setColour (hex (0x3a1c5c)); g.fillRect (m.x - 84 + 24 * (float) i, m.y - h, 22.0f, h + 12); for (int k = 0; k < 9; ++k) { g.setColour (hex (0xffc890, 0.8f)); if (rnd (i * 9 + k, 802) > 0.5f) g.fillRect (m.x - 80 + 24 * (float) i + (k % 3) * 6, m.y - h + 7 + (float) (k / 3) * 13, 3.0f, 5.0f); } } }
    { juce::Path road; const P a = alleyAt (-1, -230, 9), b = alleyAt (1, -230, 9); road.addQuadrilateral (a.x, a.y, b.x, b.y, 1500, 860, -160, 860); g.setGradientFill (juce::ColourGradient (hex (0x6a2f78), 0, a.y, hex (0x0b0716), 0, 760, false)); g.fillPath (road); }
    for (float side : { -1.0f, 1.0f }) for (int i = 9; i >= 0; --i) // buildings, far to near
    {
        const float d0 = 0.55f * (float) i - 0.35f, d1 = d0 + 0.52f, tall = 560 + 260 * rnd (i, side > 0 ? 803 : 804); const P a = alleyAt (side, tall, d0), b = alleyAt (side, tall, d1), c = alleyAt (side, -230, d1), d = alleyAt (side, -230, d0); juce::Path w; w.addQuadrilateral (a.x, a.y, b.x, b.y, c.x, c.y, d.x, d.y);
        const float far = (float) i / 9; g.setColour (hex (0x0d0920).interpolatedWith (hex (0x5a2a78), far * 0.85f)); g.fillPath (w); juce::Path edge; const P e = alleyAt (side * (1 + 0.6f), tall, d0), f = alleyAt (side * 1.6f, -230, d0); edge.addQuadrilateral (a.x, a.y, e.x, e.y, f.x, f.y, d.x, d.y); g.setColour (hex (0x07050f).interpolatedWith (hex (0x3f1f5c), far * 0.85f)); g.fillPath (edge);
        for (int r = 0; r < 12; ++r) for (int k = 0; k < 3; ++k) { const int id = i * 100 + r * 3 + k; if (rnd (id, side > 0 ? 805 : 806) > 0.36f) continue; const float q0 = d0 + 0.1f + 0.14f * (float) k, q1 = q0 + 0.09f, u = tall - 50 - 58 * (float) r; if (u < -60) continue; const P wa = alleyAt (side, u, q0), wb = alleyAt (side, u, q1), wc = alleyAt (side, u - 34, q1), wd = alleyAt (side, u - 34, q0); juce::Path p; p.addQuadrilateral (wa.x, wa.y, wb.x, wb.y, wc.x, wc.y, wd.x, wd.y); g.setColour (hex (rnd (id, 807) > 0.7f ? 0x7fd8ff : 0xffc27a, 0.75f - 0.25f * far)); g.fillPath (p); }
        const P sa = alleyAt (side, -110, d0 + 0.06f), sb = alleyAt (side, -110, d1 - 0.06f), sc = alleyAt (side, -222, d1 - 0.06f), sd = alleyAt (side, -222, d0 + 0.06f); juce::Path shop; shop.addQuadrilateral (sa.x, sa.y, sb.x, sb.y, sc.x, sc.y, sd.x, sd.y); if (rnd (i, side > 0 ? 808 : 809) > 0.3f) // lit shop fronts with goods, window bars and an awning
        {
            const Colour lamp = hex (i % 3 == 0 ? 0xffd9a0 : i % 3 == 1 ? 0xff9ac8 : 0x9adfff); auto quad = [&] (float u0, float u1, float q0, float q1, Colour k) { const float s0 = d0 + 0.06f, sw = d1 - d0 - 0.12f; const P x0 = alleyAt (side, u0, s0 + sw * q0), x1 = alleyAt (side, u0, s0 + sw * q1), x2 = alleyAt (side, u1, s0 + sw * q1), x3 = alleyAt (side, u1, s0 + sw * q0); juce::Path p; p.addQuadrilateral (x0.x, x0.y, x1.x, x1.y, x2.x, x2.y, x3.x, x3.y); g.setColour (k); g.fillPath (p); };
            g.setGradientFill (juce::ColourGradient (lamp.withAlpha (0.85f), 0, juce::jmin (sa.y, sb.y), lamp.withMultipliedBrightness (0.45f).withAlpha (0.9f), 0, juce::jmax (sc.y, sd.y), false)); g.fillPath (shop); const Colour ink = hex (0x1a0f2c);
            for (int k = 0; k < 11; ++k) { const float q = 0.05f + 0.083f * (float) k, h = 10 + 22 * rnd (i * 13 + k, side > 0 ? 812 : 813); quad (-168 + h, -168, q, q + 0.058f, ink.withAlpha (0.55f)); quad (-204 + h * 0.9f, -204, q, q + 0.062f, ink.withAlpha (0.72f)); } quad (-167, -171, 0, 1, ink); quad (-203, -222, 0, 1, ink); for (float q : { 0.0f, 0.32f, 0.65f, 0.97f }) quad (-110, -222, q, q + 0.03f, ink);
            for (int k = 0; k < 10; ++k) quad (-96, -124, (float) k / 10, (float) (k + 1) / 10, k % 2 ? hex (0xf0e4f0, 0.8f).withMultipliedBrightness (0.7f) : lamp.withMultipliedSaturation (1.8f).withMultipliedBrightness (0.6f));
        }
    }
    for (int i = 0; i < 9; ++i) { const float d = 0.3f + 0.5f * (float) i; wire (g, alleyAt (-1, 330 + 90 * rnd (i, 810), d), alleyAt (1, 350 + 90 * rnd (i, 811), d + 0.3f), 90 / (1 + d), hex (0x0a0716), 2.6f / (1 + 0.6f * d)); }
}
void alleyMoving (Graphics& g, float t, float level)
{
    for (size_t i = 0; i < signs().size(); ++i)
    {
        const auto& s = signs()[i]; const float scale = 1 / (1 + s.depth * 1.25f); const P top = alleyAt (s.side, s.top, s.depth); const float w = 92 * scale, h = s.height * scale, x = s.side < 0 ? top.x + 4 * scale : top.x - w - 4 * scale, flicker = (wrap (t * 0.13f + rnd ((int) i, 821)) < 0.03f && std::sin (t * 60) > 0) ? 0.35f : 1.0f; const Colour c = hex (s.colour); const auto r = juce::Rectangle<float> (x, top.y, w, h);
        glow (g, r.getCentre(), h * (0.85f + 0.3f * level), c, 0.42f * flicker); g.setColour (hex (0x0c0818)); g.fillRoundedRectangle (r, 9 * scale); g.setColour (c.withAlpha (0.25f * flicker)); g.fillRoundedRectangle (r, 9 * scale); g.setColour (c.brighter (0.4f).withAlpha (flicker)); g.drawRoundedRectangle (r.reduced (4 * scale), 7 * scale, 4.2f * scale);
        const auto str = juce::String::fromUTF8 (s.text); const int n = str.length(); const float cell = juce::jmin (w * 0.86f, (h - 14 * scale) / (float) n); g.setFont (japanese (cell * 0.86f)); g.setColour (c.interpolatedWith (juce::Colours::white, 0.75f).withAlpha (flicker)); for (int k = 0; k < n; ++k) { const auto box = juce::Rectangle<float> (cell * 1.2f, cell).withCentre ({ r.getCentreX(), r.getCentreY() + ((float) k - (float) (n - 1) / 2) * cell }); if (str[k] == 0x30fc) g.fillRoundedRectangle (box.withSizeKeepingCentre (cell * 0.09f, cell * 0.62f), cell * 0.04f); else g.drawText (str.substring (k, k + 1), box, juce::Justification::centred, false); } // the long-vowel bar stands upright in vertical writing
        const float y = alleyAt (s.side, -230, s.depth).y; for (int k = 0; k < 9; ++k) { const float q = (float) k / 9, ww = w * (0.8f + 0.7f * q) * (0.75f + 0.25f * std::sin (t * 2.3f + (float) k * 1.7f + (float) i)); g.setColour (c.withAlpha (0.42f * (1 - q) * flicker * (0.8f + 0.5f * level))); g.fillRoundedRectangle (r.getCentreX() - s.side * 40 * scale * (1 + q) - ww / 2 + 3 * std::sin (t * 1.9f + (float) k), y + q * h * 1.25f, ww, h * 0.09f, 3); }
    }
    const P me { 640, 640 }; const float bob = 1.5f * std::sin (t * 1.2f); for (int pass = 0; pass < 2; ++pass) { Graphics::ScopedSaveState s (g); if (pass == 0) g.addTransform (juce::AffineTransform::scale (1, -0.8f).translated (0, me.y * 1.8f)); g.setColour (hex (0x05030c, pass == 0 ? 0.4f : 1.0f)); g.fillRoundedRectangle (me.x - 15, me.y - 92 + bob, 30, 58, 11); dot (g, { me.x, me.y - 103 + bob }, 11); g.fillRect (me.x - 9, me.y - 42, 7.0f, 42.0f); g.fillRect (me.x + 2, me.y - 42, 7.0f, 42.0f); juce::Path u; u.startNewSubPath (me.x - 62, me.y - 112 + bob); u.cubicTo (me.x - 48, me.y - 164 + bob, me.x + 48, me.y - 164 + bob, me.x + 62, me.y - 112 + bob); for (int k = 3; k >= 0; --k) u.quadraticTo (me.x - 62 + 31 * ((float) k + 0.5f), me.y - 122 + bob, me.x - 62 + 31 * (float) k, me.y - 112 + bob); u.closeSubPath(); g.setColour (hex (pass == 0 ? 0x5a1030 : 0xb8204a, pass == 0 ? 0.4f : 1.0f)); g.fillPath (u); }
    for (int i = 0; i < 150; ++i) { const float z = rnd (i, 822), y = wrap (rnd (i, 823) + t * (1.1f + 0.8f * z)) * (H + 80) - 60, x = rnd (i, 824) * W; g.setColour (hex (0xd8d0ff, 0.1f + 0.24f * z)); g.drawLine (x, y, x - 2, y + 18 + 26 * z, 0.8f + 0.7f * z); }
    for (int i = 0; i < 34; ++i) { const float q = wrap (rnd (i, 825) + t * 1.4f); const int n = (int) (rnd (i, 825) + t * 1.4f); const float z = rnd (n + i * 31, 826); g.setColour (hex (0xe8dcff, 0.45f * (1 - q))); g.drawEllipse (around ({ 60 + 1120 * rnd (n + i * 31, 827), 560 + 230 * z }, (10 + 26 * z) * q + 2, ((10 + 26 * z) * q + 2) * 0.32f), 1); }
}
// ---- torii ----
constexpr float bay = 560;
void toriiSky (Graphics& g)
{
    sky (g, { { 0, hex (0x1d0f33) }, { 0.35, hex (0x6e2350) }, { 0.65, hex (0xd9524e) }, { 0.9, hex (0xff9f62) }, { 1, hex (0xffc88a) } }, 0, bay); stars (g, 110, 831, 170, 0.7f); glow (g, { 690, 300 }, 470, hex (0xffd08a), 0.6f); g.setGradientFill (juce::ColourGradient (hex (0xfff4d2), 690, 110, hex (0xff8a5a), 690, 500, false)); dot (g, { 690, 300 }, 188);
    streaks (g, 16, 832, 180, 430, hex (0xffd0a8), 0.42f); { Graphics::ScopedSaveState s (g); for (int i = 0; i < 5; ++i) haze (g, { 560 + 260 * rnd (i, 837), 330 + 32 * (float) i }, 250, 7, hex (0xa03a50), 0.55f); }
    for (int k = 0; k < 4; ++k) { ridge (g, 520 + 13 * (float) k, 200 - 40 * (float) k, 841 + k, hex (0xc4566a).interpolatedWith (hex (0x3a1540), (float) k / 3), 0.9f + 0.5f * (float) k); haze (g, { 300 + 260 * (float) k, 528 + 11 * (float) k }, 620, 30, hex (0xffb890), 0.42f - 0.07f * (float) k); }
}
void gate (Graphics& g, P c, float w, Colour post, Colour beam)
{
    const float h = w * 0.92f; for (float s : { -1.0f, 1.0f }) { juce::Path p; p.addQuadrilateral (c.x + s * w * 0.40f - w * 0.036f, c.y, c.x + s * w * 0.40f + w * 0.036f, c.y, c.x + s * w * 0.355f + w * 0.029f, c.y - h, c.x + s * w * 0.355f - w * 0.029f, c.y - h); g.setGradientFill (juce::ColourGradient (post.brighter (0.25f), c.x + s * w * 0.36f - w * 0.04f, 0, post.darker (0.55f), c.x + s * w * 0.36f + w * 0.05f, 0, false)); g.fillPath (p); g.setColour (hex (0x1a0c16)); g.fillRect (c.x + s * w * 0.398f - w * 0.042f, c.y - w * 0.055f, w * 0.084f, w * 0.055f); }
    g.setColour (post); g.fillRect (c.x - w * 0.47f, c.y - h * 0.735f, w * 0.94f, w * 0.052f); g.setColour (post.darker (0.4f)); g.fillRect (c.x - w * 0.47f, c.y - h * 0.735f + w * 0.036f, w * 0.94f, w * 0.016f); g.setColour (beam); g.fillRect (c.x - w * 0.045f, c.y - h * 0.90f, w * 0.09f, w * 0.165f); g.setColour (hex (0xe8c070)); g.drawRect (c.x - w * 0.045f, c.y - h * 0.90f, w * 0.09f, w * 0.165f, w * 0.009f);
    auto curved = [&] (float y, float half, float thick, float lift, Colour k) { juce::Path p; p.startNewSubPath (c.x - half, y - lift); p.quadraticTo (c.x - half * 0.45f, y, c.x, y); p.quadraticTo (c.x + half * 0.45f, y, c.x + half, y - lift); p.lineTo (c.x + half * 0.975f, y - lift + thick * 1.1f); p.quadraticTo (c.x + half * 0.45f, y + thick, c.x, y + thick); p.quadraticTo (c.x - half * 0.45f, y + thick, c.x - half * 0.975f, y - lift + thick * 1.1f); p.closeSubPath(); g.setColour (k); g.fillPath (p); };
    curved (c.y - h * 1.0f + w * 0.02f, w * 0.545f, w * 0.05f, w * 0.032f, post); curved (c.y - h * 1.0f - w * 0.035f, w * 0.60f, w * 0.06f, w * 0.048f, beam);
}
void toriiStill (Graphics& g)
{
    mirrored (g, bay, 0.85f, hex (0x3a1238), 0.3f, [] (Graphics& s) { toriiSky (s); }); haze (g, { 640, bay }, 900, 14, hex (0xffd8a8), 0.55f);
    { Graphics::ScopedSaveState s (g); g.reduceClipRegion (0, 640, (int) W, 160); g.addTransform (juce::AffineTransform::scale (1, -0.9f).translated (0, 640 * 1.9f)); gate (g, { 690, 640 }, 400, hex (0x7a2038), hex (0x2c1024)); } g.setColour (hex (0x5a1c3c, 0.35f)); g.fillRect (0, 640, (int) W, 160); gate (g, { 690, 640 }, 400, hex (0xd23a34), hex (0x2a1020)); haze (g, { 690, 641 }, 260, 7, hex (0xffe0b8), 0.7f);
}
void toriiMoving (Graphics& g, float t, float level)
{
    glow (g, { 690, 300 }, 260 + 90 * level, hex (0xffe6b0), 0.15f + 0.4f * level); for (int i = 0; i < 4; ++i) haze (g, { wrap (rnd (i, 851) + t * 0.0035f * (1 + 0.4f * (float) i)) * (W + 1000) - 500, 520 + 26 * (float) i }, 480, 30, hex (0xffd0b0), 0.34f);
    ripples (g, 150, 852, bay + 4, t, hex (0xffdcb0), 0.42f + 0.25f * level); for (int i = 0; i < 7; ++i) { const float side = i % 2 ? 1.0f : -1.0f, q = (float) ((i + 1) / 2); bird (g, { wrap (0.1f + t * 0.007f) * (W + 300) - 150 - 26 * q, 170 + side * 15 * q + 8 * std::sin (t * 0.4f) }, 12, std::sin (t * 3.4f + q * 0.7f), hex (0x2a1030)); }
    for (int i = 0; i < 20; ++i) { const float q = wrap (rnd (i, 861) + t * 0.022f * (0.7f + rnd (i, 862))), x = wrap (rnd (i, 863) + q * 0.3f) * W, y = q * H, s = 4 + 4 * rnd (i, 864), f = std::cos (t * 1.4f + (float) i); juce::Path p; p.startNewSubPath (0, -s); p.quadraticTo (s * f, 0, 0, s); p.quadraticTo (-s * 0.6f, 0, 0, -s); g.setColour (hex (0xffc0b0, 0.85f)); g.fillPath (p, juce::AffineTransform::rotation (t * 0.7f + (float) i).translated (x, y)); }
}
// ---- sky islands ----
struct Isle { float x, y, w; int seed; }; const Isle isles[] = { { 760, 330, 210, 900 }, { 300, 250, 120, 910 }, { 1090, 210, 88, 920 }, { 470, 500, 92, 930 }, { 1060, 520, 120, 940 } };
void isle (Graphics& g, const Isle& q)
{
    const float w = q.w, depth = w * 1.05f; juce::Path rock; rock.startNewSubPath (q.x - w, q.y); std::vector<P> low; for (int k = 1; k < 12; ++k) { const float u = -1 + (float) k / 6; low.push_back ({ q.x + u * w * 0.97f, q.y + depth * std::pow (1 - std::abs (u), 0.8f) * (0.55f + 0.5f * rnd (k, q.seed)) + 8 }); rock.lineTo (low.back()); } rock.lineTo (q.x + w, q.y); rock.closeSubPath(); g.setGradientFill (juce::ColourGradient (hex (0xc49a86), q.x - w, q.y, hex (0x5a4a78), q.x + w * 0.5f, q.y + depth, false)); g.fillPath (rock);
    { Graphics::ScopedSaveState s (g); g.reduceClipRegion (rock); for (size_t k = 0; k + 1 < low.size(); ++k) { juce::Path f; f.addTriangle (low[k].x, low[k].y, low[k + 1].x, low[k + 1].y, q.x + (low[k].x - q.x) * 0.6f, q.y); g.setColour (hex (k % 2 ? 0xffe0c8 : 0x3a3060, k % 2 ? 0.16f : 0.18f)); g.fillPath (f); } }
    g.setGradientFill (juce::ColourGradient (hex (0xb4e86a), q.x - w, q.y - 20, hex (0x3f9a5a), q.x + w, q.y + 16, false)); juce::Path top; top.startNewSubPath (q.x - w * 1.03f, q.y + 2); top.cubicTo (q.x - w * 0.8f, q.y - w * 0.17f, q.x + w * 0.7f, q.y - w * 0.2f, q.x + w * 1.03f, q.y + 2); for (int k = 9; k >= 0; --k) top.quadraticTo (q.x - w * 1.03f + w * 0.206f * ((float) k + 0.5f), q.y + w * (0.05f + 0.07f * rnd (k, q.seed + 1)), q.x - w * 1.03f + w * 0.206f * (float) k, q.y + 3); top.closeSubPath(); g.fillPath (top);
    for (int k = 0; k < (int) (w / 13); ++k) { const float u = 1.7f * rnd (k, q.seed + 2) - 0.85f, r = w * (0.06f + 0.06f * rnd (k, q.seed + 3)); const P c { q.x + u * w, q.y - w * 0.13f * (1 - u * u) - r * 0.9f }; g.setColour (hex (0x6a4a40)); g.fillRect (c.x - r * 0.1f, c.y, r * 0.2f, r * 1.5f); for (int j = 0; j < 5; ++j) { const P b = c + P (rnd (k * 5 + j, q.seed + 4) - 0.5f, rnd (k * 5 + j, q.seed + 5) - 0.7f) * r * 1.3f; g.setGradientFill (juce::ColourGradient (hex (0xa8e070), b.x - r * 0.5f, b.y - r * 0.6f, hex (0x2f8060), b.x + r * 0.5f, b.y + r * 0.6f, false)); dot (g, b, r * 0.72f); } }
}
void islandStill (Graphics& g)
{
    sky (g, { { 0, hex (0x1558b4) }, { 0.4, hex (0x4fa6e6) }, { 0.72, hex (0xb0e0f4) }, { 1, hex (0xffeccb) } }); glow (g, { 1010, 70 }, 520, hex (0xfffbe0), 0.6f); streaks (g, 14, 951, 40, 300, hex (0xffffff), 0.45f); const Colour lit = hex (0xffffff), mid = hex (0xd2e4f6), shade = hex (0x93b4de);
    cumulus (g, { 190, 640 }, 300, 230, 952, lit, mid, shade, { 0.6f, -0.7f }); cumulus (g, { 640, 660 }, 260, 150, 962, lit, mid, shade, { 0.6f, -0.7f }); cumulus (g, { 1130, 640 }, 280, 200, 972, lit, mid, shade, { -0.2f, -0.9f }); haze (g, { 620, 640 }, 900, 110, hex (0xfff6e6), 0.6f); for (int i : { 2, 1, 3, 4, 0 }) isle (g, isles[i]);
    const P c { 820, 298 }; // a small tower town on the big island
    for (int i = 0; i < 6; ++i) { const float x = c.x - 60 + 24 * (float) i, h = 40 + 62 * (i == 3 ? 1.5f : rnd (i, 981)); g.setGradientFill (juce::ColourGradient (hex (0xfff6e4), x, 0, hex (0xc8a8b4), x + 20, 0, false)); g.fillRect (x, c.y - h, 20.0f, h + 8); juce::Path r; r.addTriangle (x - 4, c.y - h, x + 24, c.y - h, x + 10, c.y - h - 30); g.setColour (hex (0xe0604a)); g.fillPath (r); g.setColour (hex (0x5a4a78)); for (float y = c.y - h + 9; y < c.y - 6; y += 17) g.fillRoundedRectangle (x + 7, y, 6, 9, 3); }
    haze (g, { 620, 705 }, 1000, 60, hex (0xfff6e6), 0.95f); cumulus (g, { 330, 840 }, 420, 170, 991, lit, mid, shade, { 0.5f, -0.8f }, 120); cumulus (g, { 940, 850 }, 460, 180, 1001, lit, mid, shade, { 0.2f, -0.9f }, 120);
}
void islandMoving (Graphics& g, float t, float level)
{
    glow (g, { 1010, 70 }, 240 + 160 * level, hex (0xffffff), 0.25f + 0.4f * level);
    for (int i : { 0, 1, 4 }) { const auto& q = isles[i]; const float x = q.x - q.w * 0.52f, w = q.w * 0.09f, h = q.w * 1.9f; juce::Path p; p.startNewSubPath (x - w, q.y + 2); p.quadraticTo (x - w * 1.7f, q.y + 4, x - w * 1.9f, q.y + h); p.lineTo (x + w * 0.9f, q.y + h); p.quadraticTo (x + w * 0.6f, q.y + 4, x + w, q.y + 2); p.closeSubPath(); g.setGradientFill (juce::ColourGradient (hex (0xf4fdff, 0.95f), x, q.y, hex (0xe0f6ff, 0), x, q.y + h, false)); g.fillPath (p); for (int k = 0; k < 10; ++k) { const float u = wrap (rnd (k, 1011 + i) + t * 0.45f); g.setColour (hex (0x6fb8e8, 0.55f * (1 - u))); g.fillRoundedRectangle (x - w * 1.3f + w * 2 * rnd (k, 1021 + i) - w * 0.5f * u, q.y + 6 + u * h * 0.85f, 1.8f, 18.0f + 14 * u, 1); } haze (g, { x - w * 0.5f, q.y + h }, w * 5, w * 2.6f, juce::Colours::white, 0.6f); }
    for (int i = 0; i < 4; ++i) wisp (g, { wrap (rnd (i, 1031) + t * 0.0024f * (1 + 0.5f * (float) i)) * (W + 700) - 350, 300 + 110 * (float) i }, 180 + 30 * (float) i, 1032 + 5 * i, hex (0xffffff), 0.36f);
    for (int i = 0; i < 7; ++i) bird (g, { 560 + 210 * std::cos (t * 0.16f + (float) i * 0.22f), 190 + 60 * std::sin (t * 0.16f + (float) i * 0.22f) + 7 * (float) (i % 3) }, 9, std::sin (t * 5 + (float) i), hex (0x35507e));
}
// ---- spell circle ----
void arcaneStill (Graphics& g) { sky (g, { { 0, hex (0x090617) }, { 0.6, hex (0x160b34) }, { 1, hex (0x0a0618) } }); glow (g, { 700, 400 }, 620, hex (0x5a2bc0), 0.5f); glow (g, { 180, 660 }, 380, hex (0x1f6fb0), 0.3f); stars (g, 260, 1101, H, 0.7f); }
void rune (Graphics& g, P c, float s, float turn, int seed, float w) // made-up letters: a stem, two strokes, sometimes a dot
{ juce::Path p; p.startNewSubPath (0, -s); p.lineTo (0, s); const float a = rnd (seed, 1111) * s - s * 0.5f, b = rnd (seed, 1112) * s - s * 0.5f, d = rnd (seed, 1113) > 0.5f ? 1.0f : -1.0f; p.startNewSubPath (0, a); p.lineTo (d * s * 0.7f, a - s * (rnd (seed, 1114) - 0.2f)); p.startNewSubPath (0, b); if (rnd (seed, 1115) > 0.5f) p.lineTo (-d * s * 0.7f, b + s * 0.5f); else { p.lineTo (d * s * 0.6f, b + s * 0.4f); p.lineTo (0, b + s * 0.8f); } if (rnd (seed, 1116) > 0.6f) p.addEllipse (-d * s * 0.75f, -s * 0.8f, s * 0.24f, s * 0.24f); g.strokePath (p, brush (w), juce::AffineTransform::rotation (turn).translated (c.x, c.y)); }
void arcaneMoving (Graphics& g, float t, float level)
{
    const P c { 700, 400 }; const float on = 0.7f + 0.3f * level, breathe = 1 + 0.012f * std::sin (t * 0.8f) + 0.03f * level; const Colour gold = hex (0xffd98a), cyan = hex (0x7fe4ff), rose = hex (0xff9ae0); glow (g, c, 420, hex (0x9a6bff), 0.22f + 0.45f * level);
    auto ring = [&] (float r, float w, Colour k, float a) { r *= breathe; g.setColour (k.withAlpha (0.16f * a * on)); g.drawEllipse (around (c, 2 * r, 2 * r), w * 5); g.setColour (k.withAlpha (juce::jmin (1.0f, a * on))); g.drawEllipse (around (c, 2 * r, 2 * r), w); };
    auto star = [&] (float r, int n, int skip, float turn, Colour k, float w) { r *= breathe; juce::Path p; for (int s = 0; s < (n % skip == 0 ? skip : 1); ++s) for (int i = 0; i <= n; ++i) { const float a = turn + tau * (float) (s + i * skip) / (float) n; const P q = c + P (std::cos (a), std::sin (a)) * r; i == 0 ? p.startNewSubPath (q) : p.lineTo (q); } g.setColour (k.withAlpha (0.14f * on)); g.strokePath (p, brush (w * 5)); g.setColour (k.withAlpha (0.95f * on)); g.strokePath (p, brush (w)); };
    ring (372, 1.6f, gold, 0.95f); ring (360, 0.9f, gold, 0.7f); ring (306, 1.4f, gold, 0.95f); ring (214, 1.3f, cyan, 0.95f); ring (176, 1.0f, cyan, 0.8f); ring (84, 1.4f, rose, 0.95f);
    g.setColour (gold.withAlpha (0.95f * on)); for (int i = 0; i < 36; ++i) { const float a = t * 0.07f + tau * (float) i / 36; rune (g, c + P (std::cos (a), std::sin (a)) * 333 * breathe, 12, a + tau / 4, i, 2); } g.setColour (cyan.withAlpha (0.95f * on)); for (int i = 0; i < 24; ++i) { const float a = -t * 0.13f + tau * (float) i / 24; rune (g, c + P (std::cos (a), std::sin (a)) * 195 * breathe, 8.5f, a + tau / 4, 60 + i, 1.6f); }
    for (int i = 0; i < 72; ++i) { const float a = -t * 0.05f + tau * (float) i / 72; const P d { std::cos (a), std::sin (a) }; g.setColour (gold.withAlpha (0.7f * on)); g.drawLine ({ c + d * 376 * breathe, c + d * (i % 6 == 0 ? 396.0f : 384.0f) * breathe }, i % 6 == 0 ? 2.0f : 1.0f); }
    star (306, 7, 3, t * 0.09f, gold, 1.5f); star (176, 9, 4, -t * 0.17f, cyan, 1.3f); star (84, 8, 3, t * 0.3f, rose, 1.3f);
    for (int i = 0; i < 7; ++i) { const float a = t * 0.09f + tau * (float) i / 7; const P q = c + P (std::cos (a), std::sin (a)) * 306 * breathe; glow (g, q, 46, gold, 0.5f * on); g.setColour (hex (0x120a2a)); dot (g, q, 21); g.setColour (gold.withAlpha (on)); g.drawEllipse (around (q, 42, 42), 1.6f); g.drawEllipse (around (q, 34, 34), 0.8f); rune (g, q, 9, -a, 90 + i, 1.8f); }
    glow (g, c, 60 + 70 * level, juce::Colours::white, 0.5f + 0.4f * level); for (int i = 0; i < 70; ++i) { const float q = wrap (rnd (i, 1121) + t * (0.03f + 0.05f * rnd (i, 1122))), a = tau * rnd (i, 1123) + 0.5f * q; const P p = c + P (std::cos (a) * (110 + 420 * rnd (i, 1124)), std::sin (a) * 240 - 260 * q + 130); g.setColour ((i % 3 == 0 ? cyan : i % 3 == 1 ? gold : rose).withAlpha (std::sin (3.14f * q) * (0.6f + 0.4f * level))); dot (g, p, 1.1f + 1.5f * rnd (i, 1125)); }
}
// ---- woodblock sea, a light one ----
void blockStill (Graphics& g)
{
    sky (g, { { 0, hex (0x8fb4b8) }, { 0.16, hex (0xd9d6b8) }, { 0.5, hex (0xf3e4c4) }, { 1, hex (0xf0d8b0) } }); g.setGradientFill (juce::ColourGradient (hex (0xd8392e), 850, 120, hex (0xf08a5a), 850, 420, false)); dot (g, { 850, 260 }, 128);
    for (int i = 0; i < 6; ++i) { const float y = 180 + 38 * (float) i, x = 250 + 700 * rnd (i, 1201), w = 260 + 260 * rnd (i, 1202); g.setColour (hex (0xf8ecd2, 0.92f)); g.fillRoundedRectangle (x - w / 2, y, w, 15, 7.5f); g.fillRoundedRectangle (x - w / 2 + 60, y + 15, w * 0.6f, 13, 6.5f); g.setColour (hex (0x4a6a80, 0.5f)); g.drawLine (x - w / 2 + 8, y + 15, x + w / 2 - 30, y + 15, 1.1f); }
    juce::Path m; m.startNewSubPath (90, 520); m.quadraticTo (270, 440, 350, 290); m.lineTo (372, 296); m.lineTo (392, 286); m.lineTo (414, 296); m.lineTo (432, 290); m.quadraticTo (510, 440, 700, 520); m.closeSubPath(); g.setGradientFill (juce::ColourGradient (hex (0x35588a), 390, 290, hex (0xa9bcbc), 390, 520, false)); g.fillPath (m); juce::Path cap; cap.startNewSubPath (350, 290); cap.lineTo (372, 296); cap.lineTo (392, 286); cap.lineTo (414, 296); cap.lineTo (432, 290); cap.quadraticTo (448, 325, 466, 352); cap.lineTo (440, 338); cap.lineTo (424, 372); cap.lineTo (404, 340); cap.lineTo (384, 380); cap.lineTo (366, 342); cap.lineTo (344, 364); cap.lineTo (318, 348); cap.quadraticTo (336, 322, 350, 290); cap.closeSubPath(); g.setColour (hex (0xfcf6e8)); g.fillPath (cap);
    for (int i = 0; i < 2600; ++i) { g.setColour (hex (rnd (i, 1203) > 0.5f ? 0x8a6a40 : 0xffffff, 0.05f)); g.fillRect (rnd (i, 1204) * W, rnd (i, 1205) * H, 5 + 24 * rnd (i, 1206), 1.0f); }
}
void blockMoving (Graphics& g, float t, float level)
{
    const juce::uint32 deep[] = { 0x7fa8b4, 0x4f86a4, 0x2f6690, 0x1f4a78, 0x153358 };
    for (int k = 0; k < 5; ++k)
    {
        const float base = 520 + 58 * (float) k, len = 250 + 46 * (float) k, amp = (22 + 9 * (float) k) * (1 + 0.55f * level), go = t * (14 + 7 * (float) k) + 137 * (float) k; auto top = [&] (float x) { const float u = wrap ((x + go) / len), rise = u < 0.72f ? std::pow (u / 0.72f, 2.2f) : std::pow (juce::jmax (0.0f, 1 - (u - 0.72f) / 0.28f), 1.4f); return base - amp * 2 * rise + 7 * std::sin (x * 0.006f + t * 0.4f + (float) k); }; // swell that leans forward
        juce::Path p; p.startNewSubPath (-4, H + 4); for (float x = -4; x <= W + 8; x += 8) p.lineTo (x, top (x)); p.lineTo (W + 8, H + 4); p.closeSubPath(); g.setColour (hex (deep[k])); g.fillPath (p);
        for (int j = 1; j < 5; ++j) { juce::Path l; for (float x = -4; x <= W + 8; x += 10) { const float y = top (x) + (float) j * (8 + 2.0f * (float) k) + (float) j * 2; x < 0 ? l.startNewSubPath (x, y) : l.lineTo (x, y); } g.setColour (hex (0xf4ecd8, 0.42f - 0.075f * (float) j)); g.strokePath (l, juce::PathStrokeType (1.8f)); }
        juce::Path rim; for (float x = -4; x <= W + 8; x += 8) x < 0 ? rim.startNewSubPath (x, top (x)) : rim.lineTo (x, top (x)); g.setColour (hex (0xfcf6e6)); g.strokePath (rim, brush (3.4f + 0.5f * (float) k)); g.setColour (hex (0x12294a, 0.8f)); g.strokePath (rim, juce::PathStrokeType (1.2f), juce::AffineTransform::translation (0, -2.2f - 0.25f * (float) k));
        for (float n = std::floor (go / len) - 1; n < (go + W) / len + 1; ++n) { const float x = (n + 0.72f) * len - go; for (int j = 0; j < 9; ++j) { const float s = 3.5f + 5.5f * rnd (j, 1210 + k), dx = -34 + 8 * (float) j + 6 * std::sin (t * 1.3f + (float) j), y = top (juce::jlimit (0.0f, W, x + dx)) - 3 - 8 * rnd (j, 1220 + k); g.setColour (hex (0xfcf6e6)); dot (g, { x + dx, y }, s); g.setColour (hex (0x12294a, 0.5f)); g.drawEllipse (around ({ x + dx, y }, 2 * s, 2 * s), 0.9f); } }
    }
    for (int i = 0; i < 5; ++i) bird (g, { 980 + 24 * (float) i + 20 * std::sin (t * 0.3f), 130 + 13 * (float) (i % 3) + 8 * std::sin (t * 0.5f + (float) i) }, 12, std::sin (t * 3.6f + (float) i * 1.1f), hex (0x23324a));
}
// ---- summer festival ----
constexpr float river = 590;
void festivalSky (Graphics& g)
{
    sky (g, { { 0, hex (0x060a26) }, { 0.6, hex (0x1a1f58) }, { 1, hex (0x5a3a7c) } }, 0, river); stars (g, 260, 1301, 420, 0.8f); streaks (g, 9, 1302, 300, 500, hex (0x9a7ac8), 0.3f); ridge (g, 560, 130, 1303, hex (0x1c1a4c)); ridge (g, 592, 60, 1304, hex (0x100f30), 2.2f);
    for (int i = 0; i < 34; ++i) { const float x = 20 + 37 * (float) i, y = 566 + 6 * std::sin ((float) i * 0.9f); glow (g, { x, y }, 24, hex (0xff7a3a), 0.65f); g.setColour (hex (i % 3 == 0 ? 0xfff0d0 : 0xff6a42)); g.fillRoundedRectangle (around ({ x, y }, 9, 12), 4); }
}
void festivalStill (Graphics& g)
{
    mirrored (g, river, 0.95f, hex (0x0a0c2c), 0.32f, festivalSky); for (int i = 0; i < 6; ++i) haze (g, { 150 + 190 * (float) i, 640 + 14 * rnd (i, 1305) }, 210, 34, hex (0xff8a5a), 0.3f); const Colour k = hex (0x080718); juce::Path bank; bank.startNewSubPath (0, 742); bank.quadraticTo (380, 716, 760, 748); bank.quadraticTo (1020, 766, W, 730); bank.lineTo (W, H); bank.lineTo (0, H); bank.closeSubPath(); g.setColour (k); g.fillPath (bank);
    auto person = [&] (float x, float y, float s, bool bun, bool fan) { g.setColour (k); dot (g, { x, y - 62 * s }, 8.5f * s); if (bun) dot (g, { x + 5 * s, y - 72 * s }, 4.6f * s); juce::Path b; b.startNewSubPath (x - 8 * s, y - 52 * s); b.lineTo (x + 8 * s, y - 52 * s); b.lineTo (x + 11 * s, y - 28 * s); b.lineTo (x + 9 * s, y + 4 * s); b.lineTo (x - 9 * s, y + 4 * s); b.lineTo (x - 11 * s, y - 28 * s); b.closeSubPath(); g.fillPath (b); juce::Path sleeve; sleeve.addQuadrilateral (x + 6 * s, y - 50 * s, x + 21 * s, y - 34 * s, x + 17 * s, y - 20 * s, x + 6 * s, y - 32 * s); g.fillPath (sleeve); if (fan) { dot (g, { x + 25 * s, y - 40 * s }, 7.5f * s); } g.setColour (hex (0xd84a5a, 0.85f)); g.fillRect (x - 10.5f * s, y - 36 * s, 21 * s, 6.5f * s); };
    person (330, 740, 1.25f, true, true); person (372, 742, 1.38f, false, false); person (880, 756, 1.2f, false, true); person (915, 757, 0.85f, true, false); person (1010, 752, 1.3f, true, false);
}
void festivalMoving (Graphics& g, float t, float level)
{
    auto shell = [&] (int slot, bool mirror)
    {
        const float every = 2.9f + 0.45f * (float) slot, q = t / every + rnd (slot, 1311), u = wrap (q) * every; const int n = (int) q * 7 + slot; const P top { 120 + 1000 * rnd (n, 1312), 100 + 230 * rnd (n, 1313) }; const float size = (120 + 110 * rnd (n, 1314)) * (0.9f + 0.3f * level), hue = rnd (n, 1315), dim = mirror ? 0.45f : 1.0f; const bool willow = rnd (n, 1316) > 0.6f;
        auto at = [&] (P p) { return mirror ? P (p.x + 4 * std::sin (t * 3 + p.y * 0.1f), river + (river - p.y) * 0.3f) : p; };
        if (u < 0.6f) { const float r = 1 - std::pow (1 - u / 0.6f, 2.0f); const P p { top.x + 8 * std::sin (u * 9), river - 20 + (top.y - river + 20) * r }; g.setGradientFill (juce::ColourGradient (hex (0xffe2a0, 0.9f * dim), at (p).x, at (p).y, hex (0xffa050, 0), at (p + P (0, 70)).x, at (p + P (0, 70)).y, false)); g.drawLine ({ at (p), at (p + P (0, 70)) }, 2.4f); return; }
        const float a = u - 0.6f, life = willow ? 2.2f : 1.7f; if (a > life) return; const float fade = std::pow (1 - a / life, 0.75f); const Colour tint = willow ? hex (0xffc860) : Colour::fromHSV (hue, 0.6f, 1, 1);
        glow (g, at (top), size * (mirror ? 0.9f : 1.7f), tint, 0.42f * fade * dim); if (a < 0.18f && ! mirror) glow (g, top, size * 0.5f, juce::Colours::white, 1 - a / 0.18f);
        for (int ringNo = 0; ringNo < (mirror ? 1 : 4); ++ringNo)
        {
            const int rays = 58 - 13 * ringNo; const float part = 1 - 0.23f * (float) ringNo; const Colour k = willow ? tint : ringNo == 3 ? juce::Colours::white : Colour::fromHSV (wrap (hue + (ringNo % 2 ? 0.12f : 0.0f)), 0.62f, 1, 1); juce::Path lines, heads;
            for (int i = 0; i < rays; ++i)
            {
                const float d = tau * ((float) i + 0.5f * (float) (ringNo % 2)) / (float) rays, r = size * part * (0.94f + 0.12f * rnd (i, 1317 + ringNo)); const P dir { std::cos (d), std::sin (d) }; auto along = [&] (float when) { const float x = juce::jmax (0.0f, when); return top + dir * r * (1 - std::exp (-x * 3.6f)) + P (0, (willow ? 34.0f : 16.0f) * x * x); };
                const P e = at (along (a)), m = at (along (a - (willow ? 0.3f : 0.1f))), s = at (along (a - (willow ? 0.7f : 0.24f))); lines.startNewSubPath (s); lines.quadraticTo (m, e); if (std::sin (t * 23 + (float) i * 2.1f) > -0.6f) heads.addEllipse (around (e, 4.6f, 4.6f));
            }
            g.setColour (k.withAlpha (0.22f * fade * dim)); g.strokePath (lines, brush (5)); g.setColour (k.withAlpha (0.8f * fade * dim)); g.strokePath (lines, brush (1.7f)); g.setColour (k.interpolatedWith (juce::Colours::white, 0.65f).withAlpha (fade * dim)); g.fillPath (heads);
        }
    };
    { Graphics::ScopedSaveState water (g); g.reduceClipRegion (0, (int) river, (int) W, 112); for (int s = 0; s < 6; ++s) shell (s, true); } for (int s = 0; s < 6; ++s) shell (s, false); ripples (g, 100, 1321, river + 4, t, hex (0xffc8a0), 0.32f + 0.25f * level, 712);
}
// ---- late-night room ----
void roomStill (Graphics& g)
{
    { Graphics::ScopedSaveState s (g); g.reduceClipRegion (190, 40, 860, 500); sky (g, { { 0, hex (0x10163e) }, { 0.6, hex (0x3a2f72) }, { 1, hex (0xb05a86) } }, 40, 540); glow (g, { 860, 150 }, 160, hex (0xfff4d8), 0.45f); g.setColour (hex (0xfff6e0)); dot (g, { 860, 150 }, 34); streaks (g, 8, 1401, 120, 330, hex (0xa58ad8), 0.4f);
      for (int k = 0; k < 3; ++k) { float x = 180; for (int i = 0; x < 1060; ++i) { const float w = 44 + 40 * rnd (i, 1410 + k), h = (210 - 44 * (float) k) * (0.45f + 0.6f * rnd (i, 1420 + k)); g.setColour (hex (0x4a3f86).interpolatedWith (hex (0x15143a), (float) k / 2)); g.fillRect (x, 540 - h, w, h); for (float y = 548 - h; y < 536; y += 12) for (float xx = x + 6; xx < x + w - 7; xx += 10) if (const float r = rnd ((int) (xx * 5 + y * 77), 1430 + k); r < 0.3f) { g.setColour (hex (r < 0.07f ? 0x8fdcff : 0xffcf8a, 0.85f)); g.fillRect (xx, y, 4.5f, 6.0f); } x += w + 4; } } }
    g.setColour (hex (0x2a1a34)); juce::Path wall; wall.addRectangle (0.0f, 0.0f, W, H); wall.addRectangle (190.0f, 40.0f, 860.0f, 500.0f); wall.setUsingNonZeroWinding (false); g.setGradientFill (juce::ColourGradient (hex (0x3a2442), 0, 0, hex (0x1d1228), 0, 640, false)); g.fillPath (wall); g.setColour (hex (0x6a4550)); g.drawRect (178.0f, 28.0f, 884.0f, 524.0f, 13.0f); for (float x : { 476.0f, 762.0f }) g.fillRect (x, 40.0f, 9.0f, 500.0f); g.fillRect (190.0f, 210.0f, 860.0f, 7.0f); g.setColour (hex (0x8a5c5c)); g.fillRect (160.0f, 546.0f, 920.0f, 16.0f);
    for (int s : { 0, 1 }) { juce::Path c; const float x = s == 0 ? 120.0f : 1120.0f, d = s == 0 ? 1.0f : -1.0f; c.startNewSubPath (x - 130 * d, 0); c.lineTo (x + 130 * d, 0); c.cubicTo (x + 120 * d, 220, x + 40 * d, 330, x + 10 * d, 400); c.cubicTo (x + 30 * d, 480, x + 60 * d, 560, x + 60 * d, 640); c.lineTo (x - 130 * d, 640); c.closeSubPath(); g.setGradientFill (juce::ColourGradient (hex (0x7a3a5c), x - 130 * d, 0, hex (0x4a2446), x + 130 * d, 0, false)); g.fillPath (c); for (int i = 0; i < 5; ++i) { juce::Path f; f.startNewSubPath (x + (-80 + 44 * (float) i) * d, 0); f.cubicTo (x + (-80 + 40 * (float) i) * d, 200, x + (-60 + 16 * (float) i) * d, 320, x + (-60 + 14 * (float) i) * d, 640); g.setColour (hex (0x2a1230, 0.35f)); g.strokePath (f, brush (4)); } }
    for (int i = 0; i < 25; ++i) { const float u = (float) i / 24; const P c { 20 + 1200 * u, 18 + 46 * std::sin (u * 3.14159f * 4) * std::sin (u * 3.14159f * 4) }; glow (g, c, 26, hex (0xffc87a), 0.6f); g.setColour (hex (0xfff0c8)); dot (g, c, 3.4f); }
    g.setGradientFill (juce::ColourGradient (hex (0x8a5440), 0, 640, hex (0x4a2a2c), 0, H, false)); g.fillRect (0.0f, 640.0f, W, 160.0f); g.setColour (hex (0xc08058)); g.fillRect (0.0f, 636.0f, W, 7.0f);
    g.setColour (hex (0x17121f)); g.fillRoundedRectangle (520, 424, 330, 196, 12); g.setColour (hex (0x0d2230)); g.fillRoundedRectangle (530, 434, 310, 172, 6); g.setColour (hex (0x17121f)); g.fillRect (668.0f, 618.0f, 34.0f, 22.0f); g.fillRoundedRectangle (620, 634, 130, 9, 4); // monitor
    for (float x : { 430.0f, 868.0f }) { g.setColour (hex (0x1c1626)); g.fillRoundedRectangle (x, 500, 72, 138, 8); for (float y : { 534.0f, 592.0f }) { const float r = y < 560 ? 15.0f : 25.0f; g.setColour (hex (0x3a3048)); dot (g, { x + 36, y }, r); g.setColour (hex (0x120e1a)); dot (g, { x + 36, y }, r * 0.62f); } } // speakers
    g.setColour (hex (0x231a30)); g.fillRoundedRectangle (520, 664, 330, 42, 7); for (int i = 0; i < 24; ++i) { g.setColour (hex (0xf4ead8)); g.fillRoundedRectangle (528 + 13.1f * (float) i, 678, 12, 24, 2); } g.setColour (hex (0x1a1424)); for (int i = 0; i < 23; ++i) if (const int k = i % 7; k != 2 && k != 6) g.fillRect (536.5f + 13.1f * (float) i, 678.0f, 7.0f, 14.0f); // little keyboard
    g.setColour (hex (0x33202c)); g.fillRoundedRectangle (1016, 624, 92, 14, 6); juce::Path lamp; lamp.startNewSubPath (1062, 628); lamp.lineTo (1096, 540); lamp.lineTo (1022, 474); g.strokePath (lamp, brush (7)); juce::Path shade; shade.addQuadrilateral (1034, 452, 1052, 476, 1000, 532, 962, 482); g.setColour (hex (0xe07a4a)); g.fillPath (shade);
    g.setColour (hex (0xd86a4a)); g.fillRoundedRectangle (182, 590, 62, 50, 9); for (int i = 0; i < 13; ++i) { const float a = -2.9f + 2.6f * (float) i / 12, l = 66 + 36 * rnd (i, 1440); const P b { 213, 594 }, e = b + P (std::cos (a), std::sin (a)) * l, m = (b + e) * 0.5f, n = P (-std::sin (a), std::cos (a)) * 11; juce::Path f; f.startNewSubPath (b); f.quadraticTo (m + n, e); f.quadraticTo (m - n, b); f.closeSubPath(); g.setColour (hex (i % 2 ? 0x3f8a6a : 0x5cb07a)); g.fillPath (f); } // plant
    g.setColour (hex (0xf0dcc8)); g.fillRoundedRectangle (382, 660, 40, 38, 7); g.drawEllipse (416, 668, 18, 19, 4); g.setColour (hex (0x5a3024)); g.fillEllipse (386, 658, 32, 7);
}
void roomMoving (Graphics& g, float t, float level)
{
    { Graphics::ScopedSaveState s (g); g.reduceClipRegion (190, 40, 860, 500); g.excludeClipRegion ({ 520, 424, 330, 196 }); g.excludeClipRegion ({ 430, 500, 72, 138 }); g.excludeClipRegion ({ 868, 500, 72, 138 }); for (float x : { 476.0f, 762.0f }) g.excludeClipRegion ({ (int) x, 40, 9, 500 }); g.excludeClipRegion ({ 190, 210, 860, 7 }); for (int i = 0; i < 90; ++i) { const float y = 30 + wrap (rnd (i, 1451) + t * (0.8f + 0.5f * rnd (i, 1452))) * 540, x = 190 + 880 * rnd (i, 1453); g.setColour (hex (0xcfd8ff, 0.2f)); g.drawLine (x, y, x - 3, y + 22, 1); } for (int i = 0; i < 18; ++i) { const float q = wrap (rnd (i, 1454) + t * 0.028f * (0.6f + rnd (i, 1455))), x = 200 + 840 * rnd (i, 1456) + 3 * std::sin (q * 30), y = 45 + 500 * q; g.setColour (hex (0xe4ecff, 0.22f)); g.fillRoundedRectangle (x - 1, y - 38, 2.0f, 38.0f, 1); g.setColour (hex (0xf4f8ff, 0.6f)); dot (g, { x, y }, 2.7f); } }
    const Colour line = hex (0x5fffd0); juce::Path w; for (int i = 0; i <= 75; ++i) { const float u = (float) i / 75, y = 520 + (7 + 62 * level) * std::sin (u * 18 + t * 3) * std::sin (u * 3.14159f) * (0.6f + 0.4f * std::sin (u * 41 - t * 5)); i == 0 ? w.startNewSubPath (540, y) : w.lineTo (540 + 290 * u, y); } g.setColour (line.withAlpha (0.2f)); g.strokePath (w, brush (8)); g.setColour (line); g.strokePath (w, brush (2)); haze (g, { 685, 630 }, 300, 60, hex (0x4fd8c8), 0.28f + 0.3f * level);
    juce::Path beam; beam.addQuadrilateral (968, 490, 1012, 528, 990, 668, 820, 660); g.setGradientFill (juce::ColourGradient (hex (0xffdc98, 0.55f), 990, 510, hex (0xffdc98, 0.06f), 910, 668, false)); g.fillPath (beam); glow (g, { 992, 512 }, 150 + 60 * level, hex (0xffc070), 0.55f); haze (g, { 900, 662 }, 170, 26, hex (0xffd890), 0.5f);
    const P c { 366, 546 }; const Colour fur = hex (0x120c1c); g.setColour (fur); // the cat on the sill
    { juce::Path b; b.startNewSubPath (c.x - 40, c.y); b.cubicTo (c.x - 50, c.y - 62, c.x - 22, c.y - 88, c.x + 2, c.y - 92); b.cubicTo (c.x + 30, c.y - 80, c.x + 34, c.y - 30, c.x + 34, c.y); b.closeSubPath(); g.fillPath (b); const float turn = 2.5f * std::sin (t * 0.35f), ear = std::sin (t * 0.9f) > 0.96f ? 3.0f : 0.0f; const P h { c.x + 10 + turn, c.y - 104 }; g.fillEllipse (around (h, 50, 42)); juce::Path e; e.addTriangle (h.x - 23, h.y - 8, h.x - 4, h.y - 18, h.x - 20, h.y - 38 + ear); e.addTriangle (h.x + 23, h.y - 8, h.x + 4, h.y - 18, h.x + 20, h.y - 38); g.fillPath (e); juce::Path tail; const float s = std::sin (t * 1.1f), s2 = std::sin (t * 1.1f - 0.9f); tail.startNewSubPath (c.x - 30, c.y - 6); tail.cubicTo (c.x - 78, c.y + 4, c.x - 74, c.y + 46, c.x - 64 + 9 * s, c.y + 62); tail.quadraticTo (c.x - 58 + 14 * s2, c.y + 80, c.x - 72 + 22 * s2, c.y + 84); g.strokePath (tail, brush (10)); g.setColour (hex (0xffc87a, 0.55f)); juce::Path rim; rim.startNewSubPath (c.x + 16, c.y - 84); rim.cubicTo (c.x + 32, c.y - 70, c.x + 34, c.y - 30, c.x + 34, c.y - 2); g.strokePath (rim, brush (2)); }
    for (int i = 0; i < 4; ++i) { const float q = wrap (t * 0.16f + 0.25f * (float) i); juce::Path p; for (int k = 0; k < 9; ++k) { const float u = (float) k / 8; const P a { 402 + 7 * std::sin (u * 5 + t * 1.4f + (float) i * 2) * (0.4f + u), 656 - 56 * q - 26 * u }; k == 0 ? p.startNewSubPath (a) : p.lineTo (a); } g.setColour (hex (0xfff2e4, 0.32f * std::sin (3.14f * q))); g.strokePath (p, brush (4)); }
}
}
Painter painterC (int scene)
{
    switch (scene) { case sceneSummer: return { summerStill, summerMoving }; case sceneComet: return { cometStill, cometMoving }; case sceneTrain: return { trainStill, trainMoving }; case sceneTown: return { townStill, townMoving }; case sceneAlley: return { alleyStill, alleyMoving }; case sceneTorii: return { toriiStill, toriiMoving };
                     case sceneIslands: return { islandStill, islandMoving }; case sceneArcane: return { arcaneStill, arcaneMoving }; case sceneWoodblock: return { blockStill, blockMoving }; case sceneFestival: return { festivalStill, festivalMoving }; case sceneRoom: return { roomStill, roomMoving }; default: return { nullptr, nullptr }; }
}
}
