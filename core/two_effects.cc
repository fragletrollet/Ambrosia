// The two effects and the ways between them: who sends where, which one comes first, and how much of it goes on into the second.
// Each of the two is a slot, 0 (FX_) or 1 (FX2_), and a place, MOTION or REVERB, which goes by its type: see SlotOfPlace. An EMPTY place is a straight wire, so
// what is sent there goes on to the next one, or out. With only one effect all parts end up in it, and everything is as it was with one.
#include <algorithm>
#include <cmath>

#include "core/engine.h"

namespace xxl {

static const float kStep = 12 / 480.0f;      // per block: 10 ms from nothing to all
static float Toward(float at, float to) { return at < to ? std::min(to, at + kStep) : std::max(to, at - kStep); }

static float InRange(int param, float v) {
  const ParamInfo& q = kParams[param];
  v = std::max(q.min, std::min(TopOf(param), v));
  return IsStepped(q.kind) && q.kind != K_ONOFF ? roundf(v) : v;
}

// Before anything starts, from the types. On the way between two states a slot is only empty if it is at both ends.
void Engine::Route() {
  const float* const q = part_[0].params;
  bool empty[2];
  for (int s = 0; s < 2; ++s) {
    empty[s] = FxIsEmpty(q[ToFx(s, FX_TYPE)], q[ToFx(s, FX_PROGRAM)]);
    if (away_ && frame_ > 0 && frame_ < 1) { empty[s] = true; for (int e = 0; e < 2; ++e) empty[s] &= FxIsEmpty(away_->frames.Effect(e, ToFx(s, FX_TYPE)), away_->frames.Effect(e, ToFx(s, FX_PROGRAM))); }
  }
  const int motion = SlotOfPlace(PLACE_MOTION, q[FX_TYPE], q[FX_PROGRAM], q[FX2_TYPE], q[FX2_PROGRAM]), first = q[FX_ORDER] > .5f ? 1 - motion : motion;
  Ways& w = ways_;
  w.next = first; w.chained = !empty[0] && !empty[1];
  for (int k = 0; k < kNumParts; ++k) {
    const int want = part_[k].params[PART_GOES] > .5f ? 1 - motion : motion;
    w.to[k] = !empty[want] ? want : want == first && !empty[1 - first] ? 1 - first : int(TO_MIX);
  }
  if (w.set) return;
  // The first time: nothing has sounded yet.
  w.set = true; w.first = first; w.into = w.into_from = w.chained ? q[FX_INTO] : 0;
  for (int k = 0; k < kNumParts; ++k) for (int s = 0; s < 2; ++s) w.part[k][s] = w.from[k][s] = w.to[k] == s;
}

// Once a block, when the matrix has moved INTO. When the order turns round, only the way from one into the other closes and opens again.
void Engine::MoveWays() {
  const float* const q = part_[0].params;
  Ways& w = ways_;
  w.into_from = w.into;
  if (w.first != w.next && w.into == 0) w.first = w.next;
  w.into = Toward(w.into, w.chained && w.first == w.next ? q[FX_INTO] * dry_[1 - w.first] : 0);
  for (int k = 0; k < kNumParts; ++k) for (int s = 0; s < 2; ++s) { w.from[k][s] = w.part[k][s]; w.part[k][s] = Toward(w.part[k][s], w.to[k] == s); }
  for (int i = FX_DENSITY; i <= FX_SHAPE_RND; ++i) second_[i] = q[i - FX_DENSITY + FX2_DENSITY];
  second_[FX_TYPE] = q[FX2_TYPE]; second_[FX_PROGRAM] = q[FX2_PROGRAM];
}

// A note whose sound comes to an effect, straight or through the other one.
void Engine::HearNote(int k, float pitch) {
  const Ways& w = ways_;
  for (int s = 0; s < 2; ++s)
    if (w.to[k] == s || (w.to[k] == 1 - s && w.chained && s != w.next && part_[0].params[FX_INTO] > 0)) { effects_[s].Heard(pitch); if (away_) away_->effects[s].Heard(pitch); }
}

void Engine::SendBoth(int k, int v, float step, const float* l, const float* r, float* left, float* right, float bus[2][2][kBlock]) {
  const Ways& w = ways_;
  float a = w.from[k][0], b = w.from[k][1]; const float da = (w.part[k][0] - a) / kBlock, db = (w.part[k][1] - b) / kBlock;
  for (int i = 0; i < kBlock; ++i) {
    send_[v] += step; a += da; b += db;
    const float g = .8f * level_[v], x = send_[v] * a * dry_[0], y = send_[v] * b * dry_[1], rest = 1 - x - y;
    left[i] += g * rest * l[i]; right[i] += g * rest * r[i];
    bus[0][0][i] += g * x * l[i]; bus[0][1][i] += g * x * r[i];
    bus[1][0][i] += g * y * l[i]; bus[1][1][i] += g * y * r[i];
  }
}

// One of the two, in place.
void Engine::RunEffect(int slot, int seed, float* fx_l, float* fx_r) {
  const float* const params = slot ? second_ : part_[0].params;
  if (!away_ || away_->frames.SameEffect(slot)) { if (!effects_[slot].Rests(params)) effects_[slot].Process(params, seed, fx_l, fx_r, kBlock); return; }
  // Two kinds of effect. If the chip can play both, the sound walks from one into the other, and the first rings out. Otherwise it
  // comes out of the first until nothing of it is left, and then goes into the second.
  const Frames& f = away_->frames; float* const q = away_->q; const float x = frame_; const bool both = f.Together(slot);
  const float* const saved = slot ? knobs_ + kFxKnobs : knobs_;
  std::copy(params, params + NUM_PARAMS, q);
  float l[2][kBlock], r[2][kBlock];
  for (int s = 0; s < 2; ++s) {
    std::fill(l[s], l[s] + kBlock, 0.0f); std::fill(r[s], r[s] + kBlock, 0.0f);
    if (s ? x <= (both ? 0 : .5f) : both ? x >= 1 : x > .5f) continue;
    for (int i = FX_DENSITY; i < EQ_LOW; ++i) q[i] = InRange(i, f.Effect(s, ToFx(slot, i)) + params[i] - saved[i - FX_DENSITY]);
    for (int i : { int(FX_TYPE), int(FX_PROGRAM), int(FX_QUALITY) }) q[i] = f.Effect(s, ToFx(slot, i));
    if (int(q[FX_TYPE]) == FX_WORN && int(q[FX_PROGRAM]) == worn::ECHOES) q[FX_PITCH] = std::max(-24.0f, std::min(24.0f, f.Effect(s, ToFx(slot, FX_PITCH)) + params[FX_PITCH] - saved[FX_PITCH - FX_DENSITY]));      // Hz, not in steps
    q[FX_SEED] = params[FX_SEED]; q[FX_FREEZE] = params[FX_FREEZE];
    const float in = both ? (s ? sinf(1.5707963f * x) : cosf(1.5707963f * x)) : 1, out = both ? std::min(1.0f, 4 * (s ? x : 1 - x)) : dry_[slot];
    for (int i = 0; i < kBlock; ++i) { l[s][i] = in * fx_l[i]; r[s][i] = in * fx_r[i]; }
    (s ? away_->effects[slot] : effects_[slot]).Process(q, seed, l[s], r[s], kBlock);
    for (int i = 0; i < kBlock; ++i) { l[s][i] *= out; r[s][i] *= out; }
  }
  for (int i = 0; i < kBlock; ++i) { fx_l[i] = l[0][i] + l[1][i]; fx_r[i] = r[0][i] + r[1][i]; }
}

void Engine::RunBoth(int seed, float bus[2][2][kBlock], float* left, float* right) {
  const Ways& w = ways_; const int a = w.first, b = 1 - a; const int seeds[2] = { seed, seed2_ };
  RunEffect(a, seeds[a], bus[a][0], bus[a][1]);
  if (w.into_from == 0 && w.into == 0) for (int i = 0; i < kBlock; ++i) { left[i] += bus[a][0][i]; right[i] += bus[a][1][i]; }
  else {
    float on = w.into_from; const float d = (w.into - on) / kBlock;
    for (int i = 0; i < kBlock; ++i) {
      on += d; const float x = bus[a][0][i], y = bus[a][1][i];
      left[i] += (1 - on) * x; right[i] += (1 - on) * y;
      bus[b][0][i] += on * x; bus[b][1][i] += on * y;
    }
  }
  RunEffect(b, seeds[b], bus[b][0], bus[b][1]);
  for (int i = 0; i < kBlock; ++i) { left[i] += bus[b][0][i]; right[i] += bus[b][1][i]; }
}

}  // namespace xxl
