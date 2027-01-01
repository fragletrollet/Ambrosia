#include "core/engine.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace xxl {

Engine::Engine() : part_(kNumParts), voice_(kNumVoices), analog_(kNumVoices) {
  for (int k = 0; k < kNumParts; ++k) for (int i = 0; i < NUM_PARAMS; ++i) part_[k].params[i] = DefaultOf(k, i);
  Init();
}

void Engine::Init() {
  for (int i = 0; i < kNumVoices; ++i) {
    voice_[i].Init(i); analog_[i].Init();
    owner_[i] = 0; key_[i] = -1; held_[i] = false; age_[i] = 0; level_[i] = -1; send_[i] = 0; lock_[i].count = 0;
  }
  for (int k = 0; k < kNumParts; ++k) {
    Part& p = part_[k];
    memset(&p.shared, 0, sizeof(p.shared)); p.planned = false;
    p.shared.tempo = 120;
    p.stack_size = p.num_keys = 0; p.newest = p.last_note = -1; p.pedal = false; p.mode = -1; p.last = -1;
    p.sequencer.Init(k); p.shared.sequencer = p.sequencer.sources();
    p.live.count = 0; p.entered = p.played = false;
    p.add = { 0, 0, 0, 0 }; p.keys_chance = p.params[KEYS_CHANCE]; p.num_saved = 0;
    for (Part::Repeat& r : p.repeat) r.left = 0;
  }
  effects_->Init();
  eq_.Init(kRate);
  clock_ = 0; volume_ = 0; last_key_ = 0; buttons_ = 0;
  host_ = host_playing_ = false; host_bpm_ = 120; host_beats_ = own_beats_ = 0;
  ShareVoices();
}

void Engine::Set(int i, float v) {
  int part, p;
  if (i < 0 || i >= kNumHost) return;
  FromHost(i, &part, &p);
  part_[part].params[p] = v;
  if (p >= SLOT1_SRC) part_[part].planned = false;
  if (p == KEYS_CHANCE) part_[part].keys_chance = v;
}
float Engine::Get(int i) const {
  int part, p;
  FromHost(i, &part, &p);
  return part_[part].params[p];
}

void Engine::SetHost(bool valid, float bpm, double beats, bool playing) {
  host_ = valid; host_bpm_ = bpm > 1 ? bpm : 120; host_beats_ = beats; host_playing_ = valid && playing;
}

// The voices in a row: part 1 gets the first ones, then part 2, until all are taken.
void Engine::ShareVoices() {
  int next = 0;
  for (int k = 0; k < kNumParts; ++k) {
    Part& p = part_[k];
    const int count = std::max(0, std::min(kNumVoices - next, int(p.params[VOICE_COUNT])));
    if (p.last >= count) p.last = -1;
    p.first = next; p.count = count;
    next += count;
  }
}

void Engine::PartOff(int k) {
  Part& p = part_[k];
  for (int v = 0; v < kNumVoices; ++v) if (owner_[v] == k) { voice_[v].NoteOff(); held_[v] = false; key_[v] = -1; }
  p.stack_size = p.num_keys = 0; p.pedal = false;
  for (Part::Repeat& r : p.repeat) r.left = 0;
}
void Engine::AllNotesOff() { for (int k = 0; k < kNumParts; ++k) PartOff(k); }

int Engine::Allocate(const Part& p) const {
  // A free voice first, taking turns; then the oldest released one; then the oldest.
  for (int i = 1; i <= p.count; ++i) {
    const int v = p.first + (p.last + i) % p.count;
    if (!voice_[v].active()) return v;
  }
  int best = p.first; bool best_gate = true;
  for (int v = p.first; v < p.first + p.count; ++v) {
    const bool gate = voice_[v].gate();
    if ((!gate && best_gate) || (gate == best_gate && (v == p.first || age_[v] < age_[best]))) { best = v; best_gate = gate; }
  }
  return best;
}

void Engine::Start(int k, int v, Key key, float velocity, bool legato, float detune) {
  Part& p = part_[k];
  if (owner_[v] != k) { legato = false; level_[v] = -1; }
  const bool glide = p.params[VOICE_GLIDE] >= .005f && p.last_note >= 0;
  const float from = !glide ? -1.0f : legato ? voice_[v].note() : p.last_note;
  if (!voice_[v].active()) analog_[v].Init();
  voice_[v].NoteOn(key.pitch, velocity, legato, from, detune);
  if (key.id >= 128) { lock_[v] = key.id < 128 * (1 + 3 * (k + 1)) && key.id >= 128 * (1 + 3 * k) ? p.live : Locks(); p.played = true; }
  owner_[v] = k; key_[v] = key.id; held_[v] = false; age_[v] = ++clock_; p.last = v - p.first;
}

void Engine::NoteOn(int k, int id, float pitch, float velocity) {
  Part& p = part_[k];
  if (!p.count) return;
  const int mode = int(p.params[VOICE_MODE]);
  const Key key = { id, pitch };
  if (mode == 0) {
    int v = -1;
    for (int i = p.first; i < p.first + p.count; ++i) if (owner_[i] == k && key_[i] == id && voice_[i].active()) v = i;   // same key: same voice
    Start(k, v >= 0 ? v : Allocate(p), key, velocity, false, 0);
  } else {
    const int n = mode == 1 ? p.count : 1;
    const bool legato = p.stack_size > 0;
    for (int i = 0; i < n; ++i) {
      const float place = n > 1 ? 2.0f * i / (n - 1) - 1.0f : 0.0f;
      Start(k, p.first + i, key, velocity, legato, place * p.params[VOICE_DETUNE] * .5f);
    }
  }
  if (p.stack_size < 64) p.stack[p.stack_size++] = key;
  p.last_note = pitch;
}

void Engine::NoteOff(int k, int id) {
  Part& p = part_[k];
  int n = 0;
  const bool top = p.stack_size && p.stack[p.stack_size - 1].id == id;
  for (int i = 0; i < p.stack_size; ++i) if (p.stack[i].id != id) p.stack[n++] = p.stack[i];
  p.stack_size = n;
  const int mode = int(p.params[VOICE_MODE]);
  if (mode != 0 && n) {
    if (!top) return;
    const Key back = p.stack[n - 1];
    for (int v = p.first; v < p.first + p.count; ++v) {     // back to the key that is still held
      if (owner_[v] != k || key_[v] != id || !voice_[v].gate()) continue;
      const int c = mode == 1 ? p.count : 1;
      const float place = c > 1 ? 2.0f * (v - p.first) / (c - 1) - 1.0f : 0.0f;
      Start(k, v, back, voice_[v].source(SRC_VELOCITY), true, place * p.params[VOICE_DETUNE] * .5f);
    }
    p.last_note = back.pitch;
    return;
  }
  for (int v = 0; v < kNumVoices; ++v) {
    if (owner_[v] != k || key_[v] != id || !voice_[v].gate()) continue;
    if (p.pedal && id < 128) held_[v] = true; else voice_[v].NoteOff();
  }
}

int Engine::SeqOn(int k, int offset, int key, float pitch, float shift, float velocity) {
  // Snare and hat play the next two parts, if those have voices. Otherwise all three stay here.
  if (offset && k + offset < kNumParts && part_[k + offset].count) {
    k += offset;
    pitch = std::max(0.0f, std::min(127.0f, part_[k].params[SEQ_ROOT] + shift));
  }
  NoteOn(k, key, pitch, velocity);
  return k;
}

void Engine::KeyDown(int k, int note, float velocity) {
  Part& p = part_[k];
  for (int i = 0; i < p.num_keys; ++i) if (p.keys[i] == note) { p.keys[i] = p.keys[--p.num_keys]; break; }
  if (p.num_keys < 64) p.keys[p.num_keys++] = note;
  p.newest = float(note);
  // With TRANSPOSE or HOLD the keys steer the sequencer instead of sounding.
  const bool steers = part_[0].params[SEQ_PLAY] > .5f && p.params[SEQ_MODE] > .5f && p.params[SEQ_KEYS] > .5f && (host_playing_ || Own());
  if (steers) return;
  // A branch for played notes: it may move the note, leave it out or repeat it. The key stays the same one.
  float pitch = float(note); int hits = 1;
  if (!p.sequencer.Vary(p.params, p.keys_chance, &pitch, &velocity, &hits)) return;
  NoteOn(k, note, pitch, velocity);
  if (hits < 2) return;
  Part::Repeat* r = p.repeat;
  for (Part::Repeat& i : p.repeat) if (!i.left) { r = &i; break; }
  const double gap = DivBeats(int(p.params[SEQ_RATE])) / hits;
  *r = { note, hits - 1, pitch, velocity * .85f, gap, gap };
}

void Engine::Repeats(int k, double span) {
  Part& p = part_[k];
  for (Part::Repeat& r : p.repeat) {
    if (!r.left || (r.wait -= span) > 0) continue;
    --r.left; r.wait += r.gap;
    int n = 0;                         // it is the same key, so it takes its old place
    for (int i = 0; i < p.stack_size; ++i) if (p.stack[i].id != r.id) p.stack[n++] = p.stack[i];
    p.stack_size = n;
    NoteOn(k, r.id, r.pitch, r.velocity);
  }
}

void Engine::KeyUp(int k, int note) {
  Part& p = part_[k];
  for (Part::Repeat& r : p.repeat) if (r.id == note) r.left = 0;
  int n = 0;
  for (int i = 0; i < p.num_keys; ++i) if (p.keys[i] != note) p.keys[n++] = p.keys[i];
  p.num_keys = n;
  if (n) p.newest = float(p.keys[n - 1]);
  NoteOff(k, note);
}

void Engine::Control(int k, int status, int a, int b) {
  Part& p = part_[k];
  switch (status) {
    case 0x90: if (b) { KeyDown(k, a, b / 127.0f); break; }   // velocity 0 is a note off
    // fall through
    case 0x80: KeyUp(k, a); break;
    case 0xa0: case 0xd0: p.shared.pressure = (status == 0xd0 ? a : b) / 127.0f; break;
    case 0xe0: p.shared.bend = (float((b << 7) + a) - 8192.0f) / 8192.0f * p.params[VOICE_BEND]; break;
    case 0xb0:
      if (a == 1) p.shared.wheel = b / 127.0f;
      else if (a == 64) {
        p.pedal = b >= 64;
        if (!p.pedal) for (int v = 0; v < kNumVoices; ++v) if (owner_[v] == k && held_[v]) { voice_[v].NoteOff(); held_[v] = false; }
      }
      else if (a == 120 || a == 123) {
        PartOff(k);
        if (a == 120) for (int v = 0; v < kNumVoices; ++v) if (owner_[v] == k) voice_[v].Kill();
      }
      break;
  }
}

void Engine::Midi(const uint8_t* d, int size) {
  if (size < 2) return;
  const int status = d[0] & 0xf0, channel = (d[0] & 15) + 1, a = d[1] & 0x7f, b = size > 2 ? d[2] & 0x7f : 0;
  if (status == 0x90 && b) last_key_ = ((last_key_ / 128 + 1) % 64) * 128 + a;
  ShareVoices();
  // Parts set to this channel play it. If there are none, the parts set to ALL do.
  bool own = false;
  for (int k = 0; k < kNumParts; ++k) own |= part_[k].count && int(part_[k].params[PART_CHANNEL]) == channel;
  for (int k = 0; k < kNumParts; ++k) {
    const int c = int(part_[k].params[PART_CHANNEL]);
    const bool release = status == 0x80 || (status == 0x90 && !b) || (status == 0xb0 && a >= 64);
    if (part_[k].count ? c == (own ? channel : 0) || (release && (c == 0 || c == channel)) : release) Control(k, status, a, b);
  }
}

// ---- the matrix outside the voices. What exists once follows the voice of the part that started last. ----
float Engine::Value(int k, int source) const {
  const Part& p = part_[k];
  if (source >= SRC_STEP_CV1) return p.sequencer.sources()[source - SRC_STEP_CV1];
  if (source == SRC_WHEEL) return p.shared.wheel;
  if (source == SRC_PRESSURE) return p.shared.pressure;
  return p.count ? voice_[p.first + std::max(0, p.last)].source(source) : 0;
}

static float InRange(int param, float v) {
  const ParamInfo& q = kParams[param];
  v = std::max(q.min, std::min(TopOf(param), v));
  return IsStepped(q.kind) && q.kind != K_ONOFF ? roundf(v) : v;
}

// A step has come. Its own values for the knobs: first those that always count, then those of the branch.
void Engine::SeqStep(int k, int step, bool branch) {
  Part& p = part_[k];
  Restore(k);
  if (step >= 0) {
    p.entered = true; p.played = false; p.live.count = 0;
    const float* from[kMaxLocks];
    for (int pass = 0; pass <= int(branch); ++pass)
      for (int i = 0; i < kNumLocks; ++i) {
        const float* l = p.params + LOCK1_STEP + i * kLockStride;
        if (l[L_STEP] != float(step + 16 * pass + 1)) continue;
        const int to = int(l[L_TO]) - 1;
        if (to < 0 || to >= NUM_PARAMS || !IsLockable(to) || IsStepNote(to)) continue;
        int n = 0;
        while (n < p.live.count && p.live.at[n].param != to) ++n;
        if (n == kMaxLocks) continue;
        if (n == p.live.count) ++p.live.count;
        p.live.at[n].param = short(to); from[n] = l;
      }
    // Worked out once for each knob, also where the branch has the last word.
    for (int n = 0; n < p.live.count; ++n) {
      const float* l = from[n];
      const int to = p.live.at[n].param;
      const ParamInfo& q = kParams[to];
      const float now = IsPartParam(to) ? p.params[to] : part_[0].params[to];
      float place = l[L_VALUE] >= 0 ? l[L_VALUE] : (now - q.min) / (TopOf(to) - q.min);
      if (l[L_RANDOM] > 0) place += l[L_RANDOM] * p.sequencer.Also(p.params, to);
      p.live.at[n].value = LockedValue(to, place);
    }
  }
  Move(k);
}

static bool IsVoices(int p) { return p < FX_DENSITY || p == VOICE_GLIDE || (p >= VEQ_LOW && p <= VEQ_HIGH) || (p >= VEQ_LOW_F && p <= VEQ_HIMID_Q); }

void Engine::Move(int k) {
  Part& p = part_[k];
  for (int i = 0; i < p.live.count; ++i) {
    const int to = p.live.at[i].param;
    if (IsVoices(to) || !IsPartParam(to)) continue;
    p.saved[p.num_saved++] = { short(to), p.params[to] };
    p.params[to] = p.live.at[i].value;
  }
  // The values of the steps are in range already.
  const MatrixPlan& m = p.shared.matrix;
  p.add = { 0, 0, 0, 0 };
  if (m.num_shared) {
    const float* const sequencer = p.sequencer.sources();
    const Voice* const voice = p.count ? &voice_[p.first + std::max(0, p.last)] : nullptr;
    for (int i = 0; i < m.num_moved; ++i) {
      const int to = m.moved[i].param;
      p.saved[p.num_saved++] = { short(to), p.params[to] };      // put back in reverse, so a knob may be here twice
    }
    for (int i = 0; i < m.num_shared; ++i) {
      const MatrixPlan::Row& r = m.shared[i];
      if (r.param >= 0 && m.at[i] < 0) continue;                 // see MoveShared
      const int s = r.source;
      const float value = s >= SRC_STEP_CV1 ? sequencer[s - SRC_STEP_CV1] : s == SRC_WHEEL ? p.shared.wheel : s == SRC_PRESSURE ? p.shared.pressure : voice ? voice->source(s) : 0;
      const float by = r.amount * r.depth * value;
      if (r.param >= 0) p.params[r.param] += by;
      else (r.param == ALL_TRANSPOSE ? p.add.transpose : r.param == ALL_LENGTH ? p.add.length : r.param == ALL_VELOCITY ? p.add.velocity : p.add.chance) += by;
    }
    for (int i = 0; i < m.num_moved; ++i) {
      const MatrixPlan::Moved& q = m.moved[i];
      float& v = p.params[q.param];
      v = v < q.min ? q.min : v > q.top ? q.top : v;
      if (q.round) v = roundf(v);
    }
  }
  p.keys_chance = p.params[KEYS_CHANCE];
}
void Engine::Restore(int k) {
  Part& p = part_[k];
  while (p.num_saved) { --p.num_saved; p.params[p.saved[p.num_saved].param] = p.saved[p.num_saved].value; }
}

// Returns who plays SEED: -1 = nobody, otherwise 0 or 1.
int Engine::MoveShared(float* saved) {
  float* const q = part_[0].params;
  const int first = FX_DENSITY, count = EQ_ON - FX_DENSITY;
  std::copy(q + first, q + first + count, saved);
  const bool pressed = q[FX_SEED] > .5f;
  int seed = -1; bool moved = false;
  for (int k = 0; k < kNumParts; ++k) {
    const Locks& l = part_[k].live;
    for (int i = 0; i < l.count; ++i) if (!IsPartParam(l.at[i].param)) q[l.at[i].param] = l.at[i].value;
  }
  for (int k = 0; k < kNumParts; ++k) {
    const Part& p = part_[k];
    if (!p.count) continue;
    const MatrixPlan& m = p.shared.matrix;
    for (int i = 0; i < m.num_shared; ++i) {
      const MatrixPlan::Row& r = m.shared[i];
      if (r.param < first || r.param >= first + count || r.depth == 0) continue;
      q[r.param] += r.amount * r.depth * Value(k, r.source); moved = true;
      if (r.param == FX_SEED && seed < 0) seed = 0;
    }
  }
  if (moved) for (int i = first; i < first + count; ++i) q[i] = InRange(i, q[i]);
  if (seed == 0 && q[FX_SEED] > .5f) seed = 1;
  q[FX_SEED] = pressed;
  bool freeze = q[FX_FREEZE] > .5f;
  for (int k = 0; k < kNumParts; ++k) {
    const Sequencer& s = part_[k].sequencer;
    if (s.steers_seed()) seed = std::max(seed, int(s.seed()));
    freeze |= s.freeze();
  }
  q[FX_FREEZE] = freeze;
  buttons_ = (seed == 1) | freeze << 1;
  return seed;
}

void Engine::Control() {
  const float* params = part_[0].params;
  ShareVoices();
  const double tempo = Own() ? params[SEQ_TEMPO] : host_bpm_, span = tempo / 60.0 * kBlock / kRate;
  const bool play = params[SEQ_PLAY] > .5f, run = play && (Own() || host_playing_);
  if (!play) own_beats_ = 0;
  const double beats = Own() && play ? own_beats_ : host_beats_;
  for (int k = 0; k < kNumParts; ++k) {
    Part& p = part_[k];
    if (int(p.params[VOICE_MODE]) != p.mode) { if (p.mode >= 0) PartOff(k); p.mode = int(p.params[VOICE_MODE]); }
    if (!p.planned) { p.shared.matrix.Make(p.params); p.planned = true; }
    p.shared.tempo = float(tempo);
    p.shared.playing = run || (!Own() && host_playing_);
    if (p.shared.playing) p.shared.beats = beats;
    Move(k);
    const Keys keys = { p.keys, p.num_keys, p.newest };
    p.entered = false;
    p.sequencer.Process(p.params, p.add, run && p.count, beats, span, keys, this);
    Repeats(k, span);
    if (!p.sequencer.position()) p.live.count = 0;
    // A step without a note gives its values to everything that still sounds.
    if (p.entered && !p.played && p.live.count) for (int v = p.first; v < p.first + p.count; ++v) lock_[v] = p.live;
  }
  for (int k = 0; k < kNumParts; ++k)
    for (int v = part_[k].first; v < part_[k].first + part_[k].count; ++v) if (!voice_[v].active()) owner_[v] = k;
  run_ = run; span_ = span;
}

int Engine::MoveEffects() { return MoveShared(knobs_); }

void Engine::Done() {
  std::copy(knobs_, knobs_ + EQ_ON - FX_DENSITY, part_[0].params + FX_DENSITY);
  for (int k = 0; k < kNumParts; ++k) Restore(k);
  for (int k = 0; k < kNumParts; ++k) part_[k].shared.beats += span_;
  if (run_ && Own()) own_beats_ += span_;
  if (host_playing_) host_beats_ += span_;
}

void Engine::Render(float* left, float* right) {
  const float* params = part_[0].params;
  Control();
  float fx_l[kBlock] = { 0 }, fx_r[kBlock] = { 0 };
  std::fill(left, left + kBlock, 0.0f);
  std::fill(right, right + kBlock, 0.0f);
  for (int v = 0; v < kNumVoices; ++v) {
    Part& p = part_[owner_[v]];
    if (!voice_[v].active()) { voice_[v].IdleModulators(p.params, p.shared); level_[v] = -1; continue; }
    ToAnalog x;
    float l[kBlock], r[kBlock];
    const Locks& own = key_[v] >= 128 ? lock_[v] : p.live;
    float knob[kMaxLocks];
    for (int i = 0; i < own.count; ++i) if (IsVoices(own.at[i].param)) { knob[i] = p.params[own.at[i].param]; p.params[own.at[i].param] = own.at[i].value; }
    voice_[v].Render(p.params, p.shared, &x);
    for (int i = 0; i < own.count; ++i) if (IsVoices(own.at[i].param)) p.params[own.at[i].param] = knob[i];
    analog_[v].Process(x, l, r);
    const float gain = p.params[PART_LEVEL] * p.params[PART_LEVEL] * 1.5625f;     // 80 % = unchanged
    if (level_[v] < 0) send_[v] = x.send;
    level_[v] = level_[v] < 0 ? gain : level_[v] + .02f * (gain - level_[v]);
    const float step = (x.send - send_[v]) / kBlock;
    for (int i = 0; i < kBlock; ++i) {
      send_[v] += step;
      const float send = send_[v] * .8f * level_[v], direct = (1.0f - send_[v]) * .8f * level_[v];
      left[i] += direct * l[i]; right[i] += direct * r[i];
      fx_l[i] += send * l[i]; fx_r[i] += send * r[i];
    }
  }
  const int seed = MoveEffects();
  effects_->Process(params, seed, fx_l, fx_r, kBlock);
  for (int i = 0; i < kBlock; ++i) { left[i] += fx_l[i]; right[i] += fx_r[i]; }
  eq_.Process(params, left, right, kBlock);
  Done();
  const float target = params[VOLUME] * params[VOLUME] * 2.0f;
  for (int i = 0; i < kBlock; ++i) {
    volume_ += .002f * (target - volume_);
    for (float* o : { left + i, right + i }) {     // rounds off above -2 dB instead of cutting
      const float x = *o * volume_, a = fabsf(x);
      *o = a < .8f ? x : (x < 0 ? -1.0f : 1.0f) * (.8f + .2f * (1.0f - expf((.8f - a) / .2f)));
    }
  }
}

int Engine::SoundingMask() const {
  int m = 0;
  for (int v = 0; v < kNumVoices; ++v) if (voice_[v].active()) m |= 1 << v;
  return m;
}

}  // namespace xxl
