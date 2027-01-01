// Every parameter of the instrument. No plugin code in here: the firmware can use the same table.
// There are kNumParts parts. The table lists one part and what all parts share; see HostIndex.
#pragma once
#include <cstddef>

namespace xxl {

enum Kind : unsigned char {
  K_UNI,      // 0..1 as percent
  K_BIP,      // -1..1 as percent
  K_SEMI,     // whole semitones
  K_CENT,     // -1..1 as cents
  K_HZ,       // 0..1 as filter frequency
  K_TIME,     // 0..1 as envelope time
  K_DB,       // -1..1 as +/-15 dB
  K_INT,      // whole number
  K_ONOFF,
  K_SOURCE, K_MODEL, K_TRIG, K_AMPTYPE, K_ENVTYPE, K_SEGMENT, K_RANGE, K_SYNC, K_QUALITY, K_VOICEMODE,
  K_EQHZ1, K_EQHZ2, K_EQHZ3, K_EQHZ4, K_Q, K_PAN, K_GLIDE, K_MODE,
  K_SEQMODE, K_DIV, K_KEYS, K_CLOCK, K_GATES, K_SCALE, K_SPAN, K_BRANCH, K_NOTE, K_BPM, K_CHANNEL, K_LENGTH,
  K_SLOTSRC, K_DEST
};

struct ParamInfo {
  const char* symbol;
  const char* name;
  const char* label;   // short name for the panel display
  float min, max, def;
  Kind kind;
};

#define XXL_OSC(X, L, model, tune, h, t, m) \
  X(OSC_##L##_TUNE, "Osc " #L " Frequency", "FREQUENCY", -48, 48, tune, K_SEMI) \
  X(OSC_##L##_HARMONICS, "Osc " #L " Harmonics", "HARMONICS", 0, 1, h, K_UNI) \
  X(OSC_##L##_TIMBRE, "Osc " #L " Timbre", "TIMBRE", 0, 1, t, K_UNI) \
  X(OSC_##L##_MORPH, "Osc " #L " Morph", "MORPH", 0, 1, m, K_UNI) \
  X(OSC_##L##_TIMBRE_MOD, "Osc " #L " Timbre mod", "TIMBRE MOD", -1, 1, 0, K_BIP) \
  X(OSC_##L##_FM, "Osc " #L " FM", "FM", -1, 1, 0, K_BIP) \
  X(OSC_##L##_MORPH_MOD, "Osc " #L " Morph mod", "MORPH MOD", -1, 1, 0, K_BIP) \
  X(OSC_##L##_MODEL, "Osc " #L " Model", "MODEL", 0, 23, model, K_MODEL) \
  X(OSC_##L##_FINE, "Osc " #L " Fine", "FINE", -1, 1, 0, K_CENT) \
  X(OSC_##L##_SUB, "Osc " #L " Sub out", "SUB OUT", 0, 1, 0, K_UNI) \
  X(OSC_##L##_DRIFT, "Osc " #L " Drift", "DRIFT", 0, 1, .05f, K_UNI) \
  X(OSC_##L##_TRIG, "Osc " #L " Trigger", "TRIGGER", 0, 2, 0, K_TRIG) \
  X(OSC_##L##_DECAY, "Osc " #L " LPG decay", "DECAY", 0, 1, .5f, K_UNI) \
  X(OSC_##L##_COLOUR, "Osc " #L " LPG colour", "COLOUR", 0, 1, .5f, K_UNI) \
  X(OSC_##L##_TIMBRE_SRC, "Osc " #L " Timbre source", "TIMBRE SRC", 0, 13, 2, K_SOURCE) \
  X(OSC_##L##_FM_SRC, "Osc " #L " FM source", "FM SRC", 0, 13, 4, K_SOURCE) \
  X(OSC_##L##_MORPH_SRC, "Osc " #L " Morph source", "MORPH SRC", 0, 13, 4, K_SOURCE)

#define XXL_SEG(X, E, N, time, shape, type) \
  X(ENV##E##_TIME##N, "Env " #E " Time " #N, "TIME " #N, 0, 1, time, K_TIME) \
  X(ENV##E##_SHAPE##N, "Env " #E " Shape " #N, "SHAPE " #N, 0, 1, shape, K_UNI) \
  X(ENV##E##_SEG##N, "Env " #E " Segment " #N, "TYPE " #N, 0, 2, type, K_SEGMENT)

#define XXL_ENV(X, E, a, d, s, r) \
  X(ENV##E##_TYPE, "Env " #E " Type", "TYPE", 0, 2, 0, K_ENVTYPE) \
  XXL_SEG(X, E, 1, a, .5f, 0) XXL_SEG(X, E, 2, d, .3f, 0) XXL_SEG(X, E, 3, s, .5f, 2) \
  XXL_SEG(X, E, 4, r, .3f, 0) XXL_SEG(X, E, 5, 0, .5f, 0) XXL_SEG(X, E, 6, 0, .5f, 0) \
  X(ENV##E##_COUNT, "Env " #E " Segments", "SEGMENTS", 1, 6, 4, K_INT) \
  X(ENV##E##_LOOP_FROM, "Env " #E " Loop from", "LOOP FROM", 0, 6, 3, K_INT) \
  X(ENV##E##_LOOP_TO, "Env " #E " Loop to", "LOOP TO", 0, 6, 3, K_INT)

#define XXL_MOD(X, M, rate) \
  X(MOD##M##_RATE, "Mod " #M " Rate", "RATE", 0, 1, rate, K_UNI) \
  X(MOD##M##_SHAPE, "Mod " #M " Shape", "SHAPE", 0, 1, .5f, K_UNI) \
  X(MOD##M##_SLOPE, "Mod " #M " Slope", "SLOPE", 0, 1, .5f, K_UNI) \
  X(MOD##M##_SMOOTH, "Mod " #M " Smooth", "SMOOTH", 0, 1, .5f, K_UNI) \
  X(MOD##M##_SHIFT, "Mod " #M " Shift", "SHIFT", -1, 1, 0, K_BIP) \
  X(MOD##M##_RANGE, "Mod " #M " Range", "RANGE", 0, 1, 0, K_RANGE) \
  X(MOD##M##_CYCLE, "Mod " #M " Cycle", "CYCLE", 0, 1, 1, K_ONOFF) \
  X(MOD##M##_SYNC, "Mod " #M " Tempo sync", "SYNC", 0, 11, 0, K_SYNC)

#define XXL_PARAMS(X) \
  XXL_OSC(X, A, 0, 0, .5f, .5f, .5f) \
  X(MUL_A, "Mix A Level", "A LEVEL", -1, 1, .8f, K_BIP) \
  X(MUL_A_MOD, "Mix A VCA CV", "A VCA CV", -1, 1, 0, K_BIP) \
  X(MUL_B, "Mix B Level", "B LEVEL", -1, 1, 0, K_BIP) \
  X(MUL_B_MOD, "Mix B VCA CV", "B VCA CV", -1, 1, 0, K_BIP) \
  X(MUL_AB, "RM Level", "RM LEVEL", -1, 1, 0, K_BIP) \
  X(MUL_AB_MOD, "RM VCA CV", "RM VCA CV", -1, 1, 0, K_BIP) \
  X(MUL_POST, "Post Level", "POST LEVEL", -1, 1, 1, K_BIP) \
  X(MUL_POST_MOD, "Post VCA CV", "POST VCA CV", -1, 1, 0, K_BIP) \
  X(MUL_A_SRC, "Mix A CV source", "A CV SRC", 0, 13, 4, K_SOURCE) \
  X(MUL_B_SRC, "Mix B CV source", "B CV SRC", 0, 13, 4, K_SOURCE) \
  X(MUL_AB_SRC, "RM CV source", "RM CV SRC", 0, 13, 2, K_SOURCE) \
  X(MUL_POST_SRC, "Post CV source", "POST CV SRC", 0, 13, 13, K_SOURCE) \
  XXL_OSC(X, B, 0, 0, .5f, .5f, .5f) \
  X(FILTER_FREQ, "Filter Frequency", "FREQUENCY", 0, 1, .75f, K_HZ) \
  X(FILTER_RESO, "Filter Resonance", "RESONANCE", 0, 1, .1f, K_UNI) \
  X(FILTER_MODE, "Filter Mode", "MODE", 0, 1, 0, K_MODE) \
  X(FILTER_ENV, "Filter Envelope", "ENV", -1, 1, .3f, K_BIP) \
  X(FILTER_KEY, "Filter Key", "KEY", 0, 1, .3f, K_UNI) \
  X(FILTER_DRIVE, "Filter Drive", "DRIVE", 0, 1, .25f, K_UNI) \
  X(FILTER_FOLD, "Filter Fold", "FOLD", 0, 1, 0, K_UNI) \
  X(FILTER_ENV_SRC, "Filter env source", "ENV SRC", 0, 13, 2, K_SOURCE) \
  X(FILTER_MOD, "Filter Mod", "MOD", -1, 1, 0, K_BIP) \
  X(FILTER_MOD_SRC, "Filter mod source", "MOD SRC", 0, 13, 4, K_SOURCE) \
  X(AMP_RESPONSE, "Amp Response", "RESPONSE", 0, 1, .7f, K_UNI) \
  X(AMP_TYPE, "Amp Type", "TYPE", 0, 3, 0, K_AMPTYPE) \
  X(AMP_ENV, "Amp Envelope", "ENV", 0, 1, 1, K_UNI) \
  X(AMP_VEL, "Amp Velocity", "VEL", 0, 1, .5f, K_UNI) \
  X(AMP_MOD, "Amp Mod", "MOD", 0, 1, 0, K_UNI) \
  X(AMP_LEVEL, "Amp Level", "LEVEL", 0, 1, 0, K_UNI) \
  X(AMP_PAN, "Pan", "PAN", -1, 1, 0, K_PAN) \
  X(AMP_SPREAD, "Stereo spread", "SPREAD", 0, 1, .4f, K_UNI) \
  X(AMP_FX, "FX send", "FX SEND", 0, 1, .35f, K_UNI) \
  X(AMP_ENV_SRC, "Amp env source", "ENV SRC", 0, 13, 1, K_SOURCE) \
  X(AMP_MOD_SRC, "Amp mod source", "MOD SRC", 0, 13, 4, K_SOURCE) \
  X(AMP_PAN_MOD, "Pan mod", "PAN MOD", -1, 1, 0, K_BIP) \
  X(AMP_PAN_SRC, "Pan source", "PAN SRC", 0, 13, 5, K_SOURCE) \
  X(VEQ_LOW, "Voice EQ low", "LOW", -1, 1, 0, K_DB) \
  X(VEQ_LOMID, "Voice EQ lo mid", "LO MID", -1, 1, 0, K_DB) \
  X(VEQ_HIMID, "Voice EQ hi mid", "HI MID", -1, 1, 0, K_DB) \
  X(VEQ_HIGH, "Voice EQ high", "HIGH", -1, 1, 0, K_DB) \
  XXL_ENV(X, 1, .05f, .45f, .8f, .35f) \
  XXL_ENV(X, 2, .02f, .5f, .3f, .4f) \
  XXL_ENV(X, 3, .3f, .5f, .5f, .5f) \
  XXL_MOD(X, 1, .55f) \
  XXL_MOD(X, 2, .35f) \
  X(FX_DENSITY, "FX Density", "DENSITY", 0, 1, .85f, K_UNI) \
  X(FX_TIME, "FX Time", "TIME", 0, 1, .05f, K_UNI) \
  X(FX_PITCH, "FX Pitch", "PITCH", -24, 24, 0, K_SEMI) \
  X(FX_SIZE, "FX Size", "SIZE", 0, 1, .7f, K_UNI) \
  X(FX_SHAPE, "FX Shape", "SHAPE", 0, 1, .5f, K_UNI) \
  X(FX_FEEDBACK, "FX Feedback", "FEEDBACK", 0, 1, .2f, K_UNI) \
  X(FX_DRYWET, "FX Dry/wet", "DRY/WET", 0, 1, .5f, K_UNI) \
  X(FX_REVERB, "FX Reverb", "REVERB", 0, 1, .4f, K_UNI) \
  X(FX_QUALITY, "FX Quality", "QUALITY", 0, 3, 0, K_QUALITY) \
  X(FX_FREEZE, "FX Freeze", "FREEZE", 0, 1, 0, K_ONOFF) \
  X(FX_SEED, "FX Seed", "SEED", 0, 1, 0, K_ONOFF) \
  X(FX_TIME_RND, "FX Time random", "TIME RND", -1, 1, .3f, K_BIP) \
  X(FX_PITCH_RND, "FX Pitch random", "PITCH RND", -1, 1, 0, K_BIP) \
  X(FX_SIZE_RND, "FX Size random", "SIZE RND", -1, 1, 0, K_BIP) \
  X(FX_SHAPE_RND, "FX Shape random", "SHAPE RND", -1, 1, 0, K_BIP) \
  X(EQ_LOW, "Master EQ low", "LOW", -1, 1, 0, K_DB) \
  X(EQ_LOMID, "Master EQ lo mid", "LO MID", -1, 1, 0, K_DB) \
  X(EQ_HIMID, "Master EQ hi mid", "HI MID", -1, 1, 0, K_DB) \
  X(EQ_HIGH, "Master EQ high", "HIGH", -1, 1, 0, K_DB) \
  X(EQ_LOW_F, "Master EQ low frequency", "LOW FREQ", 0, 1, .5f, K_EQHZ1) \
  X(EQ_LOMID_F, "Master EQ lo mid frequency", "LO MID FRQ", 0, 1, .5f, K_EQHZ2) \
  X(EQ_HIMID_F, "Master EQ hi mid frequency", "HI MID FRQ", 0, 1, .5f, K_EQHZ3) \
  X(EQ_HIGH_F, "Master EQ high frequency", "HIGH FREQ", 0, 1, .5f, K_EQHZ4) \
  X(EQ_LOMID_Q, "Master EQ lo mid Q", "LO MID Q", 0, 1, .2f, K_Q) \
  X(EQ_HIMID_Q, "Master EQ hi mid Q", "HI MID Q", 0, 1, .2f, K_Q) \
  X(EQ_ON, "Master EQ on", "EQ", 0, 1, 1, K_ONOFF) \
  X(VOLUME, "Volume", "VOLUME", 0, 1, .7f, K_UNI) \
  X(VOICE_MODE, "Voice mode", "MODE", 0, 2, 0, K_VOICEMODE) \
  X(VOICE_COUNT, "Voices", "VOICES", 0, 16, 16, K_INT) \
  X(VOICE_DETUNE, "Unison detune", "DETUNE", 0, 1, .2f, K_UNI) \
  X(VOICE_GLIDE, "Glide", "GLIDE", 0, 1, 0, K_GLIDE) \
  X(VOICE_BEND, "Bend range", "BEND", 0, 24, 2, K_SEMI) \
  X(VOICE_WHEEL, "Mod wheel to filter", "WHEEL>FLT", -1, 1, 0, K_BIP)

// Shared by all parts, new in 0.2.
#define XXL_SHARED(X) \
  X(SEQ_PLAY, "Sequencer play", "PLAY", 0, 1, 0, K_ONOFF) \
  X(SEQ_CLOCK, "Sequencer clock", "CLOCK", 0, 1, 0, K_CLOCK) \
  X(SEQ_TEMPO, "Sequencer tempo", "TEMPO", 40, 240, 120, K_BPM)

#define XXL_STEP(X, N) \
  X(STEP##N##_ON, "Step " #N " On", "STEP", 0, 1, 0, K_ONOFF) \
  X(STEP##N##_NOTE, "Step " #N " Note", "NOTE", -36, 36, 0, K_SEMI) \
  X(STEP##N##_VEL, "Step " #N " Velocity", "VELOCITY", 0, 1, .8f, K_UNI) \
  X(STEP##N##_GATE, "Step " #N " Length", "LENGTH", 0, 1, .5f, K_LENGTH) \
  X(STEP##N##_CHANCE, "Step " #N " Branch chance", "CHANCE", 0, 1, 0, K_UNI) \
  X(STEP##N##_BRANCH, "Step " #N " Branch to", "BRANCH TO", 0, 6, 0, K_BRANCH)

// One set for every part, new in 0.2.
#define XXL_PART(X) \
  X(PART_LEVEL, "Part Level", "LEVEL", 0, 1, .8f, K_UNI) \
  X(PART_CHANNEL, "Part MIDI channel", "CHANNEL", 0, 16, 0, K_CHANNEL) \
  X(SEQ_MODE, "Seq Mode", "MODE", 0, 3, 0, K_SEQMODE) \
  X(SEQ_LENGTH, "Seq Length", "LENGTH", 1, 16, 16, K_INT) \
  X(SEQ_RATE, "Seq Rate", "RATE", 0, 9, 7, K_DIV) \
  X(SEQ_SWING, "Seq Swing", "SWING", 0, 1, 0, K_UNI) \
  X(SEQ_ROOT, "Seq Root", "ROOT", 12, 96, 48, K_NOTE) \
  X(SEQ_KEYS, "Seq Keys", "KEYS", 0, 2, 0, K_KEYS) \
  X(RND_SPREAD, "Random Spread", "SPREAD", 0, 1, .5f, K_UNI) \
  X(RND_BIAS, "Random Bias", "BIAS", 0, 1, .5f, K_UNI) \
  X(RND_STEPS, "Random Steps", "STEPS", 0, 1, .4f, K_UNI) \
  X(RND_JITTER, "Random Jitter", "JITTER", 0, 1, 0, K_UNI) \
  X(RND_DEJAVU, "Random Deja vu", "DEJA VU", 0, 1, 0, K_UNI) \
  X(RND_GATES, "Random Gate model", "GATES", 0, 6, 0, K_GATES) \
  X(RND_GATE_BIAS, "Random Gate bias", "GATE BIAS", 0, 1, .5f, K_UNI) \
  X(RND_WIDTH, "Random Gate length", "GATE LEN", 0, 1, .5f, K_UNI) \
  X(RND_LINES, "Random Lines", "LINES", 1, 3, 2, K_INT) \
  X(RND_SCALE, "Random Scale", "SCALE", 0, 5, 1, K_SCALE) \
  X(RND_RANGE, "Random Range", "RANGE", 0, 1, 0, K_SPAN) \
  X(DRUM_X, "Drums Map X", "MAP X", 0, 1, .5f, K_UNI) \
  X(DRUM_Y, "Drums Map Y", "MAP Y", 0, 1, .5f, K_UNI) \
  X(DRUM_CHAOS, "Drums Chaos", "CHAOS", 0, 1, 0, K_UNI) \
  X(DRUM_FILL1, "Drums Fill 1", "FILL 1", 0, 1, .5f, K_UNI) \
  X(DRUM_FILL2, "Drums Fill 2", "FILL 2", 0, 1, .5f, K_UNI) \
  X(DRUM_FILL3, "Drums Fill 3", "FILL 3", 0, 1, .5f, K_UNI) \
  XXL_STEP(X, 1) XXL_STEP(X, 2) XXL_STEP(X, 3) XXL_STEP(X, 4) XXL_STEP(X, 5) XXL_STEP(X, 6) XXL_STEP(X, 7) XXL_STEP(X, 8) \
  XXL_STEP(X, 9) XXL_STEP(X, 10) XXL_STEP(X, 11) XXL_STEP(X, 12) XXL_STEP(X, 13) XXL_STEP(X, 14) XXL_STEP(X, 15) XXL_STEP(X, 16)

// The modulation matrix, one set for every part, new in 0.6. The ranges are wider than what exists, so that later
// sources (16 CV inputs) and destinations do not change what a music program has stored.
#define XXL_SLOT(X, N) \
  X(SLOT##N##_SRC, "Slot " #N " Source", "SOURCE", 0, 31, 0, K_SLOTSRC) \
  X(SLOT##N##_DST, "Slot " #N " Destination", "TO", 0, 95, 0, K_DEST) \
  X(SLOT##N##_AMT, "Slot " #N " Depth", "DEPTH", -1, 1, 0, K_BIP)
#define XXL_MATRIX(X) XXL_SLOT(X, 1) XXL_SLOT(X, 2) XXL_SLOT(X, 3) XXL_SLOT(X, 4) XXL_SLOT(X, 5) XXL_SLOT(X, 6) XXL_SLOT(X, 7) XXL_SLOT(X, 8)

// The bands of the voice EQ could not be moved before 0.7. The start values are where they stood.
#define XXL_VOICE_EQ(X) \
  X(VEQ_LOW_F, "Voice EQ low frequency", "LOW FREQ", 0, 1, .5657576f, K_EQHZ1) \
  X(VEQ_LOMID_F, "Voice EQ lo mid frequency", "LO MID FRQ", 0, 1, .5804820f, K_EQHZ2) \
  X(VEQ_HIMID_F, "Voice EQ hi mid frequency", "HI MID FRQ", 0, 1, .5804820f, K_EQHZ3) \
  X(VEQ_HIGH_F, "Voice EQ high frequency", "HIGH FREQ", 0, 1, .5555981f, K_EQHZ4) \
  X(VEQ_LOMID_Q, "Voice EQ lo mid Q", "LO MID Q", 0, 1, .25f, K_Q) \
  X(VEQ_HIMID_Q, "Voice EQ hi mid Q", "HI MID Q", 0, 1, .25f, K_Q)

// Slots 9 to 16 came in 0.9, behind everything else.
#define XXL_MORE_SLOTS(X) XXL_SLOT(X, 9) XXL_SLOT(X, 10) XXL_SLOT(X, 11) XXL_SLOT(X, 12) XXL_SLOT(X, 13) XXL_SLOT(X, 14) XXL_SLOT(X, 15) XXL_SLOT(X, 16)

enum Param {
#define X(id, name, label, lo, hi, def, kind) id,
  XXL_PARAMS(X) XXL_SHARED(X) XXL_PART(X) XXL_MATRIX(X) XXL_VOICE_EQ(X) XXL_MORE_SLOTS(X)
#undef X
  NUM_PARAMS
};

extern const ParamInfo kParams[NUM_PARAMS];

enum Source {
  SRC_OFF, SRC_ENV1, SRC_ENV2, SRC_ENV3, SRC_MOD1, SRC_MOD2, SRC_VELOCITY, SRC_KEY,
  SRC_WHEEL, SRC_PRESSURE, SRC_FOLLOWER, SRC_RANDOM, SRC_OSC_A, SRC_OSC_B, NUM_SOURCES,
  SRC_AUDIO_IN = NUM_SOURCES       // the audio input of the voice's channel. For the hardware, not selectable yet.
};

// Parts. Parameters 0..kNumMain-1 are part 1 and the shared ones, in the order of version 0.1.
// Parts 2 to 8 follow, each with only the parameters that belong to a part. Then the matrix of each part, the EQ bands of each part, and slots 9 to 16 of each part.
const int kNumVoices = 16;
const int kNumParts = 8;
const int kNumOld = VOICE_WHEEL + 1;                      // what a voice reads
const int kNumMain = SLOT1_SRC;
const int kNumSlots = 16, kSlotStride = SLOT2_SRC - SLOT1_SRC, kMatrixSize = VEQ_LOW_F - SLOT1_SRC;
const int kVoiceEqSize = SLOT9_SRC - VEQ_LOW_F, kMoreSize = NUM_PARAMS - SLOT9_SRC;
// The three parameters of a slot: source, destination, depth.
inline int SlotParam(int slot) { return slot < 8 ? SLOT1_SRC + slot * kSlotStride : SLOT9_SRC + (slot - 8) * kSlotStride; }
const int kPartSize = FX_DENSITY + (kNumMain - VOICE_MODE) - (PART_LEVEL - SEQ_PLAY);
const int kNumHost = kNumMain + (kNumParts - 1) * kPartSize + kNumParts * (kMatrixSize + kVoiceEqSize + kMoreSize);
// A sound: what a voice reads, the matrix, and the bands of the voice EQ.
const int kNumSound = kNumOld + NUM_PARAMS - SLOT1_SRC;
inline int SoundParam(int i) { return i < kNumOld ? i : SLOT1_SRC + i - kNumOld; }
bool IsPartParam(int p);
int HostIndex(int part, int p);                           // shared parameters are the same for all parts
void FromHost(int index, int* part, int* p);
float DefaultOf(int part, int p);

// Offsets inside the repeated groups.
const int kStepStride = STEP2_ON - STEP1_ON;
const int kOscStride = OSC_B_TUNE - OSC_A_TUNE;
const int kEnvStride = ENV2_TYPE - ENV1_TYPE;
const int kModStride = MOD2_RATE - MOD1_RATE;

// What a slot of the matrix can move: a parameter of the voice, by this much at full depth.
struct Destination { const char* name; short param; float amount; };
extern const Destination kDestinations[];
extern const int kNumDestinations;                        // new ones only at the end: their numbers are stored in songs

bool IsStepped(Kind k);                                   // whole-number parameters
void FormatParam(int index, float value, char* text, size_t size);
float FilterHz(float v);
float EnvSeconds(float v);
float EqHz(int band, float v);
float EqQ(float v);
float DivBeats(int rate);                                 // length of one sequencer step
float SyncBeats(int sync);                                // length of one cycle in quarter notes
extern const char* const kModelNames[24];

}  // namespace xxl
