// The TYPE of an effect is turned on while the one before it has just been chosen: no number may become infinite, and nothing may hang.
#include <unistd.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include "core/engine.h"
using namespace xxl;
static bool Good(float x) { unsigned u; memcpy(&u, &x, 4); return (u & 0x7f800000) != 0x7f800000; }
int main() {
  std::unique_ptr<Engine> e(new Engine); int bad = 0, runs = 0; float l[12], r[12];
  const int then_type[] = { FX_GRAINS, FX_SPRINGS, FX_WORN }, then_program[] = { 0, 0, 2 };
  for (int fx = 0; fx < 2; ++fx) for (int a = 0; a < kNumEffects; ++a) for (int program = 0; program < (a == FX_ODDCOAST ? 16 : a == FX_WORN ? 7 : 1); ++program) for (int t = 0; t < 3; ++t) for (int wait = 39; wait < 43; ++wait) {
    alarm(20); e->Init(); ++runs; float peak = 0; bool good = true;
    auto Set = [&](int type, int program) { const int p = fx ? FX2_TYPE : FX_TYPE, q = fx ? FX2_PROGRAM : FX_PROGRAM; e->Set(HostIndex(0, p), type); e->Set(HostIndex(0, q), program); };
    Set(FX_WORN, 3); for (int b = 0; b < 100; ++b) e->Render(l, r);
    const uint8_t on[3] = { 0x90, 48, 110 }; e->Midi(on, 3);
    Set(a, program); for (int b = 0; b < wait; ++b) e->Render(l, r);
    Set(then_type[t], then_program[t]);
    for (int b = 0; b < 200; ++b) { e->Render(l, r); for (int n = 0; n < 12; ++n) { if (!Good(l[n]) || !Good(r[n])) good = false; else peak = fmaxf(peak, fabsf(l[n])); } }
    if (!good || peak < 1e-4f || peak > 4) { ++bad; printf("effect unit %d: type %d program %d, then %d, after %d blocks: peak %g%s\n", 1 + fx, a, program, then_type[t], wait, peak, good ? "" : ", NOT FINITE"); }
  }
  printf("%d changes of TYPE, %d bad\n", runs, bad); return bad != 0;
}
