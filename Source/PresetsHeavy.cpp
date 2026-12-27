#include "PresetRecipes.h"
// Basses that are heard, not only felt: a clean sub underneath, and a loud, moving, distorted middle on top of it.
namespace tw::recipes
{
void heavyBasses (Bank& b)
{
    const char* c = "Heavy Bass";
    auto H = [&] (const char* name, float trim, int ta, float pa, int ua, float da, int tb, float pb, int octB, float lb, float hz, int driveMode, float amount) -> Recipe&
    {
        return bassLine (b.add (name, c, trim), 0.04f, 0.7f).osc (A, ta, pa, 0.85f).uni (A, ua, da, 0.8f, 0.9f).osc (B, tb, pb, lb, octB).uni (B, 3, 0.22f, 0.8f, 1)
            .filter (low24, hz, 0.18f, 0.35f, 0.15f).macro (1, "Open", { { fCutoff, 0.28f }, { eqHiGain, 0.1f } }).macro (3, "Dirt", { { dsDrive, 0.35f }, { fDrive, 0.45f } }).macro (4, "Wide", { { spMix, 0.5f }, { aDetune, 0.3f } })
            .drive (driveMode, amount, 0.85f).spread (4, 0.25f, 0.3f, 0.08f).eq (95, 2, 4500, 1).comp (-20, 3, 4, 0.5f, true);
    };
    // ---- wide saw basses for drops ----
    H ("Drop Foundation", 0.491f, tSineSaw, 1, 9, 0.32f, tSineSaw, 1, 1, 0.6f, 2600, soft, 0.5f).comp (-30, 6, 9, 0.85f, true).move (d4, duck(), "Pump", 0.6f, { { aLevel, -0.6f }, { bLevel, -0.5f } }).order (squashThenDrive());
    H ("Collapsing Star", 0.486f, tSineSaw, 1, 12, 0.45f, tFifths, 0.8f, 1, 0.7f, 300, hard, 0.45f).move (d2, fall(), "Collapse", 0.85f, { { fCutoff, 0.5f }, { aDetune, 0.3f } });
    H ("Bulldozer Lullaby", 0.5f, tFour, 0.66f, 7, 0.28f, tSineSaw, 1, -1, 0.7f, 1400, tube, 0.75f).move (d4t, wobble(), "Dig", 0.75f, { { fCutoff, 0.4f } });
    H ("Neon Landslide", 0.530f, tPulse, 0.3f, 7, 0.3f, tSyncSaw, 0.2f, 1, 0.75f, 5000, hard, 0.45f).env (2, 0.001f, 0.45f, 0.1f, 0.1f).mod (srcEnv2, bPos, 0.6f).macro (2, "Rip", { { bPos, 0.5f }, { e2Decay, 0.2f } }).phaser (0.5f, 0.6f, 1400, 0.5f, 0.45f);
    H ("Weight of Water", 0.521f, tReese, 0.5f, 9, 0.38f, tSineSaw, 0.9f, 0, 0.6f, 1100, soft, 0.6f).move (bar1, round(), "Tide", 0.8f, { { fCutoff, 0.35f }, { aPos, 0.5f } }, freeRun).phaser (0.15f, 0.5f, 600, 0.5f, 0.35f);
    H ("Brass Demolition", 0.536f, tBrass, 0.9f, 7, 0.25f, tSineSaw, 1, 1, 0.5f, 700, tube, 0.6f).env (1, 0.01f, 0.5f, 0.55f, 0.1f).env (2, 0.03f, 0.35f, 0.25f, 0.1f).mod (srcEnv2, fCutoff, 0.45f).macro (2, "Blow", { { aPos, -0.5f }, { e2Attack, 0.25f }, { fReso, 0.3f } });
    // ---- growls ----
    H ("Mud Dragon", 0.386f, tGrit, 0.2f, 3, 0.15f, tThroat, 0.3f, 0, 0.6f, 420, tube, 0.6f).move (d4, talk(), "Growl", 0.85f, { { aPos, 0.7f }, { fCutoff, 0.35f } }).fxFilterAt (peak, 650, 0.55f);
    H ("Diesel Opera", 0.512f, tVowels, 0.1f, 4, 0.14f, tEngine, 0.5f, 0, 0.6f, 900, tube, 0.7f).filter (vowel, 600, 0.65f, 0.5f, 0, 0.75f).move (d2, talk(), "Sing", 0.9f, { { fCutoff, 0.5f }, { aPos, 0.8f } });
    H ("Kraken Yawn", 0.512f, tThroat, 0.2f, 5, 0.2f, tSiren, 0.3f, 0, 0.5f, 500, fold, 0.35f).move (bar1, wobble(), "Yawn", 0.9f, { { fCutoff, 0.5f }, { bPos, 0.6f }, { aPos, 0.6f } }).macro (1, "Open", { { fCutoff, 0.4f }, { fReso, 0.45f }, { eqHiGain, 0.25f } });
    H ("Chainsaw Ballet", 0.489f, tSiren, 0.5f, 3, 0.12f, tFmHard, 0.6f, 0, 0.5f, 3500, hard, 0.5f).move (d8t, doubleBite(), "Dance", 0.8f, { { aPos, 0.5f }, { fCutoff, -0.35f } });
    H ("Hungry Circuit", 0.587f, tTalker, 0.1f, 3, 0.12f, tLogic, 0.5f, 0, 0.45f, 800, crush, 0.4f).move (d4dot, stagger(), "Chew", 0.85f, { { aPos, 0.9f }, { fCutoff, 0.25f }, { bPos, 0.4f } });
    H ("Molten Zipper", 0.480f, tSyncSaw, 0.1f, 5, 0.16f, tGrit, 0.6f, 0, 0.5f, 5000, sineShape, 0.3f).move (d8, climb(), "Zip", 0.85f, { { aPos, 0.75f } }).warp (A, wBendUp, 0.3f).filter (high12, 350, 0.45f);
    H ("Tempered Gorilla", 0.542f, tFmGlass, 0.6f, 3, 0.1f, tRubber, 0.5f, 0, 0.7f, 900, fold, 0.5f).move (d4, doubleBite(), "Punch", 0.8f, { { aPos, -0.5f }, { bPos, 0.5f }, { fCutoff, 0.2f } });
    H ("Swamp Radio", 0.5f, tRubber, 0.3f, 4, 0.18f, tNotch, 0.4f, 1, 0.5f, 800, tube, 0.8f).filter (band24, 700, 0.35f, 0.6f, 0, 0.8f).move (d4t, talk(), "Tune", 0.85f, { { fCutoff, 0.45f }, { aPos, 0.5f } });
    H ("Iron Lung", 0.472f, tEngine, 0.3f, 6, 0.25f, tFormant, 0.2f, 0, 0.7f, 1800, hard, 0.6f).move (d2, round(), "Breathe", 0.9f, { { bPos, 0.8f }, { fCutoff, 0.25f }, { aPos, 0.5f } });
    H ("Barking Hydrant", 0.480f, tThroat, 0.7f, 2, 0.1f, tVowels, 0.6f, 0, 0.7f, 600, hard, 0.7f).env (1, 0.001f, 0.28f, 0.0f, 0.06f).env (2, 0.012f, 0.14f, 0, 0.05f).mod (srcEnv2, fCutoff, 0.5f).mod (srcEnv2, bPos, -0.5f).macro (2, "Bark", { { e1Decay, 0.2f }, { e2Decay, 0.22f }, { fReso, 0.35f } });
    H ("Thunder Accordion", 0.542f, tComb, 0.4f, 7, 0.3f, tReed, 0.8f, 0, 0.6f, 3000, soft, 0.35f).filter (combDown, 180, 0.6f, 0.4f, 0.5f, 0.6f).move (d4, triangle(), "Squeeze", 0.85f, { { fCutoff, 0.35f }, { aPos, 0.6f } });
    // ---- FM and metal ----
    H ("Titanium Throat", 0.477f, tSineSaw, 0.15f, 3, 0.1f, tThroat, 0.5f, 0, 0.6f, 4500, hard, 0.4f).warp (A, wFm, 0.35f).move (d4, wobble(), "Swallow", 0.85f, { { aWarp, 0.45f }, { bPos, 0.4f } });
    H ("Scrapyard Sermon", 0.706f, tSheet, 0.4f, 3, 0.14f, tGrit, 0.5f, 0, 0.6f, 1100, fold, 0.3f).warp (B, wAm, 0.5f).move (d2, stagger(), "Preach", 0.85f, { { aPos, 0.6f }, { fCutoff, 0.3f }, { bWarp, 0.4f } }).fxFilterAt (band12, 1300, 0.35f, 0.6f);
    H ("Laser Plough", 0.489f, tSineSaw, 0, 2, 0.08f, tFmHard, 0.2f, 1, 0.5f, 1100, sineShape, 0.5f).warp (A, wFm, 0.6f).env (2, 0.001f, 0.3f, 0, 0.1f).mod (srcEnv2, aWarp, 0.4f).mod (srcEnv2, bPos, 0.6f).macro (2, "Beam", { { aWarp, -0.5f }, { bPos, 0.5f } });
    H ("Alloy Serpent", 0.5f, tHull, 0.6f, 4, 0.16f, tStretch, 0.5f, 0, 0.5f, 2000, hard, 0.5f).filter (phase, 700, 0.7f, 0.4f, 0, 0.7f).move (d2, triangle(), "Slither", 0.9f, { { fCutoff, 0.55f }, { aPos, 0.4f } }, freeRun);
    H ("Rusty Theremin", 0.5f, tFold, 0.4f, 2, 0.1f, tSineSaw, 0.6f, 0, 0.6f, 2400, fold, 0.55f).mono (0.25f).vibrato (5.6f, 0.2f).lfo (1, d4, round()).depth (2, "Moan", 0.7f, srcLfo1, { { aPos, 0.5f }, { fCutoff, 0.2f }, { aFine, 0.08f } });
    // ---- 808s and booms: one tuned hit, no separate sub ----
    auto K = [&] (const char* name, float trim, float decay, float knockTime, float knock, int mode, float amount, float hz) -> Recipe&
    {
        return b.add (name, "808", trim).osc (A, tSineSaw, 0.03f, 1).tight (A).mono (0.06f, false).velo (0.2f).env (1, 0.001f, decay, 0, 0.12f).env (2, 0.001f, knockTime, 0, 0.05f, 0, 0.9f).mod (srcEnv2, aSemi, knock)
            .filter (low24, hz, 0.05f, 0.2f).macro (1, "Length", { { e1Decay, 0.25f }, { e1Release, 0.2f } }).macro (2, "Knock", { { e2Decay, 0.25f }, { aPos, 0.12f } }).macro (3, "Dirt", { { dsDrive, 0.4f }, { fDrive, 0.5f } }).macro (4, "Growl", { { aPos, 0.45f }, { fCutoff, 0.2f } })
            .drive (mode, amount, 0.9f).eq (80, 2, 3500, 4).comp (-22, 5, 6, 0.7f);
    };
    K ("Asphalt 808", 0.674f, 1.6f, 0.06f, 0.5f, tube, 0.75f, 3500);
    K ("Blown Speaker 808", 0.640f, 1.2f, 0.05f, 0.5f, hard, 0.85f, 7000).noise (brown, 0.7f, 0.12f);
    K ("Elephant Step", 0.774f, 0.7f, 0.12f, 0.5f, fold, 0.6f, 2500).osc (B, tHull, 0.6f, 0.5f).mod (srcEnv2, bPos, 0.4f);
    K ("Long Shadow 808", 0.644f, 4, 0.04f, 0.3f, soft, 0.8f, 1600).lfo (1, d4, round()).mod (srcLfo1, aPos, 0.12f);
    K ("Gliding Anvil", 0.690f, 2.2f, 0.09f, 0.5f, sineShape, 0.6f, 4500).mono (0.22f).osc (B, tFmSoft, 0.5f, 0.35f);
    K ("Crushed Velvet 808", 0.947f, 1.4f, 0.07f, 0.4f, crush, 0.6f, 5000).spread (5, 0.4f, 0.4f, 0.12f).macro (4, "Wide", { { spMix, 0.5f }, { aPos, 0.3f } });
    // ---- reeses with teeth ----
    H ("Midnight Freight", 0.5f, tSineSaw, 1, 2, 0.35f, tSineSaw, 1, 0, 0.85f, 1500, tube, 0.6f).set (aFine, -14).set (bFine, 15).set (sLevel, 0.8f).move (d2, round(), "Rails", 0.6f, { { fCutoff, 0.42f }, { bFine, 0.1f } }, freeRun);
    H ("Razor Undertow", 0.512f, tReese, 0.8f, 7, 0.42f, tPulse, 0.4f, 0, 0.7f, 3200, fold, 0.3f).filter (notch, 800, 0.6f, 0.5f).move (d2, wobble(), "Slice", 0.9f, { { fCutoff, 0.5f }, { bPos, 0.4f } });
    H ("Tectonic Hum", 0.521f, tHull, 0.3f, 5, 0.3f, tReese, 0.5f, -1, 0.8f, 700, fold, 0.45f).lfoHz (1, 0.3f, round(), 0, freeRun).depth (2, "Shift", 0.8f, srcLfo1, { { aPos, 0.6f }, { fCutoff, 0.35f } });
    H ("Vulture Circle", 0.577f, tNotch, 0.2f, 6, 0.36f, tSineSaw, 1, 0, 0.6f, 4000, hard, 0.4f).phaser (0.4f, 0.8f, 900, 0.8f, 0.7f).macro (2, "Circle", { { phRate, 0.3f }, { phFreq, 0.25f }, { aPos, 0.6f } });
    // ---- stabs, hits and oddities ----
    H ("Door of Doom", 0.483f, tSineSaw, 1, 14, 0.5f, tSheet, 0.3f, 0, 0.6f, 500, hard, 0.7f).env (1, 0.001f, 0.45f, 0, 0.25f).env (2, 0.001f, 0.25f, 0, 0.2f).mod (srcEnv2, fCutoff, 0.6f).mod (srcEnv2, aSemi, 0.21f).macro (2, "Slam", { { e1Decay, 0.25f }, { e2Decay, 0.2f }, { rvMix, 0.35f } }).reverb (0.8f, 1.8f, 0.14f);
    H ("Alarm Mammoth", 0.690f, tSiren, 0.3f, 5, 0.2f, tBrass, 0.9f, 0, 0.7f, 500, tube, 0.7f).mono (0.12f).lfo (2, d8, triangle()).mod (srcLfo2, aSemi, 0.06f).move (d2, rise(), "Alarm", 0.8f, { { fCutoff, 0.4f }, { aPos, 0.5f } }).fxFilterAt (vowel, 900, 0.6f, 0.6f);
    H ("Robot Digestion", 0.608f, tSteps, 0.6f, 2, 0.1f, tTalker, 0.4f, 0, 0.7f, 1700, crush, 0.55f).phrase (2, d2, { 0, 0, 12, 0, 7, 0, 0, 10 }, false, true).move (d4, steps(), "Gurgle", 0.85f, { { bPos, 0.6f }, { fCutoff, 0.35f } }, retrig, 0);
    H ("Stuttering Colossus", 0.5f, tSineSaw, 1, 9, 0.36f, tGrit, 0.4f, 0, 0.6f, 2600, hard, 0.55f).set (aLevel, 0.15f).set (bLevel, 0.1f).move (d2, gateTriple(), "Stutter", 0.95f, { { aLevel, 0.75f }, { bLevel, 0.6f }, { fCutoff, 0.15f } });
    H ("Sticky Planet", 0.483f, tScatter, 0.3f, 4, 0.2f, tComb, 0.6f, 0, 0.6f, 3500, fold, 0.4f).lfo (2, d32, stagger(), freeRun).mod (srcLfo2, fCutoff, 0.2f, true).move (bar1, triangle(), "Rip", 0.9f, { { aPos, 0.8f }, { bPos, 0.5f } }, freeRun);
    H ("Purring Reactor", 0.472f, tRing, 0.4f, 3, 0.15f, tSineSaw, 0.5f, 0, 0.6f, 350, soft, 0.6f).lfoHz (1, 22, triangle()).depth (2, "Purr", 0.7f, srcLfo1, { { fCutoff, 0.35f }, { aLevel, -0.5f }, { l1Rate, 0.1f } }).eq (110, 3, 2500, -5);
    H ("Bent Skyscraper", 0.5f, tPhaseBend, 0.7f, 6, 0.24f, tFour, 1, 0, 0.6f, 700, tube, 0.6f).warp (A, wSqueeze, 0.3f).warp (B, wMirror, 0.4f).move (d4dot, wobble(), "Lean", 0.9f, { { aWarp, 0.6f }, { bWarp, 0.5f }, { fCutoff, 0.2f } }).fxFilterAt (notch, 900, 0.5f);
    H ("Sinking Cathedral", 0.598f, tOrgan, 0.8f, 6, 0.26f, tSineSaw, 1, -1, 0.7f, 1000, tube, 0.55f).env (1, 0.03f, 1, 0.9f, 0.4f).move (bar1, fall(), "Sink", 0.8f, { { fCutoff, 0.35f }, { aPos, 0.2f } }).chorus (0.3f, 0.5f, 0.3f).reverb (0.9f, 2.5f, 0.12f).macro (4, "Nave", { { rvMix, 0.35f }, { chMix, 0.4f } });
}
}
