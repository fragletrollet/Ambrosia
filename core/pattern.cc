#include "core/pattern.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace xxl {

bool PartPattern::Put(const PatternLock& l) {
  int i = Find(l.step, l.to);
  if (i < 0) { if (num_locks == kMaxPatternLocks) return false; i = num_locks++; }
  lock[i] = l;
  return true;
}
void PartPattern::Drop(int i) { if (i >= 0 && i < num_locks) { for (--num_locks; i < num_locks; ++i) lock[i] = lock[i + 1]; } }
bool PartPattern::empty() const {
  if (length != 16 || rate != 7 || num_locks) return false;
  for (const PatternStep& s : step) if (s.bits || s.cv[0] != 0 || s.cv[1] != 0) return false;
  return true;
}

const PartPattern& Bank::Get(int pattern, int part) const {
  static const PartPattern none = PartPattern();
  const auto& p = at[pattern][part];
  return p ? *p : none;
}

// ---- as text: "1 length rate ; s n bits note velocity length when chord x3 micro cv cv ; l step knob value random when" ----
static long Whole(float v, float scale) { return lrintf(v * scale); }
std::string WritePattern(const PartPattern& p) {
  std::string t = "1 " + std::to_string(p.length) + " " + std::to_string(p.rate);
  auto Add = [&](long v) { t += ' '; t += std::to_string(v); };
  const PatternStep fresh;
  for (int i = 0; i < kMaxSteps; ++i) {
    const PatternStep& s = p.step[i];
    if (!s.bits && !s.when && s.note == fresh.note && s.velocity == fresh.velocity && s.length == fresh.length && !s.chord[0] && !s.chord[1] && !s.chord[2] && !s.micro && s.cv[0] == 0 && s.cv[1] == 0) continue;
    t += ";s";
    Add(i); Add(s.bits); Add(s.note); Add(Whole(s.velocity, 1000)); Add(s.length < 0 ? -1 : Whole(s.length, 1000)); Add(s.when);
    for (int c : s.chord) Add(c);
    Add(s.micro); Add(Whole(s.cv[0], 1000)); Add(Whole(s.cv[1], 1000));
  }
  for (int i = 0; i < p.num_locks; ++i) {
    const PatternLock& l = p.lock[i];
    t += ";l"; Add(l.step); t += ' '; t += kParams[l.to].symbol; Add(l.value < 0 ? -1 : Whole(l.value, 100000)); Add(Whole(l.random, 1000)); Add(l.when);
  }
  return t;
}

static int ParamOf(const std::string& symbol) {
  for (int i = 0; i < NUM_PARAMS; ++i) if (symbol == kParams[i].symbol) return i;
  return -1;
}
bool ReadPattern(const std::string& text, PartPattern* out) {
  PartPattern p;
  const char* s = text.c_str();
  bool ok = true;
  auto Next = [&](long lo, long hi) -> long {
    char* end; const long v = strtol(s, &end, 10);
    if (end == s) { ok = false; return lo; }
    s = end;
    return std::max(lo, std::min(hi, v));
  };
  if (Next(0, 99) != 1 || !ok) return false;
  p.length = int(Next(1, kMaxSteps)); p.rate = int(Next(0, kNumRates - 1));
  while (ok && *s == ';') {
    const char kind = s[1];
    if (kind != 's' && kind != 'l') return false;
    s += 2;
    const int at = int(Next(0, kMaxSteps - 1));
    if (kind == 's') {
      PatternStep& q = p.step[at];
      q.bits = (unsigned char)Next(0, T_EVERYTHING); q.note = (signed char)Next(-60, 60); q.velocity = Next(0, 1000) * .001f;
      const long length = Next(-1, kMaxSteps * 1000); q.length = length < 0 ? kTie : std::max(.05f, length * .001f);
      q.when = (unsigned char)Next(0, kNumWhens - 1);
      for (signed char& c : q.chord) c = (signed char)Next(-48, 48);
      q.micro = (signed char)Next(-50, 50);
      for (float& c : q.cv) c = Next(-1000, 1000) * .001f;
    } else {
      while (*s == ' ') ++s;
      std::string symbol;
      while (*s && *s != ' ' && *s != ';') symbol += *s++;
      PatternLock l = { short(at), short(ParamOf(symbol)), 0, 0, 0 };
      const long value = Next(-1, 100000); l.value = value < 0 ? -1 : value * .00001f;
      l.random = Next(0, 1000) * .001f; l.when = (unsigned char)Next(0, kNumWhens - 1);
      if (ok && IsLockable(l.to)) p.Put(l);
    }
  }
  while (*s == ' ' || *s == '\r' || *s == '\n') ++s;
  if (!ok || *s) return false;
  *out = p;
  return true;
}

// ---- songs from before ----
enum { O_ON, O_NOTE, O_VEL, O_GATE, O_CHANCE, O_BRANCH };
enum { O_CV1, O_CV2, O_TRIG, O_WHEN, O_EVERY };

bool IsOld(const float* host) {
  for (int k = 0; k < kNumParts; ++k) if (host[HostIndex(k, SEQ_MODE)] > .5f || host[HostIndex(k, KEYS_CHANCE)] > .005f) return true;
  return false;
}

void Convert(float* host, Bank* bank) {
  auto H = [&](int k, int p) -> float& { return host[HostIndex(k, p)]; };
  PartPattern made[kNumParts];
  for (int k = 0; k < kNumParts; ++k) {
    PartPattern& out = made[k];
    const int mode = int(H(k, SEQ_MODE));
    const float keys = H(k, KEYS_CHANCE);
    if (mode) {
      out.length = mode == 3 ? 16 : std::max(1, std::min(16, int(H(k, SEQ_LENGTH)))); out.rate = int(H(k, SEQ_RATE));
      H(k, CHAIN_LOOP) = float(out.length);
    }
    const bool branches = mode == 1 || (mode > 1 && H(k, SEQ_BRANCH) > .5f);
    for (int i = 0; mode && i < 16; ++i) {
      auto S = [&](int what) { return H(k, STEP1_ON + i * kStepStride + what); };
      auto L = [&](int what) { return H(k, STEP1_CV1 + i * kLaneStride + what); };
      PatternStep& s = out.step[i];
      s.note = (signed char)S(O_NOTE); s.velocity = S(O_VEL); s.cv[0] = L(O_CV1); s.cv[1] = L(O_CV2);
      const float gate = S(O_GATE);
      s.length = .05f + .95f * std::min(1.0f, gate);
      if (mode == 1 && gate >= .995f) s.length = H(k, STEP1_ON + (i + 1) % out.length * kStepStride) > .5f ? kTie : 1;
      if (mode == 1 && S(O_ON) > .5f) s.bits = T_ALL;
      // The branch: by chance, every so many rounds, or both.
      const float chance = S(O_CHANCE); const int every = int(L(O_EVERY)), branch = int(S(O_BRANCH));
      const unsigned char round = (unsigned char)(every ? W_ROUND + every - 1 : W_ALWAYS);
      const unsigned char percent = (unsigned char)std::max(1, std::min(9, int(lrintf(chance * 10))));
      const bool any = chance > 0 || every;
      unsigned char taken = every ? round : chance >= 1 ? (unsigned char)W_ALWAYS : percent;      // when what belongs to the branch happens
      if (any && branches) {
        if (branch == B_PLAY) s.when = taken;
        else if (branch != B_KNOBS) {
          const float left = chance > 0 ? 1 - chance : 0;
          const float lo = kParams[CHAIN_ELSE].min;
          out.Put({ short(i), CHAIN_CHANCE, left, 0, round });
          out.Put({ short(i), CHAIN_ELSE, (branch - lo) / (TopOf(CHAIN_ELSE) - lo), 0, round });
          taken = W_ELSE;
        }
      }
      for (int pass = 0; pass <= int(any); ++pass)
        for (int n = 0; n < kNumLocks; ++n) {
          const int l = LOCK1_STEP + n * kLockStride;
          if (int(H(k, l)) != i + 1 + 16 * pass) continue;
          int to = int(H(k, l + L_TO)) - 1;
          float value = H(k, l + L_VALUE), random = H(k, l + L_RANDOM);
          const unsigned char when = pass ? taken : (unsigned char)W_ALWAYS;
          // What is random about the note itself has knobs now.
          if (to == STEP1_NOTE) { to = CHAIN_RANDOM; value = std::min(1.0f, random * (H(k, RND_RANGE) > .5f ? 30 : 12) / 24); random = 0; }
          else if (to == STEP1_VEL) { to = CHAIN_VELOCITY; value = random; random = 0; }
          else if (to == STEP1_GATE) { to = CHAIN_LENGTH; value = random; random = 0; }
          else if (to == DRUM_FILL1) to = SEQ_FILL;
          if (to < 0 || to >= NUM_PARAMS || !IsLockable(to)) continue;
          if (pass && out.Find(i, to) >= 0 && when != W_ALWAYS) { const PatternLock& first = out.lock[out.Find(i, to)]; if (first.when == W_ALWAYS && first.value >= 0 && value < 0) value = first.value; }
          out.Put({ short(i), short(to), value, random, when });
        }
      const int trig = int(L(O_TRIG)), when = int(L(O_WHEN));
      for (int bit = 0; bit < 2; ++bit) if (trig >> bit & 1) out.Put({ short(i), short(bit ? FX_FREEZE : FX_SEED), 1, 0, when == 1 && any ? taken : (unsigned char)W_ALWAYS });
    }
    if (mode == 2) {
      H(k, SEQ_FILL) = H(k, RND_LINES) > 2.5f ? 1 : .6f; H(k, SEQ_FILL_LINE) = DRUM_COIN;
      H(k, CHAIN_RANDOM) = H(k, RND_RANGE) > .5f ? 1 : .6f; H(k, CHAIN_NOTES) = std::max(0.0f, 2 * H(k, RND_STEPS) - 1);
      H(k, CHAIN_TIMING) = .5f * H(k, RND_JITTER);
    }
    // A branch for played notes.
    if (keys > .005f && !mode) {
      const int to = int(H(k, KEYS_BRANCH)) - 1;
      H(k, CHAIN_CHANCE) = 1 - keys; H(k, CHAIN_ELSE) = float(to < 0 || to > B_SOFT ? B_REST : to);
    }
  }
  // The three drums play this part and the two after it.
  for (int k = 0; k < kNumParts; ++k) {
    if (int(H(k, SEQ_MODE)) != 3) continue;
    const float fill[3] = { H(k, DRUM_FILL1), H(k, DRUM_FILL2), H(k, DRUM_FILL3) };
    for (int i = 0; i < 3 && k + i < kNumParts; ++i) {
      const int to = k + i, other = int(H(to, SEQ_MODE));
      if (i && (H(to, VOICE_COUNT) < .5f || other > 1)) continue;
      H(to, SEQ_FILL) = fill[i]; H(to, SEQ_FILL_LINE) = float(i);
      if (!i) continue;
      for (int p : { DRUM_X, DRUM_Y, DRUM_CHAOS, SEQ_SWING, SEQ_KEYS }) H(to, p) = H(k, p);
      if (!other) { made[to].length = 16; made[to].rate = made[k].rate; }
      for (int n = 0; n < kNumLocks; ++n) {            // the locks of the map and of its own drum
        const int l = LOCK1_STEP + n * kLockStride, at = int(H(k, l)) - 1, knob = int(H(k, l + L_TO)) - 1;
        if (at < 0 || !(knob == DRUM_FILL1 + i || (knob >= DRUM_X && knob <= DRUM_CHAOS))) continue;
        const int step = at % 16, every = int(H(k, STEP1_EVERY + step * kLaneStride));
        const float chance = H(k, STEP1_CHANCE + step * kStepStride);
        const unsigned char when = (unsigned char)(at < 16 ? int(W_ALWAYS) : every ? W_ROUND + every - 1 : chance >= 1 ? int(W_ALWAYS) : std::max(1, std::min(9, int(lrintf(chance * 10)))));
        made[to].Put({ short(step), short(knob == DRUM_FILL1 + i ? int(SEQ_FILL) : knob), H(k, l + L_VALUE), H(k, l + L_RANDOM), when });
      }
    }
  }
  const int drums[3] = { DRUM_FILL1, DRUM_FILL2, DRUM_FILL3 };
  for (int k = 0; k < kNumParts; ++k) {
    for (int i = 0; i < kNumSlots; ++i) {             // the matrix: FILL 1 is FILL now
      float& to = H(k, SlotParam(i) + 1);
      if (to > 0 && to < kNumDestinations && kDestinations[int(to)].param == drums[0]) for (int d = 1; d < kNumDestinations; ++d) if (kDestinations[d].param == SEQ_FILL) { to = float(d); break; }
    }
    for (int p = 0; p < NUM_PARAMS; ++p)
      if ((p >= STEP1_ON && p <= STEP16_BRANCH) || (p >= STEP1_CV1 && p < SLOT17_SRC) || p == SEQ_MODE || p == SEQ_BRANCH || p == KEYS_CHANCE || p == KEYS_BRANCH) H(k, p) = DefaultOf(k, p);
    if (!made[k].empty()) bank->at[0][k] = std::make_shared<PartPattern>(made[k]);
  }
}

}  // namespace xxl
