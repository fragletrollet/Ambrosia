// The help line at the bottom of the display: one short line, only after something was touched that it explains. At most 50
// characters, so that it also fits the 256 x 64 dots of the real display. The hardware needs its own table, as it has no mouse.
#pragma once

namespace help {

enum { HOLD, HOLDS, ALL, LAYER, NORMAL, ONCE, OFF, PLAYED, ARMED, SLOT_EMPTY, SLOT_USED, SOURCE, RANDOM, LENGTH, SPEED, SPEED_HOST, FILL_ZERO, FILL_COIN, DEJA_IDLE, VOICES, SCALE, kNumTexts };
const char* const kTexts[kNumTexts] = {
  "KNOBS NOW LOCK TO STEP %d. RIGHT-CLICK = LET GO",       // a step is held
  "KNOBS LOCK TO THESE STEPS. RIGHT-CLICK = LET GO",       // several
  "CLICK = WHOLE STEP. RED: WHOLE. GREEN: PARTS OF IT",    // TRIG SELECT ALL
  "CLICK = %s TRIG. RED: IT IS ON. GREEN: ONLY OTHERS",    // AMP, FILTER, MOD
  "STEP %d: %s ON. CLICK AGAIN = ONE-SHOT",                // a click on a step
  "STEP %d: %s ONE-SHOT. CLICK AGAIN = OFF",
  "STEP %d: %s OFF. CLICK AGAIN = ON",
  "ONE-SHOTS HAVE PLAYED. STOP AGAIN = ARM THEM",          // STOP, if any have
  "ALL ONE-SHOTS ARE ARMED",                               // STOP while stopped, if there are any
  "SLOT %d IS EMPTY. PRESS SOURCE, THEN TURN THE KNOB",
  "SLOT %d: %s. TURN THE KNOB = HOW MUCH",
  "TURN = WHAT MOVES IT. RIGHT-DRAG = HOW MUCH",           // SOURCE is on
  "RANDOM IS 0, SO SPREAD, BIAS, STEPS DO NOTHING YET",   // RANDOM
  "HOW MANY STEPS THIS PART HAS",                          // LENGTH
  "ONE CLICK = HALF OR TWICE AS FAST, THIS PART ONLY",     // SPEED
  "THE SONG SETS THE TEMPO. RATE IS FOR THIS PART",       // the same in a music program
  "FILL IS 0, SO MAP X AND MAP Y DO NOTHING YET",        // FILL
  "COIN TOSS DOES NOT USE MAP X AND MAP Y",
  "NOTHING IS RANDOM YET, SO NOTHING CAN REPEAT",          // DEJA VU
  "PAGE: MORE, AND EVERY VOICE BY ITSELF",                 // SETUP
  "THE NOTES THAT RANDOM MAY PICK, AND THE LOWEST ONE",    // SCALE
};

}  // namespace help
