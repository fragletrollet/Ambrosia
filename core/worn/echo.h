// ECHO, three kinds. SHIFT: every echo is moved by so many Hz, and the next one again: the two sides up and down, both the same way, or both
// at once. TUNED: short delays that ring at the notes that are played, and on to echoes that are whole periods long. CROWD: one sound heard
// by twelve moving heads, which goes from a chorus to echoes all around. Own code. SHIFT and CROWD are the same loop with other heads.
#pragma once
#include "bent.h"
#include "parts.h"
namespace xxl {
namespace worn {
// Two signals a quarter of a turn apart, 20 Hz to 23980 Hz: the other side band is 57 dB down or more. Halfband allpasses from an elliptic filter.
struct Quadrature {
  enum { kHalf = 6 }; float x[2][kHalf + 1][2], last;      // x[][i]: what goes into section i, one and two samples ago; the last one is the output
  float Chain(int c, float in, const float* k) { for (int i = 0; i < kHalf; ++i) { const float y = k[i] * (in + x[c][i + 1][1]) - x[c][i][1]; x[c][i][1] = x[c][i][0]; x[c][i][0] = in; in = y; } x[c][kHalf][1] = x[c][kHalf][0]; x[c][kHalf][0] = in; return in; }
  void Get(float in, float* a, float* b) {
    static const float even[kHalf] = { 0.096342549f, 0.555894909f, 0.850832988f, 0.956302632f, 0.987828361f, 0.997073474f }, odd[kHalf] = { 0.320616551f, 0.735350723f, 0.918545243f, 0.976812530f, 0.993764707f, 0.999142508f };
    *a = Chain(0, in, even); *b = Chain(1, last, odd); last = in;
  }
};
inline void Turn(uint32_t phase, float* c, float* s) {      // cosine and sine, errors below 1e-5
  const uint32_t q = (phase + 0x20000000u) >> 30; const float t = float(int32_t(phase - (q << 30))) * (kPi / 2147483648.0f), u = t * t;
  const float si = t * (1 + u * (-1 / 6.0f + u * (1 / 120.0f - u * (1 / 5040.0f)))), co = 1 + u * (-.5f + u * (1 / 24.0f + u * (-1 / 720.0f + u * (1 / 40320.0f))));
  *c = q == 0 ? co : q == 1 ? -si : q == 2 ? -co : si; *s = q == 0 ? si : q == 1 ? co : q == 2 ? -si : -co;
}
// x / sqrt(1 + x * x), averaged between two samples, which keeps the new harmonics from folding back. Half a sample late.
struct Warm { float x, r; float Get(float in) { const float q = sqrtf(1 + in * in), y = (in + x) / (q + r); x = in; r = q; return y; } void Init(float at) { x = at; r = sqrtf(1 + at * at); } };

// Echoes that melt: four allpasses after each other, each a little in motion. They keep the loudness, so they can stay in the loop.
struct Melt {
  enum { kLine = 4096 }; float x[4][kLine], at[4], gone; uint32_t w;
  float Get(float in, float amount, float scale, const float* length, float turn) {      // turn: from one sample to the next
    const float g = .64f * amount, to = std::min(1.0f, 12 * amount); gone += .0005f * (to - gone); float y = in;
    for (int i = 0; i < 4; ++i) {
      at[i] += turn * (1 + .31f * i); if (at[i] >= 1) at[i] -= 1; const float t = 4 * fabsf(at[i] - .5f) - 1, d = 3 + (length[i] * (1 + .012f * t * (1.5f - .5f * t * t))) * scale;
      const int n = int(d); const float f = d - n; const uint32_t q = w - n, m = kLine - 1; const float a = x[i][(q + 1) & m], b = x[i][q & m], c = x[i][(q - 1) & m], e = x[i][(q - 2) & m];
      const float late = b + .5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - e + f * (3 * (b - c) + e - a))), v = y - g * late; x[i][w & m] = v; y = late + g * v;
    }
    ++w; return in + gone * (y - in);
  }
};
inline const float* MeltLengths(int c) { static const float at[2][4] = { { 331, 743, 1409, 2371 }, { 353, 811, 1327, 2503 } }; return at[c]; }

struct Echo {
  enum { SHIFT, TUNED, CROWD, kTape = 1 << 17, kPipes = 6, kPipe = 2 * kTape / kPipes, kHeads = 12 };      // 2.7 s in stereo, or six times 0.9 s
  static constexpr float kBias = .3f, kDc = .9996f;
  struct Knobs { int kind; float drive, seconds, hz, sides, feedback, low, high, room, peak, peak_db, ring, semis; float cents, heads, slope, melt, growl; bool hollow, hold, run; } k;
  float tape[2][kTape]; uint32_t w; Wash* wash; Dice dice;
  float lag, pull, low, high, hz[2], held, back, drive, room, ring_mix, loud; uint32_t phase[2]; Quadrature quad[2]; Warm warm[2]; Svf lo[2], hi[2];
  bool fresh;
  struct Pipe {
    float note, f0, age, since, in, in_to, gain, now, out, out_to, next, fade, dx, dy, dull, b0, b1, b2, a1, a2, e1, e2; int at, lag, old, filled, m; float keen, lift, part, old_part, sway, calm, env, mod; Warm warm;
  } pipe[kPipes]; Warm lopsided;
  struct Head { float at, at2, d, step, gain, now; } head[kHeads]; float shade[2], played, span, melt, scale, far_at[2]; Melt soft[2];

  void Init(Wash* shared) {
    memset(this, 0, sizeof(*this)); wash = shared; memset(wash, 0, sizeof(*wash)); dice.s = 4711; fresh = true; lag = -1; for (Warm& x : warm) x.Init(0);
    static const float open[3] = { 45, 52, 57 };
    for (int i = 0; i < kPipes; ++i) { pipe[i].note = pipe[i].next = i < 3 ? open[i] : 0; pipe[i].age = 1e6f; pipe[i].in_to = i < 3; pipe[i].warm.Init(0); }
    lopsided.Init(kBias);
    for (int i = 0; i < kHeads; ++i) head[i].at = (i / 2) * .309f - floorf((i / 2) * .309f), head[i].at2 = i / float(kHeads), head[i].d = -1;
  }
  // A note that is sent to the effect. It takes the pipe that has its pitch already, or else the one that has waited longest.
  void Heard(float note) {
    int best = 0; for (int i = 0; i < kPipes; ++i) if (pipe[i].age > pipe[best].age) best = i;
    for (int i = 0; i < kPipes; ++i) { Pipe& p = pipe[i]; if (p.next > 0 && fabsf(p.next - note) < .05f) best = i; if (p.age > 9600) p.in_to = 0; }      // older than a fifth of a second: another chord
    pipe[best].next = note; pipe[best].age = 0; pipe[best].in_to = 1;
  }
  static float Hz(float note) { return 440 * exp2f((note - 69) / 12); }
  void Tune(Pipe& p) {
    p.f0 = Clip(Hz(p.note + k.semis), 16, 5000);
    const float period = kFs / p.f0 * (k.hollow ? .5f : 1); int m = std::max(1, std::min(int(k.seconds * kFs / period + .5f), int((kPipe - 64) / period)));
    // While TIME is being turned it goes on in leaps of some size, ten a second at most. Every splice is a little rough.
    if (p.m && m != p.m && p.since < (abs(m - p.m) > .1f * p.m ? 4800 : 12000) && p.m * period < kPipe - 64) m = p.m;
    if (m != p.m) p.since = 0; if (k.hollow) m |= 1; const float length = m * period / kFs;
    p.gain = k.run || k.ring < 0 ? 1 + std::min(.25f, .03f + .4f * length) * (k.run ? 1 : -k.ring) : powf(10, -3 * length / k.ring);
    // The peak is so many dB in half a second, whatever the length, and its top is where the ring is as long as the knob says.
    const float db = k.peak_db * std::min(1.0f, length / .15f), A = powf(10, db / 40), o = 2 * kPi * std::min(p.f0 * k.peak, 15000.0f) / kFs, al = sinf(o) / 2.4f, c = -2 * cosf(o), n = 1 / (1 + al / A), top = db > 0 ? powf(A, -2 * (1 - k.growl * k.growl * (k.ring < 0 ? 1 : Clip(k.ring / 15, 0, 1)))) : 1;      // INTENSITY lets the peak go further round than it came in: it begins to sing by itself
    p.b0 = (1 + al * A) * n * top; p.b1 = c * n * top; p.b2 = (1 - al * A) * n * top; p.a1 = c * n; p.a2 = (1 - al / A) * n;
    p.keen = .25f + .3f * k.growl;                                                                          // gives back the treble that the soft limit takes
    // All the filters in the loop are late by something at this pitch: that comes off the delay.
    const float e = 2 * kPi * p.f0 / kFs, c1 = cosf(e), s1 = sinf(e), c2 = cosf(2 * e), s2 = sinf(2 * e);
    float late = .5f * e - atan2f(p.keen * s1, 1 + p.keen * c1);                                                  // the soft limit, and the dull
    late -= atan2f(-p.b1 * s1 - p.b2 * s2, p.b0 + p.b1 * c1 + p.b2 * c2) - atan2f(-p.a1 * s1 - p.a2 * s2, 1 + p.a1 * c1 + p.a2 * c2);
    late -= atan2f(s1, 1 - c1) - atan2f(kDc * s1, 1 - kDc * c1);                                        // no DC
    const float top_at = (1 + p.keen) / sqrtf(1 + p.keen * p.keen + 2 * p.keen * c1) * cosf(.5f * e); if (p.gain < 1) p.gain = std::min(p.gain / top_at, .9998f);
    if (k.hold) late = 0;                                                                                   // FREEZE goes past the filters
    const float d = std::max(2.0f, m * period - late / e); const int i = int(d); const float f = d - i;
    if (i != p.lag || m != p.m) { if (p.lag && p.fade <= 0) { p.old = p.lag; p.old_part = p.part; p.fade = 1; } p.lag = i; p.m = m; }
    p.lift = std::min(1.25f, powf(10, 4 * k.growl * length)) - 1; p.part = f; p.sway = .09f * k.growl * period; p.calm = std::min(.5f, 6 * kPi * p.f0 / kFs); p.gain *= k.hollow ? -1 : 1;
  }
  void Set(const Knobs& n) {
    const Knobs o = k; k = n;
    if (k.kind == TUNED && !fresh) { k.growl = Mix(o.growl, n.growl, .3f); k.peak_db = Mix(o.peak_db, n.peak_db, .3f); k.peak = o.peak * powf(n.peak / o.peak, .3f); }      // no steps one could hear
    if (k.kind == TUNED) for (Pipe& p : pipe) if (p.note > 0) Tune(p);
    if (k.kind == CROWD) {
      // One line from a shaped row of heads to as many as there are: the last ones come in one by one.
      float sum = 0; for (int i = 0; i < kHeads; ++i) { Head& h = head[i]; h.gain = Clip(k.heads - i, 0, 1) * powf(10, k.slope * (Place(i) - .5f)); sum += h.gain * h.gain; }
      sum = 1 / sqrtf(sum); for (Head& h : head) h.gain *= sum;
    }
  }
  // Where the heads are between the first and the last, in the order they come in. Short: as uneven as can be. Long: on sixteenths of the whole.
  static float Place(int i) { static const float at[kHeads] = { 16, 6, 11, 3, 13, 9, 1, 14, 5, 10, 7, 2 }; return at[i] / 16; }
  static float Uneven(int i) { static const float at[kHeads] = { 1, .342f, .713f, .139f, .861f, .551f, .027f, .923f, .268f, .634f, .447f, .081f }; return at[i]; }
  static float Side(int i) { static const float at[kHeads] = { .35f, -.9f, .9f, -.5f, -.75f, .55f, -.15f, 1, .75f, -1, .2f, -.35f }; return at[i]; }

  float Read(int c, float d) const {
    const int i = int(d); const float f = d - i; const uint32_t n = w - 1 - i, m = kTape - 1; const float a = tape[c][(n + 1) & m], b = tape[c][n & m], e = tape[c][(n - 1) & m], g = tape[c][(n - 2) & m];
    return b + .5f * f * (e - a + f * (2 * a - 5 * b + 4 * e - g + f * (3 * (b - e) + g - a)));
  }
  void Process(float* l, float* r, int size) {
    if (k.kind == TUNED) Pipes(l, r, size); else Loop(l, r, size);
    if (room <= 0 && k.room <= 0) return;
    const float seconds = 1.2f + 4 * k.room, keep = powf(10, -3 * 4500 / (seconds * kFs)), share = .75f * k.room, step = (share - room) / size;
    for (int n = 0; n < size; ++n) { room += step; float a, b; wash->Process(room * l[n], room * r[n], keep, .38f, .012f, &a, &b); l[n] += a; r[n] += b; }
  }
  void Loop(float* l, float* r, int size) {
    const bool crowd = k.kind == CROWD; const float one = 1.0f / size;
    if (fresh) { fresh = false; drive = k.drive; back = k.feedback; lag = std::max(2.0f, roundf(k.seconds * kFs)); span = k.seconds; melt = k.melt; scale = Scale(); hz[0] = k.hz; hz[1] = k.hz * Right(); ring_mix = Ring(); low = high = 0; }
    // TIME glides like a tape that is pulled: never more than half an octave up or an octave down. At rest it is a whole number of samples.
    const float scale_step = Clip(.0015f * (Scale() - scale), -.0008f, .0008f) / size; melt += .02f * (k.melt - melt);
    const float to = Clip(roundf(k.seconds * kFs - (melt > 0 ? 2400 * scale * std::min(1.0f, 4 * melt) : 0)) + (crowd ? 192 : 0), 24, kTape - 9000), gap = to - lag; const bool there = fabsf(gap) < .05f && fabsf(pull) < .002f;
    pull = there ? 0 : pull + .05f * (Clip(gap * .00035f, -.42f, .5f) - pull);      // it takes a moment to get going: no click
    const float move = there ? gap * one : pull;
    if (low != k.low || high != k.high) {
      low = low <= 0 || fabsf(low - k.low) < .001f * k.low ? k.low : low + .03f * (k.low - low); high = high <= 0 || fabsf(high - k.high) < .001f * k.high ? k.high : high + .03f * (k.high - high);
      for (int c = 0; c < 2; ++c) { lo[c].Set(low, .7f); hi[c].Set(high, .7f); }
    }
    const float h = k.hz; const float h_step[2] = { .02f * (h - hz[0]), .02f * (h * Right() - hz[1]) }; for (int c = 0; c < 2; ++c) { hz[c] += h_step[c]; if (fabsf(hz[c] - (c ? h * Right() : h)) < .0005f) hz[c] = c ? h * Right() : h; }
    const uint32_t turn[2] = { uint32_t(int32_t(hz[0] * (4294967296.0f / kFs))), uint32_t(int32_t(hz[1] * (4294967296.0f / kFs))) };
    const float fb = k.run ? std::max(1.13f, k.feedback) : k.feedback, back_step = Clip(fb - back, -.01f, .01f) * one, d_step = (k.drive - drive) * .1f * one, r_step = (Ring() - ring_mix) * .05f * one;
    const float louder = powf(std::max(1.0f, k.drive), .5f); if (loud == 0) loud = louder; const float loud_step = (louder - loud) * .1f * one;
    const float held_step = (k.hold ? 1 : -1) / 480.0f, hiss = k.run || back > .99f ? 3e-6f : 0;
    if (crowd) Walk(size);
    const float slow = .17f / kFs;
    for (int n = 0; n < size; ++n) {
      float* const io[2] = { l + n, r + n }; lag += move; scale += scale_step; drive += d_step; back += back_step; ring_mix += r_step; loud += loud_step; held = Clip(held + held_step, 0, 1);
      float y[2], z[2], raw[2]; for (int c = 0; c < 2; ++c) raw[c] = y[c] = Read(c, lag);
      for (int c = 0; c < 2; ++c) { float a, b, co, si; quad[c].Get(y[c], &a, &b); phase[c] += turn[c]; Turn(phase[c], &co, &si); z[c] = a * co - b * si; }
      if (ring_mix > 0) { const float m = .7071f * (z[0] + z[1]); for (float& x : z) x += ring_mix * (m - x); }
      float out[2] = { z[0], z[1] }; if (crowd) Listen(out, n);
      for (int c = 0; c < 2; ++c) {
        const float again = hi[c].Low(lo[c].High(z[crowd ? 1 - c : c]));      // CROWD: what comes round again changes sides
        float x = (*io[c] + hiss * dice.Any()) * std::min(1.0f, 1 - held) + back * again;
        if (melt > .001f || soft[c].gone > .001f) x = soft[c].Get(x, melt, scale, MeltLengths(c), slow * (c ? 1.13f : 1));
        x = warm[c].Get(drive * x) / drive; x += held * (raw[c] - x); tape[c][w & (kTape - 1)] = x; *io[c] = loud * out[c];
      }
      ++w;
    }
    if (there) lag = to;
  }
  float Scale() const { return .08f + .92f * Clip(k.seconds / .35f, 0, 1); }      // a short echo melts in a small way
  float Right() const { return k.sides > 0 ? 2 * k.sides - 1 : -1; }
  float Ring() const { return std::max(0.0f, -k.sides); }
  // Two and two heads glide against each other, at an even speed: so one is always as much too high as the other is too low, and nothing
  // wobbles. On top a small quick vibrato, which is somewhere else in every head.
  void Walk(int size) {
    span += .004f * (k.seconds - span); const float s = span, even = Clip((s - .12f) / .4f, 0, 1), wide = even * even * (3 - 2 * even), ratio = exp2f(k.cents / 1200) - 1, hurry = 1 + 3 * Clip(k.cents / 700, 0, 1);
    for (int i = 0; i < kHeads; ++i) {
      Head& h = head[i]; const float rate = hurry * (.11f + .027f * (i / 2)); h.at += rate * size / kFs; h.at -= floorf(h.at); h.at2 += (2.9f + .23f * Uneven(i)) * size / kFs; h.at2 -= floorf(h.at2);
      float t = 4 * fabsf(h.at - .5f) - 1; if (i & 1) t = -t; t *= 1.15f - .15f * t * t;
      const float way = ratio * kFs / (4 * rate), to = 90 + s * kFs * Mix(Uneven(i), Place(i), wide) + way * (1.02f + t) + std::min(.35f * ratio, .003f) * kFs / 20 * sinf(2 * kPi * h.at2);
      if (h.d < 0) h.d = to, h.now = h.gain; h.step += .1f * (Clip(.05f * (to - h.d) / size, -.6f, .6f) - h.step);
    }
  }
  // Each head hears from its own direction: the far ear gets it later, softer and duller. Below some 30 ms that melts into one wide sound.
  void Listen(float* out, int n) {
    float near[2] = { 0, 0 }, far[2] = { 0, 0 };
    for (int i = 0; i < kHeads; ++i) {
      Head& h = head[i]; h.d += h.step; h.now += .002f * (h.gain - h.now); if (h.now < 1e-5f) continue;
      const float at = Side(i), side = fabsf(at), d = Clip(h.d, 4, kTape - 64); const int c = at > 0, from = i % 3 == 2 ? 1 - c : c;
      near[c] += h.now * (.75f + .25f * side) * Read(from, d); far[1 - c] += h.now * (.75f - .33f * side) * Read(from, d + 32 * side);
    }
    for (int c = 0; c < 2; ++c) { shade[c] += .4f * (far[c] - shade[c]); out[c] = 1.3f * (near[c] + shade[c]); }
  }
  void Pipes(float* l, float* r, int size) {
    if (fresh) { fresh = false; drive = k.drive; }
    const float d_step = (k.drive - drive) * .005f / size, held_step = (k.hold ? 1 : -1) / 480.0f, hiss = k.run || k.ring < 0 ? 3e-6f : 0, was = held, drive_was = drive;
    // What goes in is a little lopsided, for even harmonics too. Inside the loop it must not be: a strong wave would find a place to stay for ever.
    const float rest = kBias / sqrtf(1 + kBias * kBias), slope = powf(1 + kBias * kBias, -1.5f); float IN[12]; for (int n = 0; n < size; ++n) IN[n] = (lopsided.Get(drive * .5f * (l[n] + r[n]) + kBias) - rest) / (drive * slope);
    float L[12] = { 0 }, R[12] = { 0 }; static const float place[kPipes] = { .5f, .3f, .7f, .18f, .82f, .42f };
    // INTENSITY: as long as something is played the strings swell up to the limit by themselves, and then they are let go.
    float top = 0; for (int n = 0; n < size; ++n) top = std::max(top, fabsf(l[n] + r[n])); played = top > played ? played + .3f * (top - played) : played * .9992f; const float sing = k.hold ? 0 : played * played / (played * played + 4e-5f);
    for (int i = 0; i < kPipes; ++i) {
      Pipe& p = pipe[i]; const float lift = 1 + p.lift * sing * p.in_to; p.age += size; p.since += size; held = was; drive = drive_was; float* const line = tape[0] + i * kPipe; const float bite = .9f * k.growl;      // the two tapes lie one after the other
      if (p.next != p.note) { p.out_to = 0; if (p.out <= 0) { p.note = p.next; p.filled = 0; p.lag = p.m = 0; p.fade = 0; p.env = p.mod = p.e1 = p.e2 = p.dull = p.dx = p.dy = 0; p.warm.Init(0); Tune(p); } } else p.out_to = p.note > 0;
      if (p.note <= 0) continue;
      if (p.now == 0) p.now = p.gain; const float gain_step = .05f * (p.gain - p.now) / size, gain = fabsf(p.gain), soft = std::max(.12f, powf(std::max(0.0f, 1 - std::min(gain, 1.0f)), .28f)), in_step = (p.in_to * soft - p.in) * .03f / size, pl = cosf(.5f * kPi * place[i]), pr = sinf(.5f * kPi * place[i]);
      for (int n = 0; n < size; ++n) {
        drive += d_step; held = Clip(held + held_step, 0, 1); p.in += in_step; p.out = Clip(p.out + (p.out_to > p.out ? 1 : -1) / 144.0f, 0, 1);
        const auto At = [&](int d) { int q = p.at - d; if (q < 0) q += kPipe; return d <= p.filled ? line[q] : 0.0f; };
        const auto Read = [&](int whole, float part) {
          const float d = std::max(2.0f, whole + part + p.sway * p.mod); const int i = int(d); const float f = d - i, a = At(i - 1), b = At(i), c = At(i + 1), e = At(i + 2);
          return b + .5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - e + f * (3 * (b - c) + e - a)));
        };
        float y = Read(p.lag, p.part); if (p.fade > 0) { y += p.fade * (Read(p.old, p.old_part) - y); p.fade -= 1 / 180.0f; }
        float x = p.b0 * y + p.e1; p.e1 = p.b1 * y - p.a1 * x + p.e2; p.e2 = p.b2 * y - p.a2 * x;
        p.dull = (1 + p.keen) * x - p.keen * p.dull; x = p.dull; const float q = x - p.dx + kDc * p.dy; p.dx = x; p.dy = q;
        // Loud, it bites: the limit leans to one side, and the string is pulled shorter and longer by its own swing. Quiet, it is a clean string.
        const float loudness = std::min(1.5f, fabsf(y) * drive); p.env += (loudness > p.env ? .01f : .0008f) * (loudness - p.env); p.mod += p.calm * (y * drive / (1 + loudness) - p.mod);
        const float lean = bite * p.env;
        p.now += gain_step; x = (p.warm.Get(drive * (p.now * lift * q + (1 - held) * p.in * (IN[n] * (1 + .5f * bite * dice.Any()) + hiss * dice.Any())) + lean) - lean / sqrtf(1 + lean * lean)) / drive; x += held * (y - x);
        line[p.at] = x; if (++p.at >= kPipe) p.at = 0; if (p.filled < kPipe - 1) ++p.filled;
        const float o = p.out * y; L[n] += pl * o; R[n] += pr * o;
      }
    }
    drive = drive_was + size * d_step; held = Clip(was + size * held_step, 0, 1);      // also when the last pipe has no note yet
    const float louder = powf(std::max(1.0f, drive), .85f), loud_step = loud > 0 ? (louder - loud) / size : 0; if (loud <= 0) loud = louder;
    for (int n = 0; n < size; ++n) { loud += loud_step; float a = loud * L[n], b = loud * R[n]; l[n] = a / sqrtf(1 + a * a); r[n] = b / sqrtf(1 + b * b); }
  }
};
// Compiled in core/echo.cc.
void InitEcho(Echo* e, Wash* shared);
void SetEcho(Echo* e, const float* p, int kind, float bpm, bool seed, bool freeze);
void ProcessEcho(Echo* e, float* l, float* r, int size);
void HeardEcho(Echo* e, float note);
}
}
