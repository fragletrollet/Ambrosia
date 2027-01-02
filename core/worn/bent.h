// BENT: four ways to bend whole chords. Two reading heads ride on a tape of the last second; with every new note they jump back to
// the present, under cover of the attack, so that the sound can sink and drag without ever coming too late.
#pragma once
#include "parts.h"
#include "record.h"
namespace xxl {
namespace worn {
struct Ride {
  Line<65536> tape; float lag, old, fade, step;
  void Write(float x) { tape.Write(x); }
  void Jump(float to, float ms) { if (fade > 0) return; old = lag; lag = to; fade = 1; step = 1000 / (ms * kFs); }
  float Read(float ratio, float least) {
    const float d = 1 - ratio; lag = std::max(lag + d, least); float y = tape.Read(std::min(lag, 65000.0f));
    if (fade > 0) { old = std::max(old + d, 2.0f); const float s = sinf(.5f * kPi * fade), c = cosf(.5f * kPi * fade); y = c * c * y + s * s * tape.Read(std::min(old, 65000.0f)); fade -= step; }
    return y;
  }
};
struct Wash {                                        // eight lines through one another, slowly moving: a cloud, not a room
  Line<8192> line[8]; Pole dull[8], low[8]; float phase; Line<2048> spread[2][3];
  void Process(float l, float r, float keep, float k, float k2, float* ol, float* orr) {
    static const int len[8] = { 2111, 2663, 3251, 3907, 4649, 5441, 6173, 7043 }, all[3] = { 277, 613, 1049 };
    float in[2] = { l, r };
    for (int c = 0; c < 2; ++c) for (int i = 0; i < 3; ++i) { const float z = spread[c][i].Read(all[i] + 31 * c), y = z - .6f * in[c]; spread[c][i].Write(in[c] + .6f * y); in[c] = y; }
    phase += .31f / kFs; if (phase >= 1) phase -= 1;
    float s[8], sum = 0; const float t = 4 * fabsf(phase - .5f) - 1;
    for (int i = 0; i < 8; ++i) { s[i] = line[i].Read(len[i] + (i & 1 ? 26 : -26) * t * (.5f + .07f * i)); sum += s[i]; }
    sum *= .25f;
    for (int i = 0; i < 8; ++i) { float y = dull[i].Low(s[i] - sum, k); y -= k2 > 0 ? low[i].Low(y, k2) : 0; line[i].Write(keep * y + .35f * in[i & 1]); }
    *ol = s[0] - s[2] + s[4] - s[6]; *orr = s[1] - s[3] + s[5] - s[7];
  }
};
struct Bent {
  enum { SHOEGAZE, TRIPHOP, SAD_TAPE, MELT };
  struct Knobs { int kind; float bend, wobble, dirt, wash, semis, slow, longer; bool dive, hold; } k;      // slow: of the bends; longer: the cloud. 1 = as made
  Ride ride[2]; Wash wash; Dice dice; Wander w[6]; Pole fast, slow, emph[2], air[2], e_out, pump; Svf hi[2], lo[2], bump[2]; Pink pink[2]; Record* record;      // TRIPHOP is played from a record: the one of RECORD, never used by both at once
  float scoop, since, age, arm[2], dive, droop, droop_to, droop_left, hold[2], count, drop, drop_to, drop_left, shiver, quiet, lift, keep;
  void Init(Record* shared) { memset(this, 0, sizeof(*this)); dice.s = 31; record = shared; record->Init(); for (Wander& x : w) x.t = dice.One(); since = 1; lift = 1; keep = .8f; }
  void Set(const Knobs& n) {
    k = n; static const float top[4] = { 7500, 6200, 5600, 8500 }, low[4] = { 55, 32, 70, 35 };
    for (int c = 0; c < 2; ++c) { hi[c].Set(top[k.kind], .8f); lo[c].Set(low[k.kind], .75f); bump[c].Set(85, 1.1f); }
    if (k.kind == TRIPHOP) record->Set({ Record::SINGLE, .25f + .5f * k.dirt, .55f, .35f + .5f * k.wobble, .2f + .4f * k.dirt, .5f, 0, false, false, 1, 1, 1 });
  }
  void Process(float* l, float* r, int size) {
    const int kind = k.kind; const float quick = 1 / k.slow; const float k_top = k.hold ? 1 : K(kind == SHOEGAZE ? 4200 : 3000), k_low = k.hold ? 0 : .012f, seconds = k.longer * (kind == SHOEGAZE ? 2 + 7 * k.wash : 1 + 4 * k.wash);
    const float fall = kind == SHOEGAZE ? 1 - .00012f * quick : .9998f; const float keep_to = k.hold ? 1 : powf(10.0f, -3 * 4500 / (seconds * kFs)), share = k.wash * (kind == SHOEGAZE ? .95f : .55f);
    const float push = kind == SHOEGAZE ? 1.5f + 9 * k.dirt * k.dirt + 2 * k.dirt : kind == TRIPHOP ? 1.2f + 2 * k.dirt : 1 + 2.5f * k.dirt, unpush = powf(push, -.72f), k25 = K(2500), dull = K(Geo(12000, 900, std::min(1.0f, drop)));
    const float bits = exp2f(Mix(11, 7, k.dirt)), rate = Mix(.55f, .34f, k.dirt), hiss = (kind == SAD_TAPE ? Db(-61 + 18 * k.dirt) : 0) * (k.dirt > 0);
    for (int n = 0; n < size; ++n) {
      float x[2] = { l[n], r[n] }; const float in = std::max(fabsf(x[0]), fabsf(x[1]));
      if (in > .001f) quiet = 0; else quiet += 1 / kFs;
      lift = Clip(lift + (quiet > 3 ? -1 / kFs : 1 / (.03f * kFs)), 0, 1);
      // A new note: the quick follower runs away from the slow one.
      fast.Low(in, in > fast.z ? .02f : .0012f); slow.Low(in, .0009f); since += 1 / kFs; age += 1 / kFs;
      const bool hit = since > .11f && fast.z > 1.9f * slow.z + .004f;
      const float least = kind == SHOEGAZE ? 900 : kind == SAD_TAPE ? 60 : 3;
      if (hit) { since = 0; scoop = 1; age = 0; for (int c = 0; c < 2; ++c) if (kind != SAD_TAPE) ride[c].Jump(kind == SHOEGAZE ? least + 300 : least, kind == SHOEGAZE ? 22 : 5); }
      scoop *= fall;
      dive += (k.dive ? .00005f : .0002f) * ((k.dive ? 1 : 0) - dive);      // the arm pushed all the way down by hand
      float cents[2];
      if (kind == SHOEGAZE) {
        // The hand never leaves the tremolo arm: each chord is pulled up into its note, then rocked, each side a little in its own way.
        const float speed = quick * (.75f + .3f * w[0].Get(&dice, .4f)); shiver += speed / kFs; if (shiver >= 1) shiver -= 1;
        for (int c = 0; c < 2; ++c) cents[c] = -230 * k.bend * scoop + 125 * k.wobble * sinf(2 * kPi * shiver + .5f * c) * (1 - .6f * scoop) + 35 * k.wobble * w[1 + c].Get(&dice, 1.3f);
      } else if (kind == TRIPHOP) {
        for (int c = 0; c < 2; ++c) cents[c] = 100 * k.semis - 90 * k.bend * std::min(1.0f, age * 1.2f * quick);      // and drags its feet
      } else if (kind == SAD_TAPE) {
        // A motor that wanders, shivers, and now and then nearly gives up.
        if (droop_left <= 0) { if (dice.One() < .42f * k.bend / kFs) { droop_left = k.slow * (.25f + .5f * dice.One()) * kFs; droop_to = .4f + .6f * dice.One(); } } else if (--droop_left <= 0) droop_to = 0;
        droop += .00016f * (droop_to - droop); shiver += (7.3f + 1.5f * w[3].Get(&dice, .6f)) / kFs; if (shiver >= 1) shiver -= 1;
        const float c0 = 75 * k.wobble * w[0].Get(&dice, .8f * quick) + 45 * k.wobble * w[1].Get(&dice, 2.1f * quick) + 13 * k.wobble * sinf(2 * kPi * shiver) - 320 * k.bend * droop;
        cents[0] = c0 + 6 * k.wobble * w[4].Get(&dice, 1); cents[1] = c0;
        for (int c = 0; c < 2; ++c) cents[c] += Clip((ride[c].lag - 2600) * .012f, -60, 45);      // and catches up afterwards, a little sharp
      } else {
        // A note is struck in tune, and then it melts.
        const float sink = quick * std::max(0.0f, age - .12f); for (int c = 0; c < 2; ++c) cents[c] = -1100 * k.bend * (1 - expf(-sink * (.35f + .25f * k.bend))) * (c ? 1 : .93f) + 22 * k.wobble * (1 + 2 * std::min(sink, 1.0f)) * sinf(2 * kPi * 4.6f * age + c);
      }
      float y[2];
      for (int c = 0; c < 2; ++c) {
        ride[c].Write(x[c]); if (ride[c].lag > 52000) ride[c].Jump(least, 90);      // nothing new for a long time: back, slowly
        y[c] = ride[c].Read(exp2f((cents[c] - 1900 * dive) * (1 / 1200.0f)), least);
      }
      if (kind == TRIPHOP) {                         // an old sampler: few bits, a low rate and no filter in front of it
        count += rate; if (count >= 1) { count -= 1; for (int c = 0; c < 2; ++c) hold[c] = floorf(Clip(y[c] * 1.3f, -1, 1) * bits + .5f) / bits / 1.3f; }
        for (int c = 0; c < 2; ++c) y[c] = hold[c] + .45f * bump[c].Band(hold[c]);
      }
      if (kind == SAD_TAPE) {
        if (drop_left <= 0) { if (dice.One() < 1.1f * k.dirt * k.dirt / kFs) { drop_left = (.03f + .18f * dice.One()) * kFs; drop_to = .3f + .5f * dice.One(); } } else if (--drop_left <= 0) drop_to = 0;
        drop += .0014f * (drop_to - drop); for (int c = 0; c < 2; ++c) { y[c] = air[c].z += dull * (y[c] - air[c].z); y[c] = y[c] * (1 - .7f * drop) + lift * 2.2f * hiss * pink[c].Get(dice.Any()); }
      }
      keep += .001f * (keep_to - keep); float a, b; const float gate = k.hold ? 0 : 1; wash.Process(gate * y[0], gate * y[1], keep, k_top, k_low, &a, &b);
      y[0] = (1 - .45f * share) * y[0] + share * a; y[1] = (1 - .45f * share) * y[1] + share * b;
      // The cloud goes into the amplifier too, and that is what makes it a wall.
      for (int c = 0; c < 2; ++c) { const float m = emph[c].Low(y[c], k25), h = (m + 1.5f * (y[c] - m)) * push; y[c] = (h + .12f * h * h * k.dirt) / sqrtf(1 + h * h) * unpush; }
      const float e = pump.Low(std::max(fabsf(y[0]), fabsf(y[1])), std::max(fabsf(y[0]), fabsf(y[1])) > pump.z ? .004f : .00012f), g = kind == TRIPHOP ? 1.5f / (1 + 3.5f * e) : 1;
      l[n] = lo[0].High(hi[0].Low(g * y[0])); r[n] = lo[1].High(hi[1].Low(g * y[1]));
    }
    if (kind == TRIPHOP) record->Process(l, r, size); else for (int n = 0; n < size; ++n) { l[n] = Safe(l[n]); r[n] = Safe(r[n]); }
  }
};
}
}
