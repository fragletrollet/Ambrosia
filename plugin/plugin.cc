#include "DistrhoPlugin.hpp"
#include "extra/ScopedDenormalDisable.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include "DistrhoPluginUtils.hpp"
#include "core/engine.h"
#include "core/preset_file.h"
#include "plugin/library.h"

START_NAMESPACE_DISTRHO

using namespace xxl;

// What the engine tells the panel: voices sounding, place in the sequence of each part, what presses SEED and FREEZE, the last keys
// played, and the one-shots that have fired in the part and pattern the panel shows: three bits for a step, seven steps in a word,
// and in the last word also which part (from bit 3) and pattern (from bit 6) it is.
enum { OUT_VOICES, OUT_STEP, OUT_BUTTONS = OUT_STEP + kNumParts, OUT_KEY, OUT_USED = OUT_KEY + Engine::kKeyEvents, kUsedWords = 10, OUT_PATTERN = OUT_USED + kUsedWords, kNumOutputs };
// The patterns are kept as text, one for each pattern and part: the state of the plugin. One more only carries messages from
// the panel to the engine, "number what", and is saved empty: see Message.
enum { kNumStates = kNumPatterns * kNumParts };

class XxlPlugin : public Plugin {
 public:
  XxlPlugin() : Plugin(kNumHost + kNumOutputs, 0, kNumStates + 1), alone_(strstr(getPluginFormatName(), "Standalone") != NULL) { 
    for (int i = 0; i < kNumHost; ++i) want_[i] = engine_.Get(i);
    if (alone_) {        // the program goes on where it was left, but silent
      std::vector<float> v(kNumHost);
      std::string text;
      Bank bank;
      if (library::ReadSession(&text) && ReadSetup(text, v.data(), &bank)) {
        for (int i = 0; i < kNumStates; ++i) { engine_.pattern(i / kNumParts, i % kNumParts) = bank.Get(i / kNumParts, i % kNumParts); text_[i] = WritePattern(engine_.pattern(i / kNumParts, i % kNumParts)); }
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
  uint32_t getVersion() const override { return d_version(0, 13, 0); }

  void initParameter(uint32_t i, Parameter& q) override {
    if (i >= uint32_t(kNumHost)) {
      const int o = int(i) - kNumHost;
      q.hints = kParameterIsOutput | kParameterIsInteger;
      if (o == OUT_VOICES) { q.name = "Voices sounding"; q.symbol = "VOICES_SOUNDING"; }
      else if (o == OUT_PATTERN) { q.name = "Pattern playing"; q.symbol = "PATTERN_PLAYING"; }
      else if (o >= OUT_USED) { q.name = "One-shots used " + String(o - OUT_USED + 1); q.symbol = "ONE_SHOTS_USED_" + String(o - OUT_USED + 1); }
      else if (o >= OUT_KEY) { q.name = "Key event " + String(o - OUT_KEY + 1); q.symbol = "KEY_EVENT_" + String(o - OUT_KEY + 1); }
      else if (o == OUT_BUTTONS) { q.name = "Effects buttons playing"; q.symbol = "FX_BUTTONS_PLAYING"; }
      else { q.name = "P" + String(o) + " Step playing"; q.symbol = "P" + String(o) + "_STEP_PLAYING"; }
      q.ranges.def = 0; q.ranges.min = 0; q.ranges.max = o == OUT_VOICES ? 65535 : o >= OUT_USED ? 2097151 : o >= OUT_KEY ? 8388607 : o == OUT_BUTTONS ? 3 : int(kMaxSteps);
      return;
    }
    int part, at;
    FromHost(int(i), &part, &at);
    const ParamInfo& p = kParams[at];
    q.hints = kParameterIsAutomatable; q.name = p.name; q.symbol = p.symbol;
    if (part) { q.name = "P" + String(part + 1) + " " + p.name; q.symbol = "P" + String(part + 1) + "_" + p.symbol; }
    q.ranges.def = DefaultOf(part, at); q.ranges.min = p.min; q.ranges.max = p.max;
    if ((at >= STEP1_ON && at <= STEP16_BRANCH) || at == SEQ_MODE || at == SEQ_BRANCH || at == KEYS_CHANCE || at == KEYS_BRANCH || (at >= STEP1_CV1 && at < SLOT17_SRC)) q.hints = kParameterIsHidden;      // only songs from before 0.12 have something here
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

  void initState(uint32_t i, State& s) override {
    if (i == kNumStates) { s.key = "panel"; s.label = "Message from the panel"; return; }
    s.key = "pattern" + String(i / kNumParts + 1) + "-" + String(i % kNumParts + 1);
    s.label = "Pattern " + String(i / kNumParts + 1) + ", part " + String(i % kNumParts + 1);
  }
  void setState(const char* key, const char* text) override {
    if (!strcmp(key, "loading")) { Loading(text[0] == '1'); return; }      // from our change to DPF, before and after a song sets everything
    if (!strcmp(key, "panel")) { Message(text); return; }
    int i, k;
    if (sscanf(key, "pattern%d-%d", &i, &k) != 2 || i < 1 || i > kNumPatterns || k < 1 || k > kNumParts) return;
    Fresh f = { (i - 1) * kNumParts + k - 1, PartPattern() };
    if (!ReadPattern(text, &f.pattern)) f.pattern = PartPattern();
    { const std::lock_guard<std::mutex> l(text_lock_); text_[f.at] = text; }
    named_ = true;
    const std::lock_guard<std::mutex> l(fresh_lock_);
    for (Fresh& g : fresh_) if (g.at == f.at) { g = f; return; }
    fresh_.push_back(f);
  }
  String getState(const char* key) const override {
    int i, k;
    if (sscanf(key, "pattern%d-%d", &i, &k) != 2 || i < 1 || i > kNumPatterns || k < 1 || k > kNumParts) return String();
    const std::lock_guard<std::mutex> l(text_lock_);
    return String(text_[(i - 1) * kNumParts + k - 1].c_str());
  }
  // "3 arm": all one-shots. "3 arm 0 2 16 16": of pattern 1, part 3, from step 17, sixteen steps. "3 show 0 2": which part and
  // pattern the panel shows. The number only makes each message different from the last. Empty: a song is being loaded.
  void Message(const char* text) {
    int i = 0, k = 0, first = 0, count = 0, at = 0;
    if (!*text) { arm_all_ = true; return; }
    sscanf(text, "%*d %n", &at);
    if (!strncmp(text + at, "show", 4)) { if (sscanf(text + at, "show %d %d", &i, &k) == 2 && i >= 0 && i < kNumPatterns && k >= 0 && k < kNumParts) shown_ = i * kNumParts + k; return; }
    if (strncmp(text + at, "arm", 3)) return;
    if (sscanf(text + at, "arm %d %d %d %d", &i, &k, &first, &count) != 4) { arm_all_ = true; return; }
    if (i < 0 || i >= kNumPatterns || k < 0 || k >= kNumParts) return;
    const std::lock_guard<std::mutex> l(fresh_lock_);
    arm_.push_back({ i, k, first, count });
  }
  int UsedWord(int w) const {
    const int at = shown_; int v = w == kUsedWords - 1 ? (at % kNumParts) << 3 | (at / kNumParts) << 6 : 0;
    for (int n = w * 7; n < std::min(w * 7 + 7, int(kMaxSteps)); ++n) v |= engine_.used(at / kNumParts, at % kNumParts, n) >> 1 << 3 * (n - w * 7);
    return v;
  }
  // What a song does not name has its normal value: it was made before that existed. A song without patterns is from before
  // 0.12: its steps were parameters, and become patterns here.
  void Loading(bool begins) {
    if (begins) { arm_all_ = true; std::fill(seen_, seen_ + kNumHost, 0); named_ = false; loading_ = true; return; }
    if (!loading_.exchange(false)) return;
    std::vector<float> v(kNumHost);
    for (int i = 0; i < kNumHost; ++i) {
      int part, at;
      FromHost(i, &part, &at);
      v[i] = seen_[i] ? want_[i].load() : DefaultOf(part, at);
    }
    if (!named_) {
      Bank bank;
      if (IsOld(v.data())) Convert(v.data(), &bank);
      std::vector<Fresh> all;
      for (int i = 0; i < kNumStates; ++i) all.push_back({ i, bank.Get(i / kNumParts, i % kNumParts) });
      { const std::lock_guard<std::mutex> l(text_lock_); for (const Fresh& f : all) text_[f.at] = f.pattern.empty() ? "" : WritePattern(f.pattern); }
      const std::lock_guard<std::mutex> l(fresh_lock_);
      fresh_.swap(all);
    }
    for (int i = 0; i < kNumHost; ++i) want_[i] = v[i];
    changed_ = true;
  }

  float getParameterValue(uint32_t i) const override {
    if (i < uint32_t(kNumHost)) return want_[i];
    const int o = int(i) - kNumHost;
    return float(o == OUT_VOICES ? engine_.SoundingMask() : o == OUT_PATTERN ? engine_.playing_pattern() + 1 : o >= OUT_USED ? UsedWord(o - OUT_USED) : o >= OUT_KEY ? engine_.key_event(o - OUT_KEY) : o == OUT_BUTTONS ? engine_.buttons() : engine_.position(o - OUT_STEP));
  }
  void setParameterValue(uint32_t i, float v) override {
    if (i >= uint32_t(kNumHost)) return;
    int part, at;
    FromHost(int(i), &part, &at);
    const ParamInfo& p = kParams[at];
    if (!(v >= p.min)) v = p.min;       // also catches NaN
    if (v > p.max) v = p.max;
    want_[i] = IsStepped(p.kind) ? roundf(v) : v;
    seen_[i] = 1;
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
    if (arm_all_.exchange(false)) engine_.ArmAll();
    if (fresh_lock_.try_lock()) {        // otherwise the next time
      for (const Fresh& f : fresh_) engine_.SetPattern(f.at / kNumParts, f.at % kNumParts, f.pattern);
      for (const ArmSteps& a : arm_) engine_.Arm(a.pattern, a.part, a.first, a.count);
      fresh_.clear(); arm_.clear();                     // keeps its memory
      fresh_lock_.unlock();
    }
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
  struct Fresh { int at; PartPattern pattern; };
  std::vector<Fresh> fresh_;       // patterns on their way to the engine
  struct ArmSteps { int pattern, part, first, count; };
  std::vector<ArmSteps> arm_;      // after them
  std::atomic<bool> arm_all_{false}; std::atomic<int> shown_{0};
  std::mutex fresh_lock_;
  std::string text_[kNumStates];   // the patterns as the host saves them
  mutable std::mutex text_lock_;
  std::atomic<char> seen_[kNumHost] = {};      // named by the song that is being loaded
  std::atomic<bool> loading_{false}, named_{false};
  Engine engine_;
  Resampler out_;
  const bool alone_;       // the program without a host: only the sequencer's own clock
  DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(XxlPlugin)
};

Plugin* createPlugin() { return new XxlPlugin(); }

END_NAMESPACE_DISTRHO
