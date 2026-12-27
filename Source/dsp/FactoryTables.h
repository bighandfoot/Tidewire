#pragma once
// Factory wavetables. The order is saved in projects: only ever append. The last text says what the table does from first to last frame.
#define TW_TABLES(X) \
 X(tSineSaw,    "Sine to Saw",    "Basic",    "harmonics fade in from a pure sine to a full saw") \
 X(tFour,       "Four Corners",   "Basic",    "sine, triangle, saw, square, with smooth morphs between") \
 X(tPulse,      "Pulse Width",    "Basic",    "square narrowing to a thin pulse") \
 X(tClimb,      "Harmonic Climb", "Basic",    "one strong harmonic walking up the series over a quiet fundamental") \
 X(tOddEven,    "Odd to Even",    "Basic",    "odd harmonics only, to even harmonics plus fundamental") \
 X(tOctaves,    "Octave Stack",   "Basic",    "octave partials added one after another") \
 X(tFifths,     "Fifth Stack",    "Basic",    "saw-like partials with growing fifths and twelfths") \
 X(tOrgan,      "Drawbars",       "Basic",    "organ registrations from mellow to full") \
 X(tFmSoft,     "Soft FM",        "Digital",  "1:1 FM, index 0 to about 3") \
 X(tFmHard,     "Hard FM",        "Digital",  "1:2 and 1:3 FM, high index") \
 X(tFmGlass,    "Glass Ratio",    "Digital",  "1:7 FM, clear and bell-like, rising index") \
 X(tSteps,      "Step Down",      "Digital",  "sine losing bit depth down to a square") \
 X(tFold,       "Fold",           "Digital",  "sine through a wavefolder, rising drive") \
 X(tCrease,     "Crease",         "Digital",  "triangle through an asymmetric folder") \
 X(tPhaseBend,  "Phase Bend",     "Digital",  "phase-distorted cosine, dull to sharp") \
 X(tSyncSaw,    "Sync Sweep",     "Digital",  "hard-synced saw, ratio 1 to 6") \
 X(tSyncSine,   "Sync Round",     "Digital",  "windowed synced sine, ratio 1 to 10") \
 X(tLogic,      "Logic",          "Digital",  "bitwise combinations of two ramps, stepped and buzzy") \
 X(tRing,       "Ring Ladder",    "Digital",  "sine ring-modulated by integer partners") \
 X(tVowels,     "Open Vowels",    "Vocal",    "pulse through formants A, E, I, O, U") \
 X(tThroat,     "Low Throat",     "Vocal",    "dark, strong low formants, U to A") \
 X(tChoir,      "Small Choir",    "Vocal",    "softer, breathier vowels, high formants") \
 X(tTalker,     "Talker",         "Vocal",    "rapidly alternating vowels, meant for LFO scanning") \
 X(tFormant,    "Formant Sweep",  "Vocal",    "one resonant peak sweeping up over a saw") \
 X(tGrit,       "Grit Mouth",     "Growl",    "FM plus moving formants, aggressive middle") \
 X(tEngine,     "Engine Room",    "Growl",    "low clustered harmonics with beating notches") \
 X(tRubber,     "Rubber",         "Growl",    "folded sine with a sliding formant") \
 X(tReese,      "Drift Bass",     "Growl",    "saw with slowly rotating partial phases and moving notches") \
 X(tHull,       "Deep Hull",      "Growl",    "strong fundamental, sparse metallic upper partials growing in") \
 X(tSiren,      "Siren Teeth",    "Growl",    "bright synced formants, screaming at the end") \
 X(tComb,       "Comb Teeth",     "Spectral", "saw through a comb whose spacing widens") \
 X(tNotch,      "Moving Notch",   "Spectral", "saw with two notches crossing") \
 X(tBand,       "Band Sweep",     "Spectral", "narrow band of harmonics sweeping up") \
 X(tSheet,      "Metal Sheet",    "Spectral", "sparse prime-numbered partials, clangy") \
 X(tScatter,    "Scatter",        "Spectral", "seeded random spectra morphing into each other") \
 X(tTilt,       "Dark to Light",  "Spectral", "spectral slope from steep to flat") \
 X(tStretch,    "Stretch",        "Spectral", "partials spreading apart up the series") \
 X(tString,     "String Decay",   "Natural",  "plucked string, bright attack to dull tail") \
 X(tReed,       "Reed",           "Natural",  "hollow odd-harmonic reed, soft to hard blown") \
 X(tBrass,      "Brass Swell",    "Natural",  "brass-like brightness growing with level") \
 X(tBell,       "Bell Hum",       "Natural",  "bell partials, strike to hum") \
 X(tPipe,       "Breath Pipe",    "Natural",  "flute-like, nearly pure to overblown") \
 X(tStruck,     "Struck",         "Natural",  "hammered string with strike-point notches, hard to soft")

namespace tw
{
enum TableId : int {
#define X(id, name, category, what) id,
    TW_TABLES(X)
#undef X
    NumTables
};
}
