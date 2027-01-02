// TAPE: tape in its real order. One machine records, the tape keeps it, another plays it at any speed. What is ON the tape sinks and
// slows down with the music: the recorder's own wow, the saturation and its harmonics, hiss, the treble limit, and the head bump and
// gap loss too, as those belong to a wavelength on the tape. What belongs to the player stays in Hz: its equalizer, hiss and flutter.
#pragma once
#include "bent.h"
#include "parts.h"
namespace xxl {
namespace worn {
enum { kBlockSize = 12 };
struct Shelf {                                       // (1 + s / zero) / (1 + s / pole)
  float b0, b1, a1, x1, y1;
  void Set(float zero, float pole) { const float z = tanf(kPi * zero / kFs), p = tanf(kPi * pole / kFs), g = 1 / (1 + p); b0 = p / z * (z + 1) * g; b1 = p / z * (z - 1) * g; a1 = (p - 1) * g; }
  float Get(float x) { const float y = b0 * x + b1 * x1 - a1 * y1; x1 = x; y1 = y; return y; }
};
// Wow and flutter in cents, once per block. much 0..1: 3 cents is usual at .15, 30 at .5, and at 1 it is 120 and sometimes 400 flat.
struct Sway {
  Wander w[6]; float reel, cap, drag, drag_to, left; Pole rough, rough2; Dice dice;
  void Init(uint32_t seed) { memset(this, 0, sizeof(*this)); dice.s = seed; for (Wander& x : w) x.t = dice.One(), x.to = dice.Any(); }
  float Cents(float much, float rate) {              // rate: of the motor. A slow machine wobbles slowly
    const float m = much * much, f = rate * kBlockSize;
    reel += f * (.52f + .22f * w[0].Get(&dice, .2f * f)) / kFs; reel -= floorf(reel); cap += f * (8.3f + 2.6f * w[1].Get(&dice, .9f * f)) / kFs; cap -= floorf(cap);
    if (left <= 0) { if (dice.One() < .33f * m * f / kFs) { left = (.25f + .8f * dice.One()) * kFs / f; drag_to = .3f + .7f * dice.One(); } } else if (--left <= 0) drag_to = 0;
    drag += .00004f * f * (drag_to - drag);          // the tape sticks, and comes loose again
    const float burst = .35f + 1.04f * std::max(0.0f, w[2].Get(&dice, .8f * f));
    return m * (105 * sinf(2 * kPi * reel) + 120 * w[3].Get(&dice, .7f * f) + 75 * w[4].Get(&dice, 1.9f * f) - 300 * drag) + (8 * much + 62 * m) * burst * (sinf(2 * kPi * cap) + .5f * w[5].Get(&dice, 17 * f))
         + 67 * much * rough2.Low(rough.Low(dice.Any(), .135f), .135f);      // the scrape of the tape against the head: a grain, not a pitch
  }
};
struct Reel {
  enum { TAPE, TWO_TAPES, WIRE, LOOP, kTape = 1 << 18 };      // 5.5 s, stereo
  struct Knobs { int kind; float level, wobble, hiss, room, slow, age, speed; bool stop, hold; float stop_seconds; } k;
  float tape[2][kTape]; uint32_t w; Line<2048> in[2]; Wash* wash; Dice dice;
  Sway first; float late, late_step; Shelf rec[2], loss[2], again[2]; Svf bump[2], unbump[2], top[2]; Pole env[2], soft[2], grain[2], dull[2];
  struct Player {
    Sway sway; int lag, old; float frac, old_frac, fade, step, v, at; Shelf eq[2]; Svf top[2], low[2];
    void Jump(int to, float ms) { if (fade > 0) return; old = lag; old_frac = frac; lag = to; frac = 0; fade = 1; step = 1000 / (ms * kFs); }
  } player[2];
  float drive, undrive, keep, wear, length, held, quiet, lift, since, brake, ghost, ghost_at, twist; Pole fast, slow, dark[2]; Svf band[2], band2[2]; Wander turn[2], spool;
  void Init(Wash* shared) {                          // the cloud of BENT is the room here: they never play at once
    memset(this, 0, sizeof(*this)); wash = shared; memset(wash, 0, sizeof(*wash)); dice.s = 1234; first.Init(99); player[0].sway.Init(1977); player[1].sway.Init(20); lift = brake = 1; since = 1; keep = .8f; turn[0].t = .3f; twist = 1;
    for (int c = 0; c < 2; ++c) {
      rec[c].Set(9000, 14000); loss[c].Set(14000, 1600); again[c].Set(1600, 9000); bump[c].Set(c ? 78 : 74, 1.1f); unbump[c].Set(c ? 78 : 74, 1.1f); band[c].Set(95, .75f); band2[c].Set(4300, .8f);
      Player& p = player[c]; p.lag = 200; p.v = 1; for (int i = 0; i < 2; ++i) p.eq[i].Set(1600, 9000), p.top[i].Set(19000, .7f), p.low[i].Set(24, .7f);
    }
  }
  void Set(const Knobs& n) {
    if (length == 0) length = Length(n); k = n; drive = Geo(.7f, 4.5f, k.level); undrive = powf(drive, -.65f);
    for (int c = 0; c < 2; ++c) top[c].Set(Clip((k.kind == WIRE ? 9000 : 15500) * powf(k.kind == LOOP ? 1 : k.age, -1.3f), 1500, 19000), .72f);
    wear = K(Geo(11000, 1500, k.level));
  }
  static float Length(const Knobs& n) { return float(int(Clip(3.4f * powf(n.slow, n.slow < 1 ? 1 : .31f), .2f, 5.2f) * kFs)); }
  float At(int c, int lag, float f) const {          // as Line::Read, but exact far back too
    const uint32_t n = w - 1 - lag, m = kTape - 1; const float a = tape[c][(n + 1) & m], b = tape[c][n & m], d = tape[c][(n - 1) & m], e = tape[c][(n - 2) & m];
    return b + .5f * f * (d - a + f * (2 * a - 5 * b + 4 * d - e + f * (3 * (b - d) + e - a)));
  }
  void Play(Player& p, float* y, float v) {
    if (v > 1 && k.speed > 1.001f) {                 // faster than it is recorded: two heads that take turns
      const int len = 3400; p.at += (1 - v) / len; p.at -= floorf(p.at); const float b = p.at < .5f ? p.at + .5f : p.at - .5f, s = sinf(kPi * p.at); const float d = 3 + p.at * len, e = 3 + b * len;
      for (int c = 0; c < 2; ++c) y[c] = s * s * At(c, int(d), d - int(d)) + (1 - s * s) * At(c, int(e), e - int(e));
      p.lag = 200; p.frac = 0; p.fade = 0;
    } else {
      p.frac += 1 - v; if (p.frac >= 1) { p.frac -= 1; ++p.lag; } else while (p.frac < 0) { p.frac += 1; --p.lag; }
      p.lag = std::min(std::max(p.lag, 2), kTape - 8); for (int c = 0; c < 2; ++c) y[c] = At(c, p.lag, p.frac);
      if (p.fade > 0) {
        p.old_frac += 1 - v; if (p.old_frac >= 1) { p.old_frac -= 1; ++p.old; } else while (p.old_frac < 0) { p.old_frac += 1; --p.old; }
        p.old = std::min(std::max(p.old, 2), kTape - 8); const float g = p.fade * p.fade * (3 - 2 * p.fade); for (int c = 0; c < 2; ++c) y[c] += g * (At(c, p.old, p.old_frac) - y[c]); p.fade -= p.step;
      }
    }
  }
  void Process(float* l, float* r, int size) {
    const bool two = k.kind == TWO_TAPES, loop = k.kind == LOOP, bend = fabsf(k.speed - 1) > .001f; const float rate = Clip(.35f + .65f * k.speed, .35f, 1.5f) / k.slow, usual = loop ? 1 : rate;
    // Recorder and players wobble, each in its own way. Worked out once a block, and the speed glides in between.
    late_step = first.Cents(.15f + .2f * k.wobble, 1) * (1 / 1731.0f);
    float to[2], step[2]; const int base = 40 + int(2300 * k.wobble * k.wobble) ;
    if (k.kind == WIRE) { const float s = spool.Get(&dice, .11f * size); to[0] = 45 * s; } else to[0] = 0;      // no capstan: the speed follows the spools
    brake = k.stop && !loop ? std::max(0.0f, brake - size / (k.stop_seconds * kFs)) : std::min(1.0f, brake + size / (.12f * kFs));
    for (int i = 0; i <= two; ++i) {
      Player& p = player[i]; float c = to[0] + p.sway.Cents(k.wobble * (i ? .92f : 1), usual) - 4.3f * i;
      if (!bend && brake >= 1) c += Clip((p.lag - base - 2100 * i) * .03f, -50, 50);      // and it catches up afterwards
      step[i] = (k.speed * exp2f(c * (1 / 1200.0f)) * brake * (2 - brake) - p.v) / size; if (i == 0 && !two) player[1].v = p.v;
    }
    const float hiss = lift * (k.hiss > 0 ? Db(-74 + 24 * k.hiss + (k.kind == WIRE ? 6 : 0)) : 0), amp = .2f * hiss, room = k.room, seconds = 2 + 5 * room, keep_to = powf(10.0f, -3 * 4500 / (seconds * kFs)), k_top = K(3000);
    const float again_to = loop && !k.stop ? (1 - .18f / k.age) / (drive * undrive) : 0, want = loop ? Length(k) : 96000;
    if (k.kind == WIRE) { const float t = -7 + 7 * turn[0].Get(&dice, 1.1f * size) + 4 * turn[1].Get(&dice, 3.3f * size); twist += .3f * (Db(Clip(t, -20, 2)) - twist); }      // the wire turns, and the treble comes and goes
    for (int n = 0; n < size; ++n) {
      float x[2] = { l[n], r[n] }; const float loud = std::max(fabsf(x[0]), fabsf(x[1]));
      if (loud > .0006f || k.hold) quiet = 0; else quiet += 1 / kFs;
      lift = Clip(lift + (quiet > 6 ? -1 / (1.5f * kFs) : 1 / (.03f * kFs)), 0, 1);
      fast.Low(loud, loud > fast.z ? .02f : .0012f); slow.Low(loud, .0009f); since += 1 / kFs;
      if (since > .11f && fast.z > 1.9f * slow.z + .004f) { since = 0; if (bend && k.speed < 1) for (int i = 0; i <= two; ++i) player[i].Jump(base + 2100 * i, 6); }      // a slow tape begins each new note in time
      // The room is recorded too, so it slows down with the rest.
      if (room > 0) { float a, b; keep += .001f * (keep_to - keep); wash->Process(x[0], x[1], keep, k_top, .012f, &a, &b); x[0] = (1 - .35f * room) * x[0] + .7f * room * a; x[1] = (1 - .35f * room) * x[1] + .7f * room * b; }
      // Recording.
      late = Clip(late + late_step - .0004f * late, -150, 1500); held = Clip(held + (k.hold ? 1 : -1) / 1440.0f, 0, 1); ghost += .0005f * (again_to - ghost);
      if (held <= 0) length += Clip(want - length, -.4f, .4f); else length = float(int(length)); const int back = int(length); const float part = length - back;
      for (int c = 0; c < 2; ++c) {
        float y; in[c].Write(x[c]); if (held < 1) {
          y = in[c].Read(160 + late);
          if (ghost > .001f) { float o = again[c].Get(At(c, back, part)); o -= .31f * unbump[c].Band(o); y += ghost * dull[c].Low(o, wear); }      // the loop comes round, is heard, and is recorded once more
          y = rec[c].Get(y) * drive;
          const float e = env[c].Low(fabsf(y), fabsf(y) > env[c].z ? .02f : .0006f); y = soft[c].z += Clip(1 / (1 + 1.1f * e), .25f, 1) * (y - soft[c].z);      // loud treble erases itself
          y = y / sqrtf(1 + .8f * y * y) * undrive; y += y * .16f * grain[c].Low(dice.Any(), .09f) + 1.7f * hiss * dice.Any();
          y = loss[c].Get(y); y = top[c].Low(y + .45f * bump[c].Band(y));
        } else y = 0;
        if (held > 0) y += held * (At(c, back - 1, 0) - y);      // FREEZE: nothing new, and the last piece is copied unchanged
        tape[c][w & (kTape - 1)] = y;
      }
      ++w;
      // Playing.
      float y[2], z[2]; for (int i = 0; i <= two; ++i) {
        Player& p = player[i]; p.v += step[i]; float q[2]; Play(p, q, p.v); if (p.lag > kTape - 4000) p.Jump(base + 2100 * i, 200); const float moving = std::min(1.0f, 8 * p.v);
        if (k.stop == false && brake < 1 && p.lag > base + 9000) p.Jump(base + 2100 * i, 40);
        for (int c = 0; c < 2; ++c) { q[c] = p.top[c].Low(p.low[c].High(p.eq[c].Get(moving * q[c] + amp * dice.Any()))); if (!i) y[c] = q[c]; else z[c] = q[c]; }
      }
      if (two) { y[0] = .82f * y[0] + .34f * z[0]; y[1] = .38f * y[1] + .76f * z[1]; }
      else if (k.kind == WIRE) {
        ghost_at += 1 / 120000.0f; if (ghost_at >= 1) ghost_at -= 1; const int g = 9600 + int(ghost_at * 240000); const float much = .05f * std::min(1.0f, 8 * player[0].v) * sinf(kPi * ghost_at);      // an older recording was never quite erased. It runs backwards
        for (int c = 0; c < 2; ++c) { y[c] += much * tape[c][(w - 1 - g) & (kTape - 1)]; const float d = dark[c].Low(y[c], .157f); y[c] = band[c].High(band2[c].Low(d + twist * (y[c] - d))); }
        const float m = .5f * (y[0] + y[1]); for (int c = 0; c < 2; ++c) y[c] = 1.15f * (.75f * m + .25f * y[c]);
      }
      l[n] = Safe(y[0]); r[n] = Safe(y[1]);
    }
  }
};
}
}
