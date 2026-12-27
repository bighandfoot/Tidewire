#include "PresetRecipes.h"
namespace tw::recipes
{
void supersaws (Bank& b)
{
    auto S = [&] (const char* name, float trim, int ua, float da, int tableB, float posB, int octB, int ub, float db, float levelB, float hz) -> Recipe&
    {
        return sawStack (b.add (name, "Supersaw", trim), ua, da, octB, ub, db, levelB).osc (B, tableB, posB, levelB, octB).filter (low24, hz, 0.06f, 0.1f, 0.2f)
            .lfo (1, d4, duck()).macro (1, "Open", { { fCutoff, 0.24f }, { eqHiGain, 0.1f } }).depth (2, "Pump", 0, srcLfo1, { { aLevel, -0.65f }, { bLevel, -0.5f } })
            .macro (3, "Wide", { { aDetune, 0.3f }, { spMix, 0.5f } }).macro (4, "Space", { { rvMix, 0.35f }, { dlMix, 0.2f } })
            .spread (4, 0.25f, 0.35f, 0.12f).eq (130, 1, 7000, 1.5f).comp (-22, 4, 5, 0.6f, true).delay (d8dot, 0.3f, 0.05f).reverb (0.6f, 2.2f, 0.16f);
    };
    // ---- wide chords ----
    S ("Thousand Suns", 0.411f, 16, 0.36f, tSineSaw, 0.95f, 1, 12, 0.4f, 0.55f, 15000).sub (subSine, -1, 0.4f).spread (7, 0.5f, 0.7f, 0.45f).reverb (0.85f, 3.4f, 0.28f);
    S ("Silk Thread", 0.640f, 7, 0.14f, tTilt, 0.35f, 0, 5, 0.1f, 0.45f, 1900).env (1, 0.05f, 1, 0.9f, 0.5f).comp (-14, 2, 2, 0.4f).eq (200, 2, 5000, -3).chorus (0.25f, 0.5f, 0.35f);
    S ("Raw Timber", 0.551f, 3, 0.45f, tSineSaw, 1, -1, 2, 0.3f, 0.7f, 16000).comp (-10, 2, 0, 0.3f).set (rvMix, 0.02f).set (dlMix, 0).set (spMix, 0.04f).velo (0.6f);
    S ("Razor Choir", 0.388f, 9, 0.3f, tChoir, 0.6f, 1, 7, 0.3f, 0.75f, 9000).lfo (2, bars2, round(), freeRun).mod (srcLfo2, bPos, 0.5f, true).reverb (0.8f, 3.5f, 0.28f);
    S ("Octave Giants", 0.406f, 7, 0.16f, tOctaves, 1, 1, 5, 0.18f, 0.75f, 13000).sub (subSquare, -1, 0.45f).eq (110, 3, 8000, 3).set (aOct, -1).chorus (0.5f, 0.4f, 0.3f);
    S ("Jetstream", 0.489f, 11, 0.33f, tSineSaw, 0.9f, 1, 7, 0.36f, 0.5f, 9000).phaser (0.1f, 0.8f, 1200, 0.75f, 0.6f).macro (3, "Turbulence", { { phDepth, 0.2f }, { phFeed, 0.18f }, { phFreq, 0.25f }, { aDetune, 0.3f } });
    S ("Low Ceiling", 0.521f, 5, 0.2f, tBrass, 0.5f, -1, 3, 0.15f, 0.6f, 480).filter (ladder, 480, 0.25f, 0.3f, 0.3f).env (2, 0.02f, 0.7f, 0.2f, 0.3f).mod (srcEnv2, fCutoff, 0.18f).drive (tube, 0.3f, 0.5f);
    S ("Saw Orchestra", 0.539f, 8, 0.18f, tBrass, 0.6f, 0, 6, 0.2f, 0.55f, 5200).env (1, 0.14f, 1.5f, 0.85f, 0.55f).lfoHz (4, 5.4f, round(), 0.6f).mod (srcLfo4, aFine, 0.03f, true).mod (srcLfo4, bFine, 0.04f, true).reverb (0.9f, 3.2f, 0.34f).comp (-12, 2, 2, 0.3f);
    S ("Slow Burn", 0.435f, 12, 0.35f, tSineSaw, 1, 1, 9, 0.38f, 0.5f, 220).env (1, 0.4f, 1, 1, 0.8f).env (2, 3.2f, 1, 1, 0.8f).mod (srcEnv2, fCutoff, 0.6f).macro (1, "Burn", { { e2Attack, -0.25f }, { fReso, 0.35f } });
    S ("Hollow Moon", 0.395f, 9, 0.3f, tOddEven, 0, 0, 7, 0.26f, 0.7f, 1000).filter (notch, 900, 0.55f, 0, 0.3f).lfo (3, bars2, round(), freeRun).mod (srcLfo3, fCutoff, 0.35f, true).macro (1, "Phase", { { fReso, 0.4f }, { fCutoff, 0.25f }, { eqHiGain, -0.15f } });
    // ---- rhythm built in ----
    S ("Rolling Shutters", 0.467f, 9, 0.32f, tPulse, 0.3f, 1, 5, 0.25f, 0.5f, 9000).set (aLevel, 0.1f).set (bLevel, 0.05f).move (d2, gateTriple(), "Shutter", 0.95f, { { aLevel, 0.6f }, { bLevel, 0.5f }, { fCutoff, 0.1f } });
    S ("Broken Escalator", 0.435f, 7, 0.24f, tSteps, 0.5f, 0, 5, 0.3f, 0.6f, 7000).set (aLevel, 0.12f).set (bLevel, 0.1f).warp (B, wQuantize, 0.35f).move (bar1, gateSkip(), "Stumble", 0.95f, { { aLevel, 0.6f }, { bLevel, 0.55f } }).lfo (2, d2, steps(), retrig, 0).mod (srcLfo2, bPos, 0.5f).drive (crush, 0.35f, 0.4f);
    S ("Sunset Compressor", 0.390f, 12, 0.36f, tFour, 0.66f, 1, 7, 0.3f, 0.5f, 8000).move (d4, duck(), "Pump", 0.95f, { { aLevel, -0.7f }, { bLevel, -0.55f }, { nLevel, -0.3f }, { fCutoff, -0.15f } }).noise (white, 0.8f, 0.12f).comp (-30, 6, 9, 0.85f, true);
    S ("Backwards Parade", 0.441f, 9, 0.34f, tSineSaw, 1, 1, 7, 0.3f, 0.5f, 700).env (1, 1.6f, 1, 1, 0.04f, 0, 0.9f).move (bar1, rise(), "Suck", 0.8f, { { fCutoff, 0.5f }, { aDetune, 0.3f } }, oneShot).reverb (0.7f, 1.2f, 0.1f);
    // ---- short ----
    S ("Supernova Stab", 0.748f, 14, 0.38f, tSineSaw, 1, 1, 9, 0.4f, 0.6f, 1200).env (1, 0.001f, 0.32f, 0, 0.18f).env (2, 0.001f, 0.2f, 0, 0.1f).mod (srcEnv2, fCutoff, 0.35f).macro (2, "Length", { { e1Decay, 0.18f }, { e2Decay, 0.2f }, { e1Release, 0.15f } }).drive (hard, 0.3f, 0.5f).reverb (0.7f, 1.8f, 0.28f).comp (-24, 8, 8, 1).set (coAttack, 0.3f);
    S ("Paper Cannon", 0.894f, 5, 0.3f, tLogic, 0.2f, 1, 3, 0.2f, 0.35f, 1500).env (1, 0.001f, 0.16f, 0, 0.08f).noise (white, 0.7f, 0.25f, false).env (3, 0.001f, 0.05f, 0, 0.03f).mod (srcEnv3, aSemi, 0.5f).mod (srcEnv3, bSemi, 0.5f).macro (2, "Length", { { e1Decay, 0.2f }, { e1Release, 0.15f } }).set (dlMix, 0.18f).set (dlFeed, 0.45f).comp (-24, 8, 8, 1).set (coAttack, 0.3f);
    S ("Arena Pluck", 0.802f, 9, 0.3f, tSineSaw, 1, 1, 7, 0.33f, 0.6f, 380).env (1, 0.001f, 0.7f, 0, 0.4f).env (2, 0.001f, 0.32f, 0, 0.3f).mod (srcEnv2, fCutoff, 0.5f).velo (0.6f).macro (2, "Length", { { e1Decay, 0.15f }, { e2Decay, 0.18f } }).delay (d8dot, 0.45f, 0.24f).reverb (0.75f, 2.6f, 0.28f).comp (-24, 8, 8, 1).set (coAttack, 0.3f).drive (soft, 0.4f, 1).order (squashThenDrive());
    // ---- leads ----
    S ("Skyline Runner", 0.5f, 7, 0.22f, tSineSaw, 1, -1, 5, 0.18f, 0.55f, 8000).mono (0.07f).vibrato().delay (d8dot, 0.4f, 0.22f).macro (2, "Edge", { { dsDrive, 0.4f }, { dsMix, 0.4f } }).drive (soft, 0.25f, 0.4f);
    S ("Screaming Kite", 0.395f, 5, 0.18f, tSyncSaw, 0.5f, 0, 5, 0.22f, 0.7f, 11000).mono (0.05f).vibrato (6, 0.12f).warp (A, wSync, 0.3f).env (2, 0.001f, 0.5f, 0.3f, 0.2f).mod (srcEnv2, aWarp, 0.4f).macro (2, "Scream", { { aWarp, 0.4f }, { bPos, 0.4f } }).drive (hard, 0.4f, 0.6f).delay (d8, 0.35f, 0.18f);
    S ("Elastic Saw", 0.5f, 3, 0.15f, tFold, 0.2f, 0, 2, 0.1f, 0.5f, 3500).mono (0.35f, false).env (3, 0.001f, 0.25f, 0, 0.1f).mod (srcEnv3, aSemi, -0.29f).mod (srcEnv3, bSemi, 0.29f).macro (2, "Stretch", { { gGlide, 0.35f }, { e3Decay, 0.2f }, { bPos, 0.5f } });
    // ---- heavy ones ----
    S ("Heavy Weather", 0.489f, 12, 0.4f, tReese, 0.6f, -1, 7, 0.35f, 0.8f, 1300).sub (subSquare, -1, 0.5f).drive (fold, 0.4f, 0.7f).comp (-34, 8, 10, 0.9f, true).eq (100, 4, 5000, 3).macro (2, "Pressure", { { dsDrive, 0.35f }, { fReso, 0.35f }, { fCutoff, -0.12f } }).lfoHz (3, 0.5f, stagger(), 0, freeRun).mod (srcLfo3, fCutoff, 0.3f).order (squashThenDrive());
    S ("Titan Chords", 0.395f, 16, 0.5f, tSineSaw, 1, -1, 14, 0.45f, 0.85f, 14000).drive (tube, 0.7f, 0.7f).comp (-32, 8, 10, 1, true).eq (90, 4, 9000, 4).set (rvMix, 0.1f).macro (2, "Crush", { { dsDrive, 0.3f }, { coGain, 0.1f }, { eqLoGain, 0.12f }, { bLevel, -0.35f } }).order (squashThenDrive());
    S ("Concrete Saws", 0.369f, 7, 0.3f, tHull, 0.7f, 0, 5, 0.25f, 0.8f, 2600).filter (band24, 1100, 0.25f, 0.6f, 0.2f, 0.7f).drive (fold, 0.45f, 0.75f).move (d2, stagger(), "Grind", 0.7f, { { fCutoff, 0.4f }, { bPos, 0.3f } }).comp (-30, 7, 9, 0.85f, true);
    S ("Voltage Storm", 0.332f, 7, 0.32f, tFmHard, 0.5f, 0, 3, 0.2f, 0.45f, 9000).warp (A, wFm, 0.18f).move (d4, doubleBite(), "Lightning", 0.8f, { { aWarp, 0.45f }, { fCutoff, -0.3f }, { aLevel, -0.3f } }).drive (hard, 0.5f, 0.6f).comp (-30, 6, 9, 0.8f, true);
    // ---- strange and interesting ones ----
    S ("Tape Parade", 0.483f, 5, 0.22f, tSineSaw, 0.6f, 0, 3, 0.18f, 0.6f, 2400).lfoHz (2, 0.7f, stagger(), 0, freeRun).mod (srcLfo2, aFine, 0.12f, true).mod (srcLfo2, bFine, 0.09f, true).noise (crackle, 0.4f, 0.4f, false).drive (crush, 0.3f, 0.35f, 0.6f).macro (2, "Warp", { { l2Rate, 0.3f }, { dsDrive, 0.4f }, { nLevel, 0.4f } }).eq (250, -4, 4000, -5);
    S ("Talking Crowd", 0.564f, 9, 0.35f, tVowels, 0.2f, 0, 6, 0.3f, 0.6f, 800).filter (vowel, 500, 0.7f, 0.2f).move (bar1, talk(), "Speak", 0.85f, { { fCutoff, 0.55f }, { bPos, 0.7f } }).macro (1, "Open", { { fMix, -0.6f }, { eqHiGain, 0.15f } });
    S ("Broken Cathedral", 0.402f, 11, 0.4f, tBell, 0.4f, 1, 4, 0.2f, 0.5f, 330).filter (combUp, 330, 0.75f, 0.1f, 1, 0.75f).lfo (3, bars4, round(), freeRun).mod (srcLfo3, fCutoff, 0.12f, true).macro (1, "Pipes", { { fReso, 0.2f }, { fCutoff, 0.25f } }).reverb (1, 6, 0.45f);
    S ("Bent Sunlight", 0.433f, 7, 0.24f, tPhaseBend, 0.5f, 1, 5, 0.3f, 0.55f, 9000).warp (A, wBendUp, 0.4f).warp (B, wMirror, 0.3f).move (d2, round(), "Bend", 0.8f, { { aWarp, 0.6f }, { bWarp, 0.6f } }, freeRun).chorus (0.3f, 0.5f, 0.3f);
    S ("Swarm Theory", 0.459f, 16, 0.95f, tScatter, 0.4f, 1, 16, 0.9f, 0.5f, 6000).set (aBlend, 1).set (bBlend, 1).lfo (2, d8t, stagger(), freeRun, 0.2f).mod (srcLfo2, aDetune, -0.4f).mod (srcLfo2, bPos, 0.6f).macro (3, "Calm", { { aDetune, -0.6f }, { bDetune, -0.6f } }).macro (2, "Sting", { { fReso, 0.6f }, { fCutoff, -0.2f } });
    S ("Glass Engine", 0.5f, 5, 0.2f, tSineSaw, 0.7f, 1, 5, 0.25f, 0.4f, 10000).warp (A, wRm, 0.6f).set (bSemi, 7).lfo (2, bars2, triangle(), freeRun).mod (srcLfo2, aWarp, 0.35f, true).macro (2, "Shatter", { { aWarp, 0.4f }, { bSemi, 0.21f } }).phaser (0.2f, 0.4f, 2500, 0.3f, 0.3f);
    S ("Staircase Saws", 0.430f, 7, 0.26f, tSineSaw, 0.9f, 1, 5, 0.24f, 0.4f, 6500).phrase (2, bar1, { 0, 7, 12, 7, 0, 5, 12, 10 }).macro (2, "Climb", { { aOct, 0.125f }, { fReso, 0.3f } }).delay (d8dot, 0.5f, 0.25f);
    S ("Saw Mirage", 0.472f, 11, 0.4f, tStretch, 0.5f, 1, 7, 0.35f, 0.6f, 3000).env (1, 0.8f, 1, 0.9f, 1.8f).lfo (2, bars4, round(), freeRun).mod (srcLfo2, aPan, 0.6f, true).mod (srcLfo2, bPan, -0.6f, true).mod (srcLfo2, bPos, 0.5f, true).macro (2, "Shimmer", { { bLevel, 0.3f }, { bOct, 0.125f }, { chMix, 0.4f } }).chorus (0.15f, 0.8f, 0.3f).reverb (0.95f, 5, 0.4f);
}

void moreFutureBass (Bank& b)
{
    auto F = [&] (const char* name, float trim, int ta, float pa, int ua, float da, int tb, float pb, int octB, int ub, float lb, float hz) -> Recipe&
    {
        return b.add (name, "Future Bass", trim).osc (A, ta, pa, 0.65f).uni (A, ua, da).osc (B, tb, pb, lb, octB).uni (B, ub, 0.3f).voices (8).velo (0.35f).env (1, 0.004f, 1, 0.9f, 0.2f)
            .filter (low24, hz, 0.1f, 0.15f, 0.2f).macro (1, "Open", { { fCutoff, 0.25f }, { eqHiGain, 0.1f } }).macro (3, "Wide", { { aDetune, 0.3f }, { spMix, 0.45f } }).macro (4, "Space", { { rvMix, 0.35f }, { dlMix, 0.2f } })
            .spread (4, 0.3f, 0.35f, 0.15f).eq (120, 2, 7000, 2).comp (-28, 5, 7, 0.8f, true).delay (d8dot, 0.3f, 0.07f).reverb (0.6f, 2, 0.18f);
    };
    F ("Gravity Bloom", 0.411f, tSineSaw, 1, 12, 0.38f, tVowels, 0.3f, 0, 7, 0.55f, 700).sub (subSine, -1, 0.6f).move (d4, wobble(), "Bloom", 0.85f, { { fCutoff, 0.42f }, { bPos, 0.5f } });
    F ("Candy Avalanche", 0.395f, tFour, 0.9f, 9, 0.3f, tFmGlass, 0.3f, 1, 3, 0.4f, 6000).set (aLevel, 0.1f).set (bLevel, 0.05f).move (d2, gateSkip(), "Tumble", 0.95f, { { aLevel, 0.6f }, { bLevel, 0.4f }, { fCutoff, 0.1f } }).lfo (2, d8t, triangle()).mod (srcLfo2, bPos, 0.4f);
    F ("Balcony Lights", 0.521f, tTilt, 0.7f, 7, 0.2f, tOrgan, 0.6f, 1, 3, 0.45f, 3200).env (1, 0.02f, 0.9f, 0.6f, 0.4f).move (d8, duck(), "Sway", 0.55f, { { aLevel, -0.5f }, { bLevel, -0.35f } }).chorus (0.6f, 0.5f, 0.4f);
    F ("Sugar Machine", 0.438f, tSyncSine, 0.3f, 7, 0.25f, tPulse, 0.5f, 1, 5, 0.4f, 9000).move (d8t, climb(), "Zip", 0.8f, { { aPos, 0.6f }, { aLevel, -0.3f } }).lfo (2, bar1, steps(), retrig, 0).mod (srcLfo2, aWarp, 0.4f).warp (A, wBendUp, 0.1f);
    F ("Vocal Confetti", 0.459f, tVowels, 0.1f, 5, 0.18f, tChoir, 0.6f, 1, 4, 0.5f, 7000).set (aLevel, 0.15f).set (bLevel, 0.1f).move (d8, gate (0.4f), "Chop", 0.95f, { { aLevel, 0.6f }, { bLevel, 0.45f } }).lfo (2, bar1, talk(), retrig, 0).mod (srcLfo2, aPos, 0.85f).mod (srcLfo2, fCutoff, -0.15f).drive (soft, 0.4f, 1).order (squashThenDrive());
    F ("Rubber Halo", 0.406f, tRubber, 0.4f, 7, 0.28f, tSineSaw, 0.9f, 1, 7, 0.45f, 2200).move (d4dot, doubleBite(), "Squash", 0.8f, { { aPos, 0.5f }, { fCutoff, 0.3f } }).drive (soft, 0.4f, 0.6f);
    F ("Moonlit Traffic", 0.5f, tReese, 0.4f, 9, 0.35f, tTilt, 0.4f, 1, 5, 0.45f, 1500).env (1, 0.08f, 1, 0.9f, 0.7f).move (bar1, round(), "Cruise", 0.7f, { { fCutoff, 0.25f }, { aPos, 0.5f } }, freeRun).phaser (0.2f, 0.5f, 700, 0.5f, 0.4f).reverb (0.85f, 3.5f, 0.32f);
    F ("Pocket Fireworks", 0.705f, tFmGlass, 0.5f, 5, 0.2f, tSineSaw, 1, 0, 5, 0.6f, 600).env (1, 0.001f, 0.4f, 0, 0.35f).env (2, 0.001f, 0.18f, 0, 0.2f).mod (srcEnv2, fCutoff, 0.5f).mod (srcEnv2, aPos, 0.4f).macro (2, "Length", { { e1Decay, 0.2f }, { e2Decay, 0.2f } }).set (dlMix, 0.28f).set (dlFeed, 0.5f).comp (-24, 8, 8, 1).set (coAttack, 0.3f).drive (soft, 0.4f, 1).order (squashThenDrive());
    F ("Tender Machinery", 0.413f, tReed, 0.4f, 6, 0.22f, tVowels, 0.7f, 0, 4, 0.5f, 2600).lfo (1, d8, triangle(), retrig).mod (srcLfo1, aFine, 0.05f, true).depth (2, "Purr", 0.7f, srcLfo1, { { fCutoff, 0.22f }, { bLevel, -0.3f } }).drive (tube, 0.3f, 0.5f);
    F ("Skybound Chops", 0.428f, tSineSaw, 1, 11, 0.36f, tSineSaw, 1, 1, 9, 0.5f, 10000).set (aLevel, 0.08f).set (bLevel, 0.05f).move (d4, gateTriple(), "Chop", 1, { { aLevel, 0.65f }, { bLevel, 0.5f } }).phrase (2, bar1, { 0, 0, 12, 0 }, false, true);
    F ("Pixel Heart", 0.413f, tSteps, 0.4f, 4, 0.18f, tPulse, 0.35f, 1, 3, 0.45f, 8000).phrase (2, d4, { 0, 12, 7, 12 }, false, true).drive (crush, 0.5f, 0.5f).macro (2, "Bits", { { dsDrive, 0.4f }, { dsMix, 0.45f }, { aPos, 0.4f } });
    F ("Honey Static", 0.435f, tBrass, 0.6f, 7, 0.24f, tSineSaw, 0.7f, 1, 7, 0.4f, 1200).env (2, 0.06f, 0.5f, 0.35f, 0.3f).mod (srcEnv2, fCutoff, 0.35f).noise (pink, 0.7f, 0.15f).move (d4, fall(), "Hush", 0.6f, { { nLevel, 0.4f }, { bLevel, 0.3f } });
}
}
