// Factory sounds: each lists only what differs from the default sound.
#pragma once
#include "core/params.h"
#include "core/pattern.h"
namespace xxl {
struct Setting { short param; float value; };
struct Preset { const char* name; Setting set[64]; };   // ends at param < 0
extern const Preset kPresets[];
extern const int kNumPresets;
// What the lists in the window show. A sound that is left out keeps its place above, since setups and tests count on the places.
int NumListed();
int Listed(int place);                                    // the place in kPresets
void LoadListed(int place, int part, float* host);        // as LoadSound, and SOUND LEVEL brings it to the others
int StationsOfListed(int place, int part, float* host);   // after LoadListed: a sound made with an older dial, whose static and neighbours it needs, gets its station there. The list it was made with
// The list is made of collections, one after the other.
extern const int kNumWorlds;
const char* WorldName(int world);
int WorldFirst(int world);                                // its first place in the list. kNumWorlds: the end
int WorldOf(int place);
void LoadPreset(int index, float* params);               // one part and the effects, kNumOld values
// The next two work on all parameters in the music program's order.
void LoadSound(int index, int part, float* host);          // effects only change with part 1
void PutSound(const float* sound, int part, float* host);  // the same from kNumSound values, see SoundParam
int NumSetups();                                          // sounds and patterns for several parts, 0 = nothing
const char* SetupName(int index);
struct There;
void LoadSetup(int index, float* host, Bank* bank, There* there = nullptr);      // there: the other end of FRAME, empty if it has none
int SetupStations(int index);                           // the list of stations it was made with: SET_ALL, SET_44, SET_46 or SET_53
}
