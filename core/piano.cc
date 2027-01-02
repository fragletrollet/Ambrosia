#include "core/piano.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "core/reader.h"

namespace xxl {

// ---- the tape ----
// Wow: the reels, once in two seconds or so, and a slow wandering. Flutter: the capstan, six to eleven times a second.
void Tape::Init(uint32_t seed) { memset(this, 0, sizeof(*this)); seed_ = seed; }
void Tape::Process() {
  const float dt = kBlock / 48000.0f;
  at_ += dt / .45f;
  if (at_ >= 1) { at_ -= 1; from_ = to_; to_ = .6f * (Noise() + Noise() + Noise()); }      // about a normal distribution
  const float u = at_ * at_ * (3 - 2 * at_), wow = from_ + u * (to_ - from_);
  reel_ += .55f * dt; if (reel_ >= 1) reel_ -= 1;
  flutter_[0] += 6.3f * dt; if (flutter_[0] >= 1) flutter_[0] -= 1;
  flutter_[1] += 10.7f * dt; if (flutter_[1] >= 1) flutter_[1] -= 1;
  shake_ += .02f * (Noise() - shake_);
  bend_ = .68f * (wow + .6f * sinf(6.2831853f * reel_)) + .09f * sinf(6.2831853f * flutter_[0] + 2 * wow) + .035f * sinf(6.2831853f * flutter_[1]) + .5f * shake_;
  if (Noise() > .9985f) { const float n = fabsf(Noise()); dip_to_ = n > .55f ? n : 0; }      // about three times a second it may change
  dip_ += .012f * (dip_to_ - dip_);
}

// ---- a note ----
enum { kFade = 240 };
void Piano::Init(uint32_t seed) { memset(this, 0, sizeof(*this)); ReaderStartup(); seed_ = seed; step_ = old_step_ = 1; }
void Piano::Reset() { now_.note = old_.note = nullptr; fade_ = 0; knock_[0].note = knock_[1].note = nullptr; gate_ = false; late_ = 0; low_ = hiss_ = rumble_ = loss_ = bump_[0] = bump_[1] = 0; }

float Piano::Read(Head* h, double step) {
  if (!h->note) return 0;
  if (h->at >= h->note->length) { h->note = nullptr; return 0; }
  const float x = ReadAt({ h->note->data, h->note->length, { h->note->small[0], h->note->small[1] } }, h->at, step, false);
  h->at += step;
  return x;
}

void Piano::Process(const PianoSet* set, const Tape* tape, const PianoKnobs& k, float* out) {
  if (set != set_) { now_.note = old_.note = nullptr; knock_[0].note = knock_[1].note = nullptr; set_ = set; }
  const PianoSet::One* const one = set ? &set->piano[k.kind == PIANO_UPRIGHT] : nullptr;
  const bool drums = k.kind == PIANO_DRUMS;
  if (!one || !one->count) { std::fill(out, out + kBlock, 0.0f); gate_ = k.gate; return; }
  const bool taped = k.kind == PIANO_TAPE;
  const float age = taped ? .15f + .85f * k.age : .8f * k.age, much = age * sqrtf(age);
  // Printed on tape higher, and played back slower: the attack takes longer, the note dies away later, and the whole piano is
  // larger than any piano. The older the tape, the further down. A half step at a time, so that turning the knob bends nothing.
  const float down = taped ? floorf(3 + 6 * k.age + .5f) : 0;
  bool strike = false;
  if (k.strike) { late_ = 1 + int(much * fabsf(Noise()) * (taped ? 320 : 160)); }      // in blocks: with the oldest tape as much as 80 ms
  if (late_ && !--late_) strike = true;
  if (strike) {
    const float want = k.note + down;
    const PianoSet::Note* best = &one->at[0];
    if (drums) {      // another take each time
      key_ = int(lrintf(k.key)); const PianoSet::Drum& d = set->drum[((key_ % 12) + 12) % 12];
      best = &d.at[std::max(0, std::min(d.layers - 1, int(k.velocity * d.layers)))][count_ & 1];
    } else for (int i = 1; i < one->count; ++i) if (fabsf(one->at[i].key - want) < fabsf(best->key - want)) best = &one->at[i];
    old_ = now_; old_step_ = step_; fade_ = old_.note ? int(kFade) : 0;
    now_ = { best, 0 };
    sag_ = Noise(); age_of_note_ = 0;
    old_ring_ = ring_; ring_ = 1;
    if (!drums) knock_[0] = { &set->wood[count_ & 3], 0, .6f + .4f * fabsf(Noise()) };
    ++count_;
  } else if (gate_ && !k.gate && !drums) knock_[1] = { &set->wood[4 + (count_ & 3)], 0, .5f + .3f * fabsf(Noise()) };
  gate_ = k.gate;
  // The motor feels every note: it starts low and comes up, no two alike, and then it tires. On top of that the wow of the machine.
  age_of_note_ += kBlock / 48000.0f;
  const float bend = tape ? much * (tape->bend() - (.35f + .25f * sag_) * expf(-age_of_note_ * 7) + .12f * sag_ - .3f * (1 - expf(-age_of_note_ * .35f))) : 0;
  const double before = step_;
  if (now_.note) step_ = exp2(std::max(-60.0, std::min(48.0, double(k.pitch) - (drums ? key_ - 12 * (floorf(key_ / 12.0f) - 5) : now_.note->key) + bend)) * (1 / 12.0));
  // The felt lets through more when the key goes down faster, as on a real one. Never below the tone itself.
  const double came = strike || !now_.note ? step_ : before, turn = (step_ - came) * (1.0 / kBlock);      // no stairs in the pitch
  const float middle = drums ? 9000.0f : taped ? 1100.0f : k.kind == PIANO_UPRIGHT ? 1000.0f : 1300.0f;
  const float hz = std::min(16000.0f, std::max(middle * exp2f(5 * (k.tone - .5f) + (k.velocity - .75f)), 1.2f * 440 * exp2f((k.pitch - 69) / 12)));
  const float tone = 1 - expf(-6.2831853f / 48000 * hz), from = strike || tone_ == 0 ? tone : tone_, old_age = strike ? much : age_;
  tone_ = tone; age_ = much;
  const float drive = 1 + 5 * much + (taped ? 1 : 0), dip = tape ? tape->dip() : 0, bias = .25f, zero = tanhf(bias), slow = taped ? exp2f(-down / 12 + bend / 12) : 1, wood = k.wood * k.wood * 2;
  // What belongs to the print sinks with the speed: the treble it has lost, and the bump of the head in the bass.
  const float loss = 1 - expf(-6.2831853f / 48000 * slow * (9000 - 5500 * age)), bump = 6.2831853f / 48000 * 95 * slow;
  // A hand on the skin: left, the drum is gone after a twentieth of a second.
  const float damp = drums && k.wood < .99f ? expf(-1 / (48000 * .03f * exp2f(6 * k.wood))) : 1;
  for (int i = 0; i < kBlock; ++i) {
    const float w = (i + 1) * (1.0f / kBlock);
    float x = Read(&now_, came + turn * (i + 1));
    if (drums) { x *= ring_; ring_ *= damp; }
    if (fade_) { x += Read(&old_, old_step_) * fade_ * (1.0f / kFade) * (drums ? old_ring_ : 1); if (!--fade_) old_.note = nullptr; }
    if (drums) x *= .62f;
    low_ += (from + w * (tone - from)) * (x - low_);
    float y = low_;
    for (Knock& q : knock_) if (q.note) { y += wood * q.level * q.note->data[q.at] * (1 / 32768.0f); if (++q.at >= q.note->length) q.note = nullptr; }
    const float a = old_age + w * (much - old_age);
    if (a > 0) {
      const float bent = (tanhf(y * drive + bias) - zero) / (drive * (1 - zero * zero));
      y += std::min(1.0f, 8 * a) * (bent - y);
      loss_ += loss * (y - loss_);
      bump_[0] += bump * (loss_ - bump_[1] - .8f * bump_[0]); bump_[1] += bump * bump_[0];      // a resonance, its band pass added
      y += std::min(1.0f, 4 * a) * (loss_ + .45f * bump_[0] - y);
      y *= 1 - .4f * age * dip * dip;
      const float n = Noise();      // printed with the sound: slowed down with it, so the hiss is lower too
      hiss_ += .6f * slow * (n - hiss_); rumble_ += .012f * (n - rumble_);
      y += a * (.030f * hiss_ + .06f * rumble_);
    }
    out[i] = 1.8f * y;
  }
}

}  // namespace xxl
