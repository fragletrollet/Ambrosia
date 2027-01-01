#include "core/params.h"

#include <cmath>
#include <cstdio>

namespace xxl {

const ParamInfo kParams[NUM_PARAMS] = {
#define X(id, name, label, lo, hi, def, kind) { #id, name, label, lo, hi, def, kind },
  XXL_PARAMS(X) XXL_SHARED(X) XXL_PART(X) XXL_MATRIX(X) XXL_VOICE_EQ(X) XXL_MORE_SLOTS(X)
#undef X
};

const Destination kDestinations[] = {
  { "OFF", -1, 0 },
  { "A PITCH", OSC_A_FINE, 48 },
  { "A HARMONICS", OSC_A_HARMONICS, 1 },
  { "A TIMBRE", OSC_A_TIMBRE, 1 },
  { "A MORPH", OSC_A_MORPH, 1 },
  { "A LPG DECAY", OSC_A_DECAY, 1 },
  { "A FM DEPTH", OSC_A_FM, 1 },
  { "A SUB OUT", OSC_A_SUB, 1 },
  { "B PITCH", OSC_B_FINE, 48 },
  { "B HARMONICS", OSC_B_HARMONICS, 1 },
  { "B TIMBRE", OSC_B_TIMBRE, 1 },
  { "B MORPH", OSC_B_MORPH, 1 },
  { "B LPG DECAY", OSC_B_DECAY, 1 },
  { "B FM DEPTH", OSC_B_FM, 1 },
  { "B SUB OUT", OSC_B_SUB, 1 },
  { "A LEVEL", MUL_A, 1 },
  { "B LEVEL", MUL_B, 1 },
  { "RM LEVEL", MUL_AB, 1 },
  { "POST LEVEL", MUL_POST, 1 },
  { "CUTOFF", FILTER_FREQ, 1 },
  { "RESONANCE", FILTER_RESO, 1 },
  { "DRIVE", FILTER_DRIVE, 1 },
  { "FOLD", FILTER_FOLD, 1 },
  { "FILTER MODE", FILTER_MODE, 1 },
  { "FILTER ENV", FILTER_ENV, 1 },
  { "AMP LEVEL", AMP_LEVEL, 1 },
  { "AMP RESPONSE", AMP_RESPONSE, 1 },
  { "PAN", AMP_PAN, 1 },
  { "GLIDE", VOICE_GLIDE, 1 },
  { "MOD 1 RATE", MOD1_RATE, 1 },
  { "MOD 1 SHAPE", MOD1_SHAPE, 1 },
  { "MOD 1 SLOPE", MOD1_SLOPE, 1 },
  { "MOD 1 SMOOTH", MOD1_SMOOTH, 1 },
  { "MOD 2 RATE", MOD2_RATE, 1 },
  { "MOD 2 SHAPE", MOD2_SHAPE, 1 },
  { "MOD 2 SLOPE", MOD2_SLOPE, 1 },
  { "MOD 2 SMOOTH", MOD2_SMOOTH, 1 },
  { "ENV 1 SLIDER 1", ENV1_TIME1, 1 },
  { "ENV 1 SLIDER 2", ENV1_TIME2, 1 },
  { "ENV 1 SLIDER 3", ENV1_TIME3, 1 },
  { "ENV 1 SLIDER 4", ENV1_TIME4, 1 },
  { "ENV 1 SLIDER 5", ENV1_TIME5, 1 },
  { "ENV 1 SLIDER 6", ENV1_TIME6, 1 },
  { "ENV 2 SLIDER 1", ENV2_TIME1, 1 },
  { "ENV 2 SLIDER 2", ENV2_TIME2, 1 },
  { "ENV 2 SLIDER 3", ENV2_TIME3, 1 },
  { "ENV 2 SLIDER 4", ENV2_TIME4, 1 },
  { "ENV 2 SLIDER 5", ENV2_TIME5, 1 },
  { "ENV 2 SLIDER 6", ENV2_TIME6, 1 },
  { "ENV 3 SLIDER 1", ENV3_TIME1, 1 },
  { "ENV 3 SLIDER 2", ENV3_TIME2, 1 },
  { "ENV 3 SLIDER 3", ENV3_TIME3, 1 },
  { "ENV 3 SLIDER 4", ENV3_TIME4, 1 },
  { "ENV 3 SLIDER 5", ENV3_TIME5, 1 },
  { "ENV 3 SLIDER 6", ENV3_TIME6, 1 },
  { "FX SEND", AMP_FX, 1 },
};
const int kNumDestinations = sizeof(kDestinations) / sizeof(kDestinations[0]);

// Panel order: teal bank, pink bank, amber bank.
const char* const kModelNames[24] = {
  "VIRTUAL ANALOG", "WAVESHAPER", "TWO-OP FM", "FORMANT", "HARMONIC", "WAVETABLE", "CHORDS", "SPEECH",
  "SWARM", "NOISE", "PARTICLES", "STRING", "MODAL", "BASS DRUM", "SNARE DRUM", "HI-HAT",
  "VA + FILTER", "PHASE DIST", "SIX-OP FM 1", "SIX-OP FM 2", "SIX-OP FM 3", "WAVE TERRAIN", "STRING MACH", "CHIPTUNE" };

static const char* const kSources[] = { "OFF", "ENV 1", "ENV 2", "ENV 3", "MOD 1", "MOD 2", "VELOCITY", "KEY",
  "WHEEL", "PRESSURE", "FOLLOWER", "RANDOM", "OSC A", "OSC B" };
static const char* const kTrig[] = { "AUTO", "ON", "OFF" };
static const char* const kAmp[] = { "ENVELOPE", "VACTROL", "FOLLOWER", "COMPRESS" };
static const char* const kEnv[] = { "ADSR", "STAGES", "TIDAL" };
static const char* const kSeg[] = { "RAMP", "STEP", "HOLD" };
static const char* const kRange[] = { "SLOW", "FAST" };
static const char* const kSync[] = { "FREE", "8 BARS", "4 BARS", "2 BARS", "1 BAR", "1/2", "1/4", "1/4 T", "1/8", "1/8 T", "1/16", "1/32" };
static const float kSyncBeats[] = { 0, 32, 16, 8, 4, 2, 1, 2.0f / 3, .5f, 1.0f / 3, .25f, .125f };
static const char* const kQuality[] = { "BRIGHT", "COLD", "SUNNY", "SCORCHED" };
static const char* const kVoice[] = { "POLY", "UNISON", "MONO" };

static const char* const kSeqMode[] = { "OFF", "STEPS", "RANDOM", "DRUMS" };
static const char* const kDiv[] = { "1/1", "1/2", "1/4", "1/4 T", "1/8", "1/8 T", "3/32", "1/16", "1/16 T", "1/32" };
static const float kDivBeats[] = { 4, 2, 1, 2.0f / 3, .5f, 1.0f / 3, .375f, .25f, 1.0f / 6, .125f };
static const char* const kKeys[] = { "PLAY ALONG", "TRANSPOSE", "HOLD" };
static const char* const kClock[] = { "HOST", "OWN" };
static const char* const kGates[] = { "COIN", "CLUSTERS", "DRUMS", "TWO COINS", "DIVIDER", "3 STATES", "MARKOV" };
static const char* const kScale[] = { "MAJOR", "MINOR", "PENTATONIC", "PELOG", "BHAIRAV", "SHRI" };
static const char* const kSpan[] = { "2 OCT", "5 OCT" };
static const char* const kBranch[] = { "REST", "OCT UP", "OCT DOWN", "FIFTH UP", "ROLL 2", "ROLL 3", "ACCENT" };
static const char* const kNoteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

bool IsPartParam(int p) { return p < FX_DENSITY || (p >= VOICE_MODE && p <= VOICE_WHEEL) || p >= PART_LEVEL; }
// What later versions added, each block with a set for every part.
struct Block { int first, size; };
static const Block kLate[] = { { SLOT1_SRC, kMatrixSize }, { VEQ_LOW_F, kVoiceEqSize }, { SLOT9_SRC, kMoreSize } };
int HostIndex(int part, int p) {
  if (p >= kNumMain) {
    int at = kNumMain + (kNumParts - 1) * kPartSize;
    for (const Block& b : kLate) { if (p < b.first + b.size) return at + (part > 0 ? part : 0) * b.size + p - b.first; at += kNumParts * b.size; }
  }
  if (part <= 0 || !IsPartParam(p)) return p;
  const int at = p < FX_DENSITY ? p : p <= VOICE_WHEEL ? p - VOICE_MODE + FX_DENSITY
               : p - PART_LEVEL + FX_DENSITY + kNumOld - VOICE_MODE;
  return kNumMain + (part - 1) * kPartSize + at;
}
void FromHost(int i, int* part, int* p) {
  if (i < kNumMain) { *part = 0; *p = i; return; }
  i -= kNumMain;
  if (i >= (kNumParts - 1) * kPartSize) {
    i -= (kNumParts - 1) * kPartSize;
    for (const Block& b : kLate) { if (i < kNumParts * b.size) { *part = i / b.size; *p = b.first + i % b.size; return; } i -= kNumParts * b.size; }
  }
  *part = 1 + i / kPartSize;
  const int at = i % kPartSize, voice = kNumOld - VOICE_MODE;
  *p = at < FX_DENSITY ? at : at < FX_DENSITY + voice ? at - FX_DENSITY + VOICE_MODE : at - FX_DENSITY - voice + PART_LEVEL;
}
float DefaultOf(int part, int p) {
  if (part && p == VOICE_COUNT) return 0;            // part 1 starts with all sixteen
  if (part && p == PART_CHANNEL) return float(part + 1);
  return kParams[p].def;
}

bool IsStepped(Kind k) {
  switch (k) {
    case K_SEMI: case K_INT: case K_ONOFF: case K_SOURCE: case K_MODEL: case K_TRIG: case K_AMPTYPE:
    case K_ENVTYPE: case K_SEGMENT: case K_RANGE: case K_SYNC: case K_QUALITY: case K_VOICEMODE:
    case K_SEQMODE: case K_DIV: case K_KEYS: case K_CLOCK: case K_GATES: case K_SCALE: case K_SPAN: case K_BRANCH:
    case K_NOTE: case K_BPM: case K_CHANNEL: case K_SLOTSRC: case K_DEST: return true;
    default: return false;
  }
}

float FilterHz(float v) { return 16.35f * exp2f(v * 10.4f); }              // 16 Hz to 22 kHz
float EnvSeconds(float v) { return .001f * exp2f(v * 14.0f) - .0005f; }    // 0.5 ms to 16 s
float EqHz(int band, float v) {
  static const float centre[4] = { 100, 400, 2000, 6000 };
  return centre[band] * exp2f((v - .5f) * 4.0f);
}
float EqQ(float v) { return .5f * exp2f(v * 4.0f); }
float SyncBeats(int s) { return kSyncBeats[s < 0 ? 0 : s > 11 ? 11 : s]; }

float DivBeats(int d) { return kDivBeats[d < 0 ? 0 : d > 9 ? 9 : d]; }

static void Hz(float f, char* t, size_t n) {
  if (f < 1000) snprintf(t, n, "%.0f Hz", f); else snprintf(t, n, "%.1f kHz", f * .001f);
}

void FormatParam(int index, float v, char* t, size_t n) {
  const ParamInfo& p = kParams[index];
  const int i = int(lrintf(v));
#define PICK(table) snprintf(t, n, "%s", table[i < 0 ? 0 : i > int(p.max) ? int(p.max) : i])
  switch (p.kind) {
    case K_UNI: snprintf(t, n, "%.0f %%", v * 100); break;
    case K_BIP: snprintf(t, n, "%+.0f %%", v * 100); break;
    case K_SEMI: snprintf(t, n, index == VOICE_BEND ? "%d st" : "%+d st", i); break;
    case K_CENT: snprintf(t, n, "%+.0f ct", v * 100); break;
    case K_HZ: Hz(FilterHz(v), t, n); break;
    case K_TIME: { const float s = EnvSeconds(v);
      if (s < .1f) snprintf(t, n, "%.1f ms", s * 1000); else if (s < 1) snprintf(t, n, "%.0f ms", s * 1000); else snprintf(t, n, "%.1f s", s); break; }
    case K_DB: snprintf(t, n, "%+.1f dB", v * 15); break;
    case K_INT: snprintf(t, n, "%d", i); break;
    case K_ONOFF: snprintf(t, n, "%s", v > .5f ? "ON" : "OFF"); break;
    case K_SOURCE: PICK(kSources); break;
    case K_SLOTSRC: snprintf(t, n, i < NUM_SOURCES ? "%s" : "(%s%d)", i < NUM_SOURCES ? kSources[i] : "", i + 1); break;
    case K_DEST: if (i < kNumDestinations) snprintf(t, n, "%s", kDestinations[i].name); else snprintf(t, n, "(%d)", i + 1); break;
    case K_MODEL: PICK(kModelNames); break;
    case K_TRIG: PICK(kTrig); break;
    case K_AMPTYPE: PICK(kAmp); break;
    case K_ENVTYPE: PICK(kEnv); break;
    case K_SEGMENT: PICK(kSeg); break;
    case K_RANGE: PICK(kRange); break;
    case K_SYNC: PICK(kSync); break;
    case K_QUALITY: PICK(kQuality); break;
    case K_VOICEMODE: PICK(kVoice); break;
    case K_SEQMODE: PICK(kSeqMode); break;
    case K_DIV: PICK(kDiv); break;
    case K_KEYS: PICK(kKeys); break;
    case K_CLOCK: PICK(kClock); break;
    case K_GATES: PICK(kGates); break;
    case K_SCALE: PICK(kScale); break;
    case K_SPAN: PICK(kSpan); break;
    case K_BRANCH: PICK(kBranch); break;
    case K_NOTE: snprintf(t, n, "%s%d", kNoteNames[((i % 12) + 12) % 12], i / 12 - 1); break;
    case K_BPM: snprintf(t, n, "%d BPM", i); break;
    case K_CHANNEL: if (i < 1) snprintf(t, n, "ALL"); else snprintf(t, n, "%d", i); break;
    case K_LENGTH: if (v >= .995f) snprintf(t, n, "TIE"); else snprintf(t, n, "%.0f %%", 5 + v * 95); break;
    case K_EQHZ1: Hz(EqHz(0, v), t, n); break;
    case K_EQHZ2: Hz(EqHz(1, v), t, n); break;
    case K_EQHZ3: Hz(EqHz(2, v), t, n); break;
    case K_EQHZ4: Hz(EqHz(3, v), t, n); break;
    case K_Q: snprintf(t, n, "%.1f", EqQ(v)); break;
    case K_PAN: if (fabsf(v) < .005f) snprintf(t, n, "CENTRE"); else snprintf(t, n, "%c %.0f", v < 0 ? 'L' : 'R', fabsf(v) * 100); break;
    case K_GLIDE: if (v < .005f) snprintf(t, n, "OFF"); else snprintf(t, n, "%.0f ms", 2000 * v * v); break;
    case K_MODE: snprintf(t, n, "%s", v < .17f ? "LOW PASS" : v < .33f ? "LP - BP" : v < .67f ? "BAND PASS" : v < .83f ? "BP - HP" : "HIGH PASS"); break;
  }
#undef PICK
}

}  // namespace xxl
