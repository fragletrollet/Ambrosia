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
  void AllNotesOff();

  int SoundingMask() const;                        // bit n = voice n+1, for the panel's lights
  int position(int part) const { return part_[part].sequencer.position(); }
  int last_key() const { return last_key_; }       // key + 128 * a counter, for step recording

 private:
  struct Key { int id; float pitch; };
  struct Part {
    float params[NUM_PARAMS];                      // shared parameters are used from part 1 only
    Shared shared; bool planned;                   // false: shared.matrix is out of date
    Key stack[64]; int stack_size;                 // held keys, for mono and unison
    int keys[64]; int num_keys; float newest;      // keys down on the keyboard, for the sequencer
    float last_note; bool pedal;
    int mode, last, first, count;                  // voices first..first+count-1
    Sequencer sequencer;
  };
  int SeqOn(int part, int offset, int key, float pitch, float velocity) override;
  void SeqOff(int part, int key) override { NoteOff(part, key); }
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
  Zeroed<Voice> voice_;
  Zeroed<AnalogVoice> analog_;
  Zeroed<Effects> effects_;
  OutputEq eq_;
  int owner_[kNumVoices];         // the part a voice plays for
  int key_[kNumVoices];           // which key it plays
  bool held_[kNumVoices];         // released, but the pedal is down
  uint32_t age_[kNumVoices], clock_;
  float volume_, level_[kNumVoices], send_[kNumVoices];
  int last_key_;
  bool host_, host_playing_; float host_bpm_; double host_beats_, own_beats_;
};

}  // namespace xxl
