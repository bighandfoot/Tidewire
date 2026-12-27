#include "PresetRecipes.h"

// Init and the first 100 original sounds; the others are in the PresetsXxx.cpp files. New ones go at the end: projects remember the position.
// Each one is a short recipe: sources, filter, movement, macros, effects.
// The number after the category is the output trim, set by measuring every preset (see Tests/CheckEngine.cpp).
namespace tw
{
namespace
{
using namespace recipes;

void futureBass (Bank& b)
{
    const char* c = "Future Bass";
    sawStack (b.add ("Velvet Skyline", c, 0.635f), 9, 0.30f, 1, 7, 0.36f, 0.5f).sub (subTri, -1, 0.35f)
        .filter (low24, 6500, 0.08f, 0.1f, 0.2f).lfo (1, d4, duck())
        .macro (1, "Open", { { fCutoff, 0.22f }, { bLevel, 0.25f } }).depth (2, "Pump", 0.7f, srcLfo1, { { aLevel, -0.68f }, { bLevel, -0.5f }, { sLevel, -0.35f } })
        .macro (3, "Wide", { { aDetune, 0.25f }, { spMix, 0.45f } }).macro (4, "Space", { { rvMix, 0.35f }, { dlMix, 0.2f } })
        .spread (4, 0.25f, 0.35f, 0.1f).comp (-16, 3, 3).delay (d8dot, 0.3f, 0.06f).reverb (0.6f, 2.2f, 0.16f);
    sawStack (b.add ("Paper Lanterns", c, 0.603f), 7, 0.26f, 1, 5, 0.3f, 0.45f).filter (low12, 5200, 0.12f).lfo (1, d8, gate (0.55f))
        .set (aLevel, 0.12f).set (bLevel, 0.05f).depth (1, "Gate", 0.9f, srcLfo1, { { aLevel, 0.65f }, { bLevel, 0.5f } }).macro (2, "Glow", { { fCutoff, 0.2f }, { fReso, 0.2f } })
        .macro (3, "Fifths", { { nLevel, 0.3f }, { bDetune, 0.35f } }).macro (4, "Echo", { { dlMix, 0.4f }, { rvMix, 0.2f } })
        .noise (pink, 0.7f, 0.05f).chorus (0.4f, 0.3f, 0.25f).delay (d8dot, 0.42f, 0.12f).reverb (0.55f, 1.8f, 0.15f);
    b.add ("Sugar Static", c, 0.516f).osc (A, tOddEven, 0.8f, 0.65f).uni (A, 8, 0.34f).osc (B, tFour, 0.7f, 0.4f, 1).uni (B, 6, 0.28f).noise (digital, 0.8f, 0.08f)
        .voices (8).velo (0.3f).env (1, 0.004f, 1, 0.9f, 0.14f).filter (low24, 4800, 0.15f, 0.2f).lfo (1, d4, gateTriple()).lfo (2, bar1, round(), freeRun)
        .depth (1, "Triplet", 0.85f, srcLfo1, { { aLevel, 0.4f }, { bLevel, 0.35f }, { fCutoff, 0.15f } }).set (aLevel, 0.3f).set (bLevel, 0.15f)
        .macro (2, "Fizz", { { nLevel, 0.4f }, { dsDrive, 0.35f } }).macro (3, "Tone", { { aPos, -0.6f }, { fCutoff, 0.15f } }).macro (4, "Room", { { rvMix, 0.4f } })
        .mod (srcLfo2, aPos, 0.15f).drive (soft, 0.2f, 0.6f).reverb (0.45f, 1.4f, 0.14f);
    sawStack (b.add ("Cloud Arcade", c, 0.572f), 7, 0.24f, 0, 5, 0.2f, 0.5f).osc (B, tPulse, 0.2f, 0.5f, 1).warp (B, wQuantize, 0.25f).filter (low12, 7500, 0.1f)
        .lfo (1, d8, duck()).lfo (2, d2, steps()).mod (srcLfo2, bPos, 0.3f)
        .depth (1, "Bounce", 0.6f, srcLfo1, { { aLevel, -0.65f }, { bLevel, -0.4f } }).macro (2, "8-bit", { { bWarp, 0.7f }, { dsMix, 0.85f } })
        .macro (3, "Dim", { { fCutoff, -0.35f } }).macro (4, "Sky", { { rvMix, 0.35f }, { rvDecay, 0.2f }, { dlMix, 0.15f } })
        .drive (crush, 0.65f, 0.05f).delay (d8, 0.35f, 0.08f).reverb (0.6f, 2.0f, 0.14f);
    sawStack (b.add ("Neon Orchard", c, 0.603f), 9, 0.32f, 0, 5, 0.22f, 0.5f).osc (B, tVowels, 0.1f, 0.6f).filter (low24, 7000, 0.1f)
        .lfo (1, d2, talk()).lfo (2, d4, duck()).depth (1, "Say", 0.6f, srcLfo1, { { bPos, 0.9f } }).depth (2, "Pump", 0.55f, srcLfo2, { { aLevel, -0.65f }, { bLevel, -0.5f } })
        .macro (3, "Voice", { { bLevel, 0.35f }, { aLevel, -0.35f } }).macro (4, "Space", { { rvMix, 0.35f }, { chMix, 0.3f } })
        .chorus (0.3f, 0.35f, 0.2f).reverb (0.62f, 2.4f, 0.18f);
    sawStack (b.add ("Halcyon Drop", c, 0.374f), 11, 0.38f, 0, 7, 0.3f, 0.5f).osc (B, tFifths, 0.8f, 0.5f, 1).sub (subRound, -1, 0.45f).noise (white, 0.6f, 0.04f, false)
        .filter (low24, 9000, 0.05f, 0.15f).env (2, 0.001f, 0.35f, 0, 0.2f).mod (srcEnv2, fCutoff, 0.1f).lfo (1, d4, duck())
        .depth (1, "Pump", 0.8f, srcLfo1, { { aLevel, -0.68f }, { bLevel, -0.5f }, { sLevel, -0.45f } }).macro (2, "Bright", { { bLevel, 0.3f }, { eqHiGain, 0.12f }, { fCutoff, 0.1f } })
        .macro (3, "Glue", { { coThresh, -0.3f }, { dsMix, 0.5f } }).macro (4, "Hall", { { rvMix, 0.35f }, { rvSize, 0.3f } })
        .drive (tube, 0.25f, 0.15f).eq (140, -1, 7000, 1).comp (-18, 4, 4, 0.8f, true).reverb (0.7f, 2.8f, 0.18f);
    sawStack (b.add ("Soft Collision", c, 0.556f), 7, 0.28f, 1, 5, 0.3f, 0.35f).filter (low24, 900, 0.22f, 0.15f, 0.3f).lfo (1, d8, wobble())
        .depth (1, "Wobble", 0.75f, srcLfo1, { { fCutoff, 0.35f }, { aLevel, 0.15f } }).macro (2, "Open", { { fCutoff, 0.22f } })
        .macro (3, "Bite", { { fReso, 0.35f }, { fDrive, 0.5f } }).macro (4, "Space", { { rvMix, 0.35f }, { dlMix, 0.2f } })
        .chorus (0.5f, 0.3f, 0.2f).delay (d8dot, 0.3f, 0.08f).reverb (0.5f, 1.8f, 0.15f);
    sawStack (b.add ("Tidal Bloom", c, 0.519f), 9, 0.33f, 1, 7, 0.4f, 0.4f).env (1, 0.35f, 1, 1, 0.6f).filter (low24, 700, 0.12f, 0.1f).env (2, 0.9f, 1.5f, 0.75f, 0.6f)
        .mod (srcEnv2, fCutoff, 0.3f).lfo (1, bar1, round(), freeRun).mod (srcLfo1, aDetune, 0.08f)
        .macro (1, "Swell", { { e1Attack, 0.25f }, { e2Attack, 0.25f } }).macro (2, "Crest", { { fCutoff, 0.2f }, { bLevel, 0.25f } })
        .macro (3, "Phase", { { phMix, 0.5f } }).macro (4, "Wash", { { rvMix, 0.45f }, { rvDecay, 0.25f } })
        .phaser (0.15f, 0.5f, 900, 0.4f, 0.1f).reverb (0.75f, 3.5f, 0.25f);
    b.add ("Kite Season", c, 0.528f).osc (A, tSineSaw, 0.85f, 0.2f, 1).uni (A, 7, 0.25f).osc (B, tFmSoft, 0.35f, 0.2f, 1, 7).uni (B, 3, 0.15f).voices (8).velo (0.3f).env (1, 0.003f, 1, 0.9f, 0.2f)
        .filter (low12, 6500, 0.1f).lfo (1, d16, gate (0.45f)).lfo (2, d2, stagger()).mod (srcLfo2, fCutoff, 0.12f)
        .depth (1, "Flutter", 0.9f, srcLfo1, { { aLevel, 0.55f }, { bLevel, 0.4f } }).macro (2, "Wind", { { nLevel, 0.4f } }).macro (3, "Height", { { fCutoff, 0.18f }, { bLevel, 0.3f } })
        .macro (4, "Trail", { { dlMix, 0.35f }, { dlFeed, 0.3f } }).noise (white, 0.7f, 0.02f).delay (d8dot, 0.45f, 0.16f).reverb (0.55f, 2, 0.18f);
    b.add ("Peach Voltage", c, 0.729f).osc (A, tPulse, 0.05f, 0.6f).uni (A, 7, 0.22f).osc (B, tSyncSaw, 0.15f, 0.4f).uni (B, 5, 0.26f).voices (8).velo (0.35f).env (1, 0.003f, 0.8f, 0.85f, 0.16f)
        .filter (ladder, 3800, 0.18f, 0.2f, 0.2f).env (2, 0.001f, 0.3f, 0, 0.2f).mod (srcEnv2, bPos, 0.45f).mod (srcEnv2, fCutoff, 0.12f).lfo (1, d4, duck())
        .macro (1, "Tear", { { bPos, 0.5f }, { bLevel, 0.3f } }).depth (2, "Pump", 0.5f, srcLfo1, { { aLevel, -0.55f }, { bLevel, -0.38f } })
        .macro (3, "Warmth", { { fCutoff, -0.2f }, { dsDrive, 0.3f } }).macro (4, "Space", { { rvMix, 0.35f }, { dlMix, 0.2f } })
        .drive (tube, 0.2f, 0.5f).delay (d8, 0.3f, 0.06f).reverb (0.5f, 1.7f, 0.15f);
    sawStack (b.add ("Satin Engine", c, 0.516f), 7, 0.27f, 0, 5, 0.2f, 0.45f).osc (B, tFour, 1, 0.45f, -1).filter (low24, 600, 0.25f, 0.2f).lfo (1, d4t, wobble())
        .lfo (2, bar1, triangle(), freeRun).depth (1, "Chop", 0.8f, srcLfo1, { { fCutoff, 0.42f }, { gMaster, 0.04f } }).macro (2, "Colour", { { fReso, 0.4f }, { fCutoff, 0.1f } })
        .macro (3, "Smear", { { aDetune, 0.35f }, { phMix, 0.45f } }).macro (4, "Room", { { rvMix, 0.35f } }).mod (srcLfo2, aPan, 0.12f, true)
        .phaser (0.2f, 0.5f, 700, 0.4f, 0.05f).reverb (0.45f, 1.5f, 0.14f);
    sawStack (b.add ("Morning Overdrive", c, 0.408f), 9, 0.35f, 1, 7, 0.32f, 0.55f).sub (subSaw, -1, 0.3f).filter (low24, 8500, 0.05f, 0.35f).lfo (1, d4, duck())
        .macro (1, "Push", { { dsDrive, 0.45f }, { coGain, 0.1f } }).depth (2, "Pump", 0.65f, srcLfo1, { { aLevel, -0.65f }, { bLevel, -0.5f }, { sLevel, -0.3f } })
        .macro (3, "Muffle", { { fCutoff, -0.4f } }).macro (4, "Space", { { rvMix, 0.35f } }).drive (soft, 0.4f, 0.7f).eq (120, 1, 6500, 2).comp (-20, 4, 4, 0.7f, true).reverb (0.55f, 1.9f, 0.14f);
    pluck (b.add ("Little Comets", c, 0.628f).osc (A, tSineSaw, 0.9f, 0.7f).uni (A, 5, 0.2f).osc (B, tFmGlass, 0.35f, 0.3f, 1), 0.45f, 0.35f, 500, 0.42f)
        .macro (1, "Length", { { e1Decay, 0.15f }, { e2Decay, 0.15f } }).macro (2, "Spark", { { bLevel, 0.4f }, { bPos, 0.4f } }).macro (3, "Open", { { fCutoff, 0.25f } })
        .macro (4, "Trail", { { dlMix, 0.35f }, { rvMix, 0.2f } }).delay (d8dot, 0.45f, 0.22f).reverb (0.55f, 2, 0.2f);
    pluck (b.add ("Glasshouse Drops", c, 0.709f).osc (A, tFmGlass, 0.25f, 0.6f).uni (A, 3, 0.12f).osc (B, tPipe, 0.2f, 0.5f, 1).noise (crackle, 0.4f, 0.12f), 0.6f, 0.5f, 500, 0.3f)
        .macro (1, "Shatter", { { aPos, 0.6f }, { nLevel, 0.3f } }).macro (2, "Length", { { e1Decay, 0.15f }, { e1Release, 0.12f } }).macro (3, "Shine", { { fCutoff, 0.4f }, { eqHiGain, 0.2f } })
        .macro (4, "Space", { { rvMix, 0.4f }, { dlMix, 0.2f } }).mod (srcVelocity, aPos, 0.15f).eq (150, 0, 6000, 1).delay (d8, 0.4f, 0.15f).reverb (0.7f, 3, 0.25f);
    pluck (b.add ("Ribbon Snap", c, 0.750f).osc (A, tFour, 0.65f, 0.7f).uni (A, 7, 0.24f).osc (B, tSineSaw, 1, 0.45f, 1).uni (B, 5, 0.3f), 0.28f, 0.2f, 700, 0.45f)
        .macro (1, "Snap", { { fReso, 0.4f }, { e2Decay, -0.1f } }).macro (2, "Length", { { e1Decay, 0.2f }, { e2Decay, 0.15f } }).macro (3, "Wide", { { aDetune, 0.3f }, { chMix, 0.4f } })
        .macro (4, "Echo", { { dlMix, 0.35f }, { dlFeed, 0.25f } }).chorus (0.6f, 0.3f, 0.1f).delay (d16, 0.5f, 0.14f).reverb (0.45f, 1.5f, 0.15f);
    pluck (b.add ("Bubble Parade", c, 0.701f).osc (A, tFmSoft, 0.2f, 0.8f).tight (A).osc (B, tTilt, 0.5f, 0.3f).uni (B, 5, 0.2f), 0.22f, 0.12f, 1200, 0.25f).env (3, 0.001f, 0.045f, 0, 0.05f)
        .mod (srcEnv3, aSemi, 0.5f).macro (1, "Pop", { { aPos, 0.4f }, { e3Decay, 0.12f } }).macro (2, "Length", { { e1Decay, 0.18f } }).macro (3, "Fuzz", { { bLevel, 0.4f }, { dsMix, 0.5f } })
        .macro (4, "Space", { { rvMix, 0.35f }, { dlMix, 0.25f } }).drive (soft, 0.35f, 0.1f).delay (d8dot, 0.35f, 0.12f).reverb (0.4f, 1.4f, 0.14f);
    b.add ("Hologram Choir", c, 0.902f).osc (A, tVowels, 0.2f, 0.7f).uni (A, 3, 0.12f, 0.6f).osc (B, tSineSaw, 0.8f, 0.35f).uni (B, 7, 0.28f).mono (0.06f).velo (0.4f).env (1, 0.01f, 0.8f, 0.9f, 0.15f)
        .filter (low12, 8000, 0.05f).lfo (1, d8, talk()).depth (1, "Chop", 0.55f, srcLfo1, { { aPos, 0.7f } }).macro (2, "Vowel", { { aPos, 0.5f } }).macro (3, "Body", { { bLevel, 0.4f } })
        .macro (4, "Space", { { rvMix, 0.35f }, { dlMix, 0.25f } }).vibrato().chorus (0.5f, 0.35f, 0.25f).delay (d8dot, 0.38f, 0.16f).reverb (0.6f, 2.3f, 0.2f);
    b.add ("Chirp Theory", c, 0.504f).osc (A, tFormant, 0.35f, 0.75f).uni (A, 2, 0.1f, 0.8f, 0.6f).osc (B, tVowels, 0.6f, 0.45f, 1).mono (0.09f).velo (0.4f).env (1, 0.003f, 0.5f, 0.8f, 0.12f)
        .env (2, 0.001f, 0.18f, 0, 0.1f).env (3, 0.001f, 0.06f, 0, 0.05f).mod (srcEnv2, aPos, 0.45f).mod (srcEnv3, aSemi, 0.29f).mod (srcEnv3, bSemi, 0.29f).filter (peak, 1800, 0.35f, 0.1f, 0.5f)
        .macro (1, "Chirp", { { aPos, 0.4f }, { e2Decay, 0.12f } }).macro (2, "Throat", { { fReso, 0.4f }, { fCutoff, -0.12f } }).macro (3, "Glide", { { gGlide, 0.25f }, { bLevel, 0.25f } })
        .macro (4, "Space", { { rvMix, 0.35f }, { dlMix, 0.25f } }).vibrato (5.6f).drive (soft, 0.2f, 0.4f).delay (d8, 0.35f, 0.14f).reverb (0.5f, 1.8f, 0.18f);
    b.add ("Yonder Voice", c, 0.950f).osc (A, tChoir, 0.3f, 0.75f).uni (A, 4, 0.16f, 0.7f).osc (B, tTalker, 0.1f, 0.3f).mono (0.12f).velo (0.4f).env (1, 0.025f, 0.8f, 0.9f, 0.25f)
        .filter (vowel, 900, 0.35f, 0, 0.2f, 0.5f).lfo (1, d2, stagger()).mod (srcLfo1, bPos, 0.3f).noise (pink, 0.7f, 0.05f)
        .macro (1, "Mouth", { { fCutoff, 0.35f }, { aPos, 0.5f } }).macro (2, "Breath", { { nLevel, 0.35f } }).macro (3, "Crowd", { { spMix, 0.5f }, { bLevel, 0.3f } })
        .macro (4, "Distance", { { rvMix, 0.45f }, { rvDecay, 0.2f } }).vibrato (4.8f).spread (5, 0.3f, 0.4f, 0.1f).delay (d4, 0.35f, 0.12f).reverb (0.75f, 3.2f, 0.26f);
    b.add ("Balloon Heart", c, 0.776f).osc (A, tSineSaw, 0.9f, 0.7f).uni (A, 5, 0.18f).osc (B, tPulse, 0.1f, 0.4f, -1).mono (0.14f).velo (0.35f).env (1, 0.005f, 0.8f, 0.9f, 0.15f)
        .filter (low24, 2800, 0.15f, 0.15f, 0.4f).env (2, 0.02f, 0.5f, 0.3f, 0.2f).mod (srcEnv2, fCutoff, 0.15f)
        .macro (1, "Inflate", { { fCutoff, 0.22f }, { aDetune, 0.2f } }).macro (2, "Float", { { gGlide, 0.3f }, { chMix, 0.35f } }).macro (3, "Squeak", { { fReso, 0.45f }, { fDrive, 0.3f } })
        .macro (4, "Space", { { rvMix, 0.35f }, { dlMix, 0.25f } }).vibrato (5.4f, 0.12f).chorus (0.7f, 0.3f, 0.15f).delay (d8dot, 0.4f, 0.16f).reverb (0.55f, 2, 0.2f);
    sawStack (b.add ("Stutter Bloom", c, 0.537f), 7, 0.3f, 1, 5, 0.34f, 0.2f).set (aLevel, 0.25f).filter (low24, 5000, 0.12f, 0.1f).lfo (1, d32, gate (0.5f)).lfo (2, d2, gateSkip()).lfo (3, bar1, climb())
        .depth (1, "Stutter", 0.7f, srcLfo1, { { aLevel, 0.5f }, { bLevel, 0.4f } }).depth (2, "Skip", 0.5f, srcLfo2, { { gMaster, 0.12f }, { fCutoff, 0.15f } })
        .depth (3, "Bloom", 0.4f, srcLfo3, { { bDetune, 0.35f }, { rvMix, 0.35f }, { nLevel, 0.4f } }).macro (4, "Dark", { { fCutoff, -0.35f } })
        .noise (white, 0.6f, 0).delay (d8, 0.3f, 0.08f).reverb (0.6f, 2.2f, 0.12f);
    b.add ("Amber Afterimage", c, 0.737f).osc (A, tOrgan, 0.55f, 0.55f).uni (A, 4, 0.14f).osc (B, tSineSaw, 0.7f, 0.5f).uni (B, 9, 0.3f).voices (8).velo (0.45f).env (1, 0.006f, 1.2f, 0.7f, 0.35f)
        .filter (low24, 3200, 0.08f, 0.15f, 0.3f).mod (srcVelocity, fCutoff, 0.12f).lfo (1, d4dot, duck()).lfo (2, bars2, round(), freeRun).mod (srcLfo2, aPos, 0.2f)
        .depth (1, "Sway", 0.5f, srcLfo1, { { aLevel, -0.45f }, { bLevel, -0.45f } }).macro (2, "Saws", { { bLevel, 0.35f }, { fCutoff, 0.15f } }).macro (3, "Dust", { { nLevel, 0.35f }, { dsMix, 0.4f } })
        .macro (4, "Space", { { rvMix, 0.35f }, { dlMix, 0.15f } }).noise (crackle, 0.35f, 0.05f).drive (tube, 0.3f, 0.1f).chorus (0.25f, 0.4f, 0.3f).delay (d4, 0.3f, 0.06f).reverb (0.65f, 2.6f, 0.2f);
}

void drumAndBass (Bank& b)
{
    const char* c = "Drum & Bass";
    // ---- reeses ----
    bassLine (b.add ("Undertow Reese", c, 0.668f), 0.05f, 0.7f).osc (A, tSineSaw, 1, 0.6f, 0, 0, -9).osc (B, tSineSaw, 1, 0.6f, 0, 0, 9).uni (A, 2, 0.12f, 0.8f, 0.5f)
        .filter (low24, 520, 0.12f, 0.3f).lfo (1, bar1, round(), freeRun).depth (1, "Drift", 0.5f, srcLfo1, { { fCutoff, 0.22f }, { bFine, 0.06f } }).macro (2, "Open", { { fCutoff, 0.28f } })
        .macro (3, "Dirt", { { dsMix, 0.6f }, { dsDrive, 0.25f } }).macro (4, "Swirl", { { phMix, 0.5f }, { phDepth, 0.3f } }).drive (tube, 0.35f, 0.25f).phaser (0.12f, 0.5f, 500, 0.4f, 0.05f);
    bassLine (b.add ("Harbour Fog", c, 0.746f), 0.08f, 0.75f).osc (A, tReese, 0.2f, 0.7f).uni (A, 3, 0.16f, 0.8f, 0.7f).filter (low24, 380, 0.08f, 0.2f)
        .lfo (1, bars2, round(), freeRun).mod (srcLfo1, aPos, 0.5f).macro (1, "Lift", { { fCutoff, 0.3f } }).macro (2, "Beat", { { aDetune, 0.35f } }).macro (3, "Silt", { { fDrive, 0.7f }, { aLevel, 0.3f } })
        .macro (4, "Mist", { { rvMix, 0.2f }, { nLevel, 0.3f } }).noise (brown, 0.6f, 0.03f).fxFilterAt (notch, 450, 0.3f, 0.1f).reverb (0.4f, 1.2f, 0.03f, 0.7f);
    bassLine (b.add ("Cold Storage", c, 0.553f), 0.04f, 0.65f).osc (A, tReese, 0.6f, 0.6f).uni (A, 4, 0.2f, 0.8f, 0.6f).osc (B, tHull, 0.4f, 0.4f).filter (notch, 700, 0.3f, 0.2f)
        .lfo (1, d2, triangle(), freeRun).depth (1, "Sweep", 0.6f, srcLfo1, { { fCutoff, 0.3f }, { aPos, 0.3f } }).macro (2, "Frost", { { bPos, 0.55f }, { bLevel, 0.25f } }).macro (3, "Grind", { { dsDrive, 0.4f }, { dsMix, 0.4f } })
        .macro (4, "Closed", { { ffCutoff, -0.35f } }).drive (hard, 0.3f, 0.3f).fxFilterAt (low24, 3500, 0.08f).comp (-18, 4, 3, 0.7f, true);
    bassLine (b.add ("Split Current", c, 0.795f), 0.05f, 0.7f).osc (A, tSineSaw, 1, 0.55f, 0, 0, -14).osc (B, tPulse, 0.15f, 0.5f, 0, 0, 12).filter (band12, 480, 0.2f, 0.4f, 0, 0.75f)
        .lfo (1, d4dot, wobble()).depth (1, "Current", 0.5f, srcLfo1, { { fCutoff, 0.28f }, { bPos, 0.3f } }).macro (2, "Voltage", { { fDrive, 0.45f }, { dsMix, 0.5f } })
        .macro (3, "Split", { { aFine, -0.08f }, { bFine, 0.08f } }).macro (4, "Wide", { { spMix, 0.4f } }).drive (tube, 0.4f, 0.3f).spread (3, 0.25f, 0.3f, 0.05f).eq (110, 1, 5000, 0);
    bassLine (b.add ("Black Canal", c, 0.692f), 0.1f, 0.8f).osc (A, tSineSaw, 0.75f, 0.6f, 0, 0, -6).osc (B, tSineSaw, 0.75f, 0.6f, 0, 0, 7).filter (ladder, 260, 0.2f, 0.35f)
        .env (2, 0.12f, 0.8f, 0.3f, 0.2f).mod (srcEnv2, fCutoff, 0.18f).macro (1, "Depth", { { fCutoff, 0.3f } }).macro (2, "Current", { { aFine, -0.09f }, { bFine, 0.09f } })
        .macro (3, "Rust", { { dsMix, 0.65f } }).macro (4, "Echo", { { dlMix, 0.3f } }).drive (fold, 0.25f, 0.1f).delay (d8dot, 0.3f, 0.02f, 0.35f);
    bassLine (b.add ("Slow Rotor", c, 0.763f), 0.06f, 0.7f).osc (A, tReese, 0.4f, 0.65f).uni (A, 5, 0.22f, 0.8f, 0.7f).osc (B, tEngine, 0.3f, 0.45f).filter (low24, 900, 0.1f, 0.3f)
        .lfo (1, d2, round(), freeRun).lfo (2, bars4, triangle(), freeRun).mod (srcLfo2, bPos, 0.6f).depth (1, "Rotor", 0.6f, srcLfo1, { { phFreq, 0.35f }, { fCutoff, 0.15f } })
        .macro (2, "Open", { { fCutoff, 0.25f } }).macro (3, "Metal", { { bLevel, 0.4f }, { phFeed, 0.35f } }).macro (4, "Dirt", { { dsMix, 0.6f } }).drive (soft, 0.45f, 0.2f).phaser (0.05f, 0.3f, 400, 0.6f, 0.45f);
    // ---- neuro ----
    bassLine (b.add ("Vertebrae", c, 0.508f), 0.02f, 0.7f).osc (A, tGrit, 0.2f, 0.7f).osc (B, tFmHard, 0.3f, 0.35f).warp (A, wFm, 0.12f).filter (band24, 600, 0.3f, 0.45f, 0, 0.8f)
        .lfo (1, d4, doubleBite()).lfo (2, d8t, stagger()).mod (srcLfo2, aPos, 0.35f).depth (1, "Crack", 0.8f, srcLfo1, { { fCutoff, 0.35f }, { aWarp, 0.3f } }).macro (2, "Marrow", { { aWarp, 0.4f }, { bPos, 0.4f } })
        .macro (3, "Crunch", { { dsDrive, 0.4f }, { coMix, 0.3f } }).macro (4, "Width", { { spMix, 0.4f } }).drive (hard, 0.4f, 0.7f).spread (3, 0.2f, 0.25f, 0.05f).comp (-24, 5, 5, 0.6f, true);
    bassLine (b.add ("Circuit Jaw", c, 0.631f), 0.03f, 0.65f).osc (A, tTalker, 0.1f, 0.7f).osc (B, tLogic, 0.4f, 0.35f).warp (A, wSync, 0.1f).filter (vowel, 700, 0.5f, 0.4f, 0, 0.8f)
        .lfo (1, d4, talk()).lfo (2, d2, steps()).mod (srcLfo2, bPos, 0.4f).depth (1, "Chew", 0.75f, srcLfo1, { { fCutoff, 0.45f }, { aPos, 0.5f } }).macro (2, "Voltage", { { aWarp, 0.45f } })
        .macro (3, "Crush", { { dsDrive, 0.4f }, { dsMix, 0.4f } }).macro (4, "Buzz", { { bLevel, 0.4f } }).drive (crush, 0.3f, 0.3f).comp (-22, 4, 4, 0.6f, true).eq (100, 1, 5500, 1);
    bassLine (b.add ("Hydraulic Talk", c, 0.556f), 0.05f, 0.7f).osc (A, tThroat, 0.2f, 0.7f).uni (A, 2, 0.08f, 0.8f, 0.4f).osc (B, tGrit, 0.5f, 0.45f).filter (combUp, 320, 0.45f, 0.3f, 0, 0.55f)
        .lfo (1, d4dot, talk()).lfo (2, d8, wobble()).depth (1, "Talk", 0.7f, srcLfo1, { { aPos, 0.75f }, { bPos, 0.35f } }).depth (2, "Pressure", 0.4f, srcLfo2, { { fCutoff, 0.3f }, { fMix, 0.3f } })
        .macro (3, "Oil", { { ffCutoff, -0.3f }, { ffReso, 0.4f } }).macro (4, "Dirt", { { dsDrive, 0.45f } }).drive (tube, 0.45f, 0.7f).fxFilterAt (low24, 5000, 0.1f).comp (-22, 5, 4, 0.6f, true);
    bassLine (b.add ("Carbon Throat", c, 0.493f), 0.02f, 0.7f).osc (A, tThroat, 0.6f, 0.65f).warp (A, wBendUp, 0.25f).osc (B, tEngine, 0.6f, 0.5f).filter (peak, 500, 0.35f, 0.5f)
        .lfo (1, d8, doubleBite()).lfo (2, bar1, stagger()).mod (srcLfo2, aPos, 0.4f).depth (1, "Growl", 0.7f, srcLfo1, { { fCutoff, 0.4f }, { aWarp, 0.35f } }).macro (2, "Ash", { { nLevel, 0.4f } })
        .macro (3, "Burn", { { dsDrive, 0.45f }, { fDrive, 0.3f } }).macro (4, "Closed", { { ffCutoff, -0.35f } }).noise (digital, 0.5f, 0.04f).drive (fold, 0.25f, 0.6f).fxFilterAt (low12, 6000, 0.1f).comp (-22, 4, 4, 0.7f, true);
    bassLine (b.add ("Servo Bite", c, 0.513f), 0, 0.65f).osc (A, tSyncSaw, 0.3f, 0.6f).osc (B, tFmHard, 0.5f, 0.5f).warp (B, wFm, 0.2f).filter (low24, 900, 0.2f, 0.5f)
        .env (2, 0.001f, 0.22f, 0, 0.1f).mod (srcEnv2, fCutoff, 0.3f).mod (srcEnv2, aPos, 0.45f).lfo (1, d16, gate (0.5f)).depth (1, "Servo", 0.5f, srcLfo1, { { aPos, 0.4f }, { bWarp, 0.4f } })
        .macro (2, "Bite", { { fReso, 0.35f }, { e2Decay, 0.12f } }).macro (3, "Torque", { { bWarp, 0.4f }, { dsDrive, 0.3f } }).macro (4, "Room", { { rvMix, 0.25f } }).drive (hard, 0.35f, 0.6f).comp (-20, 5, 4, 0.6f, true).reverb (0.25f, 0.7f, 0.04f, 0.6f).order (squashThenDrive());
    bassLine (b.add ("Gravel Logic", c, 0.519f), 0.03f, 0.7f).osc (A, tLogic, 0.25f, 0.6f).osc (B, tScatter, 0.4f, 0.5f).warp (B, wAm, 0.5f).filter (ladder, 700, 0.3f, 0.5f)
        .lfo (1, d4t, stagger()).lfo (2, d2, steps()).mod (srcLfo2, bPos, 0.5f).depth (1, "Tumble", 0.7f, srcLfo1, { { fCutoff, 0.35f }, { aPos, 0.4f } }).macro (2, "Stones", { { bLevel, 0.35f }, { nLevel, 0.35f } })
        .macro (3, "Grind", { { dsDrive, 0.45f } }).macro (4, "Open", { { fCutoff, 0.25f } }).noise (crackle, 0.6f, 0.06f).drive (sineShape, 0.3f, 0.6f).comp (-22, 4, 4, 0.6f, true);
    bassLine (b.add ("Hornet Press", c, 0.599f), 0.04f, 0.6f).osc (A, tSiren, 0.3f, 0.6f).uni (A, 3, 0.14f, 0.7f, 0.6f).osc (B, tSineSaw, 1, 0.45f, 0, 0, 11).filter (band12, 1100, 0.35f, 0.4f, 0, 0.7f)
        .lfo (1, d8t, wobble()).depth (1, "Buzz", 0.7f, srcLfo1, { { fCutoff, 0.3f }, { aPos, 0.45f } }).macro (2, "Sting", { { aPos, 0.4f }, { eqHiGain, 0.15f } }).macro (3, "Press", { { coThresh, -0.3f }, { dsMix, 0.5f } })
        .macro (4, "Swarm", { { aDetune, 0.4f }, { spMix, 0.35f } }).drive (hard, 0.35f, 0.4f).spread (4, 0.3f, 0.3f, 0.05f).eq (110, 1, 5000, 0).comp (-22, 5, 4, 0.6f, true);
    // ---- foghorns ----
    bassLine (b.add ("Lighthouse Low", c, 0.776f), 0.12f, 0.8f).osc (A, tBrass, 0.35f, 0.7f).uni (A, 3, 0.1f, 0.8f, 0.5f).osc (B, tHull, 0.3f, 0.4f, -1).env (1, 0.03f, 0.8f, 1, 0.15f)
        .filter (low24, 260, 0.15f, 0.35f).env (2, 0.18f, 0.9f, 0.5f, 0.2f).mod (srcEnv2, fCutoff, 0.25f).macro (1, "Beam", { { fCutoff, 0.25f }, { aPos, 0.4f } }).macro (2, "Swell", { { e2Attack, 0.25f }, { e1Attack, 0.15f } })
        .macro (3, "Rust", { { dsMix, 0.6f } }).macro (4, "Bay", { { rvMix, 0.3f } }).drive (tube, 0.45f, 0.3f).reverb (0.5f, 1.6f, 0.06f, 0.6f);
    bassLine (b.add ("Ferry Warning", c, 0.772f), 0.09f, 0.75f).osc (A, tSineSaw, 0.7f, 0.6f).osc (B, tSineSaw, 0.7f, 0.5f, 0, 7).filter (ladder, 320, 0.3f, 0.45f).env (1, 0.02f, 0.8f, 1, 0.12f)
        .env (2, 0.1f, 0.5f, 0.45f, 0.15f).mod (srcEnv2, fCutoff, 0.22f).macro (1, "Horn", { { fCutoff, 0.25f }, { fReso, 0.15f } }).macro (2, "Fifth", { { bLevel, -0.5f } }).macro (3, "Grit", { { dsDrive, 0.45f } })
        .macro (4, "Water", { { chMix, 0.4f }, { rvMix, 0.2f } }).drive (soft, 0.4f, 0.6f).chorus (0.3f, 0.4f, 0.04f).reverb (0.45f, 1.4f, 0.04f, 0.6f);
    bassLine (b.add ("Iron Harbour", c, 0.908f), 0.1f, 0.75f).osc (A, tHull, 0.6f, 0.7f).osc (B, tReed, 0.6f, 0.45f, -1).warp (A, wBendDown, 0.2f).filter (low24, 420, 0.25f, 0.4f).env (1, 0.015f, 0.8f, 1, 0.12f)
        .env (2, 0.08f, 0.6f, 0.3f, 0.2f).mod (srcEnv2, fCutoff, 0.2f).lfo (1, d4, wobble()).depth (1, "Chain", 0.25f, srcLfo1, { { fCutoff, 0.3f }, { aWarp, 0.4f } }).macro (2, "Iron", { { aPos, 0.4f }, { fCutoff, 0.15f } })
        .macro (3, "Weld", { { dsDrive, 0.45f }, { dsMix, 0.3f } }).macro (4, "Dock", { { rvMix, 0.3f } }).drive (fold, 0.2f, 0.4f).comp (-20, 4, 3, 0.7f).reverb (0.4f, 1.3f, 0.05f, 0.6f);
    bassLine (b.add ("Signal Nine", c, 0.669f), 0.15f, 0.8f).osc (A, tBrass, 0.6f, 0.65f, 0, 0, -8).osc (B, tBrass, 0.6f, 0.55f, 0, 0, 8).filter (peak, 420, 0.4f, 0.4f).env (1, 0.04f, 0.8f, 1, 0.18f)
        .env (2, 0.25f, 1, 0.4f, 0.2f).mod (srcEnv2, fCutoff, 0.15f).fxFilterAt (low24, 420, 0.15f).macro (1, "Signal", { { ffCutoff, 0.4f }, { aPos, 0.35f } }).macro (2, "Bend", { { gGlide, 0.3f }, { e2Attack, 0.2f } })
        .macro (3, "Honk", { { fReso, 0.35f }, { fDrive, 0.35f } }).macro (4, "Echo", { { dlMix, 0.3f }, { rvMix, 0.15f } }).drive (tube, 0.35f, 0.4f).delay (d4, 0.3f, 0.03f, 0.35f).reverb (0.5f, 1.5f, 0.04f, 0.6f);
    // ---- rollers and subs ----
    bassLine (b.add ("Dockside Roller", c, 0.917f), 0.03f, 0.75f).osc (A, tFour, 1, 0.55f).osc (B, tFmSoft, 0.4f, 0.4f).env (1, 0.002f, 0.35f, 0.7f, 0.06f).filter (low24, 350, 0.15f, 0.25f)
        .env (2, 0.001f, 0.16f, 0.1f, 0.08f).mod (srcEnv2, fCutoff, 0.25f).mod (srcVelocity, fCutoff, 0.1f).macro (1, "Knock", { { e2Sustain, 0.5f }, { fCutoff, 0.18f } }).macro (2, "Growl", { { bPos, 0.5f }, { bLevel, 0.25f } })
        .macro (3, "Dirt", { { dsMix, 0.6f } }).macro (4, "Tight", { { e1Sustain, -0.65f } }).drive (tube, 0.4f, 0.2f).comp (-16, 3, 2);
    bassLine (b.add ("Nightbus Roller", c, 1.000f), 0.04f, 0.75f).osc (A, tOrgan, 0.3f, 0.6f).osc (B, tRubber, 0.3f, 0.45f).env (1, 0.002f, 0.4f, 0.75f, 0.07f).filter (low12, 600, 0.12f, 0.2f)
        .lfo (1, d8dot, wobble()).depth (1, "Roll", 0.45f, srcLfo1, { { fCutoff, 0.25f }, { bPos, 0.4f } }).macro (2, "Rubber", { { bLevel, 0.4f } }).macro (3, "Drive", { { dsDrive, 0.45f }, { dsMix, 0.3f } })
        .macro (4, "Lamps", { { chMix, 0.35f }, { fCutoff, 0.12f } }).drive (soft, 0.3f, 0.4f).chorus (0.4f, 0.3f, 0.04f);
    bassLine (b.add ("Liquid Footing", c, 0.886f), 0.06f, 0.7f).osc (A, tTilt, 0.35f, 0.55f).uni (A, 2, 0.08f, 0.8f, 0.4f).osc (B, tPipe, 0.3f, 0.4f, 1).env (1, 0.004f, 0.6f, 0.8f, 0.12f)
        .filter (low24, 700, 0.1f, 0.1f, 0.3f).mod (srcVelocity, fCutoff, 0.12f).macro (1, "Tone", { { fCutoff, 0.25f }, { aPos, 0.3f } }).macro (2, "Hollow", { { bLevel, 0.4f } }).macro (3, "Warm", { { dsMix, 0.6f } })
        .macro (4, "Pool", { { rvMix, 0.25f }, { chMix, 0.3f } }).drive (tube, 0.35f, 0.15f).chorus (0.35f, 0.35f, 0.06f).reverb (0.45f, 1.4f, 0.04f, 0.6f);
    bassLine (b.add ("Sub Basement", c, 0.696f), 0.07f, 0.9f).osc (A, tSineSaw, 0.12f, 0.35f).tight (A).env (1, 0.004f, 0.8f, 1, 0.09f).filter (low24, 300, 0.05f)
        .macro (1, "Harmonics", { { aPos, 0.5f }, { fCutoff, 0.25f } }).macro (2, "Knock", { { bLevel, 0.6f } }).macro (3, "Warm", { { dsMix, 0.8f } }).macro (4, "Short", { { e1Sustain, -0.95f } })
        .osc (B, tFmSoft, 0.3f, 0, 1).env (2, 0.001f, 0.05f, 0, 0.03f).mod (srcEnv2, bPos, 0.4f).drive (tube, 0.35f, 0.1f);
    bassLine (b.add ("Pressure Hull", c, 0.646f), 0.1f, 0.85f).osc (A, tHull, 0.1f, 0.5f).tight (A).env (1, 0.005f, 1, 1, 0.12f).filter (low24, 240, 0.12f, 0.3f)
        .lfo (1, d2, round()).depth (1, "Pulse", 0.4f, srcLfo1, { { fCutoff, 0.25f }, { aPos, 0.35f } }).macro (2, "Breach", { { fCutoff, 0.5f }, { fDrive, 0.6f } }).macro (3, "Creak", { { aPos, 0.6f }, { fReso, 0.3f } }).macro (4, "Load", { { dsMix, 0.6f } }).drive (soft, 0.5f, 0.2f);
    // ---- stabs ----
    sawStack (b.add ("Warehouse Stab", c, 0.669f), 5, 0.22f, 0, 5, 0.26f, 0.5f).osc (B, tSineSaw, 1, 0.5f, 0, 7).uni (B, 5, 0.24f).env (1, 0.001f, 0.32f, 0, 0.18f).filter (low24, 900, 0.2f, 0.3f)
        .env (2, 0.001f, 0.2f, 0, 0.15f).mod (srcEnv2, fCutoff, 0.35f).velo (0.6f).macro (1, "Hit", { { fCutoff, 0.22f } }).macro (2, "Length", { { e1Decay, 0.18f }, { e2Decay, 0.15f } }).macro (3, "Rough", { { dsMix, 0.6f } })
        .macro (4, "Dub", { { dlMix, 0.4f }, { dlFeed, 0.3f }, { rvMix, 0.2f } }).drive (hard, 0.3f, 0.2f).delay (d8dot, 0.45f, 0.14f, 0.45f).reverb (0.55f, 1.8f, 0.18f);
    b.add ("Canopy Stab", c, 0.772f).osc (A, tOrgan, 0.7f, 0.6f).osc (B, tSineSaw, 0.8f, 0.45f).uni (B, 7, 0.3f).voices (8).velo (0.6f).env (1, 0.001f, 0.45f, 0, 0.25f).filter (band12, 1300, 0.25f, 0.2f, 0.3f, 0.8f)
        .env (2, 0.001f, 0.3f, 0, 0.2f).mod (srcEnv2, fCutoff, 0.15f).lfo (1, d8, wobble()).mod (srcLfo1, gMaster, -0.05f).macro (1, "Leaves", { { fCutoff, 0.22f }, { bLevel, 0.3f } }).macro (2, "Length", { { e1Decay, 0.18f } })
        .macro (3, "Tape", { { chMix, 0.4f }, { chDepth, 0.3f } }).macro (4, "Dub", { { dlMix, 0.35f }, { dlFeed, 0.3f } }).comp (-26, 4, 9).chorus (0.8f, 0.3f, 0.2f).delay (d8dot, 0.5f, 0.18f, 0.4f).reverb (0.6f, 2.2f, 0.2f);
}

void bass (Bank& b)
{
    const char* c = "Bass";
    bassLine (b.add ("Chrome Wobble", c, 0.847f), 0.04f, 0.65f).osc (A, tFour, 0.8f, 0.6f).osc (B, tSyncSaw, 0.2f, 0.45f).filter (low24, 220, 0.3f, 0.4f).lfo (1, d8t, wobble())
        .depth (1, "Wobble", 0.9f, srcLfo1, { { fCutoff, 0.5f }, { bPos, 0.3f } }).macro (2, "Chrome", { { bPos, 0.5f }, { fReso, 0.25f } }).macro (3, "Dirt", { { dsDrive, 0.45f } }).macro (4, "Wide", { { spMix, 0.4f } })
        .drive (hard, 0.3f, 0.5f).spread (3, 0.2f, 0.3f, 0.04f).comp (-18, 4, 3);
    bassLine (b.add ("Square Meal", c, 0.928f), 0.05f, 0.6f).osc (A, tPulse, 0, 0.65f).osc (B, tPulse, 0.3f, 0.35f, 1).filter (ladder, 700, 0.2f, 0.3f, 0.3f).env (2, 0.001f, 0.25f, 0.2f, 0.1f).mod (srcEnv2, fCutoff, 0.22f)
        .macro (1, "Open", { { fCutoff, 0.28f } }).macro (2, "Thin", { { aPos, 0.7f }, { bPos, 0.4f } }).macro (3, "Octave", { { bLevel, 0.45f } }).macro (4, "Grit", { { dsMix, 0.7f } }).drive (tube, 0.45f, 0.1f);
    bassLine (b.add ("Rubber Walk", c, 0.949f), 0.03f, 0.6f).osc (A, tRubber, 0.25f, 0.75f).tight (A).env (1, 0.001f, 0.4f, 0.4f, 0.08f).filter (low12, 1200, 0.15f, 0.15f, 0.3f)
        .env (2, 0.001f, 0.2f, 0, 0.1f).mod (srcEnv2, aPos, 0.4f).mod (srcVelocity, aPos, 0.2f).macro (1, "Stretch", { { aPos, 0.5f } }).macro (2, "Length", { { e1Sustain, 0.5f } }).macro (3, "Bite", { { fDrive, 0.5f }, { fReso, 0.3f } })
        .macro (4, "Chorus", { { chMix, 0.4f } }).drive (soft, 0.45f, 0.8f).chorus (0.6f, 0.3f, 0.04f);
    bassLine (b.add ("Talking Pipe", c, 0.856f), 0.06f, 0.6f).osc (A, tVowels, 0.2f, 0.7f).osc (B, tSineSaw, 0.9f, 0.3f).filter (vowel, 500, 0.5f, 0.3f, 0, 0.6f).lfo (1, d4, talk())
        .depth (1, "Talk", 0.8f, srcLfo1, { { aPos, 0.7f }, { fCutoff, 0.3f } }).macro (2, "Vowel", { { fCutoff, 0.35f } }).macro (3, "Dirt", { { dsDrive, 0.45f } }).macro (4, "Room", { { rvMix, 0.25f } })
        .drive (soft, 0.35f, 0.6f).comp (-18, 4, 3).reverb (0.3f, 0.9f, 0.03f, 0.6f);
    b.add ("Acid Rinse", c, 0.897f).osc (A, tSineSaw, 1, 0.8f).tight (A).mono (0.06f).velo (0.4f).env (1, 0.001f, 0.6f, 0.6f, 0.05f).filter (ladder, 260, 0.72f, 0.4f, 0.2f).env (2, 0.001f, 0.24f, 0, 0.1f)
        .mod (srcEnv2, fCutoff, 0.32f).mod (srcVelocity, fCutoff, 0.15f).macro (1, "Cutoff", { { fCutoff, 0.35f } }).macro (2, "Squelch", { { fReso, 0.25f }, { e2Decay, 0.12f } }).macro (3, "Burn", { { dsDrive, 0.4f }, { dsMix, 0.5f } })
        .macro (4, "Echo", { { dlMix, 0.35f } }).sub (subSine, 0, 0.3f).drive (hard, 0.35f, 0.4f).delay (d8dot, 0.4f, 0.06f, 0.5f);
    bassLine (b.add ("Brick Donk", c, 0.767f), 0, 0.6f).osc (A, tFmSoft, 0.45f, 0.7f).tight (A).osc (B, tStruck, 0.2f, 0.4f).tight (B).env (1, 0.001f, 0.28f, 0, 0.08f).env (2, 0.001f, 0.07f, 0, 0.04f)
        .mod (srcEnv2, aPos, 0.45f).filter (low12, 2200, 0.15f, 0.1f, 0.4f).macro (1, "Donk", { { aPos, 0.4f }, { e2Decay, 0.12f } }).macro (2, "Length", { { e1Decay, 0.18f } }).macro (3, "Wood", { { bLevel, 0.4f } })
        .macro (4, "Room", { { rvMix, 0.3f } }).drive (soft, 0.4f, 0.8f).reverb (0.3f, 0.8f, 0.06f, 0.6f);
    bassLine (b.add ("Garage Organ", c, 0.923f), 0.02f, 0.6f).osc (A, tOrgan, 0.4f, 0.7f).tight (A).osc (B, tOrgan, 0.1f, 0.35f, 1).tight (B).env (1, 0.001f, 0.35f, 0.45f, 0.07f).filter (low24, 1100, 0.12f, 0.15f, 0.4f)
        .env (2, 0.001f, 0.12f, 0, 0.06f).mod (srcEnv2, fCutoff, 0.18f).macro (1, "Pull", { { aPos, 0.5f }, { bPos, 0.5f } }).macro (2, "Hold", { { e1Sustain, 0.45f } }).macro (3, "Skank", { { bLevel, 0.4f }, { fCutoff, 0.12f } })
        .macro (4, "Room", { { rvMix, 0.3f }, { chMix, 0.25f } }).chorus (0.7f, 0.25f, 0.04f).reverb (0.35f, 0.9f, 0.05f, 0.6f);
    bassLine (b.add ("Slap Circuit", c, 1.000f), 0.02f, 0.55f).osc (A, tString, 0.2f, 0.7f).tight (A).osc (B, tPhaseBend, 0.55f, 0.4f).env (1, 0.001f, 0.5f, 0.25f, 0.08f).filter (low24, 170, 0.2f, 0.25f, 0.4f)
        .env (2, 0.001f, 0.1f, 0, 0.06f).mod (srcEnv2, fCutoff, 0.28f).mod (srcVelocity, fCutoff, 0.15f).macro (1, "Slap", { { fCutoff, 0.35f }, { fReso, 0.4f } }).macro (2, "Hold", { { e1Sustain, 0.55f } })
        .macro (3, "Circuit", { { bPos, 0.4f }, { bLevel, 0.35f } }).macro (4, "Phase", { { phMix, 0.5f } }).phaser (0.4f, 0.5f, 800, 0.4f, 0.04f).comp (-18, 4, 3);
    b.add ("Long Eight", c, 0.871f).osc (A, tSineSaw, 0.03f, 0.95f).tight (A).mono (0.09f).velo (0.3f).env (1, 0.001f, 2.6f, 0, 0.15f).env (2, 0.001f, 0.04f, 0, 0.03f).mod (srcEnv2, aSemi, 0.5f)
        .osc (B, tFmSoft, 0.5f, 0, 1).macro (1, "Grit", { { dsMix, 0.8f } }).macro (2, "Harmonics", { { aPos, 0.35f } }).macro (3, "Click", { { nLevel, 0.6f }, { e2Decay, 0.08f } }).macro (4, "Tail", { { e1Decay, 0.15f }, { e1Release, 0.25f } })
        .noise (white, 0.5f, 0.02f).filter (high12, 2500, 0.05f).set (aFilter, 0).set (bFilter, 0).mod (srcEnv2, nLevel, 0.25f).drive (tube, 0.5f, 0.2f);
    b.add ("Trap Door", c, 0.799f).osc (A, tFour, 0.12f, 0.9f).tight (A).mono (0.12f).velo (0.3f).env (1, 0.002f, 1.4f, 0.35f, 0.2f).env (2, 0.001f, 0.09f, 0, 0.05f).mod (srcEnv2, aSemi, 0.29f).filter (low24, 900, 0.1f, 0.4f)
        .macro (1, "Open", { { fCutoff, 0.25f }, { aPos, 0.2f } }).macro (2, "Drop", { { e2Decay, 0.15f } }).macro (3, "Dirt", { { dsDrive, 0.4f }, { dsMix, 0.4f } }).macro (4, "Hinge", { { gMaster, 0.02f }, { bLevel, 0.4f } })
        .osc (B, tReed, 0.4f, 0, 1).drive (soft, 0.45f, 0.5f).comp (-16, 3, 2);
    bassLine (b.add ("Tearaway", c, 0.442f), 0.03f, 0.6f).osc (A, tSiren, 0.45f, 0.65f).osc (B, tGrit, 0.7f, 0.5f).warp (A, wFm, 0.18f).filter (low24, 1500, 0.2f, 0.5f).lfo (1, d4, stagger()).lfo (2, d8, doubleBite())
        .depth (1, "Tear", 0.7f, srcLfo1, { { aPos, 0.5f }, { aWarp, 0.4f } }).depth (2, "Yap", 0.4f, srcLfo2, { { fCutoff, 0.3f } }).macro (3, "Smash", { { coThresh, -0.3f }, { dsDrive, 0.4f } }).macro (4, "Wide", { { spMix, 0.4f } })
        .drive (hard, 0.45f, 0.7f).spread (4, 0.25f, 0.3f, 0.05f).comp (-26, 6, 5, 0.7f, true);
    bassLine (b.add ("Fold Mountain", c, 0.772f), 0.05f, 0.65f).osc (A, tFold, 0.3f, 0.75f).tight (A).osc (B, tCrease, 0.5f, 0.35f).filter (low12, 2500, 0.1f, 0.2f).lfo (1, d2, triangle())
        .depth (1, "Ridge", 0.5f, srcLfo1, { { aPos, 0.6f }, { bPos, 0.3f } }).macro (2, "Height", { { aPos, 0.5f } }).macro (3, "Valley", { { fCutoff, -0.35f } }).macro (4, "Snow", { { chMix, 0.35f }, { nLevel, 0.25f } })
        .noise (pink, 0.8f, 0.01f).chorus (0.4f, 0.3f, 0.04f).comp (-18, 4, 3);
    bassLine (b.add ("Electro Hinge", c, 0.917f), 0.02f, 0.55f).osc (A, tSyncSaw, 0.1f, 0.65f).osc (B, tPhaseBend, 0.6f, 0.4f).env (1, 0.001f, 0.3f, 0.6f, 0.05f).filter (low24, 1800, 0.2f, 0.35f).env (2, 0.001f, 0.18f, 0, 0.08f)
        .mod (srcEnv2, aPos, 0.5f).macro (1, "Hinge", { { aPos, 0.45f } }).macro (2, "Click", { { bPos, 0.35f }, { bLevel, 0.35f } }).macro (3, "Crush", { { dsMix, 0.9f } }).macro (4, "Short", { { e1Sustain, -0.55f } })
        .drive (crush, 0.7f, 0.08f).comp (-18, 5, 3);
    bassLine (b.add ("Midnight Pulse", c, 0.851f), 0, 0.6f).osc (A, tPulse, 0.2f, 0.6f).osc (B, tSineSaw, 0.9f, 0.4f, 0, 0, 7).filter (low24, 450, 0.25f, 0.2f).env (1, 0.002f, 0.4f, 0.8f, 0.06f).lfo (1, d8, fall()).lfo (2, bars4, round(), freeRun)
        .mod (srcLfo2, aPos, 0.35f).depth (1, "Pulse", 0.7f, srcLfo1, { { fCutoff, 0.28f }, { gMaster, 0.02f } }).macro (2, "Open", { { fCutoff, 0.25f } }).macro (3, "Drive", { { dsMix, 0.6f } }).macro (4, "Neon", { { chMix, 0.35f }, { dlMix, 0.2f } })
        .drive (soft, 0.4f, 0.15f).chorus (0.5f, 0.3f, 0.05f).delay (d8dot, 0.3f, 0.02f, 0.4f);
}

void leads (Bank& b)
{
    const char* c = "Lead";
    b.add ("Laser Ribbon", c, 0.665f).osc (A, tSyncSaw, 0.35f, 0.65f).uni (A, 5, 0.2f).osc (B, tSineSaw, 1, 0.45f).uni (B, 5, 0.25f).mono (0.05f).velo (0.35f).filter (low24, 7000, 0.12f, 0.2f, 0.3f)
        .env (2, 0.001f, 0.4f, 0.1f, 0.15f).mod (srcEnv2, aPos, 0.4f).macro (1, "Sweep", { { aPos, 0.5f } }).macro (2, "Glide", { { gGlide, 0.3f }, { bLevel, 0.25f } }).macro (3, "Dim", { { fCutoff, -0.35f } })
        .macro (4, "Space", { { rvMix, 0.35f }, { dlMix, 0.25f } }).vibrato().drive (soft, 0.3f, 0.4f).delay (d8dot, 0.38f, 0.15f).reverb (0.5f, 1.8f, 0.15f);
    sawStack (b.add ("Stadium Lights", c, 0.650f), 11, 0.36f, 1, 9, 0.34f, 0.5f).voices (6).filter (low24, 10000, 0.05f, 0.1f).noise (white, 0.7f, 0.04f, false).macro (1, "Flood", { { bLevel, 0.35f }, { eqHiGain, 0.12f } })
        .macro (2, "Crowd", { { nLevel, 0.35f }, { spMix, 0.35f } }).macro (3, "Dim", { { fCutoff, -0.4f } }).macro (4, "Arena", { { rvMix, 0.35f }, { rvDecay, 0.2f }, { dlMix, 0.15f } }).vibrato (5, 0.06f)
        .spread (5, 0.3f, 0.4f, 0.08f).eq (180, -2, 7000, 1.5f).comp (-16, 3, 3).delay (d4, 0.35f, 0.12f).reverb (0.7f, 2.6f, 0.2f);
    b.add ("Sync Racer", c, 0.746f).osc (A, tSineSaw, 1, 0.7f).warp (A, wSync, 0.25f).osc (B, tFour, 1, 0.35f, -1).mono (0.04f).velo (0.35f).filter (ladder, 5500, 0.15f, 0.3f, 0.4f).lfo (1, bar1, triangle()).env (2, 0.001f, 0.5f, 0.2f, 0.1f)
        .mod (srcEnv2, aWarp, 0.4f).depth (1, "Lap", 0.4f, srcLfo1, { { aWarp, 0.45f } }).macro (2, "Rev", { { aWarp, 0.4f } }).macro (3, "Fuel", { { dsDrive, 0.4f }, { dsMix, 0.4f } }).macro (4, "Tunnel", { { dlMix, 0.35f }, { rvMix, 0.2f } })
        .vibrato (5.8f).drive (tube, 0.35f, 0.4f).delay (d8, 0.4f, 0.14f).reverb (0.45f, 1.5f, 0.12f);
    b.add ("Thin Blade", c, 1.000f).osc (A, tPulse, 0.6f, 0.7f).osc (B, tPulse, 0.75f, 0.45f, 1, 0, 6).mono (0.03f).velo (0.4f).filter (high12, 350, 0.15f, 0.1f, 0.6f).lfo (1, d2, round(), freeRun).depth (1, "Edge", 0.5f, srcLfo1, { { aPos, -0.4f }, { bPos, -0.4f } })
        .macro (2, "Hone", { { fCutoff, 0.18f }, { fReso, 0.4f } }).macro (3, "Double", { { chMix, 0.45f } }).macro (4, "Echo", { { dlMix, 0.35f }, { rvMix, 0.15f } }).vibrato (6).chorus (0.8f, 0.3f, 0.1f).delay (d8dot, 0.4f, 0.16f).reverb (0.4f, 1.4f, 0.12f);
    b.add ("Pixel Whistle", c, 0.672f).osc (A, tSteps, 0.45f, 0.75f).tight (A).osc (B, tPulse, 0, 0.25f, 1).mono (0.02f).velo (0.3f).env (1, 0.002f, 0.4f, 0.8f, 0.08f).lfo (1, d32, steps()).depth (1, "Arpeggio", 0, srcLfo1, { { aSemi, 0.5f }, { bSemi, 0.5f } })
        .macro (2, "Bits", { { aPos, 0.5f } }).macro (3, "Second", { { bLevel, 0.45f } }).macro (4, "Echo", { { dlMix, 0.4f } }).vibrato (6.5f).delay (d8, 0.45f, 0.14f).reverb (0.3f, 1, 0.08f);
    sawStack (b.add ("Mainroom Torch", c, 0.649f), 9, 0.3f, -1, 5, 0.18f, 0.5f).mono (0.03f, false).noise (white, 0.6f, 0.03f).filter (low24, 5000, 0.12f, 0.35f, 0.3f).env (2, 0.001f, 0.25f, 0.2f, 0.1f).mod (srcEnv2, fCutoff, 0.2f)
        .macro (1, "Flame", { { fCutoff, 0.2f }, { fDrive, 0.4f } }).macro (2, "Smoke", { { nLevel, 0.4f } }).macro (3, "Weight", { { bLevel, 0.4f } }).macro (4, "Room", { { rvMix, 0.35f }, { rvPre, 0.2f } })
        .vibrato (5.2f, 0.07f).drive (tube, 0.4f, 0.5f).comp (-18, 4, 3).delay (d8, 0.25f, 0.08f).reverb (0.6f, 2, 0.18f);
    b.add ("Hoover Parade", c, 0.977f).osc (A, tSineSaw, 1, 0.55f).uni (A, 7, 0.45f).osc (B, tPulse, 0.35f, 0.55f, -1).uni (B, 5, 0.4f).mono (0.1f).velo (0.3f).env (1, 0.01f, 0.8f, 0.95f, 0.15f).env (2, 0.14f, 0.3f, 0, 0.1f)
        .mod (srcEnv2, aSemi, 0.21f).mod (srcEnv2, bSemi, 0.21f).filter (low24, 6000, 0.1f, 0.2f).lfoHz (1, 3.2f, round()).mod (srcLfo1, bPos, 0.3f).macro (1, "March", { { aDetune, 0.35f }, { bDetune, 0.35f } })
        .macro (2, "Suction", { { phMix, 0.5f }, { phFeed, 0.3f } }).macro (3, "Dim", { { fCutoff, -0.35f } }).macro (4, "Space", { { rvMix, 0.35f }, { dlMix, 0.2f } }).vibrato().phaser (0.3f, 0.6f, 900, 0.4f, 0.1f).chorus (0.6f, 0.5f, 0.35f).delay (d8, 0.3f, 0.06f).reverb (0.55f, 1.8f, 0.14f);
    sawStack (b.add ("Trance Meridian", c, 0.754f), 9, 0.28f, 0, 7, 0.34f, 0.5f).voices (6).env (1, 0.003f, 0.7f, 0.75f, 0.25f).filter (low24, 3000, 0.15f, 0.1f, 0.3f).env (2, 0.001f, 0.45f, 0.1f, 0.2f).mod (srcEnv2, fCutoff, 0.18f)
        .lfo (1, d16, gate (0.5f)).depth (1, "Trance Gate", 0, srcLfo1, { { aLevel, -0.68f }, { bLevel, -0.5f } }).macro (2, "Horizon", { { fCutoff, 0.22f } }).macro (3, "Wide", { { aDetune, 0.2f }, { spMix, 0.4f } })
        .macro (4, "Trail", { { dlMix, 0.35f }, { rvMix, 0.25f } }).vibrato (5, 0.06f).spread (4, 0.25f, 0.35f, 0.06f).delay (d8dot, 0.45f, 0.18f).reverb (0.65f, 2.5f, 0.2f);
    b.add ("Acid Postcard", c, 0.785f).osc (A, tFour, 1, 0.8f).tight (A).mono (0.07f).velo (0.45f).env (1, 0.001f, 0.5f, 0.6f, 0.06f).filter (ladder, 700, 0.7f, 0.35f, 0.4f).env (2, 0.001f, 0.2f, 0.05f, 0.1f).mod (srcEnv2, fCutoff, 0.28f)
        .mod (srcVelocity, fCutoff, 0.15f).lfo (1, bars2, round(), freeRun).mod (srcLfo1, fCutoff, 0.1f).macro (1, "Cutoff", { { fCutoff, 0.28f } }).macro (2, "Whistle", { { fReso, 0.25f } }).macro (3, "Fuzz", { { dsMix, 0.6f }, { dsDrive, 0.3f } })
        .macro (4, "Postmark", { { dlMix, 0.35f }, { rvMix, 0.2f } }).vibrato (5.5f).drive (hard, 0.35f, 0.25f).delay (d8dot, 0.45f, 0.16f, 0.5f).reverb (0.4f, 1.3f, 0.1f);
    b.add ("Glide Signal", c, 0.684f).osc (A, tFour, 0.1f, 0.8f).osc (B, tPipe, 0.2f, 0.3f, 1).mono (0.2f).velo (0.4f).env (1, 0.015f, 0.8f, 0.9f, 0.2f).filter (low12, 4000, 0.1f, 0, 0.5f).macro (1, "Shape", { { aPos, 0.6f } }).macro (2, "Glide", { { gGlide, 0.3f }, { bLevel, 0.2f } })
        .macro (3, "Air", { { nLevel, 0.3f }, { bPos, 0.5f } }).macro (4, "Orbit", { { dlMix, 0.35f }, { rvMix, 0.25f } }).noise (pink, 0.8f, 0.01f).vibrato (4.8f, 0.14f).delay (d4, 0.4f, 0.16f).reverb (0.65f, 2.6f, 0.2f);
    b.add ("Detuned Sunday", c, 0.804f).osc (A, tFour, 0.7f, 0.6f, 0, 0, -14).osc (B, tFour, 0.55f, 0.6f, 0, 0, 13).voices (6).velo (0.45f).env (1, 0.01f, 0.9f, 0.8f, 0.2f).filter (low24, 2600, 0.12f, 0.2f, 0.4f).lfoHz (1, 0.35f, round(), 0, freeRun)
        .depth (1, "Warble", 0.4f, srcLfo1, { { aFine, 0.12f }, { bFine, -0.1f } }, true).macro (2, "Sunlight", { { fCutoff, 0.25f } }).macro (3, "Tape", { { dsMix, 0.6f }, { nLevel, 0.25f } }).macro (4, "Porch", { { rvMix, 0.35f }, { chMix, 0.3f } })
        .noise (crackle, 0.3f, 0.02f).drive (tube, 0.35f, 0.15f).chorus (0.4f, 0.45f, 0.2f).reverb (0.45f, 1.6f, 0.14f);
    b.add ("Siren Garden", c, 0.405f).osc (A, tSiren, 0.4f, 0.6f).uni (A, 4, 0.18f).osc (B, tFormant, 0.5f, 0.45f).mono (0.08f).velo (0.35f).filter (peak, 2200, 0.35f, 0.2f, 0.4f).lfo (1, d8, triangle()).depth (1, "Sing", 0.5f, srcLfo1, { { bPos, 0.5f }, { fCutoff, 0.15f } })
        .macro (2, "Scream", { { aPos, 0.5f }, { dsMix, 0.4f } }).macro (3, "Hush", { { ffCutoff, -0.35f } }).macro (4, "Hedge", { { rvMix, 0.35f }, { dlMix, 0.25f } }).vibrato (6, 0.12f).drive (sineShape, 0.25f, 0.2f).fxFilterAt (low24, 9000, 0.05f)
        .delay (d8, 0.38f, 0.14f).reverb (0.55f, 1.9f, 0.16f);
    b.add ("Brass Rocket", c, 0.712f).osc (A, tBrass, 0.4f, 0.65f).uni (A, 5, 0.2f).osc (B, tSineSaw, 1, 0.4f, -1).uni (B, 3, 0.15f).voices (6).velo (0.5f).env (1, 0.012f, 0.6f, 0.8f, 0.15f).filter (low24, 1500, 0.1f, 0.3f, 0.4f)
        .env (2, 0.03f, 0.35f, 0.4f, 0.15f).mod (srcEnv2, fCutoff, 0.25f).mod (srcEnv2, aPos, 0.35f).mod (srcVelocity, fCutoff, 0.12f).macro (1, "Thrust", { { fCutoff, 0.2f }, { aPos, 0.3f } }).macro (2, "Section", { { aDetune, 0.3f }, { spMix, 0.4f } })
        .macro (3, "Growl", { { dsMix, 0.6f } }).macro (4, "Hall", { { rvMix, 0.35f } }).vibrato (5, 0.07f).drive (tube, 0.45f, 0.2f).spread (4, 0.25f, 0.3f, 0.05f).comp (-18, 3, 3).reverb (0.55f, 1.8f, 0.16f);
    b.add ("Flute Satellite", c, 0.627f).osc (A, tPipe, 0.25f, 0.8f).osc (B, tFmSoft, 0.15f, 0.3f, 1).mono (0.05f).velo (0.5f).env (1, 0.03f, 0.6f, 0.85f, 0.2f).noise (pink, 0.75f, 0.09f).filter (band12, 1600, 0.2f, 0, 0.8f).set (aFilter, 0).set (bFilter, 0)
        .env (2, 0.001f, 0.09f, 0, 0.05f).mod (srcEnv2, nLevel, 0.25f).mod (srcPressure, aPos, 0.4f).macro (1, "Overblow", { { aPos, 0.6f } }).macro (2, "Breath", { { nLevel, 0.4f } }).macro (3, "Signal", { { bLevel, 0.4f }, { bPos, 0.4f } })
        .macro (4, "Orbit", { { rvMix, 0.4f }, { dlMix, 0.3f } }).vibrato (5, 0.1f).delay (d8dot, 0.45f, 0.18f).reverb (0.7f, 3, 0.24f);
}

void plucksAndKeys (Bank& b)
{
    const char* c = "Pluck & Keys";
    pluck (b.add ("Rainglass", c, 0.701f).osc (A, tFmGlass, 0.3f, 0.65f).tight (A).osc (B, tBell, 0.3f, 0.35f, 1), 0.9f, 0.8f, 2200, 0.2f).macro (1, "Hardness", { { aPos, 0.5f } }).macro (2, "Bell", { { bLevel, 0.4f } })
        .macro (3, "Mute", { { e1Decay, -0.18f }, { e1Release, -0.15f } }).macro (4, "Rain", { { dlMix, 0.35f }, { rvMix, 0.25f } }).mod (srcVelocity, aPos, 0.2f).delay (d8dot, 0.5f, 0.2f).reverb (0.7f, 3, 0.25f);
    pluck (b.add ("Felt Hammer", c, 1.000f).osc (A, tStruck, 0.7f, 0.75f).uni (A, 2, 0.05f, 0.8f, 0.5f).osc (B, tStruck, 0.9f, 0.4f, 0, 0, 3).noise (brown, 0.5f, 0.06f), 2.2f, 0.35f, 1300, 0.12f).mod (srcVelocity, aPos, -0.4f)
        .macro (1, "Hardness", { { aPos, -0.5f }, { fCutoff, 0.18f } }).macro (2, "Felt", { { nLevel, 0.4f } }).macro (3, "Tremolo", { { chMix, 0.4f }, { chDepth, 0.3f } }).macro (4, "Room", { { rvMix, 0.35f } }).chorus (0.5f, 0.25f, 0.06f).reverb (0.5f, 1.8f, 0.16f);
    pluck (b.add ("Tin Marimba", c, 0.654f).osc (A, tSheet, 0.15f, 0.45f).tight (A).osc (B, tFour, 0.02f, 0.7f).tight (B), 0.4f, 0.3f, 1800, 0.22f).macro (1, "Tin", { { aLevel, 0.4f }, { aPos, 0.4f } }).macro (2, "Length", { { e1Decay, 0.18f }, { e1Release, 0.15f } })
        .macro (3, "Roll", { { dlFeed, 0.35f }, { dlMix, 0.35f } }).macro (4, "Room", { { rvMix, 0.35f } }).mod (srcVelocity, aLevel, 0.2f).delay (d16, 0.35f, 0.05f).reverb (0.45f, 1.4f, 0.16f);
    pluck (b.add ("Mallet Moon", c, 0.945f).osc (A, tBell, 0.5f, 0.6f).tight (A).osc (B, tFmSoft, 0.1f, 0.6f, -1).tight (B), 1.3f, 1, 1500, 0.2f).lfoHz (1, 4.2f, round()).depth (1, "Tremolo", 0.3f, srcLfo1, { { aLevel, -0.4f }, { bLevel, -0.4f } })
        .macro (2, "Strike", { { aPos, -0.45f }, { fCutoff, 0.15f } }).macro (3, "Body", { { bLevel, 0.35f } }).macro (4, "Moonlight", { { rvMix, 0.4f }, { rvDecay, 0.2f } }).chorus (0.3f, 0.3f, 0.15f).reverb (0.75f, 3.5f, 0.28f);
    b.add ("Drawbar Club", c, 0.692f).osc (A, tOrgan, 0.6f, 0.7f).osc (B, tOrgan, 0.2f, 0.4f, 1).voices (12).velo (0.1f).env (1, 0.002f, 0.5f, 0.85f, 0.06f).env (2, 0.001f, 0.06f, 0, 0.04f).mod (srcEnv2, bLevel, 0.4f).filter (low12, 6000, 0.05f, 0.2f)
        .macro (1, "Drawbars", { { aPos, 0.4f }, { bPos, 0.6f } }).macro (2, "Rotary", { { chRate, 0.4f }, { chMix, 0.3f } }).macro (3, "Growl", { { dsDrive, 0.4f }, { dsMix, 0.4f } }).macro (4, "Room", { { rvMix, 0.3f } }).drive (tube, 0.3f, 0.3f).chorus (0.8f, 0.45f, 0.4f).reverb (0.4f, 1.2f, 0.1f);
    pluck (b.add ("Electric Porcelain", c, 0.742f).osc (A, tFmSoft, 0.2f, 0.75f).tight (A).osc (B, tFmGlass, 0.2f, 0.25f).tight (B), 2, 0.3f, 3000, 0.1f).env (3, 0.001f, 0.25f, 0, 0.1f).mod (srcEnv3, bLevel, 0.25f).mod (srcVelocity, aPos, 0.35f)
        .lfoHz (1, 3.6f, round(), 0, freeRun).depth (1, "Tremolo", 0.25f, srcLfo1, { { aPan, 0.35f }, { bPan, 0.35f } }, true).macro (2, "Tine", { { bLevel, 0.4f }, { bPos, 0.35f } }).macro (3, "Bark", { { aPos, 0.4f }, { dsMix, 0.4f } })
        .macro (4, "Space", { { rvMix, 0.35f }, { chMix, 0.25f } }).drive (tube, 0.3f, 0.12f).chorus (0.45f, 0.35f, 0.2f).reverb (0.5f, 1.8f, 0.14f);
    pluck (b.add ("Koto Circuit", c, 1.000f).osc (A, tString, 0.15f, 0.75f).tight (A).osc (B, tComb, 0.4f, 0.3f), 0.8f, 0.4f, 1600, 0.28f).env (3, 0.001f, 0.35f, 0, 0.1f).mod (srcEnv3, aPos, -0.12f).macro (1, "Pick", { { bLevel, 0.4f }, { fReso, 0.35f } })
        .macro (2, "Dull", { { aPos, 0.6f } }).macro (3, "Bend", { { aFine, -0.2f }, { bFine, 0.12f } }).macro (4, "Garden", { { dlMix, 0.35f }, { rvMix, 0.25f } }).mod (srcVelocity, bLevel, 0.15f).delay (d8, 0.4f, 0.1f).reverb (0.55f, 2, 0.18f);
    pluck (b.add ("Muted Wire", c, 0.790f).osc (A, tString, 0.5f, 0.75f).tight (A).osc (B, tSineSaw, 0.8f, 0.4f).uni (B, 3, 0.12f), 0.18f, 0.08f, 600, 0.3f).macro (1, "Unmute", { { e1Decay, 0.22f }, { e2Decay, 0.2f }, { e1Release, 0.12f } })
        .macro (2, "Pick", { { fCutoff, 0.22f }, { fReso, 0.25f } }).macro (3, "Double", { { spMix, 0.5f } }).macro (4, "Echo", { { dlMix, 0.4f } }).drive (soft, 0.45f, 0.8f).spread (3, 0.25f, 0.35f, 0.08f).delay (d8dot, 0.4f, 0.12f).reverb (0.35f, 1, 0.1f);
    pluck (b.add ("Bell Courtyard", c, 0.852f).osc (A, tBell, 0.15f, 0.7f).osc (B, tSheet, 0.4f, 0.3f, 1).uni (B, 2, 0.08f), 2.4f, 2, 3500, 0.12f).macro (1, "Strike", { { bLevel, 0.4f }, { fCutoff, 0.15f } }).macro (2, "Hum", { { aPos, 0.6f } })
        .macro (3, "Damp", { { e1Decay, -0.2f }, { e1Release, -0.2f } }).macro (4, "Courtyard", { { rvMix, 0.4f }, { rvSize, 0.25f } }).mod (srcVelocity, bLevel, 0.2f).chorus (0.2f, 0.25f, 0.1f).reverb (0.8f, 3.5f, 0.28f);
    pluck (b.add ("Confetti Line", c, 0.871f).osc (A, tPulse, 0.3f, 0.6f).uni (A, 3, 0.14f).osc (B, tTilt, 0.8f, 0.4f, 1).uni (B, 5, 0.25f), 0.25f, 0.18f, 800, 0.4f).depth (1, "Toss", 0.5f, srcRandom, { { aPos, 0.6f }, { fCutoff, 0.35f } })
        .mod (srcRandom, aPan, 0.3f, true).mod (srcRandom, bPan, -0.3f, true).macro (2, "Length", { { e1Decay, 0.18f } }).macro (3, "Bright", { { bLevel, 0.35f }, { fCutoff, 0.2f } }).macro (4, "Echo", { { dlMix, 0.35f }, { dlFeed, 0.25f } }).drive (soft, 0.4f, 0.8f).delay (d8dot, 0.5f, 0.2f).reverb (0.5f, 1.8f, 0.16f);
}

void pads (Bank& b)
{
    const char* c = "Pad";
    b.add ("Slow Aurora", c, 0.631f).osc (A, tSineSaw, 0.6f, 0.6f).uni (A, 7, 0.25f).osc (B, tBand, 0.2f, 0.45f, 1).uni (B, 4, 0.2f).voices (10).velo (0.3f).env (1, 0.9f, 2, 0.9f, 1.6f).filter (low24, 1600, 0.1f, 0, 0.3f).lfo (1, bars4, round(), freeRun).lfo (2, bars2, triangle(), freeRun)
        .depth (1, "Lights", 0.6f, srcLfo1, { { bPos, 0.7f }, { fCutoff, 0.12f } }).mod (srcLfo2, bPan, 0.3f, true).macro (2, "Dawn", { { fCutoff, 0.25f } }).macro (3, "Fast", { { e1Attack, -0.35f } }).macro (4, "Sky", { { rvMix, 0.35f }, { rvDecay, 0.15f } }).chorus (0.2f, 0.5f, 0.3f).reverb (0.85f, 5, 0.35f);
    b.add ("Warm Concrete", c, 0.676f).osc (A, tFour, 0.65f, 0.6f, 0, 0, -7).uni (A, 4, 0.18f).osc (B, tFour, 1, 0.45f, -1, 0, 6).uni (B, 3, 0.14f).voices (10).velo (0.3f).env (1, 0.45f, 1.5f, 0.85f, 1).filter (ladder, 900, 0.12f, 0.25f, 0.3f)
        .env (2, 1.2f, 2, 0.6f, 1).mod (srcEnv2, fCutoff, 0.12f).macro (1, "Sun", { { fCutoff, 0.28f } }).macro (2, "Grain", { { nLevel, 0.35f }, { dsMix, 0.4f } }).macro (3, "Sway", { { chMix, 0.35f }, { chDepth, 0.3f } }).macro (4, "Space", { { rvMix, 0.35f } })
        .noise (pink, 0.4f, 0.03f).drive (tube, 0.3f, 0.2f).chorus (0.3f, 0.45f, 0.3f).reverb (0.65f, 2.8f, 0.22f);
    b.add ("Breathing Room", c, 0.556f).osc (A, tChoir, 0.4f, 0.6f).uni (A, 5, 0.2f).osc (B, tSineSaw, 0.4f, 0.45f).uni (B, 5, 0.22f).noise (pink, 0.65f, 0.08f).voices (8).velo (0.3f).env (1, 0.5f, 1.5f, 0.9f, 1.2f).filter (low12, 1800, 0.1f).lfo (1, bar1, round())
        .depth (1, "Breathe", 0.6f, srcLfo1, { { fCutoff, 0.2f }, { nLevel, 0.3f }, { aLevel, 0.2f } }).macro (2, "Vowel", { { aPos, 0.5f } }).macro (3, "Air", { { eqHiGain, 0.15f }, { fCutoff, 0.15f } }).macro (4, "Room", { { rvMix, 0.4f } }).eq (160, -1, 6000, 0).chorus (0.25f, 0.4f, 0.25f).reverb (0.7f, 3.2f, 0.28f);
    b.add ("Choir of Dust", c, 0.617f).osc (A, tChoir, 0.15f, 0.65f).uni (A, 6, 0.24f).osc (B, tVowels, 0.7f, 0.35f, -1).uni (B, 3, 0.15f).noise (crackle, 0.55f, 0.08f, false).voices (8).velo (0.3f).env (1, 0.6f, 1.5f, 0.9f, 1.4f).filter (low24, 2400, 0.08f)
        .lfo (1, bars2, round(), freeRun).mod (srcLfo1, aPos, 0.3f).macro (1, "Vowel", { { aPos, 0.5f }, { bPos, -0.5f } }).macro (2, "Dust", { { nLevel, 0.9f } }).macro (3, "Dim", { { fCutoff, -0.25f } }).macro (4, "Nave", { { rvMix, 0.35f }, { rvDecay, 0.15f } }).spread (5, 0.3f, 0.5f, 0.2f).reverb (0.9f, 5.5f, 0.36f);
    b.add ("Glacier Drift", c, 0.603f).osc (A, tStretch, 0.2f, 0.5f).uni (A, 4, 0.15f).osc (B, tFmGlass, 0.12f, 0.35f, 1).uni (B, 3, 0.12f).sub (subSine, -1, 0.35f).voices (8).velo (0.3f).env (1, 1.2f, 2, 0.9f, 2).filter (low24, 2600, 0.1f).lfo (1, bars4, triangle(), freeRun)
        .depth (1, "Drift", 0.6f, srcLfo1, { { aPos, 0.6f }, { bPos, 0.3f } }).macro (2, "Ice", { { bLevel, 0.4f }, { fCutoff, 0.15f } }).macro (3, "Depth", { { sLevel, 0.45f } }).macro (4, "Vast", { { rvMix, 0.35f }, { dlMix, 0.25f } }).phaser (0.06f, 0.6f, 1200, 0.5f, 0.3f).delay (d2, 0.4f, 0.1f).reverb (0.9f, 5.5f, 0.36f);
    b.add ("Violet Distance", c, 0.650f).osc (A, tNotch, 0.3f, 0.6f).uni (A, 7, 0.28f).osc (B, tOctaves, 0.5f, 0.4f).uni (B, 3, 0.14f).voices (8).velo (0.3f).env (1, 0.3f, 1.5f, 0.85f, 0.9f).filter (low24, 2200, 0.12f, 0.1f).lfo (1, bars2, triangle(), freeRun).lfo (2, d4, duck())
        .mod (srcLfo1, aPos, 0.5f).macro (1, "Nearer", { { fCutoff, 0.25f } }).depth (2, "Pump", 0.3f, srcLfo2, { { aLevel, -0.55f }, { bLevel, -0.38f } }).macro (3, "Octaves", { { bLevel, 0.4f }, { bPos, 0.4f } }).macro (4, "Space", { { rvMix, 0.35f } }).chorus (0.3f, 0.45f, 0.25f).reverb (0.75f, 3.5f, 0.27f);
    b.add ("Tape Horizon", c, 0.582f).osc (A, tReed, 0.3f, 0.5f, 0, 0, -9).uni (A, 3, 0.18f).osc (B, tSineSaw, 0.55f, 0.5f, 0, 0, 8).uni (B, 5, 0.22f).voices (8).velo (0.35f).env (1, 0.25f, 1.5f, 0.85f, 0.8f).filter (low24, 1700, 0.08f, 0.2f).lfoHz (1, 0.45f, stagger(), 0, freeRun)
        .depth (1, "Flutter", 0.4f, srcLfo1, { { aFine, 0.12f }, { bFine, 0.1f } }, true).macro (2, "Hiss", { { nLevel, 0.35f } }).macro (3, "Worn", { { dsMix, 0.5f }, { fCutoff, -0.15f } }).macro (4, "Horizon", { { rvMix, 0.35f }, { dlMix, 0.2f } }).noise (pink, 0.7f, 0.04f, false)
        .drive (tube, 0.4f, 0.2f).chorus (0.5f, 0.4f, 0.2f).delay (d4dot, 0.35f, 0.08f, 0.35f).reverb (0.7f, 3, 0.24f);
    b.add ("Deep Field", c, 0.592f).osc (A, tScatter, 0.2f, 0.45f).uni (A, 5, 0.2f).osc (B, tTilt, 0.3f, 0.5f, -1).uni (B, 4, 0.18f).sub (subRound, -1, 0.3f).voices (8).velo (0.3f).env (1, 1.5f, 2, 1, 2.2f).filter (band12, 900, 0.15f, 0, 0.3f, 0.7f).lfo (1, bars8, round(), freeRun)
        .lfo (2, bars4, stagger(), freeRun).mod (srcLfo2, fCutoff, 0.18f).depth (1, "Evolve", 0.7f, srcLfo1, { { aPos, 0.75f } }).macro (2, "Stars", { { aLevel, 0.35f }, { fCutoff, 0.18f } }).macro (3, "Mass", { { sLevel, 0.4f }, { bLevel, 0.25f } }).macro (4, "Light Years", { { rvMix, 0.35f }, { dlMix, 0.3f } })
        .delay (d2, 0.45f, 0.12f).reverb (0.95f, 6, 0.38f);
}

void risersAndFx (Bank& b)
{
    const char* c = "Riser & FX";
    sawStack (b.add ("Uplift Four", c, 0.507f), 9, 0.2f, 1, 7, 0.25f, 0.35f).noise (white, 0.6f, 0.08f, false).filter (low24, 250, 0.2f, 0.1f).lfo (1, bars4, rise(), oneShot).lfo (2, d16, gate (0.5f)).mod (srcLfo1, fCutoff, 0.55f).mod (srcLfo1, aSemi, 0.5f).mod (srcLfo1, bSemi, 0.5f).mod (srcLfo1, aDetune, 0.4f)
        .macro (1, "Noise", { { nLevel, 0.55f } }).depth (2, "Gate", 0, srcLfo2, { { aLevel, -0.65f }, { bLevel, -0.35f }, { nLevel, -0.3f } }).macro (3, "Start Open", { { fCutoff, 0.35f } }).macro (4, "Space", { { rvMix, 0.4f } }).reverb (0.75f, 3, 0.2f);
    b.add ("Noise Ladder", c, 0.631f).set (aOn, 0).noise (white, 0.6f, 0.8f).filter (band24, 200, 0.4f, 0.1f).voices (4).env (1, 0.05f, 1, 1, 0.4f).lfo (1, bars4, climb(), oneShot).lfo (2, d4, steps()).mod (srcLfo1, fCutoff, 0.55f).depth (1, "Rungs", 0.6f, srcLfo2, { { fCutoff, 0.18f } })
        .macro (2, "Whistle", { { fReso, 0.4f } }).macro (3, "Flange", { { phMix, 0.5f }, { phFeed, 0.3f } }).macro (4, "Space", { { rvMix, 0.4f }, { dlMix, 0.25f } }).phaser (0.2f, 0.7f, 1200, 0.5f, 0.05f).delay (d8dot, 0.4f, 0.1f).reverb (0.7f, 2.5f, 0.2f);
    b.add ("Siren Climb", c, 0.437f).osc (A, tSiren, 0.1f, 0.65f).uni (A, 5, 0.2f).osc (B, tSyncSine, 0.1f, 0.5f).voices (4).env (1, 0.1f, 1, 1, 0.4f).filter (low24, 1500, 0.15f, 0.2f).lfo (1, bars4, rise(), oneShot).lfoHz (2, 1.2f, triangle()).mod (srcLfo1, aSemi, 0.5f).mod (srcLfo1, bSemi, 0.5f)
        .mod (srcLfo1, bPos, 0.8f).mod (srcLfo1, fCutoff, 0.3f).mod (srcLfo1, l2Rate, 0.3f).depth (1, "Alarm", 0.6f, srcLfo2, { { aFine, 0.4f }, { aPos, 0.4f } }).macro (2, "Panic", { { l2Rate, 0.2f }, { dsMix, 0.5f } }).macro (3, "Dim", { { ffCutoff, -0.4f } }).macro (4, "Space", { { rvMix, 0.4f }, { dlMix, 0.25f } })
        .drive (soft, 0.4f, 0.2f).fxFilterAt (low24, 12000, 0.05f).delay (d8, 0.4f, 0.12f).reverb (0.7f, 2.5f, 0.2f);
    sawStack (b.add ("Fall Away", c, 0.501f), 7, 0.3f, 0, 5, 0.35f, 0.45f).noise (white, 0.5f, 0.12f).filter (low24, 180, 0.2f, 0.1f).lfo (1, bars2, fall(), oneShot).mod (srcLfo1, fCutoff, 0.6f).mod (srcLfo1, aSemi, 0.5f).mod (srcLfo1, bSemi, 0.5f).env (1, 0.002f, 1, 1, 0.8f)
        .macro (1, "Noise", { { nLevel, 0.85f } }).macro (2, "Hold Open", { { fCutoff, 0.3f } }).macro (3, "Swirl", { { phMix, 0.5f } }).macro (4, "Space", { { rvMix, 0.4f }, { dlMix, 0.25f } }).phaser (0.25f, 0.6f, 800, 0.5f, 0.1f).delay (d8dot, 0.45f, 0.12f).reverb (0.8f, 3.5f, 0.25f);
    b.add ("Trapdoor Boom", c, 0.729f).osc (A, tSineSaw, 0.04f, 0.95f).tight (A).mono (0).velo (0.3f).env (1, 0.001f, 2.4f, 0, 0.5f).env (2, 0.001f, 0.9f, 0, 0.4f).mod (srcEnv2, aSemi, 0.5f).noise (brown, 0.5f, 0.1f).filter (low12, 1200, 0.05f).set (aFilter, 0)
        .env (3, 0.001f, 0.2f, 0, 0.1f).mod (srcEnv3, nLevel, 0.5f).macro (1, "Fall Time", { { e2Decay, 0.15f }, { e1Decay, 0.12f } }).macro (2, "Debris", { { nLevel, 0.4f }, { fCutoff, 0.2f } }).macro (3, "Weight", { { dsMix, 0.7f } }).macro (4, "Cavern", { { rvMix, 0.35f } }).drive (tube, 0.45f, 0.2f).reverb (0.8f, 3, 0.1f, 0.6f);
    b.add ("Impact Dust", c, 0.646f).osc (A, tSheet, 0.7f, 0.5f, -2).uni (A, 6, 0.4f).osc (B, tSineSaw, 0.05f, 0.8f, -1).tight (B).voices (4).velo (0.4f).noise (white, 0.45f, 0.5f).env (1, 0.001f, 0.9f, 0, 0.7f).env (2, 0.001f, 0.35f, 0, 0.3f).mod (srcEnv2, bSemi, 0.5f).mod (srcEnv2, fCutoff, 0.35f).filter (low24, 700, 0.1f, 0.3f)
        .macro (1, "Metal", { { aLevel, 0.45f }, { aPos, 0.3f } }).macro (2, "Dust", { { nLevel, 0.4f }, { fCutoff, 0.2f } }).macro (3, "Crush", { { dsMix, 0.6f } }).macro (4, "Aftermath", { { rvMix, 0.4f }, { rvDecay, 0.2f } }).drive (hard, 0.4f, 0.25f).reverb (0.9f, 4.5f, 0.35f);
    b.add ("Laser Rain", c, 0.569f).osc (A, tSyncSine, 0.6f, 0.7f, 1).osc (B, tFmGlass, 0.5f, 0.3f, 1).voices (12).velo (0.4f).env (1, 0.001f, 0.35f, 0, 0.2f).env (2, 0.001f, 0.14f, 0, 0.1f).mod (srcEnv2, aSemi, 0.5f).mod (srcEnv2, aPos, 0.4f).mod (srcRandom, aPan, 0.45f, true).mod (srcRandom, bPan, -0.45f, true)
        .filter (high12, 300, 0.1f).macro (1, "Beam", { { e2Decay, 0.18f }, { e1Decay, 0.12f } }).macro (2, "Glass", { { bLevel, 0.5f } }).macro (3, "Aim Low", { { aPos, -0.5f } }).macro (4, "Storm", { { dlMix, 0.4f }, { dlFeed, 0.3f }, { rvMix, 0.2f } }).delay (d16, 0.6f, 0.28f).reverb (0.7f, 2.4f, 0.2f);
    b.add ("Reverse Tide", c, 0.627f).osc (A, tSineSaw, 0.8f, 0.55f).uni (A, 9, 0.35f).osc (B, tBand, 0.1f, 0.45f, 1).uni (B, 4, 0.2f).noise (pink, 0.7f, 0.15f).voices (6).velo (0.3f).env (1, 1.9f, 1, 1, 0.08f, 0, 0.2f).filter (low24, 300, 0.15f).lfo (1, bar1, rise(), oneShot).mod (srcLfo1, fCutoff, 0.5f).mod (srcLfo1, bPos, 0.7f)
        .macro (1, "Foam", { { nLevel, 0.45f } }).macro (2, "Pull", { { fReso, 0.4f }, { aDetune, 0.3f } }).macro (3, "Shallow", { { fCutoff, 0.25f } }).macro (4, "Space", { { rvMix, 0.4f } }).chorus (0.3f, 0.4f, 0.2f).reverb (0.7f, 1.8f, 0.2f);
}
}

const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> all = []
    {
        Bank bank;
        bank.all.reserve (600); // add() hands out references that must stay valid while a recipe is written
        futureBass (bank); drumAndBass (bank); bass (bank); leads (bank); plucksAndKeys (bank); pads (bank); risersAndFx (bank);
        supersaws (bank); moreFutureBass (bank); heavyBasses (bank); ambient (bank); atmospheres (bank); voicesAndTalk (bank);
        bellsAndMallets (bank); stringsAndPlucks (bank); keysAndOrgans (bank); eightOhEights (bank); drumsAndHits (bank); sequences (bank); glitches (bank); oddLeads (bank); moreEffects (bank);
        lowHighBasses (bank); hyperpop (bank); // new families go last, projects remember positions
        std::vector<Preset> v;
        Preset init; init.name = "Init"; init.category = "Basic";
        for (const char* m : { "Macro 1", "Macro 2", "Macro 3", "Macro 4" }) init.macroNames.push_back (m);
        v.push_back (std::move (init));
        for (auto& r : bank.all)
        {
            std::erase_if (r.p.lfos, [&] (auto& l) { return std::none_of (r.p.mods.begin(), r.p.mods.end(), [&] (auto& m) { return m.src == srcLfo1 + l.lfo; }); });
            v.push_back (std::move (r.p));
        }
        return v;
    }();
    return all;
}
}
