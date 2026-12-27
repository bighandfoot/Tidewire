#include "PresetRecipes.h"
// UK garage and bass-house basses. Most hold one buzzy, tuneful note per key; four play a low-high jump by themselves.
namespace tw::recipes
{
void lowHighBasses (Bank& b)
{
    // Silence per step: 0 plays the whole step, 1 leaves a hole (for the kick), in between shortens or softens it. Goes to the levels, downwards.
    auto holes = [] (std::initializer_list<float> steps, float tail = 0.8f)
    {
        Points p; const float w = 1.0f / (float) steps.size(); float x = 0;
        for (float s : steps) { p.push_back ({ x, s, 0 }); p.push_back ({ x + w * 0.62f, s, 0 }); p.push_back ({ x + w * 0.9f, std::max (s, tail), 0 }); x += w; p.push_back ({ std::min (x - 0.002f, 1.0f), std::max (s, tail), 0 }); }
        p.back().x = 1; return p;
    };
    // LFO 3 holds the notes, LFO 2 the holes, LFO 1 opens the filter on every step. The sub leaves on high notes, so low stays low and high stays clean.
    auto L = [&] (const char* name, int ta, float pa, int tb, float pb, int octB, float lb, float hz, int length, int step, std::initializer_list<int> notes, std::initializer_list<float> rests) -> Recipe&
    {
        return bassLine (b.add (name, "Bass", 0.5f), 0, 0.8f).osc (A, ta, pa, 0.75f).tight (A).osc (B, tb, pb, lb, octB).filter (low24, hz, 0.2f, 0.3f, 0.2f).phrase (3, length, notes)
            .lfo (2, length, holes (rests), retrig, 0.03f).mod (srcLfo2, aLevel, -0.75f).mod (srcLfo2, bLevel, -0.75f).mod (srcLfo2, sLevel, -0.8f).mod (srcLfo3, sLevel, -0.85f)
            .lfo (1, step, fall(), retrig, 0.02f).mod (srcLfo1, fCutoff, 0.25f).macro (1, "Open", { { fCutoff, 0.3f }, { eqHiGain, 0.12f } }).depth (2, "Hop", 0.6f, srcLfo3, { { fCutoff, 0.35f }, { aPos, 0.35f } })
            .macro (3, "Dirt", { { dsDrive, 0.35f }, { fDrive, 0.45f } }).macro (4, "Room", { { rvMix, 0.28f }, { spMix, 0.4f } }).drive (soft, 0.45f, 0.7f).spread (3, 0.2f, 0.25f, 0.06f).eq (80, 2, 5000, 1).comp (-20, 3, 4, 0.5f, true).reverb (0.35f, 0.8f, 0.04f).order (squashThenDrive());
    };
    // Front-row basses: solid low end, a buzzy middle that carries the tune, one steady note per key, and a small bright layer up high (the Touch macro).
    auto G = [&] (const char* name, int ta, float pa, float hz, int driveMode, float amount, int tb, float pb, int octB, float touch) -> Recipe&
    {
        return bassLine (b.add (name, "Garage Bass", 0.5f), 0.025f, 0.26f).osc (A, ta, pa, 0.9f).tight (A).osc (B, tb, pb, touch, octB).uni (B, 3, 0.16f, 0.8f, 0.9f).dry (B)
            .env (1, 0.004f, 0.5f, 0.88f, 0.08f).env (2, 0.001f, 0.16f, 0, 0.08f).filter (low24, hz * 2.4f, 0.18f, 0.35f, 0.6f).mod (srcEnv2, fCutoff, 0.14f).mod (srcVelocity, fCutoff, 0.08f)
            .macro (1, "Open", { { fCutoff, 0.3f }, { eqHiGain, 0.1f } }).macro (2, "Buzz", { { dsDrive, 0.4f }, { fDrive, 0.5f }, { fReso, 0.2f } }).macro (3, "Bounce", { { e1Sustain, -0.75f }, { e1Decay, -0.12f } }).macro (4, "Touch", { { bLevel, 0.45f }, { rvMix, 0.15f } })
            .drive (driveMode, amount, 0.85f).spread (3, 0.15f, 0.2f, 0.05f).eq (90, 0, 850, 8).comp (-18, 3, 3, 0.6f, true).reverb (0.3f, 0.6f, 0.025f).order (squashThenDrive());
    };
    // The first fourteen keep their places in the list, because projects remember positions.
    L ("Basement to Penthouse", tSineSaw, 0.75f, tPulse, 0.2f, 0, 0.4f, 380, d4, d8, { 0, 12 }, { 0, 0 }).set (gMaster, 0.530f);
    G ("Front Row Buzz", tSineSaw, 1, 1500, hard, 0.45f, tSineSaw, 0.85f, 2, 0.14f).eq (80, -2, 700, 11).set (gMaster, 0.435f);
    G ("Hornet in the Intro", tSyncSaw, 0.32f, 2200, tube, 0.55f, tPulse, 0.4f, 2, 0.11f).mod (srcEnv2, aPos, 0.12f).set (gMaster, 0.464f);
    G ("Razor Hum", tPulse, 0.6f, 2600, tube, 0.6f, tSineSaw, 0.5f, 2, 0.15f).sub (subSine, 0, 0.32f).set (gMaster, 0.530f);
    L ("Pogo Stick Riot", tGrit, 0.15f, tSineSaw, 0.9f, 0, 0.5f, 350, d2, d16, { 0, 0, 12, 0, 0, 12, 0, 12 }, { 0, 0.4f, 0, 0, 0.4f, 0, 0.4f, 0 }).drive (hard, 0.6f, 0.85f);
    G ("Power Line Serenade", tLogic, 0.3f, 1300, soft, 0.6f, tFmGlass, 0.35f, 2, 0.13f).chorus (0.5f, 0.25f, 0.12f).set (gMaster, 0.475f);
    G ("Bumblebee Bassline", tReed, 0.8f, 1700, hard, 0.35f, tOrgan, 0.6f, 2, 0.16f).env (1, 0.004f, 0.4f, 0.8f, 0.07f).lfoHz (1, 5.2f, round(), 0.5f).mod (srcLfo1, aFine, 0.05f, true).eq (80, -2, 700, 11).set (gMaster, 0.467f);
    G ("Fat Neon Tube", tSineSaw, 0.95f, 1100, tube, 0.85f, tPulse, 0.2f, 1, 0.2f).uni (A, 5, 0.2f, 0.7f, 0.35f).filter (ladder, 3000, 0.3f, 0.6f, 0.5f).set (gMaster, 0.444f);
    G ("Nightbus Upstairs", tReese, 0.35f, 1200, hard, 0.4f, tChoir, 0.4f, 2, 0.17f).uni (A, 3, 0.14f, 0.7f, 0.5f).phaser (0.12f, 0.25f, 900, 0.3f, 0.15f).reverb (0.45f, 1.1f, 0.06f).set (gMaster, 0.536f);
    L ("Velvet Yo-Yo", tSineSaw, 0.12f, tFmSoft, 0.15f, 1, 0.25f, 500, d2, d8, { 0, 12, 0, 7 }, { 0, 0, 0, 0 }).macro (1, "Open", { { fCutoff, 0.35f }, { aPos, 0.45f }, { bPos, 0.3f } }).depth (2, "Hop", 0.5f, srcLfo3, { { bPos, 0.5f }, { bLevel, 0.4f }, { fCutoff, 0.2f } }).drive (soft, 0.3f, 0.3f).reverb (0.5f, 1.4f, 0.12f).set (gMaster, 0.551f);
    L ("Stadium Stairs", tSineSaw, 1, tSineSaw, 0.95f, 1, 0.55f, 700, d4, d8, { 0, 12 }, { 0.1f, 0 }).uni (A, 9, 0.32f, 0.8f, 0.8f).uni (B, 7, 0.36f).drive (hard, 0.55f, 0.75f).macro (4, "Wide", { { spMix, 0.5f }, { aDetune, 0.3f }, { rvMix, 0.15f } });
    G ("Kazoo of Doom", tFormant, 0.42f, 3200, tube, 0.7f, tReed, 0.7f, 2, 0.12f).filter (low12, 6000, 0.1f, 0.4f, 0.5f).mod (srcEnv2, aPos, -0.2f).set (gMaster, 0.478f);
    G ("Corner Shop Organ", tOrgan, 0.75f, 2400, fold, 0.22f, tOrgan, 0.3f, 2, 0.24f).filter (low12, 6000, 0.1f, 0.25f, 0.6f).env (2, 0.001f, 0.06f, 0, 0.05f).mod (srcEnv2, bLevel, 0.35f).warp (A, wBendUp, 0.25f).chorus (2.2f, 0.3f, 0.3f).eq (90, 3, 650, 9).sub (subSine, 0, 0.5f).set (gMaster, 0.625f);
    G ("Low Wire High Wire", tFmSoft, 1, 4000, hard, 0.7f, tStruck, 0.2f, 2, 0.2f).mod (srcEnv2, aPos, 0.1f).eq (80, -1, 700, 13).set (gMaster, 0.436f);
    // ---- added later ----
    G ("Two Step Stinger", tFour, 0.68f, 1700, hard, 0.55f, tFmGlass, 0.2f, 2, 0.08f).env (1, 0.003f, 0.3f, 0.6f, 0.05f).env (2, 0.001f, 0.1f, 0, 0.05f).mod (srcEnv2, fCutoff, 0.3f).mod (srcEnv2, bLevel, 0.3f).eq (80, -2, 650, 10).sub (subSine, 0, 0.18f).set (gMaster, 0.456f);
    G ("Sawtooth Smile", tSineSaw, 0.9f, 4200, soft, 0.4f, tFour, 1, 1, 0.3f).uni (A, 2, 0.12f, 1, 0.3f).filter (low12, 7000, 0.1f, 0.2f, 0.5f);
    G ("Warm Static", tBrass, 0.85f, 900, tube, 0.95f, tPipe, 0.6f, 2, 0.16f).filter (ladder, 2600, 0.15f, 0.8f, 0.6f).noise (white, 0.7f, 0.05f, false).env (1, 0.008f, 0.5f, 0.9f, 0.12f).eq (80, -4, 600, 13).sub (subSine, 0, 0.18f).macro (2, "Buzz", { { aPos, 0.15f }, { fCutoff, 0.15f }, { fReso, 0.3f }, { nLevel, 0.25f } }).set (gMaster, 0.369f);
    G ("Peckham Voltage", tPhaseBend, 0.85f, 2000, hard, 0.7f, tSyncSine, 0.4f, 1, 0.14f).filter (ladder, 3200, 0.4f, 0.5f, 0.7f).mod (srcEnv2, aPos, -0.25f).eq (80, -2, 700, 11).set (gMaster, 0.446f);
    G ("Steel String Queen", tString, 0.05f, 1500, tube, 0.8f, tComb, 0.7f, 2, 0.16f).osc (A, tComb, 0.8f, 0.9f).warp (A, wSqueeze, 0.35f).filter (combUp, 700, 0.35f, 0.3f, 1, 0.5f).env (2, 0.001f, 0.35f, 0, 0.1f).mod (srcEnv2, aPos, -0.35f).mod (srcEnv2, bLevel, 0.2f).eq (90, -1, 800, 12).set (gMaster, 0.401f);
    G ("Lemon Battery", tFmHard, 0.45f, 1100, hard, 0.45f, tFmSoft, 0.4f, 2, 0.14f).sub (subSine, 0, 0.32f).mod (srcEnv2, aPos, 0.2f).sub (subSine, 0, 0.6f).eq (90, 2, 650, 14).set (gMaster, 0.426f);
    G ("Buzzing Fridge at 3AM", tEngine, 0.55f, 1900, hard, 0.75f, tRing, 0.3f, 1, 0.12f).lfoHz (1, 7.5f, triangle()).mod (srcLfo1, aPos, 0.06f, true).set (rvMix, 0.05f).set (gMaster, 0.478f);
    G ("Velvet Wasp", tTilt, 0.45f, 1400, tube, 0.45f, tChoir, 0.75f, 2, 0.2f).env (1, 0.012f, 0.6f, 0.9f, 0.14f).mono (0.05f).chorus (0.35f, 0.35f, 0.18f).reverb (0.5f, 1.2f, 0.07f).set (gMaster, 0.622f);
    G ("Garage Door Hymn", tFifths, 0.75f, 1600, hard, 0.5f, tFifths, 0.3f, 2, 0.13f).uni (A, 3, 0.14f, 0.8f, 0.4f).filter (low24, 3600, 0.3f, 0.4f, 0.5f).set (gMaster, 0.421f);
    G ("Glass Ceiling", tHull, 0.75f, 2600, fold, 0.3f, tBell, 0.15f, 2, 0.16f).filter (low12, 6500, 0.1f, 0.3f, 0.4f).mod (srcEnv2, bLevel, 0.15f).set (gMaster, 0.464f);
    G ("Talkbox Tuesday", tThroat, 0.75f, 2400, tube, 0.75f, tVowels, 0.2f, 1, 0.14f).filter (vowel, 900, 0.35f, 0.5f, 0.2f, 0.45f).env (2, 0.02f, 0.22f, 0, 0.1f).mod (srcEnv2, aPos, -0.4f).macro (1, "Mouth", { { fCutoff, 0.35f }, { aPos, 0.25f }, { eqHiGain, 0.1f } }).eq (80, -2, 700, 11).set (gMaster, 0.445f);
    G ("Skip the Queue", tNotch, 0.4f, 1900, hard, 0.6f, tPulse, 0.75f, 2, 0.12f).env (1, 0.003f, 0.25f, 0.6f, 0.05f).env (2, 0.001f, 0.08f, 0, 0.04f).mod (srcEnv2, fCutoff, 0.28f).uni (A, 3, 0.1f, 0.8f, 0.3f).eq (80, -2, 650, 10).sub (subSine, 0, 0.18f).set (gMaster, 0.436f);
}
}
