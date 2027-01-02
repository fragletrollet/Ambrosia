// Factory setups with two ends, for FRAME and the mod wheel. They stand in the list of setups after the others, see LoadSetup.
#pragma once
#include "core/frames.h"
#include "core/pattern.h"

namespace xxl {
extern const int kNumMorphs;
const char* MorphName(int index);
int MorphStations(int index);      // the list of stations it was made with, see SetupStations
bool LoadMorph(int index, float* host, Bank* bank, There* there);      // there: may be null. false: a line that makes no sense
}
