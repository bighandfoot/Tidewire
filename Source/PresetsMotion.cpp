#include "PresetRecipes.h"
// Sounds that play themselves: hold one key and a phrase, a groove or a small accident comes out. Plus leads with a personality.
namespace tw::recipes
{
void sequences (Bank& b)
{
    // LFO 3 walks through the notes, LFO 1 re-triggers the level at "rate", so every step is a fresh note.
    auto Q = [&] (const char* name, int ta, float pa, int oa, int tb, float pb, int ob, float lb, float hz, int length, int rate, std::initializer_list<int> notes) -> Recipe&
    {
        return b.add (name, "Sequence", 0.5f).osc (A, ta, pa, 0.65f, oa).osc (B, tb, pb, lb, ob).voices (8).velo (0.3f).env (1, 0.003f, 1, 1, 0.25f).filter (low24, hz, 0.2f, 0.1f, 0.3f)
            .phrase (3, length, notes).lfo (1, rate, fall(), retrig, 0.02f).depth (2, "Pluck", 0.8f, srcLfo1, { { fCutoff, 0.38f } }).mod (srcLfo1, gMaster, 0.1f)
            .macro (1, "Open", { { fCutoff, 0.25f }, { aPos, 0.3f }, { bPos, 0.25f } }).macro (3, "Bite", { { fReso, 0.4f }, { dsMix, 0.6f } }).macro (4, "Echo", { { dlMix, 0.35f }, { rvMix, 0.22f } })
            .drive (soft, 0.4f, 0.08f).delay (d8dot, 0.45f, 0.18f).reverb (0.6f, 2, 0.16f);
    };
    Q ("Constellation Runner", tSineSaw, 0.8f, 0, tFmGlass, 0.2f, 1, 0.25f, 500, bar1, d16, { 0, 7, 12, 7, 0, 7, 10, 7, 0, 5, 12, 5, 0, 5, 10, 5 }).set (gMaster, 0.533f);
    Q ("Robot Goes to Work", tPulse, 0.2f, -1, tLogic, 0.2f, 0, 0.3f, 400, d2, d8, { 0, 0, 12, 0 }).macro (2, "Overtime", { { l1Rate, 0.2f }, { fCutoff, 0.15f }, { bPos, 0.6f } }).drive (crush, 0.3f, 0.3f).set (gMaster, 0.765f);
    Q ("Marble Run", tBell, 0.5f, 1, tStruck, 0.4f, 0, 0.35f, 900, bar1, d8t, { 12, 10, 7, 5, 3, 0, 12, 9, 7, 4, 2, 0 }).delay (d8t, 0.4f, 0.2f).set (gMaster, 0.581f);
    Q ("Pentatonic Rainfall", tFmSoft, 0.2f, 1, tSineSaw, 0.1f, 0, 0.4f, 600, bar1, d16, { 12, 9, 7, 4, 2, 0, 7, 4, 9, 7, 2, 4, 12, 7, 9, 0 }).mod (srcLfo3, aPan, 0.5f, true).reverb (0.9f, 3.5f, 0.32f).set (gMaster, 0.483f);
    Q ("Acid Escalator", tSineSaw, 1, -1, tPulse, 0.1f, -1, 0.3f, 220, bar1, d16, { 0, 0, 12, 0, 3, 0, 0, 10, 0, 0, 12, 7, 0, 5, 3, 0 }).mono (0.04f).filter (ladder, 220, 0.75f, 0.5f, 0.2f).drive (hard, 0.45f, 0.5f).set (gMaster, 0.542f);
    Q ("Baroque Malware", tString, 0.1f, 0, tPulse, 0.7f, 1, 0.3f, 800, d2, d16, { 0, 4, 7, 12, 7, 4, 7, 4 }).drive (crush, 0.25f, 0.2f).set (gMaster, 0.920f);
    Q ("Minor Conspiracy", tReese, 0.3f, -1, tFour, 0.5f, 0, 0.35f, 350, bars2, d8, { 0, 0, 3, 0, 7, 0, 8, 7, 0, 0, 3, 0, 5, 3, 2, 0 }).set (fReso, 0.4f).set (gMaster, 0.518f);
    Q ("Ping Pong Planets", tSineSaw, 0.05f, 1, tSineSaw, 0.05f, 0, 0.6f, 5000, d2, d8, { 0, 12, 7, 12 }).set (aPan, -0.7f).set (bPan, 0.7f).delay (d8, 0.6f, 0.35f).macro (2, "Paddle", { { aPos, 0.4f }, { bPos, 0.5f } }).set (gMaster, 0.428f);
    Q ("Seven Legged Spider", tComb, 0.5f, 0, tStruck, 0.2f, 1, 0.3f, 900, d2, d16t, { 0, 1, 7, 0, 6, 12, 1 }).set (gMaster, 0.640f);
    Q ("Trance Fossil", tSineSaw, 1, 0, tSineSaw, 1, 1, 0.4f, 380, bar1, d16, { 0, 0, 12, 0, 0, 12, 0, 7, 0, 0, 12, 0, 0, 10, 7, 5 }).uni (A, 7, 0.28f).uni (B, 5, 0.3f).set (gMaster, 0.581f);
    Q ("Clock With Feelings", tStruck, 0.3f, 1, tHull, 0.2f, 0, 0.3f, 1500, bar1, d4, { 0, 5, 3, 7 }).env (1, 0.003f, 1, 1, 1).reverb (0.85f, 3.2f, 0.32f).set (gMaster, 0.615f);
    Q ("Whole Tone Daydream", tPipe, 0.2f, 0, tFmGlass, 0.1f, 1, 0.25f, 500, bar1, d8, { 0, 2, 4, 6, 8, 10, 12, 6 }).set (l3Smooth, 0.25f).chorus (0.3f, 0.6f, 0.35f).set (gMaster, 0.581f);
    Q ("Bassline Detective", tFour, 0.7f, -2, tRubber, 0.2f, -1, 0.4f, 260, bar1, d8t, { 0, 0, 12, 0, 10, 0, 0, 3, 5, 0, 7, 3 }).mono (0.03f).set (dlMix, 0.05f).set (rvMix, 0.04f).set (gMaster, 0.792f);
    Q ("Koi Pond Computer", tSineSaw, 0.15f, 1, tRing, 0.2f, 1, 0.2f, 1600, bars2, d8dot, { 0, 7, 12, 4, 9, 7, 2, 12 }).delay (d8, 0.55f, 0.32f).set (gMaster, 0.483f);
    Q ("March of the Transistors", tSteps, 0.8f, -1, tPulse, 0.5f, 0, 0.35f, 700, d2, d8t, { 0, 0, 7, 0, 0, 12 }).drive (hard, 0.4f, 0.35f).set (gMaster, 0.477f);
    Q ("Desert Telegraph", tReed, 0.6f, 0, tSyncSaw, 0.2f, 0, 0.25f, 1100, bar1, d16, { 0, 1, 4, 1, 5, 4, 1, 0, 7, 8, 7, 5, 4, 1, 4, 0 }).set (gMaster, 0.568f);
    Q ("Falling Upwards", tOctaves, 0.4f, -1, tSineSaw, 0.4f, 0, 0.4f, 600, d4, d16, { 0, 4, 7, 12 }).move (d16, climb(), "Reverse", 0.8f, { { fCutoff, 0.4f }, { aPos, 0.3f } }).set (gMaster, 0.472f);
    Q ("Nocturne for Modem", tTalker, 0.4f, 0, tFmHard, 0.1f, 1, 0.2f, 1800, bar1, d16t, { 0, 12, 3, 10, 7, 5, 12, 0 }).macro (2, "Baud", { { aPos, 0.5f }, { bPos, 0.5f }, { bLevel, 0.3f } }).set (gMaster, 0.584f);
    Q ("Two Hands Four Moons", tFmSoft, 0.3f, 0, tString, 0.4f, 0, 0.5f, 400, bar1, d8, { 0, 7, 3, 10, 5, 12, 7, 3 }).phrase (4, d2t, { 0, 12, 7 }, false, true).mod (srcLfo3, bSemi, 0.0417f).set (gMaster, 0.533f);
    Q ("Arcade Champion", tPulse, 0, 1, tPulse, 0.5f, 0, 0.4f, 9000, d4, d32, { 0, 4, 7, 12 }).macro (2, "Level Up", { { aOct, 0.125f }, { bOct, 0.125f }, { aPos, 0.4f } }).drive (crush, 0.4f, 0.4f).set (gMaster, 0.706f);
    Q ("Submarine Boogie", tHull, 0.4f, -2, tBand, 0.2f, -1, 0.35f, 420, bar1, d8dot, { 0, 0, 7, 10, 0, 12, 10, 7 }).phaser (0.2f, 0.6f, 500, 0.6f, 0.4f).set (gMaster, 0.770f);
    Q ("Glacier Arpeggio", tStretch, 0.3f, 0, tTilt, 0.3f, 0, 0.4f, 700, bars4, d2, { 0, 7, 12, 10, 5, 12, 7, 3 }).env (1, 0.3f, 1, 1, 1.8f).set (l3Smooth, 0.1f).reverb (0.95f, 4.5f, 0.4f).set (gMaster, 0.555f);
    Q ("Suspicious Elevator Music", tOrgan, 0.4f, 0, tFmSoft, 0.2f, 1, 0.3f, 500, bar1, d4t, { 0, 4, 9, 7, 11, 4 }).chorus (0.6f, 0.5f, 0.35f).set (gMaster, 0.612f);
    Q ("Hummingbird Protocol", tSyncSine, 0.3f, 1, tFmGlass, 0.3f, 0, 0.2f, 3000, d8, d32, { 0, 12, 7, 12 }).lfoHz (2, 0.3f, round(), 0, freeRun).mod (srcLfo2, aPos, 0.6f).mod (srcLfo2, aPan, 0.4f, true);
    Q ("Orbital Railway", tEngine, 0.4f, -1, tSineSaw, 0.7f, -1, 0.4f, 300, bars2, d16, { 0, 0, 0, 0, 3, 3, 3, 3, 0, 0, 0, 0, 10, 10, 7, 7 }).phaser (0.08f, 0.8f, 700, 0.7f, 0.5f).set (gMaster, 0.864f);
    Q ("Lullaby in Eleven", tStruck, 0.6f, 1, tSineSaw, 0.05f, 0, 0.45f, 700, bar1, d8, { 0, 7, 12, 10, 7, 3, 5, 7, 3, 2, 0 }).noise (crackle, 0.3f, 0.2f, false).set (gMaster, 0.587f);
    Q ("Machine Learns Swing", tBrass, 0.4f, -1, tReed, 0.4f, 0, 0.3f, 600, bar1, d4t, { 0, 0, 3, 5, 5, 6, 7, 7, 10, 12, 12, 10 }).move (d2t, stagger(), "Swing", 0.8f, { { fCutoff, 0.4f }, { aPos, 0.4f } }).set (gMaster, 0.536f);
    Q ("Infinite Corridor", tFifths, 0.2f, 0, tNotch, 0.5f, 0, 0.4f, 500, d2, d8, { 0, 5, 7, 12 }).delay (d8dot, 0.7f, 0.4f, 0.4f).macro (4, "Corridor", { { dlFeed, 0.12f }, { rvMix, 0.35f }, { dlTone, -0.3f } }).set (gMaster, 0.551f);
    Q ("Popcorn on Saturn", tSineSaw, 0.1f, 1, tPhaseBend, 0.6f, 1, 0.3f, 900, bar1, d16, { 0, 10, 0, 7, 3, 7, 0, 0, 0, 10, 0, 7, 5, 3, 0, 0 }).noise (white, 0.7f, 0.05f);
    Q ("Tectonic Techno", tGrit, 0.1f, -2, tHull, 0.7f, -1, 0.4f, 300, bar1, d16, { 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 3, 0, 0, 1, 0, 0 }).mono (0).drive (tube, 0.6f, 0.5f).set (rvMix, 0.08f).set (gMaster, 0.587f);
    Q ("Nervous Robot Waltz", tLogic, 0.2f, 0, tFmHard, 0.2f, 0, 0.25f, 700, d2t, d16t, { 0, 0, 7, 7, 4, 7, 12, 0 }).lfoHz (2, 7, stagger(), 0, freeRun).mod (srcLfo2, aFine, 0.12f, true).mod (srcLfo2, aPos, 0.4f).set (gMaster, 0.564f);
}

void glitches (Bank& b)
{
    auto X = [&] (const char* name, int ta, float pa, int oa, int tb, float pb, int ob, float lb, int div, Points shape, float release) -> Recipe&
    {
        return b.add (name, "Glitch & Rhythm", 0.5f).osc (A, ta, pa, 0.15f, oa).uni (A, 3, 0.15f).osc (B, tb, pb, lb, ob).voices (8).velo (0.3f).env (1, 0.002f, 1, 1, release).filter (low24, 4500, 0.2f, 0.1f, 0.2f)
            .lfo (1, div, std::move (shape), retrig, 0.01f).mod (srcLfo1, bLevel, 0.4f).depth (2, "Chop", 0.95f, srcLfo1, { { aLevel, 0.6f } }).macro (1, "Tone", { { fCutoff, -0.35f }, { fReso, 0.4f } }).macro (3, "Damage", { { dsMix, 0.65f }, { dsDrive, 0.3f } }).macro (4, "Smear", { { dlMix, 0.35f }, { rvMix, 0.3f } })
            .drive (crush, 0.45f, 0.15f).delay (d16, 0.45f, 0.12f).reverb (0.5f, 1.4f, 0.12f);
    };
    X ("Scratched Disc", tFour, 0.6f, 0, tNotch, 0.3f, 1, 0.1f, bar1, gateSkip(), 0.05f).lfo (2, d16, steps(), retrig, 0).mod (srcLfo2, aSemi, 0.29f).mod (srcLfo2, aPos, -0.4f).set (gMaster, 0.477f);
    X ("Buffer Underrun", tSineSaw, 0.9f, 0, tSteps, 0.6f, 0, 0.1f, d2, gateTriple(), 0.08f).lfo (2, d32, gate (0.5f)).lfo (3, bar1, steps(), retrig, 0).mod (srcLfo2, aLevel, -0.5f, false, srcLfo3).mod (srcLfo3, fCutoff, -0.2f).set (gMaster, 0.467f);
    X ("Corrupted Hymn", tOrgan, 0.7f, 0, tChoir, 0.4f, 0, 0.1f, bar1, stagger(), 0.4f).lfoHz (2, 6, stagger(), 0, freeRun).mod (srcLfo2, aPos, -0.6f).mod (srcLfo2, bSemi, 0.29f).reverb (0.9f, 3, 0.3f).set (gMaster, 0.533f);
    X ("Dial-Up Romance", tFmHard, 0.2f, 1, tFormant, 0.5f, 0, 0.1f, d4, stagger(), 0.1f).lfo (2, d16t, steps(), freeRun, 0).mod (srcLfo2, aPos, 0.6f).mod (srcLfo2, aSemi, 0.4f).noise (digital, 0.6f, 0.15f);
    X ("Moth in the Mainframe", tScatter, 0.5f, 1, tLogic, 0.5f, 0, 0.05f, d8t, doubleBite(), 0.12f).lfoHz (2, 14, stagger(), 0, freeRun).mod (srcLfo2, aPan, 0.8f, true).mod (srcLfo2, aPos, 0.5f).set (gMaster, 0.727f);
    X ("Helicopter Harmony", tSineSaw, 0.8f, 0, tFifths, 0.5f, 0, 0.1f, d16t, gate (0.5f), 0.3f).uni (A, 9, 0.3f).lfo (2, bars2, round(), freeRun).mod (srcLfo2, fCutoff, -0.35f).mod (srcLfo2, aPan, 0.4f, true).set (gMaster, 0.574f);
    X ("Tape Stop Romance", tSineSaw, 0.7f, 0, tVowels, 0.6f, 0, 0.1f, bar1, gate (0.92f), 0.2f).lfo (2, bar1, Points { { 0, 0, 0 }, { 0.6f, 0, 0.5f }, { 0.97f, 1, 0 }, { 1, 0, 0 } }).mod (srcLfo2, aOct, -0.25f).mod (srcLfo2, bOct, -0.25f).mod (srcLfo2, fCutoff, -0.3f);
    X ("Granulated Sugar", tVowels, 0.3f, 0, tFmGlass, 0.4f, 1, 0.05f, d32, fall(), 0.5f).lfo (2, d16t, stagger(), freeRun, 0).mod (srcLfo2, aPos, 0.7f).mod (srcLfo2, bPan, 0.7f, true).mod (srcLfo2, aFine, 0.1f, true).reverb (0.85f, 3, 0.35f).set (gMaster, 0.682f);
    X ("Pixel Avalanche", tSteps, 0.9f, 1, tPulse, 0.4f, 1, 0.1f, d16, gate (0.6f), 0.1f).lfo (2, d2, fall(), retrig, 0).mod (srcLfo2, aSemi, 0.5f).mod (srcLfo2, bSemi, 0.29f).set (dsMix, 0.5f).macro (3, "Damage", { { dsDrive, 0.45f }, { aWarp, 0.5f } }).warp (A, wQuantize, 0.2f).set (gMaster, 0.464f);
    X ("Faulty Neon Tube", tPulse, 0.8f, -1, tRing, 0.6f, 1, 0.05f, bar1, Points { { 0, 1, 0 }, { 0.05f, 0, 0 }, { 0.09f, 0.9f, 0 }, { 0.12f, 0, 0 }, { 0.3f, 0, 0 }, { 0.31f, 1, 0 }, { 0.62f, 0.9f, 0 }, { 0.64f, 0.1f, 0 }, { 0.68f, 1, 0 }, { 0.93f, 1, 0 }, { 0.96f, 0, 0 }, { 1, 1, 0 } }, 0.05f).noise (digital, 0.2f, 0.2f).set (gMaster, 0.594f);
    X ("Shuffled Deck", tStruck, 0.2f, 0, tComb, 0.6f, 0, 0.1f, d4t, doubleBite(), 0.1f).lfo (2, bar1, stagger(), retrig, 0).mod (srcLfo2, aSemi, 0.29f).mod (srcLfo2, fCutoff, -0.25f).mod (srcLfo2, bPan, 0.6f, true).set (gMaster, 0.719f);
    X ("Washing Machine Rave", tEngine, 0.6f, -1, tGrit, 0.4f, -1, 0.2f, d8, wobble(), 0.1f).lfoHz (2, 0.9f, triangle(), 0, freeRun).mod (srcLfo2, l1Rate, 0.2f).mod (srcLfo2, fCutoff, -0.3f).mod (srcLfo2, aPos, 0.4f).drive (hard, 0.5f, 0.35f).set (gMaster, 0.551f);
    X ("Stutter Step Angel", tChoir, 0.6f, 0, tSineSaw, 0.6f, 1, 0.1f, bar1, gateTriple(), 0.6f).lfo (2, d32, gate (0.5f)).env (3, 1.2f, 0.8f, 0, 0.2f).mod (srcLfo2, aLevel, -0.5f, false, srcEnv3).reverb (0.9f, 3.5f, 0.35f).set (gMaster, 0.489f);
    X ("Quarter Past Broken", tHull, 0.5f, 0, tBell, 0.4f, 1, 0.05f, d4dot, gateSkip(), 0.3f).phrase (3, d2t, { 0, 7, 3, 12, 5 }, true, true, freeRun).fxFilterAt (combUp, 400, 0.5f, 0.35f).set (gMaster, 0.561f);
    X ("Data Butterflies", tFmGlass, 0.3f, 1, tTilt, 0.4f, 0, 0.15f, d16, triangle(), 0.7f).lfo (2, d8dot, stagger(), freeRun).mod (srcLfo2, aPan, 0.7f, true).mod (srcLfo2, aOct, 0.125f).mod (srcLfo2, aPos, 0.3f).delay (d8t, 0.55f, 0.3f);
    X ("Hiccup Cathedral", tFormant, 0.3f, 0, tOrgan, 0.6f, -1, 0.05f, d2, Points { { 0, 1, -0.5f }, { 0.2f, 0, 0 }, { 0.5f, 0, 0 }, { 0.52f, 0.7f, -0.5f }, { 0.6f, 0, 0 }, { 0.62f, 0.9f, -0.5f }, { 0.8f, 0, 0 }, { 1, 0, 0 } }, 0.3f).reverb (1, 4.5f, 0.5f).set (gMaster, 0.905f);
}

void oddLeads (Bank& b)
{
    auto L = [&] (const char* name, int ta, float pa, int oa, int tb, float pb, int ob, float lb, float hz, float glide) -> Recipe&
    {
        return b.add (name, "Lead", 0.5f).osc (A, ta, pa, 0.65f, oa).uni (A, 2, 0.1f).osc (B, tb, pb, lb, ob).uni (B, 2, 0.14f).mono (glide).velo (0.3f).env (1, 0.004f, 1, 0.95f, 0.14f).filter (low24, hz, 0.15f, 0.15f, 0.4f).vibrato()
            .macro (1, "Open", { { fCutoff, 0.22f }, { aPos, 0.25f }, { eqHiGain, 0.2f } }).macro (3, "Grit", { { dsMix, 0.65f }, { dsDrive, 0.3f } }).macro (4, "Space", { { dlMix, 0.3f }, { rvMix, 0.28f } }).drive (tube, 0.45f, 0.15f).eq (180, 0, 2500, 0).delay (d8dot, 0.38f, 0.16f).reverb (0.55f, 1.9f, 0.14f);
    };
    L ("Snake Charmer 2099", tComb, 0.3f, 0, tSyncSine, 0.3f, 0, 0.3f, 1100, 0.09f).filter (band24, 1100, 0.5f, 0.3f, 0.6f).env (2, 0.04f, 0.15f, 0, 0.1f).mod (srcEnv2, aSemi, 0.042f).mod (srcEnv2, bSemi, 0.042f).macro (2, "Charm", { { bPos, 0.5f }, { bLevel, 0.35f }, { e2Attack, 0.2f } }).set (gMaster, 0.884f);
    L ("Violin on Fire", tString, 0.2f, 0, tSineSaw, 0.9f, 0, 0.35f, 5000, 0.07f).env (1, 0.05f, 1, 0.95f, 0.2f).lfoHz (3, 5.8f, round(), 0.5f).mod (srcLfo3, aFine, 0.12f, true).mod (srcLfo3, bFine, 0.12f, true).macro (2, "Fire", { { fDrive, 0.7f }, { fReso, 0.35f }, { aPos, -0.2f } }).drive (hard, 0.45f, 0.3f).set (gMaster, 0.735f);
    L ("Whistling Kettle", tPipe, 0.05f, 1, tSineSaw, 0, 2, 0.15f, 9000, 0.15f).noise (white, 0.7f, 0.12f).macro (2, "Steam", { { nLevel, 0.4f }, { aPos, 0.6f }, { bLevel, 0.25f } }).set (gMaster, 0.644f);
    L ("Guitar From the Future", tSineSaw, 0.7f, 0, tFifths, 0.6f, 0, 0.4f, 4000, 0.05f).drive (hard, 0.85f, 0.9f).fxFilterAt (low12, 4200, 0.1f).macro (3, "Feedback", { { bOct, 0.125f }, { ffReso, 0.5f }, { bPos, 0.4f } }).macro (2, "Dive", { { aOct, -0.125f }, { bOct, -0.125f } }).comp (-24, 5, 5, 0.6f);
    L ("Mosquito Ballad", tSyncSaw, 0.7f, 1, tComb, 0.8f, 1, 0.25f, 6000, 0.12f).filter (high12, 900, 0.3f, 0, 0.5f).lfoHz (1, 7.5f, stagger(), 0, freeRun).depth (2, "Buzz Off", 0.5f, srcLfo1, { { aPan, 0.7f }, { aFine, 0.12f }, { aPos, 0.3f } }, true).macro (1, "Closer", { { fCutoff, -0.25f }, { bLevel, 0.35f } }).set (gMaster, 0.615f);
    L ("Square Dance on Pluto", tPulse, 0, 0, tPulse, 0.3f, 1, 0.3f, 3000, 0.04f).phrase (3, d8t, { 0, 0, 12 }, false, true).macro (2, "Hoedown", { { bLevel, 0.4f }, { aPos, 0.6f } }).set (gMaster, 0.816f);
    L ("Crying Synthesizer", tFormant, 0.3f, 0, tSineSaw, 0.5f, 0, 0.35f, 2500, 0.18f).env (2, 0.25f, 0.7f, 0.3f, 0.3f).mod (srcEnv2, aPos, 0.5f).mod (srcEnv2, fCutoff, 0.15f).lfoHz (3, 5.2f, round(), 0.9f).mod (srcLfo3, aFine, 0.2f, true).macro (2, "Tears", { { e2Decay, 0.2f }, { fReso, 0.35f }, { aPos, 0.35f } }).set (gMaster, 0.899f);
    L ("Solar Flare Horn", tBrass, 0.3f, 0, tBrass, 0.6f, -1, 0.45f, 1100, 0.06f).uni (A, 5, 0.2f).env (2, 0.09f, 0.6f, 0.5f, 0.2f).mod (srcEnv2, aPos, 0.55f).mod (srcEnv2, fCutoff, 0.25f).macro (2, "Flare", { { e2Attack, 0.25f }, { aPos, 0.4f }, { bPos, 0.35f } }).set (gMaster, 0.740f);
    L ("Liquid Mercury", tPhaseBend, 0.3f, 0, tSineSaw, 0.1f, 0, 0.4f, 2200, 0.25f).filter (phase, 1200, 0.6f, 0.1f, 0.5f).lfo (1, d4, round(), freeRun).depth (2, "Mercury", 0.7f, srcLfo1, { { fCutoff, 0.35f }, { aPos, 0.4f } }).set (gMaster, 0.874f);
    L ("Angry Kazoo", tReed, 1, 0, tGrit, 0.2f, 0, 0.35f, 3200, 0.03f).noise (pink, 0.7f, 0.1f).filter (band12, 1500, 0.4f, 0.5f, 0.4f).macro (2, "Anger", { { bPos, 0.6f }, { bLevel, 0.35f }, { fDrive, 0.4f } }).set (gMaster, 0.854f);
    L ("Starlight Whistle", tSineSaw, 0, 1, tFmGlass, 0.1f, 1, 0.12f, 12000, 0.1f).chorus (0.3f, 0.5f, 0.3f).macro (2, "Starlight", { { bLevel, 0.35f }, { bPos, 0.35f }, { aPos, 0.1f } }).delay (d4dot, 0.5f, 0.3f).reverb (0.9f, 3.5f, 0.32f).set (gMaster, 0.761f);
    L ("Broken Radio Tenor", tVowels, 0.2f, 0, tTalker, 0.4f, 0, 0.3f, 2500, 0.1f).fxFilterAt (band12, 1400, 0.25f, 0.8f).noise (digital, 0.4f, 0.08f, false).macro (2, "Station", { { ffCutoff, 0.18f }, { nLevel, 0.3f }, { aPos, 0.6f } }).set (gMaster, 0.811f);
    L ("Stretchy Robot Arm", tFold, 0.5f, 0, tRubber, 0.6f, 0, 0.35f, 2600, 0.4f).still (srcLfo4).lfo (1, d8, wobble()).depth (2, "Flex", 0.7f, srcLfo1, { { aPos, -0.4f }, { bPos, -0.5f }, { fCutoff, 0.25f } }).macro (3, "Servo", { { gGlide, 0.25f }, { bLevel, 0.35f }, { dsMix, 0.5f } }).set (gMaster, 0.577f);
    L ("Rave Siren Deluxe", tSiren, 0.2f, 0, tSineSaw, 1, 0, 0.45f, 4500, 0.05f).lfo (1, d4, triangle()).depth (2, "Siren", 0.5f, srcLfo1, { { aSemi, 0.29f }, { bSemi, 0.29f }, { aPos, 0.3f } }).drive (hard, 0.5f, 0.4f);
    L ("Ocarina Forest", tPipe, 0.25f, 0, tHull, 0.05f, 0, 0.3f, 2800, 0.05f).env (3, 0.001f, 0.06f, 0, 0.05f).noise (white, 0.5f, 0.05f).mod (srcEnv3, nLevel, 0.5f).mod (srcEnv3, aSemi, -0.083f).macro (2, "Breath", { { nLevel, 0.35f }, { aPos, 0.5f }, { e3Decay, 0.2f } }).delay (d4dot, 0.45f, 0.25f, 0.4f).set (gMaster, 0.648f);
    L ("Plasma Cutter", tFmHard, 0.6f, 0, tSyncSaw, 0.8f, 0, 0.4f, 9000, 0.02f).warp (A, wFm, 0.2f).lfo (1, d16, fall()).depth (2, "Cut", 0.6f, srcLfo1, { { aWarp, 0.4f }, { fCutoff, -0.25f }, { bPos, -0.4f } }).drive (fold, 0.35f, 0.4f).set (gMaster, 0.555f);
    L ("Talkbox Cowboy", tSineSaw, 0.9f, 0, tPulse, 0.3f, 0, 0.35f, 700, 0.06f).filter (vowel, 600, 0.75f, 0.4f, 0.1f).env (2, 0.12f, 0.4f, 0.4f, 0.2f).mod (srcEnv2, fCutoff, 0.35f).macro (1, "Mouth", { { fCutoff, 0.35f } }).macro (2, "Drawl", { { e2Attack, 0.3f }, { gGlide, 0.35f }, { fReso, 0.2f } }).set (gMaster, 0.899f);
    L ("Opera Laser", tSyncSine, 0.4f, 0, tVowels, 0.3f, 0, 0.45f, 6000, 0.12f).env (2, 0.001f, 0.25f, 0, 0.1f).mod (srcEnv2, aPos, 0.6f).mod (srcEnv2, aOct, 0.125f).macro (2, "Diva", { { bLevel, 0.4f }, { bPos, 0.4f }, { aLevel, -0.35f } }).reverb (0.85f, 2.8f, 0.28f).set (gMaster, 0.644f);
    L ("Pocket Trumpet Kid", tBrass, 0.7f, 1, tReed, 0.2f, 0, 0.25f, 2600, 0.02f).filter (band12, 1300, 0.45f, 0.2f, 0.4f).lfo (1, d4t, wobble()).depth (2, "Plunger", 0.6f, srcLfo1, { { fCutoff, 0.22f }, { aPos, -0.4f } }).set (gMaster, 0.779f);
}

void moreEffects (Bank& b)
{
    const char* c = "Riser & FX";
    auto R = [&] (const char* name, int ta, float pa, int oa, float la, float hz, int div, Points shape, int mode) -> Recipe&
    {
        return b.add (name, c, 0.5f).osc (A, ta, pa, la, oa).uni (A, 4, 0.2f).voices (4).velo (0.3f).env (1, 0.02f, 1, 1, 0.6f).filter (low24, hz, 0.2f, 0.1f).lfo (1, div, std::move (shape), mode)
            .macro (1, "Tone", { { fCutoff, 0.25f }, { aPos, 0.35f } }).macro (3, "Grit", { { dsMix, 0.65f }, { dsDrive, 0.3f } }).macro (4, "Space", { { rvMix, 0.35f }, { dlMix, 0.25f } }).drive (soft, 0.45f, 0.1f).delay (d8dot, 0.45f, 0.12f).reverb (0.8f, 3, 0.25f);
    };
    R ("Teleporter Warm Up", tSyncSine, 0, 0, 0.6f, 800, bars2, rise(), oneShot).lfoHz (2, 3, triangle()).mod (srcLfo1, l2Rate, 0.35f).mod (srcLfo2, aPos, 0.5f).mod (srcLfo1, fCutoff, 0.4f).macro (2, "Destination", { { aSemi, 0.29f }, { aWarp, 0.5f } }).warp (A, wBendUp, 0.1f).set (gMaster, 0.536f);
    R ("UFO Parking", tSineSaw, 0.1f, 1, 0.65f, 3000, bars4, fall(), oneShot).lfoHz (2, 6, round()).mod (srcLfo1, aSemi, 0.5f).mod (srcLfo1, l2Rate, 0.2f).depth (2, "Saucer", 0.6f, srcLfo2, { { aFine, 0.7f }, { aPan, 0.4f }, { fCutoff, 0.1f } }, true).set (gMaster, 0.477f);
    R ("Time Machine Hiccup", tScatter, 0.3f, 0, 0.55f, 1500, bar1, stagger(), freeRun).lfo (2, d16, steps(), freeRun, 0).mod (srcLfo1, aOct, 0.25f).mod (srcLfo2, fCutoff, 0.25f).depth (2, "Paradox", 0.7f, srcLfo2, { { aPos, 0.7f }, { aSemi, 0.4f }, { aPan, 0.6f } }).set (gMaster, 0.735f);
    R ("Everything Is Fine Alarm", tSiren, 0.3f, 0, 0.6f, 3500, d2, gate (0.5f), freeRun).mod (srcLfo1, aSemi, 0.17f).macro (2, "Fine", { { aPos, 0.5f }, { aDetune, 0.4f }, { fReso, 0.3f } }).set (gMaster, 0.451f);
    R ("Black Hole Vacuum", tReese, 0.8f, -1, 0.6f, 9000, bars4, climb(), oneShot).noise (pink, 0.7f, 0.5f).mod (srcLfo1, fCutoff, -0.6f).mod (srcLfo1, aSemi, -0.5f).mod (srcLfo1, aDetune, 0.6f).macro (2, "Mass", { { fReso, 0.45f }, { nLevel, -0.35f } }).set (gMaster, 0.536f);
    R ("Shepherd of Static", tOctaves, 0.6f, -1, 0.5f, 2500, bar1, climb(), freeRun).osc (B, tOctaves, 0.6f, 0.5f, 0).lfo (2, bar1, triangle(), freeRun).mod (srcLfo1, aSemi, 0.5f).mod (srcLfo2, aLevel, 0.3f).mod (srcLfo1, bSemi, 0.5f).set (aLevel, 0.2f).macro (2, "Panic", { { aPos, 0.4f }, { bPos, 0.4f }, { nLevel, 0.35f } }).noise (white, 0.7f, 0.05f).set (gMaster, 0.512f);
    R ("Dragon Clears Throat", tGrit, 0.3f, -2, 0.7f, 600, d2, stagger(), freeRun).osc (B, tThroat, 0.3f, 0.5f, -1).noise (brown, 0.9f, 0.3f).depth (2, "Smoke", 0.8f, srcLfo1, { { fCutoff, 0.4f }, { aPos, 0.5f }, { bPos, 0.5f } }).set (l1Smooth, 0.2f).set (gMaster, 0.527f);
    R ("Pirate Radio Sweep", tTalker, 0.2f, 0, 0.45f, 900, bars2, triangle(), freeRun).noise (digital, 0.5f, 0.4f).filter (band24, 500, 0.6f, 0.3f).mod (srcLfo1, fCutoff, 0.4f).lfoHz (2, 5, stagger(), 0, freeRun).depth (2, "Interference", 0.7f, srcLfo2, { { aPos, 0.7f }, { nLevel, -0.4f }, { aFine, 0.4f } }).set (gMaster, 0.655f);
    R ("Sub Drop Elevator", tSineSaw, 0.05f, 0, 0.9f, 3000, bars2, fall(), oneShot).uni (A, 1, 0).mono (0).mod (srcLfo1, aSemi, 0.5f).mod (srcLfo1, aOct, 0.125f).set (rvMix, 0.05f).macro (2, "Cable", { { aPos, 0.4f }, { aFine, -0.3f } }).set (gMaster, 0.633f);
    R ("Bubble Wrap Storm", tSineSaw, 0, 1, 0.6f, 8000, d32, fall(), freeRun).uni (A, 1, 0).lfoHz (2, 11, stagger(), 0, freeRun).mod (srcLfo2, aSemi, 0.5f).mod (srcLfo2, aPan, 0.8f, true).depth (2, "Pop", 0.9f, srcLfo1, { { aLevel, -0.6f }, { aOct, -0.125f } }).set (gMaster, 0.568f);
}
}
