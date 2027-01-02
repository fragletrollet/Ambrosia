// Pictures of the envelopes and modulators for the display, made by running the sound engine's own code.
// In dots, 256 wide, so that the plugin and the hardware show the same.
#pragma once
#include <cstdint>

namespace xxl {

struct Curve {
  enum { WIDTH = 256 };
  uint8_t low[WIDTH], high[WIDTH];      // the dots to light in each column, 0 = bottom row
  signed char segment[WIDTH];           // 0 to 5: the slider at work there, -1 = none
  float seconds;                        // the whole width
  int key_up;                           // column where the key is let go, -1 = the key does not matter
  int zero;                             // row of the value 0 if the curve goes below it, otherwise -1
  int next[8], num_next;                // columns where a new note moves on to the next step
};
// window: the seconds from edge to edge. It stands still while a knob turns, so that faster looks faster, and goes one step
// along only when the curve leaves the picture or gets too small in it. Give back what it was; 0 = choose one that fits.
void DrawEnvelope(const float* p, int height, Curve* c, float* window);      // p = ENVx_TYPE parameter of the envelope
void DrawModulator(const float* p, float tempo, int height, Curve* c, float* window, int motion = 0, bool hears = false);      // p = MODx_RATE. hears: a source, for which a slow sine stands here

const char* WaveName(const float* p);      // the nearest wave with a common name, p = MODx_RATE

// What slider and knob of a segment do in a Stages envelope.
enum SegmentUse { USE_OFF, USE_CURVE, USE_END, USE_LENGTH, USE_HELD, USE_GLIDE, USE_OTHER };
SegmentUse KnobUse(const float* p, int segment);
}
