#include "core/chain.h"

#include <algorithm>
#include <cmath>

#include "core/params.h"
#include "core/random_lines.h"
#include "core/voice.h"

namespace xxl {

static const double kTogether = .02 * kRate / kBlock;      // 20 ms in blocks
static const float kReach = 24;                            // semitones either way, with RANDOM at the top

int Bend(int branch, float drawn, float reach, float root, int scale, float* pitch, float* velocity) {
  switch (branch) {
    case B_REST: return 0;
    case B_UP: *pitch += 12; break;
    case B_DOWN: *pitch -= 12; break;
    case B_FIFTH: *pitch += 7; break;
    case B_FIFTH_DOWN: *pitch -= 7; break;
    case B_ACCENT: *velocity = 1; break;
    case B_SOFT: *velocity *= .4f; break;
    case B_RANDOM: *pitch = RandomLines::ToScale(*pitch + drawn * reach, root, scale); break;
    case B_ROLL2: return 2;
    case B_ROLL3: return 3;
    case B_ROLL4: return 4;
  }
  return 1;
}

static uint32_t Random(uint32_t* s) { *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5; return *s; }

void Chain::Init(uint32_t seed) {
  seed_ = seed ? seed : 1;
  for (Entry& e : entry_) e = Entry();
  for (Loop& l : loop_) { for (uint32_t& p : l.place) p = Random(&seed_); l.now = l.place[0]; l.count = 0; l.spread = l.bias = .5f; }
  since_key_ = 1e9; in_chord_ = in_step_ = dropped_ = 0; places_ = 0;
}

// Every place of the loop is one number. All that is random about its notes is worked out from it, so it comes back together.
float Chain::Uniform(uint32_t place, int n) {
  uint32_t h = place * 2654435761u + uint32_t(n + 1) * 0x85ebca6bu;
  h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; h ^= h >> 15;
  return float(h >> 8) / 16777216.0f;
}
float Chain::value(From from, int n) const { const Loop& l = loop_[from]; return 2 * RandomLines::Draw(Uniform(l.now, n), l.spread, l.bias) - 1; }

// DEJA VU as on Marbles: towards the middle old places come back more and more often, in the middle they all do,
// and above it they come back in any order.
void Chain::Next(Loop* l, const ChainKnobs& k) {
  const int length = std::max(1, std::min(16, k.loop));
  auto Die = [&] { return float(Random(&seed_) >> 8) / 16777216.0f; };
  const float again = k.deja_vu;
  l->count = (l->count + 1) % length;
  if (again > .53f && Die() < (again - .5f) * 2) l->now = l->place[int(Die() * length)];
  else {
    if (again < .47f && Die() >= again * 2) l->place[l->count] = Random(&seed_);
    l->now = l->place[l->count];
  }
  l->spread = k.spread; l->bias = k.bias;
}

void Chain::Step(const ChainKnobs& k) { Next(&loop_[SEQ], k); in_step_ = 0; }

long Chain::Arrive(const ChainKnobs& k) {
  if (since_key_ >= kTogether) { Next(&loop_[KEYS], k); in_chord_ = 0; since_key_ = 0; ++places_; }
  return places_ - 1;
}
void Chain::Key(const ChainKnobs& k, int id, float pitch, float velocity, double size, double length, int tag, ChainSink* sink) {
  // A key cannot come before it is played.
  const double wait = k.timing > 0 ? .5 * size * k.timing * Uniform(loop_[KEYS].now, 1) : 0;
  Add(k, KEYS, in_chord_++, id, pitch, velocity, size, wait, length, tag, sink);
}

void Chain::Note(const ChainKnobs& k, int id, float pitch, float velocity, double size, double early, double length, int tag, ChainSink* sink) {
  const double shift = k.timing > 0 ? .5 * size * k.timing * (2 * Uniform(loop_[SEQ].now, 1) - 1) : 0;
  Add(k, SEQ, in_step_++, id, pitch, velocity, size, std::max(0.0, early + shift), length, tag, sink);
}

void Chain::Add(const ChainKnobs& k, From from, int n, int id, float pitch, float velocity, double size, double wait, double length, int tag, ChainSink* sink) {
  int hits = 1;
  const uint32_t place = loop_[from].now;
  auto Shaped = [&](int i) { return 2 * RandomLines::Draw(Uniform(place, i), k.spread, k.bias) - 1; };
  const int at = 8 * (n + 1);                        // the draws of this note of the chord
  if (k.chance < 1 && Uniform(place, at) >= k.chance) hits = Bend(k.otherwise, Shaped(at + 1), 12, float(k.root), k.scale, &pitch, &velocity);
  if (!hits) return;
  const float before = pitch;
  if (k.random > 0) {
    const float reach = k.random * kReach;
    pitch = RandomLines::Nearest(pitch, reach * Shaped(at + 2), reach, float(k.root), k.scale, k.notes);
  }
  if (k.velocity > 0) velocity = std::max(.01f, std::min(1.0f, velocity + k.velocity * Shaped(at + 3)));
  if (k.length > 0 && length > 0) length *= exp2(2 * k.length * Shaped(at + 4));
  pitch = std::max(0.0f, std::min(127.0f, pitch));
  // Room for it: a free entry, or else the oldest one that sounds.
  Entry* const first = entry_ + from * kSize;
  Entry* e = nullptr;
  for (Entry* i = first; i < first + kSize && !e; ++i) if (i->state == FREE) e = i;
  if (!e) {
    for (Entry* i = first; i < first + kSize; ++i) if (i->state == SOUNDING && (!e || i->age > e->age)) e = i;
    ++dropped_;
    if (!e) return;
    End(e, sink);
  }
  *e = Entry();
  e->state = WAITING; e->from = from; e->in = e->out = id; e->tag = tag;
  e->pitch = pitch; e->velocity = velocity; e->random = Shaped(at + 5);
  e->wait = e->late = wait; e->left = length > 0 ? length : -1; e->tied = length < 0; e->moved = pitch != before;
  if (hits > 1) {                                    // the repeats share the time of the note
    e->roll = hits - 1; e->gap = e->roll_left = size / hits; e->tied = false;
    e->sound = e->hush = from == SEQ || length > 0 ? e->gap * (length > 0 ? std::min(.8, length / size) : .8) : 1e9;      // a key that is held keeps its repeats connected
    if (length) e->left = e->roll * e->gap + e->sound;
  }
  if (wait <= 0) Start(e, sink);
}

bool Chain::Shared(const Entry& e) const {
  const Entry* const first = entry_ + e.from * kSize;
  for (const Entry* i = first; i < first + kSize; ++i) if (i != &e && i->state == SOUNDING && i->out == e.out) return true;
  return false;
}

void Chain::Start(Entry* e, ChainSink* sink) {
  Entry* const first = entry_ + e->from * kSize;
  e->state = SOUNDING; e->wait = 0; e->age = 0;
  bool play = true, taken = false;
  // The same pitch has one voice, if it is a tie that goes on or if RANDOM has brought the two together.
  for (Entry* i = first; i < first + kSize && !taken; ++i) {
    if (i == e || i->state != SOUNDING || i->pitch != e->pitch || !(i->tied || (i->in != e->in && (i->moved || e->moved)))) continue;
    e->out = i->out; taken = true;
    if (i->tied) { i->state = FREE; play = false; }                // a tie goes on
    else if (i->age < 1.0) play = false;        // two notes of a chord that met
  }
  for (Entry* i = first; i < first + kSize; ++i) {
    if (i == e || i->state != SOUNDING || i->tied) continue;
    if (i->in == e->in && i->out != e->out) { if (taken) End(i, sink); }      // the same key again, on another voice now
    else if (i->in == e->in) i->state = FREE;                                 // and on the same voice, which starts again
  }
  // Its number is in use for another pitch.
  if (!taken) for (Entry* i = first; i < first + kSize; ++i) if (i != e && i->state == SOUNDING && i->out == e->out) e->out = -1;
  if (e->out < 0) {
    for (int n = 0; n < 2 * kSize && e->out < 0; ++n) {
      const int id = kExtraId + n + e->from * 2 * kSize;
      bool used = false;
      for (Entry* i = first; i < first + kSize; ++i) used |= i != e && i->state == SOUNDING && i->out == id;
      if (!used) e->out = id;
    }
  }
  bool slide = false;
  for (Entry* i = first; i < first + kSize; ++i) slide |= i != e && i->state == SOUNDING && i->tied && i->age > 1.0;
  if (play) sink->ChainOn(e->out, e->pitch, e->velocity, e->random, e->tag, slide);
  // The new note first, then the end of the tie: that is legato.
  if (e->from == SEQ) for (Entry* i = first; i < first + kSize; ++i) if (i != e && i->state == SOUNDING && i->tied && i->age > 1.0) End(i, sink);
}

void Chain::End(Entry* e, ChainSink* sink) {
  const bool sounding = e->state == SOUNDING && !e->quiet && !Shared(*e);
  e->state = FREE;
  if (sounding) sink->ChainOff(e->out);
}

void Chain::Release(From from, int id, ChainSink* sink) {
  for (int i = from * kSize; i < (from + 1) * kSize; ++i) {
    Entry& e = entry_[i];
    if (e.state == FREE || e.in != id || e.released) continue;
    e.released = true; e.roll = 0; e.left = e.late;        // as much later as it came
    if (e.state == SOUNDING && e.left <= 0) End(&e, sink);
  }
}

void Chain::Untie(double wait, ChainSink* sink) {
  for (int i = 0; i < kSize; ++i) {
    Entry& e = entry_[i];
    if (e.state != FREE && e.tied) { e.tied = false; e.left = e.state == WAITING ? std::max(wait, e.wait) : wait; if (e.state == SOUNDING && wait <= 0) End(&e, sink); }
  }
}

void Chain::Clear(From from, ChainSink* sink) { for (int i = 0; i < kSize; ++i) if (entry_[from * kSize + i].state != FREE) End(&entry_[from * kSize + i], sink); }

void Chain::Process(double span, ChainSink* sink) {
  since_key_ += 1;
  // First what ends, so that a note that follows at once is a new one.
  for (Entry& e : entry_) {
    if (e.state == FREE) continue;
    if (e.state == SOUNDING) e.age += 1;
    const bool counts = e.released || (e.state == SOUNDING && e.left >= 0 && !e.tied);
    if (counts && (e.left -= span) <= 1e-9 && e.state == SOUNDING) End(&e, sink);
  }
  for (Entry& e : entry_) {
    if (e.state == WAITING && (e.wait -= span) <= 1e-9) { Start(&e, sink); continue; }
    if (e.state != SOUNDING || !e.roll) continue;
    if ((e.hush -= span) <= 1e-9 && !e.quiet) { e.quiet = true; if (!Shared(e)) sink->ChainOff(e.out); }
    if ((e.roll_left -= span) > 1e-9) continue;
    --e.roll; e.roll_left += e.gap; e.hush = e.sound; e.quiet = false;
    sink->ChainOn(e.out, e.pitch, e.velocity * .85f, e.random, e.tag, false);
  }
}

}  // namespace xxl
