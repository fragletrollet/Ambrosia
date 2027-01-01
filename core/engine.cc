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
    owner_[i] = 0; key_[i] = -1; held_[i] = false; age_[i] = 0; level_[i] = 1;
  }
  for (int k = 0; k < kNumParts; ++k) {
    Part& p = part_[k];
    memset(&p.shared, 0, sizeof(p.shared)); p.planned = false;
    p.shared.tempo = 120;
    p.stack_size = p.num_keys = 0; p.newest = p.last_note = -1; p.pedal = false; p.mode = -1; p.last = -1;
    p.sequencer.Init(k);
  }
  effects_->Init();
  eq_.Init(kRate);
  clock_ = 0; volume_ = 0; last_key_ = 0;
  host_ = host_playing_ = false; host_bpm_ = 120; host_beats_ = own_beats_ = 0;
  ShareVoices();
}

void Engine::Set(int i, float v) {
  int part, p;
  if (i < 0 || i >= kNumHost) return;
  FromHost(i, &part, &p);
  part_[part].params[p] = v;
  if (p >= SLOT1_SRC) part_[part].planned = false;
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

int Engine::SeqOn(int k, int offset, int key, float pitch, float velocity) {
  // Snare and hat play the next two parts, if those have voices. Otherwise all three stay here.
  if (offset && k + offset < kNumParts && part_[k + offset].count) {
    k += offset;
    pitch = part_[k].params[SEQ_ROOT];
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
  if (!steers) NoteOn(k, note, float(note), velocity);
}

void Engine::KeyUp(int k, int note) {
  Part& p = part_[k];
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

void Engine::Render(float* left, float* right) {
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
    p.sequencer.Process(p.params, run && p.count, beats, span, p.num_keys, p.newest, this);
  }
  float fx_l[kBlock] = { 0 }, fx_r[kBlock] = { 0 };
  std::fill(left, left + kBlock, 0.0f);
  std::fill(right, right + kBlock, 0.0f);
  for (int k = 0; k < kNumParts; ++k)
    for (int v = part_[k].first; v < part_[k].first + part_[k].count; ++v) if (!voice_[v].active()) owner_[v] = k;
  for (int v = 0; v < kNumVoices; ++v) {
    const Part& p = part_[owner_[v]];
    if (!voice_[v].active()) { voice_[v].IdleModulators(p.params, p.shared); level_[v] = -1; continue; }
    ToAnalog x;
    float l[kBlock], r[kBlock];
    voice_[v].Render(p.params, p.shared, &x);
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
  effects_->Process(params, fx_l, fx_r, kBlock);
  for (int i = 0; i < kBlock; ++i) { left[i] += fx_l[i]; right[i] += fx_r[i]; }
  eq_.Process(params, left, right, kBlock);
  const float target = params[VOLUME] * params[VOLUME] * 2.0f;
  for (int i = 0; i < kBlock; ++i) {
    volume_ += .002f * (target - volume_);
    for (float* o : { left + i, right + i }) {     // rounds off above -2 dB instead of cutting
      const float x = *o * volume_, a = fabsf(x);
      *o = a < .8f ? x : (x < 0 ? -1.0f : 1.0f) * (.8f + .2f * (1.0f - expf((.8f - a) / .2f)));
    }
  }
  for (int k = 0; k < kNumParts; ++k) part_[k].shared.beats += span;
  if (run && Own()) own_beats_ += span;
  if (host_playing_) host_beats_ += span;
}

int Engine::SoundingMask() const {
  int m = 0;
  for (int v = 0; v < kNumVoices; ++v) if (voice_[v].active()) m |= 1 << v;
  return m;
}

}  // namespace xxl
