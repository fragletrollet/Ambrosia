// Factory sounds: each lists only what differs from the default sound.
#pragma once
#include "core/params.h"
#include "core/pattern.h"
namespace xxl {
struct Setting { short param; float value; };
struct Preset { const char* name; Setting set[36]; };   // ends at param < 0
extern const Preset kPresets[];
extern const int kNumPresets;
void LoadPreset(int index, float* params);               // one part and the effects, kNumOld values
// The next two work on all parameters in the music program's order.
void LoadSound(int index, int part, float* host);          // effects only change with part 1
void PutSound(const float* sound, int part, float* host);  // the same from kNumSound values, see SoundParam
extern const int kNumSetups;                               // sounds and patterns for several parts, 0 = nothing
const char* SetupName(int index);
void LoadSetup(int index, float* host, Bank* bank);
}
