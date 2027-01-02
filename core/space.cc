#include "core/space.h"

#include "core/space_parts.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace xxl {

// ---- the three spaces ----
namespace {
struct Room {
  float gain, low_f, low, high_f, high;              // dB and two shelves in front
  float edge_f, edge;                                // steep: nothing below, with this much resonance. 0 = none
  float swell, hump, far, hit;                       // seconds to the top of the swell (0 = none), how narrow, corner of its later part, what goes past it
  float predelay; int stages; float stage, grow, blur;      // the chain: how many, the first length, each longer by, how dense
  float size, spread, decay, bass, bass_f, damp;     // the lines: mean length, longest / shortest, seconds, x seconds in the bass, loss of treble per round
  float move, rate, cross;                           // drift in seconds and Hz, how much the sides mix
  int apart; float part, open;                       // how many lines differ between the sides (-1: all) and the last loop: few = it starts in the middle and opens
  float tap, front;                                  // how much of the chain is heard by itself: its end, and its middle
  float trim;                                        // dB, so that all programs are about as loud
};
const Room kRooms[space::kNumSpaces] = {
  { 13.32f, 230, 3.6f, 11013.9f, -14, 0, 0, 0, 0, 0, 0, .0328f, 6, .0015f, 1.7f, .647416f, .124441f, 2, 21.9146f, .924973f, 200, 9627.79f, 0, .6f, 0, 2, .006f, .42f, .38f, .11f, -15.5f },
  { 21.04f, 174.4f, 2.2896f, 5656.7f, -6.1521f, 0, 0, .538159f, .825485f, 6595.05f, 0, .002f, 4, .00678f, 1.5f, .607511f, .079f, 2, 2.497578f, 1.124764f, 200, 10104.5f, .0003f, .5f, .6f, -1, .043f, 0, 0, 0, -14.5f },
  { 20.56f, 248.8f, 4, 4200, -15, 145, 1, .26932f, .059f, 8380, .3f, .0005f, 6, .0021f, 1.5f, .72f, .13236f, 2, 5.397f, .8963f, 490.5f, 22977, 0, .5f, 0, -1, .043f, 0, .5925f, 0, -18.3f },
};
}  // namespace

// ---- the knobs ----
namespace space {
float DecaySeconds(const float* p, int which) { const float r = Clip(p[FX_REVERB], 0, 1); return kRooms[which].decay * (r < .4f ? powf(20, r / .4f - 1) : powf(8, (r - .4f) / .6f)); }
float Scale(const float* p) { const float s = Clip(p[FX_SIZE], 0, 1); return s < .7f ? exp2f(-2 * (1 - s / .7f)) : 1 + .6f * (s - .7f) / .3f; }
float Near(const float* p) { return 1 - 2 * Clip(p[FX_SHAPE], 0, 1); }
float PreDelay(const float* p) { const float t = Clip((p[FX_TIME] - .05f) / .95f, 0, 1); return .5f * t * t; }
float Echoes(const float* p) { return Clip(p[FX_DENSITY], 0, 1) / .85f; }
float Bright(const float* p) { const float f = Clip(p[FX_FEEDBACK], 0, 1); return f < .2f ? f / .2f - 1 : (f - .2f) / .8f; }
float Tone(const float* p) { return 12 * Clip(p[FX_SIZE_RND], -1, 1); }
float Width(const float* p) { return 1 + Clip(p[FX_SHAPE_RND], -1, 1); }
float Movement(const float* p, int which) { const float m = Clip(p[FX_PITCH_RND], -1, 1), own = 1000 * kRooms[which].move; return m < 0 ? own * (1 + m) : own + m; }
}  // namespace space

// ---- parts: core/space_parts.h ----
struct Spaces::State {
  Side side[2];
  uint32_t w, age;
  int which;
  float decay, scale, tone, turn[2], far_k, bass_k, edge_g, edge_h;
  float blur, near, tail, width, hold, dry, wet, damp;
  bool fresh, prime, seed; int leaving, entering;
};

Spaces::Spaces() : s_(static_cast<State*>(calloc(1, sizeof(State)))) {
  if (!s_) abort();
  for (int i = 0; i < space::kNumSpaces; ++i) { program_[i].s = s_; program_[i].which = i; }
}
Spaces::~Spaces() { free(s_); }

static void Forget(Spaces::State& s) {               // silence, from now on
  s.age = 0;
  for (Side& q : s.side) {
    q.low.z = q.high.z = q.tilt[0].z = q.tilt[1].z = 0;
    memset(q.edge, 0, sizeof(q.edge)); memset(q.echo, 0, sizeof(q.echo)); memset(q.treble, 0, sizeof(q.treble)); memset(q.bass, 0, sizeof(q.bass));
  }
}

void Spaces::Program::Reset() {
  State& s = *this->s; const Room& r = kRooms[which];
  s.which = which; Forget(s);
  for (int k = 0; k < 2; ++k) {
    Side& q = s.side[k];
    q.low.Set(r.low_f, r.low, false); q.high.Set(r.high_f, r.high, true);
    for (int i = 0; i < r.stages; ++i) {
      const float other = r.apart < 0 || i == r.stages - 1 ? r.part : 0;
      q.stage_base[i] = r.stage * powf(r.grow, i) * (1 + other * k * (i & 1 ? 1 : -1)) * kFs; q.stage_drift[i].Init(7919 * (i + 1) + 104729 * k, r.rate * (.7f + .11f * i));
    }
    static const float place[8] = { 0, .61f, .27f, .93f, .13f, .74f, .42f, 1 };
    for (int i = 0; i < 8; ++i) {
      const float other = r.apart < 0 ? .03f : i >= 8 - r.apart ? .05f : 0;
      q.base[i] = r.size * powf(r.spread, place[i] - .5f + other * k * (i & 1 ? 1 : -1)) * kFs; q.drift[i].Init(15485863u * (i + 1) + 32452843u * k, r.rate * (.6f + .13f * i));
    }
    if (r.swell > 0) {                               // soft echoes of both signs, growing and fading
      uint32_t h = 2654435761u * (k + 1); float e = 0;
      for (int i = 0; i < kTaps; ++i) {
        h = h * 1664525u + 1013904223u;
        const float t = (i + (h >> 8) / 16777216.0f) / kTaps * 2.6f * r.swell + .004f, x = t / r.swell;
        q.tap_base[i] = t * kFs; q.tap_gain[i] = powf(x * expf(1 - x), r.hump) * (h >> 5 & 1 ? 1 : -1); e += q.tap_gain[i] * q.tap_gain[i];
      }
      for (float& g : q.tap_gain) g /= sqrtf(e);
    }
  }
  s.turn[0] = cosf(r.cross * kPi / 4); s.turn[1] = sinf(r.cross * kPi / 4);
  s.far_k = 1 - expf(-2 * kPi * r.far / kFs); s.bass_k = 1 - expf(-2 * kPi * r.bass_f / kFs);
  s.edge_g = tanf(kPi * r.edge_f / kFs); s.edge_h = r.edge > 0 ? 1 / (1 + s.edge_g / r.edge + s.edge_g * s.edge_g) : 0;
  s.decay = s.scale = -1; s.tone = 99; s.fresh = true; s.seed = false; s.leaving = s.entering = 0; s.hold = 0;
}

static inline float Round(float x) {                 // straight to 0.8, never above 1.5
  const float a = fabsf(x);
  if (a <= .8f) return x;
  const float y = .8f + .7f * (1 - 1 / (1 + (a - .8f) / .7f));
  return x < 0 ? -y : y;
}

void Spaces::Program::Process(const float* p, int played, float* l, float* r, int size) {
  State& s = *this->s; const Room& room = kRooms[which];
  size = std::min(size, 12);
  const float one = 1.0f / size;

  // ---- what the knobs ask for ----
  const float scale = space::Scale(p), decay = space::DecaySeconds(p, which), tone = space::Tone(p);
  if (scale != s.scale || !s.prime) {                // whole prime lengths as soon as the knob stands still
    s.prime = scale == s.scale || s.fresh;
    for (Side& q : s.side) {
      for (int i = 0; i < 8; ++i) q.length[i].goal = s.prime ? NextPrime(q.base[i] * scale) : q.base[i] * scale;
      for (int i = 0; i < room.stages; ++i) q.stage[i].goal = s.prime ? NextPrime(q.stage_base[i] * scale) : std::max(3.0f, q.stage_base[i] * scale);
      if (room.swell > 0) for (int i = 0; i < kTaps; ++i) q.tap[i].goal = std::min(131000, int(q.tap_base[i] * scale));
    }
  }
  if (scale != s.scale || decay != s.decay) {
    s.scale = scale; s.decay = decay;
    for (Side& q : s.side) for (int i = 0; i < 8; ++i) { const float t = -3 * q.length[i].goal / kFs / decay; q.gain[i] = powf(10, t); q.gain_bass[i] = powf(10, t / room.bass); }
  }
  if (tone != s.tone) { s.tone = tone; for (Side& q : s.side) { q.tilt[0].Set(300, -.5f * tone, false); q.tilt[1].Set(2500, tone, true); } }
  const float wait = std::max(1, int((room.predelay + space::PreDelay(p)) * kFs));
  for (Side& q : s.side) q.wait.goal = wait;

  const float echoes = space::Echoes(p), blur = echoes < 1 ? room.blur * echoes : room.blur + (.78f - room.blur) * (echoes - 1) / (1 / .85f - 1);
  const float b = space::Bright(p), own = 1 - expf(-2 * kPi * room.damp / kFs), damp = b < 0 ? own * exp2f(4.5f * b) : own + (1 - own) * b;
  const float n = space::Near(p), near = n < 0 ? 1 + n : 1 + 2 * n, tail = n < 0 ? 1 : 1 - .6f * n, add = n > 0 ? .5f * n : 0;      // FOSSIL has no first echoes of its own
  const float mix = Clip(p[FX_DRYWET], 0, 1) * .5f * kPi, dry = cosf(mix), wet = sinf(mix), width = space::Width(p), hold = p[FX_FREEZE] > .5f ? 1 : 0;
  if (s.fresh) {
    s.fresh = false; s.blur = blur; s.near = near; s.tail = tail; s.width = width; s.dry = dry; s.wet = wet; s.damp = damp; s.hold = hold;
    for (Side& q : s.side) {
      for (Length& x : q.length) x.Start();
      for (Length& x : q.stage) x.Start();
      for (Length& x : q.tap) x.Start();
      q.wait.Start();
    }
  }
  const float move = space::Movement(p, which) * .001f * kFs * (1 - hold);
  for (Side& q : s.side) {
    for (int i = 0; i < 8; ++i) q.length[i].Block(move * q.drift[i].Next(), one);
    for (int i = 0; i < room.stages; ++i) q.stage[i].Block(move * q.stage_drift[i].Next(), one);
    if (room.swell > 0) for (Length& x : q.tap) x.Block(0, one);
    q.wait.Block(0, one);
  }
  s.damp += .1f * (damp - s.damp); s.blur += .05f * (blur - s.blur);
  const float d_near = (near - s.near) * one, d_tail = (tail - s.tail) * one, d_width = (width - s.width) * one, d_dry = (dry - s.dry) * one, d_wet = (wet - s.wet) * one, d_hold = Clip(hold - s.hold, -.025f, .025f) * one;

  // SEED empties the room: it fades within 5 ms, and what is played from then on finds silence.
  const bool seed = p[FX_SEED] > .5f || played > 0;
  if (seed && !s.seed && !s.leaving) s.leaving = 240;
  s.seed = seed;

  const float trim = Db(room.gain + room.trim), c = s.turn[0], sn = s.turn[1];
  for (int at = 0; at < size; ++at) {
    --s.w; if (s.age < 1u << 20) ++s.age;
    s.near += d_near; s.tail += d_tail; s.width += d_width; s.dry += d_dry; s.wet += d_wet; s.hold += d_hold;
    float gate = 1;
    if (s.leaving) gate = s.leaving / 240.0f; else if (s.entering) gate = 1 - s.entering / 240.0f;
    const float free = 1 - s.hold;
    float y[2][8], in[2], first[2];
    for (int k = 0; k < 2; ++k) {
      Side& q = s.side[k];
      float x = q.high.Process(q.low.Process(trim * (s.leaving ? 1 : gate) * (k ? r : l)[at]));
      x = q.tilt[1].Process(q.tilt[0].Process(x));
      if (room.edge > 0) for (float* z : { q.edge, q.edge + 2 }) {
        const float h = (x - (1 / room.edge + s.edge_g) * z[0] - z[1]) * s.edge_h, band = s.edge_g * h + z[0];
        z[0] += 2 * s.edge_g * h; z[1] += 2 * s.edge_g * band; x = h;
      }
      if (room.swell > 0) {                          // in four groups: what comes later is darker
        q.far.Push(s.w, x); float a = 0;
        for (int g = 3; g >= 0; --g) {
          for (int i = g * 12; i < g * 12 + 12; ++i) {
            Length& t = q.tap[i];
            if (t.still) a += q.tap_gain[i] * q.far.At(s.w, s.age, int(t.now));
            else { t.now += t.step; a += q.tap_gain[i] * q.far.Between(s.w, s.age, t.now); }
          }
          q.echo[g] += s.far_k * (a - q.echo[g]); a = q.echo[g];
        }
        x = a + room.hit * x;
      }
      q.pre.Push(s.w, x);
      float v;
      if (q.wait.still) v = q.pre.At(s.w, s.age, int(q.wait.now)); else { q.wait.now += q.wait.step; v = q.pre.Between(s.w, s.age, std::max(1.0f, q.wait.now)); }
      float front = 0;
      for (int i = 0; i < room.stages; ++i) {
        if (i == room.stages / 2) front = room.front * v;
        // The read comes before the write here, so that one sample less is between them.
        Length& t = q.stage[i]; float d;
        if (t.still) d = q.chain[i].At(s.w + 1, s.age - 1, int(t.now)); else { t.now += t.step; d = q.chain[i].Between(s.w + 1, s.age - 1, t.now); }
        const float a = v - s.blur * d; q.chain[i].Push(s.w, a); v = d + s.blur * a;
      }
      in[k] = v;
      q.beside.Push(s.w, v);
      first[k] = s.near * (room.tap * v + front + (k ? -1 : 1) * room.open * room.tap * q.beside.At(s.w, s.age, 601)) + add * v;
      for (int i = 0; i < 8; ++i) {
        Length& t = q.length[i]; float d;
        if (t.still) d = q.line[i].At(s.w + 1, s.age - 1, int(t.now)); else { t.now += t.step; d = q.line[i].Between(s.w + 1, s.age - 1, t.now); }
        const float held = d;
        q.treble[i] += s.damp * (d - q.treble[i]); d = q.treble[i]; q.bass[i] += s.bass_k * (d - q.bass[i]);
        d = q.gain[i] * d + (q.gain_bass[i] - q.gain[i]) * q.bass[i];
        y[k][i] = d + s.hold * (held - d);           // FREEZE: round and round without any loss
      }
    }
    if (sn != 0) for (int i = 0; i < 8; ++i) { const float a = y[0][i], e = y[1][i]; y[0][i] = c * a + sn * e; y[1][i] = c * e - sn * a; }
    float out[2];
    for (int k = 0; k < 2; ++k) {
      static const float sign[8] = { 1, -1, 1, 1, -1, 1, -1, -1 };
      float sum = 0, o = 0;
      for (int i = 0; i < 8; ++i) { sum += y[k][i]; o += sign[i] * y[k][i]; }
      sum *= .25f; const float x = .354f * free * in[k];
      for (int i = 0; i < 8; ++i) s.side[k].line[i].Push(s.w, (i & 2 ? -x : x) + sum - y[k][i]);
      out[k] = .5f * s.tail * o + first[k];
    }
    const float middle = .5f * (out[0] + out[1]), beside = .5f * s.width * (out[0] - out[1]);
    l[at] = s.dry * l[at] + s.wet * gate * Round(middle + beside);
    r[at] = s.dry * r[at] + s.wet * gate * Round(middle - beside);
    if (s.leaving) { if (!--s.leaving) { Forget(s); s.entering = 240; } } else if (s.entering) --s.entering;
  }
}

}  // namespace xxl
