#include "DistrhoPlugin.hpp"
#include "extra/ScopedDenormalDisable.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "DistrhoPluginUtils.hpp"
#include "core/banks.h"
#include "core/engine.h"
#include "core/preset_file.h"
#include "plugin/library.h"
#include "plugin/stations.h"

START_NAMESPACE_DISTRHO

using namespace xxl;

// What the engine tells the panel: voices sounding, place in the sequence of each part, what presses SEED and FREEZE, the last keys
// played, and the one-shots that have fired in the part and pattern the panel shows: three bits for a step, seven steps in a word,
// and in the last word also which part (from bit 3) and pattern (from bit 6) it is.
enum { OUT_VOICES, OUT_STEP, OUT_BUTTONS = OUT_STEP + kNumParts, OUT_KEY, OUT_USED = OUT_KEY + Engine::kKeyEvents, kUsedWords = 10, OUT_PATTERN = OUT_USED + kUsedWords, OUT_FRAME, kNumOutputs };
// The patterns are kept as text, one for each pattern and part: the state of the plugin. One more only carries messages from
// the panel to the engine, "number what", and is saved empty: see Message.
enum { kNumStates = kNumPatterns * kNumParts };
// After the patterns: the user's wavetable banks, "waves1" to "waves8". Empty: the bank that is built in.
// Last "frame": the other end of FRAMES, see core/frames.h. Empty: there is none.
// Then "radio": the names of the recordings for RADIO. "*53": those that are built in. What older songs have, "*", "*CHAMBER", "*VOICES", "*SOUL" or nothing, is in core/radio.cc.

class XxlPlugin : public Plugin {
 public:
  XxlPlugin() : Plugin(kNumHost + kNumOutputs, 0, kNumStates + WaveSet::kMax + 4), alone_(strstr(getPluginFormatName(), "Standalone") != NULL) { 
    for (int i = 0; i < kNumHost; ++i) want_[i] = engine_.Get(i);
    for (int i = 0; i < WaveSet::kMax; ++i) bank_[i] = ReadyBank(i);
    new_waves_ = true;
    if (alone_) {        // the program goes on where it was left, but silent
      std::vector<float> v(kNumHost);
      std::string text;
      Bank bank; Waves waves; StationList list;
      if (library::ReadSession(&text) && ReadSetup(text, v.data(), &bank, &waves, &list)) {
        list_ = list;
        SetThere(ThereIn(text));
        for (int i = 0; i < WaveSet::kMax; ++i) if (waves.at[i]) SetWaves(i, WriteWave(*waves.at[i]));
        for (int i = 0; i < kNumStates; ++i) { engine_.pattern(i / kNumParts, i % kNumParts) = bank.Get(i / kNumParts, i % kNumParts); text_[i] = WritePattern(engine_.pattern(i / kNumParts, i % kNumParts)); }
        v[SEQ_PLAY] = 0;
        for (int i = 0; i < kNumHost; ++i) want_[i] = v[i];
        changed_ = true;
      }
    }
    out_.Init(48000.0, 48000.0);
    sampleRateChanged(getSampleRate());
    loader_ = std::thread([this] { Loader(); });
  }
  ~XxlPlugin() override { quit_ = stop_ = true; loader_.join(); }

 protected:
  const char* getLabel() const override { return "Ambrosia"; }
  const char* getDescription() const override { return "Sixteen-voice synthesizer, the software version of a DIY hardware design"; }
  const char* getMaker() const override { return "Unknown Cause"; }
  const char* getLicense() const override { return "GPL-3.0-or-later"; }
  uint32_t getVersion() const override { return d_version(0, 36, 0); }

  void initParameter(uint32_t i, Parameter& q) override {
    if (i >= uint32_t(kNumHost)) {
      const int o = int(i) - kNumHost;
      q.hints = kParameterIsOutput | kParameterIsInteger;
      if (o == OUT_FRAME) { q.hints = kParameterIsOutput; q.name = "Frame now"; q.symbol = "FRAME_NOW"; q.ranges.def = 0; q.ranges.min = 0; q.ranges.max = 1; return; }
      if (o == OUT_VOICES) { q.name = "Voices sounding"; q.symbol = "VOICES_SOUNDING"; }
      else if (o == OUT_PATTERN) { q.name = "Pattern playing"; q.symbol = "PATTERN_PLAYING"; }
      else if (o >= OUT_USED) { q.name = "One-shots used " + String(o - OUT_USED + 1); q.symbol = "ONE_SHOTS_USED_" + String(o - OUT_USED + 1); }
      else if (o >= OUT_KEY) { q.name = "Key event " + String(o - OUT_KEY + 1); q.symbol = "KEY_EVENT_" + String(o - OUT_KEY + 1); }
      else if (o == OUT_BUTTONS) { q.name = "Effects buttons playing"; q.symbol = "FX_BUTTONS_PLAYING"; }
      else { q.name = "P" + String(o) + " Step playing"; q.symbol = "P" + String(o) + "_STEP_PLAYING"; }
      q.ranges.def = 0; q.ranges.min = 0; q.ranges.max = o == OUT_VOICES ? 2162687 : o >= OUT_USED ? 2097151 : o >= OUT_KEY ? 8388607 : o == OUT_BUTTONS ? 15 : int(kMaxSteps);
      return;
    }
    int part, at;
    FromHost(int(i), &part, &at);
    const ParamInfo& p = kParams[at];
    q.hints = kParameterIsAutomatable; q.name = p.name; q.symbol = p.symbol;
    if (part) { q.name = "P" + String(part + 1) + " " + p.name; q.symbol = "P" + String(part + 1) + "_" + p.symbol; }
    q.ranges.def = DefaultOf(part, at); q.ranges.min = p.min; q.ranges.max = HostMax(at);
    if ((at >= STEP1_ON && at <= STEP16_BRANCH) || at == SEQ_MODE || at == SEQ_BRANCH || at == KEYS_CHANCE || at == KEYS_BRANCH || (at >= STEP1_CV1 && at < SLOT17_SRC)) q.hints = kParameterIsHidden;      // only songs from before 0.12 have something here
    if (!IsStepped(p.kind)) return;
    if (p.kind == K_DEST) {      // the later ones sit between the first, so these are not whole numbers, see ToHost
      ParameterEnumerationValue* v = new ParameterEnumerationValue[kNumDestinations];
      for (int k = 0; k < kNumDestinations; ++k) { v[k].value = ToHost(at, float(k)); v[k].label = kDestinations[k].name; }
      static_assert(kHostDestinations <= 200, "the count is a byte");
      q.enumValues.count = uint8_t(std::min(255, kNumDestinations)); q.enumValues.restrictedMode = false; q.enumValues.values = v;
      return;
    }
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
    if (i == kNumStates + WaveSet::kMax) { s.key = "radio"; s.label = "Recordings for RADIO"; s.defaultValue = "*53"; return; }
    if (i == kNumStates + WaveSet::kMax + 1) { s.key = "panel"; s.label = "Message from the panel"; return; }
    if (i == kNumStates + WaveSet::kMax + 2) { s.key = "frame"; s.label = "The other end of FRAME"; return; }
    if (i == kNumStates + WaveSet::kMax + 3) { s.key = "names"; s.label = "Names of the presets"; return; }      // only for the panel
    if (i >= kNumStates) { s.key = "waves" + String(i - kNumStates + 1); s.label = "Wavetable bank " + String(i - kNumStates + 1); return; }
    s.key = "pattern" + String(i / kNumParts + 1) + "-" + String(i % kNumParts + 1);
    s.label = "Pattern " + String(i / kNumParts + 1) + ", part " + String(i % kNumParts + 1);
  }
  void setState(const char* key, const char* text) override {
    if (!strcmp(key, "loading")) { Loading(text[0] == '1'); return; }      // from our change to DPF, before and after a song sets everything
    if (!strcmp(key, "panel")) { Message(text); return; }
    if (!strcmp(key, "names")) { named_presets_ = true; const std::lock_guard<std::mutex> l(text_lock_); names_ = text; return; }
    if (!strcmp(key, "frame")) { frame_named_ = true; SetThere(text); return; }
    if (!strcmp(key, "radio")) { radio_named_ = true; SetStations(text); return; }
    int i, k;
    if (sscanf(key, "waves%d", &i) == 1) { if (i >= 1 && i <= WaveSet::kMax) { waves_named_[i - 1] = true; SetWaves(i - 1, text); } return; }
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
    if (!strcmp(key, "names")) { const std::lock_guard<std::mutex> l(text_lock_); return String(names_.c_str()); }
    if (!strcmp(key, "frame")) { const std::lock_guard<std::mutex> l(text_lock_); return String(there_ ? WriteThere(*there_).c_str() : ""); }
    if (!strcmp(key, "radio")) { const std::lock_guard<std::mutex> l(text_lock_); return String(WriteStations(list_).c_str()); }
    int i, k;
    if (sscanf(key, "waves%d", &i) == 1 && i >= 1 && i <= WaveSet::kMax) { const std::lock_guard<std::mutex> l(text_lock_); return String(wave_text_[i - 1].c_str()); }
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
    // "3 there 120 .5": the other end of FRAMES has this value for this parameter. "3 steps 0 ...": and these steps in part 1.
    float v = 0; int skip = 0;
    if (sscanf(text + at, "there %d %f", &i, &v) == 2) {
      if (i < 0 || i >= kNumHost) return;
      int part, p; FromHost(i, &part, &p); const ParamInfo& q = kParams[p];
      if (!(v >= q.min)) v = q.min; if (v > q.max) v = q.max; if (IsStepped(q.kind)) v = roundf(v);
      EditThere([&](There& t) { t.v[i] = v; }); return;
    }
    if (sscanf(text + at, "steps %d %n", &k, &skip) == 1) { PartPattern p; if (k >= 0 && k < kNumParts && skip && ReadPattern(text + at + skip, &p)) EditThere([&](There& t) { t.pattern[k] = p; }); return; }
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
  // Never on the audio thread: a bank takes some milliseconds to get ready. run() only takes over where the banks are.
  void SetWaves(int i, const std::string& text) {
    { const std::lock_guard<std::mutex> l(text_lock_); if (wave_text_[i] == text) return; }
    WaveFile w;
    std::shared_ptr<std::vector<int16_t>> mine;
    if (ReadWave(text, &w)) { mine = std::make_shared<std::vector<int16_t>>(wave::kBankSize); wave::Expand(w.raw.data(), mine->data()); }
    { const std::lock_guard<std::mutex> l(text_lock_); wave_text_[i] = mine ? text : ""; }
    const std::lock_guard<std::mutex> l(fresh_lock_);
    if (mine) keep_.push_back(mine);
    bank_[i] = mine ? mine->data() : ReadyBank(i);
    new_waves_ = true;
    // What the engine has let go, and nobody waits for.
    keep_.erase(std::remove_if(keep_.begin(), keep_.end(), [&](const std::shared_ptr<std::vector<int16_t>>& k) {
      for (int j = 0; j < WaveSet::kMax; ++j) if (k->data() == bank_[j] || k->data() == playing_[j]) return false;
      return true;
    }), keep_.end());
  }
  // ---- FRAMES: the other end, and what it takes ----
  void SetThere(const std::string& text) { auto t = std::make_shared<There>(); if (!ReadThere(text, t.get())) t = nullptr; PutThere(t); }
  template <class F> void EditThere(F f) {
    std::shared_ptr<There> t;
    { const std::lock_guard<std::mutex> l(text_lock_); if (!there_) return; t = std::make_shared<There>(*there_); }
    f(*t); PutThere(t);
  }
  void PutThere(const std::shared_ptr<There>& t) {
    bool radio = false, piano = false;
    if (t) for (int k = 0; k < kNumParts; ++k) for (int p : { OSC_A_RADIO, OSC_B_RADIO }) { radio |= IsRadio(t->v[HostIndex(k, p)]); piano |= IsPiano(t->v[HostIndex(k, p)]); }
    there_radio_ = radio; there_piano_ = piano;
    std::shared_ptr<Engine::Away> fresh;
    bool first; { const std::lock_guard<std::mutex> l(text_lock_); first = t && !there_; there_ = t; }
    if (first) { fresh = std::make_shared<Engine::Away>(); fresh->there = *t; }      // a second inside for all voices. It takes a moment
    std::shared_ptr<Engine::Away> old; std::shared_ptr<const There> was;      // let go of after the lock
    const std::lock_guard<std::mutex> l(fresh_lock_);
    was = next_there_; next_there_ = t; new_there_ = true;
    if (first) { old = next_away_; next_away_ = fresh; new_away_ = true; }
    else if (!t) { old = next_away_; next_away_ = nullptr; new_away_ = true; }
  }
  // ---- the recordings for RADIO ----
  void SetStations(const std::string& text) { const StationList l = ReadStations(text); const std::lock_guard<std::mutex> lock(text_lock_); if (l == list_) return; list_ = l; stale_ = stop_ = true; }
  bool UsesRadio() const { if (there_radio_) return true; for (int k = 0; k < kNumParts; ++k) for (int p : { OSC_A_RADIO, OSC_B_RADIO }) if (IsRadio(want_[HostIndex(k, p)])) return true; return false; }
  bool UsesPiano() const { if (there_piano_) return true; for (int k = 0; k < kNumParts; ++k) for (int p : { OSC_A_RADIO, OSC_B_RADIO }) if (IsPiano(want_[HostIndex(k, p)])) return true; return false; }
  void LoadPianos() { if (!pianos_) pianos_ = &BuiltInPianos(); }      // shared by all copies of the plugin, and never freed
  // Brings them into memory, and leaves them for run(). Only one thread at a time.
  void LoadStations() {
    const std::lock_guard<std::mutex> one(load_lock_);
    StationList l;
    { const std::lock_guard<std::mutex> lock(text_lock_); if (!stale_) return; l = list_; stale_ = stop_ = false; }
    const std::shared_ptr<stations::Loaded> got = stations::Load(l, &stop_);
    if (!got) return;                                 // another list has come in the meantime
    std::shared_ptr<stations::Loaded> old;            // let go of after the lock
    const std::lock_guard<std::mutex> lock(fresh_lock_);
    old.swap(next_stations_); next_stations_ = got; new_stations_ = true;
  }
  // They take a lot of memory, so only when an oscillator has RADIO for the first time. Steps can also choose it.
  void Loader() {
    while (!quit_) {
      if (stale_ && (radio_used_ || UsesRadio())) { radio_used_ = true; try { LoadStations(); } catch (const std::exception&) {} }      // no memory: silence
      if (!pianos_ && (wants_pianos_ || UsesPiano())) try { LoadPianos(); } catch (const std::exception&) {}
      { std::shared_ptr<stations::Loaded> old; const std::lock_guard<std::mutex> lock(fresh_lock_); if (!new_stations_) old.swap(next_stations_); }
      { std::shared_ptr<Engine::Away> old; const std::lock_guard<std::mutex> lock(fresh_lock_); if (!new_away_) old.swap(next_away_); }      // what run() has let go
      std::this_thread::sleep_for(std::chrono::milliseconds(60));
    }
  }
  // What a song does not name has its normal value: it was made before that existed. A song without patterns is from before
  // 0.12: its steps were parameters, and become patterns here.
  void Loading(bool begins) {
    if (begins) { arm_all_ = true; std::fill(seen_, seen_ + kNumHost, 0); named_ = false; for (auto& w : waves_named_) w = false; radio_named_ = frame_named_ = named_presets_ = false; loading_ = true; return; }
    if (!loading_.exchange(false)) return;
    for (int i = 0; i < WaveSet::kMax; ++i) if (!waves_named_[i]) SetWaves(i, "");
    if (!radio_named_) SetStations(WriteStations(StationList()));      // from before RADIO
    if (!frame_named_) SetThere("");
    if (!named_presets_) { const std::lock_guard<std::mutex> l(text_lock_); names_.clear(); }
    std::vector<float> v(kNumHost);
    for (int i = 0; i < kNumHost; ++i) {
      int part, at;
      FromHost(i, &part, &at);
      v[i] = seen_[i] ? want_[i].load() : MissingOf(part, at);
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
    if (UsesPiano()) LoadPianos();
    if (UsesRadio()) LoadStations();      // before the song goes on, so that it can be written to a file at once
  }

  float getParameterValue(uint32_t i) const override {
    if (i < uint32_t(kNumHost)) { int part, at; FromHost(int(i), &part, &at); return ToHost(at, want_[i]); }
    const int o = int(i) - kNumHost;
    if (o == OUT_FRAME) return engine_.frame();
    return float(o == OUT_VOICES ? engine_.SoundingMask() + 65536 * engine_.Sounding() : o == OUT_PATTERN ? engine_.playing_pattern() + 1 : o >= OUT_USED ? UsedWord(o - OUT_USED) : o >= OUT_KEY ? engine_.key_event(o - OUT_KEY) : o == OUT_BUTTONS ? engine_.buttons() : engine_.position(o - OUT_STEP));
  }
  void setParameterValue(uint32_t i, float v) override {
    if (i >= uint32_t(kNumHost)) return;
    int part, at;
    FromHost(int(i), &part, &at);
    const ParamInfo& p = kParams[at];
    v = OfHost(at, v);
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
    if (!piano_set_ && pianos_) { piano_set_ = true; engine_.SetPianos(pianos_); }
    wants_pianos_ = engine_.wants_pianos();
    if (fresh_lock_.try_lock()) {        // otherwise the next time
      for (const Fresh& f : fresh_) engine_.SetPattern(f.at / kNumParts, f.at % kNumParts, f.pattern);
      for (const ArmSteps& a : arm_) engine_.Arm(a.pattern, a.part, a.first, a.count);
      fresh_.clear(); arm_.clear();                     // keeps its memory
      if (new_away_) { new_away_ = false; engine_.SetAway(next_away_.get()); next_away_.swap(away_); }      // freed by Loader
      if (new_there_ && away_ && next_there_) {      // only numbers are copied, nothing is allocated
        new_there_ = false; There& t = away_->there; const There& n = *next_there_;
        t.whole = n.whole; t.parts = n.parts; std::copy(n.v, n.v + kNumHost, t.v); std::copy(n.pattern, n.pattern + kNumParts, t.pattern); engine_.ThereChanged();
      }
      if (new_waves_) {
        new_waves_ = false;
        WaveSet set; set.count = WaveSet::kMax;
        for (int i = 0; i < set.count; ++i) set.bank[i] = playing_[i] = bank_[i];
        engine_.SetWaves(&set);
      }
      if (new_stations_) { new_stations_ = false; engine_.SetStations(&next_stations_->set); next_stations_.swap(stations_); }      // freed by Loader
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
  const int16_t *bank_[WaveSet::kMax], *playing_[WaveSet::kMax] = {};      // the banks as they are to be, and as the engine has them
  bool new_waves_ = false;                                                 // these three under fresh_lock_
  std::vector<std::shared_ptr<std::vector<int16_t>>> keep_;
  std::string wave_text_[WaveSet::kMax];                                   // as the host saves them, under text_lock_
  std::atomic<bool> waves_named_[WaveSet::kMax] = {};
  StationList list_;                                                       // under text_lock_
  std::shared_ptr<stations::Loaded> next_stations_, stations_;             // on the way to run() or back, and in use. With new_stations_ under fresh_lock_
  bool new_stations_ = false;
  std::shared_ptr<There> there_;                                           // the other end of FRAMES, or null, under text_lock_
  std::shared_ptr<const There> next_there_; std::shared_ptr<Engine::Away> next_away_, away_;      // on the way to run() or back, and in use
  bool new_there_ = false, new_away_ = false;                              // these under fresh_lock_
  std::atomic<bool> there_radio_{false}, there_piano_{false}, frame_named_{false};
  std::atomic<const PianoSet*> pianos_{nullptr}; std::atomic<bool> wants_pianos_{false}; bool piano_set_ = false;
  std::atomic<bool> stale_{true}, stop_{false}, quit_{false}, radio_used_{false}, radio_named_{false}, named_presets_{false}; std::string names_;
  std::mutex load_lock_; std::thread loader_;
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
