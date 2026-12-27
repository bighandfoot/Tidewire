#include "PresetRecipes.h"
// 808s, kicks and hits. All of them start at the same phase every time, so each note punches alike.
namespace tw::recipes
{
void eightOhEights (Bank& b)
{
    // pos = how much harmonic content the tone has, drop = octaves the attack falls through, fall = how long that takes
    auto K = [&] (const char* name, float pos, float decay, float release, float drop, float fall, float glide) -> Recipe&
    {
        return b.add (name, "808", 0.5f).osc (A, tSineSaw, pos, 0.95f).tight (A).mono (glide, false).velo (0.2f).env (1, 0.001f, decay, 0, release).env (2, 0.001f, fall, 0, 0.03f, 0, 0.85f).mod (srcEnv2, aOct, drop / 8.0f)
            .macro (1, "Length", { { e1Decay, 0.22f }, { e1Release, 0.2f } }).macro (2, "Punch", { { e2Decay, 0.22f }, { aPos, 0.12f } }).macro (3, "Dirt", { { dsMix, 0.75f }, { dsDrive, 0.3f } }).macro (4, "Glide", { { gGlide, 0.45f }, { aPos, 0.25f } })
            .drive (soft, 0.4f, 0.2f).eq (70, 1, 3000, 2);
    };
    // ---- clean ----
    K ("Pure 808", 0.01f, 2, 0.15f, 1, 0.04f, 0.04f).set (gMaster, 0.854f);
    K ("Bedrock 808", 0.02f, 3.5f, 0.4f, 0.5f, 0.09f, 0.08f).sub (subTri, 0, 0.25f).set (gMaster, 0.802f);
    K ("Rubber Sole 808", 0.05f, 0.45f, 0.08f, 1.2f, 0.05f, 0.03f).macro (4, "Bounce", { { e2Attack, 0.2f }, { e2Decay, 0.15f }, { aPos, 0.1f } }).set (gMaster, 0.844f);
    K ("Warm Pocket 808", 0.03f, 1.1f, 0.12f, 0.7f, 0.06f, 0.05f).osc (B, tFour, 0.33f, 0.3f, 1).tight (B).drive (tube, 0.45f, 0.4f, 0.4f).set (gMaster, 0.874f);
    K ("Moon Boots 808", 0, 2.6f, 0.3f, 2, 0.14f, 0.12f).reverb (0.9f, 2.4f, 0.07f, 0.7f).macro (4, "Moon", { { rvMix, 0.3f }, { gGlide, 0.4f } }).set (gMaster, 0.792f);
    K ("Sleepy Giant 808", 0.02f, 6, 0.9f, 0.3f, 0.2f, 0.2f).lfoHz (1, 3.2f, round(), 0.8f).macro (2, "Snore", { { aPos, 0.2f }, { e2Decay, 0.2f } }).depth (4, "Tremor", 0.3f, srcLfo1, { { aLevel, -0.5f }, { aFine, 0.1f } }).set (gMaster, 0.774f);
    // ---- made to be heard on small speakers ----
    K ("Phone Speaker 808", 0.12f, 1.4f, 0.1f, 1, 0.05f, 0.05f).osc (B, tFour, 0.7f, 0.3f, 1).tight (B).drive (tube, 0.6f, 0.75f).macro (4, "Presence", { { bLevel, 0.45f }, { eqHiGain, 0.2f } }).set (gMaster, 0.678f);
    K ("Trunk Rattler", 0.04f, 1.8f, 0.15f, 1, 0.06f, 0.06f).noise (crackle, 0.2f, 0.1f).filter (band24, 210, 0.6f, 0.3f).set (aFilter, 0).lfoHz (1, 27, triangle()).mod (srcLfo1, nLevel, 0.3f).osc (B, tHull, 0.6f, 0.25f, 1).macro (4, "Rattle", { { nLevel, 0.6f }, { bLevel, 0.35f }, { fCutoff, 0.1f } }).set (gMaster, 0.864f);
    K ("Cassette Club 808", 0.06f, 1.3f, 0.12f, 1, 0.05f, 0.05f).lfoHz (1, 0.9f, stagger(), 0, freeRun).noise (pink, 0.6f, 0.08f, false).drive (soft, 0.75f, 0.8f, 0.3f).depth (4, "Wow", 0.3f, srcLfo1, { { aFine, 0.35f }, { nLevel, 0.15f } }, true).set (gMaster, 0.587f);
    K ("Gospel Organ 808", 0.03f, 1.8f, 0.2f, 0.8f, 0.06f, 0.07f).osc (B, tOrgan, 0.7f, 0.45f, 1).lfoHz (1, 6.4f, round(), 0.3f).depth (4, "Rotary", 0.4f, srcLfo1, { { bLevel, -0.4f }, { bFine, 0.12f } }).reverb (0.6f, 1.2f, 0.08f, 0.6f).set (gMaster, 0.835f);
    // ---- distorted ----
    K ("Riot Van 808", 0.1f, 1.5f, 0.1f, 1.5f, 0.06f, 0.05f).drive (hard, 0.9f, 0.95f).eq (80, 4, 4000, 5).macro (3, "Burn", { { dsTone, -0.5f }, { eqLoGain, 0.15f }, { aPos, 0.25f } }).set (gMaster, 0.456f);
    K ("Folded Steel 808", 0.03f, 1.7f, 0.12f, 1, 0.05f, 0.05f).drive (fold, 0.55f, 0.9f).env (3, 0.001f, 0.6f, 0, 0.1f).mod (srcEnv3, dsDrive, 0.35f).set (gMaster, 0.622f);
    K ("Bitcrushed Basement", 0.04f, 1.2f, 0.1f, 1, 0.05f, 0.04f).drive (crush, 0.7f, 0.7f).macro (4, "Bits", { { dsTone, -0.55f }, { aPos, 0.35f } }).comp (-20, 2, 8, 1).set (gMaster, 0.723f);
    K ("Buzzsaw Trap 808", 0.45f, 1.1f, 0.08f, 1, 0.05f, 0.05f).filter (low24, 900, 0.15f, 0.5f, 0.3f).mod (srcEnv2, fCutoff, 0.3f).sub (subSine, 0, 0.6f).macro (4, "Buzz", { { fCutoff, 0.28f }, { aPos, 0.4f } }).drive (hard, 0.55f, 0.6f).set (gMaster, 0.752f);
    K ("Overheated Amp 808", 0.02f, 2.2f, 0.2f, 0.8f, 0.08f, 0.08f).drive (sineShape, 0.7f, 0.85f).lfoHz (1, 7, stagger(), 0.4f, freeRun).depth (4, "Overheat", 0.3f, srcLfo1, { { dsDrive, 0.4f }, { aFine, 0.05f } }).comp (-24, 5, 6, 0.6f, true).set (gMaster, 0.464f);
    K ("Demon Phonk 808", 0.2f, 0.9f, 0.07f, 1.5f, 0.045f, 0.03f).drive (hard, 1, 1, 0.7f).comp (-28, 8, 8, 0.8f, true).osc (B, tSineSaw, 0.6f, 0.4f, 1).tight (B).macro (3, "Demon", { { aPos, 0.4f }, { bLevel, 0.4f }, { eqHiGain, 0.15f } }).spread (5, 0.5f, 0.4f, 0).macro (4, "Swarm", { { spMix, 0.55f }, { gGlide, 0.3f } }).order (squashThenDrive()).set (gMaster, 0.455f);
    // ---- moving ----
    K ("Drill Slide 808", 0.05f, 2.8f, 0.2f, 0.6f, 0.04f, 0.18f).drive (tube, 0.55f, 0.5f).macro (4, "Slide", { { gGlide, 0.3f }, { dsTone, -0.4f }, { aPos, 0.1f } }).set (gMaster, 0.719f);
    K ("Growling Trunk 808", 0.05f, 1.6f, 0.12f, 1, 0.05f, 0.06f).osc (B, tThroat, 0.2f, 0.5f, 1).filter (low24, 1400, 0.2f, 0.4f).set (aFilter, 0).lfo (1, d4, talk()).depth (4, "Growl", 0.7f, srcLfo1, { { bPos, 0.7f }, { fCutoff, 0.3f }, { bLevel, 0.25f } }).drive (hard, 0.45f, 0.5f).set (gMaster, 0.682f);
    K ("Wobbling Safe 808", 0.08f, 2.4f, 0.15f, 1, 0.05f, 0.06f).lfo (1, d8t, wobble()).filter (low24, 200, 0.35f, 0.4f).sub (subSine, 0, 0.5f).set (aPos, 0.6f).depth (4, "Wobble", 0.8f, srcLfo1, { { fCutoff, 0.35f } }).set (gMaster, 0.915f);
    K ("Rising Sun 808", 0.02f, 2.2f, 0.25f, 0.4f, 0.03f, 0.05f).env (3, 1.4f, 1, 0, 0.3f).mod (srcEnv3, aPos, 0.5f).macro (4, "Sunrise", { { e3Attack, -0.25f }, { eqHiGain, 0.2f }, { spMix, 0.4f } }).spread (4, 0.3f, 0.3f, 0.05f).set (gMaster, 0.879f);
    K ("Elastic Floor 808", 0.03f, 1.5f, 0.12f, 0.5f, 0.05f, 0.04f).lfoHz (1, 9, round()).env (3, 0.001f, 0.5f, 0, 0.1f).lfo (2, d4, fall()).mod (srcLfo1, aFine, 0.8f, true, srcEnv3).macro (4, "Boing", { { e3Decay, 0.25f }, { l1Rate, -0.12f }, { aPos, 0.12f } }).set (gMaster, 0.894f);
    K ("Wide Load 808", 0.03f, 1.9f, 0.15f, 1, 0.06f, 0.06f).osc (B, tSineSaw, 0.8f, 0.35f, 1).uni (B, 7, 0.3f).filter (low24, 1500, 0.1f, 0.3f).set (aFilter, 0).env (3, 0.001f, 0.7f, 0, 0.1f).mod (srcEnv3, fCutoff, 0.25f).macro (4, "Width", { { bLevel, 0.4f }, { bDetune, 0.35f }, { fCutoff, 0.15f } }).drive (tube, 0.4f, 0.3f).set (gMaster, 0.797f);
    K ("Two Storey 808", 0.02f, 1.7f, 0.12f, 1, 0.05f, 0.05f).osc (B, tFmSoft, 0.4f, 0.4f, 1, 7).tight (B).env (3, 0.001f, 0.8f, 0.2f, 0.1f).mod (srcEnv3, bPos, 0.4f).macro (4, "Upstairs", { { bLevel, 0.4f }, { bPos, 0.4f } }).set (gMaster, 0.820f);
    K ("Metal Lid 808", 0.02f, 1.5f, 0.12f, 1.2f, 0.05f, 0.05f).osc (B, tSheet, 0.5f, 0, 1).tight (B).env (3, 0.001f, 0.12f, 0, 0.05f).mod (srcEnv3, bLevel, 0.6f).macro (4, "Lid", { { e3Decay, 0.3f }, { bPos, 0.4f }, { bLevel, 0.15f } }).set (gMaster, 0.879f);
    K ("Kick Into Space 808", 0.04f, 2.4f, 0.25f, 4, 0.05f, 0.08f).noise (white, 0.7f, 0, false).env (3, 0.001f, 0.015f, 0, 0.02f).mod (srcEnv3, nLevel, 0.6f).phaser (0.2f, 0.7f, 300, 0.5f, 0.4f).macro (4, "Launch", { { rvMix, 0.35f }, { phFeed, 0.3f }, { aPos, 0.15f } }).reverb (0.95f, 3, 0.1f, 0.5f).set (gMaster, 0.920f);
    K ("Cloud Choir 808", 0.02f, 3, 0.4f, 0.5f, 0.05f, 0.1f).osc (B, tChoir, 0.4f, 0.4f, 1).uni (B, 5, 0.25f).filter (low24, 1800, 0.1f).set (aFilter, 0).lfo (1, bar1, round()).depth (4, "Cloud", 0.6f, srcLfo1, { { bPos, 0.5f }, { bLevel, 0.25f } }).reverb (0.8f, 2, 0.12f).mod (srcLfo1, bPos, 0.5f).macro (4, "Cloud", { { bLevel, 0.6f }, { fCutoff, 0.2f }, { rvMix, 0.35f } }).set (gMaster, 0.779f);
}

void drumsAndHits (Bank& b)
{
    const char* c = "Drums & Hits";
    auto D = [&] (const char* name, int table, float pos, float level, float decay, float drop, float fall) -> Recipe& // pitched body
    {
        return b.add (name, c, 0.5f).osc (A, table, pos, level).tight (A).mono (0, false).velo (0.4f).env (1, 0.001f, decay, 0, 0.08f).env (2, 0.001f, fall, 0, 0.03f, 0, 0.9f).mod (srcEnv2, aOct, drop / 8.0f).env (3, 0.001f, 0.02f, 0, 0.02f)
            .macro (1, "Length", { { e1Decay, 0.25f }, { e1Release, 0.2f } }).macro (2, "Snap", { { e2Decay, 0.22f }, { e3Decay, 0.2f } }).macro (3, "Dirt", { { dsMix, 0.75f }, { dsDrive, 0.3f } }).macro (4, "Room", { { rvMix, 0.4f }, { rvDecay, 0.15f } })
            .drive (tube, 0.5f, 0.2f).eq (90, 0, 5000, 2).reverb (0.4f, 0.9f, 0.05f);
    };
    // ---- kicks ----
    D ("Warehouse Kick", tSineSaw, 0.02f, 1, 0.35f, 4, 0.045f).noise (white, 0.8f, 0, false).mod (srcEnv3, nLevel, 0.4f).drive (hard, 0.55f, 0.5f).set (gMaster, 0.622f);
    D ("Pillow Fight Kick", tSineSaw, 0, 1, 0.25f, 2, 0.06f).drive (soft, 0.4f, 0.3f, 0.4f).eq (80, 2, 2500, -6).set (gMaster, 0.788f);
    D ("Hardstyle Refinery", tSineSaw, 0.1f, 1, 0.9f, 4, 0.14f).drive (hard, 0.95f, 1).comp (-24, 8, 8, 0.8f).filter (peak, 900, 0.5f, 0.5f).mod (srcEnv2, fCutoff, 0.25f).macro (4, "Screech", { { fReso, 0.4f }, { fCutoff, 0.2f }, { aPos, 0.4f } }).macro (3, "Mud", { { dsTone, -0.55f }, { eqHiGain, -0.2f } }).set (gMaster, 0.598f);
    D ("Drum & Bass Doorknock", tSineSaw, 0.06f, 1, 0.16f, 3.5f, 0.03f).noise (pink, 0.7f, 0, false).mod (srcEnv3, nLevel, 0.6f).comp (-20, 5, 5, 0.7f).set (gMaster, 0.849f);
    D ("Subterranean Boom", tSineSaw, 0.01f, 1, 3.2f, 3, 0.35f).noise (brown, 0.5f, 0.15f).reverb (1, 3.5f, 0.2f, 0.7f).set (gMaster, 0.694f);
    // ---- snares, claps, hats ----
    D ("Gunpowder Snare", tFour, 0.3f, 0.6f, 0.2f, 1.5f, 0.03f).set (aOct, 1).noise (white, 0.6f, 0.8f, false).drive (hard, 0.4f, 0.4f).macro (2, "Snap", { { nColor, 0.35f }, { e2Decay, 0.25f }, { aLevel, -0.4f } }).set (gMaster, 0.690f);
    D ("Cathedral Clap", tScatter, 0.2f, 0.1f, 0.22f, 0.5f, 0.02f).noise (white, 0.5f, 0.9f).filter (band12, 1300, 0.35f).lfoHz (1, 38, fall()).mod (srcLfo1, nLevel, -0.6f, false, srcEnv2).set (e2Decay, 0.06f).macro (2, "Hands", { { e2Decay, 0.2f }, { l1Rate, -0.1f }, { fCutoff, 0.12f } }).reverb (0.9f, 2.2f, 0.28f).comp (-20, 2, 16, 1).set (gMaster, 0.633f);
    D ("Tin Foil Hat", tSheet, 0.9f, 0.35f, 0.07f, 0, 0.02f).still (srcEnv2).set (aOct, 4).warp (A, wRm, 0.8f).osc (B, tSheet, 0.5f, 0.2f, 4, 5).noise (white, 1, 0.5f).filter (high24, 6500, 0.2f).macro (2, "Foil", { { aSemi, -0.3f }, { fCutoff, -0.12f }, { nLevel, -0.35f } }).set (gMaster, 0.849f);
    D ("Broken Glass Snare", tFmGlass, 0.8f, 0.5f, 0.25f, 1, 0.05f).set (aOct, 1).warp (A, wFm, 0.5f).osc (B, tSheet, 0.8f, 0.4f, 2, 6).noise (digital, 0.8f, 0.5f, false).macro (2, "Shards", { { aWarp, 0.4f }, { nLevel, -0.4f }, { bLevel, 0.35f } }).comp (-20, 2, 8, 1).set (gMaster, 0.655f);
    D ("Future Snare Balloon", tSineSaw, 0.3f, 0.6f, 0.3f, 1, 0.08f).set (aOct, 1).uni (A, 5, 0.25f).noise (white, 0.6f, 0.7f, false).comp (-30, 8, 9, 0.9f, true).reverb (0.7f, 1.2f, 0.2f).comp (-24, 8, 8, 1).set (coAttack, 0.3f).set (gMaster, 0.748f);
    // ---- toms, blocks, odd hits ----
    D ("Dinosaur Tom", tSineSaw, 0.06f, 1, 0.6f, 1, 0.2f).noise (brown, 0.7f, 0.1f).reverb (0.6f, 1.4f, 0.12f).comp (-20, 2, 7, 1).set (gMaster, 0.740f);
    D ("Laser Tom", tFmSoft, 0.2f, 0.9f, 0.45f, 3, 0.25f).set (aOct, 1).mod (srcEnv2, aPos, 0.6f).macro (2, "Zap", { { e2Decay, 0.25f }, { aPos, 0.5f } }).delay (d16, 0.4f, 0.12f).set (gMaster, 0.723f);
    D ("Hollow Log", tHull, 0.3f, 0.9f, 0.12f, 0.4f, 0.02f).set (aOct, 1).filter (combUp, 210, 0.75f, 0, 0.5f, 0.6f).macro (2, "Log", { { fCutoff, -0.15f }, { fReso, 0.18f }, { aPos, 0.4f } }).comp (-20, 2, 14, 1).set (gMaster, 0.633f);
    D ("Water Droplet Machine", tSineSaw, 0, 0.9f, 0.13f, 0, 0.1f).still (srcEnv2).set (aOct, 2).env (3, 0.07f, 0.1f, 0, 0.05f).mod (srcEnv3, aOct, 0.17f).macro (2, "Drop Size", { { e3Attack, 0.15f }, { aSemi, -0.4f }, { e1Decay, 0.12f } }).delay (d16t, 0.55f, 0.3f).reverb (0.8f, 2.2f, 0.25f).set (gMaster, 0.899f);
    D ("Typewriter Percussion", tStruck, 0.05f, 0.5f, 0.05f, 1, 0.01f).set (aOct, 1).noise (crackle, 0.9f, 0.9f, false).lfo (1, d16, fall(), freeRun).mod (srcRandom, aSemi, 0.4f, true).macro (2, "Typist", { { aPos, 0.5f }, { nLevel, -0.5f }, { aOct, 0.125f } }).depth (3, "Key Rate", 0.4f, srcLfo1, { { aLevel, 0.4f }, { nLevel, 0.3f } }).env (1, 0.001f, 0.25f, 0, 0.05f).set (gMaster, 0.889f);
    D ("Orchestra Falls Downstairs", tBrass, 0.8f, 0.6f, 1.1f, 1.5f, 0.6f).set (aOct, 1).uni (A, 9, 0.6f).osc (B, tSheet, 0.4f, 0.5f, 0).uni (B, 5, 0.5f).noise (pink, 0.6f, 0.4f, false).reverb (0.85f, 2.6f, 0.25f).set (gMaster, 0.905f);
    D ("Rave Hit Relic", tFifths, 0.9f, 0.7f, 0.4f, 0, 0.1f).still (srcEnv2).set (aOct, 1).uni (A, 6, 0.2f).osc (B, tBrass, 0.9f, 0.5f, 1, 3).uni (B, 4, 0.2f).filter (low24, 1500, 0.2f).mod (srcEnv2, fCutoff, 0.35f).drive (crush, 0.3f, 0.4f).macro (2, "Year", { { bSemi, 0.17f }, { dsDrive, 0.35f }, { fCutoff, 0.15f } }).macro (3, "Mud", { { fCutoff, -0.3f }, { dsTone, -0.4f } }).set (gMaster, 0.735f);
    D ("Static Shock", tLogic, 0.7f, 0.6f, 0.08f, 3, 0.04f).set (aOct, 1).warp (A, wQuantize, 0.5f).noise (digital, 0.5f, 0.6f, false).drive (crush, 0.6f, 0.6f).macro (2, "Voltage", { { aWarp, -0.45f }, { e1Decay, 0.15f }, { aPos, -0.5f } }).macro (3, "Fry", { { dsDrive, 0.35f }, { nColor, 0.5f } }).delay (d32, 0.5f, 0.2f).comp (-20, 2, 14, 1).set (gMaster, 0.648f);
    D ("Tabla Android", tSineSaw, 0.12f, 0.9f, 0.4f, 0, 0.1f).still (srcEnv2).set (aOct, 1).env (2, 0.08f, 0.2f, 0, 0.1f).mod (srcEnv2, aSemi, 0.25f).filter (peak, 500, 0.6f, 0.1f, 1).macro (2, "Palm", { { e2Attack, 0.2f }, { aPos, 0.3f }, { fCutoff, 0.2f } }).set (gMaster, 0.451f);
    D ("Brass Knuckle Boom", tBrass, 0.4f, 0.9f, 1.6f, 2, 0.12f).osc (B, tSineSaw, 0.02f, 0.8f).tight (B).mod (srcEnv2, bOct, 0.25f).mod (srcEnv2, aPos, 0.4f).drive (hard, 0.5f, 0.5f).reverb (0.8f, 2, 0.15f).set (gMaster, 0.591f);
    D ("Shaker Full of Stars", tFmGlass, 0.5f, 0.15f, 0.1f, 0, 0.02f).still (srcEnv2).set (aOct, 4).noise (crackle, 1, 0.9f, false).env (1, 0.03f, 0.09f, 0, 0.06f).mod (srcRandom, nPan, 0.7f, true).mod (srcRandom, aSemi, 0.4f, true).macro (2, "Stars", { { aLevel, 0.5f }, { aPos, 0.3f } }).delay (d16, 0.5f, 0.25f).set (gMaster, 0.879f);
    D ("Cowbell Evolved", tPulse, 0.1f, 0.5f, 0.3f, 0, 0.05f).still (srcEnv2).set (aOct, 2).osc (B, tPulse, 0.15f, 0.5f, 2, 7).tight (B).set (bFine, 22).filter (band12, 1100, 0.45f, 0.4f, 0.5f).macro (2, "Evolve", { { aWarp, 0.7f }, { fCutoff, 0.15f }, { bSemi, -0.12f } }).warp (A, wRm, 0.05f).comp (-20, 2, 10, 1).set (gMaster, 0.626f);
    D ("Reversed Impact", tSineSaw, 0.5f, 0.7f, 0.05f, 0, 0.3f).still (srcEnv2).uni (A, 7, 0.4f).noise (pink, 0.7f, 0.5f).env (1, 0.9f, 0.06f, 0, 0.05f, 0, 0.9f).env (2, 0.9f, 0.05f, 0, 0.05f, 0, 0.8f).filter (low24, 250, 0.2f, 0.3f).mod (srcEnv2, fCutoff, 0.5f).macro (1, "Length", { { e1Attack, 0.15f }, { e2Attack, 0.15f } }).macro (2, "Suction", { { fReso, 0.5f }, { nLevel, -0.35f } }).set (gMaster, 0.702f);
}
}
