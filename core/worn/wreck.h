// The new JUNK: how sound is really ruined. A music file with too few bits, a mobile call, PC speakers beside a mobile, a receiver that is a little
// off the station. Own code; the codecs follow public methods (MDCT coding; linear prediction with a long-term predictor and a thinned-out pulse
// grid, as in GSM 06.10). One knob ruins it all; two more take one part of the damage out, or push it further.
#pragma once
#include "junk.h"
#include "record.h"
namespace xxl {
namespace worn {
struct Low4 { Svf a, b; void Set(float hz) { a.Set(hz, .541f); b.Set(hz, 1.307f); } float Get(float x) { return b.Low(a.Low(x)); } };

// The side goes first, then bands go out and come back, and attacks smear ahead of themselves, as the blocks get longer in time (a lower sample
// rate). Then frames stick, get lost or are read from the wrong place.
struct BadFile {
  enum { N = Mdct::N };
  struct Side { float in[2 * N], keep[2 * N], u[N], held[N], tail[N], out[2][N], a[Mdct::M], b[Mdct::M], level[24], e[24], top, near; bool off[24]; int at, side, stage; } s[2];
  Dice dice; Low4 down[2], up[2], up2[2]; int step, phase, stuck, slip, slip_left, lost, squeal_band; float hold[2], squeal, few[2], gone[2], damage, longer, sent;
  void Init() { memset(this, 0, sizeof(*this)); dice.s = 99; s[1].at = N / 2; sent = -1; Set(0, 0, 0, 1); }
  void Set(float d, float errors, float starved, float longer_) {
    for (int c = 0; c < 2; ++c) { few[c] = Geo(.08f, c ? 1.6f : .95f, sqrtf(starved)); gone[c] = (c ? .11f : .042f) * starved * sqrtf(starved); }
    damage = errors > .35f ? (errors - .35f) * (errors - .35f) * .32f : 0; longer = longer_;
    if (fabsf(d - sent) < .002f) return;
    sent = d; const int want = d < .25f ? 1 : d < .55f ? 2 : d < .85f ? 3 : 4; if (want != step) { step = want; phase = 0; }
    const float hz = std::min(15500.0f, kFs / step * (.44f - .06f * d)); for (int c = 0; c < 2; ++c) { down[c].Set(hz); up[c].Set(hz); up2[c].Set(hz * 1.1f); }
  }
  static const short* Edge() { static const short edge[23] = { 0, 4, 8, 12, 16, 20, 24, 30, 36, 44, 54, 66, 82, 102, 128, 156, 190, 226, 264, 308, 360, 424, 512 }; return edge; }
  void Look(Side& q) { const short* edge = Edge(); q.top = 1e-6f; q.near = 0; for (int b = 0; b < 22; ++b) { float e = 0; for (int i = edge[b]; i < edge[b + 1]; ++i) e += q.u[i] * q.u[i]; q.e[b] = sqrtf(e / (edge[b + 1] - edge[b])); q.level[b] = std::max(q.e[b], .6f * q.level[b]); q.top = std::max(q.top, q.level[b]); } }
  // What the ear would miss least is thrown away first. A band that just went out needs more to come back: so they flicker.
  void Coarse(Side& q, int c, int from, int to) {
    const short* edge = Edge();
    for (int b = from; b < to; ++b) {
      q.near = std::max(q.e[b], .5f * q.near); const float need = gone[c] * q.top * (.3f + .07f * b) * (q.off[b] ? 2.2f : 1) * (.6f + .8f * dice.One());
      q.off[b] = b > 2 && (q.e[b] < need || (c && sent > .5f && dice.One() < sent - .45f));
      if (q.off[b]) { for (int i = edge[b]; i < edge[b + 1]; ++i) q.u[i] = 0; continue; }
      const float hide = q.near * few[c] * (.3f + .03f * b) + 1e-7f, one = 1 / hide;
      for (int i = edge[b]; i < edge[b + 1]; ++i) {
        const float x = fabsf(q.u[i]) * one; if (x < .5f) { q.u[i] = 0; continue; }
        const int n = int(sqrtf(x * sqrtf(x)) + .42f); q.u[i] = copysignf((n <= 1 ? float(n) : n == 2 ? 2.5198421f : n == 3 ? 4.3267487f : powf(float(n), 1.33333f)) * hide, q.u[i]);
      }
    }
  }
  // Damaged on the way: stuck, lost, or all lines some places too far.
  void Damage(Side& q, int c) {
    if (!c) {
      if (stuck > 0) --stuck; else if (lost > 0) --lost;
      else if (dice.One() < damage * step) {
        const float w = dice.One();
        if (w < .5f) stuck = 1 + int(longer * (1 + 7 * dice.One() * (1.3f - .2f * step))); else if (w < .62f) lost = 1 + int(2 * longer * dice.One());
        else if (w < .85f) { slip = 3 + int(26 * dice.One()); if (dice.Any() > 0) slip = -slip; slip_left = 1 + int(4 * longer * dice.One()); } else { squeal = 1; squeal_band = 8 + int(8 * dice.One()); }
      }
    }
    if (stuck > 0) { for (int i = 0; i < N; ++i) q.u[i] = q.held[i] *= .96f; } else memcpy(q.held, q.u, sizeof(q.u));
    if (lost > 0) memset(q.u, 0, sizeof(q.u));
    if (slip_left > 0) { if (slip > 0) { for (int i = N - 1; i >= 0; --i) q.u[i] = i >= slip ? q.u[i - slip] : 0; } else for (int i = 0; i < N; ++i) q.u[i] = i - slip < N ? q.u[i - slip] : 0; if (c) --slip_left; }
    if (squeal > .1f) { const int b = squeal_band; for (int i = Edge()[b]; i < Edge()[b + 1]; ++i) q.u[i] = (i - Edge()[b]) % 5 ? 0 : squeal * q.top * (dice.Any() > 0 ? 1 : -1); if (c) squeal *= .6f; }
  }
  // A frame in sixteen steps, one in each block of sound, so that none takes long. A frame has 42 blocks or more.
  void Work(const Mdct& m, int c) {
    Side& q = s[c];
    switch (q.stage) {
      case 0: return;
      case 1: m.Fold(q.keep, q.u); break;
      case 2: case 11: m.Start(q.u, q.a, q.b); break;
      case 3: case 12: m.Turn(q.a, q.b, 2, 16); break;
      case 4: case 13: m.Turn(q.a, q.b, 32, 256); break;
      case 5: case 14: m.End(q.a, q.b, q.u); break;
      case 6: Look(q); break;
      case 7: Coarse(q, c, 0, 17); break;
      case 8: Coarse(q, c, 17, 20); break;
      case 9: Coarse(q, c, 20, 22); break;
      case 10: Damage(q, c); break;
      case 15: m.Unfold(q.u, q.tail, q.out[q.side ^ 1]); q.stage = 0; return;
    }
    ++q.stage;
  }
  void Process(const Mdct& m, float* l, float* r, int size) {
    for (int n = 0; n < size; ++n) {
      const float x[2] = { down[0].Get(.5f * (l[n] + r[n])), down[1].Get(.5f * (l[n] - r[n])) };
      if (++phase >= step) { phase = 0; for (int c = 0; c < 2; ++c) { Side& q = s[c]; hold[c] = q.out[q.side][q.at] * step; q.in[N + q.at] = x[c]; if (++q.at == N) { q.at = 0; q.side ^= 1; q.stage = 1; memcpy(q.keep, q.in, sizeof(q.in)); memcpy(q.in, q.in + N, N * sizeof(float)); } } }
      float y[2]; for (int c = 0; c < 2; ++c) y[c] = up2[c].Get(up[c].Get(phase == 0 || step == 1 ? hold[c] : 0));
      l[n] = y[0] + y[1]; r[n] = y[0] - y[1];
    }
    Work(m, 0); Work(m, 1);
  }
};

// A mobile call: 8 kHz, and every 20 ms the throat is guessed again. Music was never meant to go through it.
struct Speech {
  enum { F = 160, S = 40, P = 8, kLate = 8 };
  float in[F], x[F], res[F], out[2 * F], state[P + 1], syn[P + 1], past[160 + F], k[P], old[P], pre, de, level; int at, base, stage, gone, lag, garble; Dice dice; float d; bool lost, nobody;
  void Init() { memset(this, 0, sizeof(*this)); dice.s = 5; lag = 60; }
  float Sample(float v, bool* full) { const float y = out[(base + at + 2 * F - kLate) % (2 * F)]; in[at] = v; *full = false; if (++at == F) { at = 0; base ^= F; *full = true; memcpy(x, in, sizeof(in)); stage = 1; } return y; }
  void Work() { if (!stage) return; if (stage == 1) Throat(); else Voice(stage - 2); if (++stage == 6) stage = 0; }
  void Throat() {
    float e0 = 0; for (int i = 0; i < F; ++i) { const float v = x[i]; x[i] = v - .86f * pre; pre = v; e0 += v * v; } e0 = sqrtf(e0 / F);
    // Eight reflection coefficients, coarse.
    float r[P + 1]; for (int j = 0; j <= P; ++j) { r[j] = 0; for (int i = j; i < F; ++i) r[j] += x[i] * x[i - j]; } r[0] = r[0] * 1.0005f + 1e-9f;
    float a[P + 1] = { 1 }, err = r[0]; for (int m = 0; m < P; ++m) { float s = r[m + 1]; for (int i = 1; i <= m; ++i) s += a[i] * r[m + 1 - i]; const float q = Clip(-s / err, -.985f, .985f); k[m] = q; float b[P + 1]; for (int i = 1; i <= m; ++i) b[i] = a[i] + q * a[m + 1 - i]; for (int i = 1; i <= m; ++i) a[i] = b[i]; a[m + 1] = q; err *= 1 - q * q; }
    static const float levels[P] = { 32, 32, 16, 16, 8, 8, 4, 4 }; for (int m = 0; m < P; ++m) { const float n = std::max(2.0f, levels[m] * (1.3f - 1.05f * d)), w = asinf(k[m]) / 1.5708f; k[m] = Clip(sinf(floorf(w * n + .5f) / n * 1.5708f), -.97f, .97f); }
    level = std::max(e0, .97f * level);
    if (garble > 0) { --garble; for (int m = 0; m < P; ++m) k[m] = Clip(old[m] + (m < 3 ? .5f : .9f) * dice.Any(), -.9f, .9f); }      // read wrong: the throat of something else
    nobody = d > .3f && e0 < .32f * level * d; if (lost) { ++gone; memcpy(k, old, sizeof(old)); } else { gone = 0; if (!nobody) memcpy(old, k, sizeof(old)); }
    if (nobody && !lost) memcpy(k, old, sizeof(old));
    // What the throat does not explain.
    for (int i = 0; i < F; ++i) { float f = x[i], b = x[i]; for (int m = 0; m < P; ++m) { const float g = state[m]; state[m] = b; const float nf = f + k[m] * g; b = g + k[m] * f; f = nf; } res[i] = f; }
  }
  void Voice(int sub) {
    const int bits = d < .35f ? 3 : d < .7f ? 2 : 1; float* const now = past + 160; const float* const e = res + S * sub; float y[S];
    if (lost) { const float g = gone < 3 ? .97f : .75f; if (garble > 0 && !sub) lag = 40 + int(80 * dice.One()); for (int i = 0; i < S; ++i) y[i] = g * now[i - lag]; }      // the last sound once more, and again
    else if (nobody) { for (int i = 0; i < S; ++i) y[i] = .015f * level * dice.Any(); }      // the line is dead, so the phone makes up some noise
    else {
      float best = 0; lag = 40; for (int n = 40; n <= 120; ++n) { float c = 0; for (int i = 0; i < S; ++i) c += e[i] * now[i - n]; if (c > best) { best = c; lag = n; } }
      float p = 1e-9f; for (int i = 0; i < S; ++i) p += now[i - lag] * now[i - lag]; const float b0 = best / p, b = b0 < .2f ? .1f : b0 < .5f ? .35f : b0 < .8f ? .65f : 1;
      float u[S]; for (int i = 0; i < S; ++i) u[i] = e[i] - b * now[i - lag];
      static const float h[5] = { .5f, .35f, .1f, 0, -.04f }; float w[S]; for (int i = 0; i < S; ++i) { w[i] = .7f * u[i]; for (int j = 1; j < 5; ++j) w[i] += .7f * h[j] * ((i >= j ? u[i - j] : 0) + (i + j < S ? u[i + j] : 0)); }
      int grid = 0; float most = -1; for (int g = 0; g < 3; ++g) { float q = 0; for (int i = g; i < S; i += 3) q += w[i] * w[i]; if (q > most) { most = q; grid = g; } }
      float top = 1e-7f; for (int i = grid; i < S; i += 3) top = std::max(top, fabsf(w[i])); top = exp2f(floorf(log2f(top) * 2 + .5f) * .5f);      // only each third pulse is sent, in a few steps
      const float n = float(1 << (bits - 1)); for (int i = 0; i < S; ++i) y[i] = b * now[i - lag]; for (int i = grid; i < S; i += 3) { const float q = Clip(w[i] / top, -1, 1); y[i] += 1.35f * top * (bits == 1 ? (q > .33f ? .75f : q < -.33f ? -.75f : 0) : (floorf(q * n * .999f) + .5f) / n); }
    }
    for (int i = 0; i < S; ++i) y[i] = Clip(y[i], -2, 2);
    memmove(past, past + S, 120 * sizeof(float)); memcpy(past + 120, y, S * sizeof(float));
    for (int i = 0; i < S; ++i) { float f = y[i]; for (int m = P - 1; m >= 0; --m) { f -= k[m] * syn[m]; syn[m + 1] = syn[m] + k[m] * f; } syn[0] = f; de = f + .86f * de; out[base + S * sub + i] = Clip(de, -1.5f, 1.5f); }
  }
};
struct Phone {
  Speech sp; Dice dice; Low4 down, up, up2; Svf lo, lo2, cone[4]; int phase, bad_left; float hold, d, line, loud, longer, gate; Pole env, slow; Line<4096> room; Wander link;
  void Init() { memset(this, 0, sizeof(*this)); dice.s = 12; sp.Init(); link.t = .5f; down.Set(3300); up.Set(3350); up2.Set(3600); static const float hz[4] = { 690, 1180, 1950, 2900 }; for (int i = 0; i < 4; ++i) cone[i].Set(hz[i], 4 + 2 * i); Set(0, 0, 0, 1); }
  void Set(float d_, float line_, float loud_, float longer_) { d = sp.d = d_; line = line_; loud = loud_; longer = longer_; lo.Set(Geo(210, 380, d), .8f); lo2.Set(Geo(160, 330, loud), .7f); }
  void Process(float* l, float* r, int size) {
    const float push = 1.6f + 1.6f * d;
    for (int n = 0; n < size; ++n) {
      const float x = down.Get(lo.High(.5f * (l[n] + r[n])));
      if (++phase >= 6) {
        phase = 0; const float v = x * push; bool full; hold = sp.Sample(v / sqrtf(1 + v * v * (.4f + d)), &full);
        if (full) {
          const float poor = Clip(.5f + .5f * link.Get(&dice, .55f * 960), 0, 1), q = line * line * poor * poor;      // the reception comes and goes: errors come in clusters, as in a car
          if (bad_left > 0) --bad_left; else if (dice.One() < .42f * q) { bad_left = 1 + int(longer * (9 * q * dice.One() + 1.5f * dice.One())); if (dice.One() < .6f * line) sp.garble = 2 + int(5 * dice.One()); }
          sp.lost = bad_left > 0;
        }
      }
      float y = up2.Get(up.Get(phase == 0 ? 6 * hold : 0));
      // Speakerphone: a tiny cone in a shell on a table, too loud, and it shuts off when it thinks you have stopped.
      const float e = env.Low(fabsf(y), fabsf(y) > env.z ? .02f : .0004f), lev = slow.Low(e, .00003f), open = e > .45f * loud * lev ? 1 : 1 - .96f * loud; gate += (open > gate ? .006f : .0007f) * (open - gate); y *= gate;
      float z = y; for (int i = 0; i < 4; ++i) z += (.5f + .5f * loud) * (i & 1 ? .8f : 1.2f) * cone[i].Band(y); const float over = fabsf(z) - 2.2f * e; if (over > 0) z += .6f * loud * over * dice.Any();
      room.Write(z); z += loud * (.3f * room.Read(197) - .22f * room.Read(431) + .16f * room.Read(1129));
      z = lo2.High(z) * (.8f + .6f * loud); z = z / sqrtf(1 + (.3f + 1.5f * loud) * z * z); l[n] = r[n] = 1.25f * z * (1 - .45f * loud);
    }
    sp.Work();
  }
};

// The mobile beside the speakers: one burst of .577 ms in each frame of 4.615 ms, 217 in a second. First it asks for a channel (single bursts), then
// it talks with the mast (four bursts, every 51 frames, and four more every 102), then it rings: bursts all the time but for each 26th frame.
struct Ringing {
  float t, pulse, seconds; bool on; Svf body;
  void Init() { memset(this, 0, sizeof(*this)); body.Set(1650, 2.2f); }
  void Start(float ring) { on = true; t = 0; seconds = ring; }
  float Get() {
    if (!on) { pulse = 0; return body.Band(0); }
    t += 1 / (.0046154f * kFs); const int f = int(t); const float u = t - f; bool b;
    if (f < 130) b = f == 0 || f == 47 || f == 51; else if (f < 589) { const int g = f - 130, m = g % 51, k = g / 51; b = m < 4 || (k % 2 && m >= 32 && m < 36) || (k > 3 && m >= 12 && m < 16); }
    else { const int g = f - 619; if (g > seconds * 216.7f) on = false; b = g >= 0 && g % 26 != 25; }
    pulse = b && u < .125f ? 1 : 0; const float raw = pulse - .125f * (b ? 1 : 0); return 1.1f * raw + 2.2f * body.Band(raw);      // rectified in the amplifier: a square knock, and the small box answers
  }
};
struct Speakers {
  Ringing gsm; Dice dice; float d, calls, buzz, longer, lift, crack, mix[4], next, hum; int plug, left; bool was; Svf lo[2], hi[2], wood[2][4], low[2]; Pole env[2], air[2];
  void Init() { memset(this, 0, sizeof(*this)); dice.s = 21; gsm.Init(); mix[0] = mix[3] = 1; next = 4.2f; left = int(2.5f * kFs); static const float hz[4] = { 240, 510, 1130, 2700 }; for (int c = 0; c < 2; ++c) { low[c].Set(170, .7f); for (int i = 0; i < 4; ++i) wood[c][i].Set(hz[i] * (c ? 1.04f : 1), 3 + i); } Set(0, 0, 0, 1, false); }
  void Set(float d_, float calls_, float loud, float longer_, bool seed) {
    d = d_; calls = calls_; longer = longer_; buzz = Geo(.035f, .3f, loud) * std::min(1.0f, 10 * loud); for (int c = 0; c < 2; ++c) { lo[c].Set(Geo(90, 230, d), .9f); hi[c].Set(Geo(13000, 6000, d), .8f); }
    if (seed && !was) { gsm.Start(Ring()); next = std::max(next, 12.0f); } was = seed;
  }
  float Ring() const { return Mix(2.2f, 5.5f, calls) * longer; }
  void Process(float* l, float* r, int size) {
    static const float to[4][4] = { { 1, 0, 0, 1 }, { 1, 0, 0, .02f }, { .03f, 0, 0, 1 }, { .9f, -.9f, -.9f, .9f } };
    for (int n = 0; n < size; ++n) {
      const float a = l[n], b = r[n]; if (calls > .01f && lift >= 1) next -= 1 / kFs; if (next <= 0) { gsm.Start(Ring()); next = Mix(28, 11.5f, calls) * (.8f + .4f * dice.One()); }
      // The plug sits loose: one side gone, or the ground, and then only the difference is left. Each change scratches.
      if (--left <= 0) { const float w = dice.One(); if (plug) { plug = 0; left = int((1.2f + 3 * dice.One()) * kFs * Mix(4, 1, d)); } else { plug = d < .3f ? 0 : w < .3f ? 1 : w < .55f ? 2 : 3; left = int((.12f + .9f * dice.One()) * d * longer * kFs) + 800; } if (d >= .3f) crack = 1; }
      for (int i = 0; i < 4; ++i) mix[i] += .004f * (to[plug][i] - mix[i]);
      crack *= .99985f; if (crack > .03f && dice.One() < .02f * crack) hum = dice.Any() * crack; hum *= .97f; const float shut = crack > .2f && dice.s % 97 < 30 * crack ? .5f : 1;
      const float g = gsm.Get(), noise = buzz * g, duck = 1 - .75f * std::min(1.0f, 3.4f * buzz) * gsm.pulse;
      float* const out[2] = { l + n, r + n };
      for (int c = 0; c < 2; ++c) {
        float x = (mix[2 * c] * a + mix[2 * c + 1] * b) * shut * duck + .35f * d * hum * lift + noise * (c ? .8f : 1);
        // A cheap amplifier, and a cone that has come loose at its edge: it buzzes when the bass moves it far.
        const float p = (1 + 7 * d * d) * x; x = Clip(p + .15f * d * p * p, -1, 1) / (1 + 2.2f * d * d);
        const float move = low[c].Low(x), e = env[c].Low(fabsf(move), .0015f), far = std::max(0.0f, move - 1.1f * e - .01f); x += d * (1.6f * far * air[c].Low(dice.Any(), .35f) - 1.5f * far);
        float y = x; for (int i = 0; i < 4; ++i) y += (.25f + d) * wood[c][i].Band(x); *out[c] = lo[c].High(hi[c].Low(y)) * (1 - .35f * d);
      }
    }
  }
};

// Short wave, one sideband: when the dial is a little off, every tone moves by the same number of Hz, and chords fall apart. Fading, whistles, and
// the neighbour whose sound comes through upside down.
struct ShortWave {
  Dice dice; float d, off, junk, slower, lift, p1, p2, p3, was, agc, tick, h1[2][4], h2[2][4], g1[2][4], g2[2][4]; Wander w[6]; Low4 band, band2; Svf lo; Line<4096> sky; Line<65536> far; Pole env; Pink pink;
  void Init() { memset(this, 0, sizeof(*this)); dice.s = 3; for (Wander& x : w) x.t = dice.One(), x.to = dice.Any(); agc = 1; Set(0, 0, 0, 1); }
  void Set(float d_, float off_, float junk_, float longer) { d = d_; off = off_; junk = junk_; slower = 1 / longer; band.Set(Geo(5200, 2900, d)); band2.Set(Geo(5000, 2700, d)); lo.Set(Geo(110, 320, d), .8f); }
  // Two chains of all-pass filters that stay a quarter of a wave apart.
  float Quarter(int c, float x) { static const float k[2][4] = { { .47940087f, .87621849f, .97659759f, .99749926f }, { .16175850f, .73302893f, .94534970f, .99059916f } }; for (int i = 0; i < 4; ++i) { const float y = k[c][i] * (x + g2[c][i]) - h2[c][i]; h2[c][i] = h1[c][i]; h1[c][i] = x; g2[c][i] = g1[c][i]; g1[c][i] = y; x = y; } return x; }
  void Process(float* l, float* r, int size) {
    for (int n = 0; n < size; ++n) {
      const float x = band.Get(.5f * (l[n] + r[n])); env.Low(fabsf(x), .0006f);
      const float i = Quarter(0, x), q = Quarter(1, x), i1 = was; was = i;
      p1 += (off * off * (38 + 70 * w[0].Get(&dice, .13f)) + 3 * off * w[1].Get(&dice, .9f)) / kFs; p1 -= floorf(p1); float y = i1 * cosf(2 * kPi * p1) - q * sinf(2 * kPi * p1);
      sky.Write(y); const float deep = d * (.5f + .5f * w[2].Get(&dice, .37f * slower)); y -= .95f * deep * sky.Read(60 + 55 * (1 + w[3].Get(&dice, .23f * slower)));
      far.Write(x); p2 += (3100 + 40 * w[1].to) / kFs; p2 -= floorf(p2); const float other = std::max(0.0f, w[4].Get(&dice, .31f)) * junk; y += 1.1f * other * far.Read(50000) * sinf(2 * kPi * p2);      // the neighbour: bass is up, treble is down
      p3 += 500 * exp2f(1.9f * w[5].Get(&dice, .16f)) / kFs; p3 -= floorf(p3); y *= 1 - .8f * deep * deep;
      if (dice.One() < 9 * junk * junk / kFs) tick = expf(.7f * dice.Bell()); tick *= .996f;
      const float want = .16f / (env.z * (1 - .6f * deep) + .02f + .03f * (1 - d)); agc += (want < agc ? .0008f : .00003f) * (std::min(want, 5.0f) - agc); const float much = Mix(1, std::min(agc * .9f, 4.0f), d);
      y += lift * (junk * .006f * sinf(2 * kPi * p3) + Db28(junk) * pink.Get(dice.Any()) * (1 + 2 * deep) + .035f * junk * tick * dice.Any()); y *= much; y = y / sqrtf(1 + (.3f + 2 * d) * y * y);
      l[n] = r[n] = 1.15f * lo.High(band2.Get(y));
    }
  }
  float noise, noise_for; float Db28(float j) { if (j != noise_for || noise == 0) { noise_for = j; noise = Db(-62 + 26 * j) * std::min(1.0f, 20 * j); } return noise; }
};

struct Wreck {
  enum { FILE, PHONE, SPEAKERS, WAVE };
  // much: how far it is ruined. own, second: one part of the damage each, 0..1, and in the middle they follow much.
  struct Knobs { int kind; float much, own, second, box, longer, push; bool seed; } k;
  BadFile file; Phone phone; Speakers speakers; ShortWave wave; Mdct mdct; Box box; Dice dice; float loud, quiet, lift, gain;
  void Init() { memset(this, 0, sizeof(*this)); mdct.Init(); file.Init(); phone.Init(); speakers.Init(); wave.Init(); dice.s = 17; lift = 1; }
  static float Part(float much, float x) { return x < .5f ? much * 2 * x : Mix(much, 1, 2 * x - 1); }
  void Set(const Knobs& n) {
    k = n; const float a = Part(k.much, k.own), b = Part(k.much, k.second);
    if (k.kind == FILE) file.Set(k.much, a, b, k.longer); else if (k.kind == PHONE) phone.Set(k.much, a, b, k.longer); else if (k.kind == SPEAKERS) speakers.Set(k.much, a, b, k.longer, k.seed); else wave.Set(k.much, a, b, k.longer);
    static const float hz[5] = { 190, 340, 620, 1150, 2300 }, db[5] = { 4, 7, 5, 6, 4 }; box.Set(k.box, hz, db, 150, 5200, .3f);
    static const float even[4][2] = { { 0, 1 }, { 3.5f, 1 }, { -.5f, -.5f }, { 4, 6 } }; gain = Db(Mix(even[k.kind][0], even[k.kind][1], k.much)) * powf(k.push, -.65f);
  }
  void Process(float* l, float* r, int size) {
    for (int n = 0; n < size; ++n) { l[n] *= k.push; r[n] *= k.push; const float in = std::max(fabsf(l[n]), fabsf(r[n])); loud += (in > loud ? .01f : .0003f) * (in - loud); }
    if (loud > .0006f) quiet = 0; else quiet += size / kFs;
    lift = Clip(lift + (quiet > 2 ? -size / (1.0f * kFs) : size / (.03f * kFs)), 0, 1); speakers.lift = wave.lift = lift;      // nobody plays: it is quiet, too
    if (k.kind == FILE) file.Process(mdct, l, r, size); else if (k.kind == PHONE) phone.Process(l, r, size); else if (k.kind == SPEAKERS) speakers.Process(l, r, size); else wave.Process(l, r, size);
    for (int n = 0; n < size; ++n) { l[n] = Safe(gain * box.Process(0, l[n], &dice)); r[n] = Safe(gain * box.Process(1, r[n], &dice)); }
  }
};
// In a file of their own, core/wreck.cc, so that the older effects are compiled as before and stay the same to the last bit.
void Init(Wreck* w);
void Init(Rough* w);
void Set(Wreck* w, const Wreck::Knobs& k);
void Set(Rough* w, const Rough::Knobs& k);
void Process(Wreck* w, float* l, float* r, int size);
void Process(Rough* w, float* l, float* r, int size);
}
}
