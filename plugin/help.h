// The help line at the bottom of the display: one short line, only after something was touched that it explains. At most 50
// characters, so that it also fits the 256 x 64 dots of the real display. The hardware needs its own table, as it has no mouse.
#pragma once

namespace help {

enum { HOLD, HOLDS, ALL, LAYER, NORMAL, ONCE, OFF, PLAYED, SLOT_EMPTY, SLOT_USED, SOURCE, RANDOM, LENGTH, SPEED, SPEED_HOST, FILL_ZERO, FILL_COIN, DEJA_IDLE, VOICES, SCALE, WAVES, WAVES_EMPTY, WAVES_ORIGINAL, RADIO, RADIO_LISTENS, PIANO, PIANO_DRUMS, SHOAL, SHOAL_WATER, STATIONS, STATIONS_BUILT_IN, STATIONS_OLDER, STATIONS_CUT, STATIONS_GONE, MODELS, VACTROL_OFF, VACTROL_OLD, VACTROL_LIGHT, VACTROL_VCA, VACTROL_FILTERS, BODY_OFF, BODY, BODY_HIT, BODY_BOW, STRINGS, TWICE, VFX_NONE, VFX_STAIR, VFX_THROAT, VFX_LAMP, VFX_LP, FILTER_MIX, kNumTexts };
const char* const kTexts[kNumTexts] = {
  "STEP %d HELD: KNOBS SET LOCKS. RIGHT-CLICK = EXIT",           // a step is held
  "STEPS HELD: KNOBS SET LOCKS. RIGHT-CLICK = EXIT",             // several
  "ALL TRIGGERS. RED = ALL SET, GREEN = SOME SET",               // TRIG SELECT ALL
  "%s TRIGGERS. RED = SET, GREEN = OTHER LAYERS ONLY",           // AMP, FILTER, MOD
  "STEP %d: %s ON. CLICK = ONE-SHOT",                            // a click on a step
  "STEP %d: %s ONE-SHOT. CLICK = OFF",
  "STEP %d: %s OFF. CLICK = ON",
  "ONE-SHOTS PLAYED. PLAY = RE-ARM",                             // PLAY/STOP stops, if any have
  "SLOT %d EMPTY. SOURCE + TURN = ASSIGN",
  "SLOT %d: %s. TURN = DEPTH",
  "TURN = SOURCE. RIGHT-DRAG = DEPTH",                           // SOURCE is on
  "RANDOM = 0: SPREAD, BIAS, STEPS INACTIVE",                    // RANDOM
  "PATTERN LENGTH OF THIS PART, STEPS",                          // LENGTH
  "CLOCK DIVISION OF THIS PART",                                 // SPEED
  "HOST TEMPO. RATE = CLOCK DIVISION OF THIS PART",              // the same in a music program
  "FILL = 0: MAP X, MAP Y INACTIVE",                             // FILL
  "BERNOULLI: MAP X, MAP Y INACTIVE",
  "NO RANDOM PROCESS ACTIVE: DEJA VU INACTIVE",                  // DEJA VU
  "PAGE: MIDI, VOICE TRIM",                                      // SETUP
  "SCALE DEGREES AND ROOT FOR RANDOM",                           // SCALE
  "HARMONICS = BANK. BANK = WAV FILE IN THAT POSITION",          // OSC A, page WAVETABLE
  "NO USER BANKS. OPEN: FOLDER FOR WAV FILES",
  "ORIGINAL OSCILLATOR, NOT BAND-LIMITED",
  "HARMONICS = STATION, TIMBRE = START, MORPH = TUNE",           // RADIO, unless another page explains more
  "SLAVE: STATION SET BY ANOTHER OSCILLATOR",
  "HARMONICS = WOW, TIMBRE = TILT, MORPH = MECHANICS",
  "12 DRUMS, ONE PER KEY. C4 = 1X, C3 = 0.5X SPEED",
  "HARMONICS = CHORD, MORPH = CONVERGENCE",
  "TRAVELLING AM ACROSS PARTIALS, EXCITED BY NOTE ON",
  "PRESS FOLDER = RELOAD",                                       // OSC A, page STATIONS
  "OPEN: FOLDER FOR WAV FILES",
  "STATION SET OF THIS SOUND. FOLDER = CURRENT SET",
  "OVER 11 MIN: LONGEST FILES TRUNCATED",
  "%d FILES MISSING ON THIS COMPUTER",
  "CLEAN: REDUCED ALIASING. ORIGINAL: NOT REDUCED",                   // OSC A, page TRIGGER
  "INACTIVE: REQUIRES TYPE = VACTROL",                           // AMP, page VACTROL
  "STRIKE, MATERIAL: DIODE MODES ONLY",
  "AMP CV AND STRIKE CONTROL GAIN AND CUTOFF",
  "AMP CV AND STRIKE CONTROL GAIN ONLY",
  "CUTOFF CV AND STRIKE CONTROL CUTOFF ONLY",
  "OFF. TYPE = RESONATOR MODEL",                                 // BODY
  "INPUT: OSCILLATORS AND STRIKE AT NOTE ON",
  "STRIKE = 0: EXCITED BY OSCILLATORS ONLY",
  "PRESSURE = 0: NO BOW EXCITATION",
  "10 STRINGS TUNED TO THE PLAYED NOTES",                        // EFFECTS, type DUSTY SPRINGS
  "PEAK = MAX VOICES IN 10 S",                                   // SETUP, page MIDI
  "OFF. TYPE = LDR PHASER OR SPECTRAL LP",                                              // FILTER, page 1
  "RATE: LEFT = FALLING, CENTRE = 0, RIGHT = RISING",
  "VOWEL: U, O, A, E, I, INTERPOLATED",
  "RATE: LFO, 0.05 TO 6 HZ. 8 ALL-PASS STAGES",
  "AM: 40 BANDS. CUTOFF: 48 dB/OCT, 100 % = BYPASS",
  "DRY MIX: 0 % = FILTERED ONLY, 100 % = DRY ONLY",               // FILTER, page 3
};

}  // namespace help
