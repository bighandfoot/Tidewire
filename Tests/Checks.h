#pragma once
#include <cstdio>
extern int failures; // each Check*.cpp reports through this; TestMain returns non-zero if any failed
inline void check (bool ok, const char* what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what); if (! ok) ++failures; }
void checkOscillators(); // CheckOscillators.cpp
void checkEffects();     // CheckEffects.cpp: filter, envelopes, LFOs, effects
void checkOutput();      // CheckOutput.cpp: output ceiling, smooth pitch modulation, LFO rise
void checkEngine();      // CheckEngine.cpp: voices, MIDI, modulation, presets
