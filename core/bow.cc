#include "core/bow.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace xxl {

static const float kFs = 48000.0f, kTurn = 6.2831853f;

void Bow::Init(uint32_t seed) {
  memset(this, 0, sizeof(*this));
  seed_ = seed * 7919u + 11;
  for (int i = 0; i < 4; ++i) Dice();
  // The box: wide tones from below the lowest string up to where a voice would begin, and then only a soft grain.
  static const float f[kLow] = { 33, 44, 58, 76, 98, 128, 165, 215, 280, 365 }, g[kLow] = { .9f, 1.2f, 1.35f, 1.25f, 1, .9f, .95f, 1, .85f, .7f };
  for (int i = 0; i < kTones; ++i) {
    const bool low = i < kLow;
    const float hz = low ? f[i] * (1 + .07f * Dice()) : 430 * powf(6.5f, (i - kLow + .4f * Dice()) / (kHigh - 1)), q = low ? 3.2f : 6.0f;
    const float loss = .5f * kTurn * hz / q, r = expf(-loss / kFs), w = kTurn * hz / kFs;
    cos_[i] = r * cosf(w); sin_[i] = r * sinf(w);
    out_[i] = 2 * loss / kFs * (low ? g[i] : .62f * powf(hz / 400, -1.1f) * (1 + .5f * Dice())) * ((i & 1) ? -1 : 1);
  }
  for (Walk& w : walk_) w.at = 1;
  mix_ = -1; hz_ = 0; press_ = 1;
}

void Bow::Quiet() {
  memset(nut_, 0, sizeof(nut_)); memset(bridge_, 0, sizeof(bridge_)); memset(re_, 0, sizeof(re_)); memset(im_, 0, sizeof(im_));
  lp_ = grit_ = slide_[0] = slide_[1] = hiss_[0] = hiss_[1] = hiss_[2] = dust_ = direct_[0] = direct_[1] = top_ = dc_ = fade_ = 0; mix_ = -1; on_ = stroke_ = false; lift_ = 0;
}

// From one chance value to the next in so many seconds: -1..1, no corners that can be heard.
float Bow::Roam(int i, float seconds) {
  Walk& w = walk_[i];
  if (w.at >= 1) { w.from = w.to; w.to = Dice() + .5f * Dice(); w.at = 0; w.step = 1 / (seconds * kFs / 12 * (1 + .4f * Dice())); }
  w.at += w.step;
  const float t = std::min(w.at, 1.0f);
  return w.from + (w.to - w.from) * t * t * (3 - 2 * t);
}

void Bow::Stroke() { stroke_ = true; }

void Bow::Tune(const Knobs& k) {
  hz_ = k.hz; ring_ = k.ring; place_ = k.place;
  length_ = kFs / hz_;
  // Losses: t seconds to -60 dB for the lowest tone, and a pole in the way back that is right at 2 kHz.
  const float t = 3.4f * ring_ * powf(hz_ / 41, -.35f), w = kTurn * 2000 / kFs, extra = 6.9f / t * 2.7f / hz_, c = 2 * extra / (w * w);
  keep_ = expf(-6.9f / t / hz_);
  soft_ = std::min((1 + 2 * c - sqrtf(1 + 4 * c)) / (2 * c), .8f);      // a / (1 - a)^2 = c
  const float u = kTurn * hz_ / kFs, late = atan2f(soft_ * sinf(u), 1 - soft_ * cosf(u)) / u;      // the pole's own delay
  const float beta = .15f - .10f * k.place;
  short_ = std::max(beta * length_, 3.0f);
  long_ = length_ - short_ - late;
}

// The motion of a bowed string (Helmholtz): one corner that runs around, a saw in each line. So it speaks at once, on every note.
void Bow::Seed(float speed) {
  const float share = short_ / length_, k = .7f * speed / share;
  for (int i = 0; i < kLine; ++i) {
    nut_[i] = bridge_[i] = 0;
  }
  for (int i = 1; i < kLine && i < length_ + 8; ++i) {
    float p = -i / length_; p -= floorf(p);
    float q = p - share; q -= floorf(q);
    bridge_[(at_ - i) & (kLine - 1)] = k * (p - .5f);
    nut_[(at_ - i) & (kLine - 1)] = -k * (q - .5f);
  }
  lp_ = 0; held_ = true;
}

// How loud this box makes a saw of this pitch, as the ear hears it: so that every note and every instrument is as loud as the next.
float Bow::Loudness(float hz) const {
  float sum = 0;
  for (int h = 1; h <= 24; ++h) {
    const float f = h * hz; if (f > 4000) break;
    const float w = kTurn * f / kFs, c1 = cosf(w), s1 = sinf(w); float re = 0, im = 0;
    for (int i = 0; i < kTones; ++i) {      // the imaginary part of 1 / (1 - (c + js) z^-1)
      const float g = cos_[i], s = sin_[i], rr = g * g + s * s, x = 1 - 2 * g * c1 + rr * (c1 * c1 - s1 * s1), y = 2 * g * s1 - rr * 2 * s1 * c1, n = out_[i] * s / (x * x + y * y);
      re += n * (c1 * x - s1 * y); im -= n * (s1 * x + c1 * y);
    }
    const float ear = f * f / (f * f + 1600), top = 1 / (1 + f * f / (3000.0f * 3000.0f));
    sum += (re * re + im * im) * ear * ear * top / (h * h);
  }
  return sqrtf(sum);
}

void Bow::Process(const Knobs& k, float* x, float mix, int n) {
  if (!(k.hz > 15)) return;
  Knobs now = k; now.hz = std::min(k.hz, 1900.0f); if (on_ && k.down) now.ring = 1.5f;      // RING is how long the string sounds once the bow has left it
  const float wild = 2 * k.uneven;      // 1 = as in the recordings of real basses
  // The hand: pitch, speed and pressure wander, each in its own time.
  const float a = Roam(0, .11f), b = Roam(1, .26f), c = Roam(2, .7f), d = Roam(3, .07f), e = Roam(4, .35f), f = Roam(5, .4f);
  now.hz *= 1 + wild * .0011f * f;
  if (fabsf(now.hz - hz_) > 1e-5f * hz_ || fabsf(now.ring - ring_) > .001f || fabsf(k.place - place_) > .001f) Tune(now);
  if (fabsf(now.hz - even_hz_) > .02f * even_hz_) { even_ = 1.0f / (Loudness(now.hz) + 1e-4f); even_hz_ = now.hz; }
  if (stroke_) {      // lift what still sounds for a moment, then begin, a little late, as people do
    stroke_ = false; lift_ = on_ || fade_ > .01f ? 240 : 0; late_ = int(wild * .05f * kFs * Dice() * Dice()); on_ = false;
  }
  const float quick = exp2f(wild * .11f * (1.3f * a + 1.7f * b + 1.9f * c));
  const float speed = .36f * (.13f + .87f * k.speed) * quick, press = (.8f + .75f * k.press) * std::min(.1f / (.15f - .10f * k.place), 1.8f) * (.75f + .5f * k.speed) * std::max(1 + wild * (.05f * d + .09f * e), .45f);
  if (!on_ && lift_ <= 0 && k.down && late_ <= 0) { Seed(speed); on_ = true; speed_ = speed; press_ = 2 * press; fade_ = 0; }
  if (!k.down) { on_ = false; late_ = 0; }
  if (mix_ < 0) mix_ = mix;
  const float step = (mix - mix_) / n, calm = std::min(150 / now.hz, 1.0f), rough = (.2f + 1.5f * k.hair * k.hair) * calm, hairs = 1.6f * k.hair * k.hair * calm, skip = .14f * k.hair * calm, hiss = .10f * k.hair * k.hair * calm, dust = .5f * std::max(k.hair - .5f, 0.0f) * calm;
  const float share = short_ / length_, scale = even_ * share * exp2f(.9f * (k.place - .5f));
  for (int i = 0; i < n; ++i) {
    speed_ += .0008f * (speed - speed_); press_ += .0004f * (press - press_);
    const auto Read = [&](const float* line, float back) {
      const int whole = int(back); const float t = back - whole; const int j = at_ - whole;
      const float p0 = line[(j + 1) & (kLine - 1)], p1 = line[j & (kLine - 1)], p2 = line[(j - 1) & (kLine - 1)], p3 = line[(j - 2) & (kLine - 1)];
      return p1 + .5f * t * (p2 - p0 + t * (2 * p0 - 5 * p1 + 4 * p2 - p3 + t * (3 * (p1 - p2) + p3 - p0)));
    };
    const float from_bridge = -Read(bridge_, short_);
    lp_ += (1 - soft_) * (Read(nut_, long_) - lp_);
    const float from_nut = -keep_ * lp_, v = from_bridge + from_nut;
    float force = .02f * x[i], slid = 0;
    if (on_) {
      // Sticks as long as the grip holds; when it slips, the grip falls with the speed of the slide.
      grit_ += .3f * (Dice() - grit_);
      const float P = press_ * speed_ * (1 + rough * .6f * grit_), d = speed_ - v - force, way = d < 0 ? -1 : 1, size = fabsf(d), hold = .8f * (1 + bite_), ease = .3f * std::max(speed_, .01f) + 1e-4f;
      bool slip = !(size <= P * hold && (held_ || size <= P * .2f));
      if (slip) {
        const float B = ease + P * .2f - size, C = (P * hold - size) * ease, q = B * B - 4 * C, u = q < 0 ? 0 : .5f * (-B + sqrtf(q));
        if (u <= 0) slip = false;
        else {
          grab_ += .45f * (Dice() - grab_);
          if (held_) { bite_ = skip * Dice(); const float r = Dice(); if (r > .6f) dust_ += dust * r * r * r * r * Dice(); }
          force += way * (size - u) * (1 + hairs * grab_); slid = 1;
        }
      }
      if (!slip) force += d;
      held_ = !slip;
    }
    bridge_[at_] = from_nut + .5f * force; nut_[at_] = from_bridge + .5f * force;
    const float string = bridge_[at_] * scale;
    at_ = (at_ + 1) & (kLine - 1);
    // Hair in the air: opens with every slide.
    slide_[0] += .21f * (slid * speed_ - slide_[0]); slide_[1] += .0033f * (slid * speed_ - slide_[1]);
    const float noise = Dice() * (slide_[0] + .25f * slide_[1]);
    hiss_[0] += .045f * (noise - hiss_[0]); hiss_[1] += .22f * (noise - hiss_[0] - hiss_[1]); hiss_[2] += .22f * (hiss_[1] - hiss_[2]);
    dust_ *= .6f;
    float y = 0;
    for (int j = 0; j < kTones; ++j) {
      const float p = cos_[j] * re_[j] - sin_[j] * im_[j] + string, q = sin_[j] * re_[j] + cos_[j] * im_[j];
      re_[j] = p; im_[j] = q; y += out_[j] * q;
    }
    direct_[0] += .0124f * (string - direct_[0]); direct_[1] += .0124f * (direct_[0] - direct_[1]);
    y += .16f * direct_[1] + hiss * hiss_[2] * 4 * even_ + .1f * dust_ * speed_ * even_;
    top_ += .34f * (y - top_);
    if (lift_ > 0) { --lift_; fade_ *= .985f; } else if (late_ > 0) { --late_; fade_ *= .999f; } else fade_ += .0009f * (1 - fade_);
    mix_ += step;
    x[i] += mix_ * (4.0f * top_ * fade_ - x[i]);
  }
}

}  // namespace xxl
