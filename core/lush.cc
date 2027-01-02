#include "core/lush.h"

#include "core/between.h"
#include "core/space.h"
#include "core/space_parts.h"

namespace xxl {

// ---- the four halls ----
#ifdef ROOM_TUNE
#define ROOM_CONST
#else
#define ROOM_CONST const
#endif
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
  float wander;                                      // how much every line drifts about between the sides, by itself
  // What comes out goes round once more through a pitch shifter: semitones, the same again between the sides, length of its
  // grains and the wait in front, seconds, how much (1 = it never ends), and what it hears: up to and from these Hz.
  float shift, apart_by, grain, lag, again, top, bottom;
  float lives, later;                                // measured: how many times longer all of it rings than the hall alone, and how that grows with the hall
};
ROOM_CONST Room kRooms[lush::kNumHalls] = {
  // VELVET
  { 12, 250, 3, 5000, -6, 0, 0, .12f, .3f, 7000, .35f, .018f, 6, .0045f, 1.45f, .68f, .11f, 2.1f, 7, 1.15f, 250, 5200, .0011f, .7f, .35f, -1, .043f, 0, .25f, 0, -11.6f, .6f, 0, 0, 0, 0, 0, 0, 0, 1, 1 },
  // DAWN
  { 12, 250, 1, 6000, -8, 0, 0, .1f, .3f, 7000, .4f, .018f, 6, .004f, 1.45f, .66f, .13f, 2, 6, 1, 250, 4200, .001f, .5f, .3f, -1, .043f, 0, .2f, 0, -11.8f, .3f, 12, .06f, .2f, .15f, .85f, 1700, 200, 1.24f, .82f },
  // UNDERTOW
  { 12, 200, -2, 6000, -5, 0, 0, .1f, .3f, 7000, .4f, .018f, 6, .004f, 1.45f, .66f, .13f, 2, 8, .9f, 200, 5000, .0009f, .4f, .3f, -1, .043f, 0, .2f, 0, -10.1f, .3f, -12, .04f, .28f, .2f, .75f, 2500, 65, 1.6f, .83f },
  // WILT
  { 12, 250, 1, 6000, -4, 0, 0, 0, 0, 0, 0, .015f, 6, .003f, 1.5f, .62f, .13f, 2, 2.2f, 1, 250, 7000, .0012f, .35f, .2f, -1, .043f, 0, .3f, 0, -7.9f, .3f, -.22f, .08f, .24f, .12f, .8f, 4000, 60, 4.75f, .62f },
};
}  // namespace

// ---- the knobs ----
namespace lush {
static float Hall(const float* p, int which) { const float r = Clip(p[FX_REVERB], 0, 1); return kRooms[which].decay * (r < .4f ? powf(20, r / .4f - 1) : powf(8, (r - .4f) / .6f)); }
float DecaySeconds(const float* p, int which) { const Room& r = kRooms[which]; const float x = Hall(p, which) / r.decay; return r.decay * r.lives * (x < 1 ? x : powf(x, r.later)); }
float Movement(const float* p, int which) { const float m = Clip(p[FX_PITCH_RND], -1, 1), own = 1000 * kRooms[which].move; return m < 0 ? own * (1 + m) : own + m; }
bool Shifts(int which) { return kRooms[which].again > 0; }
// WILT moves by cents, the others by semitones.
float Shift(const float* p, int which) { const Room& r = kRooms[which]; return r.again > 0 ? Clip(r.shift + p[FX_PITCH] * (fabsf(r.shift) < 1 ? .1f : 1), -24, 24) : 0; }
}  // namespace lush

// ---- parts ----
namespace {
// The pitch shifter: four grains at a time, each a quarter further on, read from what was written. Where each one starts is
// shaken a little, so that no beat of their own can be heard.
struct Shifter {
  static const uint32_t kMask = 65535;
  float b[kMask + 1], low[2][2], high[2], at[4];
  double back[4];
  uint32_t dice;
  void Reset(uint32_t seed) { memset(low, 0, sizeof(low)); high[0] = high[1] = 0; dice = seed; for (int i = 0; i < 4; ++i) { at[i] = i * .25f; back[i] = 1e9; } }
};
}  // namespace

struct Halls::State {
  Side side[2]; Shifter shifter[2]; Between table; float cosine[1025]; bool ready; float back[2]; Drift pan[2][8]; float pan_now[2][8];
  uint32_t w, age;
  int which;
  float decay, scale, tone, turn[2], far_k, bass_k;
  float blur, near, tail, width, hold, dry, wet, damp;
  float aim[2][8], aim_bass[2][8];     // where gain and gain_bass of the lines are going: a jump of SIZE would click
  bool fresh, prime, seed; int leaving, entering, stale;
};

Halls::Halls() : s_(static_cast<State*>(calloc(1, sizeof(State)))) {
  if (!s_) abort();
  for (int i = 0; i < lush::kNumHalls; ++i) { program_[i].s = s_; program_[i].which = i; }
}
Halls::~Halls() { free(s_); }

static void Forget(Halls::State& s) {               // silence, from now on
  s.age = 0; s.back[0] = s.back[1] = 0; s.shifter[0].Reset(77); s.shifter[1].Reset(1234567);
  for (Side& q : s.side) {
    q.low.z = q.high.z = q.tilt[0].z = q.tilt[1].z = 0;
    memset(q.echo, 0, sizeof(q.echo)); memset(q.treble, 0, sizeof(q.treble)); memset(q.bass, 0, sizeof(q.bass));
  }
}

void Halls::Program::Reset() {
  State& s = *this->s; const Room& r = kRooms[which];
  s.which = which; Forget(s);
  if (!s.ready) { s.table.Init(); for (int i = 0; i <= 1024; ++i) s.cosine[i] = cosf(2 * kPi * i / 1024); s.ready = true; }
  for (int k = 0; k < 2; ++k) for (int i = 0; i < 8; ++i) { s.pan[k][i].Init(6700417u * (i + 1) + 977 * k, .11f + .017f * i); s.pan_now[k][i] = 0; }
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
 
  s.decay = s.scale = -1; s.tone = 99; s.fresh = true; s.seed = false; s.leaving = s.entering = s.stale = 0; s.hold = 0;
}

static inline float Round(float x) {                 // straight to 0.8, never above 1.5
  const float a = fabsf(x);
  if (a <= .8f) return x;
  const float y = .8f + .7f * (1 - 1 / (1 + (a - .8f) / .7f));
  return x < 0 ? -y : y;
}

void Halls::Program::Process(const float* p, int played, float* l, float* r, int size) {
  State& s = *this->s; const Room& room = kRooms[which];
  size = std::min(size, 12);
  const float one = 1.0f / size;

  // ---- what the knobs ask for ----
  const float scale = space::Scale(p), decay = lush::Hall(p, which), tone = space::Tone(p);
  if (scale != s.scale || !s.prime) {                // whole prime lengths as soon as the knob stands still
    s.prime = scale == s.scale || s.fresh;
    for (Side& q : s.side) {
      for (int i = 0; i < 8; ++i) q.length[i].goal = s.prime ? NextPrime(q.base[i] * scale) : q.base[i] * scale;
      for (int i = 0; i < room.stages; ++i) q.stage[i].goal = s.prime ? NextPrime(q.stage_base[i] * scale) : std::max(3.0f, q.stage_base[i] * scale);
      if (room.swell > 0) for (int i = 0; i < kTaps; ++i) q.tap[i].goal = std::min(131000, int(q.tap_base[i] * scale));
    }
  }
  if (scale != s.scale || decay != s.decay) {
    s.scale = scale; s.decay = decay; s.stale = 8;
  }
  // One line of eight per block, so that the load stays even.
  for (int n = !s.fresh ? std::min(1, s.stale) : s.stale; n > 0; --n) {
    const int i = --s.stale;
    for (int k = 0; k < 2; ++k) { const float t = -3 * s.side[k].length[i].goal / kFs / decay; s.aim[k][i] = powf(10, t); s.aim_bass[k][i] = powf(10, t / room.bass); }
    if (!i && !s.prime) s.stale = 8;
  }
  for (int k = 0; k < 2; ++k) for (int i = 0; i < 8; ++i) { Side& q = s.side[k]; const float by = s.fresh ? 1 : .02f; q.gain[i] += by * (s.aim[k][i] - q.gain[i]); q.gain_bass[i] += by * (s.aim_bass[k][i] - q.gain_bass[i]); }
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
  const float move = lush::Movement(p, which) * .001f * kFs * (1 - hold);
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

  // The way round through the pitch shifter.
  float ratio[2] = { 1, 1 }, grain = 1, lag = 0, again = 0, low_g = 0, low_h[2] = { 0, 0 }, low_q[2] = { .5412f, 1.3066f }, high_k = 0;
  if (room.again > 0) {
    for (int k = 0; k < 2; ++k) ratio[k] = exp2f((lush::Shift(p, which) + room.apart_by * (k ? -1 : 1)) / 12);
    grain = room.grain * kFs; lag = room.lag * kFs;
    // A shorter hall is let go of sooner here too.
    const float g2 = powf(10, -6 * room.size * scale / decay); again = std::min(30.0f, powf(room.again, std::max(1.0f, room.decay / decay)) / sqrtf(.25f * g2 / (1 - g2)));
    low_g = tanf(kPi * room.top / kFs); for (int i = 0; i < 2; ++i) low_h[i] = 1 / (1 + low_g / low_q[i] + low_g * low_g);
    high_k = 1 - expf(-2 * kPi * room.bottom / kFs);
  }
  float pan_step[2][8];
  for (int k = 0; k < 2; ++k) for (int i = 0; i < 8; ++i) pan_step[k][i] = (room.wander * s.pan[k][i].Next() - s.pan_now[k][i]) * one;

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
      if (room.swell > 0) {                          // in four groups: what comes later is darker
        q.far.Push(s.w, x); float a = 0;
        for (int g = 3; g >= 0; --g) {
          for (int i = g * 12; i < g * 12 + 12; ++i) {
            Length& t = q.tap[i];
            if (t.still) a += q.tap_gain[i] * q.far.At(s.w, s.age, int(t.now));
            else {                                    // straight lines will do under a moving knob: these echoes are dark
              t.now += t.step; const int n = int(t.now); const float b0 = q.far.At(s.w, s.age, n); a += q.tap_gain[i] * (b0 + (t.now - n) * (q.far.At(s.w, s.age, n + 1) - b0));
            }
          }
          q.echo[g] += s.far_k * (a - q.echo[g]); a = q.echo[g];
        }
        x = a + room.hit * x;
      }
      q.pre.Push(s.w, x);
      float v;
      if (q.wait.still) v = q.pre.At(s.w, s.age, int(q.wait.now)); else { q.wait.now += q.wait.step; v = q.pre.Between(s.w, s.age, std::max(1.0f, q.wait.now)); }
      if (room.again > 0) v += s.back[k];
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
      for (int i = 0; i < 8; ++i) { sum += y[k][i]; s.pan_now[k][i] += pan_step[k][i]; o += sign[i] * y[k][i] * (1 + s.pan_now[k][i]); }
      sum *= .25f; const float x = .354f * free * in[k];
      for (int i = 0; i < 8; ++i) s.side[k].line[i].Push(s.w, (i & 2 ? -x : x) + sum - y[k][i]);
      out[k] = .5f * s.tail * o + first[k];
      if (room.again > 0) {
        Shifter& q = s.shifter[k]; float x = .5f * o;
        for (int i = 0; i < 2; ++i) { const float h = (x - (1 / low_q[i] + low_g) * q.low[i][0] - q.low[i][1]) * low_h[i], band = low_g * h + q.low[i][0], low = low_g * band + q.low[i][1]; q.low[i][0] = low_g * h + band; q.low[i][1] = low_g * band + low; x = low; }
        for (float& h : q.high) { h += high_k * (x - h); x -= h; }
        q.b[s.w & Shifter::kMask] = x;
        float z = 0;
        for (int i = 0; i < 4; ++i) {
          q.at[i] += 1 / grain;
          if (q.at[i] >= 1) {
            q.at[i] -= 1; q.dice = q.dice * 1664525u + 1013904223u;
            q.back[i] = lag + 10 + std::max(0.0f, ratio[k] - 1) * grain + (q.dice >> 8) / 16777216.0f * .15f * grain;
          }
          if (q.back[i] + 10 < s.age) {
            const uint32_t whole = uint32_t(q.back[i]);
            z += (.5f - .5f * s.cosine[int(q.at[i] * 1024)]) * s.table.Read(q.b, s.w + whole, Shifter::kMask, float(q.back[i] - whole));
          }
          q.back[i] = std::max(10.0, q.back[i] + 1 - ratio[k]);      // PITCH can jump while a grain runs: never past what is written
        }
        // Four such windows add up to 1.5 in power.
        const float a = free * again * .8165f * z; s.back[k ^ 1] = a / (1 + .25f * fabsf(a));      // on to the other side. It can never run away
      }
    }
    const float middle = .5f * (out[0] + out[1]), beside = .5f * s.width * (out[0] - out[1]);
    l[at] = s.dry * l[at] + s.wet * gate * Round(middle + beside);
    r[at] = s.dry * r[at] + s.wet * gate * Round(middle - beside);
    if (s.leaving) { if (!--s.leaving) { Forget(s); s.entering = 240; } } else if (s.entering) --s.entering;
  }
}

#ifdef ROOM_TUNE
float* RoomFloats(int which) { return reinterpret_cast<float*>(&kRooms[which]); }
const int kRoomFloats = sizeof(Room) / 4;
#endif

}  // namespace xxl
