// The eight wavetable banks that are built in, and the places that hold them or the user's own.
// Places 1 to 3: the banks of Plaits (MIT licence), taken back from its tables. 4 to 8: made by formula here, nobody's samples.
// To change the order, or what is where, change kBuiltIn in banks.cc. Songs keep the place, not the bank.
#pragma once
#include <cstdint>

#include "core/wavetable.h"

namespace xxl {

const char* BankName(int place);                                // 0 to WaveSet::kMax - 1
void MakeBank(int place, int16_t* raw);                         // wave::kFileSamples numbers, in the order of a file. Slow
// All eight, ready to play. Worked out at the first call, so never from the audio thread. The firmware can do this when it
// is built, and keep the result in flash: 8 x 137 KB.
const int16_t* ReadyBank(int place);
WaveSet ReadyBanks();

}  // namespace xxl
