#include "DistrhoPlugin.hpp"
#include "extra/ScopedDenormalDisable.hpp"

#include <atomic>
#include <cstring>
#include <string>
#include <vector>

#include "DistrhoPluginUtils.hpp"
#include "core/engine.h"
#include "core/preset_file.h"
#include "plugin/library.h"

START_NAMESPACE_DISTRHO

using namespace xxl;

// What the engine tells the panel: voices sounding, place in the sequence of each part, last key played.
enum { OUT_VOICES, OUT_STEP, OUT_KEY = OUT_STEP + kNumParts, OUT_BUTTONS, kNumOutputs };

class XxlPlugin : public Plugin {
 public:
  XxlPlugin() : Plugin(kNumHost + kNumOutputs, 0, 0), alone_(strstr(getPluginFormatName(), "Standalone") != NULL) { 
    for (int i = 0; i < kNumHost; ++i) want_[i] = engine_.Get(i);
    if (alone_) {        // the program goes on where it was left, but silent
      std::vector<float> v(kNumHost);
      std::string text;
      if (library::ReadSession(&text) && ReadSetup(text, v.data())) {
        v[SEQ_PLAY] = 0;
        for (int i = 0; i < kNumHost; ++i) want_[i] = v[i];
        changed_ = true;
      }
    }
    out_.Init(48000.0, 48000.0);
    sampleRateChanged(getSampleRate());
  }

 protected:
  const char* getLabel() const override { return "Ambrosia"; }
  const char* getDescription() const override { return "Sixteen-voice synthesizer, the software version of a DIY hardware design"; }
  const char* getMaker() const override { return "Unknown Cause"; }
  const char* getLicense() const override { return "GPL-3.0-or-later"; }
  uint32_t getVersion() const override { return d_version(0, 10, 1); }

  void initParameter(uint32_t i, Parameter& q) override {
    if (i >= uint32_t(kNumHost)) {
      const int o = int(i) - kNumHost;
      q.hints = kParameterIsOutput | kParameterIsInteger;
      if (o == OUT_VOICES) { q.name = "Voices sounding"; q.symbol = "VOICES_SOUNDING"; }
      else if (o == OUT_KEY) { q.name = "Last key"; q.symbol = "LAST_KEY"; }
      else if (o == OUT_BUTTONS) { q.name = "Effects buttons playing"; q.symbol = "FX_BUTTONS_PLAYING"; }
      else { q.name = "P" + String(o) + " Step playing"; q.symbol = "P" + String(o) + "_STEP_PLAYING"; }
      q.ranges.def = 0; q.ranges.min = 0; q.ranges.max = o == OUT_VOICES ? 65535 : o == OUT_KEY ? 8191 : o == OUT_BUTTONS ? 3 : 16;
      return;
    }
    int part, at;
    FromHost(int(i), &part, &at);
    const ParamInfo& p = kParams[at];
    q.hints = kParameterIsAutomatable; q.name = p.name; q.symbol = p.symbol;
    if (part) { q.name = "P" + String(part + 1) + " " + p.name; q.symbol = "P" + String(part + 1) + "_" + p.symbol; }
    q.ranges.def = DefaultOf(part, at); q.ranges.min = p.min; q.ranges.max = p.max;
    if (at >= LOCK1_STEP) q.hints = kParameterIsHidden;      // the store of the steps' own values: saved with the song, not for automation
    if (!IsStepped(p.kind)) return;
    q.hints |= kParameterIsInteger;
    if (p.kind == K_LOCKSTEP || p.kind == K_LOCKTO) return;
    if (p.kind == K_ONOFF) q.hints |= kParameterIsBoolean;
    else if (p.kind != K_INT && p.kind != K_SEMI && p.kind != K_BPM) {
      const int n = int(p.max - p.min) + 1;
      ParameterEnumerationValue* v = new ParameterEnumerationValue[n];
      char text[32];
      for (int k = 0; k < n; ++k) { FormatParam(at, p.min + k, text, sizeof(text)); v[k].value = p.min + k; v[k].label = text; }
      q.enumValues.count = uint8_t(n); q.enumValues.restrictedMode = true; q.enumValues.values = v;
    }
  }

  float getParameterValue(uint32_t i) const override {
    if (i < uint32_t(kNumHost)) return want_[i];
    const int o = int(i) - kNumHost;
    return float(o == OUT_VOICES ? engine_.SoundingMask() : o == OUT_KEY ? engine_.last_key() : o == OUT_BUTTONS ? engine_.buttons() : engine_.position(o - OUT_STEP));
  }
  void setParameterValue(uint32_t i, float v) override {
    if (i >= uint32_t(kNumHost)) return;
    int part, at;
    FromHost(int(i), &part, &at);
    const ParamInfo& p = kParams[at];
    if (!(v >= p.min)) v = p.min;       // also catches NaN
    if (v > p.max) v = p.max;
    want_[i] = IsStepped(p.kind) ? roundf(v) : v;
    changed_ = true;
  }
  // These may come from any thread too, so they only leave a note for run().
  void sampleRateChanged(double rate) override { rate_ = rate > 8000 ? (rate < 768000 ? rate : 768000) : 8000; new_rate_ = true; }
  void activate() override { restart_ = true; }

  void run(const float**, float** outputs, uint32_t frames, const MidiEvent* midi, uint32_t count) override {
    const ScopedDenormalDisable sdd;
    const TimePosition& t = getTimePosition();
    double bpm = 120, beats = 0;
    if (t.bbt.valid) {
      bpm = t.bbt.beatsPerMinute;
      beats = (t.bbt.bar - 1) * double(t.bbt.beatsPerBar) + (t.bbt.beat - 1) + t.bbt.tick / t.bbt.ticksPerBeat;
    }
    if (restart_.exchange(false)) { engine_.Init(); new_rate_ = true; }
    if (new_rate_.exchange(false)) out_.Init(48000.0, rate_);
    if (changed_.exchange(false)) for (int i = 0; i < kNumHost; ++i) engine_.Set(i, want_[i]);
    uint32_t done = 0, event = 0;
    while (done < frames) {
      const int got = out_.Pull(outputs[0] + done, outputs[1] + done, int(frames - done));
      if (got) { done += got; continue; }
      for (; event < count && midi[event].frame <= done; ++event) Send(midi[event]);
      engine_.SetHost(t.bbt.valid && !alone_, float(bpm), beats + (t.playing ? done * bpm / 60.0 / rate_ : 0.0), t.playing);
      float l[kBlock], r[kBlock];
      engine_.Render(l, r);
      out_.Push(l, r, kBlock);
    }
    for (; event < count; ++event) Send(midi[event]);
  }

 private:
  void Send(const MidiEvent& e) { if (e.size <= MidiEvent::kDataSize) engine_.Midi(e.data, e.size); }
  // Hosts may set parameters from any thread. The engine only gets them between blocks of sound.
  std::atomic<float> want_[kNumHost];
  std::atomic<bool> changed_{false}, new_rate_{false}, restart_{false};
  std::atomic<double> rate_{48000.0};
  Engine engine_;
  Resampler out_;
  const bool alone_;       // the program without a host: only the sequencer's own clock
  DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(XxlPlugin)
};

Plugin* createPlugin() { return new XxlPlugin(); }

END_NAMESPACE_DISTRHO
