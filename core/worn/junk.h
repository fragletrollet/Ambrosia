// JUNK: four worn machines. One knob wears them out; its end is still music.
#pragma once
#include "parts.h"
namespace xxl {
namespace worn {
// 512 lines of spectrum and back again, overlapped: what music codecs use. An old public method (Princen and Bradley, 1987).
struct Mdct {
  enum { N = 512, M = N / 2 };
  float w[2 * N], cs[M], sn[M], fc[M / 2], fs[M / 2]; int rev[M];
  void Init() {
    for (int i = 0; i < 2 * N; ++i) w[i] = sinf(kPi * (i + .5f) / (2 * N));
    for (int i = 0; i < M; ++i) { const float a = kPi * (4 * i + 1) / (4.0f * N); cs[i] = cosf(a); sn[i] = sinf(a); int b = 0; for (int j = 0; j < 8; ++j) b |= (i >> j & 1) << (7 - j); rev[i] = b; }
    for (int i = 0; i < M / 2; ++i) { fc[i] = cosf(2 * kPi * i / M); fs[i] = -sinf(2 * kPi * i / M); }
  }
  // A transform in four parts, so that no block of sound has to do it all: Start, Turn twice, End.
  void Start(const float* u, float* a, float* b) const { for (int n = 0; n < M; ++n) { const float p = u[2 * n], q = u[N - 1 - 2 * n]; const int j = rev[n]; a[j] = p * cs[n] + q * sn[n]; b[j] = q * cs[n] - p * sn[n]; } }
  void Turn(float* a, float* b, int from, int to) const {
    for (int len = from; len <= to; len *= 2) for (int j = 0, half = len / 2; j < half; ++j) {
      const float c = fc[j * (M / len)], s = fs[j * (M / len)];
      for (int p = j; p < M; p += len) { const int q = p + half; const float x = a[q] * c - b[q] * s, y = a[q] * s + b[q] * c; a[q] = a[p] - x; b[q] = b[p] - y; a[p] += x; b[p] += y; }
    }
  }
  void End(const float* a, const float* b, float* u) const { for (int k = 0; k < M; ++k) { u[2 * k] = a[k] * cs[k] + b[k] * sn[k]; u[N - 1 - 2 * k] = -(b[k] * cs[k] - a[k] * sn[k]); } }
  void Fold(const float* x, float* u) const {        // 2N in, N out
    const int h = N / 2; for (int n = 0; n < h; ++n) { u[n] = -w[3 * h - 1 - n] * x[3 * h - 1 - n] - w[3 * h + n] * x[3 * h + n]; u[h + n] = w[n] * x[n] - w[N - 1 - n] * x[N - 1 - n]; }
  }
  void Unfold(const float* u, float* tail, float* out) const {      // N in, N out; tail: what the next one is added to
    const int h = N / 2; const float g = 2.0f / N;
    for (int n = 0; n < h; ++n) { out[n] = tail[n] + g * w[n] * u[h + n]; out[N - 1 - n] = tail[N - 1 - n] - g * w[N - 1 - n] * u[h + n]; }
    for (int n = 0; n < h; ++n) { tail[h - 1 - n] = -g * w[3 * h - 1 - n] * u[n]; tail[h + n] = -g * w[3 * h + n] * u[n]; }
  }
};
struct Codec {                                       // one channel. Too few bits: weak lines fall out and come back, which is what chirps
  float in[2 * Mdct::N], u[Mdct::N], tail[Mdct::N], out[2][Mdct::N], level[24]; int at, side, stage, frame;
  void Init(int start) { memset(this, 0, sizeof(*this)); at = start; }
  float Sample(float x) { const float y = out[side][at]; in[Mdct::N + at] = x; if (++at == Mdct::N) { at = 0; side ^= 1; stage = 1; memcpy(keep, in, sizeof(in)); memcpy(in, in + Mdct::N, Mdct::N * sizeof(float)); } return y; }
  // A frame is worked out in twelve steps, one in each block of sound: none of them may take long. A frame has 42 blocks, and the
  // two channels are half a frame apart, so they never work at the same time.
  void Work(const Mdct& m, float few, int top) {
    enum { N = Mdct::N };
    switch (stage) {
      case 0: return;
      case 1: m.Fold(keep, u); break;
      case 2: m.Start(u, a, b); break;
      case 3: case 9: m.Turn(a, b, 2, 16); break;
      case 4: case 10: m.Turn(a, b, 32, 256); break;
      case 5: m.End(a, b, u); for (int i = top; i < N; ++i) u[i] = 0; break;
      case 6: Coarse(few, 0, 17); break;
      case 7: Coarse(few, 17, 22); break;
      case 8: m.Start(u, a, b); break;
      case 11: m.End(a, b, u); break;
      case 12: m.Unfold(u, tail, out[side ^ 1]); stage = 0; return;
    }
    ++stage;
  }
  void Coarse(float few, int from, int to) {
    static const short edge[23] = { 0, 4, 8, 12, 16, 20, 24, 30, 36, 44, 54, 66, 82, 102, 128, 156, 190, 226, 264, 308, 360, 424, 512 };
    if (!from) { near = 0; fresh = !(frame++ & 1); }      // how loud each band is, looked at in every other frame
    for (int b = from; b < to; ++b) {
      if (fresh) { float e = 0; for (int i = edge[b]; i < edge[b + 1]; ++i) e = std::max(e, fabsf(u[i])); level[b] = e; }
      near = std::max(level[b], near * .55f);        // what a louder neighbour hides
      const float hide = near * (few * (.25f + .035f * b)) + few * .02f, one = 1 / (hide + 1e-9f);
      for (int i = edge[b]; i < edge[b + 1]; ++i) {
        const float x = fabsf(u[i]) * one; if (x < .49f) { u[i] = 0; continue; }
        const int q = int(sqrtf(x * sqrtf(x)) + .42f); u[i] = copysignf((q <= 1 ? 1 : q == 2 ? 2.5198421f : q == 3 ? 4.3267487f : powf(float(q), 1.33333f)) * hide, u[i]);
      }
    }
  }
  float near, a[Mdct::M], b[Mdct::M]; bool fresh;
  float keep[2 * Mdct::N];
};
struct Junk {
  enum { TAPE, RADIO, DISC, TOY };
  struct Knobs { int kind; float wear, wobble, noise, skip, box, longer, push; } k;      // longer: how long each fault lasts, 1 = as made. push: how hard it is driven
  Line<65536> line[2]; Dice dice; Box box; Pink pink[2]; Svf hi[2], lo[2], pre[2], post[2], dropped[2]; Pole env, slow, emph[2], flut, sag, air[2];
  Wander w[8]; float phase[4], drop, drop_to, drop_left, hold[2], count, gsm, whistle; float agc; double time;
  Mdct mdct; Codec codec[2]; 
  float loop_left, loop_len, loop_at, loop_fade, tick; float quiet, lift;
  void Init() { memset(this, 0, sizeof(*this)); dice.s = 4711; mdct.Init(); codec[0].Init(0); codec[1].Init(Mdct::N / 2); for (Wander& x : w) x.t = dice.One(); lift = agc = 1; }
  void Set(const Knobs& n) {
    k = n; static const float from[4][2] = { { 30, 70 }, { 160, 320 }, { 18, 18 }, { 170, 260 } }, to[4][2] = { { 14000, 4200 }, { 5200, 2900 }, { 15500, 9000 }, { 9000, 4300 } };
    for (int c = 0; c < 2; ++c) { lo[c].Set(Geo(from[k.kind][0], from[k.kind][1], k.wear), .75f); hi[c].Set(Geo(to[k.kind][0], to[k.kind][1], k.wear), .8f); pre[c].Set(Rate() * .42f, .7f); post[c].Set(Rate() * .62f, .7f); }
    static const float hz[5] = { 190, 340, 620, 1150, 2300 }, db[5] = { 4, 7, 5, 6, 4 };
    box.Set(k.box, hz, db, 150, 5200, k.kind == TOY ? .5f + .8f * k.wear : .2f);
  }
  float Rate() const { return Geo(20000, 7500, k.wear); }
  void Process(float* l, float* r, int size) {
    const float we = k.wear; const int kind = k.kind;
    const float hiss = (kind == TAPE ? Db(-60 + 20 * k.noise + 5 * we) : kind == RADIO ? Db(-58 + 22 * k.noise + 5 * we) : kind == TOY ? Db(-72 + 20 * k.noise) : 0) * (k.noise > 0);
    const float mu = 255, bits = exp2f(Mix(6.5f, 3.6f, we)), step_rate = Rate() / kFs;
    const int top = int(Mix(330, 190, we));
    const float pull = powf(k.push, -.65f), slower = 1 / k.longer; const float dull = K(Geo(13000, 1100, std::min(1.0f, drop))), k25 = K(2500), push = 1.6f + 3.5f * we, unpush = powf(push, -.75f);
    for (int n = 0; n < size; ++n) {
      float x[2] = { k.push * l[n], k.push * r[n] }; const float in = std::max(fabsf(x[0]), fabsf(x[1])), loud = env.Low(in, in > env.z ? .01f : .0003f);
      if (loud > .0006f) quiet = 0; else quiet += 1 / kFs;
      lift = Clip(lift + (quiet > 2 ? -1 / (1.0f * kFs) : 1 / (.03f * kFs)), 0, 1);
      if (kind == TAPE) {
        // The motor: slow wandering, the turn of the capstan, and a quick shiver.
        const float wob = k.wobble * k.wobble; phase[0] += 1.27f / kFs; phase[0] -= floorf(phase[0]); phase[1] += (9.1f + w[3].Get(&dice, .7f)) / kFs; phase[1] -= floorf(phase[1]);
        const float d = 400 * wob * (1 + w[0].Get(&dice, .45f)) + 60 * wob * (1 + w[1].Get(&dice, 1.7f)) + 22 * wob * (1 + sinf(2 * kPi * phase[0])) + 2.2f * k.wobble * (1 + sinf(2 * kPi * phase[1])) + 3;
        // Where the coating is gone the sound goes dull and quiet for a moment.
        if (drop_left <= 0) { if (dice.One() < we * we * 1.3f / kFs) { drop_left = k.longer * (.03f + .16f * dice.One()) * kFs; drop_to = .35f + .6f * dice.One(); } } else if (--drop_left <= 0) drop_to = 0;
        drop += .0016f * (drop_to - drop);
        for (int c = 0; c < 2; ++c) {
          line[c].Write(x[c]); float y = line[c].Read(d * (c ? 1.002f : 1));
          const float a = emph[c].Low(y, k25), h = y - a, g = push; y = (a + 1.7f * h) * g;      // the treble reaches the limit of the tape first
          y = (y + .07f * we * y * y) / sqrtf(1 + y * y) * unpush; 
          y = air[c].z += dull * (y - air[c].z);
          x[c] = y * (1 - .75f * drop) + hiss * 2.2f * pink[c].Get(dice.Any()) * lift;
          x[c] = lo[c].High(hi[c].Low(x[c]));
        }
      } else if (kind == RADIO) {
        float m = .5f * (x[0] + x[1]);
        // A distant station: two ways through the sky, one longer than the other. The carrier goes down with the sound, and then it is bent.
        line[0].Write(m); const float far = 45 + 40 * w[0].Get(&dice, .21f * slower) + 12 * k.wobble * w[1].Get(&dice, .9f), fade = .5f + .5f * w[2].Get(&dice, .33f * slower), deep = we * (.25f + .7f * fade);
        const float other = line[0].Read(std::max(2.0f, far)), direct = line[0].Read(2), sum = direct - deep * .9f * other;
        const float carrier = 1.25f - .75f * deep, mod = 1.3f * sum, bent = sqrtf((carrier + mod) * (carrier + mod) + deep * deep * .5f * (mod * mod + .02f)) - sqrtf(carrier * carrier + deep * deep * .01f);
        slow.Low(bent, .0008f); float y = (bent - slow.z) * .85f;
        // The receiver turns itself up when little comes in, and the noise with it.
        const float want = 1 / (1 + 9 * loud); agc += (want > agc ? .00006f : .0008f) * (want - agc);
        float st = pink[0].Get(dice.Any()) * (.5f + .5f * w[3].Get(&dice, 5) * we + .35f);
        if (dice.One() < (.4f + 5 * we) * k.noise / kFs) tick = Db(-10) * expf(.6f * dice.Bell()) * (.35f + we);
        tick *= .9985f; st += 1.5f * tick * dice.Any();
        phase[0] += (620 + 380 * w[4].Get(&dice, .13f)) / kFs; phase[0] -= floorf(phase[0]); const float wh = std::max(0.0f, w[5].Get(&dice, .2f)) * we * k.noise;      // another station, close by: a soft whistle
        y += lift * (2.4f * hiss * st * (.35f + 1.3f * agc) + .012f * wh * sinf(2 * kPi * phase[0]));
        y = y / sqrtf(1 + .6f * y * y); y = lo[0].High(hi[0].Low(lo[1].High(hi[1].Low(y)))); x[0] = x[1] = 1.15f * y;
      } else if (kind == DISC) {
        // Sticks now and then: a few whole frames of the disc (1/75 second) come round some times, in step with what was just played.
        for (int c = 0; c < 2; ++c) line[c].Write(x[c]);
        const float rise = in - slow.z; slow.Low(in, .004f);
        if (loop_left <= 0) { if (k.skip > 0 && loud > .004f && rise > .05f && dice.One() < .02f * k.skip) { loop_len = 640 * std::min(13, std::max(1, int(k.longer * (3 + int(11 * dice.One()))))); loop_left = loop_len * (2 + int(5 * dice.One() * (.5f + k.skip))); loop_at = -loop_len; loop_fade = 0; } }
        if (loop_left > 0) {                         // first it plays the piece, then again and again
          ++loop_at; --loop_left; const float back = loop_at < 0 ? 0 : loop_len * (1 + int(loop_at / loop_len)), in_piece = fmodf(loop_at + loop_len, loop_len);
          for (int c = 0; c < 2; ++c) { float y = line[c].Read(std::min(2 + back, 65000.0f)); if (in_piece < 48 && loop_at >= 0) { const float g = in_piece / 48; y = g * y + (1 - g) * line[c].Read(std::min(2 + back - loop_len, 65000.0f)); } x[c] = y; }
          if (loop_left <= 0) { loop_fade = 1; loop_at = 2 + back; }
        } else if (loop_fade > 0) { loop_fade -= 1 / 480.0f; for (int c = 0; c < 2; ++c) x[c] += std::max(0.0f, loop_fade) * (line[c].Read(std::min(loop_at, 65000.0f)) - x[c]); }
        const float m = codec[0].Sample(.5f * (x[0] + x[1])), s = codec[1].Sample(.5f * (x[0] - x[1])) ; x[0] = m + s; x[1] = m - s;
        for (int c = 0; c < 2; ++c) x[c] = hi[c].Low(x[c]);
      } else {
        // A toy with an old sampler chip and flat batteries: loud notes pull the pitch down a little.
        float m = .5f * (x[0] + x[1]); line[0].Write(m); const float low = sag.Low(std::min(loud * 3, 1.0f), .00035f), d = 3 + 260 * k.wobble * low + 90 * k.wobble * k.wobble * (1 + w[0].Get(&dice, .6f));
        m = pre[0].Low(line[0].Read(d)); count += step_rate * (1 - .05f * k.wobble * low);
        if (count >= 1) { count -= 1; const float a = Clip(1.6f * m, -1, 1), e = logf(1 + mu * fabsf(a)) / logf(1 + mu), q = floorf(e * bits + .5f) / bits; hold[0] = copysignf((powf(1 + mu, q) - 1) / mu, a) / 1.6f; }
        float y = post[0].Low(hold[0]); y += lift * 2.2f * hiss * pink[0].Get(dice.Any()); y = lo[0].High(hi[0].Low(y)); x[0] = x[1] = 1.1f * y;
      }
      l[n] = Safe(pull * box.Process(0, x[0], &dice)); r[n] = Safe(pull * box.Process(1, x[1], &dice));
    }
    if (kind == DISC) { codec[0].Work(mdct, Geo(.12f, 1.25f, we), top); codec[1].Work(mdct, Geo(.2f, 1.9f, we), int(top * .7f)); }
  }
};
}
}
