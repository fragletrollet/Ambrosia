#include "core/wavetable.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "core/exp2.h"
#include "plaits/dsp/dsp.h"
#include "stmlib/dsp/units.h"

namespace xxl {

using std::max;
using std::min;
using namespace wave;

// ---- the copies ------------------------------------------------------------

static float kernel[kPhases + 1][kTaps];      // sinc with a Kaiser window, for every 256th of a sample
static float droop[kLevels][129];             // what the kernel takes from each harmonic. Expand puts it back
static float turn[512];                       // one period of a cosine
const float kLevel = .85f;                    // of a full wave in the copies, which can be a little higher than the original

static double Bessel(double x) { double sum = 1, term = 1; for (int i = 1; i < 30; ++i) { term *= x / (2 * i) * (x / (2 * i)); sum += term; } return sum; }
static int HarmonicsOf(int level) { return min(128 >> level, kRaw / 2 - 1); }

void wave::Startup() {
  const double pi = 3.141592653589793;
  for (int p = 0; p <= kPhases; ++p) {
    double k[kTaps], sum = 0;
    for (int j = 0; j < kTaps; ++j) {
      const double t = j - (kTaps / 2 - 1) - double(p) / kPhases, edge = t / (kTaps / 2);
      k[j] = (fabs(t) < 1e-9 ? 1 : sin(pi * t) / (pi * t)) * Bessel(7 * sqrt(max(0.0, 1 - edge * edge)));
      sum += k[j];
    }
    for (int j = 0; j < kTaps; ++j) kernel[p][j] = float(k[j] / sum);
  }
  for (int i = 0; i < 512; ++i) turn[i] = float(cos(pi * i / 256));
  for (int l = 0; l < kLevels; ++l) for (int h = 1; h <= HarmonicsOf(l); ++h) {
    double sum = 0;
    const double w = 2 * pi * h / SizeOf(l);
    for (int p = 0; p < kPhases; p += 4) for (int j = 0; j < kTaps; ++j) sum += kernel[p][j] * cos(w * (j - (kTaps / 2 - 1) - double(p) / kPhases));
    droop[l][h] = float(sum / (kPhases / 4));
  }
}

void wave::Expand(const int16_t* raw, int16_t* bank) {
  float scale = kLevel;
  for (bool again = true; again;) {
    again = false;
    float peak = 0;
    for (int w = 0; w < kWaves; ++w) {
      const int16_t* in = raw + w * kRaw;
      float re[kRaw / 2], im[kRaw / 2];
      for (int h = 1; h < kRaw / 2; ++h) {
        float a = 0, b = 0;
        for (int n = 0; n < kRaw; ++n) { const int k = 2 * h * n & 511; a += in[n] * turn[k]; b += in[n] * turn[(k - 128) & 511]; }
        re[h] = a * (2.0f / kRaw); im[h] = b * (2.0f / kRaw);
      }
      for (int l = 0; l < kLevels; ++l) {
        const int size = SizeOf(l), step = 512 / size;
        float y[512];
        for (int n = 0; n < size; ++n) {
          float sum = 0;
          for (int h = 1; h <= HarmonicsOf(l); ++h) { const int k = h * n * step & 511; sum += (re[h] * turn[k] + im[h] * turn[(k - 128) & 511]) / droop[l][h]; }
          y[n] = sum * scale;
          peak = max(peak, fabsf(y[n]));
        }
        int16_t* out = bank + w * kStride + OffsetOf(l);
        for (int n = 0; n < size + kTaps - 1; ++n) out[n] = int16_t(lrintf(max(-32767.0f, min(32767.0f, y[(n - (kTaps / 2 - 1)) & (size - 1)]))));
      }
    }
    if (peak > 32767.0f) { scale *= 32700.0f / peak; again = true; }      // the whole bank a little softer
  }
}

static uint32_t Little(const uint8_t* p, int bytes) { uint32_t v = 0; for (int i = 0; i < bytes; ++i) v |= uint32_t(p[i]) << 8 * i; return v; }

bool wave::ReadFile(const uint8_t* data, size_t size, int16_t* raw) {
  if (size < 12 || memcmp(data, "RIFF", 4) || memcmp(data + 8, "WAVE", 4)) return false;
  bool format = false;
  for (size_t at = 12; size - at >= 8;) {
    const uint8_t* chunk = data + at;
    const size_t length = Little(chunk + 4, 4), left = size - at - 8;
    if (length > left) return false;
    if (!memcmp(chunk, "fmt ", 4)) {
      if (length < 16) return false;
      const uint32_t kind = Little(chunk + 8, 2);
      format = (kind == 1 || (kind == 0xfffe && length >= 26 && Little(chunk + 32, 2) == 1)) && Little(chunk + 10, 2) == 1 && Little(chunk + 22, 2) == 16;
      if (!format) return false;
    } else if (!memcmp(chunk, "data", 4)) {
      if (!format || length != 2 * kFileSamples) return false;
      for (int i = 0; i < kFileSamples; ++i) raw[i] = int16_t(Little(chunk + 8 + 2 * i, 2));
      return true;
    }
    const size_t whole = 8 + length + (length & 1);
    if (whole > size - at) return false;
    at += whole;
  }
  return false;
}

void wave::WriteFile(const int16_t* raw, uint8_t* data) {
  static const uint8_t head[44] = { 'R', 'I', 'F', 'F', 0x24, 0x80, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 1, 0,
    0x44, 0xac, 0, 0, 0x88, 0x58, 1, 0, 2, 0, 16, 0, 'd', 'a', 't', 'a', 0, 0x80, 0, 0 };
  memcpy(data, head, 44);
  for (int i = 0; i < kFileSamples; ++i) { data[44 + 2 * i] = uint8_t(raw[i]); data[45 + 2 * i] = uint8_t(uint16_t(raw[i]) >> 8); }
}

float WaveSet::Place(float harmonics) const {
  const float at = max(0.0f, min(1.0f, harmonics)) * (count - 1);
  const int whole = min(int(at), max(count - 2, 0));
  return count < 2 ? 0 : whole + max(0.0f, min(1.0f, (at - whole) * 2.0f - .5f));
}

// ---- the oscillator --------------------------------------------------------

// Half-band filter, the same as in core/voice.cc.
static const float h[8] = { 0.31373747f, -0.09309054f, 0.04398898f, -0.02159190f,
                            0.00980408f, -0.00377247f, 0.00106450f, -0.00012586f };
#define SUM8(q) (h[0]*(q[7]+q[8])+h[1]*(q[6]+q[9])+h[2]*(q[5]+q[10])+h[3]*(q[4]+q[11])+ \
    h[4]*(q[3]+q[12])+h[5]*(q[2]+q[13])+h[6]*(q[1]+q[14])+h[7]*(q[0]+q[15]))

const float kTurn = 4294967296.0f;
const int kN = 2 * kBlock;
const float kLate = 7.5f;                     // the filter that leads back from 192 kHz is this late, so the plain way reads as much earlier
const float kGain = .57f / .85f / 32768.0f;   // as loud as the wavetable model of Plaits
enum { PLAIN, FINE, NEXT, SWAPPED };

// Periods to phase. Whole periods do not count.
static inline uint32_t Phase(float periods) { return uint32_t(int32_t((periods - float(int(periods))) * 2147483648.0f)) << 1; }

void WaveOsc::Init() {
  phase_ = sub_phase_ = 0; f_ = f_step_ = f_goal_ = 0; first_ = true; modulated_ = false;
  x_ = y_ = held_ = shift_ = knob_x_ = knob_y_ = place_ = fm_ = fm_step_ = fm_goal_ = sub_ = sub_goal_ = last_ = jump_ = 0;
  memset(tx_, 0, sizeof(tx_)); memset(ty_, 0, sizeof(ty_));
  memset(&read_, 0, sizeof(read_));
  mode_ = PLAIN; at_ = version_ = 0;
  memset(up_, 0, sizeof(up_)); memset(even_, 0, sizeof(even_)); memset(odd_, 0, sizeof(odd_));
  ping_ = high_ = false; decay_ = colour_ = .5f; gate_gain_ = 0;
  gate_.Init(); filter_.Init();
}

static void Follow(float* t, float goal, float depth, const float* audio, float before, bool first) {
  const float top = float(kSide - 1);
  if (first) before = goal;
  const float step = (goal - before) * (1.0f / kN);
  for (int i = 0; i < kN; ++i) {
    before += step;
    t[i] = __builtin_fminf(__builtin_fmaxf(audio ? before + depth * audio[i] : before, 0.0f), 1.0f) * top;
  }
}

void WaveOsc::Start(const WaveSet& set, const WaveKnobs& k, float fm) {
  if (!first_) { f_ = f_goal_; }
  if (version_ != set.version) { version_ = set.version; mode_ = SWAPPED; }
  f_goal_ = min(440.0f / (2.0f * kRate) * Exp2((k.note - 69.0f) * (1.0f / 12.0f)), .25f);
  if (first_) f_ = f_goal_;
  f_step_ = (f_goal_ - f_) * (1.0f / kN);
  Follow(tx_, k.x, k.x_depth, k.x_audio, knob_x_, first_); knob_x_ = k.x;
  Follow(ty_, k.y, k.y_depth, k.y_audio, knob_y_, first_); knob_y_ = k.y;
  if (first_) { x_ = tx_[0]; y_ = ty_[0]; held_ = 0; }
  // Through the banks at no more than one in a millisecond, and never past a whole one within a block.
  const float from = first_ ? k.place : min(place_, float(set.count - 1));
  float to = max(from - .25f, min(from + .25f, k.place));
  int first = int(from);
  if (to < from && float(first) == from && first > 0) --first;
  to = max(float(first), min(float(first + 1), to));
  const int second = min(first + 1, set.count - 1);
  read_.a = set.bank[first]; read_.b = set.bank[second];
  read_.fade = from - first; read_.step = (to - from) * (1.0f / kN);
  read_.two = second != first && (read_.fade > 0 || read_.step > 0);
  if (read_.two && read_.fade == 1.0f && read_.step == 0) { read_.a = read_.b; read_.two = false; }
  place_ = to;
  // The FM knob moves slowly enough not to be heard as steps.
  const float goal = first_ ? fm : fabsf(fm - fm_) < 1e-5f ? fm : fm_ + .05f * (fm - fm_);
  if (first_) fm_ = fm;
  fm_step_ = (goal - fm_) * (1.0f / kN); fm_goal_ = goal;
  modulated_ = fm_ != 0 || goal != 0;
  sub_goal_ = k.sub; if (first_) sub_ = k.sub;
  const bool rising = k.ping && k.trigger && !high_;
  high_ = k.trigger; decay_ = k.decay; colour_ = k.colour;
  if (k.ping && !ping_) { gate_.Init(); filter_.Init(); gate_gain_ = 0; }
  ping_ = k.ping;
  if (rising) gate_.Trigger();
  at_ = 0;
}

template<bool two> void WaveOsc::Run(const Path& p, float* out, int n) {
  uint32_t phase = p.phase;
  float f = p.f, x = x_, y = y_, held = held_, before = shift_, fade = read_.fade;
  const float f_step = p.f_step, fade_step = read_.step * kN / n;
  for (int i = 0; i < n; ++i) {
    const float shift = p.shift ? p.shift[i] : 0.0f;
    // The peak of the speed is held, or strong FM would change copies within each period, which is heard as a haze.
    const float now = fabsf(f + shift - before);
    before = shift;
    held = now > held ? now : held + .0001f * (now - held);
    // The brightest copy whose highest harmonic stays below 72 kHz: what is above 48 folds back to above 24.
    float top = held * 128.0f;
    int l = 0;
    while (top > .75f && l < kLevels - 1) { top *= .5f; ++l; }
    static const uint8_t bits[kLevels] = { 9, 8, 7, 6, 5, 4, 4 };
    static const short offset[kLevels] = { OffsetOf(0), OffsetOf(1), OffsetOf(2), OffsetOf(3), OffsetOf(4), OffsetOf(5), OffsetOf(6) };
    const uint32_t ph = p.shift ? phase + Phase(shift) : phase;
    phase += uint32_t(int32_t(f * kTurn)); f += f_step;
    const float fine = float((ph << bits[l]) >> 8) * (kPhases / 16777216.0f);
    const int row = int(fine);
    const float between = fine - row;
    const float *k0 = kernel[row], *k1 = kernel[row + 1];
    x += .5f * (p.tx[i] - x); y += .5f * (p.ty[i] - y);
    const int xi = min(int(x), kSide - 2), yi = min(int(y), kSide - 2);
    const float xt = x - xi, yt = y - yi, w11 = xt * yt, w10 = xt - w11, w01 = yt - w11, w00 = 1.0f - xt - w01;
    const int at = (yi * kSide + xi) * kStride + offset[l] + int(ph >> (32 - bits[l]));
    float sum = 0;
    const int16_t *q = read_.a + at, *r = q + kSide * kStride;
    if (two) {
      const int16_t *q2 = read_.b + at, *r2 = q2 + kSide * kStride;
      float sum2 = 0;
      for (int j = 0; j < kTaps; ++j) {
        const float k = k0[j] + between * (k1[j] - k0[j]);
        sum += k * (w00 * q[j] + w10 * q[j + kStride] + w01 * r[j] + w11 * r[j + kStride]);
        sum2 += k * (w00 * q2[j] + w10 * q2[j + kStride] + w01 * r2[j] + w11 * r2[j + kStride]);
      }
      sum += fade * (sum2 - sum); fade += fade_step;
    } else {
      for (int j = 0; j < kTaps; ++j) sum += (k0[j] + between * (k1[j] - k0[j])) * (w00 * q[j] + w10 * q[j + kStride] + w01 * r[j] + w11 * r[j + kStride]);
    }
    out[i] = sum * kGain;
  }
  x_ = x; y_ = y; held_ = held; shift_ = before; if (two) read_.fade = fade;
}

void WaveOsc::Render(const float* modulator, float* out) {
  if (!modulated_ || !modulator) {
    fm_ = fm_goal_; shift_ = 0;
    Run({ phase_ - Phase(kLate * f_), f_, f_step_, nullptr, tx_, ty_ }, out, kN);
    Finish(out, PLAIN);
    return;
  }
  const float f = .5f * f_;
  if (mode_ != FINE) {           // fill the filter with what would have been there
    const float x = x_, y = y_, held = held_, fade = read_.fade, step = read_.step;
    float tx[30], ty[30], old[30];
    std::fill(tx, tx + 30, x); std::fill(ty, ty + 30, y);
    read_.step = shift_ = 0;
    Run({ phase_ - Phase(30 * f), f, 0, nullptr, tx, ty }, old, 30);
    for (int i = 0; i < 15; ++i) { even_[i] = old[2 * i]; odd_[i] = old[2 * i + 1]; up_[i] = 0; }
    x_ = x; y_ = y; held_ = held; read_.fade = fade; read_.step = step;
  }
  float shift[2 * kN], tx[2 * kN], ty[2 * kN], y[2 * kN];
  memcpy(up_ + 15, modulator, 4 * kN);
  float fm = fm_, x0 = x_, y0 = y_;
  for (int i = 0; i < kN; ++i) {
    const float* q = up_ + i;
    shift[2 * i] = -2.0f * fm * SUM8(q); fm += .5f * fm_step_;
    shift[2 * i + 1] = -fm * q[8]; fm += .5f * fm_step_;
    tx[2 * i] = .5f * (x0 + tx_[i]); tx[2 * i + 1] = x0 = tx_[i];
    ty[2 * i] = .5f * (y0 + ty_[i]); ty[2 * i + 1] = y0 = ty_[i];
  }
  memmove(up_, up_ + kN, 60);
  fm_ = fm_goal_;
  if (mode_ != FINE) shift_ = shift[0];
  Run({ phase_, f, .25f * f_step_, shift, tx, ty }, y, 2 * kN);
  for (int i = 0; i < kN; ++i) { even_[15 + i] = y[2 * i]; odd_[15 + i] = y[2 * i + 1]; }
  for (int i = 0; i < kN; ++i) { const float* q = even_ + i; out[i] = SUM8(q) + .5f * odd_[i + 7]; }
  memmove(even_, even_ + kN, 60); memmove(odd_, odd_ + kN, 60);
  Finish(out, FINE);
}

// One sample, for two oscillators that wait for each other.
float WaveOsc::Next(float modulator) {
  fm_ += fm_step_;
  const float f = f_ + .5f * at_ * f_step_, shift = -fm_ * modulator;
  if (mode_ != NEXT && at_ == 0) shift_ = shift;
  const float step = read_.step;
  read_.step = step * (1.0f / kN);
  float y;
  Run({ phase_ + Phase((at_ - kLate) * f), f, 0, &shift, tx_ + at_, ty_ + at_ }, &y, 1);
  read_.step = step;
  if (++at_ == kN) fm_ = fm_goal_;
  return y;
}

static inline float Sine(uint32_t phase) {    // error below 1e-6
  const int32_t wrapped = int32_t(phase);
  float x = float(wrapped) * (1.0f / 2147483648.0f);      // -1..1 is one period
  if (x > .5f) x = 1.0f - x; else if (x < -.5f) x = -1.0f - x;
  const float z = x * x;
  return x * (3.14159265f + z * (-5.16771278f + z * (2.55016404f + z * (-.599264529f + z * (.0821458866f - z * .00737043094f)))));
}

void WaveOsc::Finish(float* out, int mode) {
  if (sub_ > 0 || sub_goal_ > 0) {
    const uint32_t step = uint32_t(f_ * (.5f * kTurn));
    const float s = (sub_goal_ - sub_) * (1.0f / kN);
    uint32_t p = sub_phase_;
    for (int i = 0; i < kN; ++i) { sub_ += s; p += step; out[i] += sub_ * (.5f * Sine(p) - out[i]); }
    sub_ = sub_goal_;
  }
  sub_phase_ += uint32_t(kN * .5f * .5f * (f_ + f_goal_) * kTurn);
  if (!first_ && mode != mode_) jump_ = last_ + jump_ - out[0];
  last_ = out[kN - 1];
  if (jump_ != 0) { for (int i = 0; i < kN; ++i) { out[i] += jump_; jump_ *= .95f; } if (fabsf(jump_) < 1e-7f) jump_ = 0; }
  mode_ = mode; first_ = false;
  // Advance exactly as Run does, so that the blocks join.
  float f = f_; uint32_t p = phase_;
  for (int i = 0; i < kN; ++i) { p += uint32_t(int32_t(f * kTurn)); f += f_step_; }
  phase_ = p;
  if (!ping_) return;
  // The same numbers as in plaits::Voice, which works at 48 kHz.
  const float short_decay = 200.0f * kBlock / kRate * Exp2(-8.0f * decay_);
  const float tail = 20.0f * kBlock / kRate * Exp2(-6.0f * decay_ + colour_) - short_decay;
  gate_.ProcessPing(f_goal_ * 2.0f * kBlock * 2.0f, short_decay, tail, colour_);
  const float gain = gate_.gain(), step = (gain - gate_gain_) * (1.0f / kN), bleed = gate_.hf_bleed();
  filter_.set_f_q<stmlib::FREQUENCY_DIRTY>(.5f * gate_.frequency(), .4f);
  for (int i = 0; i < kN; ++i) {
    gate_gain_ += step;
    const float s = out[i] * gate_gain_, low = filter_.Process<stmlib::FILTER_MODE_LOW_PASS>(s);
    out[i] = low + (s - low) * bleed;
  }
  gate_gain_ = gain;
}

}  // namespace xxl
