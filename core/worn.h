// The fourth TYPE: worn things in groups. The first two groups, OLD RECORD and OLD JUNK, are only kept for songs that use them: the TYPE button
// steps through kShown. To bring one back, add it there. FX_PROGRAM is the group, FX_QUALITY the kind in it. RECORD: old records, where
// the dirt comes round with every turn and pushes the music. JUNK: machines that are nearly broken. BENT: whole chords out of shape.
// TAPE: recorded first, and then played at any speed.
#pragma once
#include "core/effect.h"

namespace xxl {

namespace worn {
enum { RECORDS, JUNKS, BENTS, REELS, WRECKS, ROUGHS, ECHOES, kNumGroups };
enum { kNumKinds = 4, kNumShown = 5 };
extern const int kShown[kNumShown];
int After(int group);                                // the next one of kShown, -1 after the last
int Kinds(int group);                                // how many kinds it has
inline bool Turns(int group) { return group == RECORDS || group == ROUGHS; }
extern const char* const kGroupNames[kNumGroups];
extern const char* const kKindNames[kNumGroups][kNumKinds];
int Group(const float* p);
int Kind(const float* p);
// What the knobs mean. At their defaults each kind is as it was made.
float Amount(const float* p);                        // DENSITY: dirt, wear or bend, 0..1
float Wobble(const float* p);                        // TIME: 0..1
float Size(const float* p);                          // SIZE: of the dirt 0..1; how long faults last or how slow bends are, 1 = as made
float Shape(const float* p);                         // SHAPE: age 0..1; how hard it is driven, or how long the cloud rings, 1 = as made
float Semitones(const float* p);                     // PITCH
float Dirt(const float* p);                          // FEEDBACK: how hard dirt hits the music, the noise, or the distortion, 0..1
float Space(const float* p);                         // REVERB: wooden box, horn or cloud, 0..1
float LoopSeconds(const float* p);                   // TAPE, LOOP: from SIZE
float Noise(const float* p);                         // the four of the display page. Hiss of a record, 1 = as made
float Tone(const float* p);                          // dB, treble up and bass down, or the other way
float StopSeconds(const float* p);                   // the brake of a record
float Shiver(const float* p);                        // the quick wobble of a record, 1 = as made
// ECHO: see core/worn/echo.h. SHIFT, TUNED and CROWD read the same knobs, each in its own way. In core/echo.cc.
enum { ECHO_SHIFT, ECHO_TUNED, ECHO_CROWD, kNumEchoes };
const int kNumBeats = 15;
float EchoHz(const float* p);                        // PITCH, and FINE: -1000 to 1000 Hz, in even steps for the ear, from 0.05 Hz
float EchoNote(const float* p);                      // TUNED: semitones from the notes that are played
bool EchoSynced(const float* p);
int EchoBeat(const float* p);                        // which of the lengths, 0 is none at all
extern const char* const kBeatNames[kNumBeats];
float EchoSeconds(const float* p, float bpm);
float EchoBack(const float* p);                      // FEEDBACK: 1 and above goes on by itself
float EchoRing(const float* p);                      // TUNED: seconds until it is 60 dB down; below 0: it goes on by itself
float EchoDrive(const float* p);                     // 1 as made
float EchoLowCut(const float* p);
float EchoHighCut(const float* p);
float EchoPeak(const float* p);                      // TUNED: times the note
float EchoPeakDb(const float* p);                    // in a tenth of a second
float EchoHeads(const float* p);                     // CROWD
float EchoSlope(const float* p);                     // -1 the first are the loudest, 1 the last
float EchoMelt(const float* p);                      // CROWD: 0..1, echoes dissolve
float EchoCents(const float* p);                     // CROWD: how much too high and too low
float EchoBite(const float* p);                      // TUNED: 0..1
bool EchoHollow(const float* p);                     // TUNED: closed at one end, only every other overtone
float EchoSides(const float* p);                     // SHIFT: -1 both ways at once, 0 one side up and the other down, 1 the same way
float EchoRoom(const float* p);
}  // namespace worn

class Worn {
 public:
  Worn();
  ~Worn();
  Worn(const Worn&) = delete;
  Worn& operator=(const Worn&) = delete;
  Effect* at(int group) { return &one_[group]; }
  void Heard(float note);                            // for TUNED: a note whose sound goes to the effect has started
  void Tempo(float bpm);
  struct State;
 private:
  struct One : public Effect {                       // they share their memory: one of them plays at a time
    State* s; int group;
    void Reset() override;
    void Process(const float* p, int played, float* l, float* r, int size) override;
  } one_[worn::kNumGroups];
  State* s_;
};

}  // namespace xxl
