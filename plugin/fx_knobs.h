// Which stored value each of the six knobs of EFFECTS edits, for the effect that is chosen. Only the knobs are sorted anew: the stored
// values, their names, their ranges and their places as modulation destinations stay, so songs and step locks stay too.
#pragma once
#include "core/params.h"
#include "core/worn.h"

namespace xxl {
enum FxKnob { FXK_AMOUNT, FXK_TIME, FXK_DECAY, FXK_TONE, FXK_PITCH, FXK_MIX, kNumFxKnobs };
const int kFxKnobNone = -1;      // the knob has no job with this effect: its ring and its source light are dark

// type, program, quality: FX_TYPE, FX_PROGRAM and FX_QUALITY of the unit. shifts: lush::Shifts() of its program, for the rooms.
// The answer is a parameter of the first unit. ToFx() gives the one of the second.
inline int FxKnobParam(int knob, int type, int program, int quality, bool shifts) {
  enum { NO = kFxKnobNone, TILT = FX_SIZE_RND };      // TILT: what FX_SIZE_RND is in every effect but the grains
  typedef const int Row[kNumFxKnobs];
  //                             AMOUNT      TIME     DECAY        TONE         PITCH     MIX
  static Row kNothing =        { NO,         NO,      NO,          NO,          NO,       NO };
  static Row kBeads =          { FX_DENSITY, FX_TIME, FX_FEEDBACK, NO,          FX_PITCH, FX_DRYWET };
  static Row kRewind =         { FX_DENSITY, FX_TIME, FX_REVERB,   FX_FEEDBACK, FX_PITCH, FX_DRYWET };      // and the spectral one
  static Row kRoom =           { FX_DENSITY, FX_TIME, FX_REVERB,   FX_FEEDBACK, NO,       FX_DRYWET };
  static Row kEchospace =      { FX_DENSITY, FX_SIZE, FX_REVERB,   FX_FEEDBACK, NO,       FX_DRYWET };
  static Row kSprings =        { FX_DENSITY, FX_TIME, FX_REVERB,   TILT,        FX_PITCH, FX_DRYWET };
  static Row kVinyl =          { FX_DENSITY, FX_TIME, NO,          FX_SHAPE,    FX_PITCH, FX_DRYWET };
  static Row kLoFi =           { FX_DENSITY, FX_TIME, NO,          TILT,        FX_PITCH, FX_DRYWET };
  static Row kBend =           { FX_DENSITY, FX_SIZE, FX_SHAPE,    TILT,        FX_PITCH, FX_DRYWET };
  static Row kTape =           { FX_DENSITY, FX_SIZE, NO,          FX_SHAPE,    FX_PITCH, FX_DRYWET };
  static Row kTapeLoop =       { FX_DENSITY, FX_SIZE, FX_SHAPE,    TILT,        FX_PITCH, FX_DRYWET };
  static Row kEcho =           { FX_DENSITY, FX_TIME, FX_FEEDBACK, FX_SHAPE,    FX_PITCH, FX_DRYWET };      // the first two echoes
  static Row kUbermod =        { FX_DENSITY, FX_TIME, FX_FEEDBACK, TILT,        FX_PITCH, FX_DRYWET };
  if (knob < 0 || knob >= kNumFxKnobs || FxIsEmpty(float(type), float(program))) return kNothing[0];
  if (type == FX_GRAINS) return kBeads[knob];
  if (type == FX_SPRINGS) return kSprings[knob];
  if (type == FX_ODDCOAST) return program == FX_REWIND || program == FX_MIST || (shifts && program != FX_SILT) ? kRewind[knob] : program == FX_SILT ? kEchospace[knob] : kRoom[knob];
  switch (program) {
    case worn::JUNKS: case worn::WRECKS: return kLoFi[knob];
    case worn::BENTS: return kBend[knob];
    case worn::REELS: return quality == 3 ? kTapeLoop[knob] : kTape[knob];
    case worn::ECHOES: return quality >= worn::ECHO_CROWD ? kUbermod[knob] : kEcho[knob];
    default: return kVinyl[knob];
  }
}

// The one light of MODE, MOD and LFO, and of TYPE: its colour is the number of the choice. Off: BYPASS, or the other group of MOD and LFO is edited.
const int kNumChoiceColors = 7;
const unsigned char kChoiceColors[kNumChoiceColors][3] = { { 53, 176, 74 }, { 232, 192, 32 }, { 226, 54, 48 }, { 58, 110, 230 }, { 158, 80, 214 }, { 40, 190, 205 }, { 250, 250, 250 } };      // green, yellow, red, blue, violet, cyan, white
}  // namespace xxl
