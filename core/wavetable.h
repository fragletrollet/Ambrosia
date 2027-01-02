// A clean wavetable oscillator: 8 x 8 waves of 256 samples, in the file format of the E370 and WaveEdit.
// Each wave is kept in seven copies, one per octave of pitch, each with only the harmonics that fit. They are read at 96 kHz
// with an eight-point windowed sinc, and at 192 kHz while another oscillator modulates the pitch.
// No memory allocation and no plugin code.
#pragma once
#include <cstddef>
#include <cstdint>

#include "core/modulation.h"
#include "plaits/dsp/envelope.h"
#include "stmlib/dsp/filter.h"

namespace xxl {

namespace wave {
const int kSide = 8, kWaves = kSide * kSide, kRaw = 256;       // a file: 64 waves of 256 samples
const int kFileSamples = kWaves * kRaw;
const int kLevels = 7, kTaps = 8, kPhases = 256;
constexpr int SizeOf(int level) { return level > 5 ? 16 : 512 >> level; }      // four samples for each period of the highest harmonic
constexpr int OffsetOf(int level) { return level ? OffsetOf(level - 1) + SizeOf(level - 1) + kTaps - 1 : 0; }
const int kStride = OffsetOf(kLevels);                         // of one wave with all its copies
const int kBankSize = kWaves * kStride;                        // 68,672 numbers of 16 bits

void Startup();                                                // works out the tables, once, before anything else here
// A WAV file with one channel, 16 bits and 16,384 samples. The sample rate in it means nothing. false: something else.
bool ReadFile(const uint8_t* data, size_t size, int16_t* raw);
void WriteFile(const int16_t* raw, uint8_t* data);             // kFileBytes
const int kFileBytes = 44 + 2 * kFileSamples;
// Makes the copies. Not for the audio thread: about 20 million multiplications.
void Expand(const int16_t* raw, int16_t* bank);
}  // namespace wave

// The banks that HARMONICS goes through, from left to right. Each stands still over half of its stretch of the knob and
// fades into the next one over the other half.
struct WaveSet {
  enum { kMax = 8 };
  const int16_t* bank[kMax];
  int count = 0;
  int version = 0;                                             // another number when a bank is replaced: smooths the change
  float Place(float harmonics) const;                          // 0 to count - 1
};

// What an oscillator is to do in the next block.
struct WaveKnobs {
  float note;                    // 69 = 440 Hz
  float place, x, y;             // x and y: 0..1
  float x_depth, y_depth;        // of x_audio and y_audio
  const float *x_audio, *y_audio;      // 2 * kBlock samples at 96 kHz, or null
  float sub;                     // from the wave to a sine one octave lower
  bool ping;                     // through Plaits' low-pass gate, with trigger, decay and colour
  bool trigger;
  float decay, colour;
};

class WaveOsc {
 public:
  void Init();
  void Restart() { first_ = true; }                            // the next block starts where its knobs are
  // Once for each block, then either Render or, when two oscillators wait for each other, Next for every sample.
  // fm: how far the phase moves for a modulator of 1, in periods. Zero: no FM.
  void Start(const WaveSet& set, const WaveKnobs& k, float fm);
  bool modulated() const { return modulated_; }
  void Render(const float* modulator, float* out);             // 2 * kBlock samples at 96 kHz. modulator may be null
  float Next(float modulator);
  void EndNext(float* out) { Finish(out, 2); }                 // finishes what Next has returned, in place

 private:
  struct Path { uint32_t phase; float f, f_step; const float *shift, *tx, *ty; };
  template<bool two> __attribute__((noinline)) void Run(const Path& p, float* out, int n);
  void Run(const Path& p, float* out, int n) { read_.two ? Run<true>(p, out, n) : Run<false>(p, out, n); }
  void Finish(float* out, int mode);

  uint32_t phase_, sub_phase_;
  float f_, f_step_, f_goal_;    // periods per sample at 96 kHz
  bool first_, modulated_;
  float x_, y_, held_, shift_;
  float tx_[2 * kBlock], ty_[2 * kBlock];
  float knob_x_, knob_y_, place_;
  struct { const int16_t *a, *b; bool two; float fade, step; } read_;
  float fm_, fm_step_, fm_goal_;
  int version_;
  int mode_, at_;                // how the last block was made, and where Next is
  float sub_, sub_goal_;
  float last_, jump_;            // smooths the step between two ways of making the sound
  float up_[15 + 2 * kBlock], even_[15 + 2 * kBlock], odd_[15 + 2 * kBlock];
  bool ping_, high_;             // the low-pass gate
  float decay_, colour_, gate_gain_;
  plaits::LPGEnvelope gate_;
  stmlib::Svf filter_;
};

}  // namespace xxl
