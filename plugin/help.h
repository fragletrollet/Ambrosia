// The help line at the bottom of the display: one short line, only after something was touched that it explains. At most 50
// characters, so that it also fits the 256 x 64 dots of the real display. The hardware needs its own table, as it has no mouse.
#pragma once

namespace help {

enum { HOLD, HOLDS, ALL, LAYER, NORMAL, ONCE, OFF, PLAYED, ARMED, SLOT_EMPTY, SLOT_USED, SOURCE, RANDOM, LENGTH, kNumTexts };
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
  "TURN A KNOB = WHAT MOVES IT. SOURCE AGAIN = DONE",      // SOURCE is on
  "SCALE AND ROOT: WHICH NOTES IT MAY PICK. PAGE: MORE",   // RANDOM
  "SPEED = HOW LONG EVERY STEP OF THIS PART LASTS",        // LENGTH
};

}  // namespace help
