#include "core/engine.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace xxl {

Engine::Engine() : part_(kNumParts), voice_(kNumVoices), analog_(kNumVoices), used_(kNumPatterns * kNumParts * kMaxSteps), bank_(kNumPatterns * kNumParts) {
  for (int k = 0; k < kNumParts; ++k) for (int i = 0; i < NUM_PARAMS; ++i) part_[k].params[i] = DefaultOf(k, i);
  Init();
}

void Engine::Init() {
  for (int i = 0; i < kNumVoices; ++i) {
    voice_[i].Init(i); analog_[i].Init();
    owner_[i] = 0; key_[i] = -1; held_[i] = false; age_[i] = 0; level_[i] = -1; send_[i] = 0; lock_[i].count = 0; fired_[i] = 0;
  }
  for (int k = 0; k < kNumParts; ++k) {
    Part& p = part_[k];
    memset(&p.shared, 0, sizeof(p.shared)); p.planned = false;
    p.shared.tempo = 120;
    p.stack_size = p.num_keys = 0; p.newest = p.last_note = -1; p.pedal = p.arp = false; p.mode = -1; p.last = -1;
    p.sequencer.Init(k); p.shared.sequencer = p.sequencer.sources();
    p.live.count = 0; p.tag = 0; p.notes = p.ready = p.restart = false; p.seed_left = 0; p.chords = 0;
    for (Modulator& m : p.lfo) m.Init();
    p.add = { 0, 0, 0, 0 }; p.num_saved = 0;
    p.chain.Init(0x51ed270bu * uint32_t(k + 1)); p.out.engine = this; p.out.part = k; p.next_early = 0; SetChain(k);
  }
  effects_->Init();
  eq_.Init(kRate);
  clock_ = 0; volume_ = 0; num_events_ = 0; buttons_ = 0; arp_seed_ = 1; round_ = 0;
  for (int& e : key_event_) e = 0;
  now_ = next_ = std::max(0, std::min(kNumPatterns - 1, int(part_[0].params[PATTERN]) - 1)); change_ = 1e18; free_beats_ = 0;
  host_ = host_playing_ = false; host_bpm_ = 120; host_beats_ = own_beats_ = 0;
  ShareVoices();
}

void Engine::Set(int i, float v) {
  int part, p;
  if (i < 0 || i >= kNumHost) return;
  FromHost(i, &part, &p);
  part_[part].params[p] = v;
  if (p >= SLOT1_SRC && p < CHAIN_FOR) part_[part].planned = false;
  if ((p >= CHAIN_FOR && p < VOICE1_PAN) || (p >= SEQ_ROOT && p <= RND_RANGE)) SetChain(part);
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
  p.chain.Clear(Chain::KEYS, &p.out); p.chain.Clear(Chain::SEQ, &p.out);
  for (int v = 0; v < kNumVoices; ++v) if (owner_[v] == k) fired_[v] = 0;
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

void Engine::Start(int k, int v, Key key, float velocity, bool legato, float detune, int layers) {
  Part& p = part_[k];
  if (owner_[v] != k) { legato = false; level_[v] = -1; }
  const bool glide = p.params[VOICE_GLIDE] >= .005f && p.last_note >= 0;
  const float from = !glide ? -1.0f : legato ? voice_[v].note() : p.last_note;
  if (!voice_[v].active()) analog_[v].Init();
  voice_[v].NoteOn(key.pitch, velocity, legato, from, detune, layers);
  if (!IsKey(key.id)) lock_[v] = p.live;
  fired_[v] = 0;
  owner_[v] = k; key_[v] = key.id; held_[v] = false; age_[v] = ++clock_; p.last = v - p.first;
}

// retrigger: also if another key is still down. Without layer 1 the last voice only changes its pitch.
void Engine::NoteOn(int k, int id, float pitch, float velocity, int layers, bool retrigger) {
  Part& p = part_[k];
  if (!p.count) return;
  const int mode = int(p.params[VOICE_MODE]);
  const Key key = { id, pitch };
  if (mode == 0) {
    int v = -1;
    for (int i = p.first; i < p.first + p.count; ++i) if (owner_[i] == k && key_[i] == id && voice_[i].active()) v = i;   // same key: same voice
    if (!(layers & 1)) {
      v = p.last >= 0 ? p.first + p.last : -1;
      if (v < 0 || owner_[v] != k || !voice_[v].active()) return;
    }
    Start(k, v >= 0 ? v : Allocate(p), key, velocity, false, 0, layers);
  } else {
    const int n = mode == 1 ? p.count : 1;
    const bool legato = p.stack_size > 0 && !retrigger;
    for (int i = 0; i < n; ++i) {
      const float place = n > 1 ? 2.0f * i / (n - 1) - 1.0f : 0.0f;
      Start(k, p.first + i, key, velocity, legato, place * p.params[VOICE_DETUNE] * .5f, layers);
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
      Start(k, v, back, voice_[v].source(SRC_VELOCITY), true, place * p.params[VOICE_DETUNE] * .5f, 7);
    }
    p.last_note = back.pitch;
    return;
  }
  for (int v = 0; v < kNumVoices; ++v) {
    if (owner_[v] != k || key_[v] != id || !voice_[v].gate()) continue;
    if (p.pedal && IsKey(id)) held_[v] = true; else voice_[v].NoteOff();
  }
}

void Engine::KeyDown(int k, int note, float velocity) {
  Part& p = part_[k];
  int n = 0;                             // the order they were played in is kept
  for (int i = 0; i < p.num_keys; ++i) if (p.keys[i] != note) { p.key_velocity[n] = p.key_velocity[i]; p.keys[n++] = p.keys[i]; }
  p.num_keys = n;
  const bool first = !n;
  if (n < 64) { p.key_velocity[n] = velocity; p.keys[p.num_keys++] = note; }
  p.newest = float(note);
  // With TRANSPOSE or HOLD the keys steer the sequencer instead of sounding.
  const bool steers = part_[0].params[SEQ_PLAY] > .5f && p.params[SEQ_KEYS] > .5f && (host_playing_ || Own());
  if (steers) { p.arp = false; return; }
  const ChainKnobs k0 = p.params[CHAIN_FOR] > .5f ? p.knobs : ChainKnobs();
  const bool arps = p.params[ARP_MODE] > .5f;
  if (first) p.arp = arps && IsTime(int(p.params[ARP_WHEN]), ArpDraw(k), p.chords++, false);
  if (p.arp) return;
  const long place = p.chain.Arrive(k0);
  p.chain.Key(KnobsFor(k, true, place, p.chain.draw(Chain::KEYS, 2)), note, float(note), velocity, p.sequencer.size(), 0, -1, &p.out);
}

// ---- the sequencer plays ----
// What the chain does with the notes of a source now. Its knobs each have their time.
ChainKnobs Engine::KnobsFor(int k, bool keys, long round, float draw) {
  const Part& p = part_[k];
  if (p.params[CHAIN_FOR] == (keys ? 0 : 1)) return ChainKnobs();
  ChainKnobs q = p.knobs;
  if (!IsTime(int(p.params[CHAIN_CHANCE_WHEN]), draw, round, false)) q.chance = 1;
  if (!IsTime(int(p.params[CHAIN_RANDOM_WHEN]), draw, round, false)) q.random = q.velocity = q.length = 0;
  if (!IsTime(int(p.params[CHAIN_TIMING_WHEN]), draw, round, false)) q.timing = 0;
  return q;
}
bool Engine::SeqTime(int k, int when, int n) {
  Part& p = part_[k];
  return IsTime(when, p.chain.draw(Chain::SEQ, n), round_, when >= W_ELSE && p.chain.LeavesOut(KnobsFor(k, false, round_, p.chain.draw(Chain::SEQ, 2))));
}
// The values of a step, worked out once. other: those that go with what CHANCE leaves out, which is known only after the rest.
void Engine::Resolve(int k, const PartPattern& pattern, int step, long round, bool other, Locks* to) {
  Part& p = part_[k];
  for (int i = 0; i < pattern.num_locks; ++i) {
    const PatternLock& l = pattern.lock[i];
    if (l.step != step || (l.when >= W_ELSE) != other || !SeqTime(k, l.when, 2)) continue;
    int n = 0;
    while (n < to->count && to->at[n].param != l.to) ++n;
    if (n == kMaxLocks) continue;
    if (n == to->count) ++to->count;
    const ParamInfo& q = kParams[l.to];
    const float now = IsPartParam(l.to) ? p.params[l.to] : part_[0].params[l.to];
    float place = l.value >= 0 ? l.value : (now - q.min) / (TopOf(l.to) - q.min);
    if (l.random > 0) place += l.random * p.chain.value(Chain::SEQ, 1000 + l.to);
    to->at[n].param = l.to; to->at[n].value = LockedValue(l.to, place);
  }
}
void Engine::SetPattern(int i, int k, const PartPattern& p) {
  const PartPattern& old = pattern(i, k);
  for (int n = 0; n < kMaxSteps; ++n) Used(old, n) &= (old.step[n].bits & p.step[n].bits) >> kOnce;
  pattern(i, k) = p;
}
void Engine::Arm(int i, int k, int first, int count) { for (int n = std::max(0, first); n < std::min(int(kMaxSteps), first + count); ++n) Used(pattern(i, k), n) = 0; }
void Engine::SeqFired(int k, const PartPattern& pattern, int step) {
  if (part_[k].params[PART_MUTE] < .5f) Used(pattern, step) |= pattern.step[step].bits >> kOnce & T_TRIGS;
}
int Engine::SeqPrepare(int k, const PartPattern& pattern, int step, long round) {
  Part& p = part_[k];
  Restore(k);
  p.before = p.live; round_ = round;
  p.tag = p.next_early; p.next_early = (p.tag + 1) % kEarly; p.notes = false;
  Locks& mine = p.early[p.tag];
  mine.count = 0; mine.layers = 7;
  ChainKnobs loop = p.knobs;
  const int again = pattern.Find(step, RND_DEJAVU);      // how the loop goes on has to be known before anything is drawn
  if (again >= 0 && pattern.lock[again].value >= 0) loop.deja_vu = pattern.lock[again].value;
  p.chain.Step(loop);
  const int bits = pattern.step[step].bits, trigs = bits & T_TRIGS, armed = trigs & ~(bits >> kOnce & Used(pattern, step));
  if (trigs && !armed) { p.live = mine; Move(k); return -1; }
  Resolve(k, pattern, step, round, false, &mine);
  p.live = mine; Move(k);
  const int count = mine.count;
  Resolve(k, pattern, step, round, true, &mine);
  if (mine.count != count) { Restore(k); p.live = mine; Move(k); }
  return armed;
}
void Engine::SeqPrepared(int k) { Part& p = part_[k]; Restore(k); p.live = p.before; Move(k); p.ready = true; }
void Engine::SeqNote(int k, float pitch, float velocity, double size, double early, double length, int layers) {
  Part& p = part_[k];
  p.early[p.tag].layers = layers; p.notes = true;
  p.chain.Note(KnobsFor(k, false, round_, p.chain.draw(Chain::SEQ, 2)), kSeqId + int(lrintf(pitch)), pitch, velocity, size, early, length, p.tag, &p.out);
}
void Engine::ArpNote(int k, bool keys, float pitch, float velocity, double size, double length, int layers) {
  Part& p = part_[k];
  if (keys) {
    const long place = p.chain.Arrive(p.params[CHAIN_FOR] > .5f ? p.knobs : ChainKnobs());
    p.chain.Key(KnobsFor(k, true, place, p.chain.draw(Chain::KEYS, 2)), 128 + int(lrintf(pitch)), pitch, velocity, size, length, -1, &p.out);
    return;
  }
  p.early[kEarly] = p.live; p.early[kEarly].layers = layers;
  p.chain.Note(KnobsFor(k, false, round_, p.chain.draw(Chain::SEQ, 2)), kSeqId + int(lrintf(pitch)), pitch, velocity, size, 0, length, kEarly, &p.out);
}
void Engine::SeqEnter(int k, int step, int fire, double length) {
  Part& p = part_[k];
  Restore(k);
  p.live = p.early[p.tag]; p.ready = false;
  for (int i = 0; i < p.live.count; ++i) if (p.live.at[i].param == FX_SEED && p.live.at[i].value > .5f) p.seed_left = length;
  // A step without a note gives its values to everything that still sounds, and fires its layers there.
  if (fire && watch) watch(k, -1, 0, 0, fire);
  if (!p.notes) for (int v = p.first; v < p.first + p.count; ++v) {
    if (owner_[v] != k || !voice_[v].active()) continue;
    if (p.live.count) lock_[v] = p.live;
    if (!fire) continue;
    if (!voice_[v].gate()) fired_[v] = length;
    voice_[v].Fire(fire);
    if (fire & 4) p.restart = true;
  }
  p.notes = false;
  Move(k);
}

void Engine::Out::ChainOn(int id, float pitch, float velocity, float random, int tag, bool slide) {
  Part& p = engine->part_[part];
  const Locks now = p.live;
  if (tag >= 0) p.live = p.early[tag];      // what its step gave it, also if another step plays by now
  else p.sequencer.SetRandom(random);
  const int layers = tag >= 0 ? p.live.layers : 7;
  int n = 0;                                // a repeat is the same key, so it takes its old place
  for (int i = 0; i < p.stack_size; ++i) if (p.stack[i].id != id) p.stack[n++] = p.stack[i];
  p.stack_size = n;
  if (engine->watch) engine->watch(part, id, pitch, velocity, layers);
  engine->NoteOn(part, id, pitch, velocity, layers, tag >= 0 && !slide);
  if (layers & 4) p.restart = true;
  p.live = now;
}

void Engine::SetChain(int k) {
  Part& p = part_[k];
  const float* q = p.params;
  p.knobs = { q[CHAIN_CHANCE], q[CHAIN_RANDOM], q[CHAIN_TIMING], q[RND_DEJAVU], int(q[CHAIN_LOOP]), int(q[CHAIN_ELSE]), int(q[SEQ_ROOT]), int(q[RND_SCALE]),
              q[RND_SPREAD], q[RND_BIAS], q[CHAIN_NOTES], q[CHAIN_VELOCITY], q[CHAIN_LENGTH] };
}

void Engine::KeyUp(int k, int note) {
  Part& p = part_[k];
  int n = 0;
  for (int i = 0; i < p.num_keys; ++i) if (p.keys[i] != note) { p.key_velocity[n] = p.key_velocity[i]; p.keys[n++] = p.keys[i]; }
  p.num_keys = n;
  if (!n) p.arp = false;
  if (n) p.newest = float(p.keys[n - 1]);
  p.chain.Release(Chain::KEYS, note, &p.out);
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

// key + 128 * velocity (0 = let go, else 1 to 15) + 2048 * step + 131072 if the steps run + 262144 * number of the event, 0 to 31 in turn.
void Engine::KeyEvent(int part, int key, int velocity) {
  const Sequencer& s = part_[part].sequencer;
  const bool runs = s.position() > 0;
  const int step = runs ? s.position() - 1 + (s.sources()[SRC_STEP_RAMP - SRC_STEP_CV1] > .5f) : 0;      // the nearest one
  num_events_ = (num_events_ + 1) % 32;
  key_event_[num_events_ % kKeyEvents] = key + 128 * (velocity ? std::max(1, velocity >> 3) : 0) + 2048 * (step % kMaxSteps) + 131072 * runs + 262144 * num_events_;
}

void Engine::Midi(const uint8_t* d, int size) {
  if (size < 2) return;
  const int status = d[0] & 0xf0, channel = (d[0] & 15) + 1, a = d[1] & 0x7f, b = size > 2 ? d[2] & 0x7f : 0;
  ShareVoices();
  // Parts set to this channel play it. If there are none, the parts set to ALL do.
  bool own = false;
  for (int k = 0; k < kNumParts; ++k) own |= part_[k].count && int(part_[k].params[PART_CHANNEL]) == channel;
  bool told = false;
  for (int k = 0; k < kNumParts; ++k) {
    const int c = int(part_[k].params[PART_CHANNEL]);
    if (!told && (status == 0x90 || status == 0x80) && part_[k].count && c == (own ? channel : 0)) { KeyEvent(k, a, status == 0x90 ? b : 0); told = true; }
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
  SetChain(k);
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
    for (int i = 0; i < l.count; ++i) if (!IsPartParam(l.at[i].param) && l.at[i].param != FX_SEED) q[l.at[i].param] = l.at[i].value;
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
    // SEED on a step: pressed while its note lasts, and at rest in between. FREEZE: for the whole step, see above.
    if (part_[k].seed_left != 0) seed = std::max(seed, int(part_[k].seed_left > 0));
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
  // Another pattern starts when that of part 1 has gone round.
  const int want = std::max(0, std::min(kNumPatterns - 1, int(params[PATTERN]) - 1));
  if (!run || want == now_) { now_ = next_ = want; change_ = 1e18; }
  else {
    const PartPattern& first = pattern(now_, 0);
    const double round = first.length * DivBeats(first.rate);
    if (want != next_ || change_ > beats + round + 1e-6) { next_ = want; change_ = ceil(beats / round - 1e-6) * round; }
    if (beats >= change_ - 1e-6) { now_ = next_; change_ = 1e18; }
  }
  for (int k = 0; k < kNumParts; ++k) {
    Part& p = part_[k];
    if (int(p.params[VOICE_MODE]) != p.mode) { if (p.mode >= 0) PartOff(k); p.mode = int(p.params[VOICE_MODE]); }
    if (!p.planned) { p.shared.matrix.Make(p.params); p.planned = true; }
    p.shared.tempo = float(tempo);
    p.shared.playing = run || (!Own() && host_playing_);
    if (p.shared.playing) p.shared.beats = beats;
    Move(k);
    const Keys keys = { p.keys, p.key_velocity, p.num_keys, p.newest, p.arp };
    const bool was = p.sequencer.position() > 0;
    p.sequencer.Process(p.params, p.add, pattern(now_, k), pattern(next_, k), change_, run && p.count, run && p.count ? beats : free_beats_, span, keys, this);
    if (!p.sequencer.position()) { p.live.count = 0; p.seed_left = 0; if (was) p.chain.Clear(Chain::SEQ, &p.out); }
    p.chain.Process(span, &p.out);
    if (p.seed_left > 0) p.seed_left = std::max(p.seed_left - span, 0.0) > 0 ? p.seed_left - span : -1;
    for (int v = p.first; v < p.first + p.count; ++v) if (fired_[v] > 0 && (fired_[v] -= span) <= 0) voice_[v].NoteOff();
    bool sounds = false;
    for (int i = 0; i < p.stack_size; ++i) sounds |= !IsKey(p.stack[i].id);
    p.sequencer.Sounds(sounds);
    RunLfos(k);
  }
  free_beats_ += span;
  for (int k = 0; k < kNumParts; ++k)
    for (int v = part_[k].first; v < part_[k].first + part_[k].count; ++v) if (!voice_[v].active()) owner_[v] = k;
  run_ = run; span_ = span;
}

// The LFOs of a part run on all the time. With RESTART on they begin again with every note.
void Engine::RunLfos(int k) {
  Part& p = part_[k];
  if (!p.count) { p.restart = false; return; }
  float* const out = p.sequencer.lfos();
  for (int i = 0; i < kNumLfos; ++i) {
    float q[kModStride];
    std::copy(p.params + LFO1_RATE + i * kModStride, p.params + LFO1_RATE + (i + 1) * kModStride, q);
    const int cycle = MOD1_CYCLE - MOD1_RATE, sync = int(q[MOD1_SYNC - MOD1_RATE]);
    if (q[cycle] > .5f && p.restart) p.lfo[i].Init();
    q[cycle] = 1;
    const float beats = SyncBeats(sync), ramp = sync ? float(fmod(p.shared.beats, beats) / beats) : 0;
    out[i] = p.lfo[i].Process(q, ModHz(q, p.shared.tempo), sync && p.shared.playing ? &ramp : nullptr, false, false);
  }
  p.restart = false;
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
    const Locks& own = !IsKey(key_[v]) ? lock_[v] : p.live;
    float knob[kMaxLocks];
    for (int i = 0; i < own.count; ++i) if (IsVoices(own.at[i].param)) { knob[i] = p.params[own.at[i].param]; p.params[own.at[i].param] = own.at[i].value; }
    voice_[v].Own(params + VOICE1_PAN + v * kOwnStride);
    voice_[v].Render(p.params, p.shared, &x);
    for (int i = 0; i < own.count; ++i) if (IsVoices(own.at[i].param)) p.params[own.at[i].param] = knob[i];
    analog_[v].Process(x, l, r);
    const float gain = p.params[PART_MUTE] > .5f ? 0 : p.params[PART_LEVEL] * p.params[PART_LEVEL] * 1.5625f;     // 80 % = unchanged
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
