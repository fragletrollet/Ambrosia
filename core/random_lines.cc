// Random gates and notes, using the generators of Marbles (MIT) unchanged.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>

#include "stmlib/stmlib.h"
#include "stmlib/dsp/units.h"
#include "stmlib/dsp/hysteresis_quantizer.h"
#include "marbles/random/distributions.h"
#include "marbles/random/random_sequence.h"
#include "marbles/ramp/ramp_divider.h"
#include "marbles/ramp/ramp_extractor.h"
#include "marbles/ramp/ramp_generator.h"
#include "marbles/ramp/slave_ramp.h"
// The clock has to follow the song exactly, also after a jump, so its phase is set from here.
#define private public
#include "marbles/random/t_generator.h"
#undef private
#include "marbles/random/x_y_generator.h"
#include "core/random_lines.h"

namespace xxl {

using namespace marbles;

// The six scales of Marbles: pitch in volts and weight.
static const float kVolts[4][12] = {
  { 0, .0833f, .1667f, .25f, .3333f, .4167f, .5f, .5833f, .6667f, .75f, .8333f, .9167f },
  { 0, .1275f, .2625f, .46f, .5883f, .7067f, .8817f },
  { 0, .0752f, .1699f, .263f, .3219f, .415f, .4918f, .585f, .6601f, .7549f, .8479f, .9069f } };
static const uint8_t kWeights[6][12] = {
  { 255, 16, 96, 24, 128, 64, 8, 192, 16, 96, 24, 128 },
  { 255, 16, 96, 128, 8, 64, 4, 192, 96, 16, 128, 16 },
  { 255, 4, 96, 4, 4, 140, 4, 192, 4, 96, 4, 4 },
  { 255, 128, 32, 8, 192, 64, 16 },
  { 255, 128, 4, 4, 128, 64, 4, 192, 64, 4, 4, 64 },
  { 255, 4, 128, 64, 4, 128, 4, 192, 4, 64, 128, 4 } };
static const int kTable[6] = { 0, 0, 0, 1, 2, 2 };

struct RandomLines::Impl {
  RandomGenerator generator;
  RandomStream stream;
  TGenerator t;
  XYGenerator xy;
  double position;
};

// Cleared memory, see zeroed.h.
RandomLines::RandomLines() : d(new (calloc(1, sizeof(Impl))) Impl, [](Impl* p) { p->~Impl(); free(p); }) {}
RandomLines::~RandomLines() {}

void RandomLines::Init(uint32_t seed) {
  d->generator.Init(seed);
  d->stream.Init(&d->generator);
  d->t.Init(&d->stream, 4000.0f);
  d->xy.Init(&d->stream, 4000.0f);
  for (int s = 0; s < 6; ++s) {
    Scale scale;
    scale.base_interval = 1.0f;
    scale.num_degrees = s == 3 ? 7 : 12;
    for (int i = 0; i < scale.num_degrees; ++i) { scale.degree[i].voltage = kVolts[kTable[s]][i]; scale.degree[i].weight = kWeights[s][i]; }
    d->xy.LoadScale(s, scale);
    d->xy.LoadScale(3, s, scale);          // the fourth output is not used, but is worked out too, and reads outside its scale if it has none
  }
  d->position = 0;
}

static float DejaVu(float v) {     // the dead zone round the middle, where the loop is locked
  return v < .47f ? v * 1.06382978723f : v > .53f ? .5f + (v - .53f) * 1.06382978723f : .5f;
}

float RandomLines::Draw(float uniform, float spread, float bias) { return BetaDistributionSample(std::min(uniform, .9999f), spread, bias); }
float RandomLines::ToScale(float pitch, float root, int s) {
  const float from = root + 12 * floorf((pitch - root) / 12), in = pitch - from;
  float best = 0, gap = 99;
  for (int i = 0; i <= 12; ++i) {
    const bool octave = i == 12;
    if (!octave && (kWeights[s][i] < 60)) continue;
    const float at = octave ? 12 : 12 * kVolts[kTable[s]][i];
    if (fabsf(at - in) < gap) { gap = fabsf(at - in); best = at; }
  }
  return from + best;
}

float RandomLines::Nearest(float pitch, float offset, float reach, float root, int s, float few) {
  const float want = pitch + offset, floor_ = 60 + 196 * few, lowest = root + 12 * floorf((pitch - reach - root) / 12);
  float best = pitch, gap = fabsf(offset);
  auto Try = [&](float at) { if (fabsf(at - pitch) <= reach + 1e-3f && fabsf(at - want) < gap - 1e-4f) { gap = fabsf(at - want); best = at; } };
  for (float o = 12; o <= reach; o += 12) { Try(pitch + o); Try(pitch - o); }
  for (float from = lowest; from <= pitch + reach; from += 12)
    for (int i = 0; i < 12; ++i) if (kWeights[s][i] >= floor_) Try(from + 12 * kVolts[kTable[s]][i]);
  return best;
}

void RandomLines::Process(const RandomSettings& s, double position, double step, bool jump, bool* gate, float* volts) {
  TGenerator& t = d->t;
  bool reset = jump;
  const double moved = position - d->position;
  float frequency = float(fabs(moved - step) > .5 * step + 1e-3 ? step : moved);      // another rate: only the phase is pulled in
  d->position = position;
  if (jump) {
    frequency = 1e-4f;
    double f = position - floor(position);
    if (f < .02) f = 1.0;            // starting on a clock tick: play it
    t.master_phase_ = float(f) - 5e-5f;
    t.phase_difference_ = 0;
    t.jitter_multiplier_ = 1;
  } else {
    double error = position - (double(t.master_phase_) + t.phase_difference_);
    error -= floor(error + .5);
    frequency += .02f * float(error) * std::min(1.0f, frequency * 100);
    if (frequency < 1e-9f) frequency = 1e-9f;
  }
  t.one_hertz_ = .5f * frequency;    // the generator runs at 2 Hz with its rate in the middle
  t.set_rate(0);
  t.set_range(T_GENERATOR_RANGE_1X);
  t.set_model(TGeneratorModel(s.gates));
  t.set_bias(s.gate_bias);
  t.set_jitter(s.jitter);
  t.set_deja_vu(DejaVu(s.deja_vu));
  t.set_length(s.length);
  t.set_pulse_width_mean(std::max(.01f, s.width));
  t.set_pulse_width_std(0);

  float ramp[4][1];
  Ramps ramps;
  ramps.external = ramp[0]; ramps.master = ramp[1]; ramps.slave[0] = ramp[2]; ramps.slave[1] = ramp[3];
  stmlib::GateFlags clock[1] = { stmlib::GATE_FLAG_LOW };
  bool g[2];
  t.Process(false, &reset, clock, ramps, g, 1);
  gate[0] = g[0]; gate[1] = g[1];
  gate[2] = ramp[1][0] < .05f + .9f * s.width;

  GroupSettings x;
  memset(&x, 0, sizeof(x));
  x.control_mode = CONTROL_MODE_IDENTICAL;
  x.voltage_range = s.wide ? VOLTAGE_RANGE_POSITIVE : VOLTAGE_RANGE_NARROW;
  x.spread = s.spread; x.bias = s.bias;
  x.steps = .54f + .46f * s.steps;   // always on whole notes: 0 = all twelve, 1 = octaves
  x.deja_vu = DejaVu(s.deja_vu);
  x.scale_index = s.scale; x.length = s.length;
  x.ratio.p = x.ratio.q = 1;
  GroupSettings y = x;
  float out[4];
  ramps.external = ramp[0]; ramps.master = ramp[1]; ramps.slave[0] = ramp[2]; ramps.slave[1] = ramp[3];
  reset = jump;
  d->xy.Process(CLOCK_SOURCE_INTERNAL_T1_T2_T3, x, y, &reset, clock, ramps, out, 1);
  const float centre = s.wide ? 2.0f : 1.0f;      // bias in the middle = the root
  volts[0] = out[0] - centre; volts[1] = out[2] - centre; volts[2] = out[1] - centre;
}

}  // namespace xxl
