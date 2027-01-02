// RECORD: an old record. The dirt lies on the record, not in time: it comes round with every turn, slows down with the platter,
// and pushes the needle about in the music.
#pragma once
#include "parts.h"
namespace xxl {
namespace worn {
template <bool kRough> struct Turntable {             // kRough: the needle jumps, tears and gathers dust as well
  enum { LP, SINGLE, SHELLAC, WAX };
  struct Knobs { int kind; float dust, size, warp, wear, bump, box; bool stop, lock; float stop_seconds, noise, shiver, ruin; } k;
  enum { kTape = kRough ? 262144 : 131072 }; Line<kTape> line[2]; Dice dice;                   // 2.7 s: one turn of an LP is 1.8
  double at; float speed, lag, pattern[24], turn;    // at: turns since the start
  struct Scratch { float angle, step, life, age, strength; } scratch[20];
  // The dirt: up to 128 specks, each at its own place in the turn. Most of them come back turn after turn, and are slowly replaced.
  enum { kSpecks = 128 };
  struct Speck { float place, rank, l, r, ms; int turns; } speck[kSpecks];
  struct Click { float t, d, l, r; bool on; } click[24]; int next_click, active;
  Svf lo[2], hi[2], tip[2]; Pole side, bass[2], high[2], motor, e_in; Pink pink[2]; Pole rumble, rumble2; Box horn;
  int speck_at; bool speck_done; float Long(float u) const { return .07f + (.2f + 1.1f * k.size) * u * u; }      // ms: mostly tiny
  float duck, jolt, jolt_to, lift, quiet, held; bool locked; float fade, old_lag, gap;
  float skip, old_skip, skip_fade, mud; int stuck; Wander ball; Pole muddy[2], tear[2];
  static float Rpm(int kind) { static const float r[4] = { 33.333f, 45, 78, 160 }; return r[kind]; }
  void Init() { memset(this, 0, sizeof(*this)); dice.s = 77; speed = 1; lift = 1; ball.t = .5f; for (float& p : pattern) p = dice.One(); for (Scratch& s : scratch) New(&s), s.age = dice.One() * s.life; for (Speck& s : speck) { New(&s); s.turns = int(s.turns * dice.One()); } }
  void New(Scratch* s) { s->angle = dice.One(); s->step = .006f * dice.Any(); s->life = 3 + 9 * dice.One(); s->age = 0; s->strength = expf(.7f * dice.Bell()); }
  void New(Speck* s) { s->place = dice.One(); s->rank = dice.One(); s->ms = dice.One(); s->turns = 4 + int(12 * dice.One()); Wall(expf(.9f * dice.Bell()), &s->l, &s->r); }
  // Dirt lies against one wall of the groove more than the other, and a wall is a channel.
  void Wall(float strength, float* l, float* r) { const float where = dice.Any(), up = dice.Any() > 0 ? strength : -strength, far = Db(-22 * sqrtf(fabsf(where))) * (dice.Any() > 0 ? 1 : -1); *l = where < 0 ? up : up * far; *r = where < 0 ? up * far : up; }
  // A speck lifts the needle and lets it down again. The pick-up hears how fast it moves: one wave, up and down, louder when the record is fast.
  void Hit(float l, float r, float ms) { Click& c = click[next_click = (next_click + 1) % 24]; if (!c.on) ++active; c.on = true; c.t = 0; c.d = 1000 / (ms * kFs); c.l = l; c.r = r; }
  void Hit(float strength, float ms) { float a, b; Wall(strength, &a, &b); Hit(a, b, ms); }
  void Set(const Knobs& n) {
    k = n; static const float top[4][2] = { { 17000, 8000 }, { 14000, 6500 }, { 7500, 4200 }, { 4800, 3000 } }, low[4][2] = { { 25, 45 }, { 35, 70 }, { 90, 160 }, { 190, 320 } };
    static const float tip_hz[4] = { 11000, 9000, 3600, 2500 };
    for (int c = 0; c < 2; ++c) { hi[c].Set(Geo(top[k.kind][0], top[k.kind][1], k.wear), .8f); lo[c].Set(Geo(low[k.kind][0], low[k.kind][1], k.wear), .75f); tip[c].Set(tip_hz[k.kind] * (c ? 1.04f : 1), 1.6f); }
    static const float wood[5] = { 148, 233, 391, 710, 1480 }, wood_db[5] = { 5, 6, 4, 5, 3 }, horn_hz[5] = { 310, 560, 930, 1650, 2700 }, horn_db[5] = { 4, 8, 6, 8, 5 };
    const bool h = k.kind >= SHELLAC; horn.Set(k.box, h ? horn_hz : wood, h ? horn_db : wood_db, h ? 220 : 90, h ? 4200 : 7000, .25f);
  }
  void Process(float* l, float* r, int size) {
    const float rps = Rpm(k.kind) / 60, turn_samples = kFs / rps, per = rps / kFs;
    const float amount = k.dust * k.dust, fine = 1 - k.size;
    const float specks = (6 + 190 * amount) * (.25f + 1.5f * fine) / kFs, many = .8f * specks * turn_samples / kSpecks, tiny = Db(-37 + 15 * k.dust) * (k.kind >= SHELLAC ? 1.5f : 1);
    const int scratches = int(amount * (1.5f + 8 * k.size) + .5f); const float big = Db(-31 + 15 * k.dust) * (.4f + .9f * k.size);
    const float surface = k.noise * Db(-63 + 24 * k.dust + 6 * k.wear + (k.kind == SHELLAC ? 7 : k.kind == WAX ? 9 : 0)), rum = Db(-50 + 10 * k.wear);
    const float warp2 = k.warp * k.warp, off = .0012f + .011f * warp2 + .018f * warp2 * warp2, wow = k.warp > 0 ? off / (2 * kPi * rps) * kFs * std::min(1.0f, 8 * k.warp) : 0, flutter = k.shiver * k.warp * (k.kind == WAX ? 9 : 4);
    const float k7 = K(7), k38 = K(38); const float bend = k.wear * 2.6f, hot = 1 + 7 * k.wear, k_bass = K(150), k_high = K(2200), mono = k.kind >= SHELLAC ? 0 : 1 - .5f * k.wear;
    const float down = 1 / (k.stop_seconds * kFs), up = 5 * down, base = 2 * wow + 2 * flutter + 40;
    for (int n = 0; n < size; ++n) {
      // The platter.
      speed = k.stop ? std::max(0.0f, speed - down) : std::min(1.0f, speed + up);
      const float v = speed * (2 - speed);           // friction: it goes slower and slower
      const float before = float(at - floor(at)); at += per * v; const float angle = float(at - floor(at));
      if (angle < before) { const int i = int(dice.One() * 23.9f); pattern[i] = dice.One(); }
      const float q = angle * 24; const int q0 = int(q) % 24; const float u = q - int(q), w = u * u * (3 - 2 * u), pat = Mix(pattern[q0], pattern[(q0 + 1) % 24], w);
      // The needle is lifted after a few seconds of silence, and put down with the next note.
      const float loud = e_in.Low(std::max(fabsf(l[n]), fabsf(r[n])), .003f);
      if (loud > .0006f) quiet = 0; else quiet += 1 / kFs;
      lift = Clip(lift + (quiet > 6 ? -1 / (1.5f * kFs) : 1 / (.02f * kFs)), 0, 1);
      // Dirt.
      if (dice.One() < .4f * specks * v) Hit(tiny * expf(.8f * dice.Bell()), Long(dice.One()));
      const float spot = angle * kSpecks; const int here = int(spot) & (kSpecks - 1);
      if (here != speck_at) { speck_at = here; speck_done = false; }
      Speck& p = speck[here];
      if (!speck_done && spot - int(spot) >= p.place) {
        speck_done = true;
        if (p.rank < many * (.3f + 1.4f * pat)) { const float a = tiny * (.75f + .35f * dice.One()); Hit(a * p.l, a * p.r, Long(p.ms)); }
        if (--p.turns <= 0) New(&p);
      }
      if (v > 0) for (int i = 0; i < scratches; ++i) {
        Scratch& s = scratch[i]; const bool pass = angle >= before ? s.angle > before && s.angle <= angle : s.angle > before || s.angle <= angle;
        if (!pass) continue;
        const float a = s.strength * sinf(kPi * std::min(1.0f, (s.age + .5f) / (s.life + 1)));
        Hit(big * a, .25f + 1.3f * k.size * dice.One()); Hit(.5f * big * a, 2 + 2.5f * dice.One());      // the tick, and the thump of the arm
        if (kRough && a > .55f && dice.One() < .8f * k.ruin) {      // the needle jumps one groove back, sometimes over and over, and then it gets past
          old_skip = skip; const float more = skip + float(int(turn_samples)); const bool back = more < 190000 && at * turn_samples > more + 30000 && (stuck > 0 || skip <= 0 || dice.One() < .35f); if (back && !stuck) stuck = 1 + int(4 * k.ruin * dice.One()); else if (stuck) --stuck;
          skip = back ? more : 0; skip_fade = 1; Hit(1.3f * big, .4f); Hit(1.5f * big, 5); duck = .8f;
        }
        duck = std::min(.85f, duck + k.bump * .5f * a); jolt_to += k.bump * 26 * a * dice.Any();
        s.angle += s.step; s.angle -= floorf(s.angle); if (++s.age > s.life) New(&s);
      }
      float cl = 0, cr = 0;
      if (active) for (Click& c : click) if (c.on) { const float y = sinf(2 * kPi * c.t) * sinf(kPi * c.t); cl += c.l * y; cr += c.r * y; c.t += c.d * (.15f + .85f * v); if (c.t >= 1) { c.on = false; --active; } }
      // Where the needle is in the music.
      jolt_to *= .9993f; jolt += .01f * (jolt_to - jolt); duck *= .9988f;
      const float mot = motor.Low(dice.Any(), k7) * 14;
      const float eccentric = wow * (1 + .8f * sinf(2 * kPi * angle) + .2f * sinf(4 * kPi * angle + 1)) + flutter * (1 + Clip(mot, -1, 1)) + jolt;
      if (k.lock && !locked) { locked = true; held = 0; Hit(.12f, .5f); Hit(.1f, 4); }
      if (!k.lock && locked) { locked = false; old_lag = lag; lag = 0; gap = 1; Hit(.1f, .5f); }
      float x[2];
      if (locked) {                                  // the last turn, for ever; the jump back is heard
        held += v; if (held >= turn_samples) { held -= turn_samples; Hit(.10f, .4f); Hit(.07f, 3.5f); }
        const float d = base + turn_samples - held + eccentric - wow, edge = std::min(1.0f, held / 32);
        for (int c = 0; c < 2; ++c) { x[c] = line[c].Read(d); if (edge < 1) x[c] = edge * x[c] + (1 - edge) * line[c].Read(std::max(2.0f, base - held + eccentric - wow)); }
      } else {
        line[0].Write(l[n]); line[1].Write(r[n]);
        if (v < 1) lag = std::min(lag + 1 - v, 125000.0f); else if (lag > 0) { old_lag = lag; lag = 0; fade = 1; }
        const float d = kRough ? std::min(base + lag + skip + eccentric - wow, kTape - 700.0f) : base + lag + eccentric - wow;
        for (int c = 0; c < 2; ++c) { const float lean = bass[c].z + .5f * high[c].z; x[c] = line[c].Read(std::max(2.0f, d + bend * lean * 4)); if (fade > 0) x[c] += fade * (line[c].Read(std::min(old_lag + d, kTape - 1072.0f)) - x[c]); }
        if (kRough && skip_fade > 0) { for (int c = 0; c < 2; ++c) x[c] += skip_fade * (line[c].Read(Clip(base + lag + old_skip + eccentric - wow, 2, kTape - 700.0f)) - x[c]); skip_fade -= 1 / 120.0f; }
        fade = std::max(0.0f, fade - 1 / 2400.0f);
        if (gap > 0) { gap -= 1 / 2400.0f; const float g = std::max(0.0f, 1 - 2 * gap); x[0] *= g; x[1] *= g; }      // put back in the music
      }
      // A groove cannot turn faster than the needle: loud treble flattens. Below 150 Hz both walls move together.
      const float hit = (1 - duck) * std::min(1.0f, 12 * v);
      for (int c = 0; c < 2; ++c) { const float a = high[c].Low(x[c], k_high), h = (x[c] - a) * hot; bass[c].Low(x[c], k_bass);
        if (kRough) { const float t = fabsf(x[c] - a), e = tear[c].Low(t, .01f); x[c] += k.ruin * (1.7f * e + 3.2f * std::max(0.0f, t - .035f)) * dice.Any(); }      // the wall is scraped off: loud treble turns into tearing
        x[c] = hit * (a + h / (1 + fabsf(h) * 1.2f) / hot * (1 + .5f * k.wear)); }
      const float m = .5f * (x[0] + x[1]), s = .5f * (x[0] - x[1]), s2 = mono * (s - side.Low(s, k_bass));
      const float hiss = surface * v * (.45f + .9f * pat), deep = rumble2.Low(rumble.Low(dice.Any(), k38), k38) * 30 * rum * v;
      const float p0 = pink[0].Get(dice.Any()), p1 = pink[1].Get(dice.Any());
      const float dirt[2] = { cl * v + 2.2f * hiss * p0, (k.kind >= SHELLAC ? cl : cr) * v + 2.2f * hiss * (k.kind >= SHELLAC ? p0 : p1) };
      float* const out[2] = { l + n, r + n };
      if (kRough) mud = Clip(k.ruin * (1.6f * ball.Get(&dice, .28f) - .1f), 0, 1);      // a ball of dust grows on the needle, and falls off
      for (int c = 0; c < 2; ++c) {
        tip[c].In(dirt[c]); const float d = lift * (.55f * dirt[c] + .6f * tip[c].band * tip[c].r + deep);
        float y = lo[c].High(hi[c].Low(m + (c ? -s2 : s2) + d));
        if (kRough) { const float t = muddy[c].Low(y, .11f), g = 1 + 2 * mud; y = Mix(y, t * g / sqrtf(1 + 9 * mud * t * t * g) * .8f, .85f * mud); }
        *out[c] = Safe((kRough && k.kind >= SHELLAC ? 1.6f : 1) * horn.Process(c, y, &dice));
      }
    }
  }
};
using Record = Turntable<false>;
using Rough = Turntable<true>;
}
}
