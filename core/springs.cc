#include "core/springs.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>

namespace xxl {

static const float kFs = 48000.0f, kPi = 3.14159265f;
static inline float Clip(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }

// ---- the knobs ----
namespace springs {
const char* const kTankNames[kNumTanks] = { "12 SPRINGS", "4 SPRINGS 30MS", "4 SPRINGS 35MS", "8 SPRINGS" };
float Haze(const float* p) { const float d = Clip(p[FX_DENSITY], 0, 1); return d < .85f ? .6f * d / .85f : .6f + .4f * (d - .85f) / .15f; }
float Length(const float* p) { const float r = Clip(p[FX_REVERB], 0, 1); return r < .4f ? exp2f(5 * (r - .4f)) : exp2f(3.3f * (r - .4f)); }
float StringSeconds(const float* p) { return 5 * exp2f((Clip(p[FX_SIZE], 0, 1) - .7f) * 5); }
float Buzz(const float* p) { const float s = Clip(p[FX_SHAPE], 0, 1); return s < .5f ? .7f * s : .35f + 1.3f * (s - .5f); }
float Shimmer(const float* p) { const float f = Clip(p[FX_FEEDBACK], 0, 1); return f < .2f ? 1.5f * f : .3f + .45f * (f - .2f); }
int Interval(const float* p) { const float s = roundf(Clip(p[FX_PITCH], -24, 24)); return 12 + int(s > 0 ? roundf(.5f * s) : s); }
float PreDelay(const float* p) { const float t = Clip((p[FX_TIME] - .05f) / .95f, 0, 1); return .5f * t * t; }
float Dust(const float* p) { return Clip(p[FX_TIME_RND], 0, 1); }
float Tone(const float* p) { return 9 * Clip(p[FX_SIZE_RND], -1, 1); }
float Drive(const float* p) { return exp2f(3 * Clip(p[FX_SHAPE_RND], -1, 1)); }
float DetuneCents(const float* p) { const float d = Clip(p[FX_PITCH_RND], -1, 1); return 12 * exp2f(3 * d); }
}  // namespace springs

namespace {

struct Dice { uint32_t s; float operator()() { s = s * 1664525u + 1013904223u; return float(int32_t(s)) * (1.0f / 2147483648.0f); } };

// ---- filters ----
struct Section { float b0, b1, b2, a1, a2; };
struct Biquad {
  Section c; float z1, z2;
  void Set(const Section& s) { c = s; z1 = z2 = 0; }
  float Process(float x) { const float y = c.b0 * x + z1; z1 = c.b1 * x - c.a1 * y + z2; z2 = c.b2 * x - c.a2 * y; return y; }
};
Section Low1(float f) { const float k = tanf(kPi * f / kFs), n = 1 / (1 + k); return { k * n, k * n, 0, (k - 1) * n, 0 }; }
Section High1(float f) { const float k = tanf(kPi * f / kFs), n = 1 / (1 + k); return { n, -n, 0, (k - 1) * n, 0 }; }
Section High2(float f) { const float k = tanf(kPi * f / kFs), n = 1 / (1 + 1.41421356f * k + k * k); return { n, -2 * n, n, 2 * (k * k - 1) * n, (1 - 1.41421356f * k + k * k) * n }; }
Section Peak(float f, float db) { const float a = powf(10, db / 40), w = 2 * kPi * f / kFs, s = sinf(w) / 1.6f, c = cosf(w), n = 1 / (1 + s / a); return { (1 + s * a) * n, -2 * c * n, (1 - s * a) * n, -2 * c * n, (1 - s / a) * n }; }

// ---- what a tank is made of ----
struct Tank {
  float limit;                                       // Hz: above this the coil carries nothing in the usual way
  int up, down;                                      // its rate is 48 kHz * up / down = twice the limit
  int springs; float transit[2][6];                  // ms from end to end for the lowest notes, left and right
  float sections, a, sections2, a2;                  // the chirp of the first spring: allpass filters, how many and how strong
  int pieces; float uneven;                          // each spring is cut in so many pieces; what is thrown back where they join
  float end, soft, edge, shelf;                      // what is left after one length of the first spring, and the losses on top
  float cross, leak;                                 // from spring to spring, and how much of the driven end is heard
  float low, high, peak, peak_db;                    // the sound of the pick-up
  float above, ratio, sections3, sections4, a4, uneven2, end2, soft2, cross2, leak2, top; int pieces2;      // the same above the limit, where it runs mirrored
  bool grows;                                        // longer springs have longer losses too, all of them
  float even, air;                                   // what the driven end gives of the echo that comes back there; what is lost far above the limit
  float gain;                                        // as loud as what came in, on average
  Section below[3], over[5];                         // elliptic low pass at 97 % of the limit; band from the limit to 10.8 kHz
};
#define OVER_6000 { { 0.0010203634f, 0.0020407267f, 0.0010203634f, -0.70329972f, 0.53031102f }, { 1, 2, 1, -0.44271332f, 0.58397456f }, { 1, 0, -1, -0.99980782f, 0.64326342f }, { 1, -2, 1, -0.30994999f, 0.81832025f }, { 1, -2, 1, -1.2576847f, 0.86092056f } }
#define BELOW_6000 { { 0.0047986983f, 0.005553464f, 0.0047986983f, -1.4241515f, 0.5464929f }, { 1, -0.53582129f, 1, -1.3744269f, 0.73112366f }, { 1, -0.95759877f, 1, -1.3695149f, 0.91803644f } }
const Tank kTanks[springs::kNumTanks] = {
  // Each spring 3^(1/12) longer than the one before it, in turn right and left, so that the later echoes go on in the same even steps
  // (US patent 4,350,845, expired).
  { 6000, 1, 4, 6, { { 14.7942f, 17.7670f, 21.3372f, 25.6248f, 30.7739f, 36.9577f }, { 13.5f, 16.2127f, 19.4706f, 23.3827f, 28.0814f, 33.7238f } },
    38, .3f, 10, .8f, 5, .13472f, .97961f, .00606f, .06295f, .0065f, 0, 0, 4328.8f, 604, 2627, .6f,
    .08152f, .8f, 16, 4, .7f, .25f, .96534f, .02f, 0, 0, 3000, 4, true, 0, 0, .5f, BELOW_6000, OVER_6000 },
  { 6000, 1, 4, 2, { { 30.35f, 37.95f }, { 29.864f, 38.671f } },
    155.9f, 0.384f, 33.4f, 0.889f, 10, 0.06393f, 0.94357f, 0.02629f, 0.08127f, 0, -0.02424f, 0, 5083, 260, 3580, 1.642f,
    0.14553f, 0.49807f, 21.332f, 3.1479f, 0.8f, 0.15172f, 0.97824f, 0.0045812f, 0.03f, 0.15312f, 5562.5f, 6, false, -0.018166f, 0.29033f, 0.71414f, BELOW_6000, OVER_6000 },
  { 5200, 13, 60, 2, { { 34.75f, 44.3f }, { 34.194f, 45.142f } },
    118.96f, 0.272f, 60, 0.711f, 10, 0.06391f, 0.96386f, 0.02185f, 0.10601f, 0, 0.05f, 0.22237f, 7152, 521, 3580, 4.017f,
    0.12034f, 0.54393f, 16.123f, 14.358f, 0.8f, 0.3276f, 0.97554f, 0.0013155f, 0.03f, 0.34877f, 4156.5f, 6, false, 0.064152f, 0.42503f, 0.59816f,
    { { 0.0036142416f, 0.0033660867f, 0.0036142416f, -1.5020054f, 0.59539824f }, { 1, -0.81148571f, 1, -1.4865562f, 0.75952501f }, { 1, -1.1795466f, 1, -1.50726f, 0.92674361f } },
    { { 0.0020306467f, 0.0040612933f, 0.0020306467f, -0.75760612f, 0.46498031f }, { 1, 2, 1, -0.45503081f, 0.51717372f }, { 1, 0, -1, -1.0990885f, 0.60830355f }, { 1, -2, 1, -0.30786567f, 0.78536389f }, { 1, -2, 1, -1.3859398f, 0.85037073f } } },
  { 6800, 17, 60, 4, { { 19.171f, 29.216f, 67.155f, 99.862f }, { 18.865f, 29.771f, 66.081f, 101.76f } },
    19.375f, 0.22925f, 7.4865f, 0.58233f, 24, 0.35142f, 0.96332f, 0.015149f, 0.2746f, 0.027919f, -0.023727f, 0.086635f, 4517.4f, 72.722f, 1198.9f, -0.77369f,
    0.025085f, 0.60828f, 18.311f, 2.0394f, 0.72925f, 0.28434f, 0.86582f, 0.016849f, 0.03f, 0.29465f, 8382.8f, 6, false, 0.42955f, 0.15478f, 0.46857f,
    { { 0.0063483087f, 0.0084344609f, 0.0063483087f, -1.345212f, 0.50028636f }, { 1, -0.26748107f, 1, -1.2552078f, 0.70515834f }, { 1, -0.7277767f, 1, -1.2192773f, 0.91024559f } },
    { { 0.00044118484f, 0.00088236968f, 0.00044118484f, -0.64588841f, 0.59937693f }, { 1, 2, 1, -0.42615062f, 0.65131162f }, { 1, 0, -1, -0.89717686f, 0.68759734f }, { 1, -2, 1, -0.31130677f, 0.85065873f }, { 1, -2, 1, -1.1181058f, 0.87661945f } } },
};

// ---- a spring ----
// A line in both directions, cut into unequal pieces. In every piece the sound is held up the more, the closer it comes to the limit (the
// chirp); between the pieces, where a coil is never quite even, a little is thrown back (the haze between the echoes).
enum { kMemory = 48 * 1024, kMaxPieces = 24 };
struct Memory { float at[kMemory]; int used; float* Get(int n) { if (used + n > kMemory) return at; float* const p = at + used; used += n; return p; } };
struct Coil { float transit, sections, a, sections2, a2, uneven, end, soft, edge, shelf; int pieces; uint32_t seed; float rate, air; };

struct Piece {                                       // one direction
  float *d, *z; int at, size, m, n; float a, b;
  void Init(Memory* k, int delay, int m_, float a_, int n_, float b_) { size = std::max(delay, 1); m = std::max(m_, 0); n = m + std::max(n_, 0); a = a_; b = b_; at = 0; d = k->Get(size); z = k->Get(n); }
  float Read() const { return d[at]; }
  void Write(float x) {
    for (int i = 0; i < m; ++i) { const float y = a * x + z[i]; z[i] = x - a * y; x = y; }
    for (int i = m; i < n; ++i) { const float y = b * x + z[i]; z[i] = x - b * y; x = y; }
    d[at] = x; if (++at >= size) at = 0;
  }
};
struct Spring {
  Coil c; Piece to[kMaxPieces], back[kMaxPieces]; float r[kMaxPieces], t[kMaxPieces], ends[2][2], line[9], bass, high;
  float each, kept, soft, edge, shelf, air;               // the losses as REVERB has them
  void Init(Memory* memory, const Coil& coil) {
    c = coil; Dice dice = { c.seed }; for (int i = 0; i < 8; ++i) dice();
    const int k = c.pieces; float w[kMaxPieces], sum = 0;
    for (int i = 0; i < k; ++i) sum += w[i] = 1 + .75f * dice();
    // The chirp delays the lowest notes too: take that off the plain delay.
    const float plain = c.transit * .001f * c.rate - 3 - c.sections * (1 - c.a) / (1 + c.a) - c.sections2 * (1 - c.a2) / (1 + c.a2);
    float x = 0; int d0 = 0, m0 = 0, n0 = 0;
    for (int i = 0; i < k; ++i) {
      x += w[i] / sum; const int d1 = int(x * plain + .5f), m1 = int(x * c.sections + .5f), n1 = int(x * c.sections2 + .5f);
      to[i].Init(memory, d1 - d0, m1 - m0, c.a, n1 - n0, c.a2); back[i].Init(memory, d1 - d0, m1 - m0, c.a, n1 - n0, c.a2); d0 = d1; m0 = m1; n0 = n1;
      r[i] = 0; if (i) { const float q = dice(); r[i] = c.uneven * (.45f + .55f * fabsf(q)) * (q > 0 ? 1 : -1); }
      t[i] = sqrtf(1 - r[i] * r[i]);
    }
    memset(ends, 0, sizeof(ends)); memset(line, 0, sizeof(line)); bass = high = 0;
  }
  void Lose(float much) { each = powf(c.end, much / c.pieces); kept = powf(.995f, much); soft = std::min(c.soft * much, .5f); edge = std::min(c.edge * much, .9f); shelf = std::min(c.shelf * much, .5f); air = std::min(c.air * much, .9f); }
  // Returns what moves the far end; near: what comes back to the driven one.
  float Process(float x, float* near) {
    const int k = c.pieces; float f[kMaxPieces], b[kMaxPieces];
    for (int i = 0; i < k; ++i) { f[i] = each * to[i].Read(); b[i] = each * back[i].Read(); }
    *near = b[0];
    const float far = f[k - 1];
    to[0].Write(x + End(0, b[0])); back[k - 1].Write(End(1, far));
    for (int i = 1; i < k; ++i) { to[i].Write(t[i] * f[i - 1] - r[i] * b[i]); back[i - 1].Write(r[i] * f[i - 1] + t[i] * b[i]); }      // nothing is lost at a joint, only turned round
    return far;
  }
  float End(int i, float x) {
    float* const z = ends[i]; const float y = kept * (z[0] + soft * (x + z[1])) / (1 + 2 * soft); z[1] = z[0]; z[0] = x;
    if (i) return -y;
    // Close to its limit the coil loses more: takes away the top octave's share, sin^8(w/2), on one end.
    for (int j = 8; j; --j) line[j] = line[j - 1];
    line[0] = y;
    const float u = line[0] + line[8] - 8 * (line[1] + line[7]) + 28 * (line[2] + line[6]) - 56 * (line[3] + line[5]) + 70 * line[4];
    bass += .33f * (line[4] - bass);
    high += .7f * (line[4] - high);                  // mirrored: what is lowest here is highest in what is heard
    return -(line[4] - edge * u * (1.0f / 256)) + shelf * (line[4] - bass) + air * high;
  }
};

// Several springs side by side, in one channel.
struct Set {
  Spring spring[6]; float gain[6], last[6]; int count; float cross, leak, before, even;
  float Process(float x, float much) {
    float y = 0, near = 0, all = 0; for (int i = 0; i < count; ++i) all += last[i];
    const float c = cross * std::min(much, 1.0f);
    for (int i = 0; i < count; ++i) { float n; const float o = spring[i].Process(x * gain[i] + c * (all - last[i]), &n); last[i] = o; y += o; near += n; }
    const float z = near - before; before = near;
    return y + leak * z + even * near;
  }
};

// Between 48 kHz and the rate of the coils, with a windowed sinc.
struct Rates {
  enum { kSize = 1202, kTaps = 96 };
  float h[kSize], in[kTaps], out[2][kTaps]; int length, up, down, at, in_at, out_at;
  static float Bessel(float x) { float s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= x * x / (4.0f * k * k); s += t; } return s; }
  void Init(int up_, int down_) {
    up = up_; down = down_; at = in_at = out_at = 0; length = 20 * down + 1; float sum = 0; const int half = 10 * down;
    for (int i = 0; i < length; ++i) { const float x = float(i - half) / down, u = float(i - half) / half; sum += h[i] = Bessel(9 * sqrtf(std::max(0.0f, 1 - u * u))) * (i == half ? 1 : sinf(kPi * x) / (kPi * x)); }
    for (int i = 0; i < length; ++i) h[i] /= sum;
    memset(in, 0, sizeof(in)); memset(out, 0, sizeof(out));
  }
  void Push(float x) { in_at = (in_at + kTaps - 1) % kTaps; in[in_at] = x; at += up; }
  bool Ready() const { return at >= down; }
  float Pull() { at -= down; float y = 0; int k = in_at, i = -at; if (i < 0) { i += up; if (++k == kTaps) k = 0; } for (; i < length; i += up) { y += h[i] * in[k]; if (++k == kTaps) k = 0; } return y * up; }
  void Put(float l, float r) { out_at = (out_at + kTaps - 1) % kTaps; out[0][out_at] = l; out[1][out_at] = r; }
  void Get(float* l, float* r) const { float a = 0, b = 0; int k = out_at; for (int i = at; i < length; i += down) { a += h[i] * out[0][k]; b += h[i] * out[1][k]; if (++k == kTaps) k = 0; } *l = a * down; *r = b * down; }
};

// ---- the strings ----
template <int N> struct Line {                       // N: a power of 2
  float x[N]; uint32_t w;
  void Init() { memset(this, 0, sizeof(*this)); }
  void Write(float v) { x[w++ & (N - 1)] = v; }
  float Read(float d) const {
    const int i = int(d); const float f = d - i; const uint32_t n = w - 1 - i;
    const float a = x[(n + 1) & (N - 1)], b = x[n & (N - 1)], c = x[(n - 1) & (N - 1)], e = x[(n - 2) & (N - 1)];
    return b + .5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - e + f * (3 * (b - c) + e - a)));
  }
};
const int kStrings = 10;
const float kBright = .5f, kStringGain = 1;          // so that the strings are as loud as the springs
struct String {
  Line<1024> line; float hz, want, delay, loss, z, last, dc, env, level, keep;
  void Init(float f) { line.Init(); z = last = dc = env = keep = 0; level = 1; hz = want = f; delay = kFs / hz - 1 - (1 - kBright) / kBright + .0008f / (4 * kPi * kPi) * (kFs / hz) * (kFs / hz); }      // the last: what the filter for direct current takes
  // Another note: the string is damped first, in a hundredth of a second.
  float Process(float in, float buzz, bool hold) {
    if (want != hz) { level -= 1 / 480.0f; if (level <= 0) Init(want); }
    // How far it leans on the bridge, measured against its own loudness, so that a whisper buzzes as a shout does.
    env += .0004f * (fabsf(last) - env);
    const float lean = last / (4 * env + 1e-5f), cut = lean > 0 ? buzz * std::min(lean, 1.0f) : 0;
    float y = line.Read((delay + (hold ? .92f : 0)) * (1 - .03f * cut));
    // Held: as loud as it was at that moment, for as long as it takes.
    if (!hold) keep = 0; else if (keep == 0) keep = env + 1e-9f;
    z += kBright * (y - z); y = hold ? (y + .08f * (z - y)) * (env < keep ? 1.003f : .999f) : z * loss; dc += .0008f * (y - dc); y -= dc;
    line.Write(y + in); const float touch = y - last; last = y;
    return level * (y + buzz * 1.5f * touch);
  }
};
struct Shifter {
  Line<8192> line; float n, at;
  void Init(float ms) { line.Init(); n = ms * 48; at = .3f; }
  float Process(float x, float ratio) {
    line.Write(x); at += (1 - ratio) / n; at -= floorf(at);
    const float s = sinf(kPi * at), other = at < .5f ? at + .5f : at - .5f;
    return s * s * line.Read(2 + at * n) + (1 - s * s) * line.Read(2 + other * n);
  }
};
// The strings, if nothing has been played yet: open fifths and a minor third over A.
const float kOpen[kStrings] = { 45, 52, 57, 59, 60, 64, 67, 69, 71, 76 };

}  // namespace

struct Springs::State {
  Memory memory;
  Set low[2], high[2]; Rates rates;
  Biquad below[2][3], tone[2][4], over_in[5], over_out[2][5], over_top[2][2];
  int tank, want, fade, quarter; float lost;
  float late[96]; int late_at, lag;                  // what runs above the limit waits as long as the two changes of rate take
  Line<32768> wait; float delay;
  String string[kStrings]; Shifter shifter[2];
  float seconds, ring, sent; float back, env, hp, grit, dark; Dice dice;
  float haze, dry, wet, tilt[2], kick, drive; bool seed, started;
  struct Note { float note; long time; }; struct Notes { Note at[5]; };
  Note heard[5]; int num_heard; long now;
  Notes heard_list() const { Notes n; for (int i = 0; i < 5; ++i) n.at[i] = heard[i]; return n; }

  void Build(int which) {
    tank = which; const Tank& k = kTanks[which];
    memset(&memory, 0, sizeof(memory)); rates.Init(k.up, k.down); quarter = 0; memset(late, 0, sizeof(late)); late_at = 0; lag = 20 * k.down / k.up;
    for (int c = 0; c < 2; ++c) {
      Set &a = low[c], &b = high[c]; a.count = b.count = k.springs; a.before = b.before = 0;
      a.cross = k.cross; a.leak = k.leak; b.cross = k.cross2; b.leak = k.leak2; a.even = k.even; b.even = 0;
      const float first = k.grows ? 13.5f : k.transit[c][0];
      for (int i = 0; i < k.springs; ++i) {
        const float t = k.transit[c][i], q = t / first, g = k.grows ? q : 1; const uint32_t seed = k.grows ? 6 - c : c ? 31 : 5;
        a.spring[i].Init(&memory, { t, k.sections * q, k.a, k.sections2 * q, k.a2, k.uneven, powf(k.end, q), std::min(k.soft * g, .3f), std::min(k.edge * g, .9f), std::min(k.shelf * g, .5f), k.pieces, seed + 77 * i, 48000.0f * k.up / k.down, 0 });
        b.spring[i].Init(&memory, { t * k.ratio, k.sections3 * q, .3f, k.sections4 * q, k.a4, k.uneven2, k.grows ? powf(k.end2, q) : k.end2, k.soft2, 0, 0, k.pieces2, seed + (k.grows ? 4 : 5) + i, 12000, k.air });
        a.gain[i] = b.gain[i] = 1 - .05f * i; a.last[i] = b.last[i] = 0;
      }
      for (int i = 0; i < 3; ++i) below[c][i].Set(k.below[i]);
      tone[c][0].Set(Low1(k.low)); tone[c][1].Set(Peak(k.peak, k.peak_db)); tone[c][2].Set(High1(k.high)); tone[c][3].Set(High2(k.grows ? 50 : 70));
      for (int i = 0; i < 5; ++i) over_out[c][i].Set(k.over[i]);
      for (Biquad& b : over_top[c]) b.Set(Low1(k.top));
    }
    for (int i = 0; i < 5; ++i) over_in[i].Set(k.over[i]);
    lost = -1;
  }
  void Lose(float much) { lost = much; for (int c = 0; c < 2; ++c) for (int i = 0; i < low[c].count; ++i) { low[c].spring[i].Lose(much); high[c].spring[i].Lose(much); } }
  void Coils(float x, float* l, float* r) {
    const Tank& k = kTanks[tank];
    rates.Push(x);
    while (rates.Ready()) { const float u = rates.Pull(); rates.Put(low[0].Process(u, lost), low[1].Process(u, lost)); }
    float y[2]; rates.Get(&y[0], &y[1]);
    late[late_at] = x; float u = late[(late_at + 96 - lag) % 96]; late_at = (late_at + 1) % 96;
    for (Biquad& b : over_in) u = b.Process(u);
    float v[2] = { 0, 0 };
    if (quarter == 0) for (int c = 0; c < 2; ++c) v[c] = 4 * high[c].Process(4 * u, lost);
    quarter = (quarter + 1) & 3;
    for (int c = 0; c < 2; ++c) {
      for (Biquad& b : below[c]) y[c] = b.Process(y[c]);
      y[c] = tone[c][0].Process(y[c]);
      for (Biquad& b : over_out[c]) v[c] = b.Process(v[c]);
      v[c] = over_top[c][0].Process(v[c]); if (k.air > 0) v[c] = over_top[c][1].Process(v[c]);
      y[c] += k.above * v[c];
      for (int i = 1; i < 4; ++i) y[c] = tone[c][i].Process(y[c]);
    }
    *l = k.gain * y[0]; *r = k.gain * y[1];
  }
  // Each string takes one of the notes heard last, in the octave that is nearest to its own place. Those that have their note already ring on.
  void Tune() {
    float of[5]; int n = 0; bool done[kStrings] = { false }; float want_hz[kStrings]; bool taken[kStrings] = { false };
    for (int i = 0; i < num_heard; ++i) of[n++] = heard[i].note;
    if (n == 1) of[n++] = of[0] + 7;
    for (int i = 0; i < kStrings; ++i) { const float m = of[i % n], note = m + 12 * roundf((kOpen[i] - m) / 12); want_hz[i] = 440 * exp2f((note - 69) / 12 + (i * 7 % 10 - 4.5f) * .00055f); }
    for (int i = 0; i < kStrings; ++i) for (int j = 0; j < kStrings; ++j) if (!done[j] && !taken[i] && fabsf(string[j].want / want_hz[i] - 1) < .004f) { done[j] = taken[i] = true; }
    for (int i = 0; i < kStrings; ++i) if (!taken[i]) { int j = i; while (done[j]) j = (j + 1) % kStrings; string[j].want = want_hz[i]; done[j] = true; }
    seconds = -1;
  }
};

Springs::Springs() : s_(static_cast<State*>(calloc(1, sizeof(State)))) {
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
  if (!s_) throw std::bad_alloc();
#else
  if (!s_) abort();
#endif
  for (int i = 0; i < kStrings; ++i) s_->string[i].Init(440 * exp2f((kOpen[i] - 69) / 12));
  s_->Build(0);
  Reset();
}
Springs::~Springs() { free(s_); }
float Springs::string_hz(int i) const { return s_->string[i].hz; }
int Springs::used() const { return s_->memory.used; }

void Springs::Reset() {
  State& s = *s_;
  s.Build(s.want);
  s.wait.Init(); s.delay = -1;
  for (String& q : s.string) q.Init(q.want);
  s.shifter[0].Init(90); s.shifter[1].Init(131);
  s.seconds = -1; s.ring = s.sent = s.back = s.env = s.hp = s.grit = s.dark = s.kick = 0; s.dice.s = 9;
  s.tilt[0] = s.tilt[1] = 0; s.fade = 0; s.seed = false; s.started = false;
}

// The last five different notes, by name and not by octave. What is older than a second and a half leaves with the next note.
void Springs::Heard(float note) {
  State& s = *s_;
  note -= 12 * floorf(note / 12);
  int n = 1; const auto old = s.heard_list();
  s.heard[0] = { note, s.now };
  for (int i = 0; i < s.num_heard && n < 5; ++i) {
    const float d = fabsf(old.at[i].note - note);
    if (d > .3f && d < 11.7f && s.now - old.at[i].time < 72000) s.heard[n++] = old.at[i];
  }
  s.num_heard = n;
  s.Tune();
}

void Springs::Process(const float* p, int played, float* l, float* r, int size) {
  State& s = *s_;
  const int which = int(Clip(p[FX_QUALITY] + .5f, 0, springs::kNumTanks - 1));
  if (!s.started) { s.started = true; s.want = which; if (which != s.tank) s.Build(which); }
  if (which != s.want) s.want = which;
  const float much = 1 / springs::Length(p);
  if (s.lost < 0 || fabsf(much - s.lost) > .002f * s.lost) s.Lose(s.lost < 0 ? much : s.lost + Clip(much - s.lost, -.1f * s.lost, .1f * s.lost));
  const float seconds = springs::StringSeconds(p);
  if (s.seconds < 0 || fabsf(seconds / s.seconds - 1) > .002f) {
    s.seconds = seconds;
    for (String& q : s.string) q.loss = powf(10, -3 / (q.hz * seconds * powf(110 / q.hz, .25f)));
  }
  const bool hold = p[FX_FREEZE] > .5f, seed = p[FX_SEED] > .5f || played > 0;
  if (seed && !s.seed) s.kick = 1;                   // somebody kicks the tank
  s.seed = seed;
  const float buzz = springs::Buzz(p), shimmer = hold ? 0 : springs::Shimmer(p), dust = hold ? 0 : 3 * springs::Dust(p);
  const float cents = springs::DetuneCents(p) / 1200, ratio[2] = { exp2f(springs::Interval(p) / 12.0f), exp2f(-cents) };
  const float drive = 2.2f * springs::Drive(p), undrive = 1 / (2.2f * powf(springs::Drive(p), .6f));
  const float tone = springs::Tone(p), up = powf(10, tone / 20), down = 1 / up;
  const float delay = springs::PreDelay(p) * kFs;
  const float fade = powf(10, -3 / (seconds * kFs));
  const float h = springs::Haze(p), wet_to = Clip(p[FX_DRYWET], 0, 1);
  const float haze_to = h, dry = cosf(.5f * kPi * wet_to), wet = sinf(.5f * kPi * wet_to), one = 1.0f / size;
  if (s.delay < 0) { s.delay = delay; s.haze = haze_to; s.dry = dry; s.wet = wet; s.drive = drive; }
  const float d_haze = (haze_to - s.haze) * one, d_dry = (dry - s.dry) * one, d_wet = (wet - s.wet) * one;
  for (int n = 0; n < size; ++n) {
    s.haze += d_haze; s.dry += d_dry; s.wet += d_wet;
    s.delay += Clip(delay - s.delay, -.3f, .3f);     // as a tape would, with its pitch
    s.wait.Write(.5f * (l[n] + r[n]));
    const float in = s.delay < .5f ? .5f * (l[n] + r[n]) : s.wait.Read(s.delay);
    float x = tanhf(drive * in) * undrive;
    if (s.kick > 1e-4f) { x += 2.4f * s.kick * s.dice(); s.kick *= .9965f; }
    float a, b;
    s.Coils(x, &a, &b);
    // Another tank: the one that plays fades out first.
    if (s.want != s.tank) { if (s.fade < 480) ++s.fade; else s.Build(s.want), s.Lose(much); } else if (s.fade) --s.fade;
    if (s.fade) { const float g = 1 - s.fade / 480.0f; a *= g; b *= g; }

    // What shakes the strings: the springs, a little of the sound itself, dust that comes and goes with it, and what the shifters send back.
    const float shake = hold ? 0 : a + b + .5f * in, loud = fabsf(shake);
    s.env += (loud > s.env ? .01f : .0002f) * (loud - s.env);
    if (fabsf(s.dice()) > .9985f) s.grit += dust * s.env * s.dice();
    s.grit *= .75f;
    const float u = shake + s.grit + shimmer * s.back;
    s.hp += .02f * (u - s.hp);
    const float v = (u - s.hp) * .05f;
    float q[2] = { 0, 0 };
    for (int i = 0; i < kStrings; ++i) q[i & 1 ^ 1] += s.string[i].Process(i % 3 ? v : .8f * v, buzz, hold);
    s.dark += .35f * (q[0] + q[1] - s.dark);
    // In unison the shifters would keep the strings going for ever. What comes round may not outlive what was played by more than the strings do.
    s.sent = std::max(loud, s.sent * fade);
    s.back = shimmer > 0 ? std::min(1.0f, 2 * s.sent / (s.ring + 1e-6f)) * tanhf(s.shifter[0].Process(s.dark, ratio[0]) + s.shifter[1].Process(s.dark, ratio[1])) : 0;
    // A chord in tune makes them ring five times as loud as a drum does: half of that is taken back.
    const float most = std::max(fabsf(q[0]), fabsf(q[1])); s.ring += (most > s.ring ? .002f : .0001f) * (most - s.ring);
    const float g = kStringGain / (1 + 4 * s.ring), c[2] = { g * (q[0] + .35f * q[1]), g * (q[1] + .35f * q[0]) }, e[2] = { a, b };
    float* const out[2] = { l + n, r + n };
    for (int k = 0; k < 2; ++k) {
      float y = e[k] + s.haze * (c[k] - e[k]);
      s.tilt[k] += .11f * (y - s.tilt[k]);           // about 900 Hz
      y = s.tilt[k] * down + (y - s.tilt[k]) * up;
      const float w = fabsf(y); if (w > .8f) y *= (.8f + .4f * (1 - expf((.8f - w) / .4f))) / w;
      *out[k] = s.dry * *out[k] + s.wet * y;
    }
  }
  for (const String& q : s.string) if (q.want != q.hz) s.seconds = -1;      // its loss goes with its note
  s.now += size;
}

}  // namespace xxl
