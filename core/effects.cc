#include "core/effects.h"

#include <algorithm>
#include <cmath>
#include <cstring>

static_assert(sizeof(beads::Item<beads::RESOLUTION_12_BIT, 2>) == 3 && sizeof(beads::Item<beads::RESOLUTION_12_BIT, 1>) == 3,
              "12-bit samples must be packed, or the delay writes outside its memory");

namespace xxl {

void Effects::Init(bool empty) {
  uint8_t* b[3];
  for (int i = 0; i < 3; ++i) { memory_[i].assign(320 * 1024, 0); b[i] = memory_[i].data(); }
  reverb_.assign(32768, 0);
  processor_.Init(b, reverb_.data());
  now_ = empty ? &wire_ : nullptr; leaving_ = 0;
  quality_ = -1; fade_ = 0; seed_ = false; locked_ = true; held_ = 0;
  Configure(0);
  if (empty) fade_ = 0;
}

void Effects::Configure(int quality) {
  using beads::Processor;
  static const Processor::Media media[4] = { Processor::MEDIA_DIGITAL, Processor::MEDIA_VINTAGE_DIGITAL,
      Processor::MEDIA_CLEAN_TAPE, Processor::MEDIA_DIRTY_TAPE };
  quality_ = quality;
  processor_.Configure(media[quality], false);
  in_.Init(48000.0, processor_.sample_rate());
  out_.Init(processor_.sample_rate(), 48000.0);
  float zero[48] = { 0 };
  out_.Push(zero, zero, 12);      // head start, so that every block can be filled
  fade_ = 480;
}

Effect* Effects::Pick(const float* p) {
  const int type = int(p[FX_TYPE] + .5f);
  if (type == FX_SPRINGS) return &springs_;
  if (type == FX_WORN) return worn_.at(worn::Group(p));
  if (type != FX_ODDCOAST) return nullptr;
  switch (int(p[FX_PROGRAM] + .5f)) {
    case FX_VOID: return spaces_.at(space::VOID);
    case FX_FOSSIL: return spaces_.at(space::FOSSIL);
    case FX_GONG: return spaces_.at(space::GONG);
    case FX_VELVET: return halls_.at(lush::VELVET);
    case FX_DAWN: return halls_.at(lush::DAWN);
    case FX_UNDERTOW: return halls_.at(lush::UNDERTOW);
    case FX_WILT: return halls_.at(lush::WILT);
    case FX_MIST: return &mist_;
    case FX_SILT: return &silt_;
    case FX_EMPTY: return &wire_;
    default: return &rewind_;
  }
}

void Effects::Process(const float* p, int played, float* l, float* r, int size) {
  Effect* const want = Pick(p);
  if (want != now_ && !leaving_) leaving_ = 480;
  if (now_) now_->Process(p, played, l, r, size); else Grains(p, played, l, r, size);
  if (fade_) {
    for (int k = 0; k < size && fade_; ++k, --fade_) { const float g = 1.0f - fade_ / 480.0f; l[k] *= g; r[k] *= g; }
  }
  if (!leaving_) return;
  for (int k = 0; k < size; ++k) { if (leaving_) --leaving_; const float g = leaving_ / 480.0f; l[k] *= g; r[k] *= g; }
  if (leaving_) return;
  if (want) want->Reset(); else Init();              // each starts empty. Init also sets now_ and leaving_
  now_ = want; fade_ = 480;
}

void Effects::Grains(const float* p, int played, float* l, float* r, int size) {
  const int quality = std::max(0, std::min(3, int(p[FX_QUALITY] + .5f)));
  if (quality != quality_) Configure(quality);
  in_.Push(l, r, size);

  beads::Parameters q;
  memset(&q, 0, sizeof(q));
  q.time.base = p[FX_TIME]; q.time.attenuverter = p[FX_TIME_RND];
  q.size.base = p[FX_SIZE]; q.size.attenuverter = p[FX_SIZE_RND];
  q.shape.base = p[FX_SHAPE]; q.shape.attenuverter = p[FX_SHAPE_RND];
  q.pitch.base = roundf(p[FX_PITCH]); q.pitch.attenuverter = p[FX_PITCH_RND];
  q.monophonic_mode = false;
  beads::Processor::MixParameters m;
  m.feedback = p[FX_FEEDBACK];
  m.dry_wet = p[FX_DRYWET];
  m.reverb_amount = p[FX_REVERB];
  m.output_gate = false;
  beads::ModulatedParameter d;
  d.base = p[FX_DENSITY]; d.cv = 0;
  // SEED as on Beads. At first the effect runs by itself (locked). A press ends that: grains play while SEED is held, and
  // in the delay two presses or more set the time. Held for 1.5 seconds it runs by itself again.
  const bool seed = p[FX_SEED] > .5f;
  if (seed && !seed_) { locked_ = false; held_ = 0; }
  seed_ = seed;
  if (seed && !locked_ && (held_ += size) >= 72000) locked_ = true;
  // Played by a sequencer the grains always wait for it. When it stops, they go on as the button was left.
  const beads::SeedButtonState button = played >= 0 ? (seed || played ? beads::SEED_BUTTON_STATE_ON : beads::SEED_BUTTON_STATE_OFF) : locked_ ? beads::SEED_BUTTON_STATE_LOCKED : seed ? beads::SEED_BUTTON_STATE_ON : beads::SEED_BUTTON_STATE_OFF;

  // Beads works on blocks of 4 samples at its own rate.
  float a[4], b[4];
  while (in_.Ready() >= 4) {
    in_.Pull(a, b, 4);
    beads::FloatFrame i[4], o[4];
    bool freeze[4];
    for (int k = 0; k < 4; ++k) { i[k].l = a[k]; i[k].r = b[k]; freeze[k] = p[FX_FREEZE] > .5f; }
    processor_.Process(button, NULL, freeze, d, q, m, i, o, 4);
    for (int k = 0; k < 4; ++k) { a[k] = o[k].l; b[k] = o[k].r; }
    out_.Push(a, b, 4);
  }
  const int got = out_.Pull(l, r, size);
  std::fill(l + got, l + size, 0.0f);
  std::fill(r + got, r + size, 0.0f);
}

}  // namespace xxl
