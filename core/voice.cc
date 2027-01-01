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

// ---- envelopes and modulators: core/modulation.cc ---

void Voice::Envelopes(const float* p, int rising) {
  for (int e = 0; e < 3; ++e)
    source_[SRC_ENV1 + e] = envelope_[e].Process(p + ENV1_TYPE + e * kEnvStride, rising >> e & 1, gate_, !gate_ && trigger_, int(slow_), 1.0f);
}

void Voice::Modulators(const float* all, const Shared& s, bool rising) {
  for (int m = 0; m < 2; ++m) {
    const float* p = all + MOD1_RATE + m * kModStride;
    const int sync = int(p[MOD1_SYNC - MOD1_RATE]);
    const float beats = SyncBeats(sync), f = ModHz(p, s.tempo);
    const float ramp = sync ? float(fmod(s.beats, beats) / beats) : 0;
    source_[SRC_MOD1 + m] = lfo_[m].Process(p, f, sync && s.playing ? &ramp : NULL, rising, gate_);
  }
}

void Voice::IdleModulators(const float* p, const Shared& s) { Modulators(p, s, false); }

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
    drift_[i] = drift_target_[i] = 0;
    lfo_[i].Init();
  }
  up_[2].Init();
  down_.Init();
  down_post_.Init();
  for (int i = 0; i < 2; ++i) warp_[i].Init();
  memset(last_, 0, sizeof(last_));
  memset(fast_, 0, sizeof(fast_));
  memset(mul_audio_, 0, sizeof(mul_audio_));
  memset(source_, 0, sizeof(source_));
  memset(eq_state_, 0, sizeof(eq_state_));
  memset(eq_, 0, sizeof(eq_));
  memset(depth_, 0, sizeof(depth_));
  slots_ = 0;
  memset(mul_, 0, sizeof(mul_));
  post_ = 1;
  for (int i = 0; i < 3; ++i) {
    envelope_[i].Init();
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
  }
  note_ = glide_from >= 0 ? glide_from : note;
  if (!legato || !gate_) { fire_ |= layers; random_ = Random::GetFloat() * 2 - 1; }
  gate_ = active_ = true;
  quiet_ = 0;
}

// Plaits' own order: the four banks of the original start with the newer models.
static inline int Engine(int model) { return (model + 8) % 24; }

static bool NeedsTrigger(int engine) {
  return (engine >= 2 && engine <= 4) || engine >= 19;   // six-operator FM, string, modal, drums
}

void Voice::Oscillator(int o, const float* all, const Shared& s, float* x) {
  const float* p = all + OSC_A_TUNE + o * kOscStride;
#define P(name) p[OSC_A_##name - OSC_A_TUNE]
  // Slow random drift, different in every voice.
  if (Random::GetFloat() < .0003f) drift_target_[o] = Random::GetFloat() * 2 - 1;
  drift_[o] += .0005f * (drift_target_[o] - drift_[o]);
  const float fm = P(FM);
  plaits::Patch patch;
  memset(&patch, 0, sizeof(patch));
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
  patch.lpg_colour = P(COLOUR);
  plaits::Modulations m;
  memset(&m, 0, sizeof(m));
  const int trig = int(P(TRIG));
  m.trigger_patched = trig == 1 || (trig == 0 && NeedsTrigger(patch.engine));
  m.trigger = gate_ && !(fire_ & 1) ? 1.0f : 0.0f;
  if (patch.engine != engine_[o]) {
    // All models share this memory. Six-operator FM adds up whatever the last model left in it.
    // In the firmware this has to be spread over several blocks.
    memset(ram_[o], 0, sizeof(ram_[o]));
    engine_[o] = patch.engine;
  }
  if (patch.engine == 13) {
    // The wavetable model may look at waves 256 to 263, just past the end of its list, with a weight of zero.
    // The list is at the start of its memory. Give it something valid to read there.
    const int16_t** waves = reinterpret_cast<const int16_t**>(ram_[o]);
    for (int i = 256; i < 272; ++i) waves[i] = plaits::wav_integrated_waves;
  }
  plaits::Voice::Frame f[kBlock];
  osc_[o].Render(patch, m, f, kBlock);
  const float sub = P(SUB);
  for (int i = 0; i < kBlock; ++i) x[i] = (f[i].out + sub * (f[i].aux - f[i].out)) * (1.0f / 32768.0f);
#undef P
}

// Both oscillators at double rate, with FM between them. x is replaced by the modulated oscillators.
void Voice::Modulate(const float* p, const Shared& s, float x[2][kBlock]) {
  int source[2];
  bool on[2];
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
    for (int o = 0; o < 2; ++o) if (!ready[o] && ready[from[o]]) { warp_[o].Render(fast_[from[o]], fast_[o]); ready[o] = true; }
  }
  if (!ready[0] || !ready[1]) {
    // Feedback: an oscillator modulates itself, or each modulates the other. The value that does not exist yet
    // is replaced by the mean of the last two. That keeps it calm, as in the DX7.
    for (int o = 0; o < 2; ++o) {
      if (ready[o] || from[o] != o) continue;
      Head h(warp_[o]);
      float z0 = last_[o][0], z1 = last_[o][1];
      for (int i = 0; i < 2 * kBlock; ++i) { const float y = h.Next(.5f * (z0 + z1)); z1 = z0; z0 = fast_[o][i] = y; }
      warp_[o].centre = h.centre; warp_[o].depth = h.depth;
      ready[o] = true;
      const int other = 1 - o;
      if (!ready[other] && from[other] == o) { warp_[other].Render(fast_[o], fast_[other]); ready[other] = true; }
    }
    if (!ready[0]) {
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
    if (!on[o]) continue;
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

// The matrix moves the knobs of this voice: several slots may move the same one, and it stops at the end of its range.
// The envelopes and oscillators are those of the block before, a quarter of a millisecond old.
void Voice::Matrix(const MatrixPlan& m) {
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

void MatrixPlan::Make(const float* params) {
  rows = knobs = num_shared = num_moved = 0; used = 0;
  for (int i = 0; i < kNumSlots; ++i) {
    const float* s = params + SlotParam(i);
    const int from = int(s[0]), to = int(s[1]);
    if (from <= SRC_OFF || from >= NUM_SLOT_SOURCES || to <= 0 || to >= kNumDestinations) continue;
    const Destination& d = kDestinations[to];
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
    const short param = d.param < kNumOld ? d.param : short(kNumOld + d.param - VEQ_LOW_F);      // where the voice keeps it
    row[rows++] = { short(i), short(from), param, d.amount > 2, d.amount, s[2] };
    int k = 0;
    while (k < knobs && knob[k].param != param) ++k;
    if (k == knobs) knob[knobs++] = { param, d.amount <= 2, kParams[d.param].min, kParams[d.param].max };
  }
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
  Matrix(m);
  const float glide = p[VOICE_GLIDE];
  note_ += (glide < .005f ? 1.0f : 1.0f - expf(-3.0f / (2.0f * glide * glide * kControlRate))) * (target_ - note_);
  source_[SRC_KEY] = (note_ - 60.0f) / 60.0f;

  Envelopes(p, rising);
  Modulators(p, s, rising & 4);

  // Two oscillators, then A, B and A x B at double rate.
  float x[2][kBlock], mix[kBlock];
  // One block with the trigger low makes a repeated note a new trigger for Plaits.
  Oscillator(0, p, s, x[0]);
  Oscillator(1, p, s, x[1]);
  fire_ = 0;
  Modulate(p, s, x);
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
  down_.Process(mix);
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
  for (int i = 0; i < n; ++i) {
    const int k = i * kBlock / n;
    const int16_t audio = int16_t(Clamp(out->audio[k], -1, 1) * 32767.0f);
    const int16_t excite = type == 1 ? int16_t(cv * 32767.0f) : type == 3 ? 0 : int16_t(Clamp(x[1][k], -1, 1) * 32767.0f);
    streams_.Process(audio, excite, &sg, &sf);
  }
  slow_ -= n;
  source_[SRC_FOLLOWER] = type == 0 || type == 2 ? min(sg / 32767.0f * 1.5f, 1.0f) : 0.0f;
  float g, bright = 1.0f;
  const float exponential = (powf(10.0f, 3.0f * cv - 3.0f) - .001f) / .999f;
  switch (type) {
    case 1: g = sg / 32896.0f; bright = min(sf / 65535.0f, 1.0f); break;
    case 2: g = cv * min(sg / 32767.0f * 1.5f, 1.2f); break;
    case 3: g = cv * powf(10.0f, 1.55f / 20.0f * (float(sg) - 32767.0f) / 256.0f); break;
    default: g = exponential + response * (cv - exponential); break;
  }
  g = Clamp(g, 0, 4);
  gain_ = first_ ? 0 : gain_ + .5f * (g - gain_);
  brightness_ += .3f * (bright - brightness_);
  level_ = gain_;

  const float place = (index_ & 1 ? 1.0f : -1.0f) * (1.0f - (index_ >> 1) * .11f);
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

  for (int i = 0; i < m.knobs; ++i) smooth_[m.knob[i].param] = knob[i];
  trigger_ = gate_;
  first_ = false;
  // A released voice that has been silent for 50 ms is free again.
  if (gate_ || gain_ > 1e-4f) quiet_ = 0;
  else if (++quiet_ > int(kControlRate * .05f)) active_ = false;
}

}  // namespace xxl
