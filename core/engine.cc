#include "core/engine.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace xxl {

Engine::Engine() : part_(kNumParts), voice_(kMaxVoices), analog_(kMaxVoices), used_((kNumPatterns + 2) * kNumParts * kMaxSteps), bank_((kNumPatterns + 2) * kNumParts), effects_(2) {
  for (int k = 0; k < kNumParts; ++k) for (int i = 0; i < NUM_PARAMS; ++i) part_[k].params[i] = DefaultOf(k, i);
  Init();
}

void Engine::Begin(int i) {
  voice_[i].Init(i); analog_[i].Init();
  if (away_) { Away& a = *away_; a.twin[i].Init(i); a.at[i] = a.lean[i] = 0; a.ratio[0][i] = a.ratio[1][i] = 1; a.fresh[i] = 2; }
  owner_[i] = 0; key_[i] = -1; held_[i] = false; age_[i] = 0; level_[i] = -1; send_[i] = 0; lock_[i].count = 0; fired_[i] = 0;
}

void Engine::Init() {
  voices_ = all_ = kNumVoices;     // the others begin when they are asked for
  for (int i = 0; i < kNumVoices; ++i) Begin(i);
  for (int k = 0; k < kNumParts; ++k) {
    Part& p = part_[k];
    memset(&p.shared, 0, sizeof(p.shared)); p.planned = false;
    p.shared.radio = radio_out_; p.shared.piano = pianos_; p.shared.tape = &tape_;
    p.shared.tempo = 120; p.shared.waves = waves_.count ? &waves_ : nullptr;
    p.stack_size = p.num_keys = 0; p.newest = p.last_note = -1; p.pedal = p.arp = false; p.mode = -1; p.last = -1;
    p.sequencer.Init(k); p.shared.sequencer = p.sequencer.sources();
    p.live.count = 0; p.tag = 0; p.notes = p.ready = p.restart = false; p.seed_left = p.seed_left2 = 0; p.chords = 0;
    for (Modulator& m : p.lfo) m.Init();
    for (int i = 0; i < kNumLfos; ++i) motion_[k][i].Init(kNumLfos * k + i + 1);
    p.add = { 0, 0, 0, 0 }; p.num_saved = 0;
    p.chain.Init(0x51ed270bu * uint32_t(k + 1)); p.out.engine = this; p.out.part = k; p.next_early = 0; SetChain(k);
  }
  for (int i = 0; i < kNumRadios; ++i) { radio_[i].Init(0x2545f491u * (i + 1)); radio_knobs_[i] = { 0, 0, .5f, 0, PLAYS_ON }; std::fill(radio_out_[i], radio_out_[i] + kBlock, 0.0f); }
  tape_.Init(0x1d872b41u); wants_pianos_ = false;
  effects_[0].Init(); effects_[1].Init(true); ways_ = Ways(); std::fill(second_, second_ + NUM_PARAMS, 0.0f); seed2_ = -1; if (away_) { away_->effects[0].Init(); away_->effects[1].Init(true); for (int k = 0; k < kNumParts; ++k) away_->seen[k] = false; }
  eq_.Init(kRate);
  clock_ = 0; volume_ = 0; num_events_ = 0; buttons_ = 0; arp_seed_ = 1; round_ = 0;
  for (int& e : key_event_) e = 0;
  now_ = next_ = std::max(0, std::min(kNumPatterns - 1, int(part_[0].params[PATTERN]) - 1)); change_ = 1e18; free_beats_ = 0;
  host_ = host_playing_ = false; host_bpm_ = 120; host_beats_ = own_beats_ = 0;
  ShareVoices();
}

void Engine::SetWaves(const WaveSet* set) {
  const int version = waves_.version + 1;
  if (set) waves_ = *set; else waves_.count = 0;
  waves_.version = version;
  for (int k = 0; k < kNumParts; ++k) part_[k].shared.waves = waves_.count ? &waves_ : nullptr;
}

void Engine::SetStations(const StationSet* set) {
  if (set) stations_ = *set; else stations_.count = 0;
  for (Radio& r : radio_) r.Forget();
}
// Before the voices. What they want is from the block before, a quarter of a millisecond ago. The note that started last has the dial.
void Engine::Radios() {
  for (int i = 0; i < kNumRadios; ++i) {
    bool heard = false, restart = false; uint32_t newest = 0;
    for (int v = 0; v < voices_; ++v) for (int side = 0; side < (away_ ? 2 : 1); ++side) if ((side ? away_->twin[v] : voice_[v]).active()) for (int o = 0; o < 2; ++o) {
      const RadioWish& w = (side ? away_->twin[v] : voice_[v]).wish(o);
      if (w.radio != i + 1) continue;
      heard = true;
      if (w.dial && age_[v] >= newest) { newest = age_[v]; radio_knobs_[i] = w.knobs; restart = w.restart; }
    }
    radio_[i].Process(stations_, radio_knobs_[i], restart, heard, radio_out_[i]);
  }
  const auto Piano = [](const Voice& v) { return v.active() && (IsPiano(v.wish(0).radio) || IsPiano(v.wish(1).radio)); };
  bool piano = false; for (int v = 0; v < voices_; ++v) piano |= Piano(voice_[v]) || (away_ && Piano(away_->twin[v]));
  if (piano) tape_.Process();
  wants_pianos_ = piano && !pianos_;
}

void Engine::Set(int i, float v) {
  int part, p;
  if (i < 0 || i >= kNumHost) return;
  FromHost(i, &part, &p);
  if (away_) {
    if (away_->here[part][p] == v) return;
    away_->here[part][p] = v;
    if (StaysHere(p) && p != FRAME_STEPS && p != FRAME_TUNING) { part_[part].params[p] = v; return; }
    if (p == FRAME_STEPS || p == FRAME_TUNING) away_->frames.AllChanged(); else away_->frames.Changed(part);
    return;
  }
  part_[part].params[p] = v;
  if (p >= SLOT1_SRC && p < CHAIN_FOR) part_[part].planned = false;
  if ((p >= CHAIN_FOR && p < VOICE1_PAN) || (p >= SEQ_ROOT && p <= RND_RANGE)) SetChain(part);
}
float Engine::Get(int i) const {
  int part, p;
  FromHost(i, &part, &p);
  return away_ ? away_->here[part][p] : part_[part].params[p];
}

void Engine::SetHost(bool valid, float bpm, double beats, bool playing) {
  host_ = valid; host_bpm_ = bpm > 1 ? bpm : 120; host_beats_ = beats; host_playing_ = valid && playing;
}

// The voices in a row: part 1 gets the first ones, then part 2, until all are taken.
// With 32, each part that plays chords gets as many again, and with 24 half as many: a voice from 17 on is a second one of the voice sixteen below it, with the
// same place, tune and cutoff. One sound of many voices, or of one, stays as it is.
void Engine::ShareVoices() {
  const int all = VoicesOf(part_[0].params[VOICE_TOTAL]), total = all > kNumVoices ? kMaxVoices : kNumVoices;      // with 24 some of the places stay empty
  if (all != all_) { for (int v = kNumVoices; v < kMaxVoices; ++v) Begin(v); for (int k = 0; k < kNumParts; ++k) if (part_[k].last >= part_[k].single) part_[k].last = -1; voices_ = total; all_ = all; }
  int next = 0;
  for (int k = 0; k < kNumParts; ++k) {
    Part& p = part_[k];
    const int count = std::max(0, std::min(kNumVoices - next, away_ ? away_->counts[k] : int(p.params[VOICE_COUNT])));
    p.first = next; p.single = count; p.count = p.params[VOICE_MODE] >= .5f ? count : all_ == 32 ? 2 * count : all_ == 24 ? count + (next + count) / 2 - next / 2 : count;
    if (p.last >= p.count) p.last = -1;
    next += count;
  }
}

void Engine::PartOff(int k) {
  Part& p = part_[k];
  for (int v = 0; v < voices_; ++v) if (owner_[v] == k) { Off(v); held_[v] = false; key_[v] = -1; }
  p.stack_size = p.num_keys = 0; p.pedal = false;
  p.chain.Clear(Chain::KEYS, &p.out); p.chain.Clear(Chain::SEQ, &p.out);
  for (int v = 0; v < voices_; ++v) if (owner_[v] == k) fired_[v] = 0;
}
void Engine::AllNotesOff() { for (int k = 0; k < kNumParts; ++k) PartOff(k); }

int Engine::Allocate(const Part& p) const {
  // A free voice first, taking turns; then the oldest released one; then the oldest.
  for (int i = 1; i <= p.count; ++i) {
    const int v = VoiceAt(p, (p.last + i) % p.count);
    if (!Active(v)) return v;
  }
  int best = p.first; bool best_gate = true;
  for (int i = 0; i < p.count; ++i) {
    const int v = VoiceAt(p, i);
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
  if (!Active(v)) analog_[v].Init();
  voice_[v].NoteOn(key.pitch, velocity, legato, from, detune, layers);
  if (away_) { away_->twin[v].NoteOn(key.pitch, velocity, legato, from, detune, layers); if (!legato) away_->fresh[v] = 2; away_->origin[v] = away_->playing; away_->pitch[v] = key.pitch; away_->begun[v] = frame_; }
  if (!IsKey(key.id)) lock_[v] = p.live;
  fired_[v] = 0;
  if (p.params[AMP_FX] > .01f) HearNote(k, key.pitch);
  owner_[v] = k; key_[v] = key.id; held_[v] = false; age_[v] = ++clock_; p.last = v < kNumVoices ? v - p.first : v - kNumVoices - p.first + p.single;
}

// retrigger: also if another key is still down. Without layer 1 the last voice only changes its pitch.
void Engine::NoteOn(int k, int id, float pitch, float velocity, int layers, bool retrigger) {
  Part& p = part_[k];
  if (!p.count) return;
  const int mode = int(p.params[VOICE_MODE]);
  const Key key = { id, pitch };
  if (mode == 0) {
    int v = -1;
    for (int i = 0; i < p.count; ++i) { const int at = VoiceAt(p, i); if (owner_[at] == k && key_[at] == id && Active(at)) v = at; }   // same key: same voice
    if (!(layers & 1)) {
      v = p.last >= 0 ? VoiceAt(p, p.last) : -1;
      if (v < 0 || owner_[v] != k || !Active(v)) return;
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
  for (int v = 0; v < voices_; ++v) {
    if (owner_[v] != k || key_[v] != id || !voice_[v].gate()) continue;
    if (p.pedal && IsKey(id)) held_[v] = true; else Off(v);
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
    float place = l.value >= 0 ? l.value : PlaceOf(l.to, now);
    if (l.random > 0) place += l.random * p.chain.value(Chain::SEQ, 1000 + l.to);
    to->at[n].param = l.to; to->at[n].value = LockedValue(l.to, place);
  }
}
void Engine::SetPattern(int i, int k, const PartPattern& p) {
  const PartPattern& old = pattern(i, k);
  for (int n = 0; n < kMaxSteps; ++n) Used(old, n) &= (old.step[n].bits & p.step[n].bits) >> kOnce;
  pattern(i, k) = p;
  if (away_) { away_->frames.Changed(k); away_->stamp[0][k] = away_->stamp[1][k] = -1; }
}
void Engine::Arm(int i, int k, int first, int count) { for (int n = std::max(0, first); n < std::min(int(kMaxSteps), first + count); ++n) { Used(pattern(i, k), n) = 0; if (away_ && i == now_) Used(Playing(0, k), n) = 0; } }
void Engine::SeqFired(int k, const PartPattern& pattern, int step) {
  if (part_[k].params[PART_MUTE] < .5f) Used(pattern, step) |= pattern.step[step].bits >> kOnce & T_TRIGS;
}
int Engine::SeqPrepare(int k, const PartPattern& pattern, int step, long round) {
  Part& p = part_[k];
  Restore(k);
  p.before = p.live; round_ = round;
  if (away_) away_->side[k] = away_->frames.SideOf(k, step, frame_, this->pattern(now_, k));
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
  if (away_) away_->from[k][int(lrintf(pitch)) & 127] = away_->side[k];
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
  for (int i = 0; i < p.live.count; ++i) if (p.live.at[i].param == FX_SEED && p.live.at[i].value > .5f) p.seed_left = length; else if (p.live.at[i].param == FX2_SEED && p.live.at[i].value > .5f) p.seed_left2 = length;
  // A step without a note gives its values to everything that still sounds, and fires its layers there.
  if (fire && watch) watch(k, -1, 0, 0, fire);
  if (!p.notes) for (int v = p.first; v < p.first + p.count; ++v) {
    if (owner_[v] != k || !Active(v)) continue;
    if (p.live.count) lock_[v] = p.live;
    if (!fire) continue;
    if (!voice_[v].gate()) fired_[v] = length;
    voice_[v].Fire(fire); if (away_) away_->twin[v].Fire(fire);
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
  if (Away* const a = IsKey(id) ? nullptr : engine->away_) {
    a->playing = id >= kSeqId && id < kSeqId + 128 ? a->from[part][id - kSeqId] : a->side[part];
    if (a->frames.Pitched(part, a->playing)) pitch = a->frames.InKey(pitch, a->playing, engine->frame_);
  }
  if (engine->watch) engine->watch(part, id, pitch, velocity, layers);
  engine->NoteOn(part, id, pitch, velocity, layers, tag >= 0 && !slide);
  if (engine->away_) engine->away_->playing = -1;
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
        if (!p.pedal) for (int v = 0; v < voices_; ++v) if (owner_[v] == k && held_[v]) { Off(v); held_[v] = false; }
      }
      else if (a == 120 || a == 123) {
        PartOff(k);
        if (a == 120) for (int v = 0; v < voices_; ++v) if (owner_[v] == k) { voice_[v].Kill(); if (away_) away_->twin[v].Kill(); }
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
  if (source >= SRC_STEP_CV1 && source <= SRC_LFO4) return p.sequencer.sources()[source - SRC_STEP_CV1];
  if (source == SRC_WHEEL) return p.shared.wheel;
  if (source == SRC_PRESSURE) return p.shared.pressure;
  return p.count ? voice_[VoiceAt(p, std::max(0, p.last))].source(source) : 0;
}
// The depth of a line that moves what exists once: that of the step which plays, if it has its own.
float Engine::DepthOf(const Part& p, const MatrixPlan::Row& r) {
  for (int i = 0; i < p.live.count; ++i) if (IsLineDepth(p.live.at[i].param) && SlotOfDepth(p.live.at[i].param) == r.slot) return p.live.at[i].value;
  return r.depth;
}

// The depths of all lines that move what exists once, by slot, when lines open and close other lines.
void Engine::Depths(int k, float* depth) const {
  const Part& p = part_[k];
  const MatrixPlan& m = p.shared.matrix;
  for (int i = 0; i < m.num_shared + m.deep_shared; ++i) depth[m.shared[i].slot] = DepthOf(p, m.shared[i]);
  for (int i = m.num_shared; i < m.num_shared + m.deep_shared; ++i) {
    const MatrixPlan::Row& r = m.shared[i];
    float& d = depth[r.param];
    d += std::max(-1.0f, std::min(1.0f, depth[r.slot])) * Value(k, r.source);
  }
  for (int i = 0; i < m.num_shared; ++i) { float& d = depth[m.shared[i].slot]; d = std::max(-1.0f, std::min(1.0f, d)); }
}

static float InRange(int param, float v) {
  const ParamInfo& q = kParams[param];
  v = std::max(q.min, std::min(TopOf(param), v));
  return IsStepped(q.kind) && q.kind != K_ONOFF ? roundf(v) : v;
}

static bool IsVoices(int p) { return p < FX_DENSITY || p == VOICE_GLIDE || (p >= VEQ_LOW && p <= VEQ_HIGH) || (p >= VEQ_LOW_F && p <= VEQ_HIMID_Q) || (p >= OSC_A_RADIO && p != FRAME && p < LFO1_LEVEL) || (p >= MOD1_TYPE && p < LFO1_TYPE) || p == FILTER_DRY; }

void Engine::Move(int k) {
  Part& p = part_[k];
  for (int i = 0; i < p.live.count; ++i) {
    const int to = p.live.at[i].param;
    if (IsVoices(to) || !IsPartParam(to) || IsLineDepth(to)) continue;
    p.saved[p.num_saved++] = { short(to), p.params[to] };
    p.params[to] = p.live.at[i].value;
  }
  // The values of the steps are in range already.
  const MatrixPlan& m = p.shared.matrix;
  p.add = { 0, 0, 0, 0 };
  if (m.num_shared) {
    const float* const sequencer = p.sequencer.sources();
    const Voice* const voice = p.count ? &voice_[VoiceAt(p, std::max(0, p.last))] : nullptr;
    for (int i = 0; i < m.num_moved; ++i) {
      const int to = m.moved[i].param;
      p.saved[p.num_saved++] = { short(to), p.params[to] };      // put back in reverse, so a knob may be here twice
    }
    float depth[kNumSlots];
    if (m.deep_shared) Depths(k, depth);
    for (int i = 0; i < m.num_shared; ++i) {
      const MatrixPlan::Row& r = m.shared[i];
      if (r.param >= 0 && m.at[i] < 0) continue;                 // see MoveShared
      const int s = r.source;
      const float value = s >= SRC_STEP_CV1 && s <= SRC_LFO4 ? sequencer[s - SRC_STEP_CV1] : s == SRC_WHEEL ? p.shared.wheel : s == SRC_PRESSURE ? p.shared.pressure : voice ? voice->source(s) : 0;
      const float by = r.amount * (m.deep_shared ? depth[r.slot] : DepthOf(p, r)) * value;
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

// A step can have its own depth for a line of the matrix. Returns which lines do, and keeps the normal depths for afterwards.
uint32_t Engine::OwnDepths(const Locks& own, MatrixPlan* m, float* normal) {
  uint32_t which = 0;
  for (int i = 0; i < own.count; ++i) {
    if (!IsLineDepth(own.at[i].param)) continue;
    if (!which) for (int j = 0; j < m->rows + m->deep; ++j) normal[j] = m->row[j].depth;
    const int slot = SlotOfDepth(own.at[i].param);
    which |= 1u << slot;
    for (int j = 0; j < m->rows + m->deep; ++j) if (m->row[j].slot == slot) m->row[j].depth = own.at[i].value;
  }
  return which;
}

// Returns who plays SEED: -1 = nobody, otherwise 0 or 1.
int Engine::MoveShared(float* saved) {
  float* const q = part_[0].params;
  const int first = FX_DENSITY, count = EQ_ON - FX_DENSITY;
  std::copy(q + first, q + first + count, saved);
  std::copy(q + FX2_DENSITY, q + FX_INTO + 1, saved + count);
  const bool pressed = q[FX_SEED] > .5f, pressed2 = q[FX2_SEED] > .5f;
  int seed = -1, seed2 = -1; bool moved = false, moved2 = false;
  for (int k = 0; k < kNumParts; ++k) {
    const Locks& l = part_[k].live;
    for (int i = 0; i < l.count; ++i) if (!IsPartParam(l.at[i].param) && l.at[i].param != FX_SEED && l.at[i].param != FX2_SEED && l.at[i].param != FRAME) q[l.at[i].param] = l.at[i].value;
  }
  for (int k = 0; k < kNumParts; ++k) {
    const Part& p = part_[k];
    if (!p.count) continue;
    const MatrixPlan& m = p.shared.matrix;
    float depths[kNumSlots];
    if (m.deep_shared) Depths(k, depths);
    for (int i = 0; i < m.num_shared; ++i) {
      const MatrixPlan::Row& r = m.shared[i];
      const bool other = r.param >= FX2_DENSITY && r.param <= FX_INTO;
      if (!other && (r.param < first || r.param >= first + count)) continue;
      const float depth = m.deep_shared ? depths[r.slot] : DepthOf(p, r);
      if (depth == 0) continue;
      q[r.param] += r.amount * depth * Value(k, r.source); (other ? moved2 : moved) = true;
      if (r.param == FX_SEED && seed < 0) seed = 0;
      if (r.param == FX2_SEED && seed2 < 0) seed2 = 0;
    }
  }
  // ECHO: PITCH is in Hz, and something that moves it must not do it in steps.
  const auto Hertz = [q](int s) { return int(q[ToFx(s, FX_TYPE)]) == FX_WORN && int(q[ToFx(s, FX_PROGRAM)]) == worn::ECHOES ? std::max(-24.0f, std::min(24.0f, q[ToFx(s, FX_PITCH)])) : 99; };
  const float pitch = Hertz(0), pitch2 = Hertz(1);
  if (moved) for (int i = first; i < first + count; ++i) q[i] = InRange(i, q[i]);
  if (moved2) for (int i = FX2_DENSITY; i <= FX_INTO; ++i) q[i] = InRange(i, q[i]);
  if (seed2 == 0 && q[FX2_SEED] > .5f) seed2 = 1;
  q[FX2_SEED] = pressed2;
  if (pitch < 99) q[FX_PITCH] = pitch;
  if (pitch2 < 99) q[FX2_PITCH] = pitch2;
  if (seed == 0 && q[FX_SEED] > .5f) seed = 1;
  q[FX_SEED] = pressed;
  bool freeze = q[FX_FREEZE] > .5f;
  for (int k = 0; k < kNumParts; ++k) {
    // SEED on a step: pressed while its note lasts, and at rest in between. FREEZE: for the whole step, see above.
    if (part_[k].seed_left != 0) seed = std::max(seed, int(part_[k].seed_left > 0));
    if (part_[k].seed_left2 != 0) seed2 = std::max(seed2, int(part_[k].seed_left2 > 0));
  }
  q[FX_FREEZE] = freeze;
  buttons_ = (seed == 1) | freeze << 1 | (seed2 == 1) << 2 | (q[FX2_FREEZE] > .5f) << 3;
  seed2_ = seed2;
  return seed;
}

void Engine::Control() {
  const float* params = part_[0].params;
  if (away_) Travel();
  Route();
  ShareVoices();
  const double tempo = Own() ? params[SEQ_TEMPO] : host_bpm_, span = tempo / 60.0 * kBlock / kRate;
  const bool play = params[SEQ_PLAY] > .5f, run = play && (Own() || host_playing_);
  if (!play) own_beats_ = 0;
  const double beats = Own() && play ? own_beats_ : host_beats_;
  // Another pattern starts when that of part 1 has gone round.
  const int want = std::max(0, std::min(kNumPatterns - 1, int(params[PATTERN]) - 1));
  if (!run || want == now_) { now_ = next_ = want; change_ = 1e18; }
  else {
    const PartPattern& first = Playing(0, 0);
    const double round = first.length * DivBeats(first.rate);
    if (want != next_ || change_ > beats + round + 1e-6) { next_ = want; change_ = ceil(beats / round - 1e-6) * round; }
    if (beats >= change_ - 1e-6) { now_ = next_; change_ = 1e18; }
  }
  if (away_) TravelSteps();
  for (int s = 0; s < 2; ++s) { effects_[s].Tempo(float(tempo)); if (away_) away_->effects[s].Tempo(float(tempo)); }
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
    p.sequencer.Process(p.params, p.add, Playing(0, k), Playing(1, k), change_, run && p.count, run && p.count ? beats : free_beats_, span, keys, this);
    if (!p.sequencer.position()) { p.live.count = 0; p.seed_left = p.seed_left2 = 0; if (was) p.chain.Clear(Chain::SEQ, &p.out); }
    p.chain.Process(span, &p.out);
    if (p.seed_left > 0) p.seed_left = std::max(p.seed_left - span, 0.0) > 0 ? p.seed_left - span : -1;
    if (p.seed_left2 > 0) p.seed_left2 = std::max(p.seed_left2 - span, 0.0) > 0 ? p.seed_left2 - span : -1;
    for (int v = p.first; v < p.first + p.count; ++v) if (fired_[v] > 0 && (fired_[v] -= span) <= 0) Off(v);
    bool sounds = false;
    for (int i = 0; i < p.stack_size; ++i) sounds |= !IsKey(p.stack[i].id);
    p.sequencer.Sounds(sounds);
    RunLfos(k);
  }
  free_beats_ += span;
  for (int k = 0; k < kNumParts; ++k)
    for (int v = part_[k].first; v < part_[k].first + part_[k].count; ++v) if (!Active(v)) owner_[v] = k;
  run_ = run; span_ = span;
}

// One that is not a wave. S&H and SPRING can listen to any source: one of the voices is that of the note that started last.
float Engine::RunMotion(int k, int i, int type) {
  Part& p = part_[k];
  float q[kModStride];
  std::copy(p.params + LFO1_RATE + i * kModStride, p.params + LFO1_RATE + (i + 1) * kModStride, q);
  if (q[MOD1_CYCLE - MOD1_RATE] > .5f && p.restart) motion_[k][i].Restart();
  q[MOD1_CYCLE - MOD1_RATE] = 1;
  const int sync = int(q[MOD1_SYNC - MOD1_RATE]), from = int(p.params[LFO1_FROM + i * kMotionStride]);
  const double place = sync ? p.shared.beats / SyncBeats(sync) : 0;
  const bool hears = from > SRC_OFF && from < NUM_SLOT_SOURCES && from != SRC_LFO1 + i; const float heard = hears ? Value(k, from) : 0;
  return p.params[LFO1_LEVEL + i] * motion_[k][i].Process(type, q, MotionHz(type, q, p.shared.tempo), sync && p.shared.playing ? &place : nullptr, p.shared.playing, false, hears ? &heard : nullptr);
}

// The LFOs of a part run on all the time. With RESTART on they begin again with every note.
void Engine::RunLfos(int k) {
  Part& p = part_[k];
  if (!p.count) { p.restart = false; return; }
  float* const out = p.sequencer.lfos();
  for (int i = 0; i < kNumLfos; ++i) {
    if (const int type = int(p.params[LFO1_TYPE + i * kMotionStride])) { out[i] = RunMotion(k, i, type); continue; }
    float q[kModStride];
    std::copy(p.params + LFO1_RATE + i * kModStride, p.params + LFO1_RATE + (i + 1) * kModStride, q);
    const int cycle = MOD1_CYCLE - MOD1_RATE, sync = int(q[MOD1_SYNC - MOD1_RATE]);
    if (q[cycle] > .5f && p.restart) p.lfo[i].Init();
    q[cycle] = 1;
    const float beats = SyncBeats(sync), ramp = sync ? float(fmod(p.shared.beats, beats) / beats) : 0;
    out[i] = p.lfo[i].Process(q, ModHz(q, p.shared.tempo), sync && p.shared.playing ? &ramp : nullptr, false, false);
    if (p.params[LFO1_LEVEL + i] != 1) out[i] *= p.params[LFO1_LEVEL + i];
  }
  p.restart = false;
  if (away_ || int(p.params[VFX_TYPE]) == VFX_CLIMB) { float& at = p.shared.climb[0]; at += ClimbHz(p.params[VFX_MOVE]) / kControlRate; at -= floorf(at); }
  if (away_ || int(p.params[VFX_TYPE]) == VFX_VIBE) { float& at = p.shared.climb[1]; at += VibeHz(p.params[VFX_MOVE]) / kControlRate; at -= floorf(at); }
}

int Engine::MoveEffects() { return MoveShared(knobs_); }

void Engine::Done() {
  std::copy(knobs_, knobs_ + kFxKnobs, part_[0].params + FX_DENSITY);
  std::copy(knobs_ + kFxKnobs, knobs_ + kFxKnobs + kFx2Knobs, part_[0].params + FX2_DENSITY);
  for (int k = 0; k < kNumParts; ++k) Restore(k);
  for (int k = 0; k < kNumParts; ++k) part_[k].shared.beats += span_;
  if (run_ && Own()) own_beats_ += span_;
  if (host_playing_) host_beats_ += span_;
}

void Engine::Render(float* left, float* right) {
  const float* params = part_[0].params;
  Control();
  float bus[2][2][kBlock] = { { { 0 } } }; float *const fx_l = bus[0][0], *const fx_r = bus[0][1];
  std::fill(left, left + kBlock, 0.0f);
  std::fill(right, right + kBlock, 0.0f);
  Radios();
  for (int v = 0; v < voices_; ++v) {
    Part& p = part_[owner_[v]];
    if (!Active(v)) { voice_[v].IdleModulators(p.params, p.shared); if (away_) away_->twin[v].IdleModulators(p.params, p.shared); level_[v] = -1; continue; }
    ToAnalog x;
    float l[kBlock], r[kBlock];
    const Locks& own = !IsKey(key_[v]) ? lock_[v] : p.live;
    if (away_) RenderBoth(v, own, &x); else {
    float knob[kMaxLocks];
    for (int i = 0; i < own.count; ++i) if (IsVoices(own.at[i].param)) { knob[i] = p.params[own.at[i].param]; p.params[own.at[i].param] = own.at[i].value; }
    voice_[v].Own(params + VOICE1_PAN + v % kNumVoices * kOwnStride);
    float depth[kNumSlots];
    const uint32_t deep = OwnDepths(own, &p.shared.matrix, depth);
    voice_[v].OwnDepths(deep);
    voice_[v].Render(p.params, p.shared, &x);
    if (deep) for (int i = 0; i < p.shared.matrix.rows + p.shared.matrix.deep; ++i) p.shared.matrix.row[i].depth = depth[i];
    for (int i = 0; i < own.count; ++i) if (IsVoices(own.at[i].param)) p.params[own.at[i].param] = knob[i];
    }
    analog_[v].Process(x, l, r);
    const float gain = p.params[PART_MUTE] > .5f ? 0 : p.params[PART_LEVEL] * p.params[PART_LEVEL] * 1.5625f * (p.params[SOUND_LEVEL] == 0 ? 1 : powf(10, .75f * p.params[SOUND_LEVEL]));     // 80 % = unchanged
    if (level_[v] < 0) send_[v] = x.send;
    level_[v] = level_[v] < 0 ? gain : level_[v] + .02f * (gain - level_[v]);
    const float step = (x.send - send_[v]) / kBlock;
    if (!Simple(owner_[v])) { SendBoth(owner_[v], v, step, l, r, left, right, bus); continue; }
    for (int i = 0; i < kBlock; ++i) {
      send_[v] += step;
      const float sent = send_[v] * dry_[0], send = sent * .8f * level_[v], direct = (1.0f - sent) * .8f * level_[v];
      left[i] += direct * l[i]; right[i] += direct * r[i];
      fx_l[i] += send * l[i]; fx_r[i] += send * r[i];
    }
  }
  const int seed = MoveEffects();
  MoveWays();
  RunBoth(seed, bus, left, right);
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

// ---- FRAMES ----
void Engine::SetAway(Away* a) {
  if (a == away_) return;
  if (away_) {      // back to what is set
    const Away& old = *away_;
    away_ = nullptr;
    for (int k = 0; k < kNumParts; ++k) { std::copy(old.here[k], old.here[k] + NUM_PARAMS, part_[k].params); part_[k].planned = false; SetChain(k); }
  }
  dry_[0] = dry_[1] = 1; frame_ = std::max(0.0f, std::min(1.0f, part_[0].params[FRAME]));
  if (!a) return;
  for (int k = 0; k < kNumParts; ++k) { std::copy(part_[k].params, part_[k].params + NUM_PARAMS, a->here[k]); a->seen[k] = false; a->counts[k] = int(part_[k].params[VOICE_COUNT]); a->stamp[0][k] = a->stamp[1][k] = -1; a->kept[k].x = -1; }
  a->of[0] = a->of[1] = -1; a->frames.Begin(&a->there);
  away_ = a;      // what sounds now has no second inside yet. It gets one with the next note, and until then stands alone
}

// Where the instrument is, and everything outside the voices that goes with it. Before the sequencers, which see only the result.
void Engine::Travel() {
  Away& a = *away_;
  float x = part_[0].params[FRAME];
  for (int k = 0; k < kNumParts; ++k) {
    const MatrixPlan& m = part_[k].shared.matrix;
    if (!part_[k].planned || !part_[k].count) continue;
    float depth[kNumSlots]; bool have = false;
    for (int i = 0; i < m.num_shared; ++i) {
      if (m.shared[i].param != FRAME) continue;
      if (!have && m.deep_shared) { Depths(k, depth); have = true; }
      x += m.shared[i].amount * (have ? depth[m.shared[i].slot] : DepthOf(part_[k], m.shared[i])) * Value(k, m.shared[i].source);
    }
  }
  x = std::max(0.0f, std::min(1.0f, x));
  frame_ += .02f * (x - frame_);
  if (fabsf(x - frame_) < 1e-4f) frame_ = x;
  const unsigned changed = a.frames.Update(a.here[0], &bank_[0]);
  for (int k = 0; k < kNumParts; ++k) {
    Part& p = part_[k];
    if (changed >> k & 1) { a.kept[k].x = -1; a.stamp[0][k] = a.stamp[1][k] = -1; }
    if (changed) a.counts[k] = a.frames.Voices(k, frame_);
    if (!changed && a.seen[k] && a.x[k] == frame_) continue;
    a.counts[k] = a.frames.Voices(k, frame_);
    const float mode = p.params[VOICE_MODE], channel = p.params[PART_CHANNEL]; const bool held = a.seen[k] && p.mode >= 0 && (p.stack_size || p.num_keys);
    const float* const q = SidesOf(k, frame_).q[0];
    for (int i = 0; i < NUM_PARAMS; ++i) if (!StaysHere(i) && (IsPartParam(i) || !k)) p.params[i] = a.frames.OfVoices(i) ? q[i] : a.frames.Of(k, i, frame_);
    for (int i = 0; i < NUM_PARAMS; ++i) if (StaysHere(i) && i != VOICE_TOTAL && (IsPartParam(i) || !k)) p.params[i] = a.here[k][i];
    if (!k) p.params[VOICE_TOTAL] = a.frames.Of(0, VOICE_TOTAL, frame_);
    // What is held goes on, the next note plays the new way, and its key is let go where it was pressed.
    const bool waits = held && (mode != p.params[VOICE_MODE] || channel != p.params[PART_CHANNEL]);
    if (waits) { p.params[VOICE_MODE] = mode; p.params[PART_CHANNEL] = channel; }
    p.planned = false; SetChain(k);
    a.x[k] = frame_; a.seen[k] = true;
    if (waits) a.x[k] = -1;
  }
  for (int s = 0; s < 2; ++s) dry_[s] = a.frames.SameEffect(s) || a.frames.Together(s) ? 1 : std::min(1.0f, 5 * fabsf(frame_ - .5f));
}
// The steps, once it is known which pattern plays and which one is next.
void Engine::TravelSteps() {
  Away& a = *away_;
  const int of[2] = { now_, next_ };
  for (int n = 0; n < 2; ++n) for (int k = 0; k < kNumParts; ++k) {
    const PartPattern& here = pattern(of[n], k);
    const long stamp = a.frames.Stamp(k, frame_, here) * 64 + int(here.length * 4 + here.rate) % 64;
    const bool other = of[n] != a.of[n];
    if (stamp == a.stamp[n][k] && !other) continue;
    a.stamp[n][k] = stamp;
    PartPattern& to = Playing(n, k);
    // Which one-shots have fired: that goes by the place.
    if (other) { if (!n && a.of[0] >= 0) for (int i = 0; i < kMaxSteps; ++i) Used(pattern(a.of[0], k), i) = Used(to, i); for (int i = 0; i < kMaxSteps; ++i) Used(to, i) = Used(here, i); }
    a.frames.Pattern(k, frame_, here, &to);
    for (int i = 0; i < kMaxSteps; ++i) Used(to, i) &= to.step[i].bits >> kOnce;
  }
  a.of[0] = of[0]; a.of[1] = of[1];
}
const Engine::Away::Kept& Engine::SidesOf(int k, float x) {
  Away::Kept& kept = away_->kept[k];
  if (kept.x != x) { kept.x = x; kept.two = away_->frames.Sides(k, x, kept.q[0], kept.q[1]); for (int s = 0; s < 1 + kept.two; ++s) kept.plan[s].Make(kept.q[s]); }
  return kept;
}

// Where a voice is: its step says so, or its own modulation does.
float Engine::FrameOf(int v) const {
  const int mine = owner_[v]; const Locks& own = !IsKey(key_[v]) ? lock_[v] : part_[mine].live;
  for (int i = 0; i < own.count; ++i) if (own.at[i].param == FRAME) return own.at[i].value;
  float x = part_[0].params[FRAME]; bool moved = false;
  for (int k = 0; k < kNumParts; ++k) {
    const Part& p = part_[k]; const MatrixPlan& m = p.shared.matrix;
    if (!p.count) continue;
    float depth[kNumSlots]; bool have = false;
    for (int i = 0; i < m.num_shared; ++i) {
      if (m.shared[i].param != FRAME) continue;
      if (!have && m.deep_shared) { Depths(k, depth); have = true; }
      const int from = m.shared[i].source;
      x += m.shared[i].amount * (have ? depth[m.shared[i].slot] : DepthOf(p, m.shared[i])) * (k == mine && (from < SRC_STEP_CV1 || from > SRC_LFO4) ? voice_[v].source(from) : Value(k, from)); moved = true;
    }
  }
  return moved ? std::max(0.0f, std::min(1.0f, x)) : x;
}

void Engine::RenderBoth(int v, const Locks& own, ToAnalog* x) {
  Away& a = *away_; const int k = owner_[v];
  const float want = FrameOf(v);
  if (a.fresh[v]) a.at[v] = want; else a.at[v] += .02f * (want - a.at[v]);
  if (fabsf(a.at[v] - want) < 1e-4f) a.at[v] = want;
  const float at = a.at[v]; Away::Kept& kept = const_cast<Away::Kept&>(SidesOf(k, at)); const bool two = kept.two;
  ToAnalog y; float depth[kNumSlots], knob[kMaxLocks];
  a.shared = part_[k].shared;
  const int origin = a.origin[v] >= 0 && a.frames.Pitched(k, a.origin[v]) ? a.origin[v] : -1;
  if (origin >= 0) a.shared.bend += a.frames.Bent(origin, at);
  const bool fits = origin >= 0 && a.frames.tuning == Frames::IN_KEY && a.begun[v] > 0 && a.begun[v] < 1;
  for (int s = 0; s < 1 + two; ++s) {
    float* const q = kept.q[s];
    for (int i = 0; i < own.count; ++i) if (IsVoices(own.at[i].param)) { knob[i] = q[own.at[i].param]; q[own.at[i].param] = own.at[i].value; }
    a.shared.matrix = kept.plan[s];
    float was[3]; static const int kTunes[3] = { OSC_A_TUNE, OSC_B_TUNE, BODY_TUNE };
    if (fits) for (int i = 0; i < 3; ++i) { float& t = q[kTunes[i]]; was[i] = t; t += a.frames.InKey(a.pitch[v] + roundf(t), origin, a.begun[v]) - a.pitch[v] - roundf(t); }
    Voice& u = s ? a.twin[v] : voice_[v];
    u.Own(part_[0].params + VOICE1_PAN + v % kNumVoices * kOwnStride);
    u.OwnDepths(OwnDepths(own, &a.shared.matrix, depth));
    u.Render(q, a.shared, s ? &y : x);
    if (fits) for (int i = 0; i < 3; ++i) q[kTunes[i]] = was[i];
    for (int i = own.count; i--;) if (IsVoices(own.at[i].param)) q[own.at[i].param] = knob[i];
  }
  if (!two) { a.twin[v].Kill(); a.fresh[v] = a.fresh[v] ? a.fresh[v] - 1 : 0; return; }
  // One filter, one amplifier and one place for both insides. The amplifier opens as far as the louder one needs, and the other is turned down before the converter.
  const float w[2] = { cosf(1.5707963f * at), sinf(1.5707963f * at) }, g[2] = { hypotf(x->left, x->right), hypotf(y.left, y.right) }, top = std::max(g[0], g[1]);
  const float e[2] = { w[0] * w[0] * g[0] * g[0], w[1] * w[1] * g[1] * g[1] }, all = e[0] + e[1], lean = all > 1e-9f ? e[1] / all : at;
  a.lean[v] += (a.fresh[v] ? 1 : .05f) * (lean - a.lean[v]); if (at <= 0) a.lean[v] = 0; if (at >= 1) a.lean[v] = 1;
  float r[2], step[2];
  for (int s = 0; s < 2; ++s) { const float to = w[s] * (top > 1e-6f ? g[s] / top : 1); if (a.fresh[v] == 2) a.ratio[s][v] = to; r[s] = a.ratio[s][v]; step[s] = (to - r[s]) / kBlock; a.ratio[s][v] = to; }
  const float z = a.lean[v];
  for (int i = 0; i < kBlock; ++i) {
    r[0] += step[0]; r[1] += step[1];
    x->audio[i] = r[0] * x->audio[i] + r[1] * y.audio[i];
    x->post[i] += z * (y.post[i] - x->post[i]);
  }
  float l = 0, q = 0;
  if (top > 1e-6f) { const float m = g[0] > 1e-6f ? (1 - z) / g[0] : 0, n2 = g[1] > 1e-6f ? z / g[1] : 0; l = m * x->left + n2 * y.left; q = m * x->right + n2 * y.right; const float n = hypotf(l, q); if (n > 1e-6f) { l *= top / n; q *= top / n; } }
  x->left = l; x->right = q;
  x->cutoff = x->cutoff * powf(y.cutoff / x->cutoff, z);
  x->resonance += z * (y.resonance - x->resonance); x->drive += z * (y.drive - x->drive); x->fold += z * (y.fold - x->fold); x->mode += z * (y.mode - x->mode); x->dry += z * (y.dry - x->dry);
  x->send += at * (y.send - x->send);
  if (a.fresh[v]) --a.fresh[v];
}

int Engine::SoundingMask() const {
  int m = 0;
  for (int v = 0; v < voices_; ++v) if (Active(v)) m |= 1 << v % kNumVoices;
  return m;
}

int Engine::Sounding() const {
  int n = 0;
  for (int v = 0; v < voices_; ++v) n += Active(v);
  return n;
}

}  // namespace xxl
