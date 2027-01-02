// The digital half of one voice, as it would run on a voice card:
// two Plaits oscillators, multiplication at double rate, EQ, envelopes, modulators,
// the Streams functions and the control values for the analog half.
// 48 kHz, blocks of 12 samples, no memory allocation and no plugin code.
#pragma once
#include <cstdint>

#include "core/body.h"
#include "core/bow.h"
#include "core/modulation.h"
#include "core/motion.h"
#include "core/params.h"
#include "core/piano.h"
#include "core/radio.h"
#include "core/shoal.h"
#include "core/crumple.h"
#include "core/dry_mix.h"
#include "core/gate.h"
#include "core/vactrol.h"
#include "core/voice_filter.h"
#include "core/twice.h"
#include "core/wavetable.h"
#include "plaits/dsp/voice.h"
#include "stmlib/dsp/filter.h"
#include "streams/processor.h"

namespace xxl {

// Half-band filters working on blocks, for multiplication at 96 kHz.
struct Upsampler {
  float z[15 + kBlock];
  void Init();
  void Process(const float* in, float* even, float* odd);
  void Skip(const float* in);      // keeps the memory up to date without the work
};
struct Downsampler {
  float a[15 + kBlock], b[15 + kBlock];
  void Init();
  float* even() { return a + 15; }
  float* odd() { return b + 15; }
  void Process(float* out);
};

// What the whole part shares.
// The matrix of a part, worked out when one of its slots has changed: only the slots in use, and each knob they move once.
struct MatrixPlan {
  struct Row { short slot, source, param; bool curved; float amount, depth; } row[kNumSlots];
  struct Knob { short param; bool limit; float min, max; } knob[kNumSlots];
  Row shared[kNumSlots];             // those that move what exists once: see Engine::Move
  // The knobs of the part that `shared` moves, each once, with what InRange needs. at: for each row its knob here, or -1.
  struct Moved { short param; bool round; float min, top; } moved[kNumSlots];
  signed char at[kNumSlots];
  int rows, knobs, num_shared, num_moved;
  // Lines that move the depth of another line stand behind the others, in row or in shared, where that other one is. Their param is
  // its slot. They are in the order to work them out: the far end of a chain first. A chain that bites its own tail reaches nothing, and is left out.
  int deep, deep_shared;
  uint32_t used;                     // bit n = slot n+1
  void Make(const float* params);    // all parameters of the part
};

struct Shared {
  float bend;       // semitones
  float wheel, pressure;
  float tempo;      // BPM
  double beats;     // song position in quarter notes
  bool playing;
  MatrixPlan matrix;
  const float* sequencer = nullptr;  // kNumSeqSources values, or null
  const WaveSet* waves = nullptr;    // for the clean wavetable oscillator. Null: the one of Plaits plays
  const float (*radio)[kBlock] = nullptr;      // what the two radios play now. Null: nothing
  const PianoSet* piano = nullptr;   // the recordings of PIANO. Null: it is silent
  const Tape* tape = nullptr;
  const float* audio_in = nullptr;   // kBlock samples, +/-1, for SRC_AUDIO_IN. Null: silence.
  float climb[4] = { 0 };            // the first: where CLIMB is, 0..1. One place for the whole part, or every note would begin on a stair of its own. The second: the lamp of UNI-VIBE. Four, see Voice::wish_
};

// Everything that leaves the processor: audio converter, multiplier converter and control voltages.
struct ToAnalog {
  float audio[kBlock];   // +/-1 = full scale
  float post[kBlock];    // four-quadrant multiplier, -1..1
  float cutoff;          // Hz
  float resonance, drive, fold, mode, dry;   // 0..1
  float left, right;     // VCA gains, linear
  float send;            // 0..1
};

// Delay line whose delay follows another signal: frequency modulation at audio rate for any oscillator model.
// Like the Doppler effect. For a sine it is exactly the phase modulation of a DX7.
struct Warp2x {
  enum { SIZE = 85 * kBlock };        // a block never crosses the end
  float line[SIZE + 3];             // the first three are repeated after the end
  int head;
  float centre, depth, step_centre, step_depth;     // in samples
  void Init();
  void Write(const float* in);
  void Target(float goal, bool jump);               // the largest delay change, from FmDepth
  bool active() const { return centre > 0; }
  void Render(const float* modulator, float* out);  // 2 * kBlock samples at 96 kHz
};

// The same for Voice::Clean: the line has 96,000 samples a second, and is read 192,000 times a second.
// While there is no FM it only keeps what came in, so that it can start without a jump.
struct Warp4x {
  enum { N = 2 * kBlock, SIZE = 86 * N, KEEP = N + 30 };
  float line[SIZE + 3];
  float past[KEEP + N];             // what came in, before this block and in it
  float even[15 + N], odd[15 + N];  // what was read, for the way back to 96 kHz
  int head;
  float centre, depth, step_centre, step_depth, at;      // in samples of the line
  void Init();
  void In(const float* in);                         // N samples
  void Target(float goal, bool jump);
  void Begin(bool running);                         // after In. running: the block before was read too
  float Next(float modulator);                      // 2 * N times
  void End(const float* got, float* out);           // what Next gave, as N samples
  const float* late() const { return past + KEEP - N; }      // the input of the block before: as late as what Next and End give
 private:
  void Write(const float* in);                      // from `in`, which has 30 samples in front of it
};

class Voice {
 public:
  void Init(int index);
  // layers: what the note starts. 1 = envelope 1 and the trigger of the oscillators, 2 = envelope 2, 4 = envelope 3 and the modulators.
  void NoteOn(float note, float velocity, bool legato, float glide_from, float detune, int layers = 7);
  void Fire(int layers) { fire_ |= layers; gate_ = true; quiet_ = 0; }      // the same without a new note, if it still sounds
  void NoteOff() { gate_ = false; }
  void OwnDepths(uint32_t slots) { own_depths_ = slots; }      // lines of the matrix whose depth is that of a step, before Render
  void Kill() { active_ = gate_ = false; }
  void Own(const float* o) { own_pan_ = o[0]; own_tune_ = o[1]; own_octaves_ = 2 * o[2]; }      // PAN, TUNE and CUTOFF of this voice, before Render
  void Render(const float* p, const Shared& s, ToAnalog* out);
  void IdleModulators(const float* p, const Shared& s);    // keeps free-running modulators in step

  bool active() const { return active_; }
  bool gate() const { return gate_; }
  float note() const { return note_; }
  float NoteHz() const;
  float level() const { return level_; }
  float source(int i) const { return source_[i]; }
  const RadioWish& wish(int o) const { return wish_[o]; }      // what oscillator o wanted of a radio in the last block

 private:
  void Envelopes(const float* p, int rising);      // one bit for each
  void Modulators(const float* p, const float* late, const Shared& s, bool rising);      // late: where AMP_VACTROL is
  void Move(int m, int type, const float* p, int from, const Shared& s, bool rising);      // one that is not a wave
  void Matrix(const MatrixPlan& m);
  void Deepen(const MatrixPlan& m);
  void Jump(const MatrixPlan& m);      // to the depths of a step
  void Oscillator(int o, const float* p, bool clean, bool twice, const Shared& s, float* x);
  void Vactrol(const float* p, const Shared& s, bool hit, float* const mix[2]);
  void Cells(int on, const float* p, const Shared& s, bool hit, float* const mix[2]);      // the second one
  void Shake(const float* p, float bend, bool hit, float* x);      // BODY
  bool Listen(int o, const float* p, const Shared& s, float* x);      // to a radio, or a piano
  void Play(int o, const float* p, const Shared& s);
  void Swim(int o, const float* p, const Shared& s);      // SHOAL
  void Plaits(int o, const TwicePatch& p, float* x, int n);
  void Clean(const float* p, const Shared& s, float x[2][kBlock]);
  void Modulate(const float* p, const Shared& s, float x[2][kBlock]);
  void Equalize(const float* gain, const float* bands, float* x);

  int index_;
  bool active_, gate_, trigger_;
  int fire_;                 // the layers that start in the next block
  float note_, target_, velocity_, detune_, random_, level_;
  float own_pan_ = 0, own_tune_ = 0, own_octaves_ = 0;
  int quiet_;
  float drift_[2], drift_target_[2];

  float source_[SRC_AUDIO_IN + 1];
  float smooth_[kNumOld + 4 + (kLateInside + 1 + 3) / 4 * 4];      // the last one is FILTER_DRY
  float depth_[kNumSlots]; uint32_t slots_, own_depths_ = 0, had_depths_ = 0;
  Crumple crumple_;
  bool first_;

  plaits::Voice osc_[2];
  alignas(8) char ram_[2][65536];
  int engine_[2];
  // The cleaner way, when MODELS is CLEAN.
  Twice twice_[2];
  TwicePatch todo_[2];       // what Oscillator leaves for Clean to make
  enum Made : char { BY_NONE, BY_PLAITS, BY_TWICE, BY_WAVES } made_[2];      // what made the oscillator in the last block
  Warp4x fine_[2];
  bool was_clean_, fine_on_;
  float fine_last_[2][4];    // the last four of 192,000
  WaveOsc wave_[2];          // the clean wavetable oscillators
  WaveKnobs wave_knobs_[2];
  bool clean_[2];            // they play instead of Plaits
  Upsampler up_[3];          // A, B, audio input
  Downsampler down_, down_post_;
  Warp2x warp_[2];
  float last_[2][2];         // the last two outputs, for FM in both directions
  float fast_[3][2 * kBlock];         // A, B and audio input at 96 kHz
  float mul_[3], mul_audio_[3];
  float post_;

  Envelope envelope_[3];
  Modulator lfo_[2];

  streams::Processor streams_;
  int amp_type_;
  float slow_;           // 31.25 kHz clock for Stages and Streams
  float gain_, brightness_;
  float eq_state_[4][2];
  struct Band { float gain, f, q, a1, a2, a3, m0, m1, m2; } eq_[4];   // worked out again only when a knob has moved
  // Last, and a multiple of 16 bytes, so that the rest stays where it was: -ffast-math rounds by how the memory is aligned, and
  // old songs are to sound the same to the last bit.
  alignas(16) RadioWish wish_[2];        // radio 0: it plays a model
  Piano piano_[2]; float played_[2][kBlock];      // the same for PIANO, of which every note has its own
  const float* heard_[2];                // what its radio or its piano plays, as far as it has not been used
  alignas(16) float radio_[kRadioSize];  // the knobs of RADIO
  alignas(16) VactrolFilter vactrol_;
  int vactrol_on_;                       // what it works on, or 0
  float vactrol_gain_;                   // for the amplifier
  alignas(16) Body body_;
  int body_on_;                          // its material, or 0
  Bow bow_;
  alignas(16) VoiceFilter special_;      // TYPE, AMOUNT and MOVE of FILTER
  alignas(16) Shoal shoal_[2];
  alignas(16) Gate cells_;
  DryMix dry_;                           // beside either of them
  alignas(16) Motion motion_[2];         // what MOD 1 and 2 are if they are not a wave
};

}  // namespace xxl
