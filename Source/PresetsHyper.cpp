#include "PresetRecipes.h"
// Hyperpop and chiptune. The recurring ideas: notes that stop dead instead of ringing out, a clean sub under everything,
// sugary wide chords, voice-like leads that slide into the note, glassy arps with echoes, and handheld-console square waves.
namespace tw::recipes
{
void hyperpop (Bank& b)
{
    // A chopper: 0 while a step sounds, 1 while it is cut. Goes to the levels, downwards, so its macro at zero leaves the note whole.
    auto chop = [] (std::initializer_list<float> lengths) // how much of each equal step sounds
    {
        Points p; const float w = 1.0f / (float) lengths.size(); float x = 0;
        for (float l : lengths)
        {
            p.push_back ({ x, 0, 0 }); if (l < 0.95f) { p.push_back ({ x + w * l, 0, 0 }); p.push_back ({ x + w * l + 0.01f, 1, 0 }); p.push_back ({ x + w - 0.006f, 1, 0 }); }
            x += w;
        }
        p.push_back ({ 1, 0, 0 }); return p;
    };
    // Old consoles faked chords by running through the notes faster than the ear can follow. "ticks" is notes per second.
    auto fakeChord = [] (Recipe& r, float ticks, std::initializer_list<int> notes, bool onB) -> Recipe&
    {
        return r.phrase (3, d32, notes, true, onB).set (l3Sync, 0).set (l3Rate, ticks / (float) notes.size());
    };

    // ---- basses ----
    const char* c = "Hyper Bass";
    bassLine (b.add ("Dead Stop Sub", c, 0.748f), 0, 0.55f).osc (A, tSineSaw, 0.9f, 0.75f, 1).tight (A).env (1, 0.002f, 0.1f, 1, 0.008f).filter (low12, 520, 0.05f, 0.1f, 0.3f)
        .lfo (2, d4, chop ({ 0.74f }), retrig, 0).macro (1, "Open", { { fCutoff, 0.4f } }).macro (2, "Dirt", { { dsMix, 0.8f }, { dsDrive, 0.3f } })
        .depth (3, "Chop", 0, srcLfo2, { { aLevel, -0.6f }, { sLevel, -0.85f } }).env (2, 0.001f, 0.16f, 0, 0.05f, 0, 0.3f).depth (4, "Slide In", 0, srcEnv2, { { sOct, -0.25f }, { aOct, -0.125f } }).drive (tube, 0.4f, 0.1f);
    bassLine (b.add ("Quarter Note Choke", c, 0.648f), 0.02f, 0.75f).osc (A, tPulse, 0.25f, 0.6f, 1).tight (A).osc (B, tSineSaw, 1, 0.35f, 1).uni (B, 3, 0.2f, 0.8f, 0.7f).env (1, 0.002f, 0.1f, 1, 0.01f).filter (low24, 1300, 0.15f, 0.3f, 0.3f)
        .lfo (2, d4, chop ({ 0.74f }), retrig, 0).macro (1, "Open", { { fCutoff, 0.3f } }).depth (2, "Chop", 1, srcLfo2, { { aLevel, -0.65f }, { bLevel, -0.4f }, { sLevel, -0.8f } })
        .macro (3, "Buzz", { { dsDrive, 0.45f }, { aPos, 0.45f }, { dsMix, 0.4f } }).macro (4, "Fizz Top", { { eqHiGain, 0.3f }, { spMix, 0.4f } }).drive (hard, 0.35f, 0.5f).spread (3, 0.2f, 0.2f, 0.05f).eq (80, 1, 2500, 2);
    bassLine (b.add ("Overheated Handheld", c, 0.757f), 0, 0.65f).osc (A, tPulse, 0.05f, 0.7f).tight (A).osc (B, tSteps, 0.7f, 0.4f, 1).tight (B).env (1, 0.001f, 0.35f, 0.8f, 0.03f).env (2, 0.001f, 0.12f, 0, 0.05f).filter (low24, 1800, 0.2f, 0.5f, 0.3f).mod (srcEnv2, fCutoff, 0.22f)
        .macro (1, "Open", { { fCutoff, 0.3f } }).macro (2, "Melt", { { dsDrive, 0.45f }, { fDrive, 0.4f } }).macro (3, "Duty", { { aPos, 0.75f } }).depth (4, "Slide In", 0, srcEnv2, { { sOct, -0.25f }, { aOct, -0.125f }, { bOct, -0.125f } }).drive (crush, 0.45f, 0.6f).eq (70, 2, 3000, 2);
    bassLine (b.add ("Bubblegum Donk", c, 0.958f), 0, 0.7f).osc (A, tFmHard, 0.1f, 0.7f).tight (A).osc (B, tHull, 0.3f, 0.45f, 1).tight (B).env (1, 0.001f, 0.45f, 0.25f, 0.04f).env (2, 0.001f, 0.13f, 0, 0.06f).mod (srcEnv2, aPos, 0.55f).mod (srcEnv2, bPos, 0.5f).mod (srcEnv2, aSemi, 0.29f).mod (srcEnv2, bSemi, 0.29f)
        .filter (low12, 3500, 0.1f, 0.2f, 0.3f).macro (1, "Metal", { { aPos, 0.35f }, { bPos, 0.5f } }).macro (2, "Knock", { { e2Decay, 0.12f } }).macro (3, "Chew", { { dsDrive, 0.45f }, { dsMix, 0.5f } }).macro (4, "Hold", { { e1Sustain, 0.7f } }).drive (sineShape, 0.25f, 0.4f).comp (-16, 3, 3, 0.7f);
    bassLine (b.add ("Triangle Cartridge", c, 0.723f), 0, 0.3f).osc (A, tFour, 0.333f, 0.9f).tight (A).warp (A, wQuantize, 0.45f).osc (B, tPulse, 0.5f, 0.08f, 1).tight (B).env (1, 0.001f, 0.1f, 1, 0.006f).lfo (2, d8, chop ({ 0.55f }), retrig, 0)
        .macro (1, "Steps", { { aWarp, 0.5f } }).macro (2, "Pulse Layer", { { bLevel, 0.45f } }).depth (3, "Staccato", 0, srcLfo2, { { aLevel, -0.95f }, { bLevel, -0.5f }, { sLevel, -0.4f } }).macro (4, "Grit", { { dsMix, 0.8f }, { dsDrive, 0.2f } }).drive (hard, 0.6f, 0.1f);

    // ---- chords, leads and arps ----
    c = "Hyperpop";
    sawStack (b.add ("Stop-Start Saws", c, 0.426f), 7, 0.27f, 1, 5, 0.3f, 0.4f).env (1, 0.002f, 0.2f, 1, 0.012f).filter (low24, 9000, 0.06f, 0.1f, 0.2f).lfo (1, d4, chop ({ 0.74f }), retrig, 0)
        .macro (1, "Muffle", { { fCutoff, -0.4f } }).depth (2, "Chop", 0.0f, srcLfo1, { { aLevel, -0.75f }, { bLevel, -0.5f } }).macro (3, "Sugar", { { bLevel, 0.4f }, { eqHiGain, 0.15f }, { spMix, 0.35f } }).macro (4, "Room", { { rvMix, 0.35f } })
        .spread (4, 0.25f, 0.3f, 0.12f).eq (160, -1, 7000, 2).comp (-20, 4, 4, 0.7f, true).reverb (0.3f, 0.6f, 0.05f);
    sawStack (b.add ("Gated Glitter", c, 0.402f), 7, 0.24f, 1, 3, 0.15f, 0.45f).osc (B, tFmGlass, 0.3f, 0.45f, 1).env (1, 0.002f, 0.3f, 0.95f, 0.03f).filter (low24, 11000, 0.08f, 0.1f, 0.2f).noise (digital, 0.9f, 0.03f, false)
        .lfo (1, d2, chop ({ 1, 1, 0.55f, 1, 1, 0.55f, 1, 0.5f }), retrig, 0).lfo (2, bar1, round(), freeRun).mod (srcLfo2, bPos, 0.25f).macro (1, "Shine", { { bLevel, 0.4f }, { bPos, 0.35f } }).depth (2, "Gate", 1, srcLfo1, { { aLevel, -0.75f }, { bLevel, -0.5f }, { nLevel, -0.1f } })
        .macro (3, "Glitter", { { nLevel, 0.3f }, { eqHiGain, 0.15f } }).macro (4, "Echo", { { dlMix, 0.35f }, { rvMix, 0.2f } }).eq (180, -1, 8000, 3).comp (-20, 4, 4, 0.6f, true).delay (d8dot, 0.35f, 0.08f, 0.8f).reverb (0.4f, 1, 0.08f);
    sawStack (b.add ("Lip Gloss Overload", c, 0.393f), 9, 0.35f, 1, 7, 0.32f, 0.55f).osc (B, tPulse, 0.35f, 0.55f, 1).env (1, 0.001f, 0.5f, 0.85f, 0.06f).env (2, 0.001f, 0.09f, 0, 0.05f).mod (srcEnv2, aSemi, 0.5f).mod (srcEnv2, bSemi, 0.5f).filter (high12, 180, 0.1f)
        .macro (1, "Thin", { { fCutoff, 0.35f } }).macro (2, "Overload", { { dsDrive, 0.4f }, { dsMix, 0.4f } }).macro (3, "Chirp", { { e2Decay, 0.12f } }).macro (4, "Space", { { rvMix, 0.35f }, { dlMix, 0.2f } })
        .drive (hard, 0.4f, 0.45f).eq (200, 0, 6500, 4).comp (-24, 5, 6, 0.8f, true).delay (d8, 0.3f, 0.05f).reverb (0.45f, 1.2f, 0.1f).order (squashThenDrive());
    b.add ("Chrome Throat", c, 0.714f).osc (A, tVowels, 0.1f, 0.75f).uni (A, 3, 0.1f, 0.6f, 0.7f).osc (B, tSineSaw, 0.6f, 0.3f, 1).uni (B, 2, 0.12f).mono (0.06f).velo (0.25f).env (1, 0.008f, 0.3f, 0.95f, 0.06f).env (2, 0.001f, 0.07f, 0, 0.05f).mod (srcEnv2, aSemi, -0.125f).mod (srcEnv2, bSemi, -0.125f)
        .filter (high12, 220, 0.1f).lfo (1, d2, talk(), freeRun, 0.2f).vibrato (6, 0.12f).macro (1, "Vowel", { { aPos, 0.6f } }).depth (2, "Sing", 0.45f, srcLfo1, { { aPos, 0.7f } }).macro (3, "Scoop", { { e2Decay, 0.3f } }).macro (4, "Halo", { { dlMix, 0.3f }, { rvMix, 0.3f }, { chMix, 0.3f } })
        .drive (soft, 0.35f, 0.4f).chorus (0.6f, 0.3f, 0.15f).eq (250, -2, 5000, 4).comp (-20, 4, 4, 0.8f).delay (d8dot, 0.3f, 0.08f).reverb (0.45f, 1.4f, 0.1f);
    b.add ("Helium Tantrum", c, 0.629f).osc (A, tFormant, 0.45f, 0.7f).osc (B, tSyncSaw, 0.3f, 0.35f).uni (B, 3, 0.18f).mono (0.035f).velo (0.25f).env (1, 0.003f, 0.3f, 0.9f, 0.03f).env (2, 0.001f, 0.12f, 0, 0.05f).mod (srcEnv2, aPos, 0.4f).mod (srcEnv2, bPos, 0.45f).mod (srcEnv2, aSemi, -0.29f).mod (srcEnv2, bSemi, -0.29f)
        .filter (low24, 9000, 0.1f, 0.2f).lfo (1, d16, triangle()).macro (1, "Squeal", { { aPos, 0.45f }, { bPos, 0.4f } }).depth (2, "Flutter", 0.15f, srcLfo1, { { aFine, 0.5f }, { bFine, 0.5f }, { aPos, 0.2f } }, true).macro (3, "Tantrum", { { dsDrive, 0.4f }, { dsMix, 0.4f } }).macro (4, "Echo", { { dlMix, 0.35f }, { rvMix, 0.2f } })
        .drive (hard, 0.4f, 0.4f).eq (250, -3, 4500, 3).delay (d8, 0.35f, 0.1f).reverb (0.35f, 0.9f, 0.08f);
    pluck (b.add ("Plastic Raindrops", c, 0.605f), 0.32f, 0.2f, 1300, 0.3f).osc (A, tFmGlass, 0.25f, 0.6f, 1).uni (A, 3, 0.16f).osc (B, tPulse, 0.4f, 0.35f, 1).uni (B, 4, 0.22f).mod (srcEnv2, aPos, 0.35f).mod (srcRandom, aPan, 0.25f, true).mod (srcRandom, bPan, 0.25f, true)
        .macro (1, "Open", { { fCutoff, 0.35f }, { fReso, 0.25f } }).macro (2, "Glass", { { aPos, 0.45f }, { bLevel, -0.3f } }).macro (3, "Length", { { e1Decay, 0.15f }, { e2Decay, 0.12f } }).macro (4, "Rain", { { dlMix, 0.3f }, { dlFeed, 0.25f }, { rvMix, 0.2f } }).delay (d8dot, 0.45f, 0.2f, 0.85f).reverb (0.5f, 1.6f, 0.14f);
    b.add ("Purple Lane Runner", c, 0.448f).osc (A, tSineSaw, 0.85f, 0.6f, 1).uni (A, 5, 0.22f).osc (B, tFmGlass, 0.2f, 0.35f, 1).voices (8).velo (0.3f).env (1, 0.002f, 1, 1, 0.08f).filter (low24, 900, 0.15f, 0.1f, 0.3f)
        .phrase (3, bar1, { 12, 9, 7, 12, 9, 7, 4, 7, 12, 9, 7, 12, 9, 7, 2, 4 }).lfo (1, d16, fall(), retrig, 0.02f).depth (2, "Pluck", 0.8f, srcLfo1, { { fCutoff, 0.42f } }).mod (srcLfo1, gMaster, 0.12f)
        .macro (1, "Open", { { fCutoff, 0.3f } }).macro (3, "Bits", { { dsMix, 0.8f } }).macro (4, "Echo", { { dlMix, 0.35f }, { rvMix, 0.2f } }).drive (crush, 0.45f, 0.05f).delay (d8dot, 0.45f, 0.2f, 0.8f).reverb (0.5f, 1.5f, 0.12f);

    // ---- handheld console ----
    c = "Chiptune";
    b.add ("Pocket Pulse Lead", c, 0.926f).osc (A, tPulse, 0.5f, 1).tight (A).osc (B, tPulse, 0, 0.3f, -1).tight (B).mono (0).velo (0.2f).env (1, 0.001f, 0.3f, 0.75f, 0.015f).lfoHz (1, 6.5f, triangle(), 0.2f).lfoHz (2, 0.6f, triangle())
        .macro (1, "Duty", { { aPos, -0.5f } }).depth (2, "Vibrato", 0.5f, srcLfo1, { { aFine, 0.55f }, { bFine, 0.55f } }, true).depth (3, "Duty Sweep", 0, srcLfo2, { { aPos, 0.4f } }, true).macro (4, "Echo", { { dlMix, 0.4f } }).delay (d8dot, 0.35f, 0.1f, 0.9f);
    fakeChord (b.add ("Three Notes One Channel", c, 0.889f).osc (A, tPulse, 0.45f, 0.7f, 1).tight (A), 48, { 0, 4, 7 }, false).osc (B, tFour, 0.333f, 0.2f).tight (B).voices (6).velo (0.2f).env (1, 0.001f, 0.5f, 0.7f, 0.04f)
        .macro (1, "Duty", { { aPos, -0.45f } }).macro (2, "Slow Motion", { { l3Rate, -0.45f } }).macro (3, "Crunch", { { dsMix, 0.9f } }).macro (4, "Echo", { { dlMix, 0.4f } }).drive (crush, 0.8f, 0.05f).delay (d16, 0.35f, 0.12f, 0.9f);
    fakeChord (b.add ("Sad Save File", c, 0.910f).osc (A, tPulse, 0, 0.6f).tight (A), 32, { 0, 3, 7, 12 }, false).osc (B, tPulse, 0.6f, 0.3f, 1).uni (B, 2, 0.14f).voices (6).velo (0.2f).env (1, 0.002f, 1.2f, 0.35f, 0.25f).filter (low12, 5000, 0.1f)
        .macro (1, "Duty", { { aPos, 0.6f } }).macro (2, "Slow Motion", { { l3Rate, -0.45f } }).macro (3, "Dusk", { { fCutoff, -0.35f } }).macro (4, "Memory", { { rvMix, 0.4f }, { dlMix, 0.25f } }).delay (d8dot, 0.4f, 0.12f).reverb (0.6f, 2, 0.14f);
    b.add ("Coin Slot Sparkle", c, 0.820f).osc (A, tPulse, 0, 0.7f, 1).tight (A).osc (B, tFour, 0.333f, 0.3f, 2).tight (B).voices (6).velo (0.25f).env (1, 0.001f, 0.6f, 0, 0.3f, 0.06f).phrase (3, d2, { 0, 7, 7, 7, 7, 7, 7, 7 }, true, true, oneShot).set (l3Sync, 0).set (l3Rate, 1.8f)
        .macro (1, "Duty", { { aPos, 0.6f } }).macro (2, "Length", { { e1Decay, 0.2f } }).macro (3, "Quick Flip", { { l3Rate, 0.2f } }).macro (4, "Jackpot", { { dlMix, 0.4f }, { dlFeed, 0.25f } }).delay (d16, 0.4f, 0.12f, 0.9f).reverb (0.3f, 0.7f, 0.05f);
    b.add ("Menu Blip Pluck", c, 0.915f).osc (A, tPulse, 0.3f, 0.7f).tight (A).osc (B, tSteps, 0.85f, 0.35f, 1).tight (B).voices (10).velo (0.4f).env (1, 0.001f, 0.2f, 0, 0.05f).env (2, 0.001f, 0.03f, 0, 0.02f).mod (srcEnv2, bSemi, 0.5f)
        .macro (1, "Duty", { { aPos, 0.5f } }).macro (2, "Length", { { e1Decay, 0.2f }, { e1Sustain, 0.15f } }).macro (3, "Crunch", { { dsMix, 0.9f } }).macro (4, "Echo", { { dlMix, 0.4f }, { dlFeed, 0.2f } }).drive (crush, 0.8f, 0.05f).delay (d8, 0.35f, 0.12f, 0.9f);
    b.add ("Final Boss Square", c, 0.905f).osc (A, tPulse, 0.2f, 0.6f).uni (A, 4, 0.2f, 0.8f, 0.8f).osc (B, tLogic, 0.25f, 0.35f, -1).tight (B).sub (subSquare, -1, 0.25f).voices (6).velo (0.2f).env (1, 0.001f, 0.4f, 0.85f, 0.04f).lfo (1, d16, { { 0, 0, 0 }, { 0.495f, 0, 0 }, { 0.5f, 1, 0 }, { 0.995f, 1, 0 }, { 1, 0, 0 } }, retrig, 0).lfoHz (2, 0.8f, triangle()).mod (srcLfo2, aPos, 0.3f)
        .filter (low24, 7000, 0.1f, 0.2f).macro (1, "Muffle", { { fCutoff, -0.35f } }).depth (2, "Octaves", 0.0f, srcLfo1, { { aSemi, 0.5f } }).macro (3, "Rage", { { dsDrive, 0.4f }, { dsMix, 0.5f } }).macro (4, "Arena", { { rvMix, 0.35f }, { dlMix, 0.2f } }).drive (crush, 0.35f, 0.3f).delay (d8dot, 0.3f, 0.06f).reverb (0.6f, 1.6f, 0.08f);

    // ---- transitions and hits ----
    c = "Hyper FX";
    b.add ("Falling Pixel Tom", c, 0.594f).osc (A, tFour, 0.333f, 0.85f).tight (A).osc (B, tPulse, 0.2f, 0.25f, 1).tight (B).noise (digital, 0.6f, 0.02f, false).voices (6).velo (0.4f).env (1, 0.001f, 0.45f, 0, 0.12f).env (2, 0.001f, 0.35f, 0, 0.1f, 0, 0.3f).env (3, 0.001f, 0.04f, 0, 0.03f).mod (srcEnv2, aOct, 0.25f).mod (srcEnv2, bOct, 0.25f).mod (srcEnv3, nLevel, 0.4f)
        .macro (1, "Drop", { { aOct, 0.125f }, { bOct, 0.125f } }).macro (2, "Length", { { e1Decay, 0.15f }, { e2Decay, 0.15f } }).macro (3, "Crunch", { { dsMix, 0.8f } }).macro (4, "Echo", { { dlMix, 0.4f }, { rvMix, 0.2f } }).drive (crush, 0.85f, 0.1f).delay (d16, 0.4f, 0.1f).reverb (0.4f, 0.9f, 0.06f);
    b.add ("Upload Complete Riser", c, 0.584f).osc (A, tSyncSaw, 0.1f, 0.45f).uni (A, 5, 0.25f).osc (B, tPulse, 0.3f, 0.2f, 1).noise (white, 0.7f, 0.45f).voices (4).velo (0.2f).env (1, 0.02f, 1, 1, 0.03f).filter (band12, 500, 0.35f, 0.1f).lfo (1, bar1, rise(), oneShot, 0).lfo (2, d16, chop ({ 0.5f }), retrig, 0)
        .mod (srcLfo1, fCutoff, 0.45f).mod (srcLfo1, aSemi, 0.5f).mod (srcLfo1, bSemi, 0.5f).mod (srcLfo1, aPos, 0.5f).macro (1, "Tone", { { nLevel, -0.4f }, { aLevel, 0.4f } }).depth (2, "Stutter", 0, srcLfo2, { { aLevel, -0.5f }, { bLevel, -0.3f }, { nLevel, -0.5f } })
        .macro (3, "Whistle", { { fReso, 0.45f } }).macro (4, "Space", { { rvMix, 0.4f }, { dlMix, 0.2f } }).delay (d16, 0.35f, 0.06f).reverb (0.6f, 1.4f, 0.1f);

    // ---- the bright ones: nothing plays in the low octave, so 120 to 500 Hz stays clear for the bass and the voice ----
    // Added after the rest, and kept at the end, because projects remember positions.
    c = "Hyperpop";
    b.add ("Sugar Crash Saws", c, 0.426f).osc (A, tSineSaw, 1, 0.6f, 1).uni (A, 7, 0.26f).osc (B, tSineSaw, 1, 0.42f, 2).uni (B, 7, 0.3f).sub (subSaw, 0, 0).set (sFilter, 0).noise (white, 1, 0.03f).voices (8).velo (0.3f).env (1, 0.003f, 0.2f, 1, 0.012f)
        .env (2, 0.001f, 0.05f, 0, 0.03f).mod (srcEnv2, nLevel, 0.15f).filter (high12, 420, 0.1f).lfo (1, d4, chop ({ 0.74f }), retrig, 0)
        .macro (1, "Body", { { sLevel, 0.65f }, { fCutoff, -0.2f } }).depth (2, "Chop", 0, srcLfo1, { { aLevel, -0.6f }, { bLevel, -0.5f }, { sLevel, -0.4f }, { nLevel, -0.1f } }).macro (3, "Fizz", { { nLevel, 0.25f }, { dsMix, 0.6f }, { dsDrive, 0.3f } }).macro (4, "Room", { { rvMix, 0.35f }, { dlMix, 0.15f } })
        .drive (soft, 0.4f, 0.4f).eq (400, -3, 6500, 1).comp (-26, 5, 5, 0.8f, true).delay (d8, 0.25f, 0.03f, 0.9f).reverb (0.25f, 0.5f, 0.05f, 0.1f).order (squashThenDrive());
    b.add ("Candy Laser Lead", c, 0.711f).osc (A, tSyncSaw, 0.35f, 0.6f, 0).uni (A, 5, 0.18f, 0.7f, 0.8f).osc (B, tPulse, 0.55f, 0.4f, 1).uni (B, 4, 0.2f).voices (8).velo (0.25f).env (1, 0.003f, 0.5f, 0.75f, 0.04f).env (2, 0.001f, 0.06f, 0, 0.04f).env (3, 0.001f, 0.25f, 0.2f, 0.05f)
        .mod (srcEnv2, aSemi, 0.5f).mod (srcEnv2, bSemi, 0.5f).mod (srcEnv3, aPos, 0.3f).filter (high12, 500, 0.15f).vibrato (6, 0.12f)
        .macro (1, "Laser", { { aPos, 0.45f } }).macro (2, "Zap", { { e2Decay, 0.22f } }).macro (3, "Pixels", { { dsMix, 0.85f }, { dsDrive, 0.25f } }).macro (4, "Echo", { { dlMix, 0.35f }, { rvMix, 0.2f } })
        .drive (crush, 0.45f, 0.1f).eq (400, -2, 7000, 3).comp (-22, 4, 3, 0.7f).delay (d8dot, 0.35f, 0.1f, 0.95f).reverb (0.3f, 0.8f, 0.07f, 0.1f);
}
}
