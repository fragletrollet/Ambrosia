// ECHO: what its knobs mean, and core/worn/echo.h compiled in a file of its own, so that the older effects stay as they were to the last bit.
#include "core/worn/echo.h"

#include "core/params.h"
#include "core/worn.h"
namespace xxl {
namespace worn {
const char* const kBeatNames[kNumBeats] = { "NO DELAY", "1/32", "1/16 TRIPLET", "1/16", "1/8 TRIPLET", "1/16 DOTTED", "1/8", "1/4 TRIPLET", "1/8 DOTTED", "1/4", "1/2 TRIPLET", "1/4 DOTTED", "1/2", "1/2 DOTTED", "1 BAR" };
static const float kBeats[kNumBeats] = { 0, .125f, 1 / 6.0f, .25f, 1 / 3.0f, .375f, .5f, 2 / 3.0f, .75f, 1, 4 / 3.0f, 1.5f, 2, 3, 4 };
static const float kMost = 2.5f;
// At its default a knob gives what the kind was made with.
static float Made(const float* p, int knob, float m) { const float x = Clip(p[knob], 0, 1), d = kParams[knob].def; return x <= d ? m * x / d : m + (1 - m) * (x - d) / (1 - d); }
float EchoHz(const float* p) {
  static const float hz[] = { 0, .05f, .1f, .2f, .3f, .5f, .7f, 1, 1.5f, 2, 3, 5, 7, 10, 15, 20, 30, 50, 70, 100, 150, 200, 300, 500, 1000, 1000 };
  const float at = Clip(p[FX_PITCH] + Clip(p[FX_PITCH_RND], -1, 1), -24, 24), x = fabsf(at); const int i = int(x); const float f = x - i;
  const float y = i ? hz[i] * powf(hz[i + 1] / hz[i], f) : hz[1] * f; return at < 0 ? -y : y;
}
float EchoNote(const float* p) { return Clip(p[FX_PITCH], -24, 24) + Clip(p[FX_PITCH_RND], -1, 1); }
bool EchoSynced(const float* p) { return p[FX_TIME_RND] > 0 && Kind(p) != ECHO_TUNED; }
int EchoBeat(const float* p) { return int(Clip(p[FX_TIME], 0, 1) * (kNumBeats - 1) + .5f); }
float EchoSeconds(const float* p, float bpm) {
  const float x = Clip(p[FX_TIME], 0, 1);
  if (Kind(p) == ECHO_TUNED) return x <= .08f ? 0 : Geo(.004f, .9f, (x - .08f) / .92f);      // 0: one period
  const auto Beat = [&](int i) { float s = kBeats[i] * 60 / std::max(bpm, 20.0f); while (s > kMost) s *= .5f; return s; };
  if (Kind(p) == ECHO_CROWD) {                       // from a chorus to echoes all around. In time with the song where one begins to hear single echoes
    const float s = Geo(.006f, kMost, x); if (!EchoSynced(p) || s < .17f) return s;
    float best = s, off = 99; for (int i = 1; i < kNumBeats; ++i) { const float o = fabsf(logf(Beat(i) / s)); if (o < off) off = o, best = Beat(i); } return best;
  }
  return EchoSynced(p) ? Beat(EchoBeat(p)) : Geo(.0005f, kMost, x);
}
float EchoBack(const float* p) { return 1.12f * Made(p, FX_FEEDBACK, Kind(p) == ECHO_CROWD ? .3f : .45f); }
float EchoRing(const float* p) { const float x = Clip(p[FX_FEEDBACK], 0, 1); return x < .2f ? Geo(.05f, 1.8f, x / .2f) : x <= .9f ? Geo(1.8f, 30, (x - .2f) / .7f) : -(x - .9f) / .1f; }
float EchoBite(const float* p) { return Made(p, FX_DENSITY, .5f); }
float EchoDrive(const float* p) { return Kind(p) == ECHO_TUNED ? Geo(.6f, 150, EchoBite(p)) : Geo(.6f, 7, Made(p, FX_DENSITY, .3f)); }
float EchoLowCut(const float* p) { const float x = Clip(p[FX_SIZE], 0, 1); return x < .7f ? Geo(2500, 90, x / .7f) : Geo(90, 20, (x - .7f) / .3f); }
float EchoHighCut(const float* p) { const float x = Clip(p[FX_SHAPE], 0, 1); return x < .5f ? Geo(250, 5500, 2 * x) : Geo(5500, 16000, 2 * x - 1); }
float EchoPeak(const float* p) { const float x = Clip(p[FX_SIZE], 0, 1); return exp2f(-1 + 5 * x); }
float EchoPeakDb(const float* p) { const float x = 2 * Clip(p[FX_SHAPE], 0, 1) - 1; return 18 * x + 3 * (1 - fabsf(x)); }
float EchoHeads(const float* p) { return 2 + 10 * Clip(p[FX_SIZE] / .9f, 0, 1); }
float EchoSlope(const float* p) { return Clip(p[FX_SHAPE_RND], -1, 1); }
float EchoMelt(const float* p) { return Clip(p[FX_SHAPE], 0, 1); }
float EchoCents(const float* p) { const float x = Made(p, FX_DENSITY, .45f); return x < .05f ? 40 * x : Geo(2, 700, (x - .05f) / .95f); }
bool EchoHollow(const float* p) { return Kind(p) == ECHO_TUNED && p[FX_SHAPE_RND] > .5f; }
float EchoSides(const float* p) { return Clip(p[FX_SHAPE_RND], -1, 1); }
float EchoRoom(const float* p) { return Made(p, FX_REVERB, Kind(p) == ECHO_TUNED ? .08f : .2f); }

void InitEcho(Echo* e, Wash* shared) { e->Init(shared); }
void SetEcho(Echo* e, const float* p, int kind, float bpm, bool seed, bool freeze) {
  Echo::Knobs k = {};
  k.kind = kind; k.drive = kind == ECHO_CROWD ? .7f : EchoDrive(p); k.seconds = EchoSeconds(p, bpm); k.hz = EchoHz(p); k.sides = kind == ECHO_SHIFT ? EchoSides(p) : 0; k.feedback = EchoBack(p);
  // A crowd that is close together goes round too fast to be loud: that would be a bell, not a chorus.
  if (kind == ECHO_CROWD) k.feedback *= Clip(k.seconds / .15f, .15f, 1);
  k.low = kind == ECHO_CROWD ? 60 : EchoLowCut(p); k.high = kind == ECHO_CROWD ? 6000 : EchoHighCut(p); k.room = EchoRoom(p);
  k.peak = EchoPeak(p); k.peak_db = EchoPeakDb(p); k.ring = EchoRing(p); k.semis = EchoNote(p); k.cents = EchoCents(p); k.melt = kind == ECHO_CROWD ? EchoMelt(p) : kind == ECHO_SHIFT ? Clip(1.6f * k.room, 0, 1) : 0; k.growl = kind == ECHO_TUNED ? EchoBite(p) * EchoBite(p) : 0; k.hollow = EchoHollow(p); k.heads = EchoHeads(p); k.slope = EchoSlope(p); k.hold = freeze; k.run = seed;
  e->Set(k);
}
void ProcessEcho(Echo* e, float* l, float* r, int size) { e->Process(l, r, size); }
void HeardEcho(Echo* e, float note) { e->Heard(note); }
}  // namespace worn
}  // namespace xxl
