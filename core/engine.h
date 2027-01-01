// The whole instrument: 16 voices shared by 8 parts, sequencers, buses, effects and output equaliser. 48 kHz inside.
#pragma once
#include <cstdint>
#include <memory>

#include "core/effects.h"
#include "core/zeroed.h"
#include "core/sequencer.h"
#include "core/voice.h"
#include "model/analog.h"

namespace xxl {

class Engine : private NoteSink {
 public:
  Engine();
  void Init();
  void Set(int host_index, float value);           // any parameter of any part
  float Get(int host_index) const;
  float* params(int part) { part_[part].planned = false; return part_[part].params; }      // ask again for every change
  void Midi(const uint8_t* data, int size);
  // The song position of the music program. valid = false: there is none, the sequencer uses its own clock.
  void SetHost(bool valid, float bpm, double beats, bool playing);
  void Render(float* left, float* right);          // kBlock samples
  // The two halves of Render that the controller of the instrument needs: it makes no sound. Every 250 microseconds
  // Control, then MoveEffects, which leaves the effects and the master EQ as they are to be in params(0) until Done.
  void Control();
  int MoveEffects();                               // returns who plays SEED: -1 = nobody, otherwise 0 or 1
  void Done();
  void AllNotesOff();

  int SoundingMask() const;                        // bit n = voice n+1, for the panel's lights
  int position(int part) const { return part_[part].sequencer.position(); }
  int buttons() const { return buttons_; }         // what the sequencers press: bit 0 SEED, bit 1 FREEZE
  int last_key() const { return last_key_; }       // key + 128 * a counter, for step recording

 private:
  // The knobs for which a step has its own value, worked out when the step comes.
  enum { kMaxLocks = 16 };
  struct Locks { int count; struct { short param; float value; } at[kMaxLocks]; };
  struct Key { int id; float pitch; };
  struct Part {
    float params[NUM_PARAMS];                      // shared parameters are used from part 1 only
    Shared shared; bool planned;                   // false: shared.matrix is out of date
    Key stack[64]; int stack_size;                 // held keys, for mono and unison
    int keys[64]; int num_keys; float newest;      // keys down on the keyboard, for the sequencer
    float last_note; bool pedal;
    int mode, last, first, count;                  // voices first..first+count-1
    Sequencer sequencer;
    Locks live; bool entered, played;              // of the step that plays now
    StepOffsets add;                               // from the matrix
    float keys_chance;                             // KEYS_CHANCE with its modulation
    struct Saved { short param; float value; } saved[kNumSlots + kMaxLocks]; int num_saved;      // knobs the matrix has moved for this block
    struct Repeat { int id, left; float pitch, velocity; double wait, gap; } repeat[8];      // played notes that roll
  };
  int SeqOn(int part, int offset, int key, float pitch, float shift, float velocity) override;
  void SeqOff(int part, int key) override { NoteOff(part, key); }
  void SeqStep(int part, int step, bool branch) override;
  void Move(int part);             // the matrix on what belongs to the whole part
  void Restore(int part);
  int MoveShared(float* saved);    // and on the effects and the master EQ, from all parts together
  float Value(int part, int source) const;
  void Repeats(int part, double span);
  void KeyDown(int part, int note, float velocity);
  void KeyUp(int part, int note);
  void Control(int part, int status, int a, int b);
  void NoteOn(int part, int id, float pitch, float velocity);
  void NoteOff(int part, int id);
  void PartOff(int part);
  void Start(int part, int v, Key key, float velocity, bool legato, float detune);
  int Allocate(const Part& p) const;
  void ShareVoices();
  bool Own() const { return !host_ || part_[0].params[SEQ_CLOCK] > .5f; }

  Zeroed<Part> part_;
  bool run_; double span_; float knobs_[EQ_ON - FX_DENSITY];
  Zeroed<Voice> voice_;
  Zeroed<AnalogVoice> analog_;
  Zeroed<Effects> effects_;
  OutputEq eq_;
  int owner_[kNumVoices];         // the part a voice plays for
  int key_[kNumVoices];           // which key it plays
  Locks lock_[kNumVoices];        // what a note of the sequencer has got from its step, for as long as it sounds. Played notes follow the step
  bool held_[kNumVoices];         // released, but the pedal is down
  uint32_t age_[kNumVoices], clock_;
  float volume_, level_[kNumVoices], send_[kNumVoices];
  int last_key_, buttons_;
  bool host_, host_playing_; float host_bpm_; double host_beats_, own_beats_;
};

}  // namespace xxl
