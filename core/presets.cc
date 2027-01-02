#include "core/presets.h"
#include <cstring>

#include "core/motion.h"
#include "core/shapes.h"
#include "core/worn.h"
#include "core/piano.h"
#include "core/preset_file.h"
#include "core/radio.h"
#include "core/morphs.h"
#include "core/shoal.h"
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
  { "Vactrol pings", { { AMP_TYPE, 1 }, { AMP_VACTROL, VACTROL_ORIGINAL }, { AMP_RESPONSE, .15f }, { OSC_A_MODEL, 1 }, { OSC_A_TIMBRE, .35f }, { OSC_A_HARMONICS, .3f }, { OSC_A_TIMBRE_MOD, .3f }, { ENV1_TIME1, 0 }, { ENV1_TIME2, .3f }, { ENV1_TIME3, 0 }, { ENV1_TIME4, .3f },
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
  // RADIO with the recordings that are built in. STATION(D_...): see core/dial.h.
#define STATION(place) (place + .5f) / kAllStations
#define STATION46(place) (place + .5f) / kStations46      // of the first dial: see SetupStations
  { "Rain in tune", { { OSC_A_RADIO, 1 }, { OSC_A_HARMONICS, STATION(D_RAIN) }, { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { MUL_A, .4f }, { FILTER_MODE, .5f }, { FILTER_RESO, .88f }, { FILTER_KEY, 1 }, { FILTER_FREQ, .48f }, { FILTER_ENV, 0 },
    { ENV1_TIME1, .45f }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .72f }, { AMP_SPREAD, .8f }, { AMP_FX, .5f }, { FX_REVERB, .65f }, END } },
  { "Wooden keys", { { OSC_A_RADIO, 1 }, { OSC_A_PLAYS, 2 }, { OSC_A_KEYS, 1 }, { OSC_A_HARMONICS, STATION(D_WOOD) }, { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { MUL_A, 1 }, { FILTER_FREQ, 1 }, { FILTER_ENV, 0 }, { FILTER_DRIVE, .5f },
    { ENV1_TIME1, 0 }, { ENV1_TIME2, .7f }, { ENV1_TIME3, 0 }, { ENV1_TIME4, .65f }, { AMP_SPREAD, 0 }, { AMP_FX, .3f }, { FX_REVERB, .5f }, END } },
  { "Between stations", { { OSC_A_RADIO, 1 }, { OSC_A_HARMONICS, STATION(D_NUMBERS) }, { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .66f }, { OSC_A_MORPH_MOD, .18f }, { OSC_A_MORPH_SRC, SRC_LFO1 }, { LFO1_RATE, .18f }, { MUL_A, .9f }, { FILTER_FREQ, .9f }, { FILTER_ENV, 0 },
    { ENV1_TIME1, .3f }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .6f }, { AMP_FX, .4f }, { FX_REVERB, .6f }, END } },
  { "Pad on old vinyl", { { OSC_A_MODEL, 6 }, { OSC_A_TIMBRE, .4f }, { OSC_A_MORPH, .5f }, { OSC_A_HARMONICS, .3f }, { MUL_A, .45f }, { OSC_B_RADIO, 2 }, { OSC_B_HARMONICS, STATION(D_VINYL) }, { OSC_B_TIMBRE, 0 }, { OSC_B_MORPH, .5f }, { MUL_B, 1 }, { FILTER_FREQ, .78f }, { FILTER_ENV, .1f },
    { ENV1_TIME1, .55f }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .72f }, { AMP_SPREAD, .5f }, { AMP_FX, .35f }, { FX_REVERB, .6f }, END } },
  // The vactrol as a circuit. HIT opens it for a moment, however short the note is, and no envelope does.
  { "Wooden toms", { { AMP_TYPE, 1 }, { AMP_VACTROL, VACTROL_BOTH }, { AMP_HIT, 1 }, { AMP_MATERIAL, .5f }, { AMP_ENV, 0 }, { AMP_VEL, .8f }, { AMP_RESPONSE, .42f }, { OSC_A_MODEL, 1 }, { OSC_A_HARMONICS, .05f }, { OSC_A_TIMBRE, .05f }, { OSC_A_MORPH, .5f }, { OSC_A_TIMBRE_MOD, .4f }, { OSC_A_TIMBRE_SRC, SRC_FOLLOWER }, { MUL_A, .65f },
    { FILTER_FREQ, .72f }, { FILTER_RESO, .62f }, { FILTER_DRIVE, .5f }, { FILTER_ENV, 0 }, { FILTER_KEY, .5f }, { AMP_SPREAD, .5f }, { AMP_FX, .2f }, { FX_REVERB, .35f }, END } },
  { "Clay drums", { { AMP_TYPE, 1 }, { AMP_VACTROL, VACTROL_BOTH }, { AMP_HIT, 1 }, { AMP_MATERIAL, .38f }, { AMP_ENV, 0 }, { AMP_VEL, .8f }, { AMP_RESPONSE, .46f }, { OSC_A_MODEL, 1 }, { OSC_A_HARMONICS, .05f }, { OSC_A_TIMBRE, .05f }, { OSC_A_MORPH, .5f }, { MUL_A, .8f }, { SLOT1_SRC, SRC_FOLLOWER }, { SLOT1_DST, 1 }, { SLOT1_AMT, .25f },
    { FILTER_FREQ, .62f }, { FILTER_RESO, .86f }, { FILTER_DRIVE, .42f }, { FILTER_ENV, 0 }, { FILTER_KEY, .5f }, { AMP_SPREAD, .4f }, { AMP_FX, .2f }, { FX_REVERB, .35f }, END } },
  { "Breaking bass", { { AMP_TYPE, 1 }, { AMP_VACTROL, VACTROL_BOTH }, { AMP_HIT, 1 }, { AMP_ENV, 0 }, { AMP_VEL, .8f }, { AMP_RESPONSE, .42f }, { OSC_A_MODEL, 0 }, { OSC_A_TUNE, -12 }, { OSC_A_TIMBRE, .5f }, { OSC_A_MORPH, .9f }, { OSC_A_HARMONICS, .5f }, { MUL_A, .8f },
    { FILTER_FREQ, .85f }, { FILTER_RESO, .8f }, { FILTER_DRIVE, .7f }, { FILTER_ENV, 0 }, { VOICE_MODE, 2 }, { AMP_SPREAD, 0 }, { AMP_FX, .08f }, END } },
  { "Slow break-up", { { AMP_TYPE, 1 }, { AMP_VACTROL, VACTROL_FILTER }, { AMP_RESPONSE, .55f }, { OSC_A_MODEL, 0 }, { OSC_A_TIMBRE, .5f }, { OSC_A_MORPH, 0 }, { OSC_A_HARMONICS, .5f }, { MUL_A, .8f }, { FILTER_FREQ, .55f }, { FILTER_RESO, .8f }, { FILTER_DRIVE, .7f }, { FILTER_ENV, 0 }, { FILTER_MOD, .5f }, { FILTER_MOD_SRC, SRC_LFO1 }, { LFO1_RATE, .22f },
    { ENV1_TIME1, .3f }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .55f }, { AMP_SPREAD, .5f }, { AMP_FX, .3f }, { FX_REVERB, .5f }, END } },
  // BODY: struck by the note, or shaken by what the oscillators play. And DUSTY SPRINGS.
#define STRUCK(ring) { MUL_A, 0 }, { FILTER_FREQ, 1 }, { FILTER_ENV, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, ring }, { AMP_VEL, .8f }, { AMP_SPREAD, .5f }
  { "Log drum", { { BODY_TYPE, BODY_WOOD }, { BODY_STRIKE, .9f }, STRUCK(.66f), { FX_TYPE, FX_SPRINGS }, { AMP_FX, .15f }, END } },
  { "Water pot", { { BODY_TYPE, BODY_CLAY }, { BODY_TUNE, -12 }, { BODY_STRIKE, .9f }, { BODY_HARD, .45f }, STRUCK(.62f), { FX_TYPE, FX_SPRINGS }, { AMP_FX, .15f }, END } },
  { "Scrap iron", { { BODY_TYPE, BODY_METAL }, { BODY_STRIKE, .8f }, { BODY_HARD, .7f }, STRUCK(.8f), { FX_TYPE, FX_SPRINGS }, { AMP_FX, .2f }, END } },
  { "Clockwork log", { { BODY_TYPE, BODY_WOOD }, { BODY_STRIKE, .25f }, { BODY_RING, .6f }, { OSC_A_RADIO, 1 }, { OSC_A_PLAYS, 1 }, { OSC_A_HARMONICS, STATION(D_CLOCKWORK) }, { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { MUL_A, 1 }, { FILTER_FREQ, 1 }, { FILTER_ENV, 0 },
    { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .6f }, { FX_TYPE, FX_SPRINGS }, { AMP_FX, .25f }, END } },
  { "Bowed wood", { { BODY_TYPE, BODY_WOOD }, { BODY_STRIKE, 0 }, { BODY_RING, .7f }, { BODY_MIX, .85f }, { OSC_A_TIMBRE, .5f }, { OSC_A_MORPH, .3f }, { MUL_A, .8f }, { FILTER_FREQ, .8f }, { FILTER_ENV, .1f }, { ENV1_TIME1, .5f }, { ENV1_TIME3, .9f }, { ENV1_TIME4, .62f }, { AMP_SPREAD, .6f },
    { FX_TYPE, FX_SPRINGS }, { AMP_FX, .4f }, END } },
  { "Dusty strings", { { OSC_A_MODEL, 11 }, { OSC_A_HARMONICS, .35f }, { OSC_A_TIMBRE, .45f }, { OSC_A_MORPH, .7f }, { MUL_A, 1 }, { FILTER_FREQ, .9f }, { FILTER_ENV, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .78f }, { AMP_SPREAD, .6f },
    { FX_TYPE, FX_SPRINGS }, { FX_DRYWET, .7f }, { AMP_FX, .7f }, END } },
  // At the end, so that no older sound moves: a felt hammer on wire, a music box, and steel wire hit hard and left alone.
  { "Close felt", { { BODY_TYPE, BODY_WIRE }, { BODY_STRIKE, .85f }, { BODY_HARD, .04f }, { BODY_PLACE, .2f }, { BODY_RING, .5f }, { BODY_UNEVEN, .5f }, STRUCK(.45f), { FILTER_FREQ, .74f }, { FX_TYPE, FX_SPRINGS }, { FX_DENSITY, .9f }, { AMP_FX, .2f }, END } },
  { "Music box", { { BODY_TYPE, BODY_TINE }, { BODY_TUNE, 12 }, { BODY_STRIKE, .8f }, { BODY_HARD, .5f }, { BODY_RING, .5f }, { BODY_UNEVEN, 1 }, STRUCK(.82f), { FX_TYPE, FX_SPRINGS }, { AMP_FX, .12f }, END } },
  { "Fence wire", { { BODY_TYPE, BODY_WIRE }, { BODY_TUNE, -12 }, { BODY_STRIKE, .9f }, { BODY_HARD, .7f }, { BODY_PLACE, .1f }, { BODY_RING, .7f }, { BODY_UNEVEN, 1 }, STRUCK(.85f), { FX_TYPE, FX_SPRINGS }, { AMP_FX, .35f }, END } },
  // WORN: the whole sound goes through it.
#define FELT { BODY_TYPE, BODY_WIRE }, { BODY_STRIKE, .85f }, { BODY_HARD, .04f }, { BODY_PLACE, .2f }, { BODY_RING, .55f }, { BODY_UNEVEN, .5f }, STRUCK(.55f), { FILTER_FREQ, .78f }
#define BOWED { BODY_TYPE, BODY_WOOD }, { BODY_STRIKE, 0 }, { BODY_RING, .6f }, { BODY_MIX, .5f }, { OSC_A_TUNE, -12 }, { OSC_A_TIMBRE, .5f }, { OSC_A_MORPH, .3f }, { MUL_A, .8f }, { FILTER_FREQ, .68f }, { FILTER_ENV, .1f }, { ENV1_TIME1, .55f }, { ENV1_TIME3, .9f }, { ENV1_TIME4, .68f }, { AMP_SPREAD, .7f }
#define WORN(group, kind) { FX_TYPE, FX_WORN }, { FX_PROGRAM, group }, { FX_QUALITY, kind }, { FX_DRYWET, 1 }, { AMP_FX, 1 }
#define SOFT_KEYS { OSC_A_MODEL, 17 }, { OSC_A_HARMONICS, .32f }, { OSC_A_TIMBRE, .4f }, { OSC_A_MORPH, .6f }, { MUL_A, 1 }, { FILTER_FREQ, .72f }, { FILTER_KEY, .4f }, { FILTER_ENV, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .6f }, { AMP_SPREAD, .6f }
#define STRUMMED { OSC_A_MODEL, 11 }, { OSC_A_HARMONICS, .35f }, { OSC_A_TIMBRE, .5f }, { OSC_A_MORPH, .75f }, { MUL_A, 1 }, { FILTER_FREQ, .95f }, { FILTER_ENV, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .78f }, { AMP_SPREAD, .8f }
  { "Keys on an old LP", { SOFT_KEYS, WORN(0, 0), END } },
  { "Gramophone", { SOFT_KEYS, WORN(0, 2), END } },
  { "Station far away", { STRUMMED, WORN(1, 1), END } },
  { "Flat batteries", { SOFT_KEYS, WORN(1, 3), END } },
  { "Shoegaze chords", { STRUMMED, WORN(2, 0), END } },
  { "Trip-hop keys", { SOFT_KEYS, WORN(2, 1), END } },
  { "Sad tape", { FELT, WORN(2, 2), END } },
  { "Melting strings", { STRUMMED, WORN(2, 3), END } },
  { "Felt at half speed", { FELT, { BODY_STRIKE, 1 }, { BODY_TUNE, 12 }, { BODY_HARD, .2f }, { FILTER_FREQ, .92f }, WORN(3, 1), { FX_PITCH, -12 }, { FX_TIME, .1f }, { FX_REVERB, .7f }, END } },
  { "Dark strings, two tapes", { BOWED, WORN(3, 1), { FX_SIZE, .85f }, { FX_TIME, .12f }, { FX_REVERB, .85f }, { FX_FEEDBACK, .1f }, { AMP_SPREAD, 1 }, END } },
#undef FELT
#undef BOWED
  // One bowed string for every voice. The envelope is the arm: it moves the bow as well as the volume.
#define STRING(press, hair, place, uneven) { BODY_TYPE, BODY_BOWED }, { BODY_STRIKE, press }, { BODY_HARD, hair }, { BODY_PLACE, place }, { BODY_UNEVEN, uneven }, { MUL_A, 0 }, { MUL_B, 0 }, { FILTER_FREQ, 1 }, { FILTER_ENV, 0 }, { AMP_VEL, .6f }
  { "Contrabass section", { STRING(.45f, .32f, .4f, .5f), { VOICE_MODE, 1 }, { VOICE_COUNT, 8 }, { VOICE_DETUNE, .18f }, { AMP_SPREAD, .8f }, { ENV1_TIME1, .76f }, { ENV1_TIME2, .84f }, { ENV1_TIME3, .5f }, { ENV1_TIME4, .71f },
    { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_VOID }, { FX_FEEDBACK, .08f }, { FX_REVERB, .42f }, { AMP_FX, .55f }, END } },
  { "One old bass", { STRING(.6f, .5f, .5f, .7f), { AMP_SPREAD, .3f }, { ENV1_TIME1, .5f }, { ENV1_TIME2, .7f }, { ENV1_TIME3, .75f }, { ENV1_TIME4, .55f }, { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_VOID }, { FX_FEEDBACK, .1f }, { FX_REVERB, .25f }, { AMP_FX, .25f }, END } },
#undef STRUCK
#undef WORN
#undef SOFT_KEYS
#undef STRUMMED
  // PIANO. The amp's envelope is the damper: a long release is the pedal.
#define KEYS(kind, age, felt, wood, release) { OSC_A_RADIO, kind }, { OSC_A_HARMONICS, age }, { OSC_A_TIMBRE, felt }, { OSC_A_MORPH, wood }, { MUL_A, 1 }, { FILTER_FREQ, 1 }, { FILTER_ENV, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, release }, { AMP_VEL, .8f }
  { "Felt grand", { KEYS(PIANO_GRAND, 0, .5f, .5f, .45f), { AMP_SPREAD, .2f }, { AMP_FX, .2f }, { FX_DENSITY, .5f }, { FX_REVERB, .6f }, END } },
  { "Close upright", { KEYS(PIANO_UPRIGHT, .1f, .5f, .62f, .42f), { AMP_SPREAD, .15f }, { AMP_FX, .12f }, { FX_DENSITY, .5f }, { FX_REVERB, .5f }, END } },
  { "Piano on old tape", { KEYS(PIANO_TAPE, .5f, .5f, .4f, .62f), { AMP_SPREAD, .2f }, { AMP_FX, .3f }, { FX_DENSITY, .5f }, { FX_REVERB, .7f }, END } },
  { "Worn out tape", { KEYS(PIANO_TAPE, 1, .4f, .3f, .7f), { OSC_A_TUNE, -12 }, { AMP_SPREAD, .3f }, { AMP_FX, .4f }, { FX_DENSITY, .5f }, { FX_REVERB, .75f }, END } },
  { "Piano in the dark", { KEYS(PIANO_GRAND, .35f, .3f, .3f, .78f), { OSC_B_MODEL, 1 }, { OSC_B_HARMONICS, 0 }, { OSC_B_TIMBRE, 0 }, { OSC_B_MORPH, 0 }, { OSC_B_TUNE, -24 }, { MUL_B, .22f }, { AMP_SPREAD, .3f }, { AMP_FX, .7f }, { FX_DENSITY, .5f }, { FX_DRYWET, .6f }, { FX_REVERB, .85f }, END } },
  // Rubber and paper, dry. The light in the vactrol bends the pitch, so a hard hit bends further. CRUMPLE opens the VCA of plain noise, and RADIO
  // begins at a hit somewhere else in the recording of paper with every note. RECORDED(n): the middle of place n of thirty, from 0.
#define HIT(response, material) { AMP_TYPE, 1 }, { AMP_HIT, 1 }, { AMP_ENV, 0 }, { AMP_VEL, .7f }, { AMP_RESPONSE, response }, { AMP_MATERIAL, material }, { AMP_SPREAD, 0 }, { AMP_FX, 0 }, { FILTER_ENV, 0 }, { FILTER_KEY, 0 }, { OSC_A_DRIFT, 0 }, { OSC_B_DRIFT, 0 }
#define SINES { OSC_A_MODEL, 1 }, { OSC_A_HARMONICS, .05f }, { OSC_A_TIMBRE, .05f }, { OSC_A_MORPH, .5f }, { OSC_B_MODEL, 1 }, { OSC_B_HARMONICS, 0 }, { OSC_B_TIMBRE, 0 }, { OSC_B_MORPH, 0 }, { OSC_A_FM_SRC, SRC_OSC_B }, { MUL_A, .8f }
  { "Rubber ball", { HIT(.52f, .35f), SINES, { AMP_VACTROL, VACTROL_BOTH }, { OSC_B_TUNE, 7 }, { SLOT1_SRC, SRC_FOLLOWER }, { SLOT1_DST, 1 }, { SLOT1_AMT, .66f }, { SLOT2_SRC, SRC_FOLLOWER }, { SLOT2_DST, 6 }, { SLOT2_AMT, .5f },
    { FILTER_FREQ, .72f }, { FILTER_RESO, .58f }, { FILTER_DRIVE, .55f }, END } },
  { "Rubber band", { HIT(.55f, .62f), SINES, { OSC_A_TIMBRE, .3f }, { AMP_VACTROL, VACTROL_BOTH }, { OSC_B_TUNE, 24 }, { SLOT1_SRC, SRC_ENV3 }, { SLOT1_DST, 1 }, { SLOT1_AMT, .5f }, { SLOT2_SRC, SRC_FOLLOWER }, { SLOT2_DST, 6 }, { SLOT2_AMT, .35f },
    { ENV3_TYPE, 1 }, { ENV3_COUNT, 6 }, { ENV3_LOOP_FROM, 0 }, { ENV3_LOOP_TO, 0 }, { ENV3_SEG1, 2 }, { ENV3_TIME1, 0 }, { ENV3_SHAPE1, .2f }, { ENV3_SEG2, 0 }, { ENV3_TIME2, .42f }, { ENV3_SHAPE2, .5f }, { ENV3_SEG3, 2 }, { ENV3_TIME3, .95f }, { ENV3_SHAPE3, .2f },
    { ENV3_SEG4, 0 }, { ENV3_TIME4, .45f }, { ENV3_SHAPE4, .5f }, { ENV3_SEG5, 2 }, { ENV3_TIME5, .35f }, { ENV3_SHAPE5, .2f }, { ENV3_SEG6, 0 }, { ENV3_TIME6, .5f }, { ENV3_SHAPE6, .5f }, { FILTER_FREQ, .66f }, { FILTER_RESO, .45f }, { FILTER_DRIVE, .55f }, END } },
  { "Crumpled paper", { HIT(.72f, .5f), { AMP_VACTROL, VACTROL_VOLUME }, { OSC_A_MODEL, 9 }, { OSC_A_TUNE, 45 }, { OSC_A_HARMONICS, .95f }, { OSC_A_TIMBRE, 1 }, { OSC_A_MORPH, .2f }, { MUL_A, 0 }, { MUL_A_MOD, 1 }, { MUL_A_SRC, SRC_CRUMPLE },
    { OSC_B_MODEL, 9 }, { OSC_B_TUNE, 24 }, { OSC_B_HARMONICS, .5f }, { OSC_B_TIMBRE, 1 }, { OSC_B_MORPH, .1f }, { MUL_B, 0 }, { MUL_B_MOD, 1 }, { MUL_B_SRC, SRC_CRUMPLE },
    { BODY_TYPE, BODY_WOOD }, { BODY_TUNE, 12 }, { BODY_RING, 0 }, { BODY_MIX, .3f }, { BODY_STRIKE, .04f }, { BODY_HARD, .3f }, { FILTER_FREQ, 1 }, { FILTER_DRIVE, .8f }, END } },
  { "Paper hits", { HIT(.62f, .6f), { AMP_VACTROL, VACTROL_VOLUME }, { OSC_A_RADIO, 1 }, { OSC_A_PLAYS, PLAYS_HIT }, { OSC_A_HARMONICS, STATION(D_PAPER) }, { OSC_A_TIMBRE, .5f }, { OSC_A_TIMBRE_MOD, .48f }, { OSC_A_TIMBRE_SRC, SRC_RANDOM }, { OSC_A_MORPH, .5f }, { MUL_A, 1 },
    { BODY_TYPE, BODY_WOOD }, { BODY_TUNE, 12 }, { BODY_RING, 0 }, { BODY_MIX, .4f }, { BODY_STRIKE, 0 }, { FILTER_FREQ, 1 }, { FILTER_DRIVE, .5f }, END } },
  { "Rubber in paper", { HIT(.56f, .45f), SINES, { AMP_VACTROL, VACTROL_VOLUME }, { MUL_A, .5f }, { OSC_A_FM_SRC, 4 }, { OSC_B_RADIO, 1 }, { OSC_B_PLAYS, PLAYS_HIT }, { OSC_B_HARMONICS, STATION(D_PAPER) }, { OSC_B_TIMBRE, .5f }, { OSC_B_TIMBRE_MOD, .48f }, { OSC_B_TIMBRE_SRC, SRC_RANDOM }, { OSC_B_MORPH, .5f }, { MUL_B, 1 },
    { SLOT1_SRC, SRC_FOLLOWER }, { SLOT1_DST, 1 }, { SLOT1_AMT, .66f }, { FILTER_FREQ, 1 }, { FILTER_DRIVE, .5f }, END } },
  // BAD MP3 with DENSITY fully up.
  { "Wrecked MP3", { { OSC_A_MODEL, 11 }, { OSC_A_HARMONICS, .35f }, { OSC_A_TIMBRE, .5f }, { OSC_A_MORPH, .75f }, { MUL_A, 1 }, { OSC_B_MODEL, 17 }, { OSC_B_TUNE, -12 }, { OSC_B_HARMONICS, .32f }, { OSC_B_TIMBRE, .5f }, { OSC_B_MORPH, .6f }, { MUL_B, 1 }, { FILTER_FREQ, .95f }, { FILTER_ENV, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .78f }, { AMP_SPREAD, .8f },
    { FX_TYPE, FX_WORN }, { FX_PROGRAM, worn::WRECKS }, { FX_QUALITY, 0 }, { FX_DENSITY, 1 }, { FX_DRYWET, 1 }, { AMP_FX, 1 }, END } },
  // CLIMB and MOUTH, the filter in front of DRIVE
  { "Stairs without end", { { OSC_A_MODEL, 0 }, { OSC_A_TIMBRE, .5f }, { OSC_A_MORPH, 0 }, { OSC_A_HARMONICS, .53f }, { OSC_A_DRIFT, .3f }, { MUL_A, .7f }, { VFX_TYPE, VFX_CLIMB }, { VFX_AMOUNT, .75f }, { VFX_MOVE, .72f }, { FILTER_FREQ, .82f }, { FILTER_ENV, 0 },
    { ENV1_TIME1, .5f }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .68f }, { AMP_SPREAD, .6f }, { AMP_FX, .3f }, { FX_REVERB, .6f }, END } },
  { "Bass with a mouth", { { BODY_TYPE, BODY_BOWED }, { BODY_STRIKE, .5f }, { BODY_HARD, .6f }, { BODY_PLACE, .25f }, { BODY_UNEVEN, .5f }, { MUL_A, 0 }, { MUL_B, 0 }, { VFX_TYPE, VFX_MOUTH }, { VFX_AMOUNT, .7f }, { VFX_MOVE, .4f }, { FILTER_DRIVE, .55f }, { SLOT1_SRC, SRC_LFO1 }, { SLOT1_DST, 181 }, { SLOT1_AMT, .35f }, { LFO1_RATE, .3f },
    { FILTER_FREQ, 1 }, { FILTER_ENV, 0 }, { AMP_VEL, .6f }, { ENV1_TIME1, .55f }, { ENV1_TIME3, .9f }, { ENV1_TIME4, .6f }, { AMP_SPREAD, .3f }, { AMP_FX, .3f }, { FX_REVERB, .55f }, END } },
  // PIANO with DRUMS: twelve drums, one on each key, and they ring as they were recorded
  { "Skins and wood", { KEYS(PIANO_DRUMS, .15f, .6f, 1, .85f), { AMP_SPREAD, .25f }, { AMP_FX, .3f }, { FX_DENSITY, .5f }, { FX_REVERB, .5f }, END } },
#undef HIT
#undef SINES
  // SHOAL: sines that leave the note for a chord, under water. With a slow swell, held for ever, and short on a bass.
#define SWIM(chord, bright, gather, water, flow) { OSC_A_RADIO, kShoal }, { OSC_A_HARMONICS, (chord + .5f) / kNumShoalChords }, { OSC_A_TIMBRE, bright }, { OSC_A_MORPH, gather }, { OSC_A_DECAY, water }, { OSC_A_COLOUR, flow }, { MUL_A, .9f }, { FILTER_FREQ, 1 }, { FILTER_ENV, 0 }
  { "Shoal", { SWIM(1, .62f, 1, .7f, .4f), { ENV1_TIME1, .6f }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .78f }, { AMP_SPREAD, .5f }, { AMP_FX, .2f }, { FX_DENSITY, .5f }, { FX_REVERB, .6f }, END } },
  { "Cold water", { SWIM(3, .55f, 1, .85f, .25f), { OSC_A_TIMBRE_SRC, SRC_LFO1 }, { OSC_A_TIMBRE_MOD, .14f }, { LFO1_RATE, .12f }, { ENV1_TIME1, .8f }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .88f }, { AMP_SPREAD, .6f }, { AMP_FX, .5f }, { FX_DENSITY, .5f }, { FX_REVERB, .8f }, END } },
  { "Stone in the water", { SWIM(0, .3f, 0, .9f, .65f), { OSC_A_TUNE, -12 }, { OSC_A_TIMBRE_SRC, SRC_ENV2 }, { OSC_A_TIMBRE_MOD, .5f }, { ENV2_TIME2, .55f }, { ENV2_TIME3, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, .8f }, { ENV1_TIME4, .4f }, { AMP_SPREAD, 0 }, { AMP_FX, 0 }, END } },
#undef SWIM
  // The eight curves of SHAPES, each where it is at home. SHAPED(envelope, shape, seconds as a slider, vary, hold)
#define SHAPED(E, shape, time, vary, hold) { ENV##E##_TYPE, ENV_SHAPES }, { ENV##E##_TIME1, time }, { ENV##E##_TIME2, (shape + .5f) / kNumShapes }, { ENV##E##_TIME3, .5f }, { ENV##E##_TIME4, .5f }, { ENV##E##_TIME5, vary }, { ENV##E##_TIME6, hold }
  // Noise, let through by the curve, shakes a box.
#define THROWN(body) { BODY_TYPE, body }, { BODY_STRIKE, 0 }, { BODY_MIX, .92f }, { OSC_A_MODEL, 9 }, { OSC_A_TUNE, 12 }, { OSC_A_HARMONICS, .3f }, { OSC_A_TIMBRE, .8f }, { OSC_A_MORPH, .15f }, { MUL_A, 0 }, { MUL_A_MOD, 1 }, { MUL_A_SRC, SRC_ENV3 }, { FILTER_FREQ, .9f }, { FILTER_ENV, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .88f }, { AMP_VEL, .8f }
  { "Ball on a box", { THROWN(BODY_WOOD), SHAPED(3, SHAPE_BOUNCE, .587f, .25f, .5f), { ENV3_TIME4, .78f }, { BODY_RING, .35f }, { AMP_SPREAD, .3f }, { AMP_FX, .15f }, { FX_DENSITY, .5f }, { FX_REVERB, .5f }, END } },
  { "Down the stairs", { THROWN(BODY_CLAY), SHAPED(3, SHAPE_STUMBLE, .535f, .6f, .5f), { ENV3_TIME4, .78f }, { BODY_RING, .4f }, { AMP_SPREAD, .4f }, { AMP_FX, .2f }, { FX_DENSITY, .5f }, { FX_REVERB, .6f }, END } },
  { "Caught in the groove", { KEYS(PIANO_TAPE, .6f, .5f, .4f, 0), SHAPED(1, SHAPE_STUTTER, .552f, 0, 0), { AMP_SPREAD, .25f }, { AMP_FX, .3f }, { FX_DENSITY, .5f }, { FX_REVERB, .7f }, END } },
  { "Backwards, then struck", { { BODY_TYPE, BODY_BOWED }, { BODY_STRIKE, .6f }, { BODY_HARD, .5f }, { BODY_PLACE, .4f }, { BODY_UNEVEN, .6f }, { MUL_A, 0 }, { MUL_B, 0 }, { FILTER_FREQ, .74f }, { FILTER_ENV, .3f }, { AMP_VEL, .4f }, SHAPED(1, SHAPE_SLAP, .59f, 0, .5f), SHAPED(2, SHAPE_SLAP, .59f, 0, .5f),
    { AMP_SPREAD, .4f }, { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_VOID }, { FX_FEEDBACK, .1f }, { FX_REVERB, .35f }, { AMP_FX, .4f }, END } },
  { "Wet rubber", { { OSC_A_MODEL, 1 }, { OSC_A_HARMONICS, .05f }, { OSC_A_TIMBRE, .05f }, { OSC_A_MORPH, .5f }, { OSC_A_TIMBRE_SRC, SRC_ENV3 }, { OSC_A_TIMBRE_MOD, .3f }, { OSC_A_FM_SRC, SRC_ENV3 }, { OSC_A_FM, .4f }, { OSC_A_DRIFT, 0 }, { MUL_A, .8f }, { FILTER_FREQ, .55f }, { FILTER_RESO, .55f }, { FILTER_DRIVE, .5f }, { FILTER_ENV, 0 }, { FILTER_MOD, .35f }, { FILTER_MOD_SRC, SRC_ENV3 },
    { ENV1_TIME1, 0 }, { ENV1_TIME2, .74f }, { ENV1_TIME3, 0 }, { ENV1_TIME4, .7f }, { AMP_VEL, .7f }, SHAPED(3, SHAPE_WOBBLE, .482f, .25f, .5f), { AMP_SPREAD, .2f }, { AMP_FX, .1f }, { FX_DENSITY, .5f }, { FX_REVERB, .4f }, END } },
  { "Old breath", { { BODY_TYPE, BODY_BOWED }, { BODY_STRIKE, .5f }, { BODY_HARD, .5f }, { BODY_PLACE, .4f }, { BODY_UNEVEN, .5f }, { MUL_A, 0 }, { MUL_B, 0 }, { FILTER_FREQ, .7f }, { FILTER_ENV, .3f }, { AMP_VEL, .25f }, SHAPED(1, SHAPE_SIGH, .64f, .3f, 0), SHAPED(2, SHAPE_SIGH, .64f, .3f, 0), { ENV1_TIME4, .62f },
    { AMP_SPREAD, .7f }, { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_VOID }, { FX_FEEDBACK, .08f }, { FX_REVERB, .42f }, { AMP_FX, .5f }, END } },
  { "Two up, one down", { { OSC_A_MODEL, 1 }, { OSC_A_HARMONICS, .05f }, { OSC_A_TIMBRE, .16f }, { OSC_A_MORPH, .5f }, { OSC_A_DRIFT, .2f }, { OSC_A_FM_SRC, SRC_ENV3 }, { OSC_A_FM, .70711f }, { MUL_A, .7f }, { OSC_B_MODEL, 1 }, { OSC_B_TUNE, -12 }, { OSC_B_HARMONICS, .05f }, { OSC_B_TIMBRE, .22f }, { OSC_B_MORPH, .5f }, { OSC_B_DRIFT, .2f }, { MUL_B, .5f },
    { FILTER_FREQ, .68f }, { FILTER_ENV, 0 }, { ENV1_TIME1, .6f }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .82f }, SHAPED(3, SHAPE_STAIRS, .692f, 0, 0), { AMP_SPREAD, .4f }, { AMP_FX, .4f }, { FX_DENSITY, .5f }, { FX_REVERB, .75f }, END } },
  { "Old door", { { BODY_TYPE, BODY_WOOD }, { BODY_TUNE, 12 }, { BODY_STRIKE, 0 }, { BODY_RING, .2f }, { BODY_MIX, .5f }, { OSC_A_MODEL, 0 }, { OSC_A_HARMONICS, .5f }, { OSC_A_TUNE, 0 }, { OSC_A_TIMBRE, .9f }, { OSC_A_MORPH, .9f }, { OSC_A_DRIFT, .3f }, { OSC_A_FM_SRC, SRC_ENV3 }, { OSC_A_FM, .6f }, { MUL_A, 0 }, { MUL_A_MOD, .8f }, { MUL_A_SRC, SRC_ENV3 }, { FILTER_FREQ, .62f }, { FILTER_RESO, .35f }, { FILTER_ENV, 0 }, { FILTER_MOD, .25f }, { FILTER_MOD_SRC, SRC_ENV3 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .88f },
    SHAPED(3, SHAPE_CREAK, .64f, .5f, .5f), { AMP_SPREAD, .3f }, { AMP_FX, .3f }, { FX_DENSITY, .5f }, { FX_REVERB, .6f }, END } },
  // What a modulator can be instead of a wave, each where it is at home. MOVES(MOD1 or LFO1, type, frequency, SHAPE, SLOPE, SMOOTHNESS)
#define MOVES(M, type, rate, shape, slope, smooth) { M##_TYPE, type }, { M##_RATE, rate }, { M##_SHAPE, shape }, { M##_SLOPE, slope }, { M##_SMOOTH, smooth }
#define BOWS(force, hair, place) { BODY_TYPE, BODY_BOWED }, { BODY_STRIKE, force }, { BODY_HARD, hair }, { BODY_PLACE, place }, { BODY_UNEVEN, .5f }, { MUL_A, 0 }, { MUL_B, 0 }, { FILTER_ENV, 0 }, { AMP_VEL, .4f }, { ENV1_TIME1, .68f }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .78f }
#define HALL(send) { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_VOID }, { FX_FEEDBACK, .08f }, { FX_REVERB, .42f }, { AMP_FX, send }
  // Every string by itself: where it is bowed, how bright, how loud, and a little of the pitch.
  { "Strings that wander", { BOWS(.55f, .5f, .35f), MOVES(MOD1, MOTION_ROAM, .36f, .45f, .5f, .5f), MOVES(MOD2, MOTION_ROAM, .36f, .3f, .35f, .5f), { FILTER_FREQ, .6f }, { FILTER_MOD, .42f }, { FILTER_MOD_SRC, SRC_MOD1 },
    { SLOT1_SRC, SRC_MOD2 }, { SLOT1_DST, 162 - 13 }, { SLOT1_AMT, .3f }, { AMP_SPREAD, .8f }, HALL(.45f), END } },
  // An old test generator through a filter: eight values that almost come back, and every one leaks away a little.
  { "Eight that come back", { { OSC_A_MODEL, 1 }, { OSC_A_HARMONICS, .05f }, { OSC_A_TIMBRE, .3f }, { OSC_A_MORPH, .5f }, { OSC_A_DRIFT, .25f }, { MUL_A, .5f }, MOVES(LFO1, MOTION_SH, .74f, .9f, .6f, .6f), MOVES(LFO2, MOTION_ROAM, .2f, .5f, .5f, .5f),
    { FILTER_FREQ, .52f }, { FILTER_RESO, .62f }, { FILTER_DRIVE, .45f }, { FILTER_ENV, 0 }, { FILTER_MOD, .42f }, { FILTER_MOD_SRC, SRC_LFO1 }, { OSC_A_FM_SRC, SRC_LFO2 }, { OSC_A_FM, .07f }, { ENV1_TIME1, .35f }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .68f }, { AMP_SPREAD, .4f }, HALL(.35f), END } },
  { "Never the same swing", { { OSC_A_MODEL, 0 }, { OSC_A_HARMONICS, .5f }, { OSC_A_TIMBRE, .5f }, { OSC_A_MORPH, .1f }, { OSC_A_DRIFT, .3f }, { MUL_A, .45f }, MOVES(LFO1, MOTION_PENDULUM, .5f, .55f, .5f, .35f), { FILTER_FREQ, .46f }, { FILTER_RESO, .5f }, { FILTER_DRIVE, .5f }, { FILTER_ENV, 0 }, { FILTER_MOD, .4f }, { FILTER_MOD_SRC, SRC_LFO1 },
    { OSC_A_TIMBRE_SRC, SRC_LFO1 }, { OSC_A_TIMBRE_MOD, .25f }, { AMP_PAN_SRC, SRC_LFO1 }, { AMP_PAN_MOD, .35f }, { ENV1_TIME1, .5f }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .72f }, { AMP_SPREAD, .3f }, HALL(.35f), END } },
  // Something small that runs over a box, stops, and runs again.
  { "Mice in the wall", { { BODY_TYPE, BODY_WOOD }, { BODY_STRIKE, .3f }, { BODY_MIX, .9f }, { BODY_RING, .3f }, { OSC_A_MODEL, 9 }, { OSC_A_TUNE, 12 }, { OSC_A_HARMONICS, .3f }, { OSC_A_TIMBRE, .8f }, { OSC_A_MORPH, .15f }, { MUL_A, 0 }, { MUL_A_MOD, 1 }, { MUL_A_SRC, SRC_MOD1 }, { FILTER_FREQ, .9f }, { FILTER_ENV, 0 },
    MOVES(MOD1, MOTION_FLURRY, .5f, .75f, .6f, .85f), { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .5f }, { AMP_SPREAD, .8f }, HALL(.25f), END } },
  // The pitch and the filter hang on springs, and every note shakes them: CYCLE is off.
  { "Hung on a spring", { KEYS(PIANO_TAPE, .5f, .55f, .4f, .1f), MOVES(MOD1, MOTION_SPRING, .42f, .52f, .62f, .5f), { MOD1_CYCLE, 0 }, { OSC_A_FM_SRC, SRC_MOD1 }, { OSC_A_FM, .16f }, { AMP_PAN_SRC, SRC_MOD1 }, { AMP_PAN_MOD, .5f }, { AMP_SPREAD, .25f }, HALL(.35f), END } },
  // Half a minute for a tide, and a quarter of an hour until the highest one comes back.
  { "Low water, high water", { BOWS(.45f, .6f, .4f), MOVES(LFO1, MOTION_MOON, .7f, .6f, .4f, .5f), { FILTER_FREQ, .55f }, { FILTER_MOD, .5f }, { FILTER_MOD_SRC, SRC_LFO1 }, { ENV1_TIME1, .8f }, { ENV1_TIME4, .86f }, { AMP_SPREAD, .8f }, { AMP_MOD_SRC, SRC_LFO1 }, { AMP_MOD, .35f }, { AMP_ENV, .7f }, HALL(.5f), END } },
#undef MOVES
#undef BOWS
#undef HALL
#undef THROWN
#undef SHAPED
  // LATE RADIO. A noisy station that leans, very slowly, towards one that sings. MORPH lets the neighbour through, see core/radio.h.
  // ON_AIR(station, morph, how far it leans). All voices hear one radio, so an LFO of the part leans it and not a modulator of the voice.
#define STATION_NO(n) { OSC_A_RADIO, 1 }, { OSC_A_HARMONICS, STATION(n) }
#define ON_AIR(n, morph, lean) STATION_NO(n), { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, morph }, { OSC_A_MORPH_MOD, lean }, { OSC_A_MORPH_SRC, SRC_LFO1 }, { LFO1_TYPE, MOTION_ROAM }
#define CABLE(n, from, to, amount) { SLOT##n##_SRC, from }, { SLOT##n##_DST, to }, { SLOT##n##_AMT, amount }
#define SINE(L) { OSC_##L##_MODEL, 1 }, { OSC_##L##_HARMONICS, 0 }, { OSC_##L##_TIMBRE, 0 }, { OSC_##L##_MORPH, 0 }
#define SWELLS(attack, release) { ENV1_TIME1, attack }, { ENV1_TIME3, 1 }, { ENV1_TIME4, release }
  { "Crackle that remembers", { ON_AIR(D_VINYL, .68f, .16f), { LFO1_RATE, .3f }, { VOICE_MODE, 2 }, { MUL_A, 1 }, { FILTER_FREQ, .82f }, { FILTER_RESO, .2f }, { FILTER_DRIVE, .5f }, { FILTER_ENV, 0 }, SWELLS(.35f, .8f), { AMP_SPREAD, 0 }, { AMP_FX, .45f },
    { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_VELVET }, { FX_REVERB, .6f }, CABLE(1, SRC_WHEEL, 4, .12f), END } },
  // The choir is found by three narrow filters, one for each key that is held.
  { "Chord in the crackle", { ON_AIR(D_VINYL, .72f, .13f), { LFO1_RATE, .34f }, { MUL_A, .35f }, { FILTER_MODE, .5f }, { FILTER_RESO, .84f }, { FILTER_KEY, 1 }, { FILTER_FREQ, .48f }, { FILTER_ENV, 0 }, SWELLS(.55f, .8f), { AMP_SPREAD, .9f }, { AMP_FX, .5f },
    { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_DAWN }, { FX_REVERB, .6f }, CABLE(1, SRC_WHEEL, 20, -.2f), END } },
  { "Numbers after midnight", { ON_AIR(D_NUMBERS, .66f, .18f), { LFO1_RATE, .26f }, { OSC_A_TUNE, -3 }, { MUL_A, .9f }, SINE(B), { OSC_B_TUNE, -12 }, { OSC_B_DRIFT, .3f }, { MUL_B, .4f }, { FILTER_FREQ, .72f }, { FILTER_RESO, .25f }, { FILTER_ENV, .1f }, SWELLS(.4f, .75f), { AMP_SPREAD, .3f },
    { AMP_FX, .4f }, { FX_DENSITY, .5f }, { FX_REVERB, .7f }, CABLE(1, SRC_WHEEL, 4, .12f), END } },
  { "Humming in the wind", { STATION_NO(D_HUMMING), { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { LFO1_TYPE, MOTION_ROAM }, { LFO1_RATE, .3f }, { MUL_A, .7f }, { MUL_A_MOD, .4f }, { MUL_A_SRC, SRC_LFO1 }, { OSC_B_MODEL, 9 }, { OSC_B_HARMONICS, .35f }, { OSC_B_TIMBRE, .9f }, { OSC_B_MORPH, .45f }, CABLE(2, SRC_LFO1, 8, .12f), { MUL_B, .14f }, { MUL_B_MOD, -.14f }, { MUL_B_SRC, SRC_LFO1 }, { FILTER_FREQ, .7f }, { FILTER_ENV, 0 }, { FILTER_MOD, .18f }, { FILTER_MOD_SRC, SRC_LFO1 },
    SWELLS(.6f, .82f), { AMP_SPREAD, .8f }, { AMP_FX, .5f }, { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_UNDERTOW }, { FX_REVERB, .55f }, CABLE(1, SRC_WHEEL, 16, .4f), END } },
  // The singer follows the last key, as a record under a finger, and a wall takes the top off.
  { "Singer next door", { STATION_NO(D_LULLABY), { OSC_A_TIMBRE, .02f }, { OSC_A_MORPH, .5f }, { OSC_A_PLAYS, PLAYS_LOOP }, { OSC_A_KEYS, 1 }, { VOICE_MODE, 2 }, { MUL_A, 1 }, { FILTER_FREQ, .5f }, { FILTER_RESO, .35f }, { FILTER_ENV, 0 }, { FILTER_DRIVE, .4f }, { OSC_A_FM_SRC, SRC_LFO2 }, { OSC_A_FM, .025f }, { LFO2_TYPE, MOTION_ROAM }, { LFO2_RATE, .5f },
    SWELLS(.2f, .7f), { AMP_SPREAD, 0 }, { AMP_FX, .5f }, { FX_DENSITY, .5f }, { FX_REVERB, .65f }, CABLE(1, SRC_WHEEL, 19, .4f), END } },
  // The piano opens the radio: an envelope follower in the patch would do the same. What you play is what lets the voice in.
  { "Piano lets a voice in", { KEYS(PIANO_GRAND, .15f, .45f, .5f, .7f), { MUL_A, .9f }, { OSC_B_RADIO, 2 }, { OSC_B_HARMONICS, STATION(D_HUMMING) }, { OSC_B_TIMBRE, 0 }, { OSC_B_MORPH, .5f }, { MUL_B, 0 }, { MUL_B_MOD, .8f }, { MUL_B_SRC, SRC_ENV2 }, { ENV2_TIME1, .6f }, { ENV2_TIME2, .7f }, { ENV2_TIME3, .2f }, { ENV2_TIME4, .75f },
    { AMP_SPREAD, .2f }, { AMP_FX, .4f }, { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_VELVET }, { FX_REVERB, .6f }, CABLE(1, SRC_WHEEL, 16, .6f), END } },
  // The stations are in tune, see core/dial.h: VINYL, CHOIR and LULLABY go with A minor, HUMMING with D minor.
  // PATCH BAY. One technique in each, and the mod wheel turns what it is about.
  { "Wavefolder sweep", { SINE(A), { OSC_A_TUNE, -12 }, { MUL_A, .7f }, { FILTER_FREQ, 1 }, { FILTER_RESO, 0 }, { FILTER_ENV, 0 }, { FILTER_FOLD, .03f }, { AMP_TYPE, 1 }, { AMP_VACTROL, CELLS_BOTH }, { AMP_HIT, .7f }, { AMP_ENV, .55f }, { AMP_RESPONSE, .55f }, { AMP_VEL, .7f }, { ENV1_TIME1, 0 }, { ENV1_TIME2, .68f }, { ENV1_TIME3, .15f }, { ENV1_TIME4, .6f },
    CABLE(1, SRC_WHEEL, 22, .7f), CABLE(2, SRC_ENV2, 22, .15f), CABLE(3, SRC_VELOCITY, 22, .1f), { ENV2_TIME1, .1f }, { ENV2_TIME2, .72f }, { ENV2_TIME3, 0 }, { AMP_SPREAD, .5f }, { FX_TYPE, FX_SPRINGS }, { AMP_FX, .25f }, END } },
  // Nothing plays but the filter: a click of noise, three thousandths of a second long, and the peak rings.
  { "Pinged filter", { { OSC_A_MODEL, 9 }, { OSC_A_TUNE, 24 }, { OSC_A_HARMONICS, .5f }, { OSC_A_TIMBRE, .8f }, { OSC_A_MORPH, 0 }, { MUL_A, 0 }, { MUL_A_MOD, 1 }, { MUL_A_SRC, SRC_ENV3 }, { ENV3_TIME1, 0 }, { ENV3_TIME2, .27f }, { ENV3_TIME3, 0 }, { ENV3_TIME4, 0 }, { FILTER_MODE, .5f }, { FILTER_RESO, .875f }, { FILTER_KEY, 1 }, { FILTER_FREQ, .48f }, { FILTER_ENV, .04f }, { FILTER_DRIVE, .7f },
    { ENV2_TIME1, 0 }, { ENV2_TIME2, .3f }, { ENV2_TIME3, 0 }, SWELLS(0, .8f), { AMP_VEL, .7f }, { AMP_SPREAD, .8f }, { AMP_FX, .4f }, { FX_DENSITY, .5f }, { FX_REVERB, .65f }, CABLE(1, SRC_WHEEL, 20, -.3f), END } },
  // Oscillator B is not heard: it shakes the filter as fast as a tone.
  { "Audio-rate filter FM", { { OSC_A_MODEL, 0 }, { OSC_A_TUNE, -12 }, { OSC_A_TIMBRE, .5f }, { OSC_A_MORPH, .2f }, { OSC_A_HARMONICS, .5f }, { MUL_A, .7f }, SINE(B), { OSC_B_TUNE, -5 }, { MUL_B, 0 }, { FILTER_FREQ, .5f }, { FILTER_RESO, .6f }, { FILTER_KEY, .8f }, { FILTER_ENV, .2f }, { FILTER_DRIVE, .5f }, { FILTER_MOD_SRC, SRC_OSC_B }, { FILTER_MOD, .22f }, { ENV2_TIME1, .05f }, { ENV2_TIME2, .6f }, { ENV2_TIME3, .2f },
    { ENV1_TIME1, .05f }, { ENV1_TIME4, .5f }, { AMP_SPREAD, .4f }, { AMP_FX, .2f }, { FX_DENSITY, .5f }, { FX_REVERB, .5f }, CABLE(1, SRC_WHEEL, 144, .6f), CABLE(2, SRC_MOD1, 144, .1f), { MOD1_TYPE, MOTION_ROAM }, { MOD1_RATE, .45f }, END } },
  { "Slow FM pad", { SINE(A), SINE(B), { OSC_B_TUNE, 19 }, { OSC_B_FINE, .06f }, { OSC_A_FM_SRC, SRC_OSC_B }, { OSC_A_FM, .1f }, { OSC_A_DRIFT, .2f }, { MUL_A, .8f }, { MUL_B, 0 }, { FILTER_FREQ, .9f }, { FILTER_ENV, 0 }, SWELLS(.5f, .84f), { AMP_SPREAD, .8f }, { MOD1_TYPE, MOTION_ROAM }, { MOD1_RATE, .4f }, CABLE(1, SRC_MOD1, 6, .12f), CABLE(2, SRC_WHEEL, 6, .35f),
    { AMP_FX, .5f }, { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_DAWN }, { FX_REVERB, .65f }, END } },
  // A speaker in a clay pot: rain shakes it, and the pot has the pitch of the key.
  { "Rain in clay", { STATION_NO(D_RAIN), { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { MUL_A, 1 }, { BODY_TYPE, BODY_CLAY }, { BODY_STRIKE, .25f }, { BODY_RING, .85f }, { BODY_MIX, 1 }, { BODY_HARD, .5f }, { FILTER_FREQ, .9f }, { FILTER_ENV, 0 }, SWELLS(.3f, .78f), { AMP_SPREAD, .8f }, { AMP_FX, .35f }, { FX_TYPE, FX_SPRINGS },
    CABLE(1, SRC_WHEEL, 130, -.5f), CABLE(2, SRC_MOD1, 135, .3f), { MOD1_TYPE, MOTION_ROAM }, { MOD1_RATE, .45f }, END } },
  { "Ring-modulated speech", { STATION_NO(D_THE_RAVEN), { OSC_A_TIMBRE, .05f }, { OSC_A_MORPH, .5f }, { MUL_A, .12f }, SINE(B), { MUL_B, 0 }, { MUL_AB, 1 }, { FILTER_FREQ, .75f }, { FILTER_RESO, .2f }, { FILTER_DRIVE, .6f }, { FILTER_ENV, 0 }, SWELLS(.25f, .7f), { AMP_SPREAD, .8f }, { AMP_FX, .45f }, { FX_DENSITY, .5f }, { FX_REVERB, .7f },
    CABLE(1, SRC_WHEEL, 15, .8f), CABLE(2, SRC_WHEEL, 17, -1), END } },
  // Grains, three tenths of a second long, out of what was played a moment ago, some of them an octave up.
  { "Granular plucks", { { BODY_TYPE, BODY_WIRE }, { BODY_STRIKE, .85f }, { BODY_HARD, .06f }, { BODY_PLACE, .2f }, { BODY_RING, .5f }, { BODY_UNEVEN, .5f }, { MUL_A, 0 }, { FILTER_FREQ, .78f }, { FILTER_ENV, 0 }, SWELLS(0, .6f), { AMP_VEL, .8f }, { AMP_SPREAD, .4f }, { AMP_FX, .8f },
    { FX_TYPE, FX_GRAINS }, { FX_DENSITY, .78f }, { FX_TIME, .3f }, { FX_TIME_RND, .9f }, { FX_SIZE, .62f }, { FX_PITCH, 12 }, { FX_PITCH_RND, 0 }, { FX_SHAPE, .6f }, { FX_FEEDBACK, .35f }, { FX_DRYWET, .55f }, { FX_REVERB, .5f }, CABLE(1, SRC_WHEEL, 87, .6f), END } },
  // Two effects, one after the other: grains, and the hall behind them. The wheel is how much of the first goes on into the second.
  { "Grains into reverb", { KEYS(PIANO_UPRIGHT, .25f, .4f, .4f, .6f), { AMP_SPREAD, .3f }, { AMP_FX, .7f }, { FX_TYPE, FX_GRAINS }, { FX_DENSITY, .85f }, { FX_TIME, .2f }, { FX_TIME_RND, .8f }, { FX_SIZE, .85f }, { FX_PITCH, -12 }, { FX_SHAPE, .7f }, { FX_FEEDBACK, .2f }, { FX_DRYWET, .45f }, { FX_REVERB, 0 },
    { FX2_TYPE, FX_ODDCOAST }, { FX2_PROGRAM, FX_DAWN }, { FX2_REVERB, .7f }, { FX2_DRYWET, .6f }, { FX2_FEEDBACK, .3f }, { FX_INTO, .5f }, CABLE(1, SRC_WHEEL, 202, .5f), END } },
  { "Random wavetable notes", { { OSC_A_MODEL, 5 }, { OSC_A_HARMONICS, .55f }, { OSC_A_TIMBRE, .5f }, { OSC_A_MORPH, .5f }, { OSC_A_TIMBRE_MOD, .5f }, { OSC_A_TIMBRE_SRC, SRC_RANDOM }, { OSC_A_MORPH_MOD, -.5f }, { OSC_A_MORPH_SRC, SRC_RANDOM }, { MUL_A, .8f }, { FILTER_FREQ, .7f }, { FILTER_ENV, .15f }, { ENV1_TIME1, 0 }, { ENV1_TIME2, .68f }, { ENV1_TIME3, 0 }, { ENV1_TIME4, .68f },
    { AMP_PAN_SRC, SRC_RANDOM }, { AMP_PAN_MOD, .8f }, { AMP_SPREAD, 0 }, CABLE(1, SRC_RANDOM, 38, .1f), CABLE(2, SRC_WHEEL, 2, .25f), { AMP_FX, .5f }, { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_VELVET }, { FX_REVERB, .55f }, END } },
  // The bank VOWELS is a map of 8 x 8 waves, and every note takes its own slow walk over it.
  { "Wavetable random walk", { { OSC_A_MODEL, 5 }, { OSC_A_HARMONICS, .5625f }, { OSC_A_TIMBRE, .5f }, { OSC_A_MORPH, .5f }, { OSC_A_TIMBRE_MOD, .45f }, { OSC_A_TIMBRE_SRC, SRC_MOD1 }, { OSC_A_MORPH_MOD, .45f }, { OSC_A_MORPH_SRC, SRC_MOD2 }, { OSC_A_DRIFT, .2f }, { MUL_A, .7f }, SINE(B), { OSC_B_TUNE, -12 }, { MUL_B, .25f }, { MOD1_TYPE, MOTION_ROAM }, { MOD1_RATE, .38f }, { MOD2_TYPE, MOTION_ROAM }, { MOD2_RATE, .33f },
    { FILTER_FREQ, .68f }, { FILTER_RESO, .15f }, { FILTER_ENV, .1f }, SWELLS(.55f, .8f), { AMP_SPREAD, .9f }, { AMP_FX, .4f }, { FX_DENSITY, .5f }, { FX_REVERB, .65f }, CABLE(1, SRC_WHEEL, 29, .35f), CABLE(2, SRC_WHEEL, 33, .35f), END } },
  // Line 1 is a vibrato with its depth at nothing. The wheel opens it, and the filter a little: a cable into the attenuverter of another.
  { "Bow, vibrato on the wheel", { { BODY_TYPE, BODY_BOWED }, { BODY_STRIKE, .5f }, { BODY_HARD, .5f }, { BODY_PLACE, .35f }, { BODY_UNEVEN, .5f }, { MUL_A, 0 }, { MUL_B, 0 }, { FILTER_FREQ, .58f }, { FILTER_ENV, 0 }, SWELLS(.55f, .68f), { AMP_VEL, .5f },
    { LFO1_RATE, .76f }, { LFO1_SHAPE, .65f }, CABLE(1, SRC_LFO1, 131, 0), CABLE(2, SRC_WHEEL, 148, .015f), CABLE(3, SRC_WHEEL, 19, .25f), { AMP_SPREAD, .3f }, { AMP_FX, .4f }, { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_VELVET }, { FX_REVERB, .5f }, END } },
  // JOURNEYS. Each goes from one place to another while you hold a key, and all of it stays on the white keys, so that they can be morphed into each other. What does not is said.
  { "Vinyl into choir", { STATION_NO(D_VINYL), { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { ENV3_TIME1, .95f }, { ENV3_TIME3, 1 }, { ENV3_TIME4, .85f }, CABLE(1, SRC_ENV3, 4, .5f), { VOICE_MODE, 2 }, { MUL_A, 1 }, SINE(B), { OSC_B_TUNE, -12 }, { MUL_B, 0 }, { MUL_B_MOD, .35f }, { MUL_B_SRC, SRC_ENV3 },
    { FILTER_FREQ, .6f }, { FILTER_RESO, .2f }, { FILTER_ENV, 0 }, CABLE(2, SRC_ENV3, 19, .3f), SWELLS(.3f, .85f), { AMP_SPREAD, 0 }, { AMP_FX, .3f }, CABLE(3, SRC_ENV3, 55, .4f), { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_DAWN }, { FX_REVERB, .7f }, END } },
  // The keyboard is the dial: one semitone is one station, and C4 is WIND. Two lines, because one alone is not strong enough.
  { "One station per key", { STATION_NO(D_WIND), { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { OSC_A_PLAYS, PLAYS_LOOP }, CABLE(1, SRC_KEY, 2, 30.f / kAllStations), CABLE(2, SRC_KEY, 2, 30.f / kAllStations), CABLE(3, SRC_WHEEL, 4, .5f), { VOICE_MODE, 2 }, { MUL_A, 1 }, { FILTER_FREQ, .85f }, { FILTER_DRIVE, .7f }, { FILTER_ENV, 0 }, SWELLS(.1f, .8f), { AMP_SPREAD, 0 }, { AMP_FX, .45f },
    { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_VELVET }, { FX_REVERB, .6f }, END } },
  // An octave down, and every note lets the needle fall somewhere else in the recording.
  { "Cellos, random start", { STATION_NO(D_DARK_CELLOS), { OSC_A_TUNE, -12 }, { OSC_A_TIMBRE, .5f }, { OSC_A_TIMBRE_MOD, .45f }, { OSC_A_TIMBRE_SRC, SRC_RANDOM }, { OSC_A_MORPH, .5f }, { OSC_A_PLAYS, PLAYS_LOOP }, { VOICE_MODE, 2 }, { MUL_A, 1 }, SINE(B), { OSC_B_TUNE, -12 }, { MUL_B, .3f }, { FILTER_FREQ, .6f }, { FILTER_ENV, .15f }, { FILTER_RESO, .15f }, { ENV2_TIME1, .78f }, { ENV2_TIME3, .6f },
    SWELLS(.66f, .8f), { AMP_SPREAD, 0 }, { AMP_FX, .4f }, { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_VOID }, { FX_FEEDBACK, .1f }, { FX_REVERB, .45f }, CABLE(1, SRC_WHEEL, 4, .35f), END } },
  // Chords: a narrow filter for each key finds its own note in ice, and then in the two voices beside it on the dial.
  { "Ice, tuned by the keys", { ON_AIR(D_ICE, .5f, .45f), { LFO1_RATE, .36f }, { MUL_A, .5f }, { FILTER_MODE, .5f }, { FILTER_RESO, .85f }, { FILTER_KEY, 1 }, { FILTER_FREQ, .48f }, { FILTER_ENV, 0 }, SWELLS(.5f, .82f), { AMP_SPREAD, .9f }, { AMP_FX, .5f }, CABLE(1, SRC_WHEEL, 20, -.3f),
    { FX_TYPE, FX_GRAINS }, { FX_DENSITY, .82f }, { FX_TIME, .4f }, { FX_TIME_RND, .8f }, { FX_SIZE, .8f }, { FX_PITCH, 12 }, { FX_PITCH_RND, 0 }, { FX_SHAPE, .8f }, { FX_FEEDBACK, .3f }, { FX_DRYWET, .4f }, { FX_REVERB, 0 }, { FX2_TYPE, FX_ODDCOAST }, { FX2_PROGRAM, FX_DAWN }, { FX2_REVERB, .65f }, { FX2_DRYWET, .5f }, END } },
  // The choir shakes two strings in every voice, which are tuned to the keys.
  { "Choir through wire", { STATION_NO(D_CHOIR), { OSC_A_TIMBRE, .1f }, { OSC_A_MORPH, .5f }, { MUL_A, .8f }, { BODY_TYPE, BODY_WIRE }, { BODY_STRIKE, .12f }, { BODY_RING, .85f }, { BODY_HARD, .2f }, { BODY_UNEVEN, .3f }, { BODY_MIX, .9f }, CABLE(1, SRC_WHEEL, 130, -.7f), { FILTER_FREQ, .75f }, { FILTER_ENV, 0 }, SWELLS(.2f, .82f), { AMP_SPREAD, .8f }, { AMP_FX, .45f },
    { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_UNDERTOW }, { FX_REVERB, .55f }, END } },
  // A short chord through a band-pass that is never at the same place twice, and an echo that gets darker each time round.
  { "Dub chord", { { OSC_A_MODEL, 0 }, { OSC_A_TIMBRE, .5f }, { OSC_A_MORPH, .75f }, { OSC_A_HARMONICS, .52f }, { OSC_A_DRIFT, .3f }, { MUL_A, .6f }, { OSC_B_MODEL, 9 }, { OSC_B_HARMONICS, .4f }, { OSC_B_TIMBRE, .3f }, { OSC_B_MORPH, .2f }, { MUL_B, .1f }, { FILTER_MODE, .25f }, { FILTER_FREQ, .47f }, { FILTER_RESO, .4f }, { FILTER_ENV, .18f }, { FILTER_DRIVE, .4f }, { ENV2_TIME1, .1f }, { ENV2_TIME2, .55f }, { ENV2_TIME3, 0 }, { ENV2_TIME4, .5f },
    { LFO1_TYPE, MOTION_ROAM }, { LFO1_RATE, .36f }, CABLE(1, SRC_LFO1, 19, .14f), CABLE(2, SRC_RANDOM, 19, .05f), CABLE(3, SRC_WHEEL, 19, .25f), { ENV1_TIME1, .08f }, { ENV1_TIME2, .58f }, { ENV1_TIME3, 0 }, { ENV1_TIME4, .55f }, { AMP_SPREAD, .5f }, { AMP_FX, .75f },
    { FX_TYPE, FX_WORN }, { FX_PROGRAM, 6 }, { FX_QUALITY, 0 }, { FX_TIME, .5714f }, { FX_FEEDBACK, .58f }, { FX_DRYWET, .5f }, { FX_DENSITY, .4f }, { FX_SHAPE, .38f }, { FX_SIZE, .5f }, { FX_REVERB, .3f }, { FX2_TYPE, FX_ODDCOAST }, { FX2_PROGRAM, FX_VELVET }, { FX2_REVERB, .6f }, { FX2_DRYWET, .35f }, END } },
  // A bass bow with a little of what TINY CLICKS has around it: hits out of the recording, one for each note, and none of them the same.
  { "Low bow and clicks", { { BODY_TYPE, BODY_BOWED }, { BODY_TUNE, -12 }, { BODY_STRIKE, .6f }, { BODY_HARD, .55f }, { BODY_PLACE, .3f }, { BODY_UNEVEN, .55f }, { BODY_RING, .6f }, { BODY_MIX, .8f }, { OSC_A_RADIO, 2 }, { OSC_A_HARMONICS, STATION(D_TINY_CLICKS) }, { OSC_A_PLAYS, PLAYS_ON }, { OSC_A_TIMBRE, .3f }, { OSC_A_MORPH, .5f }, { MUL_A, .8f },
    { FILTER_FREQ, .7f }, { FILTER_ENV, 0 }, { FILTER_DRIVE, .5f }, SWELLS(.62f, .78f), { AMP_VEL, .5f }, { AMP_SPREAD, .4f }, { AMP_FX, .35f }, { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_VOID }, { FX_FEEDBACK, .1f }, { FX_REVERB, .42f }, CABLE(1, SRC_WHEEL, 135, -.25f), CABLE(2, SRC_WHEEL, 19, .25f), END } },
  // For the setups: a small hit out of a station that gives clicks.
  { "Clicks", { { OSC_A_RADIO, 2 }, { OSC_A_HARMONICS, STATION(D_TINY_CLICKS) }, { OSC_A_PLAYS, PLAYS_HIT }, { OSC_A_TIMBRE, .5f }, { OSC_A_TIMBRE_MOD, .48f }, { OSC_A_TIMBRE_SRC, SRC_RANDOM }, { OSC_A_MORPH, .5f }, { OSC_A_KEYS, 1 }, { VOICE_MODE, 2 }, { MUL_A, 1 }, { MUL_POST, 1 }, { FILTER_MODE, .25f }, { FILTER_FREQ, .75f }, { FILTER_RESO, .3f }, { FILTER_DRIVE, .8f }, { FILTER_ENV, 0 }, CABLE(1, SRC_RANDOM, 19, .2f),
    { ENV1_TIME1, 0 }, { ENV1_TIME2, .52f }, { ENV1_TIME3, 0 }, { ENV1_TIME4, .5f }, { AMP_VEL, .8f }, { AMP_PAN_SRC, SRC_RANDOM }, { AMP_PAN_MOD, .7f }, { AMP_SPREAD, 0 }, { AMP_FX, .2f }, { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, FX_VELVET }, { FX_REVERB, .5f }, END } },
  // INTO SINES. A recording gives way to SHOAL while the key is down, and comes back when it goes: envelope 3 closes one VCA and opens the other, and sends the recording into grains on its way out.
  // MELTS(chord, from TUNE, how bright, seconds as a slider)
#define MELTS(chord, tune, bright, time) { OSC_B_RADIO, kShoal }, { OSC_B_HARMONICS, (chord + .5f) / kNumShoalChords }, { OSC_B_TIMBRE, bright - .25f }, { OSC_B_TIMBRE_MOD, .25f }, { OSC_B_TIMBRE_SRC, SRC_ENV3 }, { OSC_B_MORPH, 1 }, { OSC_B_DECAY, .55f }, { OSC_B_COLOUR, .35f }, { OSC_B_TUNE, tune }, \
  { MUL_B, 0 }, { MUL_B_MOD, .65f }, { MUL_B_SRC, SRC_ENV3 }, { MUL_A_SRC, SRC_ENV3 }, { ENV3_TIME1, time }, { ENV3_TIME3, 1 }, { ENV3_TIME4, .8f }, { FILTER_FREQ, 1 }, { FILTER_ENV, 0 }
#define GRAINED { FX_TYPE, FX_GRAINS }, { FX_DENSITY, .85f }, { FX_TIME, .3f }, { FX_TIME_RND, .7f }, { FX_SIZE, .9f }, { FX_PITCH, 0 }, { FX_PITCH_RND, 0 }, { FX_SHAPE, .8f }, { FX_FEEDBACK, .35f }, { FX_DRYWET, .4f }, { FX_REVERB, 0 }, { FX2_TYPE, FX_ODDCOAST }, { FX2_PROGRAM, FX_DAWN }, { FX2_REVERB, .65f }, { FX2_DRYWET, .45f }
  // Play D
  { "Humming into sines", { STATION_NO(D_HUMMING), { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { OSC_A_PLAYS, PLAYS_LOOP }, { VOICE_MODE, 2 }, { MUL_A, 1 }, { MUL_A_MOD, -.85f }, MELTS(3, -24, .62f, .96f), SWELLS(.2f, .82f), { AMP_SPREAD, 0 }, { AMP_FX, .3f }, CABLE(1, SRC_ENV3, 55, .35f), CABLE(2, SRC_WHEEL, 15, .6f),
    GRAINED, END } },
  // Play A
  { "Lullaby into sines", { STATION_NO(D_LULLABY), { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { OSC_A_PLAYS, PLAYS_LOOP }, { VOICE_MODE, 2 }, { MUL_A, 1 }, { MUL_A_MOD, -.85f }, MELTS(3, -24, .6f, .96f), SWELLS(.2f, .82f), { AMP_SPREAD, 0 }, { AMP_FX, .3f }, CABLE(1, SRC_ENV3, 55, .35f), CABLE(2, SRC_WHEEL, 15, .6f),
    GRAINED, END } },
  // Play D. F sharp
  { "Courtney into sines", { STATION_NO(D_COURTNEY), { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { OSC_A_PLAYS, PLAYS_LOOP }, { VOICE_MODE, 2 }, { MUL_A, 1 }, { MUL_A_MOD, -.85f }, MELTS(4, -24, .62f, .96f), SWELLS(.2f, .82f), { AMP_SPREAD, 0 }, { AMP_FX, .3f }, CABLE(1, SRC_ENV3, 55, .35f), CABLE(2, SRC_WHEEL, 15, .6f),
    GRAINED, END } },
  // Play A
  { "Cellos into sines", { STATION_NO(D_DARK_CELLOS), { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { OSC_A_PLAYS, PLAYS_LOOP }, { VOICE_MODE, 2 }, { MUL_A, 1 }, { MUL_A_MOD, -.85f }, MELTS(2, -12, .55f, .96f), SWELLS(.2f, .82f), { AMP_SPREAD, 0 }, { AMP_FX, .3f }, CABLE(1, SRC_ENV3, 55, .35f), CABLE(2, SRC_WHEEL, 15, .6f),
    GRAINED, END } },
  { "Felt piano into sines", { KEYS(PIANO_GRAND, .15f, .35f, .5f, .8f), MELTS(1, 0, .6f, .84f), { MUL_A, .95f }, { AMP_SPREAD, .4f }, { AMP_FX, .4f }, CABLE(1, SRC_WHEEL, 16, .4f), GRAINED, END } },
  // The bow stands in BODY, and sines go past it to the same strings.
  { "Bass bow into sines", { { BODY_TYPE, BODY_BOWED }, { BODY_TUNE, -12 }, { BODY_STRIKE, .6f }, { BODY_HARD, .55f }, { BODY_PLACE, .3f }, { BODY_UNEVEN, .55f }, { BODY_RING, .6f }, { BODY_MIX, .95f }, CABLE(1, SRC_ENV3, 130, -.6f), CABLE(2, SRC_ENV3, 133, -.45f), { MUL_A, 0 }, MELTS(2, 0, .6f, .88f), SWELLS(.62f, .82f), { AMP_VEL, .4f }, { AMP_SPREAD, .5f }, { AMP_FX, .4f }, GRAINED, END } },
  // FROM HERE: made out of what was liked best. Something recorded meets something calculated, and a held key goes somewhere.
  // GOES_TO(station, seconds as a slider): MORPH walks from a station that rustles to the one beside it that sings, see core/dial.h
#define GOES_TO(n, time) STATION_NO(n), { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { OSC_A_PLAYS, PLAYS_LOOP }, { VOICE_MODE, 2 }, { MUL_A, 1 }, { ENV3_TIME1, time }, { ENV3_TIME3, 1 }, { ENV3_TIME4, .85f }, CABLE(1, SRC_ENV3, 4, .5f), { AMP_SPREAD, 0 }
#define LOOPED(n) STATION_NO(n), { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { OSC_A_PLAYS, PLAYS_LOOP }, { VOICE_MODE, 2 }, { MUL_A, 1 }, { AMP_SPREAD, 0 }
#define RAZOR(L, chord, tune, bright, water) { OSC_##L##_RADIO, kShoal }, { OSC_##L##_HARMONICS, (chord + .5f) / kNumShoalChords }, { OSC_##L##_TIMBRE, bright }, { OSC_##L##_MORPH, 1 }, { OSC_##L##_DECAY, water }, { OSC_##L##_COLOUR, .35f }, { OSC_##L##_TUNE, tune }
#define IN(program, size, send) { FX_TYPE, FX_ODDCOAST }, { FX_PROGRAM, program }, { FX_REVERB, size }, { AMP_FX, send }
#define THEN(program, size, mix) { FX2_TYPE, FX_ODDCOAST }, { FX2_PROGRAM, program }, { FX2_REVERB, size }, { FX2_DRYWET, mix }
#define SPECTRAL(am, cutoff) { VFX_TYPE, VFX_SPECTRAL }, { VFX_AMOUNT, am }, { VFX_MOVE, cutoff }
#define VIBE(mix, rate) { VFX_TYPE, VFX_VIBE }, { VFX_AMOUNT, mix }, { VFX_MOVE, rate }
#define NOTCH(freq) { FILTER_MODE, .5f }, { FILTER_RESO, .15f }, { FILTER_DRY, .45f }, { FILTER_FREQ, freq }, { FILTER_ENV, 0 }
#define BOWED(tune, force, hair, place, uneven) { BODY_TYPE, BODY_BOWED }, { BODY_TUNE, tune }, { BODY_STRIKE, force }, { BODY_HARD, hair }, { BODY_PLACE, place }, { BODY_UNEVEN, uneven }
#define OLD(group, kind) { FX_TYPE, FX_WORN }, { FX_PROGRAM, group }, { FX_QUALITY, kind }, { FX_DRYWET, 1 }, { AMP_FX, 1 }
#define DELAYED(kind, time, back, wet, drive, room) { FX_TYPE, FX_WORN }, { FX_PROGRAM, worn::ECHOES }, { FX_QUALITY, kind }, { FX_TIME, time }, { FX_FEEDBACK, back }, { FX_DRYWET, wet }, { FX_DENSITY, drive }, { FX_REVERB, room }
#define OPEN { FILTER_FREQ, 1 }, { FILTER_ENV, 0 }
  // Play A
  // Play A. Spoken words on a tape that will not keep its speed, until a mother sings
  { "The Raven into lullaby", { GOES_TO(D_THE_RAVEN, .94f), { FILTER_FREQ, .68f }, { FILTER_ENV, 0 }, CABLE(2, SRC_ENV3, 19, .25f), SWELLS(.2f, .8f), OLD(worn::REELS, 1), { FX_SIZE, .7f }, { FX_TIME, .18f }, { FX_REVERB, .6f }, { FX_FEEDBACK, .25f }, THEN(FX_VELVET, .5f, .17f), END } },
  // Play A
  // Voices, and a hundred small gates of sines beside them. Play G. F sharp
  { "Kait, spectral AM", { LOOPED(D_KAIT), SPECTRAL(.85f, .35f), CABLE(1, SRC_ENV3, 181, .55f), { ENV3_TIME1, .86f }, { ENV3_TIME3, 1 }, { OSC_B_MODEL, 11 }, { OSC_B_HARMONICS, .3f }, { OSC_B_TIMBRE, .35f }, { OSC_B_MORPH, .85f }, { OSC_B_TUNE, -12 }, { MUL_B, .7f }, { FILTER_FREQ, .78f }, { FILTER_ENV, 0 }, SWELLS(.35f, .85f), IN(FX_VELVET, .5f, .28f), CABLE(2, SRC_WHEEL, 16, .5f), END } },
  // Play D: one key is a bass and somebody who hums beside it, close
  { "Humming over a bass bow", { LOOPED(D_HUMMING), { MUL_A, .7f }, BOWED(-24, .62f, .42f, .3f, .6f), { BODY_RING, .6f }, { BODY_MIX, .5f }, { FILTER_FREQ, .72f }, { FILTER_ENV, 0 }, { FILTER_DRIVE, .45f }, SWELLS(.5f, .74f), { AMP_VEL, .4f }, { FX_TYPE, FX_SPRINGS }, { AMP_FX, .12f }, CABLE(1, SRC_WHEEL, 130, .5f), { LFO1_TYPE, MOTION_ROAM }, { LFO1_RATE, .35f }, CABLE(2, SRC_LFO1, 135, .2f), END } },
  // DRIFTING RADIO
  { "Wind harp, leaking rain", { ON_AIR(D_WIND_HARP, .6f, .14f), { LFO1_RATE, .3f }, { VOICE_MODE, 2 }, { MUL_A, 1 }, { OSC_B_MODEL, 2 }, { OSC_B_HARMONICS, .5f }, { OSC_B_TIMBRE, .25f }, { OSC_B_MORPH, .5f }, { OSC_B_TUNE, -24 }, { MUL_B, .4f }, { MOD1_TYPE, MOTION_ROAM }, { MOD1_RATE, .45f }, CABLE(2, SRC_MOD1, 10, .25f), NOTCH(.5f), { LFO2_TYPE, MOTION_ROAM }, { LFO2_RATE, .38f }, { FILTER_MOD_SRC, SRC_LFO2 }, { FILTER_MOD, .4f }, SWELLS(.5f, .85f), { AMP_SPREAD, 0 }, IN(FX_VELVET, .5f, .25f), CABLE(1, SRC_WHEEL, 4, .2f), END } },
  { "Shortwave in the ring modulator", { ON_AIR(D_SHORTWAVE, .44f, .12f), { LFO1_RATE, .36f }, { MUL_A, .15f }, SINE(B), { MUL_B, .1f }, { MUL_AB, 1 }, { FILTER_FREQ, .62f }, { FILTER_RESO, .3f }, { FILTER_KEY, .5f }, { FILTER_ENV, 0 }, { FILTER_DRIVE, .6f }, SWELLS(.4f, .82f), { AMP_SPREAD, .9f }, { MOD1_TYPE, MOTION_ROAM }, { MOD1_RATE, .4f }, { OSC_B_FM_SRC, SRC_MOD1 }, { OSC_B_FM, .01f }, IN(FX_VOID, .32f, .25f), { FX_FEEDBACK, .1f }, CABLE(1, SRC_WHEEL, 15, .6f), END } },
  { "Slide guitar, LDR PHASER", { LOOPED(D_SLIDE_GUITAR), { OSC_A_TUNE, -12 }, BOWED(-24, .4f, .4f, .4f, .5f), { BODY_MIX, .25f }, VIBE(.75f, .42f), { FILTER_FREQ, .85f }, { FILTER_ENV, 0 }, { FILTER_DRIVE, .6f }, SWELLS(.3f, .82f), DELAYED(worn::ECHO_SHIFT, .5714f, .6f, .4f, .5f, .5f), { FX_SHAPE, .4f }, { AMP_FX, .5f }, THEN(FX_VELVET, .5f, .17f), CABLE(1, SRC_WHEEL, 181, .4f), END } },
  // BASS AND WOOD
  { "Two basses, two tape machines", { BOWED(-12, .62f, .55f, .35f, .6f), { MUL_A, 0 }, { MUL_B, 0 }, { VOICE_MODE, 1 }, { VOICE_COUNT, 6 }, { VOICE_DETUNE, .16f }, { AMP_SPREAD, .9f }, { AMP_VEL, .5f }, OPEN, { ENV1_TIME1, .7f }, { ENV1_TIME3, .9f }, { ENV1_TIME4, .76f }, OLD(worn::REELS, 1), { FX_DRYWET, .7f }, { FX_TIME, .16f }, { FX_SIZE, .8f }, { FX_FEEDBACK, .15f }, { FX_REVERB, .4f }, THEN(FX_VOID, .32f, .17f), CABLE(1, SRC_WHEEL, 135, -.3f), END } },
  // The bow is pressed until the string groans, and the gate behind it cannot take it either
  { "Bass bow, DIODE breaking up", { BOWED(-12, .85f, .8f, .2f, .7f), { MUL_A, 0 }, { MUL_B, 0 }, { AMP_TYPE, 1 }, { AMP_VACTROL, CELLS_BOTH }, { AMP_RESPONSE, .5f }, { AMP_VEL, .5f }, { FILTER_FREQ, .6f }, { FILTER_RESO, .8f }, { FILTER_DRIVE, .85f }, { FILTER_ENV, 0 }, SWELLS(.5f, .7f), { MOD1_TYPE, MOTION_ROAM }, { MOD1_RATE, .5f }, CABLE(1, SRC_MOD1, 133, .2f), CABLE(2, SRC_MOD1, 19, .12f), CABLE(3, SRC_WHEEL, 20, .1f), { AMP_SPREAD, .4f }, { FX_TYPE, FX_SPRINGS }, { AMP_FX, .3f }, END } },
  { "Contrabass in a log", { STATION_NO(D_CONTRABASS), { OSC_A_PLAYS, PLAYS_LOOP }, { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { VOICE_MODE, 2 }, { MUL_A, 1 }, { BODY_TYPE, BODY_WOOD }, { BODY_TUNE, -12 }, { BODY_STRIKE, .5f }, { BODY_HARD, .3f }, { BODY_RING, .7f }, { BODY_MIX, .55f }, { FILTER_FREQ, .8f }, { FILTER_ENV, 0 }, { FILTER_DRIVE, .5f }, SWELLS(.15f, .76f), { AMP_SPREAD, 0 }, IN(FX_VOID, .3f, .19f), CABLE(1, SRC_WHEEL, 130, .45f), END } },
  // A notch that walks through eight players
  { "Bowed section, band-pass + dry", { BOWED(0, .62f, .7f, .25f, .6f), { MUL_A, 0 }, { MUL_B, 0 }, { VOICE_MODE, 1 }, { VOICE_COUNT, 8 }, { VOICE_DETUNE, .2f }, { AMP_SPREAD, .9f }, NOTCH(.5f), { LFO1_TYPE, MOTION_ROAM }, { LFO1_RATE, .42f }, { FILTER_MOD_SRC, SRC_LFO1 }, { FILTER_MOD, .55f }, { AMP_VEL, .5f }, { ENV1_TIME1, .68f }, { ENV1_TIME3, .9f }, { ENV1_TIME4, .76f }, IN(FX_VOID, .3f, .22f), CABLE(1, SRC_WHEEL, 20, .5f), END } },
  // TAPE AND PIANO
  // Behind every note of a dark piano the same note comes up as a chord, two octaves down
  { "Dark piano, low ADDITIVE", { KEYS(PIANO_GRAND, .3f, .3f, .4f, .84f), { MUL_A, .95f }, RAZOR(B, 3, -24, .32f, .7f), { MUL_B, 0 }, { MUL_B_MOD, .5f }, { MUL_B_SRC, SRC_ENV3 }, { ENV3_TIME1, .8f }, { ENV3_TIME2, .9f }, { ENV3_TIME3, .5f }, { ENV3_TIME4, .85f }, { AMP_SPREAD, .3f }, IN(FX_UNDERTOW, .43f, .25f), CABLE(1, SRC_WHEEL, 11, -.8f), END } },
  { "Felt piano, spectral AM", { KEYS(PIANO_UPRIGHT, .2f, .55f, .5f, .8f), SPECTRAL(1, .7f), { AMP_SPREAD, .4f }, IN(FX_VELVET, .43f, .22f), CABLE(1, SRC_WHEEL, 181, -.5f), END } },
  // Each time round the tape is a little more worn
  { "Piano on a tape loop", { KEYS(PIANO_TAPE, .5f, .45f, .5f, .7f), { AMP_SPREAD, .3f }, { FX_TYPE, FX_WORN }, { FX_PROGRAM, worn::REELS }, { FX_QUALITY, 3 }, { FX_DENSITY, .45f }, { FX_TIME, .4f }, { FX_SIZE, .75f }, { FX_SHAPE, .58f }, { FX_FEEDBACK, .2f }, { FX_REVERB, .4f }, { FX_DRYWET, .6f }, { AMP_FX, .8f }, THEN(FX_VELVET, .47f, .15f), END } },
  { "Music box, wow and flutter", { { BODY_TYPE, BODY_TINE }, { BODY_TUNE, 0 }, { BODY_STRIKE, .8f }, { BODY_HARD, .2f }, { BODY_RING, .7f }, { BODY_UNEVEN, 1 }, { MUL_A, 0 }, { OSC_B_TUNE, 0 }, { MUL_B, 0 }, { FILTER_FREQ, .66f }, { FILTER_ENV, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .84f }, { AMP_VEL, .7f }, { AMP_SPREAD, .6f }, OLD(worn::REELS, 1), { FX_TIME, .15f }, { FX_SIZE, .7f }, { FX_FEEDBACK, .25f }, { FX_REVERB, .6f }, THEN(FX_UNDERTOW, .43f, .17f), END } },
  { "Felt piano into MULTITAP", { KEYS(PIANO_GRAND, .15f, .5f, .5f, .7f), { AMP_SPREAD, .3f }, DELAYED(worn::ECHO_CROWD, .6f, .6f, .55f, .55f, .4f), { FX_SHAPE, .85f }, { FX_SIZE, .9f }, { AMP_FX, .8f }, { LFO1_RATE, .15f }, CABLE(1, SRC_LFO1, 87, .25f), CABLE(2, SRC_WHEEL, 90, .3f), END } },
  { "Piano, shoegaze tape", { KEYS(PIANO_UPRIGHT, .6f, .7f, .4f, .8f), OLD(worn::BENTS, 0), { FX_DRYWET, .75f }, { FX_DENSITY, .3f }, { FX_TIME, .3f }, { FX_REVERB, .7f }, { AMP_SPREAD, .5f }, THEN(FX_VOID, .36f, .17f), END } },
  // RUBBER AND PAPER
#define STRUCK_GATE(response, material) { AMP_TYPE, 1 }, { AMP_VACTROL, CELLS_BOTH }, { AMP_HIT, 1 }, { AMP_ENV, 0 }, { AMP_VEL, .7f }, { AMP_RESPONSE, response }, { AMP_MATERIAL, material }, { FILTER_ENV, 0 }
  // A rubber ball falls on six strings, and they are tuned to what is played
  { "Rubber into WAVEGUIDE", { STRUCK_GATE(.5f, .4f), SINE(A), { OSC_A_TIMBRE, .05f }, { OSC_A_TUNE, -12 }, SINE(B), { OSC_B_TUNE, 7 }, { OSC_A_FM_SRC, SRC_OSC_B }, { MUL_A, .55f }, CABLE(1, SRC_FOLLOWER, 1, .5f), CABLE(2, SRC_FOLLOWER, 6, .4f), { FILTER_FREQ, .72f }, { FILTER_RESO, .55f }, { FILTER_DRIVE, .55f }, { AMP_SPREAD, .3f }, DELAYED(worn::ECHO_TUNED, .08f, .7f, .5f, .6f, .3f), { FX_SHAPE, .5f }, { AMP_FX, .8f }, THEN(FX_VELVET, .36f, .12f), CABLE(3, SRC_WHEEL, 87, .5f), END } },
  // CRACKLE opens a VCA for a moment at a time, and steel teeth answer
  { "Crackle on steel teeth", { { OSC_A_MODEL, 9 }, { OSC_A_TUNE, 24 }, { OSC_A_HARMONICS, .5f }, { OSC_A_TIMBRE, .6f }, { OSC_A_MORPH, .1f }, { MUL_A, 0 }, { MUL_A_MOD, 1 }, { MUL_A_SRC, SRC_CRUMPLE }, { BODY_TYPE, BODY_TINE }, { BODY_STRIKE, .3f }, { BODY_RING, .6f }, { BODY_UNEVEN, .6f }, { BODY_MIX, .9f }, CABLE(1, SRC_CRUMPLE, 135, .5f), { BODY_TUNE, -12 }, { FILTER_FREQ, .7f }, { FILTER_ENV, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .82f }, { AMP_VEL, .5f }, { AMP_SPREAD, .9f }, IN(FX_VELVET, .43f, .19f), CABLE(2, SRC_WHEEL, 130, -.4f), END } },
  { "Clicks tune the wire", { { OSC_A_RADIO, 2 }, { OSC_A_HARMONICS, STATION(D_TINY_CLICKS) }, { OSC_A_PLAYS, PLAYS_ON }, { OSC_A_TIMBRE, .2f }, { OSC_A_MORPH, .5f }, { MUL_A, 1 }, { BODY_TYPE, BODY_WIRE }, { BODY_STRIKE, .3f }, { BODY_HARD, .5f }, { BODY_PLACE, .12f }, { BODY_RING, .85f }, { BODY_UNEVEN, .7f }, { BODY_MIX, .95f }, { BODY_TUNE, -12 }, { FILTER_FREQ, .76f }, { FILTER_ENV, 0 }, { FILTER_DRIVE, .6f }, { ENV1_TIME1, .05f }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .84f }, { AMP_SPREAD, .9f }, IN(FX_VELVET, .43f, .19f), CABLE(1, SRC_WHEEL, 130, -.6f), END } },
  // Wet paper: a hit, and then the crease goes on by itself
  { "Paper bass", { STRUCK_GATE(.6f, .45f), SINE(A), { OSC_A_TIMBRE, .1f }, { OSC_A_TUNE, -24 }, { MUL_A, .8f }, { OSC_B_MODEL, 9 }, { OSC_B_TUNE, 36 }, { OSC_B_HARMONICS, .9f }, { OSC_B_TIMBRE, 1 }, { OSC_B_MORPH, .2f }, { MUL_B, 0 }, { MUL_B_MOD, .6f }, { MUL_B_SRC, SRC_CRUMPLE }, CABLE(1, SRC_FOLLOWER, 1, .35f), CABLE(2, SRC_CRUMPLE, 6, .3f), { OSC_A_FM_SRC, SRC_OSC_B }, { FILTER_FREQ, .75f }, { FILTER_RESO, .6f }, { FILTER_DRIVE, .65f }, { VOICE_MODE, 2 }, { AMP_SPREAD, 0 }, { FX_TYPE, FX_SPRINGS }, { AMP_FX, .12f }, CABLE(3, SRC_WHEEL, 16, .5f), END } },
  // GATES, FILTERS
  // DUB AND DELAYS
  { "Dub chord in the rain", { { OSC_A_MODEL, 6 }, { OSC_A_HARMONICS, .42f }, { OSC_A_TIMBRE, .3f }, { OSC_A_MORPH, .7f }, { OSC_A_TUNE, -12 }, { MUL_A, 1 }, { MUL_POST, 1 }, { OSC_B_RADIO, 1 }, { OSC_B_HARMONICS, STATION(D_RAIN) }, { OSC_B_TIMBRE, 0 }, { OSC_B_MORPH, .5f }, { MUL_B, 1 }, { FILTER_MODE, 0 }, { FILTER_FREQ, .45f }, { FILTER_RESO, .35f }, { FILTER_ENV, .3f }, { FILTER_DRIVE, .6f }, { ENV2_TIME1, .05f }, { ENV2_TIME2, .62f }, { ENV2_TIME3, 0 }, { ENV2_TIME4, .5f }, { LFO1_TYPE, MOTION_ROAM }, { LFO1_RATE, .36f }, CABLE(1, SRC_LFO1, 19, .15f), CABLE(2, SRC_WHEEL, 19, .25f), { ENV1_TIME1, .05f }, { ENV1_TIME2, .6f }, { ENV1_TIME3, 0 }, { ENV1_TIME4, .58f }, { AMP_SPREAD, .4f }, { AMP_FX, .8f }, DELAYED(worn::ECHO_SHIFT, .5714f, .66f, .55f, .5f, .4f), { FX_SHAPE, .35f }, { FX_SIZE, .5f }, THEN(FX_SILT, .5f, .2f), END } },
  { "String to echo", { { BODY_TYPE, BODY_WIRE }, { BODY_STRIKE, .9f }, { BODY_HARD, .35f }, { BODY_PLACE, .15f }, { BODY_RING, .6f }, { BODY_UNEVEN, .6f }, { MUL_A, 0 }, { BODY_TUNE, -12 }, { FILTER_FREQ, .74f }, { FILTER_ENV, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .8f }, { AMP_VEL, .7f }, { AMP_SPREAD, .4f }, DELAYED(worn::ECHO_TUNED, .1f, .78f, .6f, .75f, .3f), { FX_SHAPE, .6f }, { AMP_FX, .9f }, { LFO1_RATE, .12f }, { LFO1_SHAPE, .65f }, CABLE(1, SRC_LFO1, 87, .35f), CABLE(2, SRC_WHEEL, 87, .6f), THEN(FX_VELVET, .43f, .12f), END } },
  // ATMOSPHERES
  { "Bowl, bowed and struck", { LOOPED(D_BOWL), { MUL_A, 1 }, SINE(B), { OSC_B_TUNE, -12 }, { MUL_B, .3f }, { MUL_AB, .8f }, { LFO1_RATE, .2f }, { LFO1_SHAPE, .65f }, { AMP_PAN_SRC, SRC_LFO1 }, { AMP_PAN_MOD, .4f }, NOTCH(.55f), { FILTER_MOD_SRC, SRC_LFO1 }, { FILTER_MOD, .4f }, SWELLS(0, .88f), DELAYED(worn::ECHO_CROWD, .45f, .5f, .5f, .5f, .5f), { FX_SHAPE, .8f }, { AMP_FX, .6f }, THEN(FX_UNDERTOW, .5f, .2f), CABLE(1, SRC_WHEEL, 17, .5f), END } },
  // THE STATION AS A CABLE. What is on the air is hardly heard by itself: it moves an oscillator, a filter or a gate as fast as it sounds
  { "Choir as FM source", { STATION_NO(D_CHOIR), { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { MUL_A, .05f }, SINE(B), { OSC_B_TUNE, -12 }, { OSC_B_FM_SRC, SRC_OSC_A }, { OSC_B_FM, .2f }, { MUL_B, .85f }, CABLE(1, SRC_ENV2, 13, .3f), CABLE(2, SRC_WHEEL, 13, .4f), { ENV2_TIME1, 0 }, { ENV2_TIME2, .7f }, { ENV2_TIME3, .1f }, { FILTER_FREQ, .85f }, { FILTER_ENV, 0 }, { ENV1_TIME1, .05f }, { ENV1_TIME2, .8f }, { ENV1_TIME3, .6f }, { ENV1_TIME4, .72f }, { AMP_SPREAD, .7f }, DELAYED(worn::ECHO_SHIFT, .5714f, .5f, .3f, .4f, .4f), { AMP_FX, .4f }, END } },
  // Two clocks that do not agree open and close the gate, and the singer comes out in pieces. Play D. F sharp
  // ONLY OSCILLATORS
  { "Swarm, LDR PHASER", { { OSC_A_MODEL, 8 }, { OSC_A_HARMONICS, .25f }, { OSC_A_TIMBRE, .3f }, { OSC_A_MORPH, .9f }, { OSC_A_TUNE, -12 }, { MUL_A, .8f }, CABLE(1, SRC_ENV3, 2, .35f), { ENV3_TIME1, .85f }, { ENV3_TIME3, .2f }, { ENV3_TIME2, .9f }, VIBE(.7f, .38f), { FILTER_FREQ, .6f }, { FILTER_RESO, .2f }, { FILTER_ENV, .2f }, { ENV2_TIME1, .7f }, { ENV2_TIME3, .5f }, SWELLS(.5f, .8f), { AMP_SPREAD, .9f }, IN(FX_VOID, .32f, .22f), CABLE(2, SRC_WHEEL, 2, .4f), END } },
  { "Pings in a WAVEGUIDE", { STRUCK_GATE(.35f, .6f), { OSC_A_MODEL, 2 }, { OSC_A_HARMONICS, .5f }, { OSC_A_TIMBRE, .35f }, { OSC_A_MORPH, .4f }, { MUL_A, .8f }, { OSC_A_TIMBRE_SRC, SRC_VELOCITY }, { OSC_A_TIMBRE_MOD, .35f }, { FILTER_FREQ, .62f }, { FILTER_RESO, .4f }, { FILTER_DRIVE, .4f }, { AMP_PAN_SRC, SRC_RANDOM }, { AMP_PAN_MOD, .6f }, DELAYED(worn::ECHO_TUNED, .35f, .6f, .4f, .4f, .3f), { AMP_FX, .6f }, THEN(FX_VELVET, .36f, .12f), CABLE(2, SRC_WHEEL, 87, .5f), END } },
  // A point runs in circles over a hilly landscape, and its path slowly moves into another valley
  { "Wave terrain into GRANULAR", { { OSC_A_MODEL, 21 }, { OSC_A_HARMONICS, .4f }, { OSC_A_TIMBRE, .35f }, { OSC_A_MORPH, .5f }, { OSC_A_TIMBRE_SRC, SRC_MOD1 }, { OSC_A_TIMBRE_MOD, .3f }, { OSC_A_MORPH_SRC, SRC_MOD2 }, { OSC_A_MORPH_MOD, .4f }, { MOD1_TYPE, MOTION_ROAM }, { MOD1_RATE, .42f }, { MOD2_TYPE, MOTION_ROAM }, { MOD2_RATE, .36f }, { MUL_A, .8f }, { FILTER_FREQ, .62f }, { FILTER_RESO, .15f }, { FILTER_ENV, 0 }, { ENV1_TIME1, .25f }, { ENV1_TIME2, .8f }, { ENV1_TIME3, .7f }, { ENV1_TIME4, .78f }, { AMP_SPREAD, .7f }, { AMP_FX, .6f }, { FX_TYPE, FX_GRAINS }, { FX_DENSITY, .8f }, { FX_TIME, .35f }, { FX_TIME_RND, .8f }, { FX_SIZE, .72f }, { FX_PITCH, -12 }, { FX_PITCH_RND, 0 }, { FX_SHAPE, .7f }, { FX_FEEDBACK, .35f }, { FX_DRYWET, .45f }, { FX_REVERB, .15f }, CABLE(1, SRC_WHEEL, 2, .4f), END } },
  { "Particles on wire", { { OSC_A_MODEL, 10 }, { OSC_A_HARMONICS, .25f }, { OSC_A_TIMBRE, .4f }, { OSC_A_MORPH, .7f }, { MUL_A, .3f }, { BODY_TYPE, BODY_WIRE }, { BODY_STRIKE, .75f }, { BODY_HARD, .35f }, { BODY_PLACE, .18f }, { BODY_RING, .8f }, { BODY_UNEVEN, .3f }, { BODY_MIX, .85f }, { FILTER_FREQ, .72f }, { FILTER_ENV, 0 }, SWELLS(.02f, .82f), { AMP_VEL, .6f }, { AMP_SPREAD, .8f }, OLD(worn::REELS, 1), { FX_DRYWET, .6f }, { FX_TIME, .14f }, { FX_REVERB, .5f }, THEN(FX_VELVET, .43f, .12f), CABLE(1, SRC_WHEEL, 3, .45f), END } },
  { "String machine, band-pass + dry", { { OSC_A_MODEL, 22 }, { OSC_A_TUNE, -12 }, { OSC_A_HARMONICS, .25f }, { OSC_A_TIMBRE, .18f }, { OSC_A_MORPH, .35f }, { MUL_A, .7f }, NOTCH(.4f), { LFO1_RATE, .3f }, { LFO1_SHAPE, .65f }, { FILTER_MOD_SRC, SRC_LFO1 }, { FILTER_MOD, .6f }, CABLE(1, SRC_KEY, 19, .1f), SWELLS(.45f, .76f), { AMP_SPREAD, .7f }, OLD(worn::REELS, 1), { FX_DRYWET, .65f }, { FX_TIME, .2f }, { FX_SIZE, .6f }, { FX_REVERB, .4f }, CABLE(2, SRC_WHEEL, 20, .6f), END } },
  // CLOSE, DARK AND NEARLY DRY, with one thing in each that you do not expect
  // RANDOM decides how much of each note goes into the strings: most stay in the room, and now and then one rings
  { "Felt piano, random send", { KEYS(PIANO_UPRIGHT, .15f, .5f, .6f, .5f), { MUL_A, .95f }, { AMP_SPREAD, .15f }, DELAYED(worn::ECHO_TUNED, .5f, .68f, 1, .6f, .2f), { AMP_FX, 0 }, CABLE(1, SRC_RANDOM, 55, .6f), CABLE(2, SRC_WHEEL, 55, .5f), END } },
  // The harder the key, the more the gate gives way
  { "FM bass, DIODE breaking up", { { OSC_A_MODEL, 2 }, { OSC_A_HARMONICS, .4f }, { OSC_A_TIMBRE, .3f }, { OSC_A_MORPH, .45f }, { OSC_A_TUNE, -12 }, { OSC_A_TIMBRE_SRC, SRC_ENV2 }, { OSC_A_TIMBRE_MOD, .3f }, { ENV2_TIME1, 0 }, { ENV2_TIME2, .55f }, { ENV2_TIME3, 0 }, STRUCK_GATE(.45f, .45f), { MUL_A, .6f }, CABLE(1, SRC_VELOCITY, 20, .3f), { FILTER_FREQ, .6f }, { FILTER_RESO, .5f }, { FILTER_DRIVE, .7f }, { VOICE_MODE, 2 }, { AMP_SPREAD, 0 }, { FX_TYPE, FX_SPRINGS }, { AMP_FX, .08f }, CABLE(2, SRC_WHEEL, 20, .25f), END } },
  // A pot, and a sine below it that sags
  { "Clay pot and sub", { { BODY_TYPE, BODY_CLAY }, { BODY_TUNE, -12 }, { BODY_STRIKE, .8f }, { BODY_HARD, .42f }, { BODY_RING, .6f }, { BODY_UNEVEN, .6f }, { BODY_MIX, .6f }, SINE(B), { OSC_B_TUNE, -24 }, { MUL_A, 0 }, { MUL_B, 0 }, { MUL_B_SRC, SRC_ENV2 }, { MUL_B_MOD, .8f }, { ENV2_TIME1, .1f }, { ENV2_TIME2, .66f }, { ENV2_TIME3, 0 }, CABLE(1, SRC_ENV2, 8, .03f), OPEN, { FILTER_DRIVE, .5f }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .7f }, { AMP_VEL, .8f }, { AMP_SPREAD, .3f }, OLD(worn::REELS, 1), { FX_DRYWET, .5f }, { FX_TIME, .1f }, { FX_REVERB, .1f }, { FX_FEEDBACK, .3f }, CABLE(2, SRC_WHEEL, 134, .6f), END } },
  // S&H picks how far the filter opens, eight values that almost come back
  { "Muted string, S&H on the filter", { { OSC_A_MODEL, 11 }, { OSC_A_HARMONICS, .3f }, { OSC_A_TIMBRE, .45f }, { OSC_A_MORPH, .45f }, { OSC_A_TUNE, -12 }, { MUL_A, 1 }, { FILTER_FREQ, .56f }, { FILTER_RESO, .45f }, { FILTER_ENV, 0 }, { FILTER_DRIVE, .6f }, { FILTER_KEY, .4f }, { LFO1_TYPE, MOTION_SH }, { LFO1_SYNC, 8 }, { LFO1_SHAPE, .9f }, { LFO1_SLOPE, .6f }, { LFO1_SMOOTH, .5f }, { FILTER_MOD_SRC, SRC_LFO1 }, { FILTER_MOD, .4f }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .5f }, { AMP_VEL, .7f }, { AMP_SPREAD, .4f }, DELAYED(worn::ECHO_SHIFT, .5f, .4f, .3f, .5f, .2f), { FX_SHAPE, .25f }, { AMP_FX, .3f }, CABLE(1, SRC_WHEEL, 19, .35f), END } },
  // A dry log, and under it the same hit an octave down and in pieces
  { "Log, GRANULAR an octave down", { { BODY_TYPE, BODY_WOOD }, { BODY_TUNE, -12 }, { BODY_STRIKE, .9f }, { BODY_HARD, .5f }, { BODY_RING, .55f }, { BODY_UNEVEN, .5f }, { MUL_A, 0 }, { FILTER_FREQ, .8f }, { FILTER_ENV, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, 1 }, { ENV1_TIME4, .66f }, { AMP_VEL, .8f }, { AMP_SPREAD, .4f }, { AMP_FX, .7f }, { FX_TYPE, FX_GRAINS }, { FX_DENSITY, .72f }, { FX_TIME, .22f }, { FX_TIME_RND, .6f }, { FX_SIZE, .55f }, { FX_PITCH, -12 }, { FX_PITCH_RND, 0 }, { FX_SHAPE, .35f }, { FX_FEEDBACK, .5f }, { FX_DRYWET, .45f }, { FX_REVERB, .1f }, CABLE(1, SRC_WHEEL, 91, .35f), END } },
  // A held key is a pulse that knocks on a pot, and the pot has a pitch of its own for every key
  { "Pulse in a clay pot", { { OSC_A_MODEL, 0 }, { OSC_A_TIMBRE, .3f }, { OSC_A_MORPH, .8f }, { OSC_A_TUNE, -24 }, { MUL_A, 0 }, { MUL_A_SRC, SRC_LFO1 }, { MUL_A_MOD, .9f }, { LFO1_SYNC, 8 }, { LFO1_SHAPE, .2f }, { LFO1_SLOPE, .03f }, { BODY_TYPE, BODY_CLAY }, { BODY_STRIKE, 0 }, { BODY_RING, .5f }, { BODY_MIX, .75f }, { LFO2_TYPE, MOTION_ROAM }, { LFO2_RATE, .4f }, CABLE(1, SRC_LFO2, 3, .4f), { FILTER_FREQ, .5f }, { FILTER_RESO, .3f }, { FILTER_ENV, 0 }, { FILTER_DRIVE, .5f }, CABLE(2, SRC_LFO2, 19, .15f), SWELLS(.1f, .5f), { AMP_SPREAD, .3f }, { FX_TYPE, FX_SPRINGS }, { AMP_FX, .1f }, CABLE(3, SRC_WHEEL, 19, .3f), END } },
  // An iron plate hit with something soft, and a gate that lets go of it slowly
  { "Low plate, DIODE", { { BODY_TYPE, BODY_METAL }, { BODY_TUNE, -12 }, { BODY_STRIKE, .85f }, { BODY_HARD, .12f }, { BODY_RING, .6f }, { BODY_PLACE, .3f }, { BODY_UNEVEN, .4f }, SINE(B), { OSC_B_TUNE, -12 }, { MUL_A, 0 }, { MUL_B, .25f }, { BODY_MIX, .7f }, { AMP_TYPE, 1 }, { AMP_VACTROL, CELLS_BOTH }, { AMP_HIT, 1 }, { AMP_ENV, .25f }, { AMP_RESPONSE, .85f }, { AMP_VEL, .7f }, { FILTER_FREQ, .55f }, { FILTER_RESO, .35f }, { FILTER_DRIVE, .5f }, { FILTER_ENV, 0 }, { ENV1_TIME1, 0 }, { ENV1_TIME3, .5f }, { ENV1_TIME4, .75f }, { AMP_SPREAD, .4f }, { FX_TYPE, FX_SPRINGS }, { AMP_FX, .1f }, CABLE(1, SRC_WHEEL, 19, .35f), END } },
  // STATIONS THAT CAME AFTER THE FIRST DIAL. Play E: the bowl rings on E, and the choir sings in A minor
  // Play A. Wind, and after a while there are strings in it
  // Play E
  { "Sea organ, LDR PHASER", { LOOPED(D_SEA_ORGAN), { OSC_A_TUNE, -12 }, { MUL_A, .9f }, VIBE(.75f, .33f), { OSC_B_MODEL, 2 }, { OSC_B_HARMONICS, .5f }, { OSC_B_TIMBRE, .25f }, { OSC_B_MORPH, .5f }, { OSC_B_TUNE, -24 }, { MUL_B, .45f }, { LFO1_RATE, .28f }, CABLE(2, SRC_LFO1, 10, .3f), { FILTER_FREQ, .85f }, { FILTER_ENV, 0 }, { FILTER_DRIVE, .4f }, SWELLS(.5f, .86f), IN(FX_VOID, .36f, .28f), { FX_FEEDBACK, .1f }, CABLE(1, SRC_WHEEL, 181, .45f), END } },
  // Play E or A. A horn across the water, and when it has gone, four cellos
  { "Four cellos, DIODE breaking up", { LOOPED(D_FOUR_CELLOS), { OSC_A_TUNE, -12 }, { AMP_TYPE, 1 }, { AMP_VACTROL, CELLS_BOTH }, { AMP_RESPONSE, .55f }, { FILTER_FREQ, .48f }, { FILTER_RESO, .5f }, { FILTER_DRIVE, .7f }, { FILTER_ENV, 0 }, SWELLS(.4f, .76f), { LFO1_TYPE, MOTION_ROAM }, { LFO1_RATE, .4f }, CABLE(1, SRC_LFO1, 19, .15f), CABLE(2, SRC_WHEEL, 20, .1f), { FX_TYPE, FX_SPRINGS }, { AMP_FX, .35f }, THEN(FX_VOID, .32f, .15f), END } },
  // Play A
  // OUTDOORS. Play A, C or E: the shore goes over into the cellos, and a sine an octave below comes with them
  { "Waves into cellos", { GOES_TO(D_WAVES, .9f), SINE(B), { OSC_B_TUNE, -24 }, { MUL_B, 0 }, { MUL_B_MOD, .3f }, { MUL_B_SRC, SRC_ENV3 }, { FILTER_FREQ, .74f }, { FILTER_ENV, 0 }, SWELLS(.4f, .86f), DELAYED(worn::ECHO_CROWD, .4f, .3f, .4f, .3f, .3f), { FX_SHAPE, .5f }, { AMP_FX, .35f }, CABLE(2, SRC_WHEEL, 4, .5f), END } },
  // The swell of the sea is the FM: the sine is clean between two waves
  { "Surf as FM source", { STATION_NO(D_SURF), { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { OSC_A_PLAYS, PLAYS_LOOP }, { MUL_A, .12f }, SINE(B), { OSC_B_TUNE, -12 }, { OSC_B_FM_SRC, SRC_OSC_A }, { OSC_B_FM, .22f }, { MUL_B, .8f }, { FILTER_FREQ, .62f }, { FILTER_RESO, .2f }, { FILTER_ENV, 0 }, SWELLS(.35f, .8f), { AMP_SPREAD, .6f }, { FX_TYPE, FX_SPRINGS }, { AMP_FX, .15f }, CABLE(1, SRC_WHEEL, 13, .4f), END } },
  // The garden is outside the window and stays there, whatever you play
  { "Felt piano, rain on leaves", { KEYS(PIANO_UPRIGHT, .1f, .45f, .55f, .6f), { OSC_B_RADIO, 1 }, { OSC_B_HARMONICS, STATION(D_LEAVES) }, { OSC_B_TIMBRE, 0 }, { OSC_B_MORPH, .5f }, { OSC_B_PLAYS, PLAYS_LOOP }, { MUL_B, .11f }, { AMP_SPREAD, .2f }, OLD(worn::REELS, 1), { FX_DRYWET, .5f }, { FX_TIME, .15f }, { FX_SIZE, .6f }, { FX_REVERB, .15f }, { AMP_FX, .6f }, CABLE(1, SRC_WHEEL, 9, .1f), END } },
  // A bow that is nearly too light, and the morning round it
  { "Low bow and birds", { LOOPED(D_BIRDS), { MUL_A, .35f }, BOWED(-24, .5f, .38f, .28f, .7f), { BODY_RING, .6f }, { BODY_MIX, .6f }, { FILTER_FREQ, .8f }, { FILTER_ENV, 0 }, { FILTER_DRIVE, .35f }, SWELLS(.45f, .8f), { AMP_VEL, .4f }, { LFO1_TYPE, MOTION_ROAM }, { LFO1_RATE, .4f }, CABLE(1, SRC_LFO1, 133, .25f), CABLE(2, SRC_LFO1, 135, .2f), { FX_TYPE, FX_SPRINGS }, { AMP_FX, .1f }, CABLE(3, SRC_WHEEL, 15, .4f), END } },
  // The keys are what the wind blows through
  { "Trees in the resonator", { STATION_NO(D_TREES), { OSC_A_TIMBRE, 0 }, { OSC_A_MORPH, .5f }, { OSC_A_PLAYS, PLAYS_LOOP }, { MUL_A, .7f }, { BODY_TYPE, BODY_WIRE }, { BODY_TUNE, -12 }, { BODY_STRIKE, 0 }, { BODY_RING, .85f }, { BODY_UNEVEN, .4f }, { BODY_MIX, .92f }, { FILTER_FREQ, .68f }, { FILTER_ENV, 0 }, SWELLS(.45f, .82f), { AMP_SPREAD, .8f }, DELAYED(worn::ECHO_SHIFT, .6f, .4f, .25f, .3f, .2f), { FX_SHAPE, .25f }, { AMP_FX, .3f }, CABLE(1, SRC_WHEEL, 130, -.4f), END } },
#undef GOES_TO
#undef LOOPED
#undef RAZOR
#undef IN
#undef THEN
#undef SPECTRAL
#undef VIBE
#undef NOTCH
#undef BOWED
#undef OLD
#undef DELAYED
#undef OPEN
#undef STRUCK_GATE
#undef MELTS
#undef STATION_NO
#undef ON_AIR
#undef CABLE
#undef SINE
#undef SWELLS
#undef GRAINED
#undef KEYS
};
const int kNumPresets = sizeof(kPresets) / sizeof(kPresets[0]);
// What the lists show: small collections, each a world whose sounds belong together and can be played together, and not kinds such as BASS or PAD.
// level: dB that bring it to the others, by SOUND LEVEL. Measured on a chord, the loudest 0.4 seconds, and only used when the sound is loaded from the
// list: what setups and songs have is as it was. By name. Ten sounds stand in none of them, because they were made for effects that have been replaced, or are nearly the same as another:
// Keys on an old LP, Gramophone, Station far away, Flat batteries, Ball on a box, Mice in the wall, Old breath, Low water, high water, and two with filters that have left the list: Stairs without end, Bass with a mouth.
static const struct { const char* name; struct { const char* name; float level; } sounds[20]; } kWorlds[] = {
  { "EMPTY", { { "Init", 0 } } },
  { "CLOSE", { { "Felt piano, rain on leaves", -2 }, { "Felt piano, random send", -9.5f }, { "Clay pot and sub", -2.5f }, { "Log, GRANULAR an octave down", 3.5f }, { "Bass bow, DIODE breaking up", -8.5f }, { "Muted string, S&H on the filter", 5.5f }, { "Humming over a bass bow", 2.5f }, { "Low plate, DIODE", -4 }, { "Music box, wow and flutter", -1.5f }, { "Contrabass in a log", 5 }, { "Pulse in a clay pot", -11.5f }, { "Bowl, bowed and struck", 10.5f } } },
  { "NORTH", { { "Waves into cellos", 5.5f }, { "Low bow and birds", 8 }, { "Surf as FM source", -7 }, { "Trees in the resonator", 4.5f }, { "Dub chord in the rain", 7.5f }, { "Slide guitar, LDR PHASER", 1.5f }, { "Sea organ, LDR PHASER", -3.5f }, { "String to echo", -9.5f }, { "Four cellos, DIODE breaking up", -2 }, { "Bowed section, band-pass + dry", 0.5f } } },
  { "NEXT ROOM", { { "Dark piano, low ADDITIVE", 0 }, { "Piano on a tape loop", -0.5f }, { "Felt piano into MULTITAP", -1.5f }, { "Piano, shoegaze tape", -3.5f }, { "Felt piano, spectral AM", -4 }, { "Felt grand", -1 }, { "Close upright", -3 }, { "Close felt", -2 }, { "Piano on old tape", 0 }, { "Worn out tape", 4 }, { "Caught in the groove", 2.5f }, { "Hung on a spring", -0.5f }, { "Felt at half speed", -2 }, { "Sad tape", -3 }, { "Piano in the dark", 4.5f }, { "Music box", -1.5f } } },
  { "LATE RADIO", { { "Wind harp, leaking rain", 9 }, { "Shortwave in the ring modulator", -12.5f }, { "Crackle that remembers", 4.5f }, { "Chord in the crackle", -3 }, { "Between stations", -5 }, { "Numbers after midnight", -2.5f }, { "Humming in the wind", -7.5f }, { "Singer next door", 3 }, { "Piano lets a voice in", -0.5f }, { "Rain in tune", -6 }, { "Pad on old vinyl", -2 }, { "Trip-hop keys", -7 }, { "Wrecked MP3", -12 }, { "Shoegaze chords", 3 } } },
  { "JOURNEYS", { { "The Raven into lullaby", 6 }, { "Kait, spectral AM", -0.5f }, { "Vinyl into choir", 8 }, { "One station per key", -2 }, { "Ice, tuned by the keys", -6.5f }, { "Cellos, random start", 6.5f }, { "Choir through wire", -5 }, { "Low bow and clicks", -0.5f }, { "Dub chord", 11 } } },
  { "RUBBER, PAPER", { { "Rubber into WAVEGUIDE", 0 }, { "Paper bass", -3 }, { "Clicks tune the wire", -5.5f }, { "Crackle on steel teeth", 3 }, { "Rubber ball", -4 }, { "Rubber band", -4.5f }, { "Wet rubber", -10.5f }, { "Crumpled paper", 6.5f }, { "Clicks", 15 }, { "Paper hits", 7.5f }, { "Rubber in paper", 1 }, { "Breaking bass", 0 } } },
  { "EMPTY HALL", { { "Two basses, two tape machines", -1 }, { "Contrabass section", -5 }, { "One old bass", 6.5f }, { "Bowed wood", -3.5f }, { "Dark strings, two tapes", -2.5f }, { "Strings that wander", -0.5f }, { "Backwards, then struck", 3.5f } } },
  { "VOLTAGE", { { "FM bass, DIODE breaking up", 9 }, { "Pings in a WAVEGUIDE", 10 }, { "Swarm, LDR PHASER", -7 }, { "Wave terrain into GRANULAR", -4.5f }, { "Particles on wire", 2.5f }, { "String machine, band-pass + dry", 10.5f }, { "Choir as FM source", -5 } } },
  { "WORKSHOP", { { "Wooden keys", -1 }, { "Log drum", 1.5f }, { "Wooden toms", -3.5f }, { "Clay drums", 0 }, { "Skins and wood", 6 }, { "Water pot", 2 }, { "Scrap iron", 4 }, { "Clockwork log", -9.5f }, { "Down the stairs", 1.5f }, { "Old door", -1 } } },
  { "WIRE AND GLASS", { { "Plucked strings", 3.5f }, { "Dusty strings", 9.5f }, { "Melting strings", 6 }, { "Fence wire", -3 }, { "Ring bells", 4.5f }, { "FM bell", -0.5f }, { "Ring mod clang", 5.5f }, { "Vactrol pings", -5 } } },
  { "INTO SINES", { { "Humming into sines", 3.5f }, { "Lullaby into sines", 12 }, { "Courtney into sines", 8.5f }, { "Cellos into sines", 12 }, { "Felt piano into sines", 0 }, { "Bass bow into sines", 4 } } },
  { "UNDER WATER", { { "Shoal", -4 }, { "Cold water", 0 }, { "Stone in the water", -1 }, { "Tidal swell", 2.5f }, { "Grain cloud", -2 }, { "Warm pad", -1 } } },
  { "NEVER STILL", { { "Two up, one down", -6.5f }, { "Eight that come back", -15 }, { "Never the same swing", -12 }, { "Looping stages", -6.5f }, { "Slow break-up", -10 } } },
  { "OLD MACHINES", { { "Bass with bite", -9.5f }, { "FM bass", 1.5f }, { "Cross FM growl", -0.5f }, { "Folded lead", -0.5f }, { "Unison wall", -1.5f }, { "AM reeds", 0.5f }, { "Six-op keys", -10.5f } } },
  { "PATCH BAY", { { "Wavefolder sweep", -6 }, { "Pinged filter", -1.5f }, { "Audio-rate filter FM", -7.5f }, { "Slow FM pad", -9 }, { "Rain in clay", 4 }, { "Ring-modulated speech", 0.5f }, { "Granular plucks", 3 }, { "Grains into reverb", 2.5f }, { "Random wavetable notes", 2.5f }, { "Wavetable random walk", -2 }, { "Bow, vibrato on the wheel", 2.5f } } },
};
const int kNumWorlds = sizeof(kWorlds) / sizeof(kWorlds[0]);
struct Shown {
  int count = 0, at[sizeof(kPresets) / sizeof(kPresets[0])]; float level[sizeof(kPresets) / sizeof(kPresets[0])]; int first[kNumWorlds + 1];
  Shown() {
    for (int w = 0; w < kNumWorlds; ++w) {
      first[w] = count;
      for (const auto* n = kWorlds[w].sounds; n->name; ++n) for (int i = 0; i < kNumPresets && count < kNumPresets; ++i) if (!strcmp(n->name, kPresets[i].name)) { level[count] = n->level; at[count++] = i; }
    }
    first[kNumWorlds] = count;
  }
};
static const Shown& TheShown() { static const Shown s; return s; }
int NumListed() { return TheShown().count; }
int Listed(int place) { const Shown& s = TheShown(); return s.at[place < 0 ? 0 : place >= s.count ? s.count - 1 : place]; }
void LoadListed(int place, int part, float* host) {
  LoadSound(Listed(place), part, host);
  if (place >= 0 && place < NumListed()) host[HostIndex(part, SOUND_LEVEL)] = TheShown().level[place] / 15;
}
// Made with an earlier dial, and not the same without it: the static on the way to the neighbour, or a station that is gone.
int StationsOfListed(int place, int part, float* host) {
  static const struct { const char* name; int station, set = SET_46; } old[] = { { "Crackle that remembers", V_VINYL }, { "Chord in the crackle", V_VINYL }, { "Vinyl into choir", V_VINYL }, { "Between stations", V_NUMBERS },
    { "Numbers after midnight", V_NUMBERS }, { "Ice, tuned by the keys", V_ICE },
    { "Felt piano, rain on leaves", E_LEAVES, SET_44 } };      // the wheel goes on from there to KAIT
  for (const auto& o : old) if (!strcmp(o.name, kPresets[Listed(place)].name)) { host[HostIndex(part, o.set == SET_44 ? OSC_B_HARMONICS : OSC_A_HARMONICS)] = (o.station + .5f) / StationsOf(o.set); return o.set; }
  return SET_ALL;
}
const char* WorldName(int world) { return kWorlds[world].name; }
int WorldFirst(int world) { return TheShown().first[world]; }
int WorldOf(int place) { int w = 0; while (w + 1 < kNumWorlds && place >= TheShown().first[w + 1]) ++w; return w; }
void LoadPreset(int index, float* params) {
  for (int i = 0; i < kNumOld; ++i) params[i] = kParams[i].def;
  if (index < 0 || index >= kNumPresets) return;
  for (const Setting* s = kPresets[index].set; s->param >= 0; ++s) if (s->param < kNumOld) params[s->param] = s->value;
}

void LoadSound(int index, int part, float* host) {
  float p[kNumSound];
  for (int i = 0; i < kNumSound; ++i) p[i] = index > 0 ? MissingOf(0, SoundParam(i)) : kParams[SoundParam(i)].def;      // with an empty matrix. The factory's sounds stay as they were made
  LoadPreset(index, p);
  for (int i = kNumOld; i < kNumSound; ++i) {
    if (SoundParam(i) == OSC_MODELS) p[i] = 1;                                                                                // but for the cleaner models
    if (index > 0 && index < kNumPresets) for (const Setting* s = kPresets[index].set; s->param >= 0; ++s) if (s->param == SoundParam(i)) p[i] = s->value;
  }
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

// Two slow pieces for bowed strings, with their notes written as a pattern: part, step, note from ROOT, length in steps, force, when.
struct PatternNote { signed char part, step, note; float length, velocity; unsigned char when; };
#define PLAYERS(part, n, tune, level, detune, place) { part, SOUND_OF_PART, kSection }, { part, VOICE_COUNT, n }, { part, BODY_TUNE, tune }, { part, PART_LEVEL, level }, { part, VOICE_DETUNE, detune }, { part, BODY_PLACE, place }, { part, ENV1_TIME1, .83f }
enum { kFelt = 31, kSection = 44, kOldBass = 45, kTapePiano = 48 };      // places in kPresets. New sounds come after all others
static const PartSetting kHall[] = { PLAYERS(0, 7, 0, 1, .2f, .4f), PLAYERS(1, 5, 12, .85f, .16f, .3f), PLAYERS(2, 4, 19, .68f, .14f, .25f), { 2, AMP_FX, .6f },
  { 0, FX_TYPE, FX_ODDCOAST }, { 0, FX_PROGRAM, FX_VOID }, { 0, FX_FEEDBACK, .08f }, { 0, FX_REVERB, .42f }, { 0, SEQ_TEMPO, 64 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kHallNotes[] = { { -1, 0, 10, 0, 0, 0 },
  { 0, 0, 0, 1.75f, .9f, 0 }, { 0, 2, 0, 1.75f, 1, 0 }, { 0, 4, 8, 1.7f, .9f, 0 }, { 0, 6, 5, 1.7f, .95f, 0 }, { 0, 8, 0, 1.9f, 1, 0 },
  { 1, 0, 0, 1.75f, .8f, 0 }, { 1, 2, 3, 1.75f, .8f, 0 }, { 1, 4, 3, 1.7f, .8f, 0 }, { 1, 6, 0, 1.7f, .8f, 0 }, { 1, 8, 0, 1.9f, .85f, 0 },
  { 2, 1, 0, .8f, .6f, 0 }, { 2, 2, 0, 1.75f, .7f, 0 }, { 2, 4, 1, 1.7f, .7f, 0 }, { 2, 6, -2, 1.7f, .7f, 0 }, { 2, 8, 0, 1.9f, .7f, 0 }, { -2, 0, 0, 0, 0, 0 } };
static const PartSetting kDark[] = { PLAYERS(0, 4, 0, 1, .18f, .4f), PLAYERS(1, 3, 12, .85f, .15f, .3f), PLAYERS(2, 2, 24, .68f, .12f, .25f),
  { 3, SOUND_OF_PART, kFelt }, { 3, VOICE_COUNT, 5 }, { 3, BODY_TUNE, 24 }, { 3, ENV1_TIME4, .72f }, { 3, AMP_FX, .4f }, { 3, PART_LEVEL, 1 },
  { 4, SOUND_OF_PART, kFelt }, { 4, VOICE_COUNT, 1 }, { 4, BODY_TYPE, BODY_METAL }, { 4, BODY_TUNE, 24 }, { 4, BODY_RING, 0 }, { 4, BODY_HARD, 1 }, { 4, FILTER_FREQ, 1 }, { 4, ENV1_TIME2, .12f }, { 4, ENV1_TIME3, 0 }, { 4, ENV1_TIME4, .12f },
  { 4, AMP_SPREAD, .9f }, { 4, AMP_FX, .15f }, { 4, BODY_STRIKE, 1 }, { 4, PART_LEVEL, 1 },
  { 0, FX_TYPE, FX_ODDCOAST }, { 0, FX_PROGRAM, FX_VOID }, { 0, FX_FEEDBACK, .1f }, { 0, FX_REVERB, .38f }, { 0, SEQ_TEMPO, 64 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kDarkNotes[] = { { -1, 0, 12, 0, 0, 0 }, { -1, 1, 12, 0, 0, 0 }, { -1, 2, 12, 0, 0, 0 }, { -1, 3, 48, 2, 0, 0 }, { -1, 4, 32, 7, 0, 0 },
  { 0, 0, 0, 1.8f, .85f, 0 }, { 0, 2, 0, 1.75f, 1, 0 }, { 0, 4, 8, 1.7f, .9f, 0 }, { 0, 6, 5, 1.75f, 1, 0 }, { 0, 8, 7, 1.6f, .95f, 0 }, { 0, 10, 0, 1.9f, 1, 0 },
  { 1, 2, 7, 1.6f, .7f, 0 }, { 1, 4, 3, 1.7f, .7f, 0 }, { 1, 6, 5, 1.7f, .7f, 0 }, { 1, 8, 2, 1.7f, .75f, 0 }, { 1, 10, 3, 1.9f, .75f, 0 },
  { 2, 4, 3, 1.6f, .6f, 0 }, { 2, 6, 0, 1.6f, .6f, 0 }, { 2, 8, -1, 1.6f, .6f, 0 }, { 2, 10, 0, 1.9f, .6f, 0 },
  { 3, 3, 12, 5, .42f, 0 }, { 3, 8, 15, 4, .42f, 0 }, { 3, 12, 12, 5, .42f, 0 }, { 3, 15, 19, 4, .44f, 0 }, { 3, 20, 8, 5, .42f, 0 }, { 3, 23, 24, 4, .4f, 0 }, { 3, 28, 12, 4, .42f, 0 }, { 3, 31, 20, 3, .44f, 0 }, { 3, 35, 11, 4, .42f, 0 }, { 3, 38, 19, 3, .4f, 0 }, { 3, 42, 12, 6, .46f, 0 }, { 3, 46, 15, 5, .34f, 0 },
  { 4, 0, 0, .3f, .9f, 0 }, { 4, 3, 7, .3f, .6f, 8 }, { 4, 5, 3, .3f, .8f, 0 }, { 4, 11, 12, .3f, .5f, 7 }, { 4, 14, 5, .3f, .7f, 6 }, { 4, 16, 0, .3f, .9f, 0 }, { 4, 19, 10, .3f, .6f, 5 }, { 4, 21, 3, .3f, .8f, 7 }, { 4, 26, 15, .3f, .5f, 3 }, { 4, 27, 7, .3f, .6f, 6 }, { 4, 30, 5, .3f, .7f, 8 }, { -2, 0, 0, 0, 0, 0 } };
// A piano on tape that waits between its notes, low strings that swell in twice and go away, and the smallest clicks in step.
static const PartSetting kEmpty[] = { { 0, SOUND_OF_PART, kTapePiano }, { 0, VOICE_COUNT, 8 }, { 0, ENV1_TIME4, .76f },
  { 1, OSC_A_RADIO, 1 }, { 1, OSC_A_PLAYS, 2 }, { 1, OSC_A_HARMONICS, STATION(D_LOW_SECTION) }, { 1, OSC_A_TIMBRE, 0 }, { 1, OSC_A_MORPH, .5f }, { 1, MUL_A, 1 }, { 1, FILTER_FREQ, .8f }, { 1, FILTER_ENV, 0 }, { 1, ENV1_TIME1, .72f }, { 1, ENV1_TIME3, 1 }, { 1, ENV1_TIME4, .82f }, { 1, AMP_SPREAD, 0 }, { 1, AMP_FX, .35f }, { 1, VOICE_MODE, 2 }, { 1, VOICE_COUNT, 1 }, { 1, PART_LEVEL, 1 },
  { 2, OSC_A_RADIO, 2 }, { 2, OSC_A_PLAYS, 1 }, { 2, OSC_A_HARMONICS, STATION(D_PULSE) }, { 2, OSC_A_TIMBRE, 0 }, { 2, OSC_A_MORPH, .5f }, { 2, MUL_A, .9f }, { 2, FILTER_FREQ, 1 }, { 2, FILTER_ENV, 0 }, { 2, ENV1_TIME1, 0 }, { 2, ENV1_TIME3, 1 }, { 2, ENV1_TIME4, .5f }, { 2, AMP_SPREAD, 0 }, { 2, AMP_FX, .08f }, { 2, VOICE_MODE, 2 }, { 2, VOICE_COUNT, 1 }, { 2, PART_LEVEL, .7f },
  { 0, FX_DENSITY, .5f }, { 0, FX_REVERB, .8f }, { 0, SEQ_TEMPO, 120 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kEmptyNotes[] = { { -1, 0, 64, 2, 0, 0 }, { -1, 1, 16, 0, 0, 0 }, { -1, 2, 8, 0, 0, 0 },
  { 0, 0, 14, 7, .6f, 0 }, { 0, 1, 33, 6, .4f, 0 }, { 0, 2, 41, 5, .5f, 0 }, { 0, 5, 40, 5, .36f, 0 }, { 0, 12, 38, 4, .42f, 0 },
  { 0, 16, 10, 7, .6f, 0 }, { 0, 17, 29, 6, .4f, 0 }, { 0, 18, 38, 5, .48f, 0 }, { 0, 21, 36, 5, .36f, 0 }, { 0, 30, 45, 3, .32f, 5 },
  { 0, 32, 19, 7, .56f, 0 }, { 0, 33, 26, 6, .38f, 0 }, { 0, 34, 34, 5, .48f, 0 }, { 0, 37, 33, 5, .36f, 0 }, { 0, 44, 41, 4, .4f, 7 },
  { 0, 48, 9, 7, .6f, 0 }, { 0, 49, 28, 6, .4f, 0 }, { 0, 50, 36, 5, .48f, 0 }, { 0, 53, 37, 5, .34f, 6 }, { 0, 60, 38, 4, .4f, 0 },
  { 1, 1, 0, 3.6f, .9f, 0 }, { 1, 9, 0, 3.6f, 1, 0 }, { 2, 0, 0, 8, .8f, 0 }, { -2, 0, 0, 0, 0, 0 } };
// Four parts of 16, 13, 16 and 11 steps, so that it takes long until they meet again, and every step with its own values: a ball, paper, a band and creases.
// The first setup that is written down as patterns.
static const PartSetting kRubber[] = {  { 0, OSC_A_TUNE, 7 }, { 0, OSC_A_HARMONICS, 0.05f }, { 0, OSC_A_TIMBRE, 0.05f }, { 0, OSC_A_MODEL, 1 }, { 0, OSC_A_DRIFT, 0 }, { 0, OSC_A_FM_SRC, 13 }, { 0, OSC_B_TUNE, 7 }, { 0, OSC_B_HARMONICS, 0 }, { 0, OSC_B_TIMBRE, 0 },
  { 0, OSC_B_MORPH, 0 }, { 0, OSC_B_MODEL, 1 }, { 0, OSC_B_DRIFT, 0 }, { 0, FILTER_FREQ, 0.72f }, { 0, FILTER_RESO, 0.58f }, { 0, FILTER_ENV, 0 }, { 0, FILTER_KEY, 0 }, { 0, FILTER_DRIVE, 0.55f }, { 0, AMP_RESPONSE, 0.52f },
  { 0, AMP_TYPE, 1 }, { 0, AMP_ENV, 0 }, { 0, AMP_VEL, 0.7f }, { 0, AMP_SPREAD, 0 }, { 0, AMP_FX, 0 }, { 0, FX_REVERB, 0 }, { 0, VOICE_COUNT, 3 }, { 0, SEQ_PLAY, 1 }, { 0, SEQ_TEMPO, 86 },
  { 0, PART_LEVEL, 0.5f }, { 0, RND_DEJAVU, 0.6f }, { 1, OSC_A_HARMONICS, 0.58333f }, { 1, OSC_A_TIMBRE, 0.424f }, { 1, OSC_A_DRIFT, 0 }, { 1, MUL_A, 1 }, { 1, OSC_B_DRIFT, 0 }, { 1, FILTER_FREQ, 1 }, { 1, FILTER_ENV, 0 },
  { 1, FILTER_KEY, 0 }, { 1, FILTER_DRIVE, 0.5f }, { 1, AMP_RESPONSE, 0.62f }, { 1, AMP_TYPE, 1 }, { 1, AMP_ENV, 0 }, { 1, AMP_VEL, 0.7f }, { 1, AMP_PAN, 0.15f }, { 1, AMP_SPREAD, 0 }, { 1, AMP_FX, 0 },
  { 1, VOICE_COUNT, 3 }, { 1, PART_LEVEL, 1 }, { 1, RND_DEJAVU, 0.6f }, { 2, OSC_A_TUNE, 12 }, { 2, OSC_A_HARMONICS, 0.05f }, { 2, OSC_A_TIMBRE, 0.3f }, { 2, OSC_A_MODEL, 1 }, { 2, OSC_A_DRIFT, 0 }, { 2, OSC_A_FM_SRC, 13 },
  { 2, MUL_POST, 0.8f }, { 2, OSC_B_TUNE, 24 }, { 2, OSC_B_HARMONICS, 0 }, { 2, OSC_B_TIMBRE, 0 }, { 2, OSC_B_MORPH, 0 }, { 2, OSC_B_MODEL, 1 }, { 2, OSC_B_DRIFT, 0 }, { 2, FILTER_FREQ, 0.66f }, { 2, FILTER_RESO, 0.45f },
  { 2, FILTER_ENV, 0 }, { 2, FILTER_KEY, 0 }, { 2, FILTER_DRIVE, 0.55f }, { 2, AMP_RESPONSE, 0.55f }, { 2, AMP_TYPE, 1 }, { 2, AMP_ENV, 0 }, { 2, AMP_VEL, 0.7f }, { 2, AMP_PAN, -0.25f }, { 2, AMP_SPREAD, 0 },
  { 2, AMP_FX, 0 }, { 2, ENV3_TYPE, 1 }, { 2, ENV3_TIME1, 0 }, { 2, ENV3_SHAPE1, 0.2f }, { 2, ENV3_SEG1, 2 }, { 2, ENV3_TIME2, 0.42f }, { 2, ENV3_SHAPE2, 0.5f }, { 2, ENV3_TIME3, 0.95f }, { 2, ENV3_SHAPE3, 0.2f },
  { 2, ENV3_TIME4, 0.45f }, { 2, ENV3_SHAPE4, 0.5f }, { 2, ENV3_TIME5, 0.35f }, { 2, ENV3_SHAPE5, 0.2f }, { 2, ENV3_SEG5, 2 }, { 2, ENV3_TIME6, 0.5f }, { 2, ENV3_COUNT, 6 }, { 2, ENV3_LOOP_FROM, 0 }, { 2, ENV3_LOOP_TO, 0 },
  { 2, VOICE_COUNT, 3 }, { 2, PART_LEVEL, 0.65f }, { 2, RND_DEJAVU, 0.6f }, { 3, OSC_A_TUNE, 45 }, { 3, OSC_A_HARMONICS, 0.72f }, { 3, OSC_A_TIMBRE, 1 }, { 3, OSC_A_MORPH, 0.2f }, { 3, OSC_A_MODEL, 9 }, { 3, OSC_A_DRIFT, 0 },
  { 3, MUL_A, 0 }, { 3, MUL_A_MOD, 1 }, { 3, MUL_A_SRC, 3 }, { 3, OSC_B_DRIFT, 0 }, { 3, FILTER_FREQ, 1 }, { 3, FILTER_ENV, 0 }, { 3, FILTER_KEY, 0 }, { 3, FILTER_DRIVE, 0.5f }, { 3, AMP_RESPONSE, 0.66f },
  { 3, AMP_TYPE, 1 }, { 3, AMP_ENV, 0 }, { 3, AMP_VEL, 0.7f }, { 3, AMP_PAN, -0.35f }, { 3, AMP_SPREAD, 0 }, { 3, AMP_FX, 0 }, { 3, ENV3_TYPE, 1 }, { 3, ENV3_TIME1, 1 }, { 3, ENV3_SHAPE1, 0.1f },
  { 3, ENV3_SEG1, 2 }, { 3, ENV3_TIME2, 0.06f }, { 3, ENV3_SHAPE2, 0.16f }, { 3, ENV3_SEG2, 2 }, { 3, ENV3_TIME3, 0.7f }, { 3, ENV3_SHAPE3, 0.07f }, { 3, ENV3_TIME4, 0 }, { 3, ENV3_SHAPE4, 0.2f }, { 3, ENV3_SEG4, 2 },
  { 3, ENV3_TIME5, 0.9f }, { 3, ENV3_SHAPE5, 0.06f }, { 3, ENV3_SEG5, 2 }, { 3, ENV3_TIME6, 0.12f }, { 3, ENV3_SHAPE6, 0.13f }, { 3, ENV3_SEG6, 2 }, { 3, ENV3_COUNT, 6 }, { 3, ENV3_LOOP_FROM, 1 }, { 3, ENV3_LOOP_TO, 6 },
  { 3, VOICE_COUNT, 3 }, { 3, PART_LEVEL, 1 }, { 3, RND_DEJAVU, 0.6f }, { 0, SLOT1_SRC, 10 }, { 0, SLOT1_DST, 1 }, { 0, SLOT1_AMT, 0.66f }, { 0, SLOT2_SRC, 10 }, { 0, SLOT2_DST, 6 }, { 0, SLOT2_AMT, 0.5f },
  { 2, SLOT1_SRC, 3 }, { 2, SLOT1_DST, 1 }, { 2, SLOT1_AMT, 0.5f }, { 2, SLOT2_SRC, 10 }, { 2, SLOT2_DST, 6 }, { 2, SLOT2_AMT, 0.35f }, { 0, CHAIN_TIMING, 0.12f }, { 1, CHAIN_TIMING, 0.12f }, { 2, CHAIN_TIMING, 0.12f },
  { 3, CHAIN_TIMING, 0.12f }, { 0, OSC_A_WAVES, 1 }, { 0, OSC_B_WAVES, 1 }, { 1, OSC_A_WAVES, 1 }, { 1, OSC_B_WAVES, 1 }, { 2, OSC_A_WAVES, 1 }, { 2, OSC_B_WAVES, 1 }, { 3, OSC_A_WAVES, 1 }, { 3, OSC_B_WAVES, 1 },
  { 4, OSC_A_WAVES, 1 }, { 4, OSC_B_WAVES, 1 }, { 5, OSC_A_WAVES, 1 }, { 5, OSC_B_WAVES, 1 }, { 6, OSC_A_WAVES, 1 }, { 6, OSC_B_WAVES, 1 }, { 7, OSC_A_WAVES, 1 }, { 7, OSC_B_WAVES, 1 }, { 1, OSC_A_RADIO, 1 },
  { 1, OSC_A_PLAYS, 2 }, { 0, AMP_VACTROL, 1 }, { 0, AMP_HIT, 1 }, { 0, AMP_MATERIAL, 0.35f }, { 1, AMP_VACTROL, 2 }, { 1, AMP_HIT, 1 }, { 1, AMP_MATERIAL, 0.6f }, { 2, AMP_VACTROL, 1 }, { 2, AMP_HIT, 1 },
  { 2, AMP_MATERIAL, 0.62f }, { 3, AMP_VACTROL, 2 }, { 3, AMP_HIT, 1 }, { 4, AMP_VACTROL, 1 }, { 5, AMP_VACTROL, 1 }, { 6, AMP_VACTROL, 1 }, { 7, AMP_VACTROL, 1 }, { 1, BODY_TYPE, 1 }, { 1, BODY_MIX, 0.4f },
  { 1, BODY_TUNE, 12 }, { 1, BODY_RING, 0 }, { 1, BODY_STRIKE, 0 }, { 3, BODY_TYPE, 1 }, { 3, BODY_MIX, 0.3f }, { 3, BODY_TUNE, 12 }, { 3, BODY_RING, 0 }, { 3, BODY_STRIKE, 0.04f }, { 3, BODY_HARD, 0.3f }, { -1, 0, 0 } };
static const char* const kRubberSteps[kNumParts] = {
  "1 16 7;s 0 15 -24 1000 300 0 0 0 0 0 0 0;s 2 15 -10 500 300 0 0 0 0 12 0 0;s 3 15 -19 800 300 0 0 0 0 0 0 0;s 5 15 -5 700 300 6 0 0 0 0 0 0;s 6 15 -24 900 300 0 0 0 0 -10 0 0;s 8 15 -17 500 300 0 0 0 0 0 0 0;s 9 15 -26 1000 300 0 0 0 0 0 0 0;s 10 15 2 400 300 5 0 0 0 0 0 0;s 12 15 -12 800 300 0 0 0 0 18 0 0;s 13 15 -14 600 300 0 0 0 0 0 0 0;s 14 15 -22 900 300 8 0 0 0 0 0 0;s 15 15 -7 500 300 7 0 0 0 25 0 0;l 0 AMP_RESPONSE 64000 0 0;l 0 AMP_MATERIAL 60000 0 0;l 2 AMP_MATERIAL 10000 0 0;l 2 AMP_RESPONSE 42000 0 0;l 3 OSC_A_FM 72500 0 0;l 5 FILTER_RESO 82000 0 0;l 5 FILTER_FREQ 80000 0 0;l 6 FILTER_FREQ 50000 0 0;l 8 OSC_A_TIMBRE 50000 0 0;l 9 AMP_RESPONSE 70000 0 0;l 9 OSC_A_FM 62500 0 0;l 10 AMP_MATERIAL 10000 0 0;l 10 AMP_RESPONSE 42000 0 0;l 12 FILTER_RESO 82000 0 0;l 12 FILTER_FREQ 80000 0 0;l 13 AMP_MATERIAL 10000 0 0;l 13 AMP_RESPONSE 42000 0 0;l 14 OSC_A_FM 72500 0 0;l 14 AMP_RESPONSE 64000 0 0;l 14 AMP_MATERIAL 60000 0 0;l 15 OSC_A_TIMBRE 35000 0 0",
  "1 13 7;s 1 15 0 700 300 0 0 0 0 0 0 0;s 3 15 0 900 300 0 0 0 0 -8 0 0;s 4 15 0 1000 300 0 0 0 0 0 0 0;s 6 15 0 700 300 7 0 0 0 0 0 0;s 7 15 0 900 300 0 0 0 0 0 0 0;s 9 15 0 800 300 0 0 0 0 20 0 0;s 10 15 0 500 300 6 0 0 0 0 0 0;s 12 15 0 900 300 0 0 0 0 0 0 0;l 1 OSC_A_HARMONICS 48333 0 0;l 1 OSC_A_TIMBRE 6590 0 0;l 1 OSC_A_TUNE 50000 0 0;l 3 OSC_A_HARMONICS 48333 0 0;l 3 OSC_A_TIMBRE 11650 0 0;l 3 OSC_A_TUNE 50000 0 0;l 4 OSC_A_HARMONICS 58333 0 0;l 4 OSC_A_TIMBRE 42380 0 0;l 4 OSC_A_TUNE 50000 0 0;l 4 AMP_PAN 40000 0 0;l 6 OSC_A_HARMONICS 58333 0 0;l 6 OSC_A_TIMBRE 40480 0 0;l 6 OSC_A_TUNE 57292 0 0;l 7 OSC_A_HARMONICS 58333 0 0;l 7 OSC_A_TIMBRE 28880 0 0;l 7 OSC_A_TUNE 44792 0 0;l 9 OSC_A_HARMONICS 51667 0 0;l 9 OSC_A_TIMBRE 66490 0 0;l 9 OSC_A_TUNE 50000 0 0;l 10 OSC_A_HARMONICS 48333 0 0;l 10 OSC_A_TIMBRE 9070 0 0;l 10 OSC_A_TUNE 50000 0 0;l 10 AMP_RESPONSE 45000 0 0;l 12 OSC_A_HARMONICS 58333 0 0;l 12 OSC_A_TIMBRE 38140 0 0;l 12 OSC_A_TUNE 42708 0 0;l 12 AMP_PAN 67500 0 0",
  "1 16 7;s 6 15 -12 800 300 0 0 0 0 0 0 0;s 10 15 -17 1000 300 8 0 0 0 0 0 0;s 14 15 -3 600 300 6 0 0 0 0 0 0;l 6 ENV3_TIME2 30000 0 0;l 10 ENV3_TIME2 50000 0 0;l 10 AMP_RESPONSE 66000 0 0;l 14 ENV3_SHAPE3 30000 0 0;l 14 FILTER_FREQ 80000 0 0",
  "1 11 7;s 0 15 0 500 300 0 0 0 0 0 0 0;s 2 15 5 700 300 0 0 0 0 0 0 0;s 5 15 0 900 300 0 0 0 0 0 0 0;s 7 15 -5 500 300 0 0 0 0 15 0 0;s 8 15 9 600 300 6 0 0 0 0 0 0;s 10 15 2 400 300 7 0 0 0 0 0 0;l 0 ENV3_SHAPE1 -1 120 0;l 0 ENV3_SHAPE2 -1 120 0;l 0 ENV3_SHAPE3 -1 120 0;l 0 ENV3_SHAPE4 -1 120 0;l 0 ENV3_SHAPE5 -1 120 0;l 0 ENV3_SHAPE6 -1 120 0;l 0 AMP_RESPONSE 50000 0 0;l 2 ENV3_SHAPE1 -1 120 0;l 2 ENV3_SHAPE2 -1 120 0;l 2 ENV3_SHAPE3 -1 120 0;l 2 ENV3_SHAPE4 -1 120 0;l 2 ENV3_SHAPE5 -1 120 0;l 2 ENV3_SHAPE6 -1 120 0;l 2 OSC_A_TUNE 79167 0 0;l 5 ENV3_SHAPE1 -1 120 0;l 5 ENV3_SHAPE2 -1 120 0;l 5 ENV3_SHAPE3 -1 120 0;l 5 ENV3_SHAPE4 -1 120 0;l 5 ENV3_SHAPE5 -1 120 0;l 5 ENV3_SHAPE6 -1 120 0;l 5 AMP_RESPONSE 80000 0 0;l 5 OSC_A_TUNE 100000 0 0;l 7 ENV3_SHAPE1 -1 120 0;l 7 ENV3_SHAPE2 -1 120 0;l 7 ENV3_SHAPE3 -1 120 0;l 7 ENV3_SHAPE4 -1 120 0;l 7 ENV3_SHAPE5 -1 120 0;l 7 ENV3_SHAPE6 -1 120 0;l 7 AMP_RESPONSE 46000 0 0;l 8 ENV3_SHAPE1 -1 120 0;l 8 ENV3_SHAPE2 -1 120 0;l 8 ENV3_SHAPE3 -1 120 0;l 8 ENV3_SHAPE4 -1 120 0;l 8 ENV3_SHAPE5 -1 120 0;l 8 ENV3_SHAPE6 -1 120 0;l 8 OSC_A_TUNE 87500 0 0;l 10 ENV3_SHAPE1 -1 120 0;l 10 ENV3_SHAPE2 -1 120 0;l 10 ENV3_SHAPE3 -1 120 0;l 10 ENV3_SHAPE4 -1 120 0;l 10 ENV3_SHAPE5 -1 120 0;l 10 ENV3_SHAPE6 -1 120 0;l 10 AMP_RESPONSE 44000 0 0;l 10 AMP_PAN 75000 0 0",
};
// Twelve eighths, slow: a heartbeat below, frame drums that answer, hands, wood and a shaker far behind, and toms in every fourth bar.
enum { kSkins = 59 };      // the place of "Skins and wood" in kPresets
static const PartSetting kFire[] = { { 0, SOUND_OF_PART, kSkins }, { 0, VOICE_COUNT, 3 }, { 0, PART_LEVEL, 1 }, { 0, AMP_PAN, 0 }, { 0, AMP_SPREAD, 0 }, { 0, AMP_FX, .25f },
  { 1, SOUND_OF_PART, kSkins }, { 1, VOICE_COUNT, 3 }, { 1, PART_LEVEL, .85f }, { 1, AMP_PAN, -.2f }, { 1, AMP_SPREAD, 0 }, { 1, AMP_FX, .35f },
  { 2, SOUND_OF_PART, kSkins }, { 2, VOICE_COUNT, 3 }, { 2, PART_LEVEL, .7f }, { 2, AMP_PAN, .25f }, { 2, AMP_SPREAD, 0 }, { 2, AMP_FX, .4f },
  { 3, SOUND_OF_PART, kSkins }, { 3, VOICE_COUNT, 2 }, { 3, PART_LEVEL, .4f }, { 3, AMP_PAN, .4f }, { 3, AMP_SPREAD, 0 }, { 3, AMP_FX, .5f },
  { 4, SOUND_OF_PART, kSkins }, { 4, VOICE_COUNT, 2 }, { 4, PART_LEVEL, .55f }, { 4, AMP_PAN, -.45f }, { 4, AMP_SPREAD, 0 }, { 4, AMP_FX, .6f },
  { 5, SOUND_OF_PART, kSkins }, { 5, VOICE_COUNT, 3 }, { 5, PART_LEVEL, .8f }, { 5, AMP_PAN, .1f }, { 5, AMP_SPREAD, 0 }, { 5, AMP_FX, .35f },
  { 0, FX_DENSITY, .5f }, { 0, FX_REVERB, .6f }, { 0, SEQ_TEMPO, 58 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kFireNotes[] = {
  { -1, 0, 24, 5, 0, 0 }, { -1, 1, 24, 5, 0, 0 }, { -1, 2, 24, 5, 0, 0 }, { -1, 3, 12, 5, 0, 0 }, { -1, 4, 24, 5, 0, 0 }, { -1, 5, 48, 5, 0, 0 }, { 0, 0, 36, .9f, .95f, 0 },
  { 0, 7, 37, .9f, .5f, 0 }, { 0, 12, 36, .9f, .7f, 0 }, { 0, 19, 37, .9f, .5f, 0 }, { 0, 22, 37, .9f, .35f, 0 }, { 1, 3, 41, .9f, .6f, 0 }, { 1, 5, 42, .9f, .3f, 0 }, { 1, 9, 41, .9f, .5f, 0 },
  { 1, 11, 42, .9f, .3f, 0 }, { 1, 15, 41, .9f, .6f, 0 }, { 1, 17, 42, .9f, .3f, 0 }, { 1, 21, 41, .9f, .75f, 0 }, { 1, 23, 42, .9f, .3f, 0 }, { 2, 2, 43, .9f, .4f, 0 }, { 2, 4, 44, .9f, .3f, 0 },
  { 2, 6, 43, .9f, .7f, 0 }, { 2, 8, 44, .9f, .5f, 0 }, { 2, 14, 43, .9f, .4f, 0 }, { 2, 16, 44, .9f, .3f, 0 }, { 2, 18, 43, .9f, .7f, 0 }, { 2, 20, 44, .9f, .5f, 0 }, { 3, 0, 47, .9f, .45f, 0 },
  { 3, 1, 47, .9f, .15f, 0 }, { 3, 2, 47, .9f, .15f, 0 }, { 3, 3, 47, .9f, .45f, 0 }, { 3, 4, 47, .9f, .15f, 0 }, { 3, 5, 47, .9f, .15f, 0 }, { 3, 6, 47, .9f, .45f, 0 }, { 3, 7, 47, .9f, .15f, 0 },
  { 3, 8, 47, .9f, .15f, 0 }, { 3, 9, 47, .9f, .45f, 0 }, { 3, 10, 47, .9f, .15f, 0 }, { 3, 11, 47, .9f, .15f, 0 }, { 4, 13, 45, .9f, .3f, 0 }, { 4, 16, 45, .9f, .6f, 0 }, { 4, 17, 46, .9f, .3f, 0 },
  { 4, 22, 45, .9f, .4f, 0 }, { 5, 42, 38, .9f, .5f, 0 }, { 5, 43, 38, .9f, .6f, 0 }, { 5, 44, 40, .9f, .6f, 0 }, { 5, 45, 38, .9f, .8f, 0 }, { 5, 46, 40, .9f, .7f, 0 }, { 5, 47, 38, .9f, .95f, 0 },
  { -2, 0, 0, 0, 0, 0 } };
// ECHO, one setup for each kind. SHIFT: echoes of a soft piano that turn slowly, one side up and the other down.
#define ECHOED(kind, time, back, wet, drive, space) { 0, FX_TYPE, FX_WORN }, { 0, FX_PROGRAM, 6 }, { 0, FX_QUALITY, kind }, { 0, FX_TIME, time }, { 0, FX_FEEDBACK, back }, { 0, FX_DRYWET, wet }, { 0, FX_DENSITY, drive }, { 0, FX_REVERB, space }, { 0, SEQ_TEMPO, 84 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 }
static const PartSetting kSwirl[] = { { 0, SOUND_OF_PART, 31 }, { 0, VOICE_COUNT, 10 }, { 0, PART_LEVEL, 1 }, { 0, AMP_FX, 1 }, { 0, FX_PITCH, 8 }, ECHOED(0, .57f, .55f, .5f, .85f, .55f) };
static const PatternNote kSwirlNotes[] = { { -1, 0, 32, 4, 0, 0 },
  { 0, 0, -3, 3.4f, .46f, 0 }, { 0, 1, 12, 3.4f, .49f, 0 }, { 0, 3, 16, 3.4f, .41f, 0 }, { 0, 4, 19, 3.4f, .47f, 0 }, { 0, 6, 23, 3.4f, .38f, 0 }, { 0, 8, -7, 3.4f, .46f, 0 }, { 0, 9, 12, 3.4f, .39f, 0 }, { 0, 11, 16, 3.4f, .46f, 0 }, { 0, 13, 21, 3.4f, .49f, 0 }, { 0, 16, -10, 3.4f, .46f, 0 }, { 0, 17, 14, 3.4f, .5f, 0 }, { 0, 18, 17, 3.4f, .39f, 0 }, { 0, 20, 21, 3.4f, .47f, 0 }, { 0, 23, 24, 3.4f, .43f, 0 }, { 0, 24, -8, 3.4f, .47f, 0 }, { 0, 26, 11, 3.4f, .43f, 0 }, { 0, 28, 16, 3.4f, .39f, 0 }, { 0, 29, 18, 3.4f, .36f, 0 }, { -2, 0, 0, 0, 0, 0 } };
// TUNED: paper is hit, and the strings behind it sing the notes.
static const PartSetting kSings[] = { { 0, SOUND_OF_PART, 54 }, { 0, VOICE_COUNT, 6 }, { 0, PART_LEVEL, 1 }, { 0, AMP_FX, 1 }, { 0, FX_SIZE, .5f }, { 0, FX_SHAPE, .62f }, ECHOED(1, .05f, .5f, .85f, .88f, .2f) };
static const PatternNote kSingsNotes[] = { { -1, 0, 64, 7, 0, 0 },
  { 0, 0, -3, 0.8f, .7f, 0 }, { 0, 3, 9, 0.8f, .55f, 0 }, { 0, 6, 4, 0.8f, .55f, 0 }, { 0, 9, 12, 0.8f, .55f, 0 }, { 0, 12, 9, 0.8f, .55f, 0 }, { 0, 14, 16, 0.8f, .55f, 0 }, { 0, 16, -7, 0.8f, .7f, 0 }, { 0, 19, 9, 0.8f, .55f, 0 }, { 0, 22, 12, 0.8f, .55f, 0 }, { 0, 26, 17, 0.8f, .55f, 0 }, { 0, 29, 16, 0.8f, .55f, 0 }, { 0, 32, -3, 0.8f, .7f, 0 }, { 0, 35, 9, 0.8f, .55f, 0 }, { 0, 38, 4, 0.8f, .55f, 0 }, { 0, 41, 12, 0.8f, .55f, 0 }, { 0, 44, 9, 0.8f, .55f, 0 }, { 0, 46, 16, 0.8f, .55f, 0 }, { 0, 48, -7, 0.8f, .7f, 0 }, { 0, 51, 9, 0.8f, .55f, 0 }, { 0, 54, 12, 0.8f, .55f, 0 }, { 0, 58, 17, 0.8f, .55f, 0 }, { 0, 61, 16, 0.8f, .55f, 0 }, { -2, 0, 0, 0, 0, 0 } };
// CROWD: LFO 1 takes TIME from a chorus to echoes all around and back, in 40 seconds.
static const PartSetting kCrowd[] = { { 0, SOUND_OF_PART, 38 }, { 0, VOICE_COUNT, 12 }, { 0, PART_LEVEL, 1 }, { 0, AMP_FX, 1 }, { 0, FX_SIZE, .9f }, { 0, FX_SHAPE, .55f }, { 0, LFO1_RATE, .03f }, { 0, SLOT1_SRC, SRC_LFO1 }, { 0, SLOT1_DST, 87 }, { 0, SLOT1_AMT, .4f }, { 0, VOLUME, 1 }, ECHOED(2, .46f, .42f, .68f, .85f, .35f) };
static const PatternNote kCrowdNotes[] = { { -1, 0, 32, 4, 0, 0 },
  { 0, 0, -3, 7.5f, .5f, 0 }, { 0, 1, 9, 6.5f, .5f, 0 }, { 0, 2, 16, 5.5f, .5f, 0 }, { 0, 3, 24, 4.5f, .5f, 0 }, { 0, 8, -7, 7.5f, .5f, 0 }, { 0, 9, 9, 6.5f, .5f, 0 }, { 0, 10, 12, 5.5f, .5f, 0 }, { 0, 11, 21, 4.5f, .5f, 0 }, { 0, 16, -10, 7.5f, .5f, 0 }, { 0, 17, 5, 6.5f, .5f, 0 }, { 0, 18, 14, 5.5f, .5f, 0 }, { 0, 19, 21, 4.5f, .5f, 0 }, { 0, 24, -8, 7.5f, .5f, 0 }, { 0, 25, 8, 6.5f, .5f, 0 }, { 0, 26, 11, 5.5f, .5f, 0 }, { 0, 27, 20, 4.5f, .5f, 0 }, { -2, 0, 0, 0, 0, 0 } };
#undef ECHOED
// One radio, heard in four places, as a module multed into several channels. Part 1 has the dial. Part 2 looks for the keys in it with narrow filters, in part 3 it
// shakes a pot of clay, and DIAL is off in both. Part 4 is a piano in the same room.
enum { kCrackle = 77, kInCrackle = 78, kPot = 87 };
static const PartSetting kLate[] = { { 0, SOUND_OF_PART, kCrackle }, { 0, VOICE_COUNT, 1 }, { 0, VOICE_MODE, 2 }, { 0, PART_LEVEL, .5f }, { 0, LFO1_RATE, .33f }, { 0, ENV1_TIME1, .7f },
  { 1, SOUND_OF_PART, kInCrackle }, { 1, VOICE_COUNT, 6 }, { 1, OSC_A_DIAL, 0 }, { 1, PART_LEVEL, .8f },
  { 2, SOUND_OF_PART, kPot }, { 2, VOICE_COUNT, 3 }, { 2, OSC_A_DIAL, 0 }, { 2, ENV1_TIME1, .05f }, { 2, ENV1_TIME4, .55f }, { 2, AMP_SPREAD, .2f }, { 2, PART_LEVEL, .85f },
  { 3, SOUND_OF_PART, kFelt }, { 3, VOICE_COUNT, 6 }, { 3, AMP_FX, .6f }, { 3, PART_LEVEL, .8f }, { 0, SEQ_TEMPO, 76 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kLateNotes[] = { { -1, 0, 32, 4, 0, 0 }, { -1, 1, 32, 4, 0, 0 }, { -1, 2, 32, 4, 0, 0 }, { -1, 3, 32, 4, 0, 0 }, { 0, 0, 33, 32, .8f, 0 },
  { 1, 0, 33, 7.5f, 0.7f, 0 }, { 1, 1, 40, 6.5f, 0.6f, 0 }, { 1, 2, 47, 5.5f, 0.6f, 0 }, { 1, 8, 29, 7.5f, 0.7f, 0 }, { 1, 9, 36, 6.5f, 0.6f, 0 }, { 1, 10, 40, 5.5f, 0.6f, 0 }, { 1, 16, 36, 7.5f, 0.7f, 0 }, { 1, 17, 40, 6.5f, 0.6f, 0 }, { 1, 18, 47, 5.5f, 0.6f, 0 }, { 1, 24, 28, 7.5f, 0.7f, 0 }, { 1, 25, 35, 6.5f, 0.6f, 0 }, { 1, 26, 43, 5.5f, 0.6f, 0 },
  { 2, 0, 21, 2.5f, 0.9f, 0 }, { 2, 3, 21, 2.5f, 0.6f, 0 }, { 2, 6, 21, 1.5f, 0.7f, 0 }, { 2, 8, 17, 2.5f, 0.9f, 0 }, { 2, 11, 17, 2.5f, 0.6f, 0 }, { 2, 14, 17, 1.5f, 0.7f, 0 }, { 2, 16, 24, 2.5f, 0.9f, 0 }, { 2, 19, 24, 2.5f, 0.6f, 0 }, { 2, 22, 24, 1.5f, 0.7f, 0 }, { 2, 24, 16, 2.5f, 0.9f, 0 }, { 2, 27, 16, 2.5f, 0.6f, 0 }, { 2, 30, 16, 1.5f, 0.7f, 0 },
  { 3, 4, 52, 4.0f, 0.45f, 0 }, { 3, 6, 48, 4.0f, 0.36f, 0 }, { 3, 12, 45, 4.0f, 0.42f, 0 }, { 3, 20, 47, 4.0f, 0.45f, 0 }, { 3, 22, 43, 4.0f, 0.36f, 0 }, { 3, 28, 40, 3.0f, 0.4f, 0 }, { 3, 30, 47, 2.0f, 0.3f, 0 },
  { -2, 0, 0, 0, 0, 0 } };
// Pieces where a recording and the sines of SHOAL stand in the same key and take turns. The velocity of a part with SHOAL is its chord, and that of KAIT where in the recording she starts.
// The loops have lengths that do not fit, so chords and melodies come about that nobody wrote.
enum { kVinylChoir = 94, kDub = 99, kBow = 100, kClicks = 101 };
static const PartSetting kKait[] = { { 0, OSC_A_RADIO, kShoal }, { 0, OSC_A_HARMONICS, 0 }, { 0, SLOT1_SRC, SRC_VELOCITY }, { 0, SLOT1_DST, 2 }, { 0, SLOT1_AMT, 1 }, { 0, AMP_VEL, 0 }, { 0, OSC_A_TIMBRE, .5f }, { 0, OSC_A_TIMBRE_MOD, .14f }, { 0, OSC_A_TIMBRE_SRC, SRC_LFO1 }, { 0, LFO1_TYPE, MOTION_ROAM }, { 0, LFO1_RATE, .3f }, { 0, OSC_A_MORPH, 1 }, { 0, OSC_A_DECAY, .6f }, { 0, OSC_A_COLOUR, .35f }, { 0, MUL_A, .9f }, { 0, FILTER_FREQ, 1 }, { 0, FILTER_ENV, 0 }, { 0, ENV1_TIME1, .8f }, { 0, ENV1_TIME3, 1 }, { 0, ENV1_TIME4, .87f }, { 0, AMP_SPREAD, .5f }, { 0, AMP_FX, .35f }, { 0, VOICE_COUNT, 3 }, { 0, PART_LEVEL, 1 },
  { 1, OSC_A_RADIO, 1 }, { 1, OSC_A_HARMONICS, STATION(D_KAIT) }, { 1, OSC_A_TIMBRE, 0 }, { 1, OSC_A_MORPH, .5f }, { 1, OSC_A_PLAYS, PLAYS_ONCE }, { 1, MUL_A, 1 }, { 1, FILTER_FREQ, .9f }, { 1, FILTER_ENV, 0 }, { 1, ENV1_TIME1, .3f }, { 1, ENV1_TIME3, 1 }, { 1, ENV1_TIME4, .78f }, { 1, AMP_VEL, 0 }, { 1, AMP_SPREAD, 0 }, { 1, AMP_FX, .5f }, { 1, VOICE_MODE, 2 }, { 1, VOICE_COUNT, 1 }, { 1, OSC_A_TIMBRE_SRC, SRC_VELOCITY }, { 1, OSC_A_TIMBRE_MOD, 1 }, { 1, PART_LEVEL, 1 }, { 1, SOUND_LEVEL, .2f },
  { 2, SOUND_OF_PART, kFelt }, { 2, VOICE_COUNT, 6 }, { 2, ENV1_TIME4, .78f }, { 2, AMP_FX, .45f }, { 2, PART_LEVEL, .9f },
  { 3, SOUND_OF_PART, kBow }, { 3, VOICE_COUNT, 2 }, { 3, OSC_A_RADIO, 0 }, { 3, MUL_A, 0 }, { 3, ENV1_TIME1, .76f }, { 3, ENV1_TIME4, .82f }, { 3, PART_LEVEL, .8f },
  { 4, OSC_A_RADIO, 2 }, { 4, OSC_A_HARMONICS, STATION(D_SLIDE_GUITAR) }, { 4, OSC_A_TIMBRE, 0 }, { 4, OSC_A_MORPH, .5f }, { 4, OSC_A_PLAYS, PLAYS_ON }, { 4, MUL_A, 1 }, { 4, FILTER_FREQ, .9f }, { 4, FILTER_ENV, 0 }, { 4, ENV1_TIME1, .8f }, { 4, ENV1_TIME3, 1 }, { 4, ENV1_TIME4, .85f }, { 4, AMP_VEL, 0 }, { 4, AMP_SPREAD, 0 }, { 4, AMP_FX, .6f }, { 4, VOICE_MODE, 2 }, { 4, VOICE_COUNT, 1 }, { 4, PART_LEVEL, 1 }, { 4, SOUND_LEVEL, -.3f },
  { 0, FX_TYPE, FX_GRAINS }, { 0, FX_DENSITY, .84f }, { 0, FX_TIME, .35f }, { 0, FX_TIME_RND, .8f }, { 0, FX_SIZE, .88f }, { 0, FX_PITCH, 12 }, { 0, FX_PITCH_RND, 0 }, { 0, FX_SHAPE, .8f }, { 0, FX_FEEDBACK, .3f }, { 0, FX_DRYWET, .3f }, { 0, FX_REVERB, 0 }, { 0, FX2_TYPE, FX_ODDCOAST }, { 0, FX2_PROGRAM, FX_DAWN }, { 0, FX2_REVERB, .6f }, { 0, FX2_DRYWET, .4f }, { 0, FX2_FEEDBACK, .1f }, { 0, SEQ_TEMPO, 60 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kKaitNotes[] = {
  { -1, 0, 32, 2, 0, 0 }, { -1, 1, 32, 2, 0, 0 }, { -1, 2, 22, 4, 0, 0 }, { -1, 3, 32, 2, 0, 0 }, { -1, 4, 46, 2, 0, 0 }, { 0, 4, 31, 6, 0.9f, 0 }, { 0, 10, 28, 7, 0.7f, 0 }, { 0, 18, 26, 7, 0.5f, 0 },
  { 0, 26, 24, 7, 0.9f, 0 }, { 1, 1, 36, 5.5f, 0.008f, 0 }, { 1, 9, 36, 6.5f, 0.208f, 0 }, { 1, 17, 36, 5.5f, 0.417f, 0 }, { 1, 24, 36, 6.5f, 0.6f, 0 }, { 2, 0, 55, 4, 0.5f, 0 }, { 2, 3, 50, 3, 0.36f, 0 }, { 2, 8, 59, 4, 0.44f, 0 },
  { 2, 13, 52, 3, 0.34f, 6 }, { 2, 16, 62, 4, 0.4f, 0 }, { 2, 19, 57, 3, 0.3f, 7 }, { 3, 10, 16, 6.5f, 0.8f, 0 }, { 3, 18, 14, 6.5f, 0.85f, 0 }, { 3, 26, 24, 5, 0.7f, 0 }, { 4, 20, 36, 12, 0.8f, 0 }, { -2, 0, 0, 0, 0, 0 } };
static const PartSetting kCellos[] = { { 0, OSC_A_RADIO, kShoal }, { 0, OSC_A_HARMONICS, 0 }, { 0, SLOT1_SRC, SRC_VELOCITY }, { 0, SLOT1_DST, 2 }, { 0, SLOT1_AMT, 1 }, { 0, AMP_VEL, 0 }, { 0, OSC_A_TIMBRE, .5f }, { 0, OSC_A_TIMBRE_MOD, .14f }, { 0, OSC_A_TIMBRE_SRC, SRC_LFO1 }, { 0, LFO1_TYPE, MOTION_ROAM }, { 0, LFO1_RATE, .3f }, { 0, OSC_A_MORPH, 1 }, { 0, OSC_A_DECAY, .6f }, { 0, OSC_A_COLOUR, .35f }, { 0, MUL_A, .9f }, { 0, FILTER_FREQ, 1 }, { 0, FILTER_ENV, 0 }, { 0, ENV1_TIME1, .8f }, { 0, ENV1_TIME3, 1 }, { 0, ENV1_TIME4, .87f }, { 0, AMP_SPREAD, .5f }, { 0, AMP_FX, .35f }, { 0, VOICE_COUNT, 3 }, { 0, PART_LEVEL, 1 },
  { 1, OSC_A_RADIO, 1 }, { 1, OSC_A_HARMONICS, STATION(D_DARK_CELLOS) }, { 1, OSC_A_TIMBRE, 0 }, { 1, OSC_A_MORPH, .5f }, { 1, OSC_A_PLAYS, PLAYS_LOOP }, { 1, MUL_A, 1 }, { 1, FILTER_FREQ, .9f }, { 1, FILTER_ENV, 0 }, { 1, ENV1_TIME1, .5f }, { 1, ENV1_TIME3, 1 }, { 1, ENV1_TIME4, .86f }, { 1, AMP_VEL, 0 }, { 1, AMP_SPREAD, 0 }, { 1, AMP_FX, .4f }, { 1, VOICE_MODE, 2 }, { 1, VOICE_COUNT, 1 }, { 1, PART_LEVEL, 1 }, { 1, SOUND_LEVEL, .3f },
  { 2, SOUND_OF_PART, kClicks }, { 2, VOICE_COUNT, 1 }, { 2, SOUND_LEVEL, .35f }, { 2, CHAIN_TIMING, .05f }, { 2, PART_LEVEL, .8f },
  { 3, SOUND_OF_PART, kFelt }, { 3, VOICE_COUNT, 6 }, { 3, ENV1_TIME4, .78f }, { 3, AMP_FX, .45f }, { 3, CHAIN_RANDOM, .2f }, { 3, RND_SCALE, 2 }, { 3, PART_LEVEL, .95f },
  { 4, OSC_A_MODEL, 13 }, { 4, OSC_A_HARMONICS, .25f }, { 4, OSC_A_TIMBRE, .22f }, { 4, OSC_A_MORPH, .55f }, { 4, OSC_A_DRIFT, 0 }, { 4, MUL_A, 1 }, { 4, FILTER_FREQ, .55f }, { 4, FILTER_ENV, 0 }, { 4, ENV1_TIME1, 0 }, { 4, ENV1_TIME3, 1 }, { 4, ENV1_TIME4, .6f }, { 4, AMP_SPREAD, 0 }, { 4, AMP_FX, .08f }, { 4, VOICE_MODE, 2 }, { 4, VOICE_COUNT, 1 }, { 4, PART_LEVEL, .95f },
  { 5, SOUND_OF_PART, kBow }, { 5, VOICE_COUNT, 2 }, { 5, OSC_A_RADIO, 0 }, { 5, MUL_A, 0 }, { 5, ENV1_TIME1, .76f }, { 5, ENV1_TIME4, .82f }, { 5, PART_LEVEL, .8f },
  { 0, FX_TYPE, FX_GRAINS }, { 0, FX_DENSITY, .84f }, { 0, FX_TIME, .35f }, { 0, FX_TIME_RND, .8f }, { 0, FX_SIZE, .88f }, { 0, FX_PITCH, -12 }, { 0, FX_PITCH_RND, 0 }, { 0, FX_SHAPE, .8f }, { 0, FX_FEEDBACK, .3f }, { 0, FX_DRYWET, .3f }, { 0, FX_REVERB, 0 }, { 0, FX2_TYPE, FX_ODDCOAST }, { 0, FX2_PROGRAM, FX_VOID }, { 0, FX2_REVERB, .45f }, { 0, FX2_DRYWET, .4f }, { 0, FX2_FEEDBACK, .1f }, { 0, SEQ_TEMPO, 60 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kCellosNotes[] = {
  { -1, 0, 48, 2, 0, 0 }, { -1, 1, 48, 2, 0, 0 }, { -1, 2, 13, 7, 0, 0 }, { -1, 3, 11, 2, 0, 0 }, { -1, 4, 48, 7, 0, 0 }, { -1, 5, 24, 2, 0, 0 }, { 0, 14, 29, 8, 0.9f, 0 }, { 0, 22, 26, 9, 0.5f, 0 },
  { 0, 31, 33, 8, 0.7f, 0 }, { 0, 39, 29, 7, 0.9f, 0 }, { 1, 0, 36, 22, 0.8f, 0 }, { 2, 0, 36, 0.5f, 0.9f, 0 }, { 2, 3, 51, 0.5f, 0.5f, 0 }, { 2, 4, 39, 0.5f, 0.7f, 8 }, { 2, 6, 49, 0.5f, 0.4f, 5 }, { 2, 7, 37, 0.5f, 0.9f, 0 },
  { 2, 9, 47, 0.5f, 0.5f, 7 }, { 2, 10, 52, 0.5f, 0.7f, 4 }, { 2, 12, 45, 0.5f, 0.35f, 6 }, { 3, 1, 45, 3, 0.5f, 0 }, { 3, 2, 52, 3, 0.38f, 0 }, { 3, 5, 57, 3, 0.44f, 0 }, { 3, 8, 50, 3, 0.34f, 7 }, { 4, 0, 14, 0.8f, 0.9f, 0 },
  { 4, 11, 14, 0.8f, 0.5f, 0 }, { 4, 20, 14, 0.8f, 0.8f, 0 }, { 4, 31, 14, 0.8f, 0.45f, 7 }, { 4, 39, 14, 0.8f, 0.6f, 0 }, { 5, 8, 17, 6.5f, 0.8f, 0 }, { 5, 16, 14, 7, 0.9f, 0 }, { -2, 0, 0, 0, 0, 0 } };
static const PartSetting kHumming[] = { { 0, OSC_A_RADIO, kShoal }, { 0, OSC_A_HARMONICS, 0 }, { 0, SLOT1_SRC, SRC_VELOCITY }, { 0, SLOT1_DST, 2 }, { 0, SLOT1_AMT, 1 }, { 0, AMP_VEL, 0 }, { 0, OSC_A_TIMBRE, .5f }, { 0, OSC_A_TIMBRE_MOD, .14f }, { 0, OSC_A_TIMBRE_SRC, SRC_LFO1 }, { 0, LFO1_TYPE, MOTION_ROAM }, { 0, LFO1_RATE, .3f }, { 0, OSC_A_MORPH, 1 }, { 0, OSC_A_DECAY, .75f }, { 0, OSC_A_COLOUR, .35f }, { 0, MUL_A, .9f }, { 0, FILTER_FREQ, 1 }, { 0, FILTER_ENV, 0 }, { 0, ENV1_TIME1, .8f }, { 0, ENV1_TIME3, 1 }, { 0, ENV1_TIME4, .87f }, { 0, AMP_SPREAD, .5f }, { 0, AMP_FX, .35f }, { 0, VOICE_COUNT, 3 }, { 0, PART_LEVEL, 1 },
  { 1, OSC_A_RADIO, 1 }, { 1, OSC_A_HARMONICS, STATION(D_HUMMING) }, { 1, OSC_A_TIMBRE, 0 }, { 1, OSC_A_MORPH, .5f }, { 1, OSC_A_PLAYS, PLAYS_LOOP }, { 1, MUL_A, 1 }, { 1, FILTER_FREQ, .9f }, { 1, FILTER_ENV, 0 }, { 1, ENV1_TIME1, .4f }, { 1, ENV1_TIME3, 1 }, { 1, ENV1_TIME4, .84f }, { 1, AMP_VEL, 0 }, { 1, AMP_SPREAD, 0 }, { 1, AMP_FX, .5f }, { 1, VOICE_MODE, 2 }, { 1, VOICE_COUNT, 1 }, { 1, PART_LEVEL, 1 }, { 1, SOUND_LEVEL, .1f },
  { 2, OSC_A_RADIO, 2 }, { 2, OSC_A_HARMONICS, STATION(D_PLUCKS) }, { 2, OSC_A_TIMBRE, 0 }, { 2, OSC_A_MORPH, .5f }, { 2, OSC_A_PLAYS, PLAYS_LOOP }, { 2, MUL_A, 1 }, { 2, FILTER_FREQ, .9f }, { 2, FILTER_ENV, 0 }, { 2, ENV1_TIME1, .2f }, { 2, ENV1_TIME3, 1 }, { 2, ENV1_TIME4, .8f }, { 2, AMP_VEL, 0 }, { 2, AMP_SPREAD, 0 }, { 2, AMP_FX, .45f }, { 2, VOICE_MODE, 2 }, { 2, VOICE_COUNT, 1 }, { 2, OSC_A_TUNE, 12 }, { 2, PART_LEVEL, 1 }, { 2, SOUND_LEVEL, -.1f },
  { 3, SOUND_OF_PART, kBow }, { 3, VOICE_COUNT, 2 }, { 3, OSC_A_RADIO, 0 }, { 3, MUL_A, 0 }, { 3, ENV1_TIME1, .76f }, { 3, ENV1_TIME4, .82f }, { 3, PART_LEVEL, .85f },
  { 0, FX_TYPE, FX_GRAINS }, { 0, FX_DENSITY, .84f }, { 0, FX_TIME, .35f }, { 0, FX_TIME_RND, .8f }, { 0, FX_SIZE, .88f }, { 0, FX_PITCH, 12 }, { 0, FX_PITCH_RND, 0 }, { 0, FX_SHAPE, .8f }, { 0, FX_FEEDBACK, .3f }, { 0, FX_DRYWET, .3f }, { 0, FX_REVERB, 0 }, { 0, FX2_TYPE, FX_ODDCOAST }, { 0, FX2_PROGRAM, FX_UNDERTOW }, { 0, FX2_REVERB, .55f }, { 0, FX2_DRYWET, .45f }, { 0, FX2_FEEDBACK, .1f }, { 0, SEQ_TEMPO, 60 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kHummingNotes[] = {
  { -1, 0, 36, 2, 0, 0 }, { -1, 1, 54, 2, 0, 0 }, { -1, 2, 41, 2, 0, 0 }, { -1, 3, 36, 2, 0, 0 }, { 0, 6, 26, 9, 0.7f, 0 }, { 0, 16, 33, 7, 0.5f, 0 }, { 0, 24, 29, 11, 0.9f, 0 }, { 1, 0, 36, 26, 0.8f, 0 },
  { 1, 36, 36, 12, 0.8f, 0 }, { 2, 20, 36, 18, 0.8f, 0 }, { 3, 8, 14, 7, 0.85f, 0 }, { 3, 17, 21, 6, 0.7f, 0 }, { 3, 26, 17, 8, 0.8f, 0 }, { -2, 0, 0, 0, 0, 0 } };
static const PartSetting kDubRoom[] = { { 0, SOUND_OF_PART, kDub }, { 0, VOICE_COUNT, 8 }, { 0, SOUND_LEVEL, .15f }, { 0, PART_LEVEL, 1 },
  { 1, OSC_A_MODEL, 13 }, { 1, OSC_A_HARMONICS, .3f }, { 1, OSC_A_TIMBRE, .3f }, { 1, OSC_A_MORPH, .45f }, { 1, OSC_A_DRIFT, 0 }, { 1, MUL_A, 1 }, { 1, FILTER_FREQ, .6f }, { 1, FILTER_ENV, 0 }, { 1, ENV1_TIME1, 0 }, { 1, ENV1_TIME3, 1 }, { 1, ENV1_TIME4, .5f }, { 1, AMP_SPREAD, 0 }, { 1, AMP_FX, .03f }, { 1, VOICE_MODE, 2 }, { 1, VOICE_COUNT, 1 }, { 1, PART_LEVEL, 1 },
  { 2, SOUND_OF_PART, kVinylChoir }, { 2, VOICE_COUNT, 1 }, { 2, MUL_B_MOD, 0 }, { 2, SLOT1_AMT, 0 }, { 2, OSC_A_MORPH, .72f }, { 2, OSC_A_MORPH_MOD, .26f }, { 2, OSC_A_MORPH_SRC, SRC_LFO1 }, { 2, LFO1_TYPE, MOTION_ROAM }, { 2, LFO1_RATE, .28f }, { 2, FILTER_FREQ, .75f }, { 2, SLOT3_AMT, .2f }, { 2, SOUND_LEVEL, .3f }, { 2, PART_LEVEL, .8f },
  { 3, OSC_A_MODEL, 15 }, { 3, OSC_A_HARMONICS, .55f }, { 3, OSC_A_TIMBRE, .5f }, { 3, OSC_A_MORPH, .22f }, { 3, OSC_A_DRIFT, 0 }, { 3, MUL_A, 1 }, { 3, FILTER_FREQ, .88f }, { 3, FILTER_ENV, 0 }, { 3, ENV1_TIME1, 0 }, { 3, ENV1_TIME3, 1 }, { 3, ENV1_TIME4, .5f }, { 3, AMP_VEL, .8f }, { 3, AMP_SPREAD, .5f }, { 3, AMP_FX, .2f }, { 3, VOICE_COUNT, 2 }, { 3, PART_LEVEL, .7f },
  { 4, OSC_A_MODEL, 1 }, { 4, OSC_A_HARMONICS, 0 }, { 4, OSC_A_TIMBRE, .06f }, { 4, OSC_A_MORPH, 0 }, { 4, MUL_A, 1 }, { 4, FILTER_FREQ, .4f }, { 4, FILTER_ENV, 0 }, { 4, ENV1_TIME1, .15f }, { 4, ENV1_TIME3, .9f }, { 4, ENV1_TIME4, .5f }, { 4, VOICE_MODE, 2 }, { 4, VOICE_GLIDE, .1f }, { 4, VOICE_COUNT, 1 }, { 4, AMP_SPREAD, 0 }, { 4, AMP_FX, 0 }, { 4, PART_LEVEL, .7f },
  { 5, OSC_A_RADIO, 2 }, { 5, OSC_A_HARMONICS, STATION(D_HUMMING) }, { 5, OSC_A_TIMBRE, 0 }, { 5, OSC_A_MORPH, .5f }, { 5, OSC_A_PLAYS, PLAYS_LOOP }, { 5, MUL_A, 1 }, { 5, FILTER_FREQ, .9f }, { 5, FILTER_ENV, 0 }, { 5, ENV1_TIME1, .5f }, { 5, ENV1_TIME3, 1 }, { 5, ENV1_TIME4, .8f }, { 5, AMP_VEL, 0 }, { 5, AMP_SPREAD, 0 }, { 5, AMP_FX, .85f }, { 5, VOICE_MODE, 2 }, { 5, VOICE_COUNT, 1 }, { 5, OSC_A_TIMBRE_SRC, SRC_RANDOM }, { 5, OSC_A_TIMBRE_MOD, .9f }, { 5, FILTER_MODE, .3f }, { 5, PART_LEVEL, 1 }, { 5, SOUND_LEVEL, .35f },
  { 0, SEQ_TEMPO, 121 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kDubRoomNotes[] = {
  { -1, 0, 48, 7, 0, 0 }, { -1, 1, 16, 7, 0, 0 }, { -1, 2, 32, 2, 0, 0 }, { -1, 3, 14, 7, 0, 0 }, { -1, 4, 32, 7, 0, 0 }, { -1, 5, 26, 2, 0, 0 }, { 5, 9, 36, 5, .8f, 0 }, { 0, 3, 36, 0.9f, 0.9f, 0 }, { 0, 3, 40, 0.9f, 0.9f, 0 },
  { 0, 3, 43, 0.9f, 0.9f, 0 }, { 0, 3, 47, 0.9f, 0.9f, 0 }, { 0, 6, 36, 0.9f, 0.55f, 0 }, { 0, 6, 40, 0.9f, 0.55f, 0 }, { 0, 6, 43, 0.9f, 0.55f, 0 }, { 0, 6, 47, 0.9f, 0.55f, 0 }, { 0, 19, 36, 0.9f, 0.85f, 0 }, { 0, 19, 40, 0.9f, 0.85f, 0 }, { 0, 19, 43, 0.9f, 0.85f, 0 }, { 0, 19, 47, 0.9f, 0.85f, 0 }, { 0, 26, 36, 0.9f, 0.5f, 6 }, { 0, 26, 40, 0.9f, 0.5f, 6 }, { 0, 26, 43, 0.9f, 0.5f, 6 },
  { 0, 26, 47, 0.9f, 0.5f, 6 }, { 0, 35, 36, 0.9f, 0.9f, 0 }, { 0, 35, 40, 0.9f, 0.9f, 0 }, { 0, 35, 41, 0.9f, 0.9f, 0 }, { 0, 35, 45, 0.9f, 0.9f, 0 }, { 0, 38, 36, 0.9f, 0.55f, 0 },
  { 0, 38, 40, 0.9f, 0.55f, 0 }, { 0, 38, 41, 0.9f, 0.55f, 0 }, { 0, 38, 45, 0.9f, 0.55f, 0 }, { 0, 45, 36, 0.9f, 0.45f, 5 }, { 0, 45, 40, 0.9f, 0.45f, 5 }, { 0, 45, 43, 0.9f, 0.45f, 5 }, { 0, 45, 47, 0.9f, 0.45f, 5 },
  { 1, 0, 21, 0.8f, 0.9f, 0 }, { 1, 4, 21, 0.8f, 0.9f, 0 }, { 1, 8, 21, 0.8f, 0.9f, 0 }, { 1, 12, 21, 0.8f, 0.9f, 0 }, { 2, 0, 36, 32, 0.8f, 0 }, { 3, 2, 36, 0.4f, 0.8f, 0 }, { 3, 5, 36, 0.4f, 0.35f, 6 }, { 3, 6, 36, 0.4f, 0.7f, 0 },
  { 3, 9, 36, 0.4f, 0.3f, 5 }, { 3, 10, 36, 0.4f, 0.8f, 0 }, { 3, 13, 36, 0.4f, 0.4f, 7 }, { 4, 0, 9, 2.5f, 0.9f, 0 }, { 4, 6, 9, 1.5f, 0.7f, 0 }, { 4, 14, 12, 1.5f, 0.7f, 7 }, { 4, 16, 9, 3, 0.9f, 0 }, { 4, 22, 7, 2, 0.7f, 0 },
  { 4, 27, 2, 3.5f, 0.8f, 0 }, { -2, 0, 0, 0, 0, 0 } };
// MORE PIECES: one thing held for a long time, and others with lengths that do not fit, so that they meet in a new place every time. Made by a script, and the numbers after SOUND_OF_PART are places in kPresets.
// A minor, 74 BPM
static const PartSetting kClayLogAndSub[] = {
  { 0, SOUND_OF_PART, 139 }, { 0, VOICE_COUNT, 4 }, { 0, PART_LEVEL, 1 }, { 0, SOUND_LEVEL, -0.154f }, { 1, SOUND_OF_PART, 141 }, { 1, VOICE_COUNT, 4 }, { 1, AMP_FX, .2f }, { 1, PART_LEVEL, 1 }, { 1, SOUND_LEVEL, -0.140f },
  { 2, SOUND_OF_PART, 138 }, { 2, VOICE_COUNT, 1 }, { 2, PART_LEVEL, 1 }, { 2, SOUND_LEVEL, -0.373f }, { 3, SOUND_OF_PART, 137 }, { 3, VOICE_COUNT, 5 }, { 3, AMP_FX, .1f }, { 3, PART_LEVEL, 1 }, { 3, SOUND_LEVEL, 0.007f },
  { 0, SEQ_TEMPO, 74 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kClayLogAndSubNotes[] = {
  { -1, 0, 15, 7, 0, 0 }, { -1, 1, 22, 7, 0, 0 }, { -1, 2, 32, 7, 0, 0 }, { -1, 3, 46, 4, 0, 0 }, { 0, 0, 21, 1, 0.95f, 0 }, { 0, 4, 28, 1, 0.45f, 0 }, { 0, 6, 24, 1, 0.7f, 0 }, { 0, 9, 21, 1, 0.6f, 0 }, { 0, 11, 31, 1, 0.4f, 0 },
  { 0, 13, 26, 1, 0.65f, 6 }, { 1, 2, 33, 1, 0.7f, 0 }, { 1, 5, 28, 1, 0.4f, 0 }, { 1, 10, 36, 1, 0.6f, 0 }, { 1, 13, 26, 1, 0.5f, 0 }, { 1, 18, 31, 1, 0.75f, 0 }, { 1, 20, 33, 1, 0.35f, 6 }, { 2, 0, 21, 2, 0.95f, 0 },
  { 2, 7, 21, 1, 0.5f, 0 }, { 2, 14, 24, 2, 0.8f, 0 }, { 2, 19, 16, 2, 0.9f, 0 }, { 2, 27, 19, 1, 0.7f, 0 }, { 3, 5, 40, 4, 0.5f, 0 }, { 3, 7, 35, 4, 0.4f, 0 }, { 3, 19, 36, 4, 0.5f, 0 }, { 3, 24, 31, 4, 0.4f, 0 },
  { 3, 36, 38, 4, 0.5f, 0 }, { -2, 0, 0, 0, 0, 0 } };
// A minor, 58 BPM
static const PartSetting kWavesCellosFeltPiano[] = {
  { 0, SOUND_OF_PART, 146 }, { 0, VOICE_COUNT, 1 }, { 0, PART_LEVEL, 1 }, { 0, SOUND_LEVEL, 0.207f }, { 1, SOUND_OF_PART, 137 }, { 1, VOICE_COUNT, 6 }, { 1, AMP_FX, .1f }, { 1, PART_LEVEL, 1 }, { 1, SOUND_LEVEL, 0.240f },
  { 2, SOUND_OF_PART, 138 }, { 2, VOICE_COUNT, 1 }, { 2, PART_LEVEL, 1 }, { 2, SOUND_LEVEL, -0.273f }, { 3, SOUND_OF_PART, 141 }, { 3, VOICE_COUNT, 3 }, { 3, AMP_FX, 0 }, { 3, PART_LEVEL, 1 }, { 3, SOUND_LEVEL, 0.207f },
  { 0, SEQ_TEMPO, 58 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kWavesCellosFeltPianoNotes[] = {
  { -1, 0, 64, 4, 0, 0 }, { -1, 1, 58, 4, 0, 0 }, { -1, 2, 48, 4, 0, 0 }, { -1, 3, 22, 7, 0, 0 }, { 0, 0, 33, 46, 0.8f, 0 }, { 0, 49, 28, 14, 0.75f, 0 }, { 1, 7, 45, 5, 0.45f, 0 }, { 1, 8, 40, 5, 0.35f, 0 },
  { 1, 20, 48, 5, 0.5f, 0 }, { 1, 23, 47, 5, 0.35f, 0 }, { 1, 37, 43, 5, 0.5f, 0 }, { 1, 39, 38, 5, 0.35f, 0 }, { 1, 52, 52, 5, 0.45f, 0 }, { 2, 12, 9, 4, 0.8f, 0 }, { 2, 26, 5, 4, 0.75f, 0 }, { 2, 41, 14, 3, 0.8f, 0 },
  { 3, 3, 28, 1, 0.4f, 0 }, { 3, 4, 28, 1, 0.25f, 0 }, { 3, 15, 33, 1, 0.45f, 6 }, { -2, 0, 0, 0, 0, 0 } };
// A minor, 118 BPM
static const PartSetting kDubRainAndIron[] = {
  { 0, SOUND_OF_PART, 128 }, { 0, VOICE_COUNT, 6 }, { 0, PART_LEVEL, 1 }, { 0, SOUND_LEVEL, 0.213f }, { 1, OSC_A_MODEL, 13 }, { 1, OSC_A_HARMONICS, .3f }, { 1, OSC_A_TIMBRE, .3f }, { 1, OSC_A_MORPH, .45f }, { 1, OSC_A_DRIFT, 0 },
  { 1, MUL_A, 1 }, { 1, FILTER_FREQ, .55f }, { 1, FILTER_ENV, 0 }, { 1, ENV1_TIME1, 0 }, { 1, ENV1_TIME3, 1 }, { 1, ENV1_TIME4, .5f }, { 1, AMP_SPREAD, 0 }, { 1, AMP_FX, .05f }, { 1, VOICE_MODE, 2 }, { 1, VOICE_COUNT, 1 },
  { 1, PART_LEVEL, 1 }, { 1, SOUND_LEVEL, -0.033f }, { 2, OSC_A_MODEL, 1 }, { 2, OSC_A_HARMONICS, 0 }, { 2, OSC_A_TIMBRE, .06f }, { 2, OSC_A_MORPH, 0 }, { 2, MUL_A, 1 }, { 2, FILTER_FREQ, .4f }, { 2, FILTER_ENV, 0 },
  { 2, ENV1_TIME1, .15f }, { 2, ENV1_TIME3, .9f }, { 2, ENV1_TIME4, .5f }, { 2, VOICE_MODE, 2 }, { 2, VOICE_GLIDE, .1f }, { 2, VOICE_COUNT, 1 }, { 2, AMP_SPREAD, 0 }, { 2, AMP_FX, 0 }, { 2, PART_LEVEL, 1 },
  { 2, SOUND_LEVEL, -0.680f }, { 3, SOUND_OF_PART, 143 }, { 3, VOICE_COUNT, 3 }, { 3, AMP_FX, .5f }, { 3, PART_LEVEL, 1 }, { 3, SOUND_LEVEL, -0.180f }, { 4, SOUND_OF_PART, 125 }, { 4, VOICE_COUNT, 3 }, { 4, AMP_FX, .6f },
  { 4, ENV1_TIME4, .6f }, { 4, PART_LEVEL, 1 }, { 4, SOUND_LEVEL, 0.367f }, { 0, SEQ_TEMPO, 118 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kDubRainAndIronNotes[] = {
  { -1, 0, 48, 7, 0, 0 }, { -1, 1, 16, 7, 0, 0 }, { -1, 2, 48, 7, 0, 0 }, { -1, 3, 50, 4, 0, 0 }, { -1, 4, 22, 4, 0, 0 }, { 0, 3, 33, 0.9f, 0.9f, 0 }, { 0, 6, 33, 0.9f, 0.5f, 0 }, { 0, 19, 33, 0.9f, 0.85f, 0 },
  { 0, 26, 33, 0.9f, 0.45f, 6 }, { 0, 35, 26, 0.9f, 0.9f, 0 }, { 0, 38, 26, 0.9f, 0.5f, 0 }, { 0, 45, 33, 0.9f, 0.4f, 5 }, { 1, 0, 9, 0.8f, 0.9f, 0 }, { 1, 4, 9, 0.8f, 0.85f, 0 }, { 1, 8, 9, 0.8f, 0.9f, 0 },
  { 1, 12, 9, 0.8f, 0.85f, 0 }, { 2, 0, 9, 2.5f, 0.9f, 0 }, { 2, 6, 9, 1.5f, 0.7f, 0 }, { 2, 14, 12, 1.5f, 0.7f, 7 }, { 2, 16, 9, 3, 0.9f, 0 }, { 2, 27, 4, 2, 0.7f, 0 }, { 2, 32, 2, 5, 0.9f, 0 }, { 2, 45, 7, 2, 0.7f, 0 },
  { 3, 6, 21, 4, 0.6f, 0 }, { 3, 23, 28, 4, 0.5f, 0 }, { 3, 37, 26, 4, 0.55f, 0 }, { 4, 4, 52, 1, 0.7f, 0 }, { 4, 15, 57, 1, 0.5f, 0 }, { -2, 0, 0, 0, 0, 0 } };
// G major, 63 BPM
static const PartSetting kSlideGuitarUbermodBow[] = {
  { 0, SOUND_OF_PART, 122 }, { 0, VOICE_COUNT, 6 }, { 0, PART_LEVEL, 1 }, { 0, SOUND_LEVEL, 0.373f }, { 1, OSC_A_RADIO, 1 }, { 1, OSC_A_HARMONICS, STATION(D_SLIDE_GUITAR) }, { 1, OSC_A_TIMBRE, 0 }, { 1, OSC_A_MORPH, .5f },
  { 1, OSC_A_PLAYS, PLAYS_LOOP }, { 1, MUL_A, 1 }, { 1, FILTER_FREQ, .9f }, { 1, FILTER_ENV, 0 }, { 1, ENV1_TIME1, .45f }, { 1, ENV1_TIME3, 1 }, { 1, ENV1_TIME4, .8f }, { 1, AMP_VEL, 0 }, { 1, AMP_SPREAD, 0 }, { 1, AMP_FX, .5f },
  { 1, VOICE_MODE, 2 }, { 1, VOICE_COUNT, 1 }, { 1, OSC_A_TUNE, -12 }, { 1, VFX_TYPE, VFX_VIBE }, { 1, VFX_AMOUNT, .7f }, { 1, VFX_MOVE, .35f }, { 1, AMP_FX, .6f }, { 1, PART_LEVEL, 1 }, { 1, SOUND_LEVEL, -0.020f },
  { 2, SOUND_OF_PART, 44 }, { 2, VOICE_MODE, 0 }, { 2, VOICE_COUNT, 5 }, { 2, ENV1_TIME1, .78f }, { 2, AMP_FX, .25f }, { 2, PART_LEVEL, 1 }, { 2, SOUND_LEVEL, 0.313f }, { 3, SOUND_OF_PART, 140 }, { 3, VOICE_COUNT, 4 },
  { 3, AMP_FX, .15f }, { 3, PART_LEVEL, 1 }, { 3, SOUND_LEVEL, 0.413f }, { 0, SEQ_TEMPO, 63 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kSlideGuitarUbermodBowNotes[] = {
  { -1, 0, 48, 4, 0, 0 }, { -1, 1, 40, 2, 0, 0 }, { -1, 2, 64, 4, 0, 0 }, { -1, 3, 17, 4, 0, 0 }, { 0, 0, 19, 7, 0.5f, 0 }, { 0, 2, 38, 5, 0.42f, 0 }, { 0, 5, 47, 5, 0.35f, 0 }, { 0, 12, 28, 7, 0.48f, 0 }, { 0, 14, 43, 5, 0.4f, 0 },
  { 0, 19, 50, 4, 0.3f, 0 }, { 0, 24, 24, 7, 0.48f, 0 }, { 0, 27, 40, 5, 0.4f, 0 }, { 0, 30, 47, 5, 0.35f, 0 }, { 0, 36, 26, 7, 0.48f, 0 }, { 0, 39, 45, 5, 0.38f, 0 }, { 0, 43, 42, 4, 0.3f, 0 }, { 1, 3, 36, 30, 0.8f, 0 },
  { 2, 0, 7, 15, 0.6f, 0 }, { 2, 0, 14, 15, 0.6f, 0 }, { 2, 16, 16, 15, 0.6f, 0 }, { 2, 32, 12, 15, 0.65f, 0 }, { 2, 48, 14, 14, 0.6f, 0 }, { 3, 0, 19, 1, 0.7f, 0 }, { 3, 4, 26, 1, 0.5f, 0 }, { 3, 7, 23, 1, 0.6f, 0 },
  { 3, 11, 28, 1, 0.45f, 0 }, { 3, 14, 26, 1, 0.5f, 0 }, { -2, 0, 0, 0, 0, 0 } };
// A minor, 112 BPM
static const PartSetting kPulseFmBassAndClicks[] = {
  { 0, SOUND_OF_PART, 142 }, { 0, VOICE_COUNT, 2 }, { 0, PART_LEVEL, 1 }, { 0, SOUND_LEVEL, -0.400f }, { 1, SOUND_OF_PART, 131 }, { 1, OSC_A_RADIO, 1 }, { 1, OSC_A_DIAL, 0 }, { 1, VOICE_COUNT, 3 }, { 1, AMP_FX, .15f },
  { 1, PART_LEVEL, 1 }, { 1, SOUND_LEVEL, -0.073f }, { 2, SOUND_OF_PART, 101 }, { 2, VOICE_COUNT, 1 }, { 2, PART_LEVEL, 1 }, { 2, SOUND_LEVEL, 0.100f }, { 3, OSC_A_MODEL, 13 }, { 3, OSC_A_HARMONICS, .3f }, { 3, OSC_A_TIMBRE, .3f },
  { 3, OSC_A_MORPH, .45f }, { 3, OSC_A_DRIFT, 0 }, { 3, MUL_A, 1 }, { 3, FILTER_FREQ, .55f }, { 3, FILTER_ENV, 0 }, { 3, ENV1_TIME1, 0 }, { 3, ENV1_TIME3, 1 }, { 3, ENV1_TIME4, .5f }, { 3, AMP_SPREAD, 0 }, { 3, AMP_FX, .05f },
  { 3, VOICE_MODE, 2 }, { 3, VOICE_COUNT, 1 }, { 3, PART_LEVEL, 1 }, { 3, SOUND_LEVEL, -0.140f }, { 0, SEQ_TEMPO, 112 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kPulseFmBassAndClicksNotes[] = {
  { -1, 0, 48, 7, 0, 0 }, { -1, 1, 24, 7, 0, 0 }, { -1, 2, 13, 7, 0, 0 }, { -1, 3, 16, 7, 0, 0 }, { 0, 0, 21, 20, 0.8f, 0 }, { 0, 24, 16, 14, 0.8f, 0 }, { 0, 40, 19, 7, 0.7f, 0 }, { 1, 0, 9, 1.5f, 0.9f, 0 },
  { 1, 5, 9, 0.8f, 0.5f, 0 }, { 1, 9, 16, 1, 0.7f, 0 }, { 1, 12, 9, 1, 0.85f, 0 }, { 1, 17, 12, 1, 0.6f, 0 }, { 1, 21, 7, 1.5f, 0.8f, 0 }, { 2, 0, 36, 0.5f, 0.8f, 0 }, { 2, 4, 43, 0.5f, 0.45f, 0 }, { 2, 7, 48, 0.5f, 0.35f, 6 },
  { 2, 10, 41, 0.5f, 0.6f, 0 }, { 3, 0, 9, 0.8f, 0.9f, 0 }, { 3, 8, 9, 0.8f, 0.8f, 0 }, { 3, 14, 9, 0.8f, 0.4f, 6 }, { -2, 0, 0, 0, 0, 0 } };
// A minor, 82 BPM
static const PartSetting kRainOnLeavesAndAClayPot[] = {
  { 0, SOUND_OF_PART, 139 }, { 0, VOICE_COUNT, 3 }, { 0, PART_LEVEL, 1 }, { 0, SOUND_LEVEL, -0.067f }, { 1, OSC_A_RADIO, 2 }, { 1, OSC_A_HARMONICS, STATION(D_LEAVES) }, { 1, OSC_A_TIMBRE, 0 }, { 1, OSC_A_MORPH, .5f },
  { 1, OSC_A_PLAYS, PLAYS_LOOP }, { 1, MUL_A, 1 }, { 1, FILTER_FREQ, .9f }, { 1, FILTER_ENV, 0 }, { 1, ENV1_TIME1, .45f }, { 1, ENV1_TIME3, 1 }, { 1, ENV1_TIME4, .8f }, { 1, AMP_VEL, 0 }, { 1, AMP_SPREAD, 0 }, { 1, AMP_FX, .5f },
  { 1, VOICE_MODE, 2 }, { 1, VOICE_COUNT, 1 }, { 1, AMP_FX, 0 }, { 1, VOICE_COUNT, 1 }, { 1, FILTER_FREQ, .8f }, { 1, PART_LEVEL, 1 }, { 1, SOUND_LEVEL, -0.107f }, { 2, SOUND_OF_PART, 140 }, { 2, VOICE_COUNT, 4 }, { 2, AMP_FX, .2f },
  { 2, PART_LEVEL, 1 }, { 2, SOUND_LEVEL, 0.253f }, { 3, SOUND_OF_PART, 150 }, { 3, VOICE_COUNT, 3 }, { 3, OSC_A_RADIO, 1 }, { 3, PART_LEVEL, 1 }, { 3, SOUND_LEVEL, 0.207f }, { 0, SEQ_TEMPO, 82 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kRainOnLeavesAndAClayPotNotes[] = {
  { -1, 0, 22, 7, 0, 0 }, { -1, 1, 64, 4, 0, 0 }, { -1, 2, 13, 7, 0, 0 }, { -1, 3, 64, 4, 0, 0 }, { 0, 0, 21, 1, 0.9f, 0 }, { 0, 7, 31, 1, 0.45f, 0 }, { 0, 9, 28, 1, 0.65f, 0 }, { 0, 16, 24, 1, 0.75f, 0 }, { 0, 19, 26, 1, 0.4f, 6 },
  { 1, 0, 36, 63, 0.8f, 0 }, { 2, 2, 33, 1, 0.7f, 0 }, { 2, 5, 36, 1, 0.45f, 0 }, { 2, 8, 28, 1, 0.6f, 0 }, { 2, 11, 35, 1, 0.4f, 0 }, { 3, 8, 33, 18, 0.7f, 0 }, { 3, 8, 40, 18, 0.7f, 0 }, { 3, 38, 29, 18, 0.7f, 0 },
  { 3, 38, 36, 18, 0.7f, 0 }, { -2, 0, 0, 0, 0, 0 } };
// A minor, 58 BPM
static const PartSetting kTheRavenAndADarkPiano[] = {
  { 0, SOUND_OF_PART, 108 }, { 0, VOICE_COUNT, 1 }, { 0, PART_LEVEL, 1 }, { 0, SOUND_LEVEL, 0.240f }, { 1, SOUND_OF_PART, 118 }, { 1, VOICE_COUNT, 5 }, { 1, MUL_B_MOD, .35f }, { 1, PART_LEVEL, 1 }, { 1, SOUND_LEVEL, 0.220f },
  { 2, SOUND_OF_PART, 115 }, { 2, VOICE_COUNT, 1 }, { 2, VOICE_MODE, 2 }, { 2, AMP_FX, .4f }, { 2, ENV1_TIME1, .75f }, { 2, PART_LEVEL, 1 }, { 2, SOUND_LEVEL, -0.413f }, { 0, SEQ_TEMPO, 58 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kTheRavenAndADarkPianoNotes[] = {
  { -1, 0, 64, 4, 0, 0 }, { -1, 1, 52, 4, 0, 0 }, { -1, 2, 64, 4, 0, 0 }, { 0, 0, 33, 62, 0.8f, 0 }, { 1, 1, 21, 6, 0.5f, 0 }, { 1, 4, 40, 5, 0.4f, 0 }, { 1, 6, 36, 5, 0.35f, 0 }, { 1, 14, 17, 6, 0.5f, 0 }, { 1, 17, 36, 5, 0.4f, 0 },
  { 1, 20, 45, 5, 0.35f, 0 }, { 1, 27, 26, 6, 0.5f, 0 }, { 1, 30, 41, 5, 0.38f, 0 }, { 1, 33, 40, 4, 0.3f, 0 }, { 1, 40, 16, 6, 0.5f, 0 }, { 1, 43, 35, 5, 0.38f, 0 }, { 1, 46, 43, 4, 0.34f, 0 }, { 2, 18, 21, 12, 0.8f, 0 },
  { 2, 46, 16, 13, 0.9f, 0 }, { -2, 0, 0, 0, 0, 0 } };
// E minor, 50 BPM
static const PartSetting kSeaOrganIronBow[] = {
  { 0, SOUND_OF_PART, 144 }, { 0, VOICE_COUNT, 1 }, { 0, PART_LEVEL, 1 }, { 0, SOUND_LEVEL, -0.307f }, { 1, SOUND_OF_PART, 143 }, { 1, VOICE_COUNT, 3 }, { 1, AMP_FX, .2f }, { 1, PART_LEVEL, 1 }, { 1, SOUND_LEVEL, -0.053f },
  { 2, SOUND_OF_PART, 115 }, { 2, VOICE_COUNT, 2 }, { 2, VOICE_MODE, 0 }, { 2, AMP_FX, .4f }, { 2, ENV1_TIME1, .76f }, { 2, PART_LEVEL, 1 }, { 2, SOUND_LEVEL, -0.733f }, { 3, SOUND_OF_PART, 119 }, { 3, VOICE_COUNT, 5 },
  { 3, AMP_FX, .5f }, { 3, PART_LEVEL, 1 }, { 3, SOUND_LEVEL, 0.207f }, { 0, SEQ_TEMPO, 50 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kSeaOrganIronBowNotes[] = {
  { -1, 0, 64, 4, 0, 0 }, { -1, 1, 46, 4, 0, 0 }, { -1, 2, 64, 4, 0, 0 }, { -1, 3, 42, 4, 0, 0 }, { 0, 0, 28, 62, 0.8f, 0 }, { 1, 5, 28, 5, 0.6f, 0 }, { 1, 22, 23, 5, 0.5f, 0 }, { 1, 30, 26, 5, 0.4f, 0 }, { 1, 41, 16, 5, 0.65f, 0 },
  { 2, 16, 16, 13, 0.8f, 0 }, { 2, 40, 11, 14, 0.85f, 0 }, { 3, 6, 47, 6, 0.45f, 0 }, { 3, 9, 42, 5, 0.35f, 0 }, { 3, 21, 43, 6, 0.45f, 0 }, { 3, 25, 50, 5, 0.3f, 0 }, { 3, 34, 52, 6, 0.4f, 0 }, { -2, 0, 0, 0, 0, 0 } };
// A minor, 66 BPM
static const PartSetting kLullabyOnATapeLoop[] = {
  { 0, SOUND_OF_PART, 120 }, { 0, VOICE_COUNT, 6 }, { 0, PART_LEVEL, 1 }, { 0, SOUND_LEVEL, 0.193f }, { 1, OSC_A_RADIO, 1 }, { 1, OSC_A_HARMONICS, STATION(D_LULLABY) }, { 1, OSC_A_TIMBRE, 0 }, { 1, OSC_A_MORPH, .5f },
  { 1, OSC_A_PLAYS, PLAYS_LOOP }, { 1, MUL_A, 1 }, { 1, FILTER_FREQ, .9f }, { 1, FILTER_ENV, 0 }, { 1, ENV1_TIME1, .45f }, { 1, ENV1_TIME3, 1 }, { 1, ENV1_TIME4, .8f }, { 1, AMP_VEL, 0 }, { 1, AMP_SPREAD, 0 }, { 1, AMP_FX, .5f },
  { 1, VOICE_MODE, 2 }, { 1, VOICE_COUNT, 1 }, { 1, FILTER_FREQ, .75f }, { 1, AMP_FX, .6f }, { 1, PART_LEVEL, 1 }, { 1, SOUND_LEVEL, -0.166f }, { 2, SOUND_OF_PART, 44 }, { 2, VOICE_MODE, 0 }, { 2, VOICE_COUNT, 4 },
  { 2, ENV1_TIME1, .8f }, { 2, AMP_FX, .3f }, { 2, PART_LEVEL, 1 }, { 2, SOUND_LEVEL, 0.121f }, { 3, SOUND_OF_PART, 133 }, { 3, VOICE_COUNT, 5 }, { 3, AMP_FX, .4f }, { 3, PART_LEVEL, 1 }, { 3, SOUND_LEVEL, 0.327f },
  { 0, SEQ_TEMPO, 66 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kLullabyOnATapeLoopNotes[] = {
  { -1, 0, 44, 4, 0, 0 }, { -1, 1, 64, 4, 0, 0 }, { -1, 2, 64, 4, 0, 0 }, { -1, 3, 27, 7, 0, 0 }, { 0, 0, 21, 7, 0.5f, 0 }, { 0, 1, 40, 5, 0.4f, 0 }, { 0, 3, 48, 5, 0.35f, 0 }, { 0, 9, 47, 4, 0.3f, 0 }, { 0, 14, 17, 7, 0.5f, 0 },
  { 0, 15, 45, 5, 0.38f, 0 }, { 0, 18, 52, 5, 0.3f, 0 }, { 0, 25, 24, 7, 0.45f, 0 }, { 0, 27, 43, 5, 0.38f, 0 }, { 0, 31, 50, 5, 0.32f, 0 }, { 0, 36, 16, 6, 0.45f, 0 }, { 0, 38, 47, 5, 0.34f, 0 }, { 1, 10, 36, 50, 0.8f, 0 },
  { 2, 0, 9, 14, 0.6f, 0 }, { 2, 0, 16, 14, 0.6f, 0 }, { 2, 16, 5, 14, 0.65f, 0 }, { 2, 16, 12, 14, 0.65f, 0 }, { 2, 32, 14, 14, 0.6f, 0 }, { 2, 32, 21, 14, 0.6f, 0 }, { 2, 48, 4, 13, 0.65f, 0 }, { 2, 48, 11, 13, 0.65f, 0 },
  { 3, 0, 45, 0.5f, 0.6f, 0 }, { 3, 3, 52, 0.5f, 0.35f, 0 }, { 3, 7, 48, 0.5f, 0.45f, 0 }, { 3, 12, 43, 0.5f, 0.55f, 0 }, { 3, 14, 52, 0.5f, 0.3f, 6 }, { 3, 20, 50, 0.5f, 0.4f, 0 }, { -2, 0, 0, 0, 0, 0 } };
// G major, E minor, 60 BPM
static const PartSetting kWindHarpAndMusicBox[] = {
  { 0, SOUND_OF_PART, 111 }, { 0, VOICE_COUNT, 1 }, { 0, PART_LEVEL, 1 }, { 0, SOUND_LEVEL, 0.453f }, { 1, SOUND_OF_PART, 121 }, { 1, MUL_B, .3f }, { 1, VOICE_COUNT, 6 }, { 1, AMP_FX, .5f }, { 1, PART_LEVEL, 1 },
  { 1, SOUND_LEVEL, -0.367f }, { 2, SOUND_OF_PART, 44 }, { 2, VOICE_MODE, 0 }, { 2, VOICE_COUNT, 4 }, { 2, ENV1_TIME1, .82f }, { 2, AMP_FX, .4f }, { 2, PART_LEVEL, 1 }, { 2, SOUND_LEVEL, 0.127f }, { 3, SOUND_OF_PART, 133 },
  { 3, VOICE_COUNT, 5 }, { 3, AMP_FX, .35f }, { 3, PART_LEVEL, 1 }, { 3, SOUND_LEVEL, 0.067f }, { 0, SEQ_TEMPO, 60 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kWindHarpAndMusicBoxNotes[] = {
  { -1, 0, 64, 4, 0, 0 }, { -1, 1, 56, 7, 0, 0 }, { -1, 2, 64, 4, 0, 0 }, { -1, 3, 22, 7, 0, 0 }, { 0, 0, 28, 62, 0.8f, 0 }, { 1, 0, 47, 2, 0.39f, 0 }, { 1, 1, 45, 2, 0.38f, 0 }, { 1, 2, 52, 2, 0.26f, 0 }, { 1, 4, 45, 2, 0.44f, 0 },
  { 1, 5, 47, 2, 0.58f, 0 }, { 1, 8, 59, 2, 0.27f, 0 }, { 1, 9, 47, 2, 0.35f, 0 }, { 1, 10, 45, 2, 0.45f, 0 }, { 1, 13, 52, 2, 0.38f, 0 }, { 1, 15, 43, 2, 0.47f, 0 }, { 1, 22, 50, 2, 0.49f, 0 }, { 1, 23, 55, 2, 0.43f, 0 },
  { 1, 26, 45, 2, 0.29f, 0 }, { 1, 29, 62, 2, 0.4f, 0 }, { 1, 31, 55, 2, 0.37f, 0 }, { 1, 32, 62, 2, 0.45f, 0 }, { 1, 38, 52, 2, 0.48f, 0 }, { 1, 41, 59, 2, 0.56f, 0 }, { 1, 42, 62, 2, 0.37f, 0 }, { 1, 45, 52, 2, 0.3f, 0 },
  { 1, 46, 59, 2, 0.57f, 0 }, { 1, 48, 57, 2, 0.44f, 0 }, { 1, 52, 59, 2, 0.6f, 0 }, { 1, 55, 45, 2, 0.31f, 0 }, { 2, 0, 16, 14, 0.6f, 0 }, { 2, 0, 23, 14, 0.6f, 0 }, { 2, 16, 12, 14, 0.65f, 0 }, { 2, 16, 19, 14, 0.65f, 0 },
  { 2, 32, 7, 14, 0.65f, 0 }, { 2, 32, 14, 14, 0.65f, 0 }, { 2, 48, 9, 13, 0.6f, 0 }, { 2, 48, 16, 13, 0.6f, 0 }, { 3, 0, 28, 0.5f, 0.8f, 0 }, { 3, 3, 35, 0.5f, 0.4f, 0 }, { 3, 5, 40, 0.5f, 0.5f, 0 }, { 3, 8, 31, 0.5f, 0.7f, 0 },
  { 3, 11, 38, 0.5f, 0.45f, 0 }, { 3, 14, 35, 0.5f, 0.6f, 6 }, { 3, 17, 33, 0.5f, 0.5f, 0 }, { 3, 20, 43, 0.5f, 0.35f, 0 }, { -2, 0, 0, 0, 0, 0 } };
// A minor, 124 BPM
static const PartSetting kVinylPulseLowBow[] = {
  { 0, SOUND_OF_PART, 77 }, { 0, VOICE_COUNT, 1 }, { 0, AMP_FX, .15f }, { 0, PART_LEVEL, 1 }, { 0, SOUND_LEVEL, 0.033f }, { 1, SOUND_OF_PART, 100 }, { 1, VOICE_COUNT, 3 }, { 1, PART_LEVEL, 1 }, { 1, SOUND_LEVEL, -0.373f },
  { 2, OSC_A_MODEL, 13 }, { 2, OSC_A_HARMONICS, .3f }, { 2, OSC_A_TIMBRE, .3f }, { 2, OSC_A_MORPH, .45f }, { 2, OSC_A_DRIFT, 0 }, { 2, MUL_A, 1 }, { 2, FILTER_FREQ, .55f }, { 2, FILTER_ENV, 0 }, { 2, ENV1_TIME1, 0 },
  { 2, ENV1_TIME3, 1 }, { 2, ENV1_TIME4, .5f }, { 2, AMP_SPREAD, 0 }, { 2, AMP_FX, .05f }, { 2, VOICE_MODE, 2 }, { 2, VOICE_COUNT, 1 }, { 2, FILTER_FREQ, .45f }, { 2, PART_LEVEL, 1 }, { 2, SOUND_LEVEL, -0.060f },
  { 3, SOUND_OF_PART, 84 }, { 3, VOICE_COUNT, 4 }, { 3, AMP_FX, .35f }, { 3, PART_LEVEL, 1 }, { 3, SOUND_LEVEL, -0.787f }, { 4, SOUND_OF_PART, 46 }, { 4, VOICE_COUNT, 5 }, { 4, ENV1_TIME4, .8f }, { 4, AMP_FX, .6f },
  { 4, PART_LEVEL, 1 }, { 4, SOUND_LEVEL, -0.227f }, { 0, SEQ_TEMPO, 124 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kVinylPulseLowBowNotes[] = {
  { -1, 0, 64, 2, 0, 0 }, { -1, 1, 64, 2, 0, 0 }, { -1, 2, 32, 7, 0, 0 }, { -1, 3, 11, 7, 0, 0 }, { -1, 4, 50, 4, 0, 0 }, { 0, 0, 33, 62, 0.8f, 0 }, { 1, 12, 21, 10, 0.8f, 0 }, { 1, 28, 17, 11, 0.85f, 0 }, { 1, 44, 14, 10, 0.8f, 0 },
  { 2, 0, 9, 0.8f, 0.9f, 0 }, { 2, 10, 9, 0.8f, 0.55f, 0 }, { 2, 16, 9, 0.8f, 0.85f, 0 }, { 2, 23, 9, 0.8f, 0.4f, 6 }, { 3, 2, 52, 0.5f, 0.7f, 0 }, { 3, 5, 57, 0.5f, 0.35f, 0 }, { 3, 8, 47, 0.5f, 0.5f, 6 }, { 4, 7, 40, 6, 0.5f, 0 },
  { 4, 9, 36, 6, 0.35f, 0 }, { 4, 23, 47, 6, 0.45f, 0 }, { 4, 25, 43, 5, 0.35f, 0 }, { 4, 38, 45, 6, 0.5f, 0 }, { 4, 41, 52, 5, 0.3f, 0 }, { -2, 0, 0, 0, 0, 0 } };
// F major, A minor, 96 BPM
static const PartSetting kShortwavePlateMutedString[] = {
  { 0, SOUND_OF_PART, 143 }, { 0, VOICE_COUNT, 4 }, { 0, PART_LEVEL, 1 }, { 0, SOUND_LEVEL, -0.073f }, { 1, SOUND_OF_PART, 112 }, { 1, VOICE_COUNT, 2 }, { 1, AMP_FX, .1f }, { 1, PART_LEVEL, 1 }, { 1, SOUND_LEVEL, -1.000f },
  { 2, SOUND_OF_PART, 140 }, { 2, VOICE_COUNT, 4 }, { 2, AMP_FX, .1f }, { 2, PART_LEVEL, 1 }, { 2, SOUND_LEVEL, 0.233f }, { 3, OSC_A_MODEL, 13 }, { 3, OSC_A_HARMONICS, .3f }, { 3, OSC_A_TIMBRE, .3f }, { 3, OSC_A_MORPH, .45f },
  { 3, OSC_A_DRIFT, 0 }, { 3, MUL_A, 1 }, { 3, FILTER_FREQ, .55f }, { 3, FILTER_ENV, 0 }, { 3, ENV1_TIME1, 0 }, { 3, ENV1_TIME3, 1 }, { 3, ENV1_TIME4, .5f }, { 3, AMP_SPREAD, 0 }, { 3, AMP_FX, .05f }, { 3, VOICE_MODE, 2 },
  { 3, VOICE_COUNT, 1 }, { 3, PART_LEVEL, 1 }, { 3, SOUND_LEVEL, -0.040f }, { 0, SEQ_TEMPO, 96 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kShortwavePlateMutedStringNotes[] = {
  { -1, 0, 26, 4, 0, 0 }, { -1, 1, 40, 2, 0, 0 }, { -1, 2, 11, 7, 0, 0 }, { -1, 3, 16, 7, 0, 0 }, { 0, 0, 17, 4, 0.8f, 0 }, { 0, 7, 24, 4, 0.5f, 0 }, { 0, 13, 21, 4, 0.7f, 0 }, { 0, 20, 28, 4, 0.5f, 0 }, { 1, 2, 29, 14, 0.7f, 0 },
  { 1, 2, 36, 14, 0.7f, 0 }, { 1, 22, 29, 14, 0.7f, 0 }, { 1, 22, 33, 14, 0.7f, 0 }, { 2, 0, 29, 0.8f, 0.8f, 0 }, { 2, 3, 24, 0.8f, 0.5f, 0 }, { 2, 5, 33, 0.8f, 0.6f, 0 }, { 2, 8, 31, 0.8f, 0.5f, 0 }, { 3, 0, 5, 0.8f, 0.8f, 0 },
  { 3, 6, 5, 0.8f, 0.45f, 0 }, { 3, 11, 5, 0.8f, 0.6f, 0 }, { -2, 0, 0, 0, 0, 0 } };
// A minor, 88 BPM
static const PartSetting kRubberPaperStringMachine[] = {
  { 0, SOUND_OF_PART, 124 }, { 0, VOICE_COUNT, 4 }, { 0, AMP_FX, .5f }, { 0, PART_LEVEL, 1 }, { 0, SOUND_LEVEL, -0.133f }, { 1, SOUND_OF_PART, 127 }, { 1, VOICE_COUNT, 1 }, { 1, PART_LEVEL, 1 }, { 1, SOUND_LEVEL, -0.620f },
  { 2, SOUND_OF_PART, 136 }, { 2, VOICE_COUNT, 4 }, { 2, AMP_FX, .25f }, { 2, ENV1_TIME1, .6f }, { 2, PART_LEVEL, 1 }, { 2, SOUND_LEVEL, -0.420f }, { 3, SOUND_OF_PART, 126 }, { 3, VOICE_COUNT, 3 }, { 3, MUL_A, .5f },
  { 3, PART_LEVEL, 1 }, { 3, SOUND_LEVEL, -0.687f }, { 4, SOUND_OF_PART, 125 }, { 4, VOICE_COUNT, 3 }, { 4, AMP_FX, .4f }, { 4, PART_LEVEL, 1 }, { 4, SOUND_LEVEL, -0.400f }, { 0, SEQ_TEMPO, 88 }, { 0, SEQ_PLAY, 1 }, { -1, 0, 0 } };
static const PatternNote kRubberPaperStringMachineNotes[] = {
  { -1, 0, 13, 7, 0, 0 }, { -1, 1, 22, 7, 0, 0 }, { -1, 2, 64, 4, 0, 0 }, { -1, 3, 38, 4, 0, 0 }, { -1, 4, 17, 7, 0, 0 }, { 0, 0, 21, 0.8f, 0.95f, 0 }, { 0, 3, 28, 0.5f, 0.5f, 0 }, { 0, 4, 33, 0.5f, 0.35f, 6 },
  { 0, 7, 24, 0.8f, 0.8f, 0 }, { 0, 9, 31, 0.5f, 0.45f, 0 }, { 0, 10, 26, 0.6f, 0.7f, 0 }, { 0, 12, 33, 0.4f, 0.4f, 5 }, { 1, 0, 21, 0.8f, 1, 0 }, { 1, 5, 21, 0.5f, 0.5f, 0 }, { 1, 8, 24, 0.8f, 0.85f, 0 },
  { 1, 11, 21, 0.7f, 0.7f, 0 }, { 1, 14, 19, 0.8f, 0.9f, 0 }, { 1, 17, 28, 0.4f, 0.4f, 7 }, { 1, 19, 26, 0.8f, 0.8f, 0 }, { 2, 0, 33, 15, 0.7f, 0 }, { 2, 0, 40, 15, 0.7f, 0 }, { 2, 16, 29, 15, 0.7f, 0 }, { 2, 16, 36, 15, 0.7f, 0 },
  { 2, 32, 26, 15, 0.7f, 0 }, { 2, 32, 33, 15, 0.7f, 0 }, { 2, 48, 28, 15, 0.7f, 0 }, { 2, 48, 31, 15, 0.7f, 0 }, { 3, 2, 40, 9, 0.7f, 0 }, { 3, 15, 45, 8, 0.6f, 0 }, { 3, 27, 35, 9, 0.7f, 0 }, { 4, 6, 60, 1, 0.8f, 0 },
  { 4, 13, 52, 1, 0.5f, 0 }, { -2, 0, 0, 0, 0, 0 } };
// END OF MORE PIECES
static const struct { const char* name; const PartSetting* set; const PatternNote* notes; const char* const* steps; } kSetups[] = { { "Turn to choose", NULL, NULL, NULL }, // MORE
  { "Clay, log and sub", kClayLogAndSub, kClayLogAndSubNotes, NULL },
  { "Waves, cellos, felt piano", kWavesCellosFeltPiano, kWavesCellosFeltPianoNotes, NULL },
  { "Dub, rain and iron", kDubRainAndIron, kDubRainAndIronNotes, NULL },
  { "Slide guitar, MULTITAP, bow", kSlideGuitarUbermodBow, kSlideGuitarUbermodBowNotes, NULL },
  { "Pulse, FM bass and clicks", kPulseFmBassAndClicks, kPulseFmBassAndClicksNotes, NULL },
  { "Rain on leaves and a clay pot", kRainOnLeavesAndAClayPot, kRainOnLeavesAndAClayPotNotes, NULL },
  { "The Raven and a dark piano", kTheRavenAndADarkPiano, kTheRavenAndADarkPianoNotes, NULL },
  { "Sea organ, iron, bow", kSeaOrganIronBow, kSeaOrganIronBowNotes, NULL },
  { "Lullaby on a tape loop", kLullabyOnATapeLoop, kLullabyOnATapeLoopNotes, NULL },
  { "Wind harp and music box", kWindHarpAndMusicBox, kWindHarpAndMusicBoxNotes, NULL },
  { "Vinyl, pulse, low bow", kVinylPulseLowBow, kVinylPulseLowBowNotes, NULL },
  { "Shortwave, plate, muted string", kShortwavePlateMutedString, kShortwavePlateMutedStringNotes, NULL },
  { "Rubber, paper, string machine", kRubberPaperStringMachine, kRubberPaperStringMachineNotes, NULL },
  // END MORE
  { "Keys and drum kit", kKit, NULL, NULL }, { "Bass line and drums", kBassLine, NULL, NULL }, { "Random garden", kGarden, NULL, NULL }, { "Parameter locks", kLocked, NULL, NULL },
  { "Section in a hall", kHall, kHallNotes, NULL }, { "Dark room", kDark, kDarkNotes, NULL }, { "Empty hall", kEmpty, kEmptyNotes, NULL },
  { "Rubber and paper", kRubber, NULL, kRubberSteps }, { "Drums around a fire", kFire, kFireNotes, NULL },
  { "Piano in a swirl", kSwirl, kSwirlNotes, NULL }, { "Paper that sings", kSings, kSingsNotes, NULL }, { "Crowd around you", kCrowd, kCrowdNotes, NULL }, { "One radio, four rooms", kLate, kLateNotes, NULL },
  { "Kait and sines", kKait, kKaitNotes, NULL }, { "Cellos, clicks and sines", kCellos, kCellosNotes, NULL }, { "Humming and sines", kHumming, kHummingNotes, NULL }, { "Dub chords", kDubRoom, kDubRoomNotes, NULL } };
static const int kNumSingle = sizeof(kSetups) / sizeof(kSetups[0]);      // and then those with two ends, core/morphs.cc
int NumSetups() { return kNumSingle + kNumMorphs; }
const char* SetupName(int i) { return i < kNumSingle ? kSetups[i].name : MorphName(i - kNumSingle); }

static bool InStatic(const PartSetting* s) { return s == kLate || s == kDubRoom || s == kVinylPulseLowBow; }      // VINYL on the way to CHOIR, see StationsOfListed
int SetupStations(int index) {
  if (index >= kNumSingle) return MorphStations(index - kNumSingle);
  const PartSetting* const s = index > 0 ? kSetups[index].set : nullptr;
  return s && InStatic(s) ? SET_46 : SET_ALL;
}
void LoadSetup(int index, float* host, Bank* bank, There* there) {
  if (there) *there = There();
  if (index >= kNumSingle) { LoadMorph(index - kNumSingle, host, bank, there); return; }
  if (index <= 0) return;
  for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); host[i] = p == OSC_MODELS ? 1 : MissingOf(part, p); }
  for (int sounds = 1; sounds >= 0; --sounds)
    for (const PartSetting* s = kSetups[index].set; s->part >= 0; ++s) {
      if (s->param == SOUND_OF_PART) { if (sounds) LoadSound(int(s->value), s->part, host); }
      else if (!sounds) host[HostIndex(s->part, s->param)] = s->value;
    }
  *bank = Bank();
  if (const char* const* steps = kSetups[index].steps) {
    for (int k = 0; k < kNumParts; ++k) {
      PartPattern p;
      if (steps[k] && ReadPattern(steps[k], &p)) bank->at[0][k] = std::make_shared<const PartPattern>(p);
    }
    for (int k = 0; k < kNumParts; ++k) ToAllStations(host, k, SET_FIRST_30, bank);      // written when there were 30 stations
    return;
  }
  Convert(host, bank);              // they are written down in the old way
  if (InStatic(kSetups[index].set)) for (int k = 0; k < kNumParts; ++k) ToAllStations(host, k, SET_ALL, bank, SET_46);
  if (!kSetups[index].notes) return;
  PartPattern made[kNumParts]; bool used[kNumParts] = { false };
  // part -1: step = which part, note = how many steps, length = the rate. Otherwise a note.
  for (int k = 0; k < 3; ++k) made[k].length = kSetups[index].notes->note, made[k].rate = 0;
  for (const PatternNote* q = kSetups[index].notes; q->part > -2; ++q) {
    if (q->part < 0) { made[q->step].length = q->note; made[q->step].rate = int(q->length); continue; }
    PatternStep& s = made[q->part].step[q->step];
    if (s.bits) { for (signed char& c : s.chord) if (!c) { c = q->note - s.note; break; } continue; }      // more notes in one step are a chord: four at most
    s.bits = T_ALL; s.note = q->note; s.length = q->length; s.velocity = q->velocity; s.when = q->when; used[q->part] = true;
  }
  for (int k = 0; k < kNumParts; ++k) if (used[k]) {
    bank->at[0][k] = std::make_shared<const PartPattern>(made[k]);
    host[HostIndex(k, SEQ_ROOT)] = 24; host[HostIndex(k, SEQ_KEYS)] = 1; host[HostIndex(k, CHAIN_LOOP)] = float(made[k].length < 16 ? made[k].length : 16);      // a key moves the whole piece
  }
}
}  // namespace xxl
