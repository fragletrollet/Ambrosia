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
  K_SLOTSRC, K_DEST, K_VARY, K_FOLLOW, K_STEPTRIG, K_WHEN, K_EVERY, K_LOCKSTEP, K_LOCKTO, K_CHAINFOR,
  K_COND, K_DRUM, K_ARP,
  K_OCT       // -1..1 as +/-2 octaves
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
  X(OSC_##L##_COLOUR, "Osc " #L " LPG response", "RESPONSE", 0, 1, .5f, K_UNI) \
  X(OSC_##L##_TIMBRE_SRC, "Osc " #L " Timbre source", "TIMBRE SRC", 0, 63, 2, K_SOURCE) \
  X(OSC_##L##_FM_SRC, "Osc " #L " FM source", "FM SRC", 0, 63, 4, K_SOURCE) \
  X(OSC_##L##_MORPH_SRC, "Osc " #L " Morph source", "MORPH SRC", 0, 63, 4, K_SOURCE)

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
  X(MOD##M##_RATE, "Mod " #M " Frequency", "FREQUENCY", 0, 1, rate, K_UNI) \
  X(MOD##M##_SHAPE, "Mod " #M " Shape", "SHAPE", 0, 1, .5f, K_UNI) \
  X(MOD##M##_SLOPE, "Mod " #M " Slope", "SLOPE", 0, 1, .5f, K_UNI) \
  X(MOD##M##_SMOOTH, "Mod " #M " Smoothness", "SMOOTHNESS", 0, 1, .5f, K_UNI) \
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
  X(MUL_A_SRC, "Mix A CV source", "A CV SRC", 0, 63, 4, K_SOURCE) \
  X(MUL_B_SRC, "Mix B CV source", "B CV SRC", 0, 63, 4, K_SOURCE) \
  X(MUL_AB_SRC, "RM CV source", "RM CV SRC", 0, 63, 2, K_SOURCE) \
  X(MUL_POST_SRC, "Post CV source", "POST CV SRC", 0, 63, 13, K_SOURCE) \
  XXL_OSC(X, B, 0, 0, .5f, .5f, .5f) \
  X(FILTER_FREQ, "Filter Frequency", "FREQUENCY", 0, 1, .75f, K_HZ) \
  X(FILTER_RESO, "Filter Reso", "RESO", 0, 1, .1f, K_UNI) \
  X(FILTER_MODE, "Filter Mode", "MODE", 0, 1, 0, K_MODE) \
  X(FILTER_ENV, "Filter Envelope", "ENV", -1, 1, .3f, K_BIP) \
  X(FILTER_KEY, "Filter Key", "KEY", 0, 1, .3f, K_UNI) \
  X(FILTER_DRIVE, "Filter Drive", "DRIVE", 0, 1, .25f, K_UNI) \
  X(FILTER_FOLD, "Filter Fold", "FOLD", 0, 1, 0, K_UNI) \
  X(FILTER_ENV_SRC, "Filter env source", "ENV SRC", 0, 63, 2, K_SOURCE) \
  X(FILTER_MOD, "Filter Mod", "MOD", -1, 1, 0, K_BIP) \
  X(FILTER_MOD_SRC, "Filter mod source", "MOD SRC", 0, 63, 4, K_SOURCE) \
  X(AMP_RESPONSE, "Amp Response", "RESPONSE", 0, 1, .7f, K_UNI) \
  X(AMP_TYPE, "Amp Type", "TYPE", 0, 3, 0, K_AMPTYPE) \
  X(AMP_ENV, "Amp Envelope", "ENV", 0, 1, 1, K_UNI) \
  X(AMP_VEL, "Amp Velocity", "VEL", 0, 1, .5f, K_UNI) \
  X(AMP_MOD, "Amp Mod", "MOD", 0, 1, 0, K_UNI) \
  X(AMP_LEVEL, "Amp Offset", "OFFSET", 0, 1, 0, K_UNI) \
  X(AMP_PAN, "Pan", "PAN", -1, 1, 0, K_PAN) \
  X(AMP_SPREAD, "Stereo spread", "SPREAD", 0, 1, .4f, K_UNI) \
  X(AMP_FX, "FX send", "FX SEND", 0, 1, .35f, K_UNI) \
  X(AMP_ENV_SRC, "Amp env source", "ENV SRC", 0, 63, 1, K_SOURCE) \
  X(AMP_MOD_SRC, "Amp mod source", "MOD SRC", 0, 63, 4, K_SOURCE) \
  X(AMP_PAN_MOD, "Pan mod", "PAN MOD", -1, 1, 0, K_BIP) \
  X(AMP_PAN_SRC, "Pan source", "PAN SRC", 0, 63, 5, K_SOURCE) \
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
  X(VOICE_GLIDE, "Portamento", "PORTAMENTO", 0, 1, 0, K_GLIDE) \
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
  X(STEP##N##_BRANCH, "Step " #N " Branch to", "BRANCH TO", 0, 15, 0, K_BRANCH)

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
  X(DRUM_X, "Map X", "MAP X", 0, 1, .5f, K_UNI) \
  X(DRUM_Y, "Map Y", "MAP Y", 0, 1, .5f, K_UNI) \
  X(DRUM_CHAOS, "Drums Chaos", "CHAOS", 0, 1, 0, K_UNI) \
  X(DRUM_FILL1, "Drums Fill 1", "FILL 1", 0, 1, .5f, K_UNI) \
  X(DRUM_FILL2, "Drums Fill 2", "FILL 2", 0, 1, .5f, K_UNI) \
  X(DRUM_FILL3, "Drums Fill 3", "FILL 3", 0, 1, .5f, K_UNI) \
  XXL_STEP(X, 1) XXL_STEP(X, 2) XXL_STEP(X, 3) XXL_STEP(X, 4) XXL_STEP(X, 5) XXL_STEP(X, 6) XXL_STEP(X, 7) XXL_STEP(X, 8) \
  XXL_STEP(X, 9) XXL_STEP(X, 10) XXL_STEP(X, 11) XXL_STEP(X, 12) XXL_STEP(X, 13) XXL_STEP(X, 14) XXL_STEP(X, 15) XXL_STEP(X, 16)

// The modulation matrix, one set for every part, new in 0.6. The ranges are wider than what exists, so that later
// sources (16 CV inputs, from 32) and destinations do not change what a music program has stored. 0.10 made them wider still.
#define XXL_SLOT(X, N) \
  X(SLOT##N##_SRC, "Line " #N " Source", "SOURCE", 0, 63, 0, K_SLOTSRC) \
  X(SLOT##N##_DST, "Line " #N " Destination", "TO", 0, 199, 0, K_DEST) \
  X(SLOT##N##_AMT, "Line " #N " Depth", "DEPTH", -1, 1, 0, K_BIP)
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

// New in 0.10, one set for every part: more lanes for the steps, and branches for the notes that are played.
#define XXL_LANES(X, N) \
  X(STEP##N##_CV1, "Step " #N " CV 1", "CV 1", -1, 1, 0, K_BIP) \
  X(STEP##N##_CV2, "Step " #N " CV 2", "CV 2", -1, 1, 0, K_BIP) \
  X(STEP##N##_TRIG, "Step " #N " Effects trigger", "FX TRIG", 0, 15, 0, K_STEPTRIG) \
  X(STEP##N##_WHEN, "Step " #N " Trigger when", "WHEN", 0, 3, 0, K_WHEN) \
  X(STEP##N##_EVERY, "Step " #N " Branch every", "EVERY", 0, 63, 0, K_EVERY)
// A step can have its own value and its own randomness for any knob. Every part has a store of 64 of these: which step
// (17 to 32: step 1 to 16 when its branch is taken), which parameter + 1, the value as part of its range (-1: as the knob), and how random.
#define XXL_LOCK(X, N) \
  X(LOCK##N##_STEP, "Lock " #N " Step", "STEP", 0, 32, 0, K_LOCKSTEP) \
  X(LOCK##N##_TO, "Lock " #N " Knob", "KNOB", 0, 2000, 0, K_LOCKTO) \
  X(LOCK##N##_VALUE, "Lock " #N " Value", "VALUE", -1, 1, -1, K_UNI) \
  X(LOCK##N##_RANDOM, "Lock " #N " Random", "RANDOM", 0, 1, 0, K_UNI)
#define XXL_LOCKS8(X, A, B, C, D, E, F, G, H) XXL_LOCK(X, A) XXL_LOCK(X, B) XXL_LOCK(X, C) XXL_LOCK(X, D) XXL_LOCK(X, E) XXL_LOCK(X, F) XXL_LOCK(X, G) XXL_LOCK(X, H)
#define XXL_SEQ2(X) \
  X(SEQ_BRANCH, "Seq Branches for random and drums", "BRANCHES", 0, 1, 0, K_ONOFF) \
  X(KEYS_CHANCE, "Played notes Branch chance", "KEYS CHANCE", 0, 1, 0, K_UNI) \
  X(KEYS_BRANCH, "Played notes Branch to", "KEYS TO", 0, 15, 8, K_VARY) \
  X(SEQ_FOLLOW, "Seq Notes from", "NOTES FROM", 0, 7, 0, K_FOLLOW) \
  XXL_LANES(X, 1) XXL_LANES(X, 2) XXL_LANES(X, 3) XXL_LANES(X, 4) XXL_LANES(X, 5) XXL_LANES(X, 6) XXL_LANES(X, 7) XXL_LANES(X, 8) \
  XXL_LANES(X, 9) XXL_LANES(X, 10) XXL_LANES(X, 11) XXL_LANES(X, 12) XXL_LANES(X, 13) XXL_LANES(X, 14) XXL_LANES(X, 15) XXL_LANES(X, 16) \
  XXL_LOCKS8(X, 1, 2, 3, 4, 5, 6, 7, 8) XXL_LOCKS8(X, 9, 10, 11, 12, 13, 14, 15, 16) \
  XXL_LOCKS8(X, 17, 18, 19, 20, 21, 22, 23, 24) XXL_LOCKS8(X, 25, 26, 27, 28, 29, 30, 31, 32) \
  XXL_LOCKS8(X, 33, 34, 35, 36, 37, 38, 39, 40) XXL_LOCKS8(X, 41, 42, 43, 44, 45, 46, 47, 48) \
  XXL_LOCKS8(X, 49, 50, 51, 52, 53, 54, 55, 56) XXL_LOCKS8(X, 57, 58, 59, 60, 61, 62, 63, 64)

// Slots 17 to 32, behind everything else again.
#define XXL_LAST_SLOTS(X) XXL_SLOT(X, 17) XXL_SLOT(X, 18) XXL_SLOT(X, 19) XXL_SLOT(X, 20) XXL_SLOT(X, 21) XXL_SLOT(X, 22) XXL_SLOT(X, 23) XXL_SLOT(X, 24) \
  XXL_SLOT(X, 25) XXL_SLOT(X, 26) XXL_SLOT(X, 27) XXL_SLOT(X, 28) XXL_SLOT(X, 29) XXL_SLOT(X, 30) XXL_SLOT(X, 31) XXL_SLOT(X, 32)

// What every note goes through, from the sequencer, from the keyboard or both: see core/chain.h. DEJA VU, SPREAD, BIAS, SCALE and ROOT are those of above.
#define XXL_CHAIN(X) \
  X(CHAIN_FOR, "Chance and random for", "FOR", 0, 2, 2, K_CHAINFOR) \
  X(CHAIN_LOOP, "Deja vu Length", "LENGTH", 1, 16, 8, K_INT) \
  X(CHAIN_CHANCE, "Notes Chance", "CHANCE", 0, 1, 1, K_UNI) \
  X(CHAIN_RANDOM, "Notes Random", "RANDOM", 0, 1, 0, K_UNI) \
  X(CHAIN_TIMING, "Notes Jitter", "JITTER", 0, 1, 0, K_UNI) \
  X(CHAIN_ELSE, "Notes Else", "ELSE", 0, 15, 0, K_BRANCH) \
  X(CHAIN_NOTES, "Notes Steps", "STEPS", 0, 1, 0, K_UNI) \
  X(CHAIN_VELOCITY, "Notes Velocity random", "VEL RND", 0, 1, 0, K_UNI) \
  X(CHAIN_LENGTH, "Notes Length random", "LEN RND", 0, 1, 0, K_UNI) \
  X(CHAIN_CHANCE_WHEN, "Chance When", "WHEN", 0, 63, 0, K_COND) \
  X(CHAIN_RANDOM_WHEN, "Random When", "WHEN", 0, 63, 0, K_COND) \
  X(CHAIN_TIMING_WHEN, "Jitter When", "WHEN", 0, 63, 0, K_COND) \
  X(SEQ_FILL, "Fill", "FILL", 0, 1, 0, K_UNI) \
  X(SEQ_FILL_LINE, "Fill Rhythm", "RHYTHM", 0, 3, 2, K_DRUM) \
  X(SEQ_FILL_WHEN, "Fill When", "WHEN", 0, 63, 0, K_COND) \
  X(ARP_MODE, "Arp Direction", "DIRECTION", 0, 7, 0, K_ARP) \
  X(ARP_SPEED, "Arp Rate", "RATE", 0, 9, 7, K_DIV) \
  X(ARP_RANGE, "Arp Range", "RANGE", 1, 4, 1, K_INT) \
  X(ARP_WHEN, "Arp When", "WHEN", 0, 63, 0, K_COND) \
  X(PART_MUTE, "Part Mute", "MUTE", 0, 1, 0, K_ONOFF) \
  X(PATTERN, "Pattern", "PATTERN", 1, 16, 1, K_INT)
// Four simple modulators for every part, always running. In the order of MOD 1 and 2, with RESTART where those have CYCLE.
#define XXL_LFO(X, N, rate) \
  X(LFO##N##_RATE, "LFO " #N " Frequency", "FREQUENCY", 0, 1, rate, K_UNI) \
  X(LFO##N##_SHAPE, "LFO " #N " Shape", "SHAPE", 0, 1, .65f, K_UNI) \
  X(LFO##N##_SLOPE, "LFO " #N " Slope", "SLOPE", 0, 1, .5f, K_UNI) \
  X(LFO##N##_SMOOTH, "LFO " #N " Smoothness", "SMOOTHNESS", 0, 1, .5f, K_UNI) \
  X(LFO##N##_SHIFT, "LFO " #N " Shift", "SHIFT", -1, 1, 0, K_BIP) \
  X(LFO##N##_RANGE, "LFO " #N " Range", "RANGE", 0, 1, 0, K_RANGE) \
  X(LFO##N##_RESTART, "LFO " #N " Restart", "RESTART", 0, 1, 0, K_ONOFF) \
  X(LFO##N##_SYNC, "LFO " #N " Tempo sync", "SYNC", 0, 11, 0, K_SYNC)
#define XXL_LFOS(X) XXL_LFO(X, 1, .5f) XXL_LFO(X, 2, .4f) XXL_LFO(X, 3, .3f) XXL_LFO(X, 4, .65f)
// Every voice by itself, as the small trimmers inside an old polyphonic synthesizer: added to what its part says. They belong
// to the voice, not to a part: once for the whole instrument, and not in a sound.
#define XXL_OWN(X, N) \
  X(VOICE##N##_PAN, "Voice " #N " Pan", "PAN", -1, 1, 0, K_PAN) \
  X(VOICE##N##_TUNE, "Voice " #N " Tune", "TUNE", -1, 1, 0, K_CENT) \
  X(VOICE##N##_CUTOFF, "Voice " #N " Cutoff", "CUTOFF", -1, 1, 0, K_OCT)
#define XXL_OWNS(X) XXL_OWN(X, 1) XXL_OWN(X, 2) XXL_OWN(X, 3) XXL_OWN(X, 4) XXL_OWN(X, 5) XXL_OWN(X, 6) XXL_OWN(X, 7) XXL_OWN(X, 8) \
  XXL_OWN(X, 9) XXL_OWN(X, 10) XXL_OWN(X, 11) XXL_OWN(X, 12) XXL_OWN(X, 13) XXL_OWN(X, 14) XXL_OWN(X, 15) XXL_OWN(X, 16)

enum Param {
#define X(id, name, label, lo, hi, def, kind) id,
  XXL_PARAMS(X) XXL_SHARED(X) XXL_PART(X) XXL_MATRIX(X) XXL_VOICE_EQ(X) XXL_MORE_SLOTS(X) XXL_SEQ2(X) XXL_LAST_SLOTS(X) XXL_CHAIN(X) XXL_LFOS(X) XXL_OWNS(X)
#undef X
  NUM_PARAMS
};

extern const ParamInfo kParams[NUM_PARAMS];

enum Source {
  SRC_OFF, SRC_ENV1, SRC_ENV2, SRC_ENV3, SRC_MOD1, SRC_MOD2, SRC_VELOCITY, SRC_KEY,
  SRC_WHEEL, SRC_PRESSURE, SRC_FOLLOWER, SRC_RANDOM, SRC_OSC_A, SRC_OSC_B, NUM_SOURCES,
  // From here on one value for the whole part: from its sequencer and its four LFOs.
  SRC_STEP_CV1 = NUM_SOURCES, SRC_STEP_CV2, SRC_STEP_GATE, SRC_STEP_RAMP, SRC_POSITION, SRC_BRANCH,
  SRC_SEQ_RANDOM, SRC_SEQ_SLIDE, SRC_SEQ_NOTE, SRC_SEQ_VELOCITY,
  SRC_LFO1, SRC_LFO2, SRC_LFO3, SRC_LFO4, NUM_SLOT_SOURCES,
  SRC_AUDIO_IN = 32                // the audio input of the voice's channel. For the hardware, not selectable yet.
};
const int kNumSeqSources = NUM_SLOT_SOURCES - SRC_STEP_CV1;

// Parts. Parameters 0..kNumMain-1 are part 1 and the shared ones, in the order of version 0.1.
// Parts 2 to 8 follow, each with only the parameters that belong to a part. Then the matrix of each part, the EQ bands of each part, slots 9 to 16, the sequencer's, slots 17 to 32, and what follows there. Last the voices, which are shared.
const int kNumVoices = 16;
const int kNumParts = 8;
const int kNumOld = VOICE_WHEEL + 1;                      // what a voice reads
const int kNumMain = SLOT1_SRC;
const int kNumSlots = 32, kSlotStride = SLOT2_SRC - SLOT1_SRC, kMatrixSize = VEQ_LOW_F - SLOT1_SRC;
const int kVoiceEqSize = SLOT9_SRC - VEQ_LOW_F, kMoreSize = SEQ_BRANCH - SLOT9_SRC, kSeq2Size = SLOT17_SRC - SEQ_BRANCH, kLastSize = CHAIN_FOR - SLOT17_SRC, kChainSize = LFO1_RATE - CHAIN_FOR, kLfoSize = VOICE1_PAN - LFO1_RATE, kOwnSize = NUM_PARAMS - VOICE1_PAN;
const int kOwnStride = VOICE2_PAN - VOICE1_PAN;             // PAN, TUNE and CUTOFF of each of the sixteen voices, once
// The three parameters of a slot: source, destination, depth.
inline int SlotParam(int slot) { return slot < 8 ? SLOT1_SRC + slot * kSlotStride : slot < 16 ? SLOT9_SRC + (slot - 8) * kSlotStride : SLOT17_SRC + (slot - 16) * kSlotStride; }
const int kPartSize = FX_DENSITY + (kNumMain - VOICE_MODE) - (PART_LEVEL - SEQ_PLAY);
const int kNumHost = kNumMain + (kNumParts - 1) * kPartSize + kNumParts * (kMatrixSize + kVoiceEqSize + kMoreSize + kSeq2Size + kLastSize + kChainSize + kLfoSize) + kOwnSize;
// A sound: what a voice reads, the matrix, the bands of the voice EQ, and the LFOs.
const int kSoundEnd = kNumOld + SEQ_BRANCH - SLOT1_SRC, kNumSound = kSoundEnd + kLastSize + kLfoSize;
inline int SoundParam(int i) { return i < kNumOld ? i : i < kSoundEnd ? SLOT1_SRC + i - kNumOld : i < kSoundEnd + kLastSize ? SLOT17_SRC + i - kSoundEnd : LFO1_RATE + i - kSoundEnd - kLastSize; }
bool IsPartParam(int p);
int HostIndex(int part, int p);                           // shared parameters are the same for all parts
void FromHost(int index, int* part, int* p);
float DefaultOf(int part, int p);

// Offsets inside the repeated groups.
const int kStepStride = STEP2_ON - STEP1_ON;
const int kLaneStride = STEP2_CV1 - STEP1_CV1;
const int kNumLocks = 64, kLockStride = LOCK2_STEP - LOCK1_STEP;
enum { L_STEP, L_TO, L_VALUE, L_RANDOM };                 // of a lock, from LOCK1_STEP
const int kOscStride = OSC_B_TUNE - OSC_A_TUNE;
const int kEnvStride = ENV2_TYPE - ENV1_TYPE;
const int kModStride = MOD2_RATE - MOD1_RATE;      // of the LFOs too
const int kNumLfos = 4;

// What a slot of the matrix can move: a parameter, by this much at full depth. Those of the voice move in every voice by
// itself. The others, IsShared, exist once: they follow the voice of the part that started last.
enum { ALL_TRANSPOSE = -2, ALL_LENGTH = -3, ALL_VELOCITY = -4, ALL_CHANCE = -5 };      // instead of a parameter: added to every step
inline bool IsShared(int p) { return p < -1 || (p >= FX_DENSITY && p != VOICE_GLIDE && !(p >= VEQ_LOW_F && p <= VEQ_HIGH_F)); }
struct Destination { const char* name; short param; float amount; };
extern const Destination kDestinations[];
extern const int kNumDestinations;                        // new ones only at the end: their numbers are stored in songs

enum Branch { B_REST, B_UP, B_DOWN, B_FIFTH, B_ROLL2, B_ROLL3, B_ACCENT, B_RANDOM, B_FIFTH_DOWN, B_ROLL4, B_SOFT, B_PLAY, B_KNOBS, kNumBranches };      // PLAY: the note only comes with the branch. KNOBS: the note does not change
const int kNumEvery = 36;                                 // "1:2" = the first of two times round, up to 8:8
void EveryOf(int i, int* which, int* of);
inline bool IsStepNote(int p) { return p >= STEP1_ON && p <= STEP16_BRANCH; }     // can only be random: see Sequencer::Loosen
// When something happens: always, by chance, in one of several rounds, or together with what CHANCE leaves out.
enum { W_ALWAYS = 0, W_CHANCE = 1, W_ROUND = 10, W_ELSE = W_ROUND + kNumEvery - 1, W_NOT_ELSE, kNumWhens };
// draw: 0..1. round: counted from 0. out: has CHANCE left the note out?
bool IsTime(int when, float draw, long round, bool out);
enum { DRUM_COIN = 3 };                                  // of SEQ_FILL_LINE: kick, snare, hat, coin toss
enum { ARP_OFF, ARP_UP, ARP_DOWN, ARP_UP_DOWN, ARP_RANDOM, ARP_PLAYED, kNumArps };
bool IsLockable(int p);                                   // can a step have its own value for it?
float LockedValue(int p, float place);                    // place: 0..1 of the range that is in use
float TopOf(int p);                                       // the highest value that means something. max can leave room for later

bool IsStepped(Kind k);                                   // whole-number parameters
void FormatParam(int index, float value, char* text, size_t size);
float FilterHz(float v);
float EnvSeconds(float v);
float EqHz(int band, float v);
float EqQ(float v);
const int kNumRates = 18;
float DivBeats(int rate);                                 // length of one sequencer step
float SyncBeats(int sync);                                // length of one cycle in quarter notes
extern const char* const kModelNames[24];

}  // namespace xxl
