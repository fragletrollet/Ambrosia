// What the table in the help box says about each choice of a list. No names in here: they come from the same place as on the display, so a new
// name or another grouping follows by itself. Texts: at most 92 characters, two lines of 46 on the 256 x 64 display.
#pragma once
namespace lists {

struct Text { int value; const char* text; };
struct Model { const char* text; const char* knobs; };      // what it is; what HARMONICS, TIMBRE and MORPH do in it

// F_MODEL, 0 to 26. In four columns: the three banks of lights, and what comes after them.
const Model kModels[27] = {
  { "Two oscillators with variable waveform and hard sync", "H: detune. T: pulse width, sync. M: triangle to saw" },
  { "Triangle through a waveshaper and a wavefolder", "H: shaper curve. T: folder gain. M: asymmetry" },
  { "Two sine operators in phase modulation", "H: frequency ratio. T: modulation index. M: feedback" },
  { "Two formants, synchronised to the note", "H: formant 2 / formant 1. T: formant 1 frequency. M: width" },
  { "Additive: sum of harmonic sines", "H: number of peaks. T: position of the peak. M: width of the peak" },
  { "8 banks of 8 x 8 waves", "H: bank. T: row. M: column" },
  { "Chord generator: organ, string machine, wavetable", "H: chord. T: inversion. M: waveform" },
  { "Speech synthesis: formants, phonemes, stored words", "H: method and word bank. T: formant shift. M: phoneme or word" },
  { "Swarm of 8 enveloped saw oscillators", "H: pitch spread. T: grain density. M: grain length" },
  { "Clocked noise through a resonant filter", "H: LP, BP, HP. T: clock frequency. M: resonance" },
  { "Random pulses through all-pass or band-pass filters", "H: frequency spread. T: density. M: diffusion, resonance" },
  { "Plucked string: 3 voices, comb filter with dispersion", "H: inharmonicity. T: excitation brightness. M: decay" },
  { "Struck resonator: bank of modes", "H: mode spacing. T: excitation brightness. M: decay" },
  { "Bass drum", "H: attack FM, overdrive. T: brightness. M: decay" },
  { "Snare drum", "H: tone / noise. T: balance of the modes. M: decay" },
  { "Hi-hat", "H: metallic / noise. T: high-pass. M: decay" },
  { "Virtual analog through a resonant low-pass", "H: resonance, slope. T: cutoff. M: waveform, sub" },
  { "Phase distortion and phase modulation", "H: distortion frequency. T: amount. M: asymmetry" },
  { "Six-operator FM, patches 1 to 32", "H: patch. T: modulator level. M: envelope time" },
  { "Six-operator FM, patches 33 to 64", "H: patch. T: modulator level. M: envelope time" },
  { "Six-operator FM, patches 65 to 96", "H: patch. T: modulator level. M: envelope time" },
  { "Elliptic path across a two-dimensional function", "H: terrain. T: path radius. M: path offset" },
  { "Chords of saws through filter and chorus", "H: chord. T: cutoff, chorus. M: registration" },
  { "Square waves with arpeggiator", "H: chord. T: inversion or arpeggio. M: pulse width, sync" },
  { "Recordings on a dial. Shared by all voices", "H: station. T: start position. M: detuning" },
  { "Recorded pianos and drums, one sample per key", "H: wow, flutter, noise. T: brightness. M: mechanics, or decay of DRUMS" },
  { "Additive: up to 512 sine partials per voice", "H: chord. T: cutoff. M: pulls the partials towards the chord" },
};

// FX. First the type, then each mode: FX_TYPE with FX_PROGRAM or FX_QUALITY, as they are stored.
enum { ANY = -1 };
struct Fx { int type, program, quality; const char* text; };
const Fx kFx[] = {
  // what a stored type is. The line for a mode comes after it in the box
  { FX_GRAINS, ANY, ANY, "Granular: plays short overlapping pieces of its recording buffer" },
  { FX_GRAINS, ANY, 0, "48 kHz, 16-bit, buffer 4 s" },
  { FX_GRAINS, ANY, 1, "32 kHz, 12-bit, buffer 8 s" },
  { FX_GRAINS, ANY, 2, "24 kHz, 12-bit, tape saturation, buffer 10.7 s" },
  { FX_GRAINS, ANY, 3, "24 kHz, 8-bit, wow, flutter and noise, buffer 16 s" },
  { FX_WORN, worn::ECHOES, ANY, "Delay with a processor in the feedback path" },
  { FX_WORN, worn::ECHOES, 0, "Frequency shifter in the loop: each repeat is displaced by the same number of Hz" },
  { FX_WORN, worn::ECHOES, 1, "Six delay lines tuned to the played notes: string to echo" },
  { FX_WORN, worn::ECHOES, 2, "2 to 12 modulated taps with diffusion: chorus to multiple echoes" },
  { FX_ODDCOAST, FX_REWIND, ANY, "Reverb tail cut into segments, each played backwards. Pitch and delay adjustable" },
  { FX_WORN, worn::ROUGHS, ANY, "Turntable: clicks, warp and wear repeat with each revolution" },
  { FX_WORN, worn::ROUGHS, 0, "33 rpm, wide band, cabinet resonance" },
  { FX_WORN, worn::ROUGHS, 1, "78 rpm, narrow band, horn resonance" },
  { FX_WORN, worn::WRECKS, ANY, "Faulty codecs, telephones and receivers" },
  { FX_WORN, worn::WRECKS, 0, "Low bit rate codec with lost and repeated frames" },
  { FX_WORN, worn::WRECKS, 1, "8 kHz speech codec with lost frames, small loudspeaker" },
  { FX_WORN, worn::WRECKS, 2, "Overloaded amplifier with 217 Hz telephone interference" },
  { FX_WORN, worn::WRECKS, 3, "Mistuned single-sideband receiver with fading and static" },
  { FX_WORN, worn::BENTS, ANY, "Bends the pitch of everything at each note, with distortion and reverb" },
  { FX_WORN, worn::BENTS, 0, "Dip at the start of the note, then vibrato" },
  { FX_WORN, worn::BENTS, 1, "3 semitones lower, reduced sample rate and bits" },
  { FX_WORN, worn::BENTS, 2, "Slow wow, flutter and dropouts" },
  { FX_WORN, worn::BENTS, 3, "Falls up to 11 semitones after the start of the note" },
  { FX_WORN, worn::REELS, ANY, "Tape: records the sound with reverb and hiss, then plays it at variable speed" },
  { FX_WORN, worn::REELS, 0, "One machine: saturation, wow, flutter" },
  { FX_WORN, worn::REELS, 1, "Two machines, slightly detuned, left and right" },
  { FX_WORN, worn::REELS, 2, "Steel wire, 95 Hz to 4.3 kHz, print-through" },
  { FX_WORN, worn::REELS, 3, "Loop that loses treble and level with every pass" },
  { FX_ODDCOAST, FX_VOID, ANY, "Reverb. Decay 22 s at default, no swell" },
  { FX_ODDCOAST, FX_FOSSIL, ANY, "Reverb that swells for 0.54 s, then decays in 2.5 s" },
  { FX_ODDCOAST, FX_GONG, ANY, "Dense plate reverb, high-pass 145 Hz, swell 0.27 s, decay 5.4 s" },
  { FX_ODDCOAST, FX_VELVET, ANY, "Hall reverb with modulated delay lines, decay 7 s" },
  { FX_ODDCOAST, FX_DAWN, ANY, "Reverb that rises one octave with each pass" },
  { FX_ODDCOAST, FX_UNDERTOW, ANY, "Reverb that falls one octave with each pass" },
  { FX_ODDCOAST, FX_WILT, ANY, "Reverb that falls 22 cents with each pass" },
  { FX_ODDCOAST, FX_MIST, ANY, "FFT reverb: each frequency decays on its own. No single echoes" },
  { FX_ODDCOAST, FX_SILT, ANY, "Ping-pong delay whose repeats are diffused more with each pass" },
  { FX_ODDCOAST, FX_EMPTY, ANY, "No processing. The signal passes unchanged" },
  { FX_SPRINGS, ANY, ANY, "Spring reverb, and ten strings tuned to the played notes" },
  { FX_SPRINGS, ANY, 0, "6 springs per channel, 14 to 37 ms" },
  { FX_SPRINGS, ANY, 1, "2 springs per channel, 30 and 38 ms" },
  { FX_SPRINGS, ANY, 2, "2 springs per channel, 35 and 44 ms" },
  { FX_SPRINGS, ANY, 3, "4 springs per channel, 19 to 100 ms" },
};

// AMP_TYPE. The circuits of VACTROL (AMP_VACTROL) stand beside it, as modes.
const Text kAmp[] = { { 0, "VCA. RESPONSE: exponential to linear" }, { 1, "Low-pass gate with simulated LDR" }, { 2, "VCA that follows the level of OSC B" }, { 3, "Compressor after the VCA. RESPONSE: threshold" } };
const Text kCircuits[] = { { VACTROL_ORIGINAL, "Generic vactrol: VCA, and lowers the cutoff of FILTER 1" }, { CELLS_BOTH, "Diode circuit: level and cutoff. Replaces FILTER 1" }, { CELLS_VOLUME, "Diode circuit: level only. FILTER 1 remains active" }, { CELLS_FILTER, "Diode circuit: cutoff only. Replaces FILTER 1" } };
// ENV1_TYPE. STAGES: its three segment types, RADAR: its eight curves, as modes.
const Text kEnv[] = { { 0, "Attack, decay, sustain, release, with delay and hold" }, { 1, "1 to 6 segments, each a ramp, a step or a hold. Can loop" }, { 2, "Rise and fall with adjustable ratio, curve and folding. Can loop" }, { 3, "8 stored curves, crossfaded with SHAPE. Can loop" } };
const Text kSegments[] = { { 0, "Moves to a level in the set time" }, { 1, "Takes the level of the slider, with portamento" }, { 2, "Keeps its level for the set time" } };
const char* const kCurves[8] = { "15 pulses, closer and weaker", "12 pulses at irregular intervals", "Rectangular bursts", "Slow rise, gap, second pulse", "Damped oscillation", "Smooth rise and fall with ripple", "10 levels: minor arpeggio at a depth of 24 semitones", "18 sawtooth segments" };
// F_FILTER2 by VFX_TYPE
const Text kFilter2[] = { { 0, "Off" }, { 1, "Phaser with endless sweep" }, { 2, "Vowel filter" }, { 3, "8-stage phaser with LDRs. DRY MIX on page 3" }, { 4, "40-band filter bank as a low-pass, 48 dB/oct, with moving bands" } };
// MOD1_TYPE
const Text kMotions[] = { { 0, "Rise and fall with adjustable ratio, curve and folding" }, { 1, "Random steps: loop, distribution, slew" }, { 2, "Smooth random curve" }, { 3, "Driven pendulum: periodic to chaotic" }, { 4, "Bursts of 1 to 12 pulses" }, { 5, "Ringing resonator, struck once per period" }, { 6, "Three sines that beat against each other" } };
// BODY_TYPE
const Text kBodies[] = { { 0, "Off" }, { 1, "Wooden bar, free ends" }, { 2, "Clay pot: short, pitch falls at the strike" }, { 3, "Metal plate: dense, long decay" }, { 4, "Two steel strings" }, { 5, "Clamped metal tongue" }, { 6, "Bowed string with wooden body. ENV 1 is the bow" } };
}  // namespace lists
