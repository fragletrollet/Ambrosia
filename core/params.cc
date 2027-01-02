#include "core/params.h"
#include "core/motion.h"
#include "core/worn.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace xxl {

const ParamInfo kParams[NUM_PARAMS] = {
#define X(id, name, label, lo, hi, def, kind) { #id, name, label, lo, hi, def, kind },
  XXL_PARAMS(X) XXL_SHARED(X) XXL_PART(X) XXL_MATRIX(X) XXL_VOICE_EQ(X) XXL_MORE_SLOTS(X) XXL_SEQ2(X) XXL_LAST_SLOTS(X) XXL_CHAIN(X) XXL_LFOS(X) XXL_OWNS(X) XXL_WAVES(X) XXL_TYPE(X) XXL_MODELS(X) XXL_RADIOS(X) XXL_VACTROL(X) XXL_BODY(X) XXL_TOTAL(X) XXL_VFX(X) XXL_FRAME(X) XXL_LEVELS(X) XXL_MOTIONS(X) XXL_FX2(X) XXL_GOES(X) XXL_LOUD(X) XXL_TUNING(X) XXL_DRY(X)
#undef X
};

const Destination kDestinations[] = {
  { "OFF", -1, 0 },
  { "A FREQUENCY", OSC_A_FINE, 48 },
  { "A HARMONICS", OSC_A_HARMONICS, 1 },
  { "A TIMBRE", OSC_A_TIMBRE, 1 },
  { "A MORPH", OSC_A_MORPH, 1 },
  { "A LPG DECAY", OSC_A_DECAY, 1 },
  { "A FM DEPTH", OSC_A_FM, 1 },
  { "A SUB OUT", OSC_A_SUB, 1 },
  { "B FREQUENCY", OSC_B_FINE, 48 },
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
  { "FILTER FREQUENCY", FILTER_FREQ, 1 },
  { "FILTER RESO", FILTER_RESO, 1 },
  { "DRIVE", FILTER_DRIVE, 1 },
  { "FOLD", FILTER_FOLD, 1 },
  { "FILTER MODE", FILTER_MODE, 1 },
  { "FILTER ENV", FILTER_ENV, 1 },
  { "AMP OFFSET", AMP_LEVEL, 1 },
  { "AMP RESPONSE", AMP_RESPONSE, 1 },
  { "PAN", AMP_PAN, 1 },
  { "PORTAMENTO", VOICE_GLIDE, 1 },
  { "MOD 1 FREQUENCY", MOD1_RATE, 1 },
  { "MOD 1 SHAPE", MOD1_SHAPE, 1 },
  { "MOD 1 SLOPE", MOD1_SLOPE, 1 },
  { "MOD 1 SMOOTHNESS", MOD1_SMOOTH, 1 },
  { "MOD 2 FREQUENCY", MOD2_RATE, 1 },
  { "MOD 2 SHAPE", MOD2_SHAPE, 1 },
  { "MOD 2 SLOPE", MOD2_SLOPE, 1 },
  { "MOD 2 SMOOTHNESS", MOD2_SMOOTH, 1 },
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
  // New in 0.10. The voice:
  { "SPREAD", AMP_SPREAD, 1 }, { "MOD 1 SHIFT", MOD1_SHIFT, 2 }, { "MOD 2 SHIFT", MOD2_SHIFT, 2 },
  { "VOICE EQ LOW", VEQ_LOW, 2 }, { "VOICE EQ LO MID", VEQ_LOMID, 2 }, { "VOICE EQ HI MID", VEQ_HIMID, 2 }, { "VOICE EQ HIGH", VEQ_HIGH, 2 },
  // the sequencer of the part,
  { "SEQ TRANSPOSE", ALL_TRANSPOSE, 24 }, { "STEP LENGTH", ALL_LENGTH, 1 }, { "STEP VELOCITY", ALL_VELOCITY, 1 }, { "BRANCH CHANCE", ALL_CHANCE, 1 },
  { "KEYS CHANCE", KEYS_CHANCE, 1 }, { "SEQ LENGTH", SEQ_LENGTH, 15 }, { "SEQ RATE", SEQ_RATE, 9 }, { "SWING", SEQ_SWING, 1 },
  { "SPREAD", RND_SPREAD, 1 }, { "BIAS", RND_BIAS, 1 }, { "RND STEPS", RND_STEPS, 1 }, { "RND JITTER", RND_JITTER, 1 },
  { "DEJA VU", RND_DEJAVU, 1 }, { "GATE BIAS", RND_GATE_BIAS, 1 }, { "GATE LENGTH", RND_WIDTH, 1 },
  { "MAP X", DRUM_X, 1 }, { "MAP Y", DRUM_Y, 1 }, { "CHAOS", DRUM_CHAOS, 1 }, { "FILL 1", DRUM_FILL1, 1 }, { "FILL 2", DRUM_FILL2, 1 }, { "FILL 3", DRUM_FILL3, 1 },
  { "PART LEVEL", PART_LEVEL, 1 }, { "DETUNE", VOICE_DETUNE, 1 },
  // the effects and the master EQ.
  { "FX A DENSITY", FX_DENSITY, 1 }, { "FX A TIME", FX_TIME, 1 }, { "FX A PITCH", FX_PITCH, 24 }, { "FX A SIZE", FX_SIZE, 1 }, { "FX A SHAPE", FX_SHAPE, 1 },
  { "FX A FEEDBACK", FX_FEEDBACK, 1 }, { "FX A DRY/WET", FX_DRYWET, 1 }, { "FX A REVERB", FX_REVERB, 1 }, { "FX A FREEZE", FX_FREEZE, 1 }, { "FX A SEED", FX_SEED, 1 },
  { "MASTER EQ LOW", EQ_LOW, 2 }, { "MASTER EQ LO MID", EQ_LOMID, 2 }, { "MASTER EQ HI MID", EQ_HIMID, 2 }, { "MASTER EQ HIGH", EQ_HIGH, 2 },
  // where the bands of both EQs are
  { "VOICE EQ LOW HZ", VEQ_LOW_F, 1 }, { "VOICE LO MID HZ", VEQ_LOMID_F, 1 }, { "VOICE HI MID HZ", VEQ_HIMID_F, 1 }, { "VOICE EQ HIGH HZ", VEQ_HIGH_F, 1 },
  { "MASTER LOW HZ", EQ_LOW_F, 1 }, { "MASTER LO MID HZ", EQ_LOMID_F, 1 }, { "MASTER HI MID HZ", EQ_HIMID_F, 1 }, { "MASTER HIGH HZ", EQ_HIGH_F, 1 },
  // what every note goes through
  { "NOTE CHANCE", CHAIN_CHANCE, 1 }, { "NOTE RANDOM", CHAIN_RANDOM, 1 }, { "JITTER", CHAIN_TIMING, 1 }, { "FILL", SEQ_FILL, 1 },
#define LFO(n) { "LFO " #n " FREQUENCY", LFO##n##_RATE, 1 }, { "LFO " #n " SHAPE", LFO##n##_SHAPE, 1 }, { "LFO " #n " SLOPE", LFO##n##_SLOPE, 1 }, { "LFO " #n " SMOOTHNESS", LFO##n##_SMOOTH, 1 }
  LFO(1), LFO(2), LFO(3), LFO(4),
#undef LFO
  { "VACTROL STRIKE", AMP_HIT, 1 }, { "VACTROL MATERIAL", AMP_MATERIAL, 1 },
  { "RESONATOR MIX", BODY_MIX, 1 }, { "RESONATOR TUNE", BODY_TUNE, 24 }, { "RESONATOR DECAY", BODY_RING, 1 }, { "RESONATOR STRIKE", BODY_STRIKE, 1 }, { "RESONATOR HARDNESS", BODY_HARD, 1 }, { "RESONATOR POSITION", BODY_PLACE, 1 },
  // how much: the attenuverters of the panel, and those of the lines themselves. A line that opens another line, see MatrixPlan::Make.
  { "A TIMBRE DEPTH", OSC_A_TIMBRE_MOD, 1 }, { "A MORPH DEPTH", OSC_A_MORPH_MOD, 1 }, { "B TIMBRE DEPTH", OSC_B_TIMBRE_MOD, 1 }, { "B MORPH DEPTH", OSC_B_MORPH_MOD, 1 },
  { "A VCA CV", MUL_A_MOD, 1 }, { "B VCA CV", MUL_B_MOD, 1 }, { "RM VCA CV", MUL_AB_MOD, 1 }, { "POST VCA CV", MUL_POST_MOD, 1 },
  { "FILTER MOD", FILTER_MOD, 1 }, { "AMP ENV", AMP_ENV, 1 }, { "AMP MOD", AMP_MOD, 1 }, { "PAN MOD", AMP_PAN_MOD, 1 },
#define LINE(n) { "LINE " #n " DEPTH", SLOT##n##_AMT, 1 }
  LINE(1), LINE(2), LINE(3), LINE(4), LINE(5), LINE(6), LINE(7), LINE(8), LINE(9), LINE(10), LINE(11), LINE(12), LINE(13), LINE(14), LINE(15), LINE(16),
  LINE(17), LINE(18), LINE(19), LINE(20), LINE(21), LINE(22), LINE(23), LINE(24), LINE(25), LINE(26), LINE(27), LINE(28), LINE(29), LINE(30), LINE(31), LINE(32),
#undef LINE
  { "FILTER 2 MIX", VFX_AMOUNT, 1 }, { "FILTER 2 RATE", VFX_MOVE, 1 },
  { "FRAME", FRAME, 1 },
  { "ENV 1 LEVEL", ENV1_LEVEL, 1 }, { "ENV 2 LEVEL", ENV2_LEVEL, 1 }, { "ENV 3 LEVEL", ENV3_LEVEL, 1 }, { "MOD 1 LEVEL", MOD1_LEVEL, 1 }, { "MOD 2 LEVEL", MOD2_LEVEL, 1 },
  { "LFO 1 LEVEL", LFO1_LEVEL, 1 }, { "LFO 2 LEVEL", LFO2_LEVEL, 1 }, { "LFO 3 LEVEL", LFO3_LEVEL, 1 }, { "LFO 4 LEVEL", LFO4_LEVEL, 1 },
  { "FX B DENSITY", FX2_DENSITY, 1 }, { "FX B TIME", FX2_TIME, 1 }, { "FX B PITCH", FX2_PITCH, 24 }, { "FX B SIZE", FX2_SIZE, 1 }, { "FX B SHAPE", FX2_SHAPE, 1 },
  { "FX B FEEDBACK", FX2_FEEDBACK, 1 }, { "FX B DRY/WET", FX2_DRYWET, 1 }, { "FX B REVERB", FX2_REVERB, 1 }, { "FX B FREEZE", FX2_FREEZE, 1 }, { "FX B SEED", FX2_SEED, 1 },
  { "FX INTO", FX_INTO, 1 },
  { "FILTER 1 DRY MIX", FILTER_DRY, 1 },
};
const int kNumDestinations = sizeof(kDestinations) / sizeof(kDestinations[0]);
int LineDestination(int slot) { for (int i = 0; i < kNumDestinations; ++i) if (kDestinations[i].param == SlotParam(slot) + 2) return i; return 0; }

// Panel order: teal bank, pink bank, amber bank.
const char* const kModelNames[24] = {
  "VIRTUAL ANALOG", "WAVESHAPER", "TWO-OP FM", "FORMANT", "HARMONIC", "WAVETABLE", "CHORDS", "SPEECH",
  "SWARM", "NOISE", "PARTICLES", "STRING", "MODAL", "BASS DRUM", "SNARE DRUM", "HI-HAT",
  "VA + FILTER", "PHASE DIST", "SIX-OP FM 1", "SIX-OP FM 2", "SIX-OP FM 3", "WAVE TERRAIN", "STRING MACH", "CHIPTUNE" };

static const char* const kSources[] = { "OFF", "ENV 1", "ENV 2", "ENV 3", "MOD 1", "MOD 2", "VELOCITY", "KEY",
  "WHEEL", "PRESSURE", "FOLLOWER", "RANDOM", "OSC A", "OSC B",
  "STEP CV 1", "STEP CV 2", "STEP GATE", "STEP RAMP", "SEQ POSITION", "BRANCH", "SEQ RANDOM", "SEQ SLIDE", "SEQ NOTE", "SEQ VELOCITY", "LFO 1", "LFO 2", "LFO 3", "LFO 4", "CRACKLE" };
static const char* const kDrum[] = { "KICK", "SNARE", "HAT", "BERNOULLI" };
static const char* const kArp[] = { "OFF", "UP", "DOWN", "UP-DOWN", "RANDOM", "PLAYED ORDER" };
static const char* const kTrig[] = { "AUTO", "ON", "OFF" };
static const char* const kAmp[] = { "ENVELOPE", "VACTROL", "FOLLOWER", "COMPRESS" };
static const char* const kEnv[] = { "ADSR", "MULTISTAGE", "FUNCTION GEN", "RADAR" };
static const char* const kSeg[] = { "RAMP", "STEP", "HOLD" };
static const char* const kRange[] = { "LFO", "AUDIO" };
static const char* const kSync[] = { "FREE", "8 BARS", "4 BARS", "2 BARS", "1 BAR", "1/2", "1/4", "1/4 T", "1/8", "1/8 T", "1/16", "1/32" };
static const float kSyncBeats[] = { 0, 32, 16, 8, 4, 2, 1, 2.0f / 3, .5f, 1.0f / 3, .25f, .125f };
static const char* const kEffects[] = { "GRANULAR", "REVERB", "SPRING REVERB", "VINYL / LO-FI" };
static const char* const kPrograms[] = { "REVERSE SHIFT", "LONG REVERB", "SWELL REVERB", "BRONZE PLATE", "MOD HALL", "SHIMMER UP", "SHIMMER DOWN", "DETUNE HALL", "SPECTRAL", "DIFFUSE DELAY", "BYPASS" };
static const char* const kRadios[] = { "OFF", "WAV PLAYER 1", "WAV PLAYER 2", "GRAND", "UPRIGHT", "TAPE GRAND", "DRUMS", "ADDITIVE" };
static const char* const kVactrols[] = { "GENERIC LPG", "DIODE LPG V1", "DIODE VCA V1", "DIODE VCF V1", "DIODE LPG", "DIODE VCA", "DIODE VCF" };
static const char* const kBodies[] = { "OFF", "WOOD BAR", "CLAY POT", "METAL PLATE", "STEEL STRING", "TINE", "BOWED STRING" };
static const char* const kVoiceFilters[] = { "OFF", "BARBER-POLE", "FORMANT", "LDR PHASER", "SPECTRAL LP" };
static const char* const kPlays[] = { "FREE-RUNNING", "TRIG, LOOP", "TRIG, ONE-SHOT", "TRIG, ONSET" };
static const char* const kQuality[] = { "BRIGHT", "COLD", "SUNNY", "SCORCHED" };
static const char* const kVoice[] = { "POLY", "UNISON", "MONO" };

static const char* const kSeqMode[] = { "OFF", "STEPS", "RANDOM", "DRUMS" };
static const char* const kDiv[] = { "1/1", "1/2", "1/4", "1/4 T", "1/8", "1/8 T", "3/32", "1/16", "1/16 T", "1/32" };
// From 10 on only for patterns: 1/1 dotted and triplet, 1/2 dotted and triplet, 1/4 dotted, 1/8 dotted, 1/32 dotted and triplet.
static const float kDivBeats[kNumRates] = { 4, 2, 1, 2.0f / 3, .5f, 1.0f / 3, .375f, .25f, 1.0f / 6, .125f, 6, 8.0f / 3, 3, 4.0f / 3, 1.5f, .75f, .1875f, 1.0f / 12 };
static const char* const kKeys[] = { "LAYER", "TRANSPOSE", "HOLD" };
static const char* const kClock[] = { "HOST", "INTERNAL" };
static const char* const kGates[] = { "COIN", "CLUSTERS", "DRUMS", "TWO COINS", "DIVIDER", "3 STATES", "MARKOV" };
static const char* const kScale[] = { "MAJOR", "MINOR", "PENTATONIC", "PELOG", "BHAIRAV", "SHRI" };
static const char* const kSpan[] = { "2 OCT", "5 OCT" };
static const char* const kBranch[] = { "REST", "OCT UP", "OCT DOWN", "FIFTH UP", "RATCHET 2", "RATCHET 3", "ACCENT", "RANDOM NOTE", "FIFTH DOWN", "RATCHET 4", "LOW VELOCITY", "ONLY IF BRANCH", "LOCKS ONLY" };
static const char* const kFollow[] = { "AS KEYS", "LAST KEY", "CHORD UP", "CHORD DOWN", "CHORD RND" };
static const char* const kStepTrig[] = { "-", "SEED", "FREEZE", "SEED+FREEZE" };
static const char* const kWhen[] = { "ALWAYS", "IF BRANCH", "IF NOT", "OFF" };
static const char* const kNoteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

bool IsPartParam(int p) { return p < FX_DENSITY || (p >= VOICE_MODE && p <= VOICE_WHEEL) || (p >= PART_LEVEL && p < VOICE1_PAN) || (p >= OSC_A_WAVES && p < FX_TYPE) || (p >= OSC_MODELS && p != VOICE_TOTAL && p != FRAME && p != FRAME_STEPS && p != FRAME_TUNING && (p < FX2_DENSITY || p >= PART_GOES)); }
// What later versions added, each block with a set for every part.
struct Block { int first, size; };
static const Block kLate[] = { { SLOT1_SRC, kMatrixSize }, { VEQ_LOW_F, kVoiceEqSize }, { SLOT9_SRC, kMoreSize }, { SEQ_BRANCH, kSeq2Size }, { SLOT17_SRC, kLastSize }, { CHAIN_FOR, kChainSize }, { LFO1_RATE, kLfoSize } };
int HostIndex(int part, int p) {
  if (p >= FILTER_DRY) return kDryAt + (part > 0 ? part : 0) * kDrySize + p - FILTER_DRY;
  if (p >= FRAME_TUNING) return kTuningAt + p - FRAME_TUNING;
  if (p >= SOUND_LEVEL) return kLoudAt + (part > 0 ? part : 0) * kLoudSize + p - SOUND_LEVEL;
  if (p >= PART_GOES) return kGoesAt + (part > 0 ? part : 0) * kGoesSize + p - PART_GOES;
  if (p >= FX2_DENSITY) return kFx2At + p - FX2_DENSITY;
  if (p >= MOD1_TYPE) return kMotionAt + (part > 0 ? part : 0) * kMotionSize + p - MOD1_TYPE;
  if (p >= ENV1_LEVEL) return kLevelAt + (part > 0 ? part : 0) * kLevelSize + p - ENV1_LEVEL;
  if (p >= FRAME) return kFrameAt + p - FRAME;
  if (p >= VFX_TYPE) return kVfxAt + (part > 0 ? part : 0) * kVfxSize + p - VFX_TYPE;
  if (p >= VOICE_TOTAL) return kTotalAt;
  if (p >= BODY_TYPE) return kBodyAt + (part > 0 ? part : 0) * kBodySize + p - BODY_TYPE;
  if (p >= AMP_VACTROL) return kVactrolAt + (part > 0 ? part : 0) * kVactrolSize + p - AMP_VACTROL;
  if (p >= OSC_A_RADIO) return kRadioAt + (part > 0 ? part : 0) * kRadioSize + p - OSC_A_RADIO;
  if (p >= OSC_MODELS) return kModelsAt + (part > 0 ? part : 0) * kModelsSize + p - OSC_MODELS;
  if (p >= FX_TYPE) return kTypeAt + p - FX_TYPE;
  if (p >= OSC_A_WAVES) return kWavesAt + (part > 0 ? part : 0) * kWavesSize + p - OSC_A_WAVES;
  if (p >= VOICE1_PAN) return kOwnAt + p - VOICE1_PAN;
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
  if (i >= kDryAt) { *part = (i - kDryAt) / kDrySize; *p = FILTER_DRY + (i - kDryAt) % kDrySize; return; }
  if (i >= kTuningAt) { *part = 0; *p = FRAME_TUNING + i - kTuningAt; return; }
  if (i >= kLoudAt) { *part = (i - kLoudAt) / kLoudSize; *p = SOUND_LEVEL + (i - kLoudAt) % kLoudSize; return; }
  if (i >= kGoesAt) { *part = (i - kGoesAt) / kGoesSize; *p = PART_GOES + (i - kGoesAt) % kGoesSize; return; }
  if (i >= kFx2At) { *part = 0; *p = FX2_DENSITY + i - kFx2At; return; }
  if (i >= kMotionAt) { *part = (i - kMotionAt) / kMotionSize; *p = MOD1_TYPE + (i - kMotionAt) % kMotionSize; return; }
  if (i >= kLevelAt) { *part = (i - kLevelAt) / kLevelSize; *p = ENV1_LEVEL + (i - kLevelAt) % kLevelSize; return; }
  if (i >= kFrameAt) { *part = 0; *p = FRAME + i - kFrameAt; return; }
  if (i >= kVfxAt) { *part = (i - kVfxAt) / kVfxSize; *p = VFX_TYPE + (i - kVfxAt) % kVfxSize; return; }
  if (i >= kTotalAt) { *part = 0; *p = VOICE_TOTAL; return; }
  if (i >= kBodyAt) { *part = (i - kBodyAt) / kBodySize; *p = BODY_TYPE + (i - kBodyAt) % kBodySize; return; }
  if (i >= kVactrolAt) { *part = (i - kVactrolAt) / kVactrolSize; *p = AMP_VACTROL + (i - kVactrolAt) % kVactrolSize; return; }
  if (i >= kRadioAt) { *part = (i - kRadioAt) / kRadioSize; *p = OSC_A_RADIO + (i - kRadioAt) % kRadioSize; return; }
  if (i >= kModelsAt) { *part = (i - kModelsAt) / kModelsSize; *p = OSC_MODELS + (i - kModelsAt) % kModelsSize; return; }
  if (i >= kTypeAt) { *part = 0; *p = FX_TYPE + i - kTypeAt; return; }
  if (i >= kWavesAt) { *part = (i - kWavesAt) / kWavesSize; *p = OSC_A_WAVES + (i - kWavesAt) % kWavesSize; return; }
  if (i >= kOwnAt) { *part = 0; *p = VOICE1_PAN + i - kOwnAt; return; }
  i -= kNumMain;
  if (i >= (kNumParts - 1) * kPartSize) {
    i -= (kNumParts - 1) * kPartSize;
    for (const Block& b : kLate) { if (i < kNumParts * b.size) { *part = i / b.size; *p = b.first + i % b.size; return; } i -= kNumParts * b.size; }
  }
  *part = 1 + i / kPartSize;
  const int at = i % kPartSize, voice = kNumOld - VOICE_MODE;
  *p = at < FX_DENSITY ? at : at < FX_DENSITY + voice ? at - FX_DENSITY + VOICE_MODE : at - FX_DENSITY - voice + PART_LEVEL;
}
float HostMax(int p) { return kParams[p].kind == K_DEST ? kHostDestinations - 1 : kParams[p].max; }
float ToHost(int p, float v) { return kParams[p].kind == K_DEST && v >= kHostDestinations ? v - kHostDestinations + .5f : v; }
float OfHost(int p, float v) {
  if (kParams[p].kind != K_DEST) return v;
  const float below = floorf(v), to = below + kHostDestinations;
  return fabsf(v - below - .5f) < .02f && to < kNumDestinations ? to : roundf(v);
}
float DefaultOf(int part, int p) {
  if (part && p == VOICE_COUNT) return 0;            // part 1 starts with all sixteen
  if (part && p == PART_CHANNEL) return float(part + 1);
  return kParams[p].def;
}

float MissingOf(int part, int p) { return p == OSC_A_WAVES || p == OSC_B_WAVES || p == OSC_MODELS || p == AMP_VACTROL ? 0 : p == FRAME_TUNING ? TUNING_AS_BEFORE : DefaultOf(part, p); }      // it sounds as it did

bool IsStepped(Kind k) {
  switch (k) {
    case K_SEMI: case K_INT: case K_ONOFF: case K_SOURCE: case K_MODEL: case K_TRIG: case K_AMPTYPE:
    case K_ENVTYPE: case K_SEGMENT: case K_RANGE: case K_SYNC: case K_QUALITY: case K_VOICEMODE:
    case K_SEQMODE: case K_DIV: case K_KEYS: case K_CLOCK: case K_GATES: case K_SCALE: case K_SPAN: case K_BRANCH:
    case K_NOTE: case K_BPM: case K_CHANNEL: case K_SLOTSRC: case K_DEST:
    case K_VARY: case K_FOLLOW: case K_STEPTRIG: case K_WHEN: case K_EVERY: case K_LOCKSTEP: case K_LOCKTO: case K_CHAINFOR: case K_COND: case K_DRUM: case K_ARP: case K_WAVES: case K_TRAVEL: case K_FXTYPE: case K_FXPROGRAM: case K_RADIO: case K_PLAYS: case K_DIAL: case K_VACTROL: case K_BODY: case K_VFX: case K_ORDER: case K_GOES: case K_TUNING: case K_MOTION: return true;
    default: return false;
  }
}

float TopOf(int p) {
  switch (kParams[p].kind) {
    case K_SLOTSRC: case K_SOURCE: return NUM_SLOT_SOURCES - 1;
    case K_COND: return kNumWhens - 1;
    case K_ARP: return kNumArps - 1;
    case K_FXTYPE: return kNumEffects - 1;
    case K_FXPROGRAM: return std::max(int(kNumPrograms), int(worn::kNumGroups)) - 1;      // ODDCOAST has programs, WORN has groups
    case K_RADIO: return 7;
    case K_PLAYS: return 3;
    case K_VACTROL: return kNumVactrols - 1;
    case K_BODY: return kNumBodies - 1;
    case K_VFX: return kNumVoiceFilters - 1;
    case K_MOTION: return kNumMotions - 1;
    case K_DEST: return float(kNumDestinations - 1);
    case K_BRANCH: return kNumBranches - 1;
    case K_VARY: return kNumBranches;
    case K_FOLLOW: return 4;
    case K_STEPTRIG: return 3;
    case K_WHEN: return 2;
    case K_EVERY: return kNumEvery - 1;
    default: return kParams[p].max;
  }
}

void EveryOf(int i, int* which, int* of) {
  *of = 2;
  for (--i; i >= *of; ++*of) i -= *of;
  *which = i + 1;
}
bool IsTime(int w, float draw, long round, bool out) {
  if (w <= W_ALWAYS || w >= kNumWhens) return true;
  if (w < W_ROUND) return draw < .1f * w;
  if (w >= W_ELSE) return out == (w == W_ELSE);
  int which, of; EveryOf(w - W_ROUND + 1, &which, &of);
  const long r = round % of;
  return (r < 0 ? r + of : r) == which - 1;
}
bool IsLockable(int p) {
  return p >= 0 && (p == FRAME || IsLineDepth(p) || p <= FX_SEED || (p >= OSC_A_RADIO && p != VOICE_TOTAL && p != FRAME_STEPS && p != FRAME_TUNING && p != FX2_TYPE && p != FX2_PROGRAM && p != FX_ORDER && p != PART_GOES) || (p >= CHAIN_CHANCE && p < VOICE1_PAN && p != PART_MUTE && p != PATTERN) || (p > FX_SEED && p < EQ_ON) || p == VOICE_DETUNE || p == VOICE_GLIDE || (p >= VEQ_LOW && p <= VEQ_HIGH) || (p >= VEQ_LOW_F && p <= VEQ_HIMID_Q) || p == RND_SPREAD || p == RND_BIAS || p == RND_DEJAVU || p == RND_SCALE || (p >= DRUM_X && p <= DRUM_CHAOS) || p == SEQ_SWING);
}
// Steps keep a place between the first and the last choice. Choices that came later must not move the others, so they have the
// places half way between those: the first new source is between OFF and ENV 1.
static bool Grows(int p) { const Kind k = kParams[p].kind; return k == K_SOURCE || k == K_SLOTSRC || k == K_PLAYS || k == K_FXPROGRAM || k == K_ENVTYPE || k == K_VACTROL; }
float PlaceOf(int p, float v) {
  const float top = LockTop(p), lo = kParams[p].min;
  if (v > top && kParams[p].kind == K_FXPROGRAM) return (v - top) / 32;      // room for all there will ever be, and never where one of the first four is
  if (v > top && Grows(p)) return (v - top - .5f) / top;
  return std::min(1.0f, (v - lo) / (top - lo));
}
// Songs keep the value of a step as a place between 0 and this. It must not grow with the lists. RADIO: PIANO came later, and a step cannot
// choose it. BODY and TYPE of the filter: all they will ever have room for, limited to what exists.
float LockTop(int p) {
  switch (kParams[p].kind) { case K_SOURCE: case K_SLOTSRC: return SRC_LFO4; case K_RADIO: case K_PLAYS: case K_ENVTYPE: return 2; case K_VACTROL: return VACTROL_FILTER; case K_BODY: case K_VFX: case K_MOTION: return kParams[p].max; case K_FXPROGRAM: return FX_GONG; default: return TopOf(p); }
}
float StepTop(int p) { return kParams[p].kind == K_RADIO ? LockTop(p) : TopOf(p); }
float LockedValue(int p, float place) {
  if (Grows(p)) for (int i = int(LockTop(p)) + 1; i <= int(TopOf(p)); ++i) if (fabsf(place - PlaceOf(p, float(i))) < 1e-5f) return float(i);
  const float lo = kParams[p].min, v = lo + (place < 0 ? 0 : place > 1 ? 1 : place) * (LockTop(p) - lo);
  return IsStepped(kParams[p].kind) ? std::min(TopOf(p), roundf(v)) : v;
}

float FilterHz(float v) { return 16.35f * exp2f(v * 10.4f); }              // 16 Hz to 22 kHz
float EnvSeconds(float v) { return .001f * exp2f(v * 14.0f) - .0005f; }    // 0.5 ms to 16 s
float EqHz(int band, float v) {
  static const float centre[4] = { 100, 400, 2000, 6000 };
  return centre[band] * exp2f((v - .5f) * 4.0f);
}
float EqQ(float v) { return .5f * exp2f(v * 4.0f); }
float SyncBeats(int s) { return kSyncBeats[s < 0 ? 0 : s > 11 ? 11 : s]; }

float DivBeats(int d) { return kDivBeats[d < 0 ? 0 : d >= kNumRates ? kNumRates - 1 : d]; }

static void Hz(float f, char* t, size_t n) {
  if (f < 1000) snprintf(t, n, "%.0f Hz", f); else snprintf(t, n, "%.1f kHz", f * .001f);
}

void FormatParam(int index, float v, char* t, size_t n) {
  const ParamInfo& p = kParams[index];
  const int i = int(lrintf(v));
#define PICK(table) snprintf(t, n, "%s", table[i < 0 ? 0 : i > int(p.max) ? int(p.max) : i])
  // Ranges with room for later: the places that are not used yet show a number.
#define SOME(table, k, count) if ((k) >= 0 && (k) < (count)) snprintf(t, n, "%s", table[k]); else snprintf(t, n, "(%d)", i + 1)
  switch (p.kind) {
    case K_UNI: snprintf(t, n, "%.0f %%", v * 100); break;
    case K_BIP: snprintf(t, n, "%+.0f %%", v * 100); break;
    case K_SEMI: snprintf(t, n, index == VOICE_BEND ? "%d st" : "%+d st", i); break;
    case K_OCT: snprintf(t, n, "%+.2f oct", v * 2); break;
    case K_CENT: snprintf(t, n, "%+.0f ct", v * 100); break;
    case K_HZ: Hz(FilterHz(v), t, n); break;
    case K_TIME: { const float s = EnvSeconds(v);
      if (s < .1f) snprintf(t, n, "%.1f ms", s * 1000); else if (s < 1) snprintf(t, n, "%.0f ms", s * 1000); else snprintf(t, n, "%.1f s", s); break; }
    case K_DB: snprintf(t, n, "%+.1f dB", v * 15); break;
    case K_INT: snprintf(t, n, "%d", i); break;
    case K_ONOFF: snprintf(t, n, "%s", v > .5f ? "ON" : "OFF"); break;
    case K_DRUM: PICK(kDrum); break;
    case K_ARP: SOME(kArp, i, kNumArps); break;
    case K_COND:
      if (i <= 0) snprintf(t, n, "ALWAYS"); else if (i < W_ROUND) snprintf(t, n, "%d %%", 10 * i);
      else if (i < W_ELSE) { int a, b; EveryOf(i - W_ROUND + 1, &a, &b); snprintf(t, n, "%d OF %d", a, b); }
      else snprintf(t, n, "%s", i == W_ELSE ? "WITH ELSE" : i == W_NOT_ELSE ? "NOT ELSE" : "-");
      break;
    case K_SOURCE: case K_SLOTSRC: snprintf(t, n, i < NUM_SLOT_SOURCES ? "%s" : "(%s%d)", i < NUM_SLOT_SOURCES ? kSources[i] : "", i + 1); break;
    case K_DEST: if (i < kNumDestinations) snprintf(t, n, "%s", kDestinations[i].name); else snprintf(t, n, "(%d)", i + 1); break;
    case K_MODEL: PICK(kModelNames); break;
    case K_TRIG: PICK(kTrig); break;
    case K_TOTAL: snprintf(t, n, "%d", VoicesOf(v)); break;
    case K_TRAVEL: snprintf(t, n, "%s", i ? "MORPH" : "FIXED"); break;
    case K_WAVES: snprintf(t, n, "%s", i ? "CLEAN" : "ORIGINAL"); break;
    case K_AMPTYPE: PICK(kAmp); break;
    case K_ENVTYPE: PICK(kEnv); break;
    case K_SEGMENT: PICK(kSeg); break;
    case K_RANGE: PICK(kRange); break;
    case K_SYNC: PICK(kSync); break;
    case K_QUALITY: PICK(kQuality); break;
    case K_FXTYPE: SOME(kEffects, i, kNumEffects); break;
    case K_FXPROGRAM: SOME(kPrograms, i, kNumPrograms); break;
    case K_ORDER: snprintf(t, n, "%s", i ? "FX2 > FX1" : "FX1 > FX2"); break;
    case K_TUNING: snprintf(t, n, "%s", i == TUNING_IN_KEY ? "IN KEY" : i == TUNING_TAPE ? "TAPE" : "OFF"); break;
    case K_GOES: snprintf(t, n, "%s", i ? "FX2" : "FX1"); break;
    case K_RADIO: SOME(kRadios, i, 8); break;
    case K_PLAYS: SOME(kPlays, i, 3); break;
    case K_VACTROL: SOME(kVactrols, i, kNumVactrols); break;
    case K_BODY: SOME(kBodies, i, kNumBodies); break;
    case K_MOTION: SOME(kMotionNames, i, kNumMotions); break;
    case K_VFX: SOME(kVoiceFilters, i, kNumVoiceFilters); break;
    case K_DIAL: snprintf(t, n, "%s", i ? "MASTER" : "SLAVE"); break;
    case K_VOICEMODE: PICK(kVoice); break;
    case K_SEQMODE: PICK(kSeqMode); break;
    case K_DIV: PICK(kDiv); break;
    case K_KEYS: PICK(kKeys); break;
    case K_CLOCK: PICK(kClock); break;
    case K_GATES: PICK(kGates); break;
    case K_SCALE: PICK(kScale); break;
    case K_SPAN: PICK(kSpan); break;
    case K_BRANCH: SOME(kBranch, i, kNumBranches); break;
    case K_VARY: if (i < 1) snprintf(t, n, "STEP DEFAULT"); else SOME(kBranch, i - 1, kNumBranches); break;
    case K_FOLLOW: SOME(kFollow, i, 5); break;
    case K_STEPTRIG: SOME(kStepTrig, i, 4); break;
    case K_WHEN: PICK(kWhen); break;
    case K_CHAINFOR: snprintf(t, n, "%s", i < 1 ? "SEQ" : i < 2 ? "MIDI" : "SEQ + MIDI"); break;
    case K_EVERY: if (i > 0 && i < kNumEvery) { int a, b; EveryOf(i, &a, &b); snprintf(t, n, "%d:%d", a, b); } else snprintf(t, n, i ? "(%d)" : "-", i + 1); break;
    case K_LOCKSTEP: if (!i) snprintf(t, n, "-"); else snprintf(t, n, i > 16 ? "STEP %d IF" : "STEP %d", (i - 1) % 16 + 1); break;
    case K_LOCKTO: snprintf(t, n, "%.24s", i > 0 && i <= NUM_PARAMS ? kParams[i - 1].name : "-"); break;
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
#undef SOME
}

}  // namespace xxl
