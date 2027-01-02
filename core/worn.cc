#include "core/worn.h"

#include <cstdlib>
#include <new>

#include "core/params.h"
#include "core/worn/bent.h"
#include "core/worn/echo.h"
#include "core/worn/junk.h"
#include "core/worn/record.h"
#include "core/worn/reel.h"
#include "core/worn/wreck.h"

namespace xxl {
namespace worn {

const char* const kGroupNames[kNumGroups] = { "VINYL V1", "LO-FI V1", "PITCH BEND", "TAPE", "LO-FI", "VINYL", "DELAY" };
const int kShown[kNumShown] = { ECHOES, ROUGHS, WRECKS, BENTS, REELS };
const char* const kKindNames[kNumGroups][kNumKinds] = { { "LP 33", "SINGLE 45", "SHELLAC 78", "CYLINDER 160" }, { "CASSETTE", "AM RADIO", "CD SKIP", "TOY SAMPLER" }, { "TREMOLO ARM", "SAMPLER", "TAPE DROOP", "PITCH FALL" }, { "1 DECK", "2 DECKS", "WIRE RECORDER", "TAPE LOOP" }, { "MP3", "GSM PHONE", "GSM BUZZ", "SSB RADIO" }, { "LP 33", "GRAMOPHONE 78", "", "" }, { "SSB ECHO", "WAVEGUIDE", "MULTITAP", "" } };
int Kinds(int group) { return group == ROUGHS ? 2 : group == ECHOES ? int(kNumEchoes) : kNumKinds; }
int After(int group) { if (group == RECORDS) group = ROUGHS; if (group == JUNKS) group = WRECKS; for (int i = 0; i < kNumShown - 1; ++i) if (kShown[i] == group) return kShown[i + 1]; return -1; }
int Group(const float* p) { return int(Clip(p[FX_PROGRAM] + .5f, 0, kNumGroups - 1)); }
int Kind(const float* p) { return int(Clip(p[FX_QUALITY] + .5f, 0, Kinds(Group(p)) - 1)); }

// The knob at its default gives what this kind was made with; the ends are 0 and 1.
static float Made(const float* p, int knob, const float made[kNumGroups][kNumKinds]) {
  const float x = Clip(p[knob], 0, 1), d = kParams[knob].def, m = made[Group(p)][Kind(p)];
  return x <= d ? m * x / d : m + (1 - m) * (x - d) / (1 - d);
}
static float Times(const float* p, int knob, float octaves) { const float d = kParams[knob].def, x = Clip(p[knob], 0, 1) - d; return exp2f(octaves * x / (x < 0 ? d : 1 - d)); }
float Amount(const float* p) { static const float m[kNumGroups][kNumKinds] = { { .6f, .65f, .7f, .65f }, { .6f, .55f, .6f, .5f }, { .75f, .8f, .75f, .45f }, { .4f, .35f, .5f, .4f }, { .6f, .55f, .6f, .5f }, { .45f, .5f } }; return Made(p, FX_DENSITY, m); }
float Wobble(const float* p) { static const float m[kNumGroups][kNumKinds] = { { .45f, .4f, .45f, .3f }, { .55f, .5f, .6f, .5f }, { .75f, .95f, .75f, .5f }, { .45f, .65f, .6f, .5f }, { .5f, .5f, .5f, .5f }, { .45f, .45f } }; return Made(p, FX_TIME, m); }
float Size(const float* p) { return Turns(Group(p)) ? Clip(p[FX_SIZE], 0, 1) * .75f : Times(p, FX_SIZE, 2); }
float Shape(const float* p) { return Turns(Group(p)) ? Clip(p[FX_SHAPE], 0, 1) : Times(p, FX_SHAPE, 2); }
float Semitones(const float* p) { return Clip(p[FX_PITCH], -24, 24); }
float Dirt(const float* p) { static const float m[kNumGroups][kNumKinds] = { { .4f, .6f, .5f, .4f }, { .5f, .5f, .5f, .4f }, { .6f, .6f, .55f, .25f }, { .3f, .25f, .4f, .3f }, { .5f, .5f, .5f, .5f }, { .6f, .6f } }; return Made(p, FX_FEEDBACK, m); }
float Space(const float* p) { static const float m[kNumGroups][kNumKinds] = { { .1f, .15f, .55f, .6f }, { .15f, .35f, 0, .6f }, { .65f, .15f, .35f, .5f }, { .2f, .45f, .25f, .3f }, { 0, .08f, .08f, .08f }, { .15f, .6f } }; return Made(p, FX_REVERB, m); }
float LoopSeconds(const float* p) { Reel::Knobs k = {}; k.slow = Size(p); return Reel::Length(k) / kFs; }
float Noise(const float* p) { const float n = Clip(p[FX_TIME_RND], -1, 1); return n <= -.99f ? 0 : exp2f(3 * (n - .3f)); }
float Tone(const float* p) { return 9 * Clip(p[FX_SIZE_RND], -1, 1); }
float StopSeconds(const float* p) { return .9f * exp2f(2.5f * Clip(p[FX_SHAPE_RND], -1, 1)); }
float Shiver(const float* p) { return exp2f(2.5f * Clip(p[FX_PITCH_RND], -1, 1)); }

namespace {
// PITCH in front of everything. Down: the tape runs slower and catches up with each new note. Up cannot wait for the future, so there
// it is two heads that take turns.
struct Shifter {
  Ride ride[2]; Pole fast, slow; float since, at, on, ratio; bool up;
  void Process(float* l, float* r, int size, float semitones) {
    const float want = exp2f(semitones / 12), to = fabsf(semitones) < .01f ? 0 : 1;
    if (on <= 0 && !to) { for (int n = 0; n < size; ++n) ride[0].Write(l[n]), ride[1].Write(r[n]); ratio = want; return; }
    if ((semitones > 0) != up && to) { up = semitones > 0; for (Ride& x : ride) x.Jump(3, 10); }
    ratio += .1f * (want - ratio);
    for (int n = 0; n < size; ++n) {
      on = Clip(on + (to > on ? 1 : -1) / 960.0f, 0, 1);
      const float in = std::max(fabsf(l[n]), fabsf(r[n])); fast.Low(in, in > fast.z ? .02f : .0012f); slow.Low(in, .0009f); since += 1 / kFs;
      float* const x[2] = { l + n, r + n }; float y[2];
      for (int c = 0; c < 2; ++c) ride[c].Write(*x[c]);
      if (!up) {
        if (since > .11f && fast.z > 1.9f * slow.z + .004f) { since = 0; for (Ride& x : ride) x.Jump(3, 5); }
        for (int c = 0; c < 2; ++c) { if (ride[c].lag > 30000) ride[c].Jump(3, 60); y[c] = ride[c].Read(std::min(ratio, 1.0f), 3); }
      } else {
        const float len = 3400; at += (1 - ratio) / len; at -= floorf(at); const float b = at < .5f ? at + .5f : at - .5f, s = sinf(kPi * at);
        for (int c = 0; c < 2; ++c) y[c] = s * s * ride[c].tape.Read(3 + at * len) + (1 - s * s) * ride[c].tape.Read(3 + b * len);
      }
      for (int c = 0; c < 2; ++c) *x[c] += on * (y[c] - *x[c]);
    }
  }
};
// JUNK, both: SEED and FREEZE. The last moment comes round again and again.
struct Stuck {
  Line<65536> tape[2]; float len, at, on; bool was;
  void Process(float* l, float* r, int size, float want, bool now) {
    if (now && !was) { len = want; at = 0; }
    was = now;
    for (int n = 0; n < size; ++n) {
      float* const x[2] = { l + n, r + n };
      if (on <= 0 && !now) { for (int c = 0; c < 2; ++c) tape[c].Write(*x[c]); continue; }
      on = Clip(on + (now ? 1 : -1) / 240.0f, 0, 1);
      const float e = at < 96 ? at / 96 : 1;
      for (int c = 0; c < 2; ++c) { float y = tape[c].Read(len - at + 100); if (e < 1) y = e * y + (1 - e) * tape[c].Read(100 - at); *x[c] += on * (y - *x[c]); }
      if (++at >= len) at = 0;
    }
  }
};
}  // namespace
}  // namespace worn

using namespace worn;

struct Worn::State {
  Bent bent; Reel reel; Shifter shifter; Stuck stuck;
  union { Junk junk; Wreck wreck; }; union { Record record; Rough rough; Echo echo; };      // one group plays at a time, and each starts with Init
  int kind, age, group, notes; float bpm, note[3], mix, tone;   // the last notes that came, for TUNED
  float fade, dry, wet, tilt[2], semis; bool started, sent, seed, freeze;
  void Init(int group) { if (group == RECORDS) record.Init(); else if (group == JUNKS) junk.Init(); else if (group == BENTS) bent.Init(&record); else if (group == WRECKS) worn::Init(&wreck); else if (group == ROUGHS) worn::Init(&rough); else if (group == ECHOES) { InitEcho(&echo, &bent.wash); for (int i = std::max(0, notes - 3); i < notes; ++i) HeardEcho(&echo, note[i % 3]); } else reel.Init(&bent.wash); }
};

Worn::Worn() : s_(static_cast<State*>(calloc(1, sizeof(State)))) {
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
  if (!s_) throw std::bad_alloc();
#else
  if (!s_) abort();
#endif
  for (int i = 0; i < kNumGroups; ++i) { one_[i].s = s_; one_[i].group = i; }
}
Worn::~Worn() { free(s_); }

void Worn::Heard(float note) { s_->note[s_->notes % 3] = note; if (++s_->notes >= 600) s_->notes -= 300; if (s_->group == ECHOES) HeardEcho(&s_->echo, note); }
void Worn::Tempo(float bpm) { s_->bpm = bpm; }

void Worn::One::Reset() {
  s->group = group; s->mix = -1;
  s->Init(group);
  memset(&s->shifter, 0, sizeof(s->shifter)); s->shifter.ratio = 1;
  if (group == JUNKS || group == WRECKS) memset(&s->stuck, 0, sizeof(s->stuck));
  s->started = false; s->fade = 1; s->age = 0; s->tilt[0] = s->tilt[1] = 0;
}

void Worn::One::Process(const float* p, int played, float* l, float* r, int size) {
  const bool mine = Group(p) == group;               // otherwise it is fading out, and keeps its last settings
  const int kind = worn::Kind(p); const bool seed = p[FX_SEED] > .5f || played > 0, freeze = p[FX_FREEZE] > .5f;
  if (!mine && !s->started) return;                 // replaced before it has played: it has no settings yet, and lets the sound through
  if (!s->started) { s->started = true; s->kind = kind; s->semis = 0; s->dry = 1; s->wet = 0; s->sent = false; }
  if (mine) {
    // Another kind: this one fades out, and the other begins anew.
    if (kind != s->kind) { s->fade -= size / 480.0f; if (s->fade <= 0) { s->fade = 0; s->kind = kind; s->sent = false; s->Init(group); } }
    else s->fade = std::min(1.0f, s->fade + size / 480.0f);
    s->semis = group == ECHOES ? 0 : Semitones(p);
  }
  // The knobs, 250 times a second. SEED and FREEZE at once.
  if (mine && kind == s->kind && (!s->sent || ++s->age >= 16 || seed != s->seed || freeze != s->freeze)) {
    s->sent = true; s->age = 0; s->seed = seed; s->freeze = freeze;
    const float amount = Amount(p), wobble = Wobble(p), dirt = Dirt(p), space = Space(p);
    if (group == RECORDS) s->record.Set({ kind, amount, Size(p), wobble, Shape(p), dirt, space, seed, freeze, StopSeconds(p), Noise(p), Shiver(p), 0 });
    else if (group == ROUGHS) Set(&s->rough, { kind ? Rough::SHELLAC : Rough::LP, .9f * sqrtf(amount), Size(p), wobble, Shape(p), dirt, space, seed, freeze, StopSeconds(p), Noise(p), Shiver(p), amount });
    else if (group == ECHOES) SetEcho(&s->echo, p, kind, s->bpm > 0 ? s->bpm : 120, seed, freeze);
    else if (group == WRECKS) Set(&s->wreck, { kind, amount, wobble, dirt, space, Size(p), Shape(p), seed });
    else if (group == JUNKS) s->junk.Set({ kind, amount, kind == Junk::DISC ? 0 : wobble, dirt, kind == Junk::DISC ? wobble : 0, space, Size(p), Shape(p) });
    else if (group == REELS) s->reel.Set({ kind, amount, wobble, dirt, space, Size(p), Shape(p), exp2f(Semitones(p) / 12), seed, freeze, StopSeconds(p) });
    else s->bent.Set({ kind, amount, wobble, dirt, space, kind == Bent::TRIPHOP ? -3.0f : 0, Size(p), Shape(p), seed, freeze });
  }
  float a[12], b[12]; for (int n = 0; n < size; ++n) a[n] = l[n], b[n] = r[n];
  if (group != REELS && group != ECHOES) s->shifter.Process(a, b, size, s->semis);      // the tape has a speed of its own
  if (group == RECORDS) s->record.Process(a, b, size); else if (group == JUNKS) s->junk.Process(a, b, size); else if (group == BENTS) s->bent.Process(a, b, size); else if (group == WRECKS) worn::Process(&s->wreck, a, b, size); else if (group == ROUGHS) worn::Process(&s->rough, a, b, size); else if (group == ECHOES) ProcessEcho(&s->echo, a, b, size); else s->reel.Process(a, b, size);
  // On PC SPEAKERS the SEED is the mobile, and it does not stutter.
  if (group == JUNKS || group == WRECKS) s->stuck.Process(a, b, size, kFs * std::min(1.2f, (s->freeze ? .45f : .11f) * (mine ? Size(p) : 1)), (s->seed && !(group == WRECKS && s->kind == Wreck::SPEAKERS)) || s->freeze);
  float mix_to = Clip(p[FX_DRYWET], 0, 1), tone_to = Tone(p);
  if (group == ECHOES) { if (s->mix < 0) s->mix = mix_to, s->tone = tone_to; s->mix += .03f * (mix_to - s->mix); s->tone += .03f * (tone_to - s->tone); mix_to = s->mix; tone_to = s->tone; }
  const float mix = mix_to, up = Db(tone_to), down = 1 / up, dry = cosf(.5f * kPi * mix), wet = sinf(.5f * kPi * mix) * s->fade;
  const float d_dry = (dry - s->dry) / size, d_wet = (wet - s->wet) / size;
  float* const in[2] = { a, b }; float* const out[2] = { l, r };
  for (int n = 0; n < size; ++n) {
    s->dry += d_dry; s->wet += d_wet;
    for (int c = 0; c < 2; ++c) {
      float y = in[c][n]; s->tilt[c] += .11f * (y - s->tilt[c]);      // about 900 Hz
      y = Safe(s->tilt[c] * down + (y - s->tilt[c]) * up); out[c][n] = s->dry * out[c][n] + s->wet * y;
    }
  }
}

}  // namespace xxl
