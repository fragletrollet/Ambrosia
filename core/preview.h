// What becomes of the steps, for the display: the sequencer and the chain of notes play them without any sound, always with
// the same dice. So the picture stands still, and changes only as far as a knob changes the notes.
#pragma once
#include "core/pattern.h"

namespace xxl {

struct PreviewNote { float start, length, pitch, velocity; };      // start and length in steps, from step `first`; the pitch is from ROOT
// p: the parameters of a part. span: in steps, from step `first` on. The pattern goes round if it is shorter.
// Conditions, one-shots, the arpeggiator and the keyboard are left out. Returns how many notes there are, size at most.
int Preview(const float* p, const PartPattern& pattern, int first, float span, PreviewNote* notes, int size);

}  // namespace xxl
