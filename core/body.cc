#include "core/body.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace xxl {

static const float kFs = 48000.0f, kTurn = 6.2831853f, kLoud = .62f;

// Free vibrations of an even bar, as 1 : 2.757 : 5.404 : 8.933 ... (Euler and Bernoulli).
static inline float Bar(int n) { const float x = n == 0 ? 3.0112f : 2 * n + 3.0f; return x * x / (3.0112f * 3.0112f); }

void Body::Init(uint32_t seed) {
  memset(this, 0, sizeof(*this));
  seed_ = seed * 7919u + 3;
  for (int i = 0; i < kModes; ++i) { odd_[i] = Dice(); phase_[i] = Dice(); }
  Box();
  hz_ = 110; ring_ = 1; place_ = .25f; length_ = 1; mix_ = -1; gain_ = .25f; leant_ = .25f;
}

// The box does not follow the note: a drum's, or the little one of a music box.
void Body::Box() {
  static const float f[2][kBox] = { { 96, 187, 312, 540 }, { 285, 545, 910, 1480 } }, t[kBox] = { .11f, .08f, .05f, .035f };
  for (int i = 0; i < kBox; ++i) { const float r = expf(-3.2f / (t[i] * kFs)), w = kTurn * f[material_ == BODY_TINE][i] / kFs; box_cos_[i] = r * cosf(w); box_sin_[i] = r * sinf(w); }
}

void Body::Quiet() {
  memset(re_, 0, sizeof(re_)); memset(im_, 0, sizeof(im_)); memset(box_re_, 0, sizeof(box_re_)); memset(box_im_, 0, sizeof(box_im_));
  crack_ = bend_ = loud_ = low_ = heard_[0] = heard_[1] = 0; left_ = 0; mix_ = -1;
}

void Body::Set(int material, float hz, float ring, float uneven, float place) {
  if (fabsf(place - leant_) > .004f) { leant_ = place; place_ = std::min(std::max(place, .03f), .97f); if (material == material_) Place(); }
  hz = std::min(std::max(hz, 16.0f), 8000.0f);
  if (material != material_ || fabsf(uneven - uneven_) > 1e-3f) { material_ = material; uneven_ = uneven; Build(); Place(); moved_ = true; }
  if (fabsf(hz - hz_) > 1e-4f * hz_ || fabsf(ring - ring_) > 1e-3f * ring_) { hz_ = hz; ring_ = ring; moved_ = true; }
}

void Body::Build() {
  n_ = 0;
  const auto Add = [&](float ratio, float level, float shape, float uneven) {
    if (n_ >= kModes) return;
    ratio_[n_] = ratio * (1 + uneven * uneven_ * odd_[n_]); level_[n_] = level; shape_[n_] = shape; ++n_; };
  if (material_ == BODY_WOOD) {
    // A hollowed log: the bar's own notes, each split by the grain into an uneven pair, and the sides that flap.
    static const float side[] = { 1.70f, 2.01f, 2.81f, 4.55f, 5.82f, 7.6f, 8.9f };
    for (int i = 0; i < 9; ++i) { Add(Bar(i), 1.0f / (1 + .06f * i), i + 1, i ? .05f : 0); if (i) Add(Bar(i) * 1.021f, .6f / (1 + .06f * i), i + 1.5f, .05f); }
    for (int i = 0; i < 7; ++i) Add(side[i], .5f, i + 1.3f, .04f);
  } else if (material_ == BODY_CLAY) {
    // A pot: the air in it, and far above it the wall.
    static const float wall[] = { 4.92f, 8.58f, 9.81f, 12.19f, 13.01f, 14.55f, 16.80f, 20.3f, 23.9f };
    Add(1, 2.6f, 0, 0); Add(1.52f, .35f, .6f, .03f);          // the mouth, and the hole in the side
    for (int i = 0; i < 9; ++i) { Add(wall[i], .75f / (1 + .05f * i), i + 1, .03f); Add(wall[i] * 1.012f, .4f / (1 + .05f * i), i + 1.4f, .03f); }
  } else if (material_ == BODY_WIRE) {
    // Two stiff steel wires, not quite in tune with each other; the second holds on longer.
    for (int i = 1; i <= 40; ++i) Add(i * sqrtf(1 + 2.2e-4f * i * i), powf(float(i), -.15f), float(i), 0);
    const float apart = 1.0003f + .0016f * uneven_;
    for (int i = 1; i <= 20; ++i) Add(apart * i * sqrtf(1 + 2.2e-4f * i * i), .8f * powf(float(i), -.15f), i + 100.0f, 0);
  } else if (material_ == BODY_TINE) {
    // A steel tooth held at one end, 1 : 6.27 : 17.55, and its neighbours in the comb that hum along.
    Add(1, 1, 0, .002f); Add(1.004f, .25f, 0, .002f); Add(6.27f, .34f, 1, .008f); Add(17.55f, .16f, 2, .008f);
    Add(.8909f, .022f, 0, .003f); Add(1.1225f, .022f, 0, .003f); Add(1.4983f, .018f, 0, .003f); Add(2.0f, .03f, 0, .003f);
  } else {
    // A heavy uneven plate: sums of squares, in close pairs that beat.
    for (int k = 0; k < 2; ++k) for (int a = 1; a < 9; ++a) for (int b = 0; b < 6; ++b) {
      if (k && a > 4) continue;
      const float q = a * a + 1.37f * b * b * 1.9f; if (q > 70) continue;
      Add(powf(q, .93f) * (k ? 1.0042f : 1), (k ? .7f : 1.0f) * (1 + .012f * q), .7f * a + .45f * b, q > 1 ? .035f : 0);
    }
  }
  for (int i = n_; i < kModes; ++i) re_[i] = im_[i] = 0;
  Box();
}

// Losses per second at this frequency: a + b f^c. Seconds to -60 dB: 6.9 divided by this.
float Body::Loss(float f) const {
  const float k = f * .001f;
  if (material_ == BODY_WOOD) return 3.5f + 42.0f * powf(k, 1.15f) + 1.5f * k * k;
  if (material_ == BODY_CLAY) return f < 1.9f * hz_ ? 7.0f + 26.0f * k : 30.0f + 22.0f * k;
  if (material_ == BODY_WIRE) return .92f * powf(hz_ * (1 / 130.8f), .75f) + 3.3f * k + .3f * k * k;
  if (material_ == BODY_TINE) return 2.65f * powf(hz_ * .001f, .45f) * powf(std::max(f / hz_, .8f), .95f);
  return 1.4f + 3.6f * k;
}

void Body::Tune() {
  const bool clay = material_ == BODY_CLAY;
  const float depth = clay ? .16f : material_ == BODY_WOOD ? .018f : material_ >= BODY_WIRE ? .0015f : .006f;      // a hard hit starts sharp
  for (int i = 0; i < n_; ++i) {
    const float f = hz_ * ratio_[i];
    if (f > 16000) { cos_[i] = sin_[i] = 0; continue; }
    const float r = expf(-Loss(f) / (ring_ * kFs)), w = kTurn / kFs * f * (1 + (clay && i > 1 ? .1f : 1.0f) * depth * bend_);
    cos_[i] = r * cosf(w); sin_[i] = r * sinf(w);
  }
}

// How strongly each mode answers at this place.
void Body::Place() {
  // A wire answers as the sine of the place, so near the end it is thin and in the middle hollow. A tooth is always plucked at its tip.
  for (int i = 0; i < n_; ++i) {
    if (material_ >= BODY_WIRE) {
      const float k = shape_[i] > 100 ? shape_[i] - 100 : shape_[i], w = material_ == BODY_WIRE ? .04f + fabsf(sinf(.5f * kTurn * k * (.03f + .47f * place_))) : i > 1 && i < 4 ? powf(6, .25f - place_) : 1;
      out_[i] = .03f * level_[i] * w * (phase_[i] > 0 || i == 0 ? 1 : -1); continue;
    }
    const float w = material_ == BODY_CLAY && i < 2 ? 1 : .25f + .75f * fabsf(cosf(.5f * kTurn * shape_[i] * place_));
    out_[i] = .03f * level_[i] * w * (1 + .35f * uneven_ * phase_[i]) * (phase_[i] > 0 || i == 0 ? 1 : -1);
  }
}

// 1 at A2, less for higher notes.
float Body::Small() const { return std::min(std::max(powf(110 / hz_, .4f), .4f), 1.3f); }

// How loud a strike of force 1 becomes, worked out beforehand: every mode's share of the blow, how long it lasts within a tenth of a second,
// what the box adds at its pitch, and how well the ear hears it there. So every note, material, hardness and place is as loud as the next.
float Body::Loudness(float seconds, float crack) const {
  const float boxed = material_ == BODY_METAL ? .25f : .8f, noise = .35f * crack * crack / (1 - fade_ * fade_);
  float sum = 0;
  for (int i = 0; i < n_ + kBox; ++i) {
    const bool own = i < n_; const int k = i - n_;
    const float f = own ? hz_ * ratio_[i] : atan2f(box_sin_[k], box_cos_[k]) * kFs / kTurn;
    if (f > 16000) continue;
    const float q = f * seconds, blow = fabsf(1 - q * q) < .02f ? .5f : fabsf(sinf(.5f * kTurn * q) / (.5f * kTurn * q * (1 - q * q)));
    const float loss = own ? Loss(f) / ring_ : -logf(box_sin_[k] * box_sin_[k] + box_cos_[k] * box_cos_[k]) * .5f * kFs;
    float a = own ? out_[i] : boxed * .006f;
    if (own) {
      const float damp = expf(-loss / kFs), sharp = i < 2 && material_ == BODY_CLAY ? .16f * bend_ : 0;      // together they are never longer than the shorter; and the hit slides past it
      float power = 0;
      for (int at = 0; at < 3; ++at) {
        const float w = kTurn * f / kFs * (1 + .5f * at * sharp), c1 = cosf(w), s1 = sinf(w), c2 = c1 * c1 - s1 * s1, s2 = 2 * s1 * c1; float re = 1, im = 0;
        for (int b = 0; b < kBox; ++b) {
          const float g = damp * box_cos_[b], h = damp * box_sin_[b], rr = g * g + h * h, x = 1 - 2 * g * c1 + rr * c2, y = 2 * g * s1 - rr * s2, n = boxed * .01f * h / (x * x + y * y);
          re += n * (c1 * x - s1 * y); im -= n * (s1 * x + c1 * y);
        }
        power += re * re + im * im;
        if (sharp < .01f) { power *= 3; break; }
      }
      a *= sqrtf(power / 3);
    }
    const float ear = f * f / (f * f + 6400) * (1 + .58f * f * f / (f * f + 2.25e6f)), x2 = 900 * blow * blow + noise;
    sum += a * a * ear * ear * x2 * (1 - expf(-.2f * loss)) / (.4f * loss);
  }
  return sqrtf(sum);
}

void Body::Strike(float force, float hard, float place) {
  force_ = force; leant_ = place; place_ = std::min(std::max(place + .07f * uneven_ * Dice(), .03f), .97f);      // never twice in the same place
  const bool metal = material_ == BODY_METAL;
  // The harder the hit, the shorter the contact (Hertz: with the fifth root of the speed). Small things get a smaller mallet.
  const float ms = 2.6f * Small() * powf(.08f, hard) * powf(std::max(force, .02f), -.28f) * (metal ? .6f : material_ == BODY_WIRE ? 1.7f : material_ == BODY_TINE ? .5f : 1.0f);
  length_ = left_ = std::max(int(ms * .001f * kFs), 6);
  bend_ = std::min(force * force, 1.0f); moved_ = true;
  fade_ = expf(-1.0f / (kFs * (material_ == BODY_WOOD ? .0035f : material_ == BODY_CLAY ? .0025f : .0012f)));
  const float crack = (.25f + .9f * hard) * (metal || material_ == BODY_TINE ? .5f : material_ == BODY_WIRE ? .3f : 1.0f);
  Place();
  const float even = std::min(kLoud / (Loudness(length_ / kFs, crack) + 1e-6f), 12.0f);
  force_ = force * even; crack_ = crack * force_;
}

void Body::Process(float* x, float mix, int n) {
  // Once per millisecond, and only while something moves.
  if ((count_ -= n) <= 0) {
    count_ += 48;
    bend_ = bend_ > 1e-3f ? bend_ * (material_ == BODY_CLAY ? .9865f : .978f) : 0;
    if (moved_) { Tune(); moved_ = bend_ > 0; }
    // What is played through it comes out about as loud as it went in, whether it meets the body's own notes or falls between them:
    // heard_ is what went in and what came of it. Only listens while something comes in, so that what rings on is left alone.
    if (heard_[0] > 1e-7f) { const float to = std::min(std::max(sqrtf(heard_[0] / (heard_[1] + 1e-9f)), .003f), 12.0f); gain_ *= to > gain_ ? std::min(to / gain_, 1.03f) : std::max(to / gain_, .94f); }
  }
  if (mix_ < 0) mix_ = mix;
  const float step = (mix - mix_) / n;
  const float boxed = material_ == BODY_METAL ? .25f : .8f, scale = material_ == BODY_METAL ? .5f : material_ == BODY_CLAY ? .42f : .6f;      // as loud as the other sounds
  for (int k = 0; k < n; ++k) {
    // A steady tone in tune with the body would grow without end, so the more it rings, the less of the sound gets in. A strike always does.
    const float in = x[k];
    const float over = std::max(loud_ - .9f, 0.0f); const float fed = in * gain_ / (1 + 8 * over * over); float u = fed;
    if (left_) { const float p = 1.0f - float(left_--) / length_; u += force_ * 30.0f / length_ * (1 - cosf(kTurn * p)); }
    if (crack_ > 1e-4f) { const float d = Dice(); u += .9f * crack_ * (d - .55f * low_); low_ = d; crack_ *= fade_; }
    float y = 0;
    for (int i = 0; i < n_; ++i) {
      const float a = cos_[i] * re_[i] - sin_[i] * im_[i] + u, b = sin_[i] * re_[i] + cos_[i] * im_[i];
      re_[i] = a; im_[i] = b; y += out_[i] * b;
    }
    float z = 0;
    for (int i = 0; i < kBox; ++i) {
      const float a = box_cos_[i] * box_re_[i] - box_sin_[i] * box_im_[i] + .01f * (y + .6f * u), b = box_sin_[i] * box_re_[i] + box_cos_[i] * box_im_[i];
      box_re_[i] = a; box_im_[i] = b; z += b;
    }
    const float w = y + boxed * z, v = fabsf(w);
    loud_ += (v > loud_ ? .004f : .0002f) * (v - loud_);
    mix_ += step;
    const float y2 = scale * w / (1 + .15f * v), power = fed * fed;
    came_ += .0004f * (in * in - came_);
    if (came_ > 1e-7f && in * in > .001f * came_) { heard_[0] += .0006f * (power - heard_[0]); heard_[1] += .0006f * (y2 * y2 - heard_[1]); }
    x[k] = in + mix_ * (y2 - in);      // the box gives slightly more on loud hits than it returns
  }
}

}  // namespace xxl
