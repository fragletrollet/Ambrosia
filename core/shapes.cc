#include "core/shapes.h"

#include <algorithm>
#include <cmath>

#include "core/modulation.h"

namespace xxl {

using std::max;
using std::min;

const char* const kShapeNames[kNumShapes] = { "BOUNCE", "IRREGULAR", "GATES", "REVERSE", "RINGING", "RIPPLE", "STEPS", "STICK-SLIP" };

namespace {
// How the curve goes from one corner to the next.
enum Way { LINE, FALL, RISE, ROUND, STAY };
struct Corner { float x, y; Way way; };
struct Drawing {
  enum { MOST = 64 };
  Corner c[MOST]; int n;
  float from, to;      // what goes round while the key is down. The same twice = it waits there
  void Add(float x, float y, Way way) { if (n < MOST) c[n++] = Corner{ x, y, way }; }
  void Hit(float x, float y, float end, float low) { Add(x, y, FALL); Add(end, low, STAY); }
  void Block(float x, float y, float end) { Add(x, y, STAY); Add(end, 0, STAY); }
};

struct Drawings {
  Drawing d[kNumShapes];
  Drawings() {
    for (Drawing& q : d) q.n = 0;
    { // A ball that is dropped: each time sooner and lower.
      Drawing& q = d[SHAPE_BOUNCE]; float x = 0, step = .24f, y = 1;
      for (int i = 0; i < 15; ++i) {
        if (i == 5) q.from = x;
        if (i == 8) q.to = x;      // a hand that keeps it going
        q.Hit(x, y, min(x + min(step, .1f), 1.0f), 0); x += step; step *= .765f; y *= .87f;
      }
      q.Add(1, 0, STAY);
    }
    { // Something that falls down the stairs.
      Drawing& q = d[SHAPE_STUMBLE];
      static const float hit[][2] = { { 0, .8f }, { .1f, .35f }, { .17f, 1 }, { .3f, .5f }, { .345f, .3f }, { .385f, .75f }, { .56f, 1 }, { .66f, .25f }, { .7f, .6f }, { .83f, .4f }, { .865f, .18f }, { .9f, .3f }, { 1, 0 } };
      for (int i = 0; i < 12; ++i) q.Hit(hit[i][0], hit[i][1], min(hit[i][0] + .08f, hit[i + 1][0]), 0);
      q.Add(1, 0, STAY); q.from = .17f; q.to = .83f;
    }
    { // A worn disc: hard blocks with nothing between them, and a stretch where it catches.
      Drawing& q = d[SHAPE_STUTTER];
      q.Block(0, 1, .07f); q.Block(.125f, 1, .175f); q.Block(.25f, .7f, .28f); q.Block(.3125f, .7f, .34f); q.Block(.375f, 1, .5f);
      for (int i = 0; i < 8; ++i) q.Block(.5625f + i * .03125f, .35f + .08f * i, .5625f + (i + .5f) * .03125f);
      q.Block(.8125f, 1, .95f); q.Add(1, 0, STAY); q.from = 0; q.to = .8125f;
    }
    { // Backwards up to the edge, nothing, and then the hit. The key holds the silence.
      Drawing& q = d[SHAPE_SLAP];
      q.Add(0, 0, RISE); q.Add(.58f, 1, STAY); q.Add(.581f, 0, STAY); q.Hit(.7f, 1, 1, 0); q.from = q.to = .69f;
    }
    { // A spring that is let go: wide and quick at first, and slower as it dies.
      Drawing& q = d[SHAPE_WOBBLE]; float x = 0, step = .036f, swing = .5f, middle = .5f;
      for (int i = 0; x < .97f && i < 30; ++i) {
        if (i == 6) q.from = x;
        if (i == 10) q.to = x;
        q.Add(x, middle + (i % 2 ? -swing : swing), ROUND); x += step; step *= 1.07f; swing *= .87f; middle *= .945f;
      }
      q.Add(1, 0, STAY);
    }
    { // In, a catch, out with a shiver.
      Drawing& q = d[SHAPE_SIGH];
      static const float c[][2] = { { 0, 0 }, { .15f, .42f }, { .21f, .3f }, { .36f, 1 }, { .41f, .84f }, { .46f, 1 }, { .52f, .72f }, { .56f, .8f }, { .63f, .52f }, { .67f, .59f }, { .75f, .3f }, { .79f, .36f }, { .88f, .12f }, { .91f, .15f }, { 1, 0 } };
      for (const float* k : c) q.Add(k[0], k[1], ROUND);
      q.from = .36f; q.to = .46f;
    }
    { // Two up and one down: a tune, when it moves a pitch by 24 semitones, and a slide back to the floor.
      Drawing& q = d[SHAPE_STAIRS];
      static const float y[] = { 7 / 24.f, 12 / 24.f, 10 / 24.f, 15 / 24.f, 12 / 24.f, 19 / 24.f, 15 / 24.f, 22 / 24.f, 19 / 24.f, 1 };      // in a minor chord over two octaves
      for (int i = 0; i < 10; ++i) { q.Add(.08f * i, y[i], STAY); q.Add(.08f * i + .068f, y[i], ROUND); }
      q.Add(.8f, 1, ROUND); q.Add(1, 0, STAY); q.from = .16f; q.to = .64f;
    }
    { // Wood on wood: it sticks, gives way, and sticks again, quicker as the push grows.
      Drawing& q = d[SHAPE_CREAK]; float x = 0;
      static const float step[] = { .11f, .085f, .1f, .06f, .05f, .065f, .04f, .03f, .035f, .025f, .03f, .022f, .03f, .035f, .05f, .045f, .07f, .09f };
      float sum = 0; for (float s : step) sum += s;
      for (int i = 0; i < 18; ++i) {
        if (i == 6) q.from = x;
        if (i == 13) q.to = x;
        const float place = (i + .5f) / 18, top = .45f + .55f * sinf(3.1416f * min(place * 1.15f, 1.0f)) * (i % 3 == 1 ? .8f : 1), low = top * (i % 4 == 2 ? .15f : .45f);
        q.Add(x, low, LINE); x += step[i] / sum; q.Add(x - .0005f, top * (i > 15 ? .6f : 1), STAY);
      }
      q.Add(1, 0, STAY);
    }
  }
};
const Drawings& All() { static const Drawings all; return all; }

float Read(const Drawing& q, float x, short* at) {
  int i = *at;
  if (i >= q.n || q.c[i].x > x) i = 0;
  while (i + 1 < q.n && q.c[i + 1].x <= x) ++i;
  *at = short(i);
  const Corner& a = q.c[i];
  if (i + 1 >= q.n || a.way == STAY) return a.y;
  const Corner& b = q.c[i + 1];
  float t = (x - a.x) / max(b.x - a.x, 1e-6f); const float u = 1 - t;
  switch (a.way) { case FALL: t = 1 - u * u * u * u; break; case RISE: t = t * t * t; break; case ROUND: t = t * t * (3 - 2 * t); break; default: break; }
  return a.y + (b.y - a.y) * t;
}

// The slider: 70 % of the way each shape is pure, and then it goes over into the next.
void Mix(float slider, int* first, float* second) {
  const float s = max(0.0f, min(kNumShapes - 1.0f, slider * kNumShapes - .5f)); const int i = min(int(s), kNumShapes - 2);
  *first = i; *second = max(0.0f, min(1.0f, (s - i - .35f) / .3f));
}
enum { TIME = 0, SHAPE = 3, WARP = 6, BEND = 9, VARY = 12, HOLD = 15 };
float Power(float slider, float octaves) { return exp2f((slider - .5f) * 2 * octaves); }
}  // namespace

float ShapeAt(float slider, int* shape) { float m; Mix(slider, shape, &m); if (m >= 1) { ++*shape; m = 0; } return m; }

float ShapeSeconds(float slider) { return .1f * exp2f(8 * slider); }

float ShapeKeyUp(const float* p) {
  int i; float m; Mix(p[SHAPE], &i, &m); const Drawing* const d = All().d + i;
  return powf(d[0].to + m * (d[1].to - d[0].to), 1 / Power(p[WARP], 1.5f));
}

float ShapeEnvelope::Random() { seed_ = seed_ * 1664525u + 1013904223u; return int32_t(seed_) * (1 / 2147483648.0f); }

float ShapeEnvelope::Process(const float* p, bool rising, bool gate, float speed) {
  const int hold = ShapeHold(p[HOLD]);
  if (rising) { at_ = 0; running_ = true; }
  if (rising || (at_ >= 1 && running_ && hold == HOLD_LOOP && gate)) {
    at_ = rising ? 0 : at_ - 1;
    warp_ = Random(); bend_ = Random(); hurry_ = Random();      // drawn each time, so that VARY can be turned while it plays
  }
  float want = 0;
  if (running_) {
    int i; float m; Mix(p[SHAPE], &i, &m); const Drawing* const d = All().d + i;
    const float warp = Power(p[WARP] + .5f * p[VARY] * warp_, 1.5f);
    const float x = powf(min(at_, 1.0f), warp);
    want = Read(d[0], x, corner_); if (m > 0) want += m * (Read(d[1], x, corner_ + 1) - want);
    want = want > 1e-4f ? powf(min(want, 1.0f), Power(1 - p[BEND] + .5f * p[VARY] * bend_, 2)) : 0;
    if (at_ >= 1) { running_ = false; want = 0; }
    const float step = min(speed * Power(.5f + .5f * p[VARY] * hurry_, 1) / (ShapeSeconds(p[TIME]) * kControlRate), .5f);
    if (hold == HOLD_KEY && gate) {
      const float from = d[0].from + m * (d[1].from - d[0].from), to = d[0].to + m * (d[1].to - d[0].to), end = powf(to, 1 / warp);
      if (at_ < end) { at_ += step; if (at_ >= end) { const float start = powf(from, 1 / warp), length = end - start; at_ = length < step ? end : start + min(at_ - end, .5f * length); } }
      else if (from < to && at_ < end + step) at_ = powf(from, 1 / warp);
      else if (at_ > end + step) at_ += step;      // the slider moved the place away: on to the end
    } else at_ += step;
  }
  // From silence to full in no less than 1 ms, so that an edge is a hit and not a click.
  const float most = .25f * speed;
  value_ += max(-most, min(most, want - value_));
  return value_;
}

}  // namespace xxl
