#include "core/voice.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "stmlib/utils/random.h"

namespace xxl {

using std::max;
using std::min;
using stmlib::GateFlags;
using stmlib::Random;

static inline float Clamp(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }

// ---- double rate -----------------------------------------------------------

static const float h[8] = { 0.31373747f, -0.09309054f, 0.04398898f, -0.02159190f,
                            0.00980408f, -0.00377247f, 0.00106450f, -0.00012586f };
#define SUM8(q) (h[0]*(q[7]+q[8])+h[1]*(q[6]+q[9])+h[2]*(q[5]+q[10])+h[3]*(q[4]+q[11])+ \
    h[4]*(q[3]+q[12])+h[5]*(q[2]+q[13])+h[6]*(q[1]+q[14])+h[7]*(q[0]+q[15]))

// Move the last 15 samples to the front, in two pieces because they overlap.
static inline void Shift(float* z) { memcpy(z, z + kBlock, 4 * kBlock); memcpy(z + kBlock, z + 2 * kBlock, 4 * (15 - kBlock)); }
void Upsampler::Init() { memset(z, 0, sizeof(z)); }
void Upsampler::Process(const float* in, float* even, float* odd) {
  memcpy(z + 15, in, 4 * kBlock);
  const float* q = z;
  for (int i = 0; i < kBlock; ++i, ++q) { even[i] = 2.0f * SUM8(q); odd[i] = q[8]; }
  Shift(z);
}
void Upsampler::Skip(const float* in) {
  std::copy(z + kBlock, z + 15, z);
  std::copy(in, in + kBlock, z + 15 - kBlock);
}
void Downsampler::Init() { memset(a, 0, sizeof(a)); memset(b, 0, sizeof(b)); }
void Downsampler::Process(float* out) {
  const float* q = a;
  for (int i = 0; i < kBlock; ++i, ++q) out[i] = SUM8(q) + 0.5f * b[i + 7];
  Shift(a);
  Shift(b);
}

// ---- audio-rate FM ---------------------------------------------------------

static inline bool IsAudio(int source) { return source == SRC_OSC_A || source == SRC_OSC_B || source == SRC_AUDIO_IN; }
static inline int FastLine(int source) { return source == SRC_AUDIO_IN ? 2 : source - SRC_OSC_A; }

// Knob to delay change in samples. At full depth a sine of full level moves the phase by two whole turns
// (index 12.6). The index is the same for every note, so the sound keeps its character over the keyboard.
// Below about 190 Hz the length of the line limits it.
static float FmDepth(float knob, float note) {
  const float hz = 440.0f * exp2f((note - 69.0f) / 12.0f);
  return Clamp(2.0f * knob * fabsf(knob) * kRate / hz, -495.0f, 495.0f);
}

void Warp2x::Init() { memset(this, 0, sizeof(*this)); }
void Warp2x::Write(const float* in) {
  head += kBlock;
  if (head == SIZE) head = 0;
  memcpy(line + head, in, 4 * kBlock);
  memcpy(line + SIZE, line, 12);
}
void Warp2x::Target(float goal, bool jump) {
  if (jump) { centre = fabsf(goal); depth = goal; step_centre = step_depth = 0; return; }
  // The middle of the line may only move slowly, since that bends the pitch: 2 % is a third of a semitone.
  const float c = Clamp(fabsf(goal), centre - .02f * kBlock, centre + .02f * kBlock);
  const float d = Clamp(depth + .05f * (goal - depth), -c, c);
  step_centre = (c - centre) * (.5f / kBlock);
  step_depth = (d - depth) * (.5f / kBlock);
}
// One reading head. A copy on the stack, so that the inner loop stays in registers.
struct Head {
  const float* line;
  int at;                        // half samples
  float centre, depth, step_centre, step_depth;
  explicit Head(const Warp2x& w) : line(w.line), at(2 * w.head), centre(w.centre), depth(w.depth), step_centre(w.step_centre), step_depth(w.step_depth) { }
  inline float Next(float modulator) {
    centre += step_centre; depth += step_depth;
    // With depth 0 this is as late as the upsampler, so that FM can be switched on without a jump.
    // Counted in half samples: 15 for the even and 14 for the odd ones.
    const int n = at++;
    float d = __builtin_fminf(__builtin_fmaxf(centre + depth * modulator, -5.5f), Warp2x::SIZE - kBlock - 12.0f) + 7.5f;
    if (n & 1) d -= .5f;
    const int whole = int(d);
    const float t = d - whole;
    int k = (n >> 1) - whole - 2;
    if (k < 0) k += Warp2x::SIZE;
    const float* q = line + k;
    const float a = q[3], b = q[2], c = q[1], e = q[0];
    const float c1 = .5f * (c - a), c3 = 1.5f * (b - c) + .5f * (e - a), c2 = a - b + c1 - c3;
    return ((c3 * t + c2) * t + c1) * t + b;
  }
};
void Warp2x::Render(const float* modulator, float* out) {
  Head h(*this);
  for (int i = 0; i < 2 * kBlock; ++i) out[i] = h.Next(modulator[i]);
  centre = h.centre; depth = h.depth;
}

void Warp4x::Init() { memset(this, 0, sizeof(*this)); }
void Warp4x::In(const float* in) {
  memmove(past, past + N, 4 * KEEP);
  memcpy(past + KEEP, in, 4 * N);
}
void Warp4x::Target(float goal, bool jump) {      // as in Warp2x
  if (jump) { centre = fabsf(goal); depth = goal; step_centre = step_depth = 0; return; }
  const float c = Clamp(fabsf(goal), centre - .02f * N, centre + .02f * N);
  const float d = Clamp(depth + .05f * (goal - depth), -c, c);
  step_centre = (c - centre) * (.5f / N);
  step_depth = (d - depth) * (.5f / N);
}
// Nothing above 22 kHz goes into the line: bent by FM it would come back as false tones.
void Warp4x::Write(const float* in) {
  head += N;
  if (head == SIZE) head = 0;
  for (int i = 0; i < N; ++i) {
    const float* q = in - 30 + i;
    line[head + i] = .5f * q[15] + h[0] * (q[14] + q[16]) + h[1] * (q[12] + q[18]) + h[2] * (q[10] + q[20]) + h[3] * (q[8] + q[22])
        + h[4] * (q[6] + q[24]) + h[5] * (q[4] + q[26]) + h[6] * (q[2] + q[28]) + h[7] * (q[0] + q[30]);
  }
  memcpy(line + SIZE, line, 12);
}
inline float Warp4x::Next(float modulator) {
  centre += step_centre; depth += step_depth; at += .5f;
  const float d = __builtin_fminf(__builtin_fmaxf(centre + depth * modulator, 0.0f), SIZE - N - 8.0f) + N + 4 - at;
  const int whole = int(d);
  const float t = d - whole;
  int k = head + N - whole;
  if (k < 0) k += SIZE; else if (k >= SIZE) k -= SIZE;
  const float *q = line + k, a = q[3], b = q[2], c = q[1], e = q[0];
  const float c1 = .5f * (c - a), c3 = 1.5f * (b - c) + .5f * (e - a), c2 = a - b + c1 - c3;
  return ((c3 * t + c2) * t + c1) * t + b;
}
void Warp4x::Begin(bool running) {
  if (!running) {                  // what there would be if it had been read all the time
    const float c = centre, d = depth, sc = step_centre, sd = step_depth;
    centre = depth = step_centre = step_depth = 0;
    Write(past + KEEP - N);
    at = 0;
    for (int i = 0; i < N; ++i) { const float x = Next(0), y = Next(0); if (i >= N - 15) { even[i - N + 15] = x; odd[i - N + 15] = y; } }
    centre = c; depth = d; step_centre = sc; step_depth = sd;
  }
  Write(past + KEEP);
  at = 0;
}
void Warp4x::End(const float* got, float* out) {
  for (int i = 0; i < N; ++i) { even[15 + i] = got[2 * i]; odd[15 + i] = got[2 * i + 1]; }
  for (int i = 0; i < N; ++i) { const float* q = even + i; out[i] = SUM8(q) + .5f * odd[i + 7]; }
  memmove(even, even + N, 60); memmove(odd, odd + N, 60);
}

// ---- envelopes and modulators: core/modulation.cc ---

void Voice::Envelopes(const float* p, int rising) {
  for (int e = 0; e < 3; ++e)
    source_[SRC_ENV1 + e] = envelope_[e].Process(p + ENV1_TYPE + e * kEnvStride, rising >> e & 1, gate_, !gate_ && trigger_, int(slow_), 1.0f);
}

void Voice::Modulators(const float* all, const float* late, const Shared& s, bool rising) {
  for (int m = 0; m < 2; ++m) {
    const float* p = all + MOD1_RATE + m * kModStride;
    if (const int type = int(late[MOD1_TYPE - AMP_VACTROL + m * kMotionStride])) { Move(m, type, p, int(late[MOD1_FROM - AMP_VACTROL + m * kMotionStride]), s, rising); continue; }
    const int sync = int(p[MOD1_SYNC - MOD1_RATE]);
    const float beats = SyncBeats(sync), f = ModHz(p, s.tempo);
    const float ramp = sync ? float(fmod(s.beats, beats) / beats) : 0;
    source_[SRC_MOD1 + m] = lfo_[m].Process(p, f, sync && s.playing ? &ramp : NULL, rising, gate_);
  }
}

#if defined(__GNUC__)
__attribute__((noinline))
#endif
void Voice::Move(int m, int type, const float* p, int from, const Shared& s, bool rising) {
  const int sync = int(p[MOD1_SYNC - MOD1_RATE]); const double place = sync ? s.beats / SyncBeats(sync) : 0;
  const bool hears = from > SRC_OFF && from < NUM_SLOT_SOURCES && from != SRC_MOD1 + m;
  source_[SRC_MOD1 + m] = motion_[m].Process(type, p, MotionHz(type, p, s.tempo), sync && s.playing ? &place : nullptr, s.playing, rising, hears ? &source_[from] : nullptr);
}

void Voice::IdleModulators(const float* p, const Shared& s) { Modulators(p, p + AMP_VACTROL, s, false); for (int m = 0; m < 2; ++m) if (p[MOD1_LEVEL + m] != 1) source_[SRC_MOD1 + m] *= Clamp(p[MOD1_LEVEL + m], 0, 1); }

// ---- voice -----------------------------------------------------------------

void Voice::Init(int index) {
  index_ = index;
  active_ = gate_ = trigger_ = false; fire_ = 0;
  note_ = target_ = 60; velocity_ = detune_ = random_ = level_ = 0;
  own_pan_ = own_tune_ = own_octaves_ = 0;
  quiet_ = 0;
  first_ = true;
  for (int i = 0; i < 2; ++i) {
    memset(ram_[i], 0, sizeof(ram_[i]));
    stmlib::BufferAllocator allocator(ram_[i], sizeof(ram_[i]));
    osc_[i].Init(&allocator);
    up_[i].Init();
    engine_[i] = -1;
    wave_[i].Init(); clean_[i] = false;
    twice_[i].Init(); made_[i] = BY_NONE; fine_[i].Init();
    drift_[i] = drift_target_[i] = 0; wish_[i].radio = 0; piano_[i].Init(0x6b43a9b5u * (2 * index + i + 1)); shoal_[i].Init(0x3c6ef372u * (2 * index + i + 1));
    lfo_[i].Init(); motion_[i].Init(0x100 + 2 * index + i);
  }
  up_[2].Init();
  down_.Init();
  down_post_.Init();
  for (int i = 0; i < 2; ++i) warp_[i].Init();
  was_clean_ = fine_on_ = false; memset(fine_last_, 0, sizeof(fine_last_));
  memset(last_, 0, sizeof(last_));
  memset(fast_, 0, sizeof(fast_));
  memset(mul_audio_, 0, sizeof(mul_audio_));
  memset(source_, 0, sizeof(source_));
  memset(eq_state_, 0, sizeof(eq_state_));
  memset(eq_, 0, sizeof(eq_));
  memset(depth_, 0, sizeof(depth_));
  slots_ = own_depths_ = had_depths_ = 0;
  crumple_.Init(index);
  special_.Init(index);
  memset(mul_, 0, sizeof(mul_));
  post_ = 1;
  for (int i = 0; i < 3; ++i) {
    envelope_[i].Init(3 * index + i + 1);
  }
  streams_.Init(0);
  amp_type_ = 0;
  slow_ = 0; gain_ = 0; brightness_ = 1;
}

void Voice::NoteOn(float note, float velocity, bool legato, float glide_from, float detune, int layers) {
  target_ = note;
  detune_ = detune;
  velocity_ = velocity;
  if (!active_) {
    // Start from silence, but keep the free-running modulators.
    for (int i = 0; i < 3; ++i) envelope_[i].Restart();
    memset(eq_state_, 0, sizeof(eq_state_));
    first_ = true;
    gain_ = 0;
    wish_[0].radio = wish_[1].radio = 0;      // those of another note
    piano_[0].Reset(); piano_[1].Reset(); shoal_[0].Reset(); shoal_[1].Reset();
  }
  note_ = glide_from >= 0 ? glide_from : note;
  if (!legato || !gate_) { fire_ |= layers; random_ = Random::GetFloat() * 2 - 1; }
  gate_ = active_ = true;
  quiet_ = 0;
}

// Plaits' own order: the four banks of the original start with the newer models.
static inline int Engine(int model) { return (model + 8) % 24; }

// Where the spectral AM of FILTER 2 holds back, so that the tone of the note stays. What a radio plays has another pitch than the key.
#if defined(__GNUC__)
__attribute__((noinline))
#endif
float Voice::NoteHz() const { return wish_[0].radio == 1 || wish_[0].radio == 2 || wish_[1].radio == 1 || wish_[1].radio == 2 ? 110.0f : 440 * exp2f((note_ - 69) * (1.0f / 12)); }

static bool NeedsTrigger(int engine) {
  return (engine >= 2 && engine <= 4) || engine >= 19;   // six-operator FM, string, modal, drums
}

// Plaits itself, at 48 kHz. n: 12 samples, or fewer when it is made in pieces.
void Voice::Plaits(int o, const TwicePatch& p, float* x, int n) {
  if (wish_[o].radio) { for (int i = 0; i < n; ++i) x[i] = .8f * heard_[o][i]; heard_[o] += n; return; }      // for Clean, which may ask for it in pieces
  plaits::Patch patch;
  memset(&patch, 0, sizeof(patch));
  patch.note = p.note; patch.harmonics = p.harmonics; patch.timbre = p.timbre; patch.morph = p.morph;
  patch.engine = p.engine; patch.decay = p.decay; patch.lpg_colour = p.colour;
  plaits::Modulations m;
  memset(&m, 0, sizeof(m));
  m.trigger_patched = p.trigger_patched; m.trigger = p.trigger;
  if (made_[o] == BY_TWICE) {      // the other one has played since. Nothing old may ring on
    memset(ram_[o], 0, sizeof(ram_[o]));
    stmlib::BufferAllocator allocator(ram_[o], sizeof(ram_[o]));
    osc_[o].Init(&allocator);
    engine_[o] = -1;
  }
  made_[o] = BY_PLAITS;
  if (p.engine != engine_[o]) {
    // All models share this memory. Six-operator FM adds up whatever the last model left in it.
    // In the firmware this has to be spread over several blocks.
    memset(ram_[o], 0, sizeof(ram_[o]));
    engine_[o] = p.engine;
  }
  if (p.engine == 13) {
    // The wavetable model may look at waves 256 to 263, just past the end of its list, with a weight of zero.
    // The list is at the start of its memory. Give it something valid to read there.
    const int16_t** waves = reinterpret_cast<const int16_t**>(ram_[o]);
    for (int i = 256; i < 272; ++i) waves[i] = plaits::wav_integrated_waves;
  }
  plaits::Voice::Frame f[kBlock];
  osc_[o].Render(patch, m, f, n);
  const float sub = p.sub;
  for (int i = 0; i < n; ++i) x[i] = (f[i].out + sub * (f[i].aux - f[i].out)) * (1.0f / 32768.0f);
}

// If it has the model RADIO: what one of the two radios plays. This note only says what it wants, and the engine asks the one that has the dial. The values take effect
// in the next block. By itself: inside Oscillator it would change how -ffast-math rounds the pitch of the models.
#if defined(__GNUC__)
__attribute__((noinline))
#endif
bool Voice::Listen(int o, const float* all, const Shared& s, float* x) {
  RadioWish& w = wish_[o];
  w.radio = s.radio ? int(radio_[o * kRadioStride]) : 0;
  if (w.radio > kShoal) w.radio = kNumRadios;      // a host may send numbers that are kept for later
  if (!w.radio) return false;
  const float* p = all + OSC_A_TUNE + o * kOscStride;
#define P(name) p[OSC_A_##name - OSC_A_TUNE]
  const float* q = radio_ + o * kRadioStride;      // RADIO, PLAYS, DIAL, KEYS
  const int from = int(P(FM_SRC)); const float fm = P(FM);
  w.knobs.plays = int(q[1]);
  w.dial = q[2] > .5f;
  w.restart = w.knobs.plays != PLAYS_ON && gate_ && fire_ & 1;
  w.knobs.station = P(HARMONICS);
  w.knobs.start = Clamp(P(TIMBRE) + P(TIMBRE_MOD) * source_[int(P(TIMBRE_SRC))], 0, 1);
  w.knobs.tuning = Clamp(P(MORPH) + P(MORPH_MOD) * source_[int(P(MORPH_SRC))], 0, 1);
  w.knobs.speed = s.bend + roundf(P(TUNE)) + P(FINE) + (q[3] > .5f ? note_ - 60 : 0.0f) + (IsAudio(from) ? 0.0f : fm * fabsf(fm) * 48.0f * source_[from]);
  clean_[o] = false;
  if (w.radio == kShoal) { Swim(o, all, s); heard_[o] = played_[o]; }
  else if (w.radio > kNumRadios) { Play(o, all, s); heard_[o] = played_[o]; }
  else heard_[o] = s.radio[w.radio - 1];
  todo_[o].engine = 17;      // one that is made at 48 kHz, by Plaits below
  for (int i = 0; i < kBlock; ++i) x[i] = .8f * heard_[o][i];
  return true;
#undef P
}

// PIANO. HARMONICS is the age of the tape, TIMBRE how bright, MORPH the noise of the keys.
void Voice::Play(int o, const float* all, const Shared& s) {
  const float* p = all + OSC_A_TUNE + o * kOscStride;
#define P(name) p[OSC_A_##name - OSC_A_TUNE]
  const int from = int(P(FM_SRC)); const float fm = P(FM);
  const float tune = s.bend + detune_ + roundf(P(TUNE)) + P(FINE) + .1f * P(DRIFT) * random_ + own_tune_;
  PianoKnobs k;
  k.kind = wish_[o].radio; k.key = target_; k.note = target_ + tune; k.pitch = note_ + tune + (IsAudio(from) ? 0.0f : fm * fabsf(fm) * 48.0f * source_[from]);
  k.age = Clamp(P(HARMONICS), 0, 1);
  k.tone = Clamp(P(TIMBRE) + P(TIMBRE_MOD) * source_[int(P(TIMBRE_SRC))], 0, 1);
  k.wood = Clamp(P(MORPH) + P(MORPH_MOD) * source_[int(P(MORPH_SRC))], 0, 1);
  k.velocity = velocity_; k.strike = gate_ && fire_ & 1; k.gate = gate_;
  piano_[o].Process(s.piano, s.tape, k, played_[o]);
#undef P
}

// SHOAL. HARMONICS is the chord, TIMBRE the low pass, MORPH how far the sines gather.
void Voice::Swim(int o, const float* all, const Shared& s) {
  const float* p = all + OSC_A_TUNE + o * kOscStride;
#define P(name) p[OSC_A_##name - OSC_A_TUNE]
  const int from = int(P(FM_SRC)); const float fm = P(FM);
  if (Random::GetFloat() < .0003f) drift_target_[o] = Random::GetFloat() * 2 - 1;
  drift_[o] += .0005f * (drift_target_[o] - drift_[o]);
  ShoalKnobs k;
  k.note = note_ + s.bend + detune_ + roundf(P(TUNE)) + P(FINE) + .3f * P(DRIFT) * drift_[o] + own_tune_ + (IsAudio(from) ? 0.0f : fm * fabsf(fm) * 48.0f * source_[from]);
  k.chord = Clamp(P(HARMONICS), 0, 1);
  k.cut = Clamp(P(TIMBRE) + P(TIMBRE_MOD) * source_[int(P(TIMBRE_SRC))], 0, 1);
  k.gather = Clamp(P(MORPH) + P(MORPH_MOD) * source_[int(P(MORPH_SRC))], 0, 1);
  k.water = Clamp(P(DECAY), 0, 1); k.flow = Clamp(P(COLOUR), 0, 1);
  k.velocity = velocity_; k.strike = gate_ && fire_ & 1;
  shoal_[o].Process(k, played_[o]);
#undef P
}

// twice: leave it to Clean.
void Voice::Oscillator(int o, const float* all, bool clean, bool twice, const Shared& s, float* x) {
  const float* p = all + OSC_A_TUNE + o * kOscStride;
#define P(name) p[OSC_A_##name - OSC_A_TUNE]
  // Slow random drift, different in every voice.
  if (Random::GetFloat() < .0003f) drift_target_[o] = Random::GetFloat() * 2 - 1;
  drift_[o] += .0005f * (drift_target_[o] - drift_[o]);
  const float fm = P(FM);
  TwicePatch patch;
  // Plaits is tuned for the 47872 Hz its converter really runs at.
  patch.note = -.0461f + note_ + s.bend + detune_ + roundf(P(TUNE)) + P(FINE) + .3f * P(DRIFT) * drift_[o]
      + (IsAudio(int(P(FM_SRC))) ? 0.0f : fm * fabsf(fm) * 48.0f * source_[int(P(FM_SRC))]);    // the other sources: see Modulate
  if (own_tune_ != 0) patch.note += own_tune_;          // by itself: at zero every bit stays as it was
  // Just under 1: rounding at exactly 1 can take a table index past the end.
  const float top = .9995f;
  patch.harmonics = min(P(HARMONICS), top);
  patch.timbre = Clamp(P(TIMBRE) + P(TIMBRE_MOD) * source_[int(P(TIMBRE_SRC))], 0, top);
  patch.morph = Clamp(P(MORPH) + P(MORPH_MOD) * source_[int(P(MORPH_SRC))], 0, top);
  patch.engine = Engine(int(P(MODEL)));
  patch.decay = P(DECAY);
  patch.colour = P(COLOUR);
  patch.sub = P(SUB);
  const int trig = int(P(TRIG));
  patch.trigger_patched = trig == 1 || (trig == 0 && NeedsTrigger(patch.engine));
  patch.trigger = gate_ && !(fire_ & 1) ? 1.0f : 0.0f;
  clean = clean && patch.engine == 13 && s.waves && s.waves->count;
  if (clean) {
    // Made in Modulate or Clean, at 96 kHz. An oscillator that moves TIMBRE or MORPH is followed there sample by sample.
    if (!clean_[o] || first_) wave_[o].Restart();
    clean_[o] = true;
    const int x_from = int(P(TIMBRE_SRC)), y_from = int(P(MORPH_SRC));
    const bool x_fast = IsAudio(x_from), y_fast = IsAudio(y_from);
    WaveKnobs& k = wave_knobs_[o];
    k.note = patch.note + .0461f;
    k.place = s.waves->Place(P(HARMONICS));
    k.x = x_fast ? P(TIMBRE) : patch.timbre; k.x_depth = P(TIMBRE_MOD); k.x_audio = x_fast ? fast_[FastLine(x_from)] : NULL;
    k.y = y_fast ? P(MORPH) : patch.morph; k.y_depth = P(MORPH_MOD); k.y_audio = y_fast ? fast_[FastLine(y_from)] : NULL;
    k.sub = P(SUB);
    k.ping = trig == 1; k.trigger = patch.trigger > .5f; k.decay = patch.decay; k.colour = patch.colour;
    std::fill(x, x + kBlock, 0.0f);
    return;
  }
  clean_[o] = false;
  if (twice) { todo_[o] = patch; return; }
  Plaits(o, patch, x, kBlock);
#undef P
}

// What Modulate does, with fewer false tones. The models that gain from it are made at 96 kHz (see Twice). FM has a 22 kHz filter
// in front of its line, which is read at 192 kHz. And an oscillator that another sound moves on TIMBRE or MORPH is made in pieces of
// four samples, so that it follows 24,000 times a second: half or a third of that for the models that cost most. Everything but the
// clean wavetable comes a quarter of a millisecond later than in Modulate.
void Voice::Clean(const float* p, const Shared& s, float x[2][kBlock]) {
  const int N = 2 * kBlock;
  if (s.audio_in) {
    float even[kBlock], odd[kBlock];
    up_[2].Process(s.audio_in, even, odd);
    for (int i = 0; i < kBlock; ++i) { fast_[2][2 * i] = even[i]; fast_[2][2 * i + 1] = odd[i]; }
    source_[SRC_AUDIO_IN] = s.audio_in[kBlock - 1];
  } else if (source_[SRC_AUDIO_IN] != 0) {
    source_[SRC_AUDIO_IN] = 0;
    memset(fast_[2], 0, sizeof(fast_[2]));
  }
  int from[2];
  float raw[2][2 * kBlock];
  for (int o = 0; o < 2; ++o) {
    const float* q = p + o * kOscStride;
    from[o] = int(q[OSC_A_FM_SRC]);
    if (!clean_[o]) continue;      // both are started before either is made, so that each hears the block before of the other
    const float knob = q[OSC_A_FM];
    wave_[o].Start(*s.waves, wave_knobs_[o], !IsAudio(from[o]) ? 0.0f : 2.0f * knob * fabsf(knob) * (from[o] == SRC_OSC_A + o ? .35f : 1.0f));
  }
  for (int o = 0; o < 2; ++o) if (clean_[o]) {
    made_[o] = BY_WAVES;
    if (wave_[o].modulated()) memset(raw[o], 0, sizeof(raw[o])); else wave_[o].Render(NULL, raw[o]);
  }

  // The models. mean: of the last piece of an oscillator, where the other one cannot have more than that.
  int piece[2], line[2][2];
  float move[2][2], mean[2], slow[2][kBlock];
  bool two[2];
  const auto make = [&](int o, const TwicePatch& t, int at, int n) {      // in samples of 96 kHz
    if (two[o]) {
      if (made_[o] != BY_TWICE) { twice_[o].Init(); made_[o] = BY_TWICE; }
      twice_[o].Render(t, raw[o] + at, n);
    } else Plaits(o, t, slow[o] + at / 2, n / 2);
  };
  const auto rise = [&](int o) {
    if (two[o]) return;
    float even[kBlock], odd[kBlock];
    up_[o].Process(slow[o], even, odd);
    for (int i = 0; i < kBlock; ++i) { raw[o][2 * i] = even[i]; raw[o][2 * i + 1] = odd[i]; }
  };
  for (int o = 0; o < 2; ++o) {
    piece[o] = 0;
    mean[o] = .5f * (last_[o][0] + last_[o][1]);
    if (clean_[o]) continue;
    const float* q = p + o * kOscStride;
    const int source[2] = { int(q[OSC_A_TIMBRE_SRC]), int(q[OSC_A_MORPH_SRC]) };
    move[o][0] = IsAudio(source[0]) ? q[OSC_A_TIMBRE_MOD] : 0; move[o][1] = IsAudio(source[1]) ? q[OSC_A_MORPH_MOD] : 0;
    for (int k = 0; k < 2; ++k) line[o][k] = IsAudio(source[k]) ? FastLine(source[k]) : 0;
    const int e = todo_[o].engine;
    two[o] = Twice::Has(e);
    if (move[o][0] != 0 || move[o][1] != 0) piece[o] = !two[o] || e == 12 || e == 16 || (e >= 2 && e <= 4) ? 8 : 4;
  }
  for (int o = 0; o < 2; ++o) if (!clean_[o] && !piece[o]) { make(o, todo_[o], 0, N); rise(o); }
  if (piece[0] || piece[1]) {
    for (int i = 0; i < N; i += 4) for (int o = 0; o < 2; ++o) {
      const int n = piece[o];
      if (!n || i % n) continue;
      const float* q = p + o * kOscStride;
      TwicePatch t = todo_[o];
      for (int k = 0; k < 2; ++k) if (move[o][k] != 0) {
        const int f = line[o][k];
        float now;
        if (f < 2 && piece[f]) now = mean[f];
        else {
          const float* z = (f == 2 || clean_[f] ? fast_[f] : raw[f]) + i;      // of the clean wavetable: the block before
          float sum = 0; for (int j = 0; j < n; ++j) sum += z[j];
          now = sum / n;
        }
        (k ? t.morph : t.timbre) = Clamp(q[k ? OSC_A_MORPH : OSC_A_TIMBRE] + move[o][k] * now, 0, .9995f);
      }
      make(o, t, i, n);
      float sum = 0;
      if (two[o]) for (int j = 0; j < n; ++j) sum += raw[o][i + j]; else for (int j = 0; j < n / 2; ++j) sum += 2 * slow[o][i / 2 + j];
      mean[o] = sum / n;
    }
    for (int o = 0; o < 2; ++o) if (piece[o]) rise(o);
  }

  // FM.
  bool on = false, bent[2];
  for (int o = 0; o < 2; ++o) {
    const float* q = p + o * kOscStride;
    Warp4x& w = fine_[o];
    w.In(raw[o]);
    if (clean_[o]) { bent[o] = wave_[o].modulated(); w.Target(0, true); on |= bent[o]; continue; }
    float note = note_ + s.bend + detune_ + roundf(q[OSC_A_TUNE]) + q[OSC_A_FINE];
    if (own_tune_ != 0) note += own_tune_;
    const float goal = !IsAudio(from[o]) ? 0.0f : 2.0f * FmDepth(q[OSC_A_FM], note) * (from[o] == SRC_OSC_A + o ? .35f : 1.0f);
    w.Target(goal, first_);
    if (goal == 0 && w.centre < 2e-3f) w.Target(0, true);
    bent[o] = goal != 0 || w.centre > 0;
    on |= bent[o];
  }
  if (!on) {
    for (int o = 0; o < 2; ++o) {
      memcpy(fast_[o], clean_[o] ? raw[o] : fine_[o].late(), sizeof(raw[o]));
      for (int k = 0; k < 4; ++k) fine_last_[o][k] = fast_[o][N - 1 - k / 2];
    }
  } else {
    // First the one that does not need the other. If each needs the other, B is a moment late, and the value that does not exist yet
    // is replaced by the mean of two: the same two moments as in Modulate, so that feedback keeps its character.
    const int a = bent[0] && from[0] == SRC_OSC_B && !(bent[1] && from[1] == SRC_OSC_A) ? 1 : 0, b = 1 - a;
    enum { NOTHING, OTHER, ITSELF, INPUT };
    int by[2];
    for (int o = 0; o < 2; ++o) {
      by[o] = !bent[o] ? NOTHING : from[o] == SRC_AUDIO_IN ? INPUT : from[o] == SRC_OSC_A + o ? ITSELF : OTHER;
      if (!clean_[o]) fine_[o].Begin(fine_on_);
    }
    float got[2][4 * kBlock + 4], held[2] = { 0, 0 };
    for (int o = 0; o < 2; ++o) for (int k = 0; k < 4; ++k) got[o][3 - k] = fine_last_[o][k];
    const auto next = [&](int o, float m, int i) {
      if (!clean_[o]) return fine_[o].Next(m);
      if (!(i & 1)) { held[o] = bent[o] ? wave_[o].Next(m) : raw[o][i >> 1]; raw[o][i >> 1] = held[o]; }      // it makes 96,000 a second by itself
      return held[o];
    };
    const float* in = fast_[2];
    for (int i = 0; i < 2 * N; ++i) {
      float *u = got[a] + 4 + i, *v = got[b] + 4 + i;
      const float input = by[a] == INPUT || by[b] == INPUT ? (i & 1 ? .5f * (in[i >> 1] + in[min((i >> 1) + 1, N - 1)]) : in[i >> 1]) : 0;
      *u = next(a, by[a] == OTHER ? .5f * (v[-2] + v[-4]) : by[a] == ITSELF ? .5f * (u[-2] + u[-4]) : input, i);
      *v = next(b, by[b] == OTHER ? *u : by[b] == ITSELF ? .5f * (v[-2] + v[-4]) : input, i);
    }
    for (int o = 0; o < 2; ++o) {
      for (int k = 0; k < 4; ++k) fine_last_[o][k] = got[o][2 * N + 3 - k];
      if (!clean_[o]) { fine_[o].End(got[o] + 4, fast_[o]); continue; }
      memcpy(fast_[o], raw[o], sizeof(raw[o]));
      if (bent[o]) wave_[o].EndNext(fast_[o]);
    }
  }
  fine_on_ = on;
  const int post = int(p[MUL_POST_SRC]) - SRC_OSC_A;
  for (int o = 0; o < 2; ++o) {
    last_[o][0] = fast_[o][N - 1]; last_[o][1] = fast_[o][N - 2];
    if (o == post) {
      for (int i = 0; i < kBlock; ++i) { down_post_.even()[i] = fast_[o][2 * i]; down_post_.odd()[i] = fast_[o][2 * i + 1]; }
      down_post_.Process(x[o]);
    } else {
      for (int i = 0; i < kBlock; ++i) x[o][i] = fast_[o][2 * i];
    }
  }
}

// Both oscillators at double rate, with FM between them. x is replaced by the modulated oscillators.
void Voice::Modulate(const float* p, const Shared& s, float x[2][kBlock]) {
  int source[2];
  bool on[2];
  for (int o = 0; o < 2; ++o) if (clean_[o]) {      // both before either is made, so that each hears the block before of the other
    const float* q = p + o * kOscStride;
    const float knob = q[OSC_A_FM]; const int from = int(q[OSC_A_FM_SRC]);
    // The same depth as FmDepth below, but without its limit for low notes.
    wave_[o].Start(*s.waves, wave_knobs_[o], !IsAudio(from) ? 0.0f : 2.0f * knob * fabsf(knob) * (from == SRC_OSC_A + o ? .35f : 1.0f));
  }
  for (int o = 0; o < 2; ++o) {
    const float* q = p + o * kOscStride;
    source[o] = int(q[OSC_A_FM_SRC]);
    Warp2x& w = warp_[o];
    w.Write(x[o]);
    float note = note_ + s.bend + detune_ + roundf(q[OSC_A_TUNE]) + q[OSC_A_FINE];
    if (own_tune_ != 0) note += own_tune_;
    // An oscillator modulating itself turns to noise much earlier, so it gets a third of the depth.
    const float goal = !IsAudio(source[o]) ? 0.0f : FmDepth(q[OSC_A_FM], note) * (source[o] == SRC_OSC_A + o ? .35f : 1.0f);
    if (first_) { memset(w.line, 0, sizeof(w.line)); w.Write(x[o]); last_[o][0] = last_[o][1] = 0; }
    if (clean_[o]) {
      w.Target(0, true);
      up_[o].Skip(x[o]);
      on[o] = wave_[o].modulated();
      if (!on[o]) wave_[o].Render(NULL, fast_[o]);
      continue;
    }
    w.Target(goal, first_);
    on[o] = goal != 0 || w.active();
    if (on[o]) { up_[o].Skip(x[o]); continue; }
    float even[kBlock], odd[kBlock];
    up_[o].Process(x[o], even, odd);
    for (int i = 0; i < kBlock; ++i) { fast_[o][2 * i] = even[i]; fast_[o][2 * i + 1] = odd[i]; }
  }
  if (s.audio_in) {
    float even[kBlock], odd[kBlock];
    up_[2].Process(s.audio_in, even, odd);
    for (int i = 0; i < kBlock; ++i) { fast_[2][2 * i] = even[i]; fast_[2][2 * i + 1] = odd[i]; }
    source_[SRC_AUDIO_IN] = s.audio_in[kBlock - 1];
  } else if (source_[SRC_AUDIO_IN] != 0) {
    source_[SRC_AUDIO_IN] = 0;
    memset(fast_[2], 0, sizeof(fast_[2]));
  }
  int from[2];
  for (int o = 0; o < 2; ++o) from[o] = IsAudio(source[o]) ? FastLine(source[o]) : 1 - o;
  // Usually one of them can be finished before the other needs it.
  bool ready[3] = { !on[0], !on[1], true };
  for (int pass = 0; pass < 2; ++pass) {
    for (int o = 0; o < 2; ++o) if (!ready[o] && ready[from[o]]) {
      if (clean_[o]) wave_[o].Render(fast_[from[o]], fast_[o]); else warp_[o].Render(fast_[from[o]], fast_[o]);
      ready[o] = true;
    }
  }
  if (!ready[0] || !ready[1]) {
    // Feedback: an oscillator modulates itself, or each modulates the other. The value that does not exist yet
    // is replaced by the mean of the last two. That keeps it calm, as in the DX7.
    for (int o = 0; o < 2; ++o) {
      if (ready[o] || from[o] != o) continue;
      if (clean_[o]) {
        float z0 = last_[o][0], z1 = last_[o][1];
        for (int i = 0; i < 2 * kBlock; ++i) { const float y = wave_[o].Next(.5f * (z0 + z1)); z1 = z0; z0 = fast_[o][i] = y; }
        wave_[o].EndNext(fast_[o]);
      } else {
      Head h(warp_[o]);
      float z0 = last_[o][0], z1 = last_[o][1];
      for (int i = 0; i < 2 * kBlock; ++i) { const float y = h.Next(.5f * (z0 + z1)); z1 = z0; z0 = fast_[o][i] = y; }
      warp_[o].centre = h.centre; warp_[o].depth = h.depth;
      }
      ready[o] = true;
      const int other = 1 - o;
      if (!ready[other] && from[other] == o) {
        if (clean_[other]) wave_[other].Render(fast_[o], fast_[other]); else warp_[other].Render(fast_[o], fast_[other]);
        ready[other] = true;
      }
    }
    if (!ready[0] && (clean_[0] || clean_[1])) {
      Head h0(warp_[0]), h1(warp_[1]);
      float z0 = last_[1][0], z1 = last_[1][1];
      for (int i = 0; i < 2 * kBlock; ++i) {
        const float m = .5f * (z0 + z1), a = clean_[0] ? wave_[0].Next(m) : h0.Next(m), b = clean_[1] ? wave_[1].Next(a) : h1.Next(a);
        fast_[0][i] = a; fast_[1][i] = b; z1 = z0; z0 = b;
      }
      if (clean_[0]) wave_[0].EndNext(fast_[0]); else { warp_[0].centre = h0.centre; warp_[0].depth = h0.depth; }
      if (clean_[1]) wave_[1].EndNext(fast_[1]); else { warp_[1].centre = h1.centre; warp_[1].depth = h1.depth; }
    } else if (!ready[0]) {
      Head h0(warp_[0]), h1(warp_[1]);
      float z0 = last_[1][0], z1 = last_[1][1];
      for (int i = 0; i < 2 * kBlock; ++i) {
        const float a = h0.Next(.5f * (z0 + z1)), b = h1.Next(a);
        fast_[0][i] = a; fast_[1][i] = b; z1 = z0; z0 = b;
      }
      warp_[0].centre = h0.centre; warp_[0].depth = h0.depth; warp_[1].centre = h1.centre; warp_[1].depth = h1.depth;
    }
  }
  for (int o = 0; o < 2; ++o) { last_[o][0] = fast_[o][2 * kBlock - 1]; last_[o][1] = fast_[o][2 * kBlock - 2]; }
  const int post = int(p[MUL_POST_SRC]) - SRC_OSC_A;
  for (int o = 0; o < 2; ++o) {
    if (!on[o] && !clean_[o]) continue;
    if (warp_[o].centre < 1e-3f) warp_[o].centre = warp_[o].depth = 0;
    if (o == post) {
      for (int i = 0; i < kBlock; ++i) { down_post_.even()[i] = fast_[o][2 * i]; down_post_.odd()[i] = fast_[o][2 * i + 1]; }
      down_post_.Process(x[o]);
    } else {
      for (int i = 0; i < kBlock; ++i) x[o][i] = fast_[o][2 * i];
    }
  }
}

void Voice::Equalize(const float* gain, const float* bands, float* x) {
  // Low shelf, two bells and high shelf, +/-15 dB. bands: four frequencies, then the Q of the bells.
  for (int b = 0; b < 4; ++b) {
    const bool bell = b == 1 || b == 2;
    Band& e = eq_[b];
    const float q = bell ? bands[3 + b] : 0;
    if (first_) { e.f = bands[b]; e.q = q; e.gain = 99; }
    if (fabsf(gain[b]) < .05f / 15) { eq_state_[b][0] = eq_state_[b][1] = 0; e.f = bands[b]; e.q = q; e.gain = 99; continue; }
    if (e.gain != gain[b] || e.f != bands[b] || e.q != q) {
      e.gain = gain[b];
      e.f = fabsf(bands[b] - e.f) < 1e-4f ? bands[b] : e.f + .02f * (bands[b] - e.f);
      e.q = fabsf(q - e.q) < 1e-4f ? q : e.q + .02f * (q - e.q);
      const float a = powf(10.0f, gain[b] * 15.0f / 40.0f), k = bell ? 1.0f / (EqQ(e.q) * a) : 1.414f;
      float g = tanf(3.14159265f * std::min(EqHz(b, e.f), 20000.0f) / kRate);
      if (b == 0) g /= sqrtf(a);
      if (b == 3) g *= sqrtf(a);
      e.a1 = 1.0f / (1.0f + g * (g + k)); e.a2 = g * e.a1; e.a3 = g * e.a2;
      e.m0 = b == 3 ? a * a : 1;
      e.m1 = bell ? k * (a * a - 1) : b == 0 ? k * (a - 1) : k * (1 - a) * a;
      e.m2 = bell ? 0 : b == 0 ? a * a - 1 : 1 - a * a;
    }
    float s1 = eq_state_[b][0], s2 = eq_state_[b][1];
    for (int i = 0; i < kBlock; ++i) {
      const float in = x[i], v3 = in - s2, v1 = e.a1 * s1 + e.a2 * v3, v2 = s2 + e.a2 * s1 + e.a3 * v3;
      s1 = 2 * v1 - s1; s2 = 2 * v2 - s2;
      x[i] = e.m0 * in + e.m1 * v1 + e.m2 * v2;
    }
    eq_state_[b][0] = s1; eq_state_[b][1] = s2;
  }
}

// The same with lines that open and close other lines, each like a CV into an attenuverter: the knob is where it starts from.
#if defined(__GNUC__)
__attribute__((noinline))
#endif
void Voice::Deepen(const MatrixPlan& m) {
  if (const uint32_t gone = slots_ & ~m.used) for (int i = 0; i < kNumSlots; ++i) if (gone >> i & 1) depth_[i] = 0;
  slots_ = m.used;
  float by[kNumSlots] = { 0 };
  for (int i = m.rows; i < m.rows + m.deep; ++i) {
    const MatrixPlan::Row& r = m.row[i];
    depth_[r.slot] += (first_ ? 1.0f : .02f) * (r.depth - depth_[r.slot]);
    by[r.param] += Clamp(depth_[r.slot] + by[r.slot], -1, 1) * source_[r.source];
  }
  for (int i = 0; i < m.rows; ++i) {
    const MatrixPlan::Row& r = m.row[i];
    depth_[r.slot] += (first_ ? 1.0f : .02f) * (r.depth - depth_[r.slot]);
    const float d = Clamp(depth_[r.slot] + by[r.slot], -1, 1);
    smooth_[r.param] += r.amount * (r.curved ? fabsf(d) : 1.0f) * d * source_[r.source];
  }
  for (int i = 0; i < m.knobs; ++i) {
    const MatrixPlan::Knob& k = m.knob[i];
    if (k.limit) smooth_[k.param] = __builtin_fminf(__builtin_fmaxf(smooth_[k.param], k.min), k.max);
  }
}

// The matrix moves the knobs of this voice: several slots may move the same one, and it stops at the end of its range.
// The envelopes and oscillators are those of the block before, a quarter of a millisecond old.
void Voice::Matrix(const MatrixPlan& m) {
  if (m.deep) { Deepen(m); return; }
  // A slot that is emptied stops at once, and starts from nothing when it is used again.
  if (const uint32_t gone = slots_ & ~m.used) for (int i = 0; i < kNumSlots; ++i) if (gone >> i & 1) depth_[i] = 0;
  slots_ = m.used;
  for (int i = 0; i < m.rows; ++i) {
    const MatrixPlan::Row& r = m.row[i];
    const float d = depth_[r.slot] += (first_ ? 1.0f : .02f) * (r.depth - depth_[r.slot]);
    // Pitch: finer near the middle, as with the FM knob.
    smooth_[r.param] += r.amount * (r.curved ? fabsf(d) : 1.0f) * d * source_[r.source];
  }
  for (int i = 0; i < m.knobs; ++i) {
    const MatrixPlan::Knob& k = m.knob[i];
    if (k.limit) smooth_[k.param] = __builtin_fminf(__builtin_fmaxf(smooth_[k.param], k.min), k.max);
  }
}

// A note with its own depths, or the one after it, has them from its first moment: otherwise the bend of the note before is heard in its attack.
#if defined(__GNUC__)
__attribute__((noinline))
#endif
void Voice::Jump(const MatrixPlan& m) {
  const uint32_t which = own_depths_ | had_depths_;
  for (int i = 0; i < m.rows + m.deep; ++i) if (which >> m.row[i].slot & 1) depth_[m.row[i].slot] = m.row[i].depth;
  had_depths_ = own_depths_;
}

void MatrixPlan::Make(const float* params) {
  rows = knobs = num_shared = num_moved = deep = deep_shared = 0; used = 0;
  uint32_t opens = 0;              // lines that move the depth of another one
  for (int i = 0; i < kNumSlots; ++i) {
    const float* s = params + SlotParam(i);
    const int from = int(s[0]), to = int(s[1]);
    if (from <= SRC_OFF || from >= NUM_SLOT_SOURCES || to <= 0 || to >= kNumDestinations) continue;
    const Destination& d = kDestinations[to];
    if (IsLineDepth(d.param)) { opens |= 1u << i; continue; }
    if (IsShared(d.param)) {
      int k = -1;
      if (d.param >= 0 && IsPartParam(d.param)) {
        for (k = 0; k < num_moved && moved[k].param != d.param; ++k) {}
        if (k == num_moved) moved[num_moved++] = { d.param, IsStepped(kParams[d.param].kind) && kParams[d.param].kind != K_ONOFF, kParams[d.param].min, TopOf(d.param) };
      }
      at[num_shared] = (signed char)k;
      shared[num_shared++] = { short(i), short(from), d.param, false, d.amount, s[2] };
      continue;
    }
    used |= 1u << i;
    const short param = d.param < kNumOld ? d.param : d.param == FILTER_DRY ? short(kNumOld + 4 + kLateInside) : short(kNumOld + (d.param >= AMP_VACTROL ? 4 + d.param - AMP_VACTROL : d.param - VEQ_LOW_F));      // where the voice keeps it
    row[rows++] = { short(i), short(from), param, d.amount > 2, d.amount, s[2] };
    int k = 0;
    while (k < knobs && knob[k].param != param) ++k;
    if (k == knobs) knob[knobs++] = { param, d.amount <= 2, kParams[d.param].min, kParams[d.param].max };
  }
  if (!opens) return;
  // From the lines that are there back to those that open them, and so on. What is found last is worked out first.
  Row found[kNumSlots]; int num = 0;
  for (int both = 0; both < 2; ++both) {
    Row* const list = both ? shared : row;
    const int first = both ? num_shared : rows;
    num = 0;
    for (int at = 0; at < first + num; ++at) {
      const int slot = at < first ? list[at].slot : found[at - first].slot;
      for (int i = 0; i < kNumSlots; ++i) {
        if (!(opens >> i & 1)) continue;
        const float* s = params + SlotParam(i);
        if (SlotOfDepth(kDestinations[int(s[1])].param) == slot) found[num++] = { short(i), short(s[0]), short(slot), false, 1, s[2] };
      }
    }
    for (int i = 0; i < num; ++i) { list[first + i] = found[num - 1 - i]; if (!both) used |= 1u << found[i].slot; }
    (both ? deep_shared : deep) = num;
  }
}

// The low pass closes the wet sound by itself, the dry one is closed by the VCA: so much further than what the VCA does to both.
static inline float Shut(float volume, float open) { return open > 1e-6f ? min(volume / open, 1.3f) : 0; }

// The amp type VACTROL as a circuit. Before the converter, at double rate. It lights the cells, and is the amplifier, the filter, or both.
// By itself, as Listen is.
#if defined(__GNUC__)
__attribute__((noinline))
#endif
void Voice::Vactrol(const float* p, const Shared& s, bool hit, float* const mix[2]) {
  const float* q = p + kNumOld + 4 - AMP_VACTROL;
  const int on = int(p[AMP_TYPE]) == 1 ? int(q[AMP_VACTROL]) : VACTROL_ORIGINAL;
  if (on <= VACTROL_ORIGINAL || on >= kNumVactrols) { vactrol_on_ = 0; dry_.Off(); return; }
  if (first_) dry_.Off();
  if (on >= CELLS_BOTH) { Cells(on, p, s, hit, mix); return; }
  // Cells are never equal: another pair in every voice.
  if (first_ || !vactrol_on_) vactrol_.Init(.1f * (((index_ * 7) % 16) / 7.5f - 1.0f));
  else if (on != vactrol_on_) vactrol_.Quiet();
  vactrol_on_ = on;
  const float hard = 1.0f - p[AMP_VEL] + p[AMP_VEL] * velocity_;
  const float cv = hard * Clamp(p[AMP_ENV] * max(source_[int(p[AMP_ENV_SRC])], 0.0f) + p[AMP_MOD] * source_[int(p[AMP_MOD_SRC])] + p[AMP_LEVEL], 0, 1);
  // Soft: a dull strike that falls at once into the dark, with losses there. Hard: it stays bright for longer, and rings.
  const float material = 2 * q[AMP_MATERIAL] - 1, soft = min(material, 0.0f);
  if (hit) vactrol_.Hit(q[AMP_HIT] * hard * q[AMP_HIT] * hard * exp2f(2.0f * soft), .004f);
  const float octaves = p[FILTER_ENV] * 7.0f * source_[int(p[FILTER_ENV_SRC])] + p[FILTER_MOD] * 5.0f * source_[int(p[FILTER_MOD_SRC])]
      + p[VOICE_WHEEL] * 5.0f * s.wheel + p[FILTER_KEY] * (note_ + s.bend - 60.0f) / 12.0f + own_octaves_;
  const float top = 16000, hz = Clamp(FilterHz(p[FILTER_FREQ]) * exp2f(octaves), 20.0f, top);
  // As the filter alone, what moves the cutoff lights the cells, and the envelope is the amplifier. Otherwise the amplifier's CV does.
  const bool filter = on == VACTROL_FILTER;
  vactrol_.Light(filter ? hz / top : cv * cv * cv, exp2f((p[AMP_RESPONSE] - .4f) * 6.0f), 20 * exp2f(-1.5f * material), q[AMP_MEMORY], 1.0f / kControlRate);
  const float n = vactrol_.n(), volume = 1.3f * n / (n + .3f);      // a cell above a fixed resistor
  source_[SRC_FOLLOWER] = sqrtf(n);
  if (on == VACTROL_VOLUME) { vactrol_gain_ = volume; return; }
  const float drive = .15f * exp2f(5.5f * p[FILTER_DRIVE]), reso = p[FILTER_RESO], mode = p[FILTER_MODE];
  vactrol_.Set({ filter ? top : hz, reso < .5f ? .35f + 1.2f * reso : .95f + 1.1f * (reso - .5f), mode, 5e6f * exp2f(3.0f * soft) }, 4 * kRate);
  // About as loud at every setting: when it sings, the diodes decide the level, otherwise the input does.
  const float scale = .5f / (.7f * drive + .15f + 1.15f * Clamp(2 * reso - .6f, 0, 1));
  float x[2 * kBlock];
  for (int i = 0; i < kBlock; ++i) { x[2 * i] = mix[0][i]; x[2 * i + 1] = mix[1][i]; }
  const float past = Clamp(p[kNumOld + 4 + kLateInside], 0, 1);
  float in[2 * kBlock]; if (past > 0 || dry_.on()) std::copy(x, x + 2 * kBlock, in);
  vactrol_.Process(x, 2 * kBlock, drive, scale);
  const float dark = Clamp(510 * n - .02f, 0, 1), open = dark + min(2 * mode, 1.0f) * (volume - dark);
  if (past > 0 || dry_.on()) { float g, k; vactrol_.Poles(&g, &k); dry_.Process(in, x, 2 * kBlock, past, 2 * drive * scale, filter ? 1 : Shut(volume, open), g, k, 0); }
  for (int i = 0; i < kBlock; ++i) { mix[0][i] = x[2 * i]; mix[1][i] = x[2 * i + 1]; }
  // The filter closes the sound by itself, but not a band or high pass: that one needs the amplifier.
  const float exponential = (powf(10.0f, 3.0f * cv - 3.0f) - .001f) / .999f;
  vactrol_gain_ = filter ? exponential + .7f * (cv - exponential) : sqrtf(hard) * open;
}

// The second vactrol. The same circuit and the same knobs, other cells: see core/gate.h.
#if defined(__GNUC__)
__attribute__((noinline))
#endif
void Voice::Cells(int on, const float* p, const Shared& s, bool hit, float* const mix[2]) {
  const float* q = p + kNumOld + 4 - AMP_VACTROL;
  if (first_ || vactrol_on_ < CELLS_BOTH) cells_.Init(.1f * (((index_ * 7) % 16) / 7.5f - 1.0f));
  else if (on != vactrol_on_) cells_.Quiet();
  vactrol_on_ = on;
  const float hard = 1.0f - p[AMP_VEL] + p[AMP_VEL] * velocity_;
  const float cv = hard * Clamp(p[AMP_ENV] * max(source_[int(p[AMP_ENV_SRC])], 0.0f) + p[AMP_MOD] * source_[int(p[AMP_MOD_SRC])] + p[AMP_LEVEL], 0, 1);
  // Clay: dull, lossy, and gone at once. Wood in the middle. From there on it keeps its light for longer, and begins to ring.
  const float material = 2 * Clamp(q[AMP_MATERIAL], 0, 1) - 1, soft = min(material, 0.0f), ring = max(material, 0.0f);
  const float strike = q[AMP_HIT] * hard;
  if (hit) cells_.Hit(strike * strike * exp2f(2.0f * soft), .004f);
  const float octaves = p[FILTER_ENV] * 7.0f * source_[int(p[FILTER_ENV_SRC])] + p[FILTER_MOD] * 5.0f * source_[int(p[FILTER_MOD_SRC])]
      + p[VOICE_WHEEL] * 5.0f * s.wheel + p[FILTER_KEY] * (note_ + s.bend - 60.0f) / 12.0f + own_octaves_;
  const float top = 16000, hz = Clamp(FilterHz(p[FILTER_FREQ]) * exp2f(octaves), 20.0f, top);
  const bool filter = on == CELLS_FILTER;
  cells_.Light(filter ? hz / top : cv * cv * cv, exp2f((p[AMP_RESPONSE] - .4f) * 6.0f), 20 * exp2f(-1.5f * material), Clamp(q[AMP_MEMORY], 0, 1), 1.0f / kControlRate);
  const float n = cells_.n(), dark = Clamp(510 * n - .06f, 0, 1), volume = dark * dark * 1.3f * n / (n + .3f);
  source_[SRC_FOLLOWER] = sqrtf(n);
  if (on == CELLS_VOLUME) { vactrol_gain_ = volume; return; }
  const float drive = .15f * exp2f(5.5f * p[FILTER_DRIVE]), reso = p[FILTER_RESO], mode = p[FILTER_MODE];
  float sing = reso < .5f ? .35f + 1.2f * reso : .95f + 1.1f * (reso - .5f);
  if (sing < .93f) sing += .8f * ring * (.93f - sing);
  cells_.Set({ filter ? top : hz, sing, mode, 5e6f * exp2f(3.0f * soft) }, 4 * kRate);
  const float scale = .5f / (.7f * drive + .15f + 1.15f * Clamp(2 * reso - .6f, 0, 1));
  float x[2 * kBlock];
  for (int i = 0; i < kBlock; ++i) { x[2 * i] = mix[0][i]; x[2 * i + 1] = mix[1][i]; }
  const float past = Clamp(p[kNumOld + 4 + kLateInside], 0, 1), level = scale * (filter ? 1.0f : (1 + soft * soft) * cells_.Level(.012f * exp2f(-soft - 2.0f * ring))), open = dark + min(2 * mode, 1.0f) * (volume - dark);
  float in[2 * kBlock]; if (past > 0 || dry_.on()) std::copy(x, x + 2 * kBlock, in);
  cells_.Process(x, 2 * kBlock, drive, level);
  if (past > 0 || dry_.on()) { float g, k; cells_.Poles(&g, &k); dry_.Process(in, x, 2 * kBlock, past, 2 * drive * level, filter ? 1 : Shut(volume, open), g, k, 2); }
  for (int i = 0; i < kBlock; ++i) { mix[0][i] = x[2 * i]; mix[1][i] = x[2 * i + 1]; }
  const float exponential = (powf(10.0f, 3.0f * cv - 3.0f) - .001f) / .999f;
  vactrol_gain_ = filter ? exponential + .7f * (cv - exponential) : sqrtf(hard) * open;
}

// BODY, by itself too. It follows the note, with glide and bend, and the key's force as far as VEL in AMP lets it.
#if defined(__GNUC__)
__attribute__((noinline))
#endif
void Voice::Shake(const float* p, float bend, bool hit, float* x) {
  const float* q = p + kNumOld + 4 - AMP_VACTROL;
  const int on = int(q[BODY_TYPE]);
  if (on <= BODY_NONE || on >= kNumBodies) { body_on_ = 0; return; }
  const float hz = 440.0f * exp2f((note_ + own_tune_ + detune_ + bend + q[BODY_TUNE] - 69.0f) / 12.0f), ring = exp2f(4 * q[BODY_RING] - 2);
  if (on == BODY_BOWED) {      // the strike is the pressure of the bow, the envelope of the amplifier its speed, and the hardness is hair and rosin
    if (body_on_ != on) bow_.Init(index_ + 1); else if (first_) bow_.Quiet();
    body_on_ = on;
    if (hit) bow_.Stroke();
    bow_.Process({ hz, ring, q[BODY_STRIKE], q[BODY_HARD], q[BODY_PLACE], q[BODY_UNEVEN], Clamp(source_[int(p[AMP_ENV_SRC])], 0, 1) * (1.0f - .6f * p[AMP_VEL] * (1.0f - velocity_)), gate_ && q[BODY_STRIKE] > .005f }, x, Clamp(q[BODY_MIX], 0, 1), kBlock);
    return;
  }
  if (!body_on_ || body_on_ == BODY_BOWED) body_.Init(index_ + 1); else if (first_) body_.Quiet();
  body_on_ = on;
  body_.Set(on, hz, ring, q[BODY_UNEVEN], q[BODY_PLACE]);
  const float force = q[BODY_STRIKE] * (1.0f - p[AMP_VEL] + p[AMP_VEL] * velocity_);
  if (hit && force > .005f) body_.Strike(force, Clamp(q[BODY_HARD], 0, 1), q[BODY_PLACE]);
  body_.Process(x, Clamp(q[BODY_MIX], 0, 1), kBlock);
}

void Voice::Render(const float* target, const Shared& s, ToAnalog* out) {
  // Smooth the knobs, not the switches.
  static bool stepped[kNumOld], known = false;
  if (!known) { for (int i = 0; i < kNumOld; ++i) stepped[i] = IsStepped(kParams[i].kind); known = true; }
  for (int i = 0; i < kNumOld; ++i) {
    if (first_ || stepped[i]) smooth_[i] = roundf(target[i] * 1e4f) * 1e-4f;
    else smooth_[i] += .02f * (target[i] - smooth_[i]);
  }
  for (int i = 0; i < 4; ++i) smooth_[kNumOld + i] = target[VEQ_LOW_F + i];
  for (int i = 0; i < kLateInside; ++i) smooth_[kNumOld + 4 + i] = target[AMP_VACTROL + i];
  float& dry = smooth_[kNumOld + 4 + kLateInside];      // as the knobs above, and exactly there in the end
  dry += .02f * (target[FILTER_DRY] - dry); if (first_ || fabsf(target[FILTER_DRY] - dry) < 1e-4f) dry = target[FILTER_DRY];
  for (int i = 0; i < kRadioSize; ++i) radio_[i] = target[OSC_A_RADIO + i];
  // A radio goes straight to the station and the place a step asks for, not past everything in between.
  for (int o = 0; o < 2; ++o) if (IsRadio(target[OSC_A_RADIO + o * kRadioStride])) for (int i : { OSC_A_HARMONICS, OSC_A_TIMBRE }) smooth_[i + o * kOscStride] = target[i + o * kOscStride];
  const float* p = smooth_;
  if (first_) for (int i = SRC_ENV1; i <= SRC_ENV3; ++i) source_[i] = 0;

  const int rising = gate_ ? fire_ : 0;
  slow_ += 31250.0f / kControlRate;           // 7 or 8 samples of 31.25 kHz per block
  // The moved knobs go back at the end, so that smoothing starts from the real ones.
  const MatrixPlan& m = s.matrix;
  float knob[kNumSlots];
  for (int i = 0; i < m.knobs; ++i) knob[i] = smooth_[m.knob[i].param];
  source_[SRC_VELOCITY] = velocity_;
  source_[SRC_WHEEL] = s.wheel;
  source_[SRC_PRESSURE] = s.pressure;
  source_[SRC_RANDOM] = random_;
  for (int i = 0; i < kNumSeqSources; ++i) source_[SRC_STEP_CV1 + i] = s.sequencer ? s.sequencer[i] : 0;
  if (first_) source_[SRC_KEY] = (note_ - 60.0f) / 60.0f;
  source_[SRC_CRUMPLE] = crumple_.Next(rising != 0, velocity_);
  if (rising && (own_depths_ | had_depths_)) Jump(m);
  Matrix(m);
  const float glide = p[VOICE_GLIDE];
  note_ += (glide < .005f ? 1.0f : 1.0f - expf(-3.0f / (2.0f * glide * glide * kControlRate))) * (target_ - note_);
  source_[SRC_KEY] = (note_ - 60.0f) / 60.0f;

  Envelopes(p, rising);
  Modulators(p, p + kNumOld + 4, s, rising & 4);
  for (int i = 0; i < 5; ++i) { const float level = p[kNumOld + 4 - AMP_VACTROL + ENV1_LEVEL + i]; if (level != 1) source_[SRC_ENV1 + i] *= Clamp(level, 0, 1); }

  // Two oscillators, then A, B and A x B at double rate.
  float x[2][kBlock], mix[kBlock];
  // One block with the trigger low makes a repeated note a new trigger for Plaits.
  const bool clean = target[OSC_MODELS] > .5f;
  if (!Listen(0, p, s, x[0])) Oscillator(0, p, target[OSC_A_WAVES] > .5f, clean, s, x[0]);
  if (!Listen(1, p, s, x[1])) Oscillator(1, p, target[OSC_B_WAVES] > .5f, clean, s, x[1]);
  fire_ = 0;
  if (clean != was_clean_) {       // both ways keep what they need from the blocks before: start with none of it
    for (int o = 0; o < 2; ++o) { warp_[o].Init(); up_[o].Init(); fine_[o].Init(); last_[o][0] = last_[o][1] = 0; }
    was_clean_ = clean; fine_on_ = false;
  }
  if (clean) Clean(p, s, x); else Modulate(p, s, x);
  // An oscillator as CV is amplitude modulation, and is followed sample by sample.
  static const float silence[2 * kBlock] = { 0 };
  const float* cv_audio[3];
  float goal[3], step[3], step_audio[3];
  for (int i = 0; i < 3; ++i) {
    const int source = int(p[MUL_A_SRC + i]);
    const float depth = p[MUL_A_MOD + 2 * i];
    cv_audio[i] = IsAudio(source) ? fast_[FastLine(source)] : silence;
    goal[i] = IsAudio(source) ? p[MUL_A + 2 * i] : Clamp(p[MUL_A + 2 * i] + depth * source_[source], -1.5f, 1.5f);
    if (first_) { mul_[i] = goal[i]; mul_audio_[i] = depth; }
    step[i] = (goal[i] - mul_[i]) / (2 * kBlock);
    step_audio[i] = (depth - mul_audio_[i]) / (2 * kBlock);
  }
  float* out2x[2] = { down_.even(), down_.odd() };
  for (int i = 0; i < 2 * kBlock; ++i) {
    float g[3];
    for (int j = 0; j < 3; ++j) {
      mul_[j] += step[j]; mul_audio_[j] += step_audio[j];
      g[j] = mul_[j] + mul_audio_[j] * cv_audio[j][i];
    }
    const float a = fast_[0][i], b = fast_[1][i];
    out2x[i & 1][i >> 1] = g[0] * a + g[1] * b + g[2] * 2.0f * a * b;
  }
  Vactrol(p, s, rising & 1, out2x);
  down_.Process(mix);
  Shake(p, s.bend, rising & 1, mix);
  // In series, so that in the vactrol all of it goes through the gate and ends with the note.
  const float* const late = p + kNumOld + 4 - AMP_VACTROL;
  if (first_) special_.Start();
  const VoiceFilter::Note note = { (rising & 1) != 0, velocity_, NoteHz() };
  special_.Process(mix, int(late[VFX_TYPE]), Clamp(late[VFX_AMOUNT], 0, 1), Clamp(late[VFX_MOVE], 0, 1), s.climb[int(late[VFX_TYPE]) == VFX_VIBE], note, kBlock);
  const float bands[6] = { p[kNumOld], p[kNumOld + 1], p[kNumOld + 2], p[kNumOld + 3], target[VEQ_LOMID_Q], target[VEQ_HIMID_Q] };
  Equalize(p + VEQ_LOW, bands, mix);
  for (int i = 0; i < kBlock; ++i) {
    const float v = mix[i] * .75f;
    out->audio[i] = fabsf(v) < .7f ? v : (v < 0 ? -1.0f : 1.0f) * (.7f + .3f * (1.0f - expf((.7f - fabsf(v)) / .3f)));
  }

  // The multiplier after the filter follows an oscillator at audio rate.
  const int post_src = int(p[MUL_POST_SRC]);
  const float* carrier = post_src == SRC_OSC_A ? x[0] : post_src == SRC_OSC_B ? x[1] : post_src == SRC_AUDIO_IN ? s.audio_in : NULL;
  float depth = p[MUL_POST_MOD], level = p[MUL_POST];
  if (IsAudio(post_src)) {     // level and modulation together must fit in the converter, or the peaks are cut off
    const float fit = 1.0f / max(fabsf(level) + 1.4f * fabsf(depth), 1.0f);
    depth *= fit; level *= fit;
  }
  const float post = IsAudio(post_src) ? level : p[MUL_POST] + depth * source_[post_src];
  if (first_) post_ = post;
  const float ps = (post - post_) / kBlock;
  for (int i = 0; i < kBlock; ++i) {
    post_ += ps;
    out->post[i] = Clamp(post_ + (carrier ? 1.4f * depth * carrier[i] : 0.0f), -1.0f, 1.0f);
  }
  source_[SRC_OSC_A] = x[0][kBlock - 1];
  source_[SRC_OSC_B] = x[1][kBlock - 1];

  // Amplifier control, then one of the Streams functions.
  float cv = p[AMP_ENV] * max(source_[int(p[AMP_ENV_SRC])], 0.0f) + p[AMP_MOD] * source_[int(p[AMP_MOD_SRC])] + p[AMP_LEVEL];
  cv = Clamp(cv, 0, 1) * (1.0f - p[AMP_VEL] + p[AMP_VEL] * velocity_);
  const int type = int(p[AMP_TYPE]);
  if (type != amp_type_ || first_) {
    static const streams::ProcessorFunction f[4] = { streams::PROCESSOR_FUNCTION_FOLLOWER, streams::PROCESSOR_FUNCTION_VACTROL,
        streams::PROCESSOR_FUNCTION_FOLLOWER, streams::PROCESSOR_FUNCTION_COMPRESSOR };
    streams_.set_function(f[type]);
    amp_type_ = type;
  }
  const float response = p[AMP_RESPONSE];
  streams_.set_parameter(0, uint16_t(response * 65535.0f));
  streams_.set_parameter(1, 49152);
  streams_.Configure();
  uint16_t sg = 0, sf = 65535;
  const int n = int(slow_);
  for (int i = 0; i < n && !vactrol_on_; ++i) {
    const int k = i * kBlock / n;
    const int16_t audio = int16_t(Clamp(out->audio[k], -1, 1) * 32767.0f);
    const int16_t excite = type == 1 ? int16_t(cv * 32767.0f) : type == 3 ? 0 : int16_t(Clamp(x[1][k], -1, 1) * 32767.0f);
    streams_.Process(audio, excite, &sg, &sf);
  }
  slow_ -= n;
  if (!vactrol_on_) source_[SRC_FOLLOWER] = type == 0 || type == 2 ? min(sg / 32767.0f * 1.5f, 1.0f) : 0.0f;
  float g, bright = 1.0f;
  const float exponential = (powf(10.0f, 3.0f * cv - 3.0f) - .001f) / .999f;
  switch (type) {
    case 1: g = sg / 32896.0f; bright = min(sf / 65535.0f, 1.0f); break;
    case 2: g = cv * min(sg / 32767.0f * 1.5f, 1.2f); break;
    case 3: g = cv * powf(10.0f, 1.55f / 20.0f * (float(sg) - 32767.0f) / 256.0f); break;
    default: g = exponential + response * (cv - exponential); break;
  }
  if (vactrol_on_) { g = vactrol_gain_; bright = 1; amp_type_ = -1; }      // the one of Streams starts afresh
  g = Clamp(g, 0, 4);
  gain_ = first_ ? 0 : gain_ + .5f * (g - gain_);
  brightness_ += .3f * (bright - brightness_);
  level_ = gain_;

  const float place = (index_ & 1 ? 1.0f : -1.0f) * (1.0f - (index_ % kNumVoices >> 1) * .11f);
  float sum = p[AMP_PAN] + p[AMP_SPREAD] * place + p[AMP_PAN_MOD] * source_[int(p[AMP_PAN_SRC])];
  if (own_pan_ != 0) sum += own_pan_;
  const float pan = Clamp(sum, -1, 1);
  const float angle = (pan + 1.0f) * .78539816f;
  out->left = gain_ * cosf(angle) * 1.41421356f;
  out->right = gain_ * sinf(angle) * 1.41421356f;
  out->send = p[AMP_FX];

  // Filter controls.
  float octaves = p[FILTER_ENV] * 7.0f * source_[int(p[FILTER_ENV_SRC])]
      + p[FILTER_MOD] * 5.0f * source_[int(p[FILTER_MOD_SRC])]
      + p[VOICE_WHEEL] * 5.0f * s.wheel
      + p[FILTER_KEY] * (note_ + s.bend - 60.0f) / 12.0f
      - (1.0f - brightness_) * 6.0f;
  if (own_octaves_ != 0) octaves += own_octaves_;
  out->cutoff = Clamp(FilterHz(p[FILTER_FREQ]) * exp2f(octaves), 10.0f, 24000.0f);
  out->resonance = p[FILTER_RESO];
  out->drive = p[FILTER_DRIVE];
  out->fold = p[FILTER_FOLD];
  out->mode = p[FILTER_MODE];
  out->dry = Clamp(p[kNumOld + 4 + kLateInside], 0, 1);
  if (vactrol_on_ && vactrol_on_ != VACTROL_VOLUME && vactrol_on_ != CELLS_VOLUME) { out->cutoff = 24000; out->resonance = .05f; out->drive = .45f; out->mode = 0; out->dry = 0; }      // the analog filter stays open

  for (int i = 0; i < m.knobs; ++i) smooth_[m.knob[i].param] = knob[i];
  trigger_ = gate_;
  first_ = false;
  // A released voice that has been silent for 50 ms is free again.
  if (gate_ || gain_ > 1e-4f) quiet_ = 0;
  else if (const int e = int(p[AMP_ENV_SRC]) - SRC_ENV1; e >= 0 && e < 3 && p[AMP_ENV] > .005f && envelope_[e].running()) quiet_ = 0;      // SHAPES: the pause before the next hit
  else if (++quiet_ > int(kControlRate * .05f)) active_ = false;
}

}  // namespace xxl
