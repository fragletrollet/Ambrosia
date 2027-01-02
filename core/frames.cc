#include "core/frames.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "core/motion.h"
#include "core/piano.h"
#include "core/preset_file.h"
#include "core/presets.h"

namespace xxl {

namespace {
// The modulation inputs with a cable of their own: where from, and how much.
const short kCables[][2] = {
  { OSC_A_TIMBRE_SRC, OSC_A_TIMBRE_MOD }, { OSC_A_FM_SRC, OSC_A_FM }, { OSC_A_MORPH_SRC, OSC_A_MORPH_MOD },
  { OSC_B_TIMBRE_SRC, OSC_B_TIMBRE_MOD }, { OSC_B_FM_SRC, OSC_B_FM }, { OSC_B_MORPH_SRC, OSC_B_MORPH_MOD },
  { MUL_A_SRC, MUL_A_MOD }, { MUL_B_SRC, MUL_B_MOD }, { MUL_AB_SRC, MUL_AB_MOD }, { MUL_POST_SRC, MUL_POST_MOD },
  { FILTER_ENV_SRC, FILTER_ENV }, { FILTER_MOD_SRC, FILTER_MOD }, { AMP_ENV_SRC, AMP_ENV }, { AMP_MOD_SRC, AMP_MOD }, { AMP_PAN_SRC, AMP_PAN_MOD } };

struct Row { int slot, from, to, param; float depth; };
int Rows(const float* q, Row* r) {
  int n = 0;
  for (int i = 0; i < kNumSlots; ++i) {
    const float* s = q + SlotParam(i);
    if (int(s[0]) > SRC_OFF && int(s[1]) > 0 && int(s[1]) < kNumDestinations) r[n++] = { i, int(s[0]), int(s[1]), kDestinations[int(s[1])].param, s[2] };
  }
  return n;
}
// Is this knob ever up: by itself, by the matrix or by a step.
bool Open(const float* q, const bool* steps, int p) {
  if (q[p] != 0 || steps[p]) return true;
  Row r[kNumSlots]; const int n = Rows(q, r);
  for (int i = 0; i < n; ++i) if (r[i].param == p) return true;
  return false;
}
bool Uses(const float* q, const bool* steps, int source) {
  for (const auto& c : kCables) if (int(q[c[0]]) == source && Open(q, steps, c[1])) return true;
  Row r[kNumSlots]; const int n = Rows(q, r);
  for (int i = 0; i < n; ++i) if (r[i].from == source) return true;
  for (int m = 0; m < 2 + kNumLfos; ++m) if (Listens(int(q[MOD1_TYPE + m * kMotionStride])) && int(q[MOD1_FROM + m * kMotionStride]) == source) return true;
  return false;
}
bool Heard(const float* q, const bool* steps, int o) {
  return Open(q, steps, MUL_A + 2 * o) || Open(q, steps, MUL_A_MOD + 2 * o) || Open(q, steps, MUL_AB) || Open(q, steps, MUL_AB_MOD) || Uses(q, steps, SRC_OSC_A + o);
}
// HARMONICS is a choice there, or a pitch between two things: a ratio, a chord, a bank, a station.
bool Chooses(const float* q, int o) {
  const int radio = int(q[OSC_A_RADIO + o * kRadioStride]), m = int(q[OSC_A_MODEL + o * kOscStride]);
  if (IsRadio(float(radio))) return true;
  if (IsPiano(float(radio))) return false;
  return m == 0 || m == 2 || (m >= 5 && m <= 7) || (m >= 18 && m <= 20) || m >= 22;
}
float Load(float type, float program) {      // of the effects chip, the worst that has been counted, in percent
  switch (int(type)) { case FX_ODDCOAST: { static const int of[] = { 43, 43, 43, 43, 72, 88, 88, 49, 55, 10, 0 }; return of[std::max(0, std::min(int(program), kNumPrograms - 1))]; } case FX_SPRINGS: return 50; case FX_WORN: return 32; default: return 83; }
}
inline float Mix(float a, float b, float x) { return a + x * (b - a); }
// Which steps go over first: 0, 8, 4, 12, 2 and so on, so that they are taken evenly.
float Turn(int step) { int r = 0; for (int i = 0; i < 4; ++i) r |= (step >> i & 1) << (3 - i); return (r + .5f) / 16; }
}  // namespace

// ---- the other end ----
bool StaysHere(int p) { return p == FRAME || p == FRAME_STEPS || p == FRAME_TUNING || p == SEQ_PLAY || p == SEQ_CLOCK || p == PATTERN || p == FX_SEED || p == FX2_SEED || p == VOICE_TOTAL || (p >= STEP1_ON && p <= STEP16_BRANCH) || (p >= STEP1_CV1 && p < SLOT17_SRC); }
bool IsOfSteps(int p) { return p == SEQ_TEMPO || (p >= SEQ_MODE && p <= STEP16_BRANCH) || (p >= SEQ_BRANCH && p < SLOT17_SRC) || (p >= CHAIN_FOR && p < PART_MUTE); }
static bool OfSound(int p) { return p < SEQ_PLAY || (p >= SLOT1_SRC && p < SEQ_BRANCH) || (p >= SLOT17_SRC && p < CHAIN_FOR) || (p >= LFO1_RATE && p < VOICE1_PAN) || (p >= OSC_A_WAVES && p < FRAME && p != VOICE_TOTAL) || p >= ENV1_LEVEL; }
bool Travels(const There& t, int part, int p, bool steps) {
  if (StaysHere(p)) return false;
  if (t.whole) return steps || !IsOfSteps(p);
  return OfSound(p) && p != VOICE_COUNT && (t.parts >> (IsPartParam(p) ? part : 0) & 1);
}
float Between(int p, float a, float b, float x) { return p == SEQ_TEMPO && a > 0 && b > 0 ? a * powf(b / a, x) : IsStepped(kParams[p].kind) ? x < .5f ? a : b : a + x * (b - a); }
void TurnBetween(int p, float to, float x, float* a, float* b) {
  const ParamInfo& q = kParams[p];
  to = std::max(q.min, std::min(TopOf(p), to));
  if (IsStepped(q.kind) && p != SEQ_TEMPO) { (x < .5f ? *a : *b) = to; return; }
  if (x <= 0) { *a = to; return; }
  if (x >= 1) { *b = to; return; }
  const auto In = [&](float v) { return std::max(q.min, std::min(TopOf(p), v)); };
  if (p == SEQ_TEMPO) { const float by = to / Between(p, *a, *b, x); *a = In(*a * by); *b = In(*b * by); return; }
  const float d = to - Between(p, *a, *b, x), all = (1 - x) * (1 - x) + x * x;
  *a = In(*a + (1 - x) * d / all); *b = In(*b + x * d / all);
  const float left = to - Between(p, *a, *b, x);      // one of them has come to its stop
  if (fabsf(left) > 1e-6f) { *a = In(*a + left / (1 - x)); *b = In(*b + (to - Between(p, *a, *b, x)) / x); }
}

std::string WriteThere(const There& t) {
  if (t.empty()) return "";
  std::string s = "#there " + std::to_string(t.whole ? 0u : t.parts) + "\n";
  for (int k = 0; k <= kNumParts; ++k) if (!t.name[k].empty()) s += "#name " + std::to_string(k) + " " + t.name[k] + "\n";
  Bank bank; if (t.whole) for (int k = 0; k < kNumParts; ++k) if (!t.pattern[k].empty()) bank.at[0][k] = std::make_shared<PartPattern>(t.pattern[k]);
  return s + WriteChanges(t.v, bank);
}
bool ReadThere(const std::string& text, There* t) {
  if (text.compare(0, 7, "#there ")) return false;
  There r; Bank bank;
  const unsigned parts = unsigned(atoi(text.c_str() + 7));
  r.whole = !parts; r.parts = parts & ((1u << kNumParts) - 1);
  if (r.empty()) return false;
  for (size_t at = text.find('\n') + 1; at && !text.compare(at, 6, "#name "); at = text.find('\n', at) + 1) {
    const size_t end = text.find('\n', at); const int k = text[at + 6] - '0';
    if (end == std::string::npos || end < at + 8) return false;
    if (k >= 0 && k <= kNumParts) r.name[k] = text.substr(at + 8, std::min(size_t(64), end - at - 8));
  }
  if (!ReadSetup(text, r.v, &bank)) return false;
  for (int k = 0; k < kNumParts; ++k) r.pattern[k] = bank.Get(0, k);
  *t = r;
  return true;
}

std::string ThereIn(const std::string& setup) { const size_t at = setup.find("\nend\n#there "); return at == std::string::npos ? "" : setup.substr(at + 5); }
void There::ToAllStations(int set, int to) {
  Bank b;
  for (int k = 0; k < kNumParts; ++k) { b.at[0][k] = std::make_shared<PartPattern>(pattern[k]); xxl::ToAllStations(v, k, set, &b, to); pattern[k] = *b.at[0][k]; }
}

// ---- on the way ----
Frames::Frames() : there_(nullptr), stale_(0) {
  for (int p = 0; p < NUM_PARAMS; ++p) of_voices_[p] = p < FX_DENSITY || p == VOICE_GLIDE || p == VOICE_DETUNE || (p >= OSC_A_WAVES && p < FX_TYPE) || (p >= OSC_MODELS && p < FRAME && p != VOICE_TOTAL) || (p >= SLOT1_SRC && p < SEQ_BRANCH) || (p >= SLOT17_SRC && p < CHAIN_FOR) || (p >= MOD1_TYPE && p < LFO1_TYPE) || p == FILTER_DRY;
}
void Frames::Begin(const There* there) { there_ = there; AllChanged(); }

unsigned Frames::Update(const float* here, const PartPattern* bank) {
  if (!stale_) return 0;
  const unsigned what = stale_; stale_ = 0;
  steps_ = here[FRAME_STEPS] > .5f; tuning = int(here[FRAME_TUNING]);
  for (int k = 0; k < kNumParts; ++k) if (what >> k & 1) {
    const float* h = here + k * NUM_PARAMS;
    for (int p = 0; p < NUM_PARAMS; ++p) { raw_[0][k][p] = h[p]; raw_[1][k][p] = Travels(*there_, k, p, steps_) ? there_->v[HostIndex(k, p)] : h[p]; }
    std::fill(locks_[0][k], locks_[0][k] + NUM_PARAMS, false); std::fill(locks_[1][k], locks_[1][k] + NUM_PARAMS, false);
    for (int i = 0; i < kNumPatterns; ++i) { const PartPattern& q = bank[i * kNumParts + k]; for (int j = 0; j < q.num_locks; ++j) locks_[0][k][q.lock[j].to] = true; }
    if (there_->whole && steps_) { const PartPattern& q = there_->pattern[k]; for (int j = 0; j < q.num_locks; ++j) locks_[1][k][q.lock[j].to] = true; }
    else std::copy(locks_[0][k], locks_[0][k] + NUM_PARAMS, locks_[1][k]);
    Sound(k);
    // A part that comes from the other end brings its steps and its channel, whatever stays here.
    if (part_[k].empty[0] && !part_[k].empty[1]) for (int p = 0; p < NUM_PARAMS; ++p) if (IsPartParam(p) && !StaysHere(p)) raw_[1][k][p] = there_->v[HostIndex(k, p)];
  }
  Effects(here);
  Keys(bank);
  return what;
}

void Frames::Sound(int k) {
  Part& t = part_[k];
  float a[NUM_PARAMS], b[NUM_PARAMS]; const bool *sa = locks_[0][k], *sb = locks_[1][k];
  for (int i = 0; i < kNumSlots; ++i) t.slot_of[i] = i;
  t.two = t.turns = false; *t.why = 0; t.dropped = 0;
  std::copy(raw_[0][k], raw_[0][k] + NUM_PARAMS, a); std::copy(raw_[1][k], raw_[1][k] + NUM_PARAMS, b);
  t.empty[0] = a[VOICE_COUNT] < .5f; t.empty[1] = b[VOICE_COUNT] < .5f;
  const auto All = [&](const float* a0, const float* a1, const float* b0, const float* b1) {
    for (int p = 0; p < NUM_PARAMS; ++p) { t.end[0][0][p] = a0[p]; t.end[0][1][p] = a1[p]; t.end[1][0][p] = b0[p]; t.end[1][1][p] = b1[p]; } };
  // A part that plays on one side only has the same sound on the way.
  if (t.empty[0]) { All(b, b, b, b); return; }
  if (t.empty[1]) { All(a, a, a, a); return; }

  bool inner = false; bool* const own = own_;
  std::fill(own, own + NUM_PARAMS, false);
  const auto Say = [&](const char* s) { if (!strstr(t.why, s)) snprintf(t.why + strlen(t.why), sizeof(t.why) - strlen(t.why), "%s ", s); };
  // What is silent in one of them takes the form it has in the other, and only its level moves.
  const auto Take = [&](int first, int count, bool in_a, bool in_b) { if (!in_a) std::copy(b + first, b + first + count, a + first); else if (!in_b) std::copy(a + first, a + first + count, b + first); };
  for (int o = 0; o < 2; ++o) {
    const bool in_a = Heard(a, sa, o), in_b = Heard(b, sb, o);
    Take(OSC_A_TUNE + o * kOscStride, MUL_A - OSC_A_TUNE, in_a, in_b);
    Take(OSC_A_RADIO + o * kRadioStride, kRadioStride, in_a, in_b); Take(OSC_A_WAVES + o, 1, in_a, in_b);
  }
  for (const auto& c : kCables) if (a[c[0]] != b[c[0]]) { if (!Open(a, sa, c[1])) a[c[0]] = b[c[0]]; else if (!Open(b, sb, c[1])) b[c[0]] = a[c[0]]; }
  for (int e = 0; e < 3; ++e) { const bool in_a = Uses(a, sa, SRC_ENV1 + e), in_b = Uses(b, sb, SRC_ENV1 + e); Take(ENV1_TYPE + e * kEnvStride, kEnvStride, in_a, in_b); Take(ENV1_LEVEL + e, 1, in_a, in_b); }
  for (int m = 0; m < 2; ++m) { const bool in_a = Uses(a, sa, SRC_MOD1 + m), in_b = Uses(b, sb, SRC_MOD1 + m); Take(MOD1_RATE + m * kModStride, kModStride, in_a, in_b); Take(MOD1_LEVEL + m, 1, in_a, in_b); Take(MOD1_TYPE + m * kMotionStride, kMotionStride, in_a, in_b); }
  for (int i = 0; i < 4; ++i) { if (a[VEQ_LOW + i] == 0) a[VEQ_LOW_F + i] = b[VEQ_LOW_F + i]; else if (b[VEQ_LOW + i] == 0) b[VEQ_LOW_F + i] = a[VEQ_LOW_F + i]; }

  // The insides: if anything in there cannot glide, each keeps its own.
  const auto Differ = [&](int p, const char* s) { if (a[p] != b[p]) { inner = true; Say(s); } };
  for (int o = 0; o < 2; ++o) {
    const int q = o * kOscStride, r = o * kRadioStride; const bool radio = a[OSC_A_RADIO + r] > .5f;
    Differ(OSC_A_RADIO + r, "source"); if (!radio) { Differ(OSC_A_MODEL + q, "model"); Differ(OSC_A_TRIG + q, "trigger"); if (int(a[OSC_A_MODEL + q]) == 5) Differ(OSC_A_WAVES + o, "waves"); } else if (IsRadio(a[OSC_A_RADIO + r])) Differ(OSC_A_PLAYS + r, "plays");
    Differ(OSC_A_TUNE + q, "octave");
    if (Chooses(a, o) && fabsf(a[OSC_A_HARMONICS + q] - b[OSC_A_HARMONICS + q]) > .02f) { inner = true; Say("harmonics"); }
    if (a[MUL_A + 2 * o] * b[MUL_A + 2 * o] < 0) { inner = true; Say("sign"); }
  }
  if (a[MUL_AB] * b[MUL_AB] < 0) { inner = true; Say("sign"); }
  Differ(BODY_TYPE, "body"); if (a[BODY_TYPE] > .5f) Differ(BODY_TUNE, "octave");
  Differ(AMP_TYPE, "amp"); if (int(a[AMP_TYPE]) == 1) Differ(AMP_VACTROL, "amp");
  for (const auto& c : kCables) if (a[c[0]] != b[c[0]]) { inner = true; own[c[1]] = true; Say("cable"); }
  for (int e = 0; e < 3; ++e) {
    const int q = ENV1_TYPE + e * kEnvStride; bool same = a[q] == b[q];
    if (same && int(a[q]) == 1) { same = a[q + ENV1_COUNT - ENV1_TYPE] == b[q + ENV1_COUNT - ENV1_TYPE] && a[q + ENV1_LOOP_FROM - ENV1_TYPE] == b[q + ENV1_LOOP_FROM - ENV1_TYPE] && a[q + ENV1_LOOP_TO - ENV1_TYPE] == b[q + ENV1_LOOP_TO - ENV1_TYPE];
      for (int i = 0; i < 6; ++i) same &= a[q + ENV1_SEG1 - ENV1_TYPE + 3 * i] == b[q + ENV1_SEG1 - ENV1_TYPE + 3 * i]; }
    if (!same) { inner = true; Say("envelope"); std::fill(own + q, own + q + kEnvStride, true); }
  }
  for (int m = 0; m < 2; ++m) { const int q = MOD1_RATE + m * kModStride; if (a[q + 5] != b[q + 5] || a[q + 6] != b[q + 6] || a[q + 7] != b[q + 7] || a[MOD1_TYPE + m * kMotionStride] != b[MOD1_TYPE + m * kMotionStride] || a[MOD1_FROM + m * kMotionStride] != b[MOD1_FROM + m * kMotionStride]) { inner = true; Say("modulator"); std::fill(own + q, own + q + kModStride, true); for (int i = 0; i < kMotionStride; ++i) own[MOD1_TYPE + m * kMotionStride + i] = true; } }
  t.two = inner;
  // The filter in front of DRIVE. Two insides have one each. One inside takes over the kind and opens it with AMOUNT, or closes one before it opens the other.
  const bool fa = a[VFX_TYPE] > .5f && (a[VFX_TYPE] == VFX_SPECTRAL || Open(a, sa, VFX_AMOUNT)), fb = b[VFX_TYPE] > .5f && (b[VFX_TYPE] == VFX_SPECTRAL || Open(b, sb, VFX_AMOUNT));
  if (a[VFX_TYPE] != b[VFX_TYPE] && inner) own[VFX_TYPE] = own[VFX_AMOUNT] = own[VFX_MOVE] = true;
  else if (fa != fb) { float* const q = fa ? b : a; const float* const z = fa ? a : b; q[VFX_TYPE] = z[VFX_TYPE]; q[VFX_MOVE] = z[VFX_MOVE]; q[VFX_AMOUNT] = 0; const bool lp = q[VFX_TYPE] == VFX_SPECTRAL; if (lp) q[VFX_MOVE] = 1;      // its CUTOFF has to open too
    for (int i = 0; i < kNumSlots; ++i) { const int to = kDestinations[int(q[SlotParam(i) + 1])].param; if (to == VFX_AMOUNT || (lp && to == VFX_MOVE)) q[SlotParam(i) + 2] = 0; } }
  else if (a[VFX_TYPE] != b[VFX_TYPE]) { if (fa) { t.turns = true; } else b[VFX_TYPE] = a[VFX_TYPE]; }
  if (inner) {
    for (int p = OSC_A_TUNE; p < FILTER_FREQ; ++p) own[p] = true;
    for (int p : { AMP_RESPONSE, AMP_TYPE, AMP_ENV, AMP_VEL, AMP_MOD, AMP_LEVEL, AMP_ENV_SRC, AMP_MOD_SRC, OSC_A_WAVES, OSC_B_WAVES, OSC_MODELS }) own[p] = true;
    for (int p = OSC_A_RADIO; p <= BODY_UNEVEN; ++p) own[p] = true;
    // A circuit that is the filter by itself keeps its filter.
    for (const float* q : { a, b }) if (int(q[AMP_TYPE]) == 1 && q[AMP_VACTROL] > .5f && int(q[AMP_VACTROL]) != VACTROL_VOLUME && int(q[AMP_VACTROL]) != CELLS_VOLUME && (a[AMP_TYPE] != b[AMP_TYPE] || a[AMP_VACTROL] != b[AMP_VACTROL])) for (int p = FILTER_FREQ; p <= FILTER_MOD_SRC; ++p) own[p] = true;
    if (a[OSC_A_RADIO] + a[OSC_B_RADIO] > 0 && b[OSC_A_RADIO] + b[OSC_B_RADIO] > 0) {      // one radio cannot have two stations
      const auto Only1 = [](const float* q) { return q[OSC_A_RADIO] != 2 && q[OSC_B_RADIO] != 2; };      // the other oscillator may be a piano or SHOAL
      if (Only1(a) && Only1(b)) for (int o = 0; o < 2; ++o) if (b[OSC_A_RADIO + o * kRadioStride] == 1) b[OSC_A_RADIO + o * kRadioStride] = 2;
    }
  }
  const auto Stays = [](int p) { return IsStepped(kParams[p].kind) && p != FX_PITCH; };
  for (int p = 0; p < NUM_PARAMS; ++p) {
    if (own[p]) { t.end[0][0][p] = t.end[0][1][p] = a[p]; t.end[1][0][p] = t.end[1][1][p] = b[p]; }
    else { const float z = Stays(p) ? a[p] : b[p]; for (int s = 0; s < 2; ++s) { t.end[s][0][p] = a[p]; t.end[s][1][p] = z; } }
  }
  // The matrix: a line that both have glides, one that only one has is faded in or out by its depth. A line can open another line, and
  // that one may have another place here: what opens it is looked at after it.
  Row ra[kNumSlots], rb[kNumSlots]; const int na = Rows(a, ra), nb = Rows(b, rb);
  const auto Put = [&](int slot, int from, int to, float a0, float a1, float b0, float b1) {
    const int q = SlotParam(slot); const float v[2][2] = { { a0, a1 }, { b0, b1 } };
    for (int s = 0; s < 2; ++s) for (int e = 0; e < 2; ++e) { float* z = t.end[s][e] + q; z[0] = float(from); z[1] = float(to); z[2] = v[s][e]; } };
  for (int i = 0; i < kNumSlots; ++i) { Put(i, 0, 0, 0, 0, 0, 0); t.slot_of[i] = -1; }
  int who[kNumSlots], pair[kNumSlots]; bool mine[kNumSlots] = { false }, stays[kNumSlots] = { false };      // by slot: the line of here and of there
  std::fill(who, who + kNumSlots, -1); std::fill(pair, pair + kNumSlots, -1);
  for (int i = 0; i < na; ++i) { who[ra[i].slot] = i; if (ra[i].param == FRAME) stays[ra[i].slot] = true; }
  int line[kNumSlots]; for (int j = 0; j < nb; ++j) line[j] = rb[j].to;
  bool done[kNumSlots] = { false };
  for (bool more = true; more;) {
    more = false;
    for (int j = 0; j < nb; ++j) {
      const Row& r = rb[j];
      if (done[j] || r.param == FRAME) continue;      // FRAME is moved from here only
      if (IsLineDepth(r.param)) { const int to = t.slot_of[SlotOfDepth(r.param)]; if (to < 0) continue; line[j] = LineDestination(to); }
      int at = -1;
      for (int i = 0; i < na && at < 0; ++i) if (pair[ra[i].slot] < 0 && ra[i].from == r.from && ra[i].to == line[j]) at = ra[i].slot;
      if (at < 0) { at = who[r.slot] < 0 && pair[r.slot] < 0 ? r.slot : 0; while (at < kNumSlots && (who[at] >= 0 || pair[at] >= 0)) ++at; }
      done[j] = more = true;
      if (at == kNumSlots) { ++t.dropped; continue; }
      pair[at] = j; t.slot_of[r.slot] = at;
    }
  }
  const auto To = [&](int i) { return who[i] >= 0 ? ra[who[i]].param : pair[i] < 0 ? -1 : line[pair[i]] ? int(kDestinations[line[pair[i]]].param) : -1; };
  for (int i = 0; i < kNumSlots; ++i) { const int p = To(i); mine[i] = inner && p >= 0 && !IsLineDepth(p) && own[p]; }
  for (int round = 0; round < kNumSlots; ++round) {      // what opens a line goes the way of that line
    bool more = false;
    for (int i = 0; i < kNumSlots; ++i) { const int p = To(i); if (p < 0 || !IsLineDepth(p)) continue; const int to = SlotOfDepth(p); if (mine[to] && !mine[i]) mine[i] = more = true; if (stays[to] && !stays[i]) stays[i] = more = true; }
    if (!more) break;
  }
  for (int i = 0; i < kNumSlots; ++i) {
    if (who[i] < 0 && pair[i] < 0) continue;
    const Row* const r = who[i] >= 0 ? &ra[who[i]] : nullptr; const Row* const z = pair[i] >= 0 ? &rb[pair[i]] : nullptr;
    const float da = r ? r->depth : 0, db = stays[i] ? da : z ? z->depth : 0; const int from = r ? r->from : z->from, to = r ? r->to : line[pair[i]];
    if (mine[i]) Put(i, from, to, da, da, db, db); else Put(i, from, to, da, db, da, db);
  }
}

bool Frames::Sides(int k, float x, float* q0, float* q1) const {
  const Part& t = part_[k];
  if (!t.empty[0] && !t.empty[1] && x <= 0 && !t.two) { std::copy(raw_[0][k], raw_[0][k] + NUM_PARAMS, q0); return false; }
  if (!t.empty[0] && !t.empty[1] && x >= 1 && !t.two) { for (int p = 0; p < NUM_PARAMS; ++p) q0[p] = raw_[1][k][p]; for (int i = 0; i < kNumSlots; ++i) std::copy(t.end[0][1] + SlotParam(i), t.end[0][1] + SlotParam(i) + 3, q0 + SlotParam(i)); return false; }
  for (int p = 0; p < NUM_PARAMS; ++p) q0[p] = Mix(t.end[0][0][p], t.end[0][1][p], x);
  if (t.turns) { const float* const r = raw_[x >= .5f][k]; q0[VFX_TYPE] = r[VFX_TYPE]; q0[VFX_MOVE] = r[VFX_MOVE]; q0[VFX_AMOUNT] = r[VFX_AMOUNT] * fabsf(1 - 2 * x); if (r[VFX_TYPE] == VFX_SPECTRAL) q0[VFX_MOVE] = 1 - (1 - r[VFX_MOVE]) * fabsf(1 - 2 * x); }
  if (!t.two) return false;
  for (int p = 0; p < NUM_PARAMS; ++p) q1[p] = Mix(t.end[1][0][p], t.end[1][1][p], x);
  return true;
}

float Frames::Of(int k, int p, float x) const {
  const float a = raw_[0][k][p], b = raw_[1][k][p]; const Part& t = part_[k];
  if (p == PART_LEVEL) {      // a part that is not there on one side has gone, or is all there, in the middle
    if (t.empty[0]) return b * sqrtf(sinf(1.5707963f * std::min(1.0f, 2 * x)));
    if (t.empty[1]) return a * sqrtf(sinf(1.5707963f * std::min(1.0f, 2 - 2 * x)));
  }
  if (t.empty[0] && IsPartParam(p)) return b;
  if (t.empty[1] && IsPartParam(p)) return a;
  if (p == VOICE_TOTAL) return std::max(a, b);
  return Between(p, a, b, x);
}

// Whoever plays on the side that is nearer has its voices. Those that come or go get what is left.
int Frames::Voices(int k, float x) const {
  const int near = x < .5f ? 0 : 1; int left = kNumVoices;
  for (int i = 0; i < kNumParts; ++i) left -= int(raw_[near][i][VOICE_COUNT]);
  for (int i = 0; i < kNumParts; ++i) {
    const int own = int(raw_[near][i][VOICE_COUNT]), want = int(raw_[1 - near][i][VOICE_COUNT]);
    const int extra = own || x <= 0 || x >= 1 ? 0 : std::max(0, std::min(left, want));
    left -= extra;
    if (i == k) return own + extra;
  }
  return 0;
}

// ---- the key ----
static const int kMajor = 0xab5;      // the white keys
static inline bool InScale(int note, int key) { return kMajor >> ((note - key) % 12 + 12) % 12 & 1; }
void Frames::Keys(const PartPattern* bank) {
  double w[2][12] = { { 0 } }, fit[2][12]; bool any[2] = { false, false };
  for (int s = 0; s < 2; ++s) for (int k = 0; k < kNumParts; ++k) {
    const float* q = raw_[s][k]; pitched_[s][k] = false;
    if (q[VOICE_COUNT] < .5f) continue;
    int at[3], n = 0;      // the intervals in the sound
    for (int o = 0; o < 2; ++o) {
      if (!Heard(q, locks_[s][k], o)) continue;
      const int m = int(q[OSC_A_MODEL + o * kOscStride]), r = int(q[OSC_A_RADIO + o * kRadioStride]);
      if ((r && !IsShoal(float(r)) && (!IsPiano(float(r)) || r == PIANO_DRUMS)) || (!r && (m == 9 || m == 10 || (m >= 13 && m <= 15)))) continue;
      at[n++] = int(roundf(q[OSC_A_TUNE + o * kOscStride]));
    }
    if (q[BODY_TYPE] > .5f && (q[BODY_STRIKE] > .1f || n)) at[n++] = int(roundf(q[BODY_TUNE]));
    if (!n) continue;
    pitched_[s][k] = true;
    for (int i = 0; i < (s ? 1 : kNumPatterns); ++i) {
      const PartPattern& p = s && there_->whole && steps_ ? there_->pattern[k] : bank[i * kNumParts + k];
      for (int j = 0; j < p.length; ++j) {
        const PatternStep& e = p.step[j]; if (!(e.bits & 1)) continue;
        for (int c = 0; c < 4; ++c) { if (c && !e.chord[c - 1]) continue; for (int z = 0; z < n; ++z) { w[s][((int(q[SEQ_ROOT]) + e.note + (c ? e.chord[c - 1] : 0) + at[z]) % 12 + 12) % 12] += e.velocity * std::min(4.0f, std::max(.5f, e.length)) / n; any[s] = true; } }
      }
    }
  }
  for (int s = 0; s < 2; ++s) for (int key = 0; key < 12; ++key) { fit[s][key] = 0; double all = 1e-9; for (int i = 0; i < 12; ++i) { all += w[s][i]; if (InScale(i, key)) fit[s][key] += w[s][i]; } fit[s][key] /= all; }
  // Few notes fit several keys: then the two that are nearest to each other.
  double best[2]; for (int s = 0; s < 2; ++s) best[s] = *std::max_element(fit[s], fit[s] + 12);
  int near = 99;
  for (int a = 0; a < 12; ++a) for (int b = 0; b < 12; ++b) {
    if (fit[0][a] < best[0] - .02 || fit[1][b] < best[1] - .02) continue;
    int f = ((b - a) * 7 % 12 + 12) % 12; if (f > 6) f -= 12;
    if (abs(f) < near) { near = abs(f); key_[0] = a; key_[1] = b; fifths_ = f; }
  }
  if (!any[0] || !any[1]) { key_[0] = key_[1] = any[0] ? key_[0] : key_[1]; fifths_ = 0; }
  semis_ = ((key_[1] - key_[0]) % 12 + 12) % 12; if (semis_ > 6) semis_ -= 12;
}
int Frames::KeyAt(float x) const {
  const int n = abs(fifths_), i = std::min(n, int(x * (n + 1)));
  return ((key_[0] + 7 * (fifths_ < 0 ? -i : i)) % 12 + 12) % 12;
}
float Frames::InKey(float pitch, int side, float x) const {
  if (tuning != IN_KEY || x <= 0 || x >= 1) return pitch;
  const int key = KeyAt(x), note = int(lrintf(pitch));
  if (InScale(note, key) || (key == key_[side])) return pitch;      // in its own key a note may be a stranger, if it was written so
  const int way = (fifths_ > 0) == !side ? 1 : -1;      // the note that changed went up if the keys go to the right, seen from here
  return pitch + (InScale(note + way, key) ? way : -way);
}
int Frames::SideOf(int k, int step, float x, const PartPattern& here) const {
  if (part_[k].empty[0]) return 1;
  if (part_[k].empty[1] || !Walks(k)) return 0;
  return Grid(k, here) ? x > Turn(step & 15) : x >= .35f + .3f * (k % 4) / 3;
}

// Parts whose steps have nothing in common go over one after another.
static float Middle(int k) { return .35f + .3f * (k % 4) / 3; }
long Frames::Stamp(int k, float x, const PartPattern& here) const {
  long n = 1;
  if (!Walks(k)) return n;
  const float turn = Middle(k);
  if (Grid(k, here)) { for (int i = 0; i < 16; ++i) n = n * 2 + (x > Turn(i)); return n * 4 + (x >= .5f); }
  if (x < turn) for (int i = 0; i < 16; ++i) n = n * 2 + (x > .5f * turn + .5f * turn * Turn(i));
  else for (int i = 0; i < 16; ++i) n = n * 2 + (x > turn + .5f * (1 - turn) * Turn(i));
  return n * 4 + (x >= turn) * 2 + (x >= .5f);
}

void Frames::Pattern(int k, float x, const PartPattern& a, PartPattern* out) const {
  const PartPattern& b = there_->pattern[k]; const float turn = Middle(k);
  if (!Walks(k)) { *out = there_->whole && part_[k].empty[0] && !part_[k].empty[1] ? b : a; return; }
  *out = PartPattern();
  const int root[2] = { int(raw_[0][k][SEQ_ROOT]), int(raw_[1][k][SEQ_ROOT]) }, now = part_[k].empty[1] ? root[0] : root[x >= .5f];
  const auto Copy = [&](int s, int from, int to) {
    const PartPattern& q = s ? b : a;
    out->step[to] = q.step[from]; out->step[to].note = (signed char)(std::max(-100, std::min(100, q.step[from].note + root[s] - now)));
    for (int i = 0; i < q.num_locks; ++i) if (q.lock[i].step == from) {
      PatternLock l = q.lock[i]; l.step = short(to);
      if (s && l.to == FRAME) continue;
      if (s && IsLineDepth(l.to)) { const int at = part_[k].slot_of[SlotOfDepth(l.to)]; if (at < 0) continue; l.to = short(SlotParam(at) + 2); }
      out->Put(l);
    }
  };
  if (Grid(k, a)) {      // the same kind of step on both sides: each step is taken from one of them
    int l = a.length; while (l <= kMaxSteps && l % b.length) l += a.length;
    if (l > kMaxSteps) l = std::max(a.length, b.length);
    if (x <= 0) l = a.length; else if (x >= 1) l = b.length;
    out->length = l; out->rate = b.rate;
    for (int i = 0; i < l; ++i) { const int s = x > Turn(i & 15); Copy(s, i % (s ? b : a).length, i); }
  } else if (x < turn) {      // otherwise it thins out, and the other one fills in
    out->length = a.length; out->rate = a.rate;
    for (int i = 0; i < a.length; ++i) if (x <= .5f * turn + .5f * turn * Turn(i & 15)) Copy(0, i, i);
  } else {
    out->length = b.length; out->rate = b.rate;
    if (!part_[k].empty[1]) for (int i = 0; i < b.length; ++i) if (x > turn + .5f * (1 - turn) * Turn(i & 15)) Copy(1, i, i);
  }
}

void Frames::Effects(const float* q) {
  for (int s = 0; s < 2; ++s) { for (int i = FX_DENSITY; i < EQ_LOW; ++i) raw_[s][0][i] = s && Travels(*there_, 0, i, steps_) ? there_->v[i] : q[i]; for (int i : { int(FX_TYPE), int(FX_PROGRAM) }) raw_[s][0][i] = s && Travels(*there_, 0, i, steps_) ? there_->v[HostIndex(0, i)] : q[i]; }
  for (int s = 0; s < 2; ++s) for (int i = FX2_DENSITY; i <= FX_INTO; ++i) raw_[s][0][i] = s && Travels(*there_, 0, i, steps_) ? there_->v[HostIndex(0, i)] : q[i];
  // An effect that nobody plays into has no sound of its own yet: it is the other one.
  const auto Sends = [&](int s) { for (int k = 0; k < kNumParts; ++k) if (!part_[k].empty[s] && Open(raw_[s][k], locks_[s][k], AMP_FX)) return true; return false; };
  const bool sends[2] = { Sends(0), Sends(1) };
  for (int s = 0; s < 2; ++s) if (!sends[s] && sends[1 - s]) { std::copy(raw_[1 - s][0] + FX_DENSITY, raw_[1 - s][0] + EQ_LOW, raw_[s][0] + FX_DENSITY); for (int p : { FX_TYPE, FX_PROGRAM }) raw_[s][0][p] = raw_[1 - s][0][p]; std::copy(raw_[1 - s][0] + FX2_DENSITY, raw_[1 - s][0] + FX_INTO + 1, raw_[s][0] + FX2_DENSITY); }
  for (int n = 0; n < 2; ++n) {
    const auto A = [&](int p) { return raw_[0][0][ToFx(n, p)]; }; const auto B = [&](int p) { return raw_[1][0][ToFx(n, p)]; };
    same_effect_[n] = A(FX_TYPE) == B(FX_TYPE) && A(FX_QUALITY) == B(FX_QUALITY) && (A(FX_TYPE) == FX_GRAINS || A(FX_TYPE) == FX_SPRINGS || A(FX_PROGRAM) == B(FX_PROGRAM));
    const bool ea = FxIsEmpty(A(FX_TYPE), A(FX_PROGRAM)), eb = FxIsEmpty(B(FX_TYPE), B(FX_PROGRAM));
    same_effect_[n] |= ea && eb;
    together_[n] = ea != eb || (A(FX_TYPE) != B(FX_TYPE) && Load(A(FX_TYPE), A(FX_PROGRAM)) + Load(B(FX_TYPE), B(FX_PROGRAM)) <= 93);
  }
}

}  // namespace xxl
