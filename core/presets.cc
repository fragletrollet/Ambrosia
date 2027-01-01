#include "core/presets.h"
namespace xxl {
#define END { -1, 0 }
const Preset kPresets[] = {
  { "Init", { END } },
  { "Warm pad", { { OSC_A_TIMBRE, .6f }, { OSC_A_MORPH, .7f }, { OSC_A_HARMONICS, .53f }, { OSC_B_MODEL, 22 }, { OSC_B_TUNE, 12 }, { MUL_A, .7f }, { MUL_B, .4f },
    { FILTER_FREQ, .55f }, { FILTER_ENV, .18f }, { ENV1_TIME1, .72f }, { ENV1_TIME4, .78f }, { ENV2_TIME1, .75f }, { ENV2_TIME3, .6f }, { ENV2_TIME4, .75f },
    { FILTER_MOD, .06f }, { MOD1_RATE, .32f }, { AMP_SPREAD, .8f }, { AMP_FX, .45f }, { FX_REVERB, .65f }, { FX_DENSITY, .9f }, END } },
  { "Bass with bite", { { OSC_A_MODEL, 0 }, { OSC_A_TUNE, -12 }, { OSC_A_TIMBRE, .4f }, { OSC_A_MORPH, .8f }, { OSC_B_TUNE, -24 }, { OSC_B_MODEL, 1 }, { OSC_B_TIMBRE, .1f }, { OSC_B_HARMONICS, 0 }, { MUL_B, .6f },
    { FILTER_FREQ, .35f }, { FILTER_ENV, .5f }, { FILTER_RESO, .45f }, { FILTER_DRIVE, .6f }, { ENV2_TIME1, 0 }, { ENV2_TIME2, .55f }, { ENV2_TIME3, .1f }, { ENV1_TIME1, 0 }, { ENV1_TIME4, .45f },
    { VOICE_MODE, 2 }, { VOICE_GLIDE, .12f }, { AMP_FX, .06f }, { AMP_SPREAD, 0 }, END } },
  { "Ring bells", { { OSC_A_MODEL, 1 }, { OSC_A_TIMBRE, .05f }, { OSC_A_HARMONICS, 0 }, { OSC_B_MODEL, 1 }, { OSC_B_TIMBRE, 0 }, { OSC_B_HARMONICS, 0 }, { OSC_B_TUNE, 19 }, { OSC_B_FINE, .12f },
    { MUL_A, .35f }, { MUL_AB, .3f }, { MUL_AB_MOD, .6f }, { FILTER_FREQ, .9f }, { FILTER_ENV, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME2, .75f }, { ENV1_TIME3, 0 }, { ENV1_TIME4, .72f },
    { ENV2_TIME1, 0 }, { ENV2_TIME2, .62f }, { ENV2_TIME3, 0 }, { ENV2_TIME4, .6f }, { FX_REVERB, .6f }, { AMP_FX, .5f }, END } },
  { "Folded lead", { { OSC_A_TIMBRE, .5f }, { OSC_A_MORPH, .2f }, { FILTER_FOLD, .45f }, { FILTER_DRIVE, .35f }, { FILTER_FREQ, .62f }, { FILTER_RESO, .4f }, { FILTER_ENV, .3f },
    { VOICE_MODE, 2 }, { VOICE_GLIDE, .15f }, { OSC_A_FM, .06f }, { OSC_A_FM_SRC, SRC_MOD1 }, { MOD1_RATE, .8f }, { OSC_A_TIMBRE_MOD, .3f }, { OSC_A_TIMBRE_SRC, SRC_MOD2 }, { AMP_FX, .4f }, END } },
  { "Six-op keys", { { OSC_A_MODEL, 17 }, { OSC_A_HARMONICS, .32f }, { OSC_A_TIMBRE, .5f }, { OSC_A_MORPH, .55f }, { MUL_A, 1 }, { FILTER_FREQ, 1 }, { FILTER_ENV, 0 },
    { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .55f }, { AMP_SPREAD, .6f }, { VEQ_HIGH, .15f }, END } },
  { "Plucked strings", { { OSC_A_MODEL, 11 }, { OSC_A_HARMONICS, .35f }, { OSC_A_TIMBRE, .5f }, { OSC_A_MORPH, .75f }, { MUL_A, 1 }, { OSC_B_MODEL, 12 }, { OSC_B_TUNE, 12 }, { OSC_B_MORPH, .6f }, { MUL_B, .5f }, { FILTER_FREQ, .95f }, { FILTER_ENV, 0 },
    { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .78f }, { AMP_SPREAD, .8f }, { AMP_FX, .35f }, { FX_REVERB, .55f }, END } },
  { "Vactrol pings", { { AMP_TYPE, 1 }, { AMP_RESPONSE, .15f }, { OSC_A_MODEL, 1 }, { OSC_A_TIMBRE, .35f }, { OSC_A_HARMONICS, .3f }, { OSC_A_TIMBRE_MOD, .3f }, { ENV1_TIME1, 0 }, { ENV1_TIME2, .3f }, { ENV1_TIME3, 0 }, { ENV1_TIME4, .3f },
    { FILTER_ENV, 0 }, { FILTER_FREQ, .9f }, { FX_FEEDBACK, .5f }, { FX_TIME, .1f }, { AMP_FX, .5f }, END } },
  { "Looping stages", { { ENV2_TYPE, 1 }, { ENV2_COUNT, 6 }, { ENV2_SEG1, 0 }, { ENV2_SEG2, 2 }, { ENV2_TIME2, .9f }, { ENV2_SHAPE2, .5f }, { ENV2_SEG3, 2 }, { ENV2_TIME3, .3f }, { ENV2_SHAPE3, .5f }, { ENV2_SEG4, 2 }, { ENV2_TIME4, .65f }, { ENV2_SHAPE4, .5f },
    { ENV2_SEG5, 0 }, { ENV2_TIME5, .5f }, { ENV2_SEG6, 0 }, { ENV2_TIME6, .4f }, { ENV2_LOOP_FROM, 2 }, { ENV2_LOOP_TO, 5 }, { FILTER_FREQ, .35f }, { FILTER_ENV, .7f }, { FILTER_RESO, .6f },
    { OSC_A_MORPH, .8f }, { ENV1_TIME4, .65f }, { AMP_FX, .4f }, END } },
  { "Grain cloud", { { OSC_A_MODEL, 5 }, { OSC_A_TIMBRE_MOD, .5f }, { OSC_A_TIMBRE_SRC, SRC_MOD2 }, { AMP_FX, .95f }, { FX_DRYWET, 1 }, { FX_DENSITY, .93f }, { FX_TIME, .25f }, { FX_TIME_RND, .8f }, { FX_PITCH, 12 }, { FX_PITCH_RND, -.3f }, { FX_SIZE, .85f }, { FX_SHAPE, .8f }, { FX_REVERB, .8f }, { FX_FEEDBACK, .45f },
    { ENV1_TIME1, .6f }, { ENV1_TIME4, .75f }, END } },
  { "Tidal swell", { { ENV1_TYPE, 2 }, { ENV1_TIME1, .82f }, { ENV1_TIME2, .7f }, { ENV1_TIME3, .5f }, { ENV1_TIME4, .4f }, { ENV1_TIME5, 0 }, { ENV1_TIME6, 0 }, { OSC_A_MODEL, 8 }, { OSC_A_HARMONICS, .4f }, { FILTER_MODE, .5f }, { FILTER_RESO, .4f }, { FILTER_FREQ, .55f }, { FILTER_MOD, .3f }, { MOD1_RATE, .25f }, { AMP_FX, .6f }, { FX_REVERB, .7f }, END } },
  { "Unison wall", { { VOICE_MODE, 1 }, { VOICE_COUNT, 8 }, { VOICE_DETUNE, .35f }, { OSC_A_MORPH, .9f }, { OSC_A_TIMBRE, .5f }, { OSC_B_TUNE, -12 }, { MUL_B, .5f }, { MUL_A, .6f }, { FILTER_FREQ, .6f }, { FILTER_ENV, .3f }, { AMP_SPREAD, 1 }, { VOLUME, .5f }, END } },
  // Audio-rate modulation. Osc A often has its own Plaits trigger on, so that the FM fades like a plucked string.
  { "FM bell", { { OSC_A_MODEL, 1 }, { OSC_A_TIMBRE, 0 }, { OSC_A_HARMONICS, 0 }, { OSC_A_MORPH, 0 }, { OSC_B_MODEL, 1 }, { OSC_B_TIMBRE, 0 }, { OSC_B_HARMONICS, 0 }, { OSC_B_MORPH, 0 }, { OSC_A_TUNE, 22 }, { OSC_A_FINE, -.31f }, { OSC_A_TRIG, 1 }, { OSC_A_DECAY, .72f }, { OSC_A_DRIFT, 0 }, { OSC_B_FM, .5f }, { OSC_B_FM_SRC, SRC_OSC_A }, { MUL_A, 0 }, { MUL_B, .85f },
    { FILTER_FREQ, 1 }, { FILTER_ENV, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME2, .8f }, { ENV1_TIME3, 0 }, { ENV1_TIME4, .76f }, { AMP_SPREAD, .7f }, { AMP_FX, .45f }, { FX_REVERB, .6f }, END } },
  { "FM bass", { { OSC_A_MODEL, 1 }, { OSC_A_TIMBRE, 0 }, { OSC_A_HARMONICS, 0 }, { OSC_A_MORPH, 0 }, { OSC_B_MODEL, 1 }, { OSC_B_TIMBRE, 0 }, { OSC_B_HARMONICS, 0 }, { OSC_B_MORPH, 0 }, { OSC_A_TUNE, -12 }, { OSC_B_TUNE, -12 }, { OSC_A_FM, .3f }, { OSC_A_FM_SRC, SRC_OSC_A }, { OSC_A_TRIG, 1 }, { OSC_A_DECAY, .38f }, { OSC_B_FM, .68f }, { OSC_B_FM_SRC, SRC_OSC_A }, { MUL_A, 0 }, { MUL_B, .9f },
    { FILTER_FREQ, .9f }, { FILTER_ENV, 0 }, { FILTER_DRIVE, .4f }, { ENV1_TIME1, 0 }, { ENV1_TIME2, .55f }, { ENV1_TIME3, .55f }, { ENV1_TIME4, .3f }, { VOICE_MODE, 2 }, { AMP_SPREAD, 0 }, { AMP_FX, .05f }, END } },
  { "Cross FM growl", { { OSC_A_MODEL, 1 }, { OSC_A_TIMBRE, 0 }, { OSC_A_HARMONICS, 0 }, { OSC_A_MORPH, 0 }, { OSC_B_MODEL, 1 }, { OSC_B_TIMBRE, 0 }, { OSC_B_HARMONICS, 0 }, { OSC_B_MORPH, 0 }, { OSC_A_TUNE, -12 }, { OSC_B_TUNE, -5 }, { OSC_A_FM, .42f }, { OSC_A_FM_SRC, SRC_OSC_B }, { OSC_B_FM, .38f }, { OSC_B_FM_SRC, SRC_OSC_A }, { OSC_A_TIMBRE_MOD, .5f }, { OSC_A_TIMBRE_SRC, SRC_MOD1 }, { MOD1_RATE, .5f }, { MUL_A, .9f }, { MUL_B, .45f },
    { FILTER_FREQ, .6f }, { FILTER_ENV, .3f }, { FILTER_RESO, .35f }, { VOICE_MODE, 2 }, { VOICE_GLIDE, .15f }, { AMP_FX, .2f }, END } },
  { "AM reeds", { { OSC_A_MODEL, 0 }, { OSC_A_TIMBRE, .35f }, { OSC_A_MORPH, .6f }, { OSC_B_MODEL, 1 }, { OSC_B_TIMBRE, 0 }, { OSC_B_HARMONICS, 0 }, { OSC_B_MORPH, 0 }, { OSC_B_TUNE, -12 }, { MUL_A, .45f }, { MUL_A_MOD, .75f }, { MUL_A_SRC, SRC_OSC_B }, { MUL_B, .15f },
    { FILTER_FREQ, .68f }, { FILTER_ENV, .15f }, { ENV1_TIME1, .3f }, { ENV1_TIME4, .4f }, { AMP_SPREAD, .5f }, { AMP_FX, .35f }, END } },
  { "Ring mod clang", { { OSC_A_MODEL, 1 }, { OSC_A_TIMBRE, 0 }, { OSC_A_HARMONICS, 0 }, { OSC_A_MORPH, 0 }, { OSC_B_MODEL, 1 }, { OSC_B_TIMBRE, 0 }, { OSC_B_HARMONICS, 0 }, { OSC_B_MORPH, 0 }, { OSC_A_TIMBRE, .2f }, { OSC_B_TUNE, 18 }, { OSC_B_FINE, .35f }, { MUL_A, 0 }, { MUL_AB, .7f }, { MUL_AB_MOD, .8f }, { MUL_AB_SRC, SRC_ENV2 }, { MUL_POST, .7f }, { MUL_POST_MOD, .3f }, { MUL_POST_SRC, SRC_OSC_A },
    { FILTER_FREQ, .95f }, { FILTER_ENV, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME2, .68f }, { ENV1_TIME3, .1f }, { ENV1_TIME4, .65f }, { ENV2_TIME1, 0 }, { ENV2_TIME2, .55f }, { ENV2_TIME3, .2f }, { AMP_FX, .45f }, { FX_REVERB, .6f }, END } },
};
const int kNumPresets = sizeof(kPresets) / sizeof(kPresets[0]);
void LoadPreset(int index, float* params) {
  for (int i = 0; i < kNumOld; ++i) params[i] = kParams[i].def;
  if (index < 0 || index >= kNumPresets) return;
  for (const Setting* s = kPresets[index].set; s->param >= 0; ++s) params[s->param] = s->value;
}

void LoadSound(int index, int part, float* host) {
  float p[kNumSound];
  for (int i = 0; i < kNumSound; ++i) p[i] = kParams[SoundParam(i)].def;      // with an empty matrix
  LoadPreset(index, p);
  PutSound(p, part, host);
}
void PutSound(const float* p, int part, float* host) {
  for (int i = 0; i < kNumSound; ++i) if (i != VOICE_COUNT && (part == 0 || IsPartParam(SoundParam(i)))) host[HostIndex(part, SoundParam(i))] = p[i];
  if (part) return;
  int free = kNumVoices;             // part 1 takes what the others have left
  for (int k = 1; k < kNumParts; ++k) free -= int(host[HostIndex(k, VOICE_COUNT)]);
  host[VOICE_COUNT] = p[VOICE_COUNT] < free ? p[VOICE_COUNT] : free > 0 ? free : 0;
}

struct PartSetting { signed char part; short param; float value; };
enum { SOUND_OF_PART = -1 };
#define DRUM(part, model, root, h, t, m, fx) \
  { part, VOICE_COUNT, 1 }, { part, VOICE_MODE, 2 }, { part, SEQ_ROOT, root }, { part, OSC_A_MODEL, model }, { part, OSC_A_HARMONICS, h }, { part, OSC_A_TIMBRE, t }, { part, OSC_A_MORPH, m }, \
  { part, OSC_A_DRIFT, 0 }, { part, MUL_A, 1 }, { part, FILTER_FREQ, 1 }, { part, FILTER_ENV, 0 }, { part, ENV1_TIME1, 0 }, { part, ENV1_TIME3, 1 }, { part, ENV1_TIME4, .65f }, { part, AMP_SPREAD, 0 }, { part, AMP_FX, fx }, { part, PART_LEVEL, .95f }
#define KIT DRUM(1, 13, 36, .35f, .45f, .5f, .03f), DRUM(2, 14, 48, .5f, .5f, .45f, .2f), DRUM(3, 15, 60, .5f, .6f, .25f, .1f), \
  { 1, SEQ_MODE, 3 }, { 1, DRUM_X, .3f }, { 1, DRUM_Y, .35f }, { 1, DRUM_FILL1, .5f }, { 1, DRUM_FILL2, .45f }, { 1, DRUM_FILL3, .6f }
#define STEP(part, n, note, gate) { part, STEP1_ON + (n - 1) * kStepStride, 1 }, { part, STEP1_NOTE + (n - 1) * kStepStride, note }, { part, STEP1_GATE + (n - 1) * kStepStride, gate }
#define BRANCH(part, n, chance, to) { part, STEP1_CHANCE + (n - 1) * kStepStride, chance }, { part, STEP1_BRANCH + (n - 1) * kStepStride, to }

static const PartSetting kKit[] = { KIT, { 0, VOICE_COUNT, 8 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PartSetting kBassLine[] = { KIT, { 0, SOUND_OF_PART, 2 }, { 0, VOICE_COUNT, 2 }, { 0, SEQ_MODE, 1 }, { 0, SEQ_KEYS, 1 }, { 0, SEQ_ROOT, 45 },
  STEP(0, 1, 0, .6f), STEP(0, 4, 0, .4f), STEP(0, 6, 12, .3f), STEP(0, 7, 0, 1), STEP(0, 8, 3, .5f), STEP(0, 11, 0, .5f), STEP(0, 13, 10, .4f), STEP(0, 15, 7, .4f), STEP(0, 16, 5, .4f),
  BRANCH(0, 6, .4f, 5), BRANCH(0, 11, .5f, 1), BRANCH(0, 13, .3f, 4), BRANCH(0, 16, .5f, 0),
  { 4, SOUND_OF_PART, 1 }, { 4, VOICE_COUNT, 8 }, { 0, SEQ_TEMPO, 112 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PartSetting kGarden[] = { { 0, SOUND_OF_PART, 7 }, { 0, VOICE_COUNT, 8 }, { 0, SEQ_MODE, 2 }, { 0, SEQ_ROOT, 60 }, { 0, SEQ_KEYS, 1 }, { 0, SEQ_RATE, 4 }, { 0, RND_SCALE, 2 }, { 0, RND_DEJAVU, .3f }, { 0, SEQ_LENGTH, 8 }, { 0, RND_STEPS, .5f }, { 0, RND_JITTER, .3f },
  { 1, SOUND_OF_PART, 1 }, { 1, VOICE_COUNT, 6 }, { 1, SEQ_MODE, 2 }, { 1, SEQ_ROOT, 48 }, { 1, SEQ_RATE, 1 }, { 1, RND_SCALE, 2 }, { 1, RND_LINES, 2 }, { 1, RND_GATES, 0 }, { 1, RND_WIDTH, .9f }, { 1, RND_SPREAD, .4f }, { 1, RND_STEPS, .6f }, { 1, PART_LEVEL, .7f },
  { 0, FX_REVERB, .65f }, { 0, SEQ_TEMPO, 90 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
// A step's own values. value: 0..1 of the knob's range, or -1. 16 is added to the step when it waits for the branch.
#define LOCK(part, n, step, param, value, random) { part, LOCK1_STEP + (n - 1) * kLockStride, step }, { part, LOCK1_TO + (n - 1) * kLockStride, param + 1 }, { part, LOCK1_VALUE + (n - 1) * kLockStride, value }, { part, LOCK1_RANDOM + (n - 1) * kLockStride, random }
#define EVERY(part, n, which) { part, STEP1_CHANCE + (n - 1) * kStepStride, 1 }, { part, STEP1_BRANCH + (n - 1) * kStepStride, B_KNOBS }, { part, STEP1_EVERY + (n - 1) * kLaneStride, which }
#define TRIG(part, n, what, when) { part, STEP1_TRIG + (n - 1) * kLaneStride, what }, { part, STEP1_WHEN + (n - 1) * kLaneStride, when }
static const PartSetting kLocked[] = { KIT, { 0, SOUND_OF_PART, 2 }, { 0, VOICE_COUNT, 4 }, { 0, SEQ_MODE, 1 }, { 0, SEQ_KEYS, 1 }, { 0, SEQ_ROOT, 45 }, { 0, FX_REVERB, .35f },
  STEP(0, 1, 0, .6f), STEP(0, 3, 0, .4f), STEP(0, 5, 0, .6f), STEP(0, 7, 12, .4f), STEP(0, 9, 0, .5f), STEP(0, 11, 3, .4f), STEP(0, 13, 0, .7f), STEP(0, 15, 7, .5f), STEP(0, 16, 10, .3f),
  LOCK(0, 1, 3, FILTER_FREQ, .62f, 0), LOCK(0, 2, 5, OSC_A_MODEL, 6 / 23.0f, 0), LOCK(0, 3, 5, FILTER_RESO, .7f, 0),      // step 5: another oscillator
  LOCK(0, 4, 7 + 16, OSC_A_TIMBRE, -1, .5f), EVERY(0, 7, 9),                                                           // step 7: another colour, the last of every four times
  LOCK(0, 5, 11, AMP_FX, .7f, 0), LOCK(0, 6, 11, FILTER_FREQ, -1, .25f),                                                   // step 11: into the effects, never quite the same
  LOCK(0, 7, 15, STEP1_NOTE, -1, .6f), LOCK(0, 8, 15, STEP1_VEL, -1, .3f), { 0, RND_SCALE, 2 },                            // step 15: another note of the scale
  TRIG(0, 13, 2, 1), EVERY(0, 13, 9),                                                                                  // step 13: FREEZE
  LOCK(1, 1, 13 + 16, DRUM_FILL1, .8f, 0), LOCK(1, 2, 13 + 16, DRUM_FILL2, .9f, 0), LOCK(1, 3, 15 + 16, DRUM_FILL2, 1, 0), LOCK(1, 4, 15 + 16, DRUM_FILL3, 1, 0), EVERY(1, 13, 9), EVERY(1, 15, 9),   // a fill
  { 4, SOUND_OF_PART, 1 }, { 4, VOICE_COUNT, 6 }, { 0, SEQ_TEMPO, 118 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const struct { const char* name; const PartSetting* set; } kSetups[] = { { "Turn to choose", NULL }, { "Keys and drum kit", kKit }, { "Bass line and drums", kBassLine }, { "Random garden", kGarden }, { "Parameter locks", kLocked } };
const int kNumSetups = sizeof(kSetups) / sizeof(kSetups[0]);
const char* SetupName(int i) { return kSetups[i].name; }

void LoadSetup(int index, float* host, Bank* bank) {
  if (index <= 0 || index >= kNumSetups) return;
  for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); host[i] = DefaultOf(part, p); }
  for (int sounds = 1; sounds >= 0; --sounds)
    for (const PartSetting* s = kSetups[index].set; s->part >= 0; ++s) {
      if (s->param == SOUND_OF_PART) { if (sounds) LoadSound(int(s->value), s->part, host); }
      else if (!sounds) host[HostIndex(s->part, s->param)] = s->value;
    }
  *bank = Bank();
  Convert(host, bank);              // they are written down in the old way
}
}  // namespace xxl
