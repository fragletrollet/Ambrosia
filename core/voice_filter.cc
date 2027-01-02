#include "core/voice_filter.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace xxl {

static const float kRate = 48000.0f, kPi = 3.14159265f;
static inline float Soft(float x) { return x / sqrtf(1.0f + x * x); }

float ClimbHz(float move) {
  const float m = 2.0f * move - 1.0f, hz = .01f * (exp2f(8.643856f * fabsf(m)) - 1.0f);      // up to 4 Hz
  return m < 0 ? -hz : hz;
}

float VibeHz(float move) { return .05f * exp2f(6.9068906f * move); }

// u, o, a, e, i: where the resonances are, as log2, and how strong.
static const float kHz[5][4] = { { 8.228819f, 9.764872f, 11.129283f, 11.688250f }, { 9.154818f, 9.714246f, 11.234817f, 11.688250f }, { 9.511753f, 10.090112f, 11.252665f, 11.731319f },
  { 9.049849f, 10.845490f, 11.276124f, 11.773139f }, { 8.076816f, 11.161132f, 11.555548f, 11.853310f } };
static const float kLevel[5][4] = { { 1, .45f, .12f, .08f }, { 1, .6f, .15f, .1f }, { 1, .8f, .3f, .16f }, { 1, .6f, .45f, .2f }, { 1, .5f, .45f, .25f } };
static const float kWidth[4] = { 70, 100, 150, 220 };

void VoiceFilter::Init(int index) {
  memset(static_cast<void*>(this), 0, sizeof(*this));
  size_ = -.065f + .012f * float((index * 7) % 11 - 5);      // in octaves
  loud_ = 1;
  spectral_.Init(index * 7919u + 17);
  Start();
}

void VoiceFilter::Start() {
  memset(all_, 0, sizeof(all_)); memset(ax_, 0, sizeof(ax_)); memset(ay_, 0, sizeof(ay_)); memset(bx_, 0, sizeof(bx_)); memset(by_, 0, sizeof(by_));
  memset(low_, 0, sizeof(low_)); memset(band_, 0, sizeof(band_));
  back_ = slow_ = late_ = chest_ = 0;
  first_ = true; lit_ = false;
  spectral_.Start();
}

// 700 Hz is the middle. The lamp moves it 1.3 octaves either way, and stays longer at the ends than a sine.
void VoiceFilter::Vibe(const float* in, float* out, float feedback, float phase, int n) {
  static const float spread[4] = { .276347f, .638681f, 1.488738f, 3.443558f };
  const float l = .5f + .5f * sinf(2 * kPi * phase), hz = 700 * exp2f(2.6f * (l * l * (3 - 2 * l)) - 1.3f);
  float d[4];
  for (int k = 0; k < 4; ++k) { const float g = tanf(kPi * hz * spread[k] / kRate), c = (g - 1) / (g + 1); if (!lit_) c_[k] = c; d[k] = (c - c_[k]) / n; }
  lit_ = true;
  for (int i = 0; i < n; ++i) {
    float x = in[i] + feedback * Soft(back_);
    for (int k = 0; k < 8; ++k) { const float c = c_[k >> 1], y = c * x + all_[k]; all_[k] = x - c * y; x = Soft(.7f * y + .05f) * (1 / .7f) - .0713395161f; }
    for (int k = 0; k < 4; ++k) c_[k] += d[k];
    back_ = x; out[i] = .5f * (in[i] + x);
  }
}

void VoiceFilter::Climb(const float* in, float* out, float feedback, float hz, int n) {
  // (tan(pi f / 48000) - 1) / (tan(pi f / 48000) + 1) for 60 Hz and up, each .58 of an octave above the one before
  static const float c[kStages] = { -.992177f, -.988328f, -.982602f, -.974103f, -.961532f, -.943029f, -.915993f, -.876888f, -.821117f, -.743043f, -.636189f, -.493377f, -.305493f, -.054606f };
  static const float a[4] = { .47940087f, .87621850f, .97659757f, .99749926f }, b[4] = { .16175849f, .73302896f, .94534970f, .99059915f };
  // At such a speed the turn is as good as a straight line within a block.
  const float from = 2 * kPi * phase_;
  phase_ += hz * n / kRate; phase_ -= floorf(phase_);
  const float turn = 2 * kPi * hz * n / kRate;
  float co = cosf(from), si = sinf(from);
  const float dc = (cosf(from + turn) - co) / n, ds = (sinf(from + turn) - si) / n;
  for (int i = 0; i < n; ++i) {
    slow_ += .00105f * (back_ - slow_);      // below 8 Hz the two chains are not a quarter turn apart, and the loop would howl there
    float x = in[i] + feedback * Soft(back_ - slow_);
    for (int k = 0; k < kStages; ++k) { const float y = c[k] * x + all_[k]; all_[k] = x - c[k] * y; x = y; }
    float p = x, q = x;
    for (int k = 0; k < 4; ++k) {
      const float y = a[k] * (p + ay_[k][1]) - ax_[k][1]; ax_[k][1] = ax_[k][0]; ax_[k][0] = p; ay_[k][1] = ay_[k][0]; ay_[k][0] = p = y;
      const float z = b[k] * (q + by_[k][1]) - bx_[k][1]; bx_[k][1] = bx_[k][0]; bx_[k][0] = q; by_[k][1] = by_[k][0]; by_[k][0] = q = z;
    }
    back_ = late_ * co + q * si; late_ = p;
    co += dc; si += ds;
    out[i] = .5f * (in[i] + back_);
  }
}

void VoiceFilter::Mouth(const float* in, float* out, float more, float move, int n) {
  const float at = std::min(std::max(move, 0.0f), .9999f) * 4; const int v = int(at); const float f = at - v;
  // floor: of what came in, more when hardly anything gets through. A high note may have no partial in any of the resonances.
  const float wide = (1.0f - .4f * more) * exp2f(.5f * size_), chest = .5f * (1.0f - .7f * more), floor = .008f * loud_ * loud_;
  for (int k = 0; k < kBands; ++k) {
    const float hz = exp2f(kHz[v][k] + f * (kHz[v + 1][k] - kHz[v][k]) + size_), g = tanf(kPi * hz / kRate), r = kWidth[k] * wide / hz;
    g_[k] = g; k_[k] = r; a_[k] = 1.0f / (1.0f + g * (g + r)); w_[k] = 2.2f * r * (k & 1 ? -1 : 1) * (kLevel[v][k] + f * (kLevel[v + 1][k] - kLevel[v][k]));
  }
  for (int i = 0; i < n; ++i) {
    const float x = Soft(1.6f * in[i]); float y = 0;
    for (int k = 0; k < kBands; ++k) {
      const float u = a_[k] * (band_[k] + g_[k] * (x - low_[k])), l = low_[k] + g_[k] * u;
      band_[k] = 2 * u - band_[k]; low_[k] = 2 * l - low_[k]; y += w_[k] * u;
    }
    chest_ += .0209f * (in[i] - chest_);      // what lies under the first resonance
    out[i] = y + chest * chest_ + floor * in[i];
  }
}

void VoiceFilter::Process(float* x, int type, float amount, float move, float phase, const Note& note, int n) {
  if (type < 0 || type >= kNumVoiceFilters) type = VFX_OFF;
  if (!type && !type_) { first_ = false; return; }
  const bool first = first_; first_ = false;
  if (first) phase_ = phase;
  // Another type: the old one fades out and the new one in, within some ms each.
  if (type != type_ && (first || fade_ <= 0 || !type_)) {
    Start(); first_ = false;
    phase_ = phase;
    type_ = type; fade_ = first ? 1 : 0; amount_ = amount; move_ = move; loud_ = type == VFX_MOUTH ? 1.5f : 1.3f; in_power_ = out_power_ = 0;
    if (!type) return;
  }
  if (type_ == VFX_SPECTRAL) {
    if (first) { amount_ = amount; move_ = move; }
    amount_ += .06f * (amount - amount_); move_ += .06f * (move - move_);
    const float from = fade_, to = fade_ = type == type_ ? std::min(fade_ + .05f, 1.0f) : std::max(fade_ - .05f, 0.0f), dm = (to - from) / n; float m = from, wet[32];
    if (note.strike || first) spectral_.Strike(note.velocity);
    spectral_.Process(x, wet, move_, amount_, .3f, note.hz, n);
    for (int i = 0; i < n; ++i) { m += dm; x[i] += m * (wet[i] - x[i]); }
    if (!type && fade_ <= 0) type_ = VFX_OFF;
    return;
  }
  const float from = fade_ * std::min(amount_ * (type_ == VFX_MOUTH ? 1 / .7f : 2.0f), 1.0f);
  if (first) { amount_ = amount; move_ = move; }
  amount_ += .06f * (amount - amount_); move_ += .06f * (move - move_);
  fade_ = type == type_ ? std::min(fade_ + .05f, 1.0f) : std::max(fade_ - .05f, 0.0f);
  const float to = fade_ * std::min(amount_ * (type_ == VFX_MOUTH ? 1 / .7f : 2.0f), 1.0f);
  float wet[32];
  if (type_ == VFX_CLIMB) Climb(x, wet, .82f * amount_, ClimbHz(move_), n); else if (type_ == VFX_VIBE) Vibe(x, wet, .72f * amount_, phase, n); else Mouth(x, wet, std::max((amount_ - .7f) / .3f, 0.0f), move_, n);
  // As loud as what came in, slowly, so that no setting jumps out. In silence it stays where it was.
  float in = 0, out = 0;
  for (int i = 0; i < n; ++i) { in += x[i] * x[i]; out += wet[i] * wet[i]; }
  in_power_ += .00144f * (in - in_power_); out_power_ += .00144f * (out - out_power_);
  const float loud = loud_;
  if (in_power_ > 1e-5f) loud_ += .0096f * (std::min(std::max(sqrtf(in_power_ / (out_power_ + 1e-7f)), .25f), 8.0f) - loud_);
  const float dl = (loud_ - loud) / n, dm = (to - (first ? to : from)) / n; float l = loud, m = first ? to : from;
  for (int i = 0; i < n; ++i) { l += dl; m += dm; x[i] += m * (l * wet[i] - x[i]); }
  if (!type && fade_ <= 0) type_ = VFX_OFF;
}

}  // namespace xxl
