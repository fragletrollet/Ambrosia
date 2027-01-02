# The one table of help texts. python3 tools/help_texts.py plugin/res/layout.h plugin/tips.h writes the table for the plugin, and
# stops if a line is too long or a control has none. Written once, as the box at the pointer shows it; the hardware display shows it in capitals.
# K: names of the controls in plugin/res/layout.h. T: the name printed on the panel. What: always true.
# Now: the first line whose condition holds is shown under it. Conditions are written for the programmer.
# Language: engineering terms, units and ranges, as few words as possible. No analogies. See NAMES.md for the names.
import json, re, sys, os
MAX=92        # two lines of 46 characters on the 256 x 64 display
H=[]
def K(keys, t, what, *now): H.append(dict(keys=keys if isinstance(keys,list) else [keys], title=t, text=what, now=[dict(zip(('if','say'),n)) for n in now]))
NOSRC='No source assigned. Press SOURCE, select one'
EMPTY='Slot empty. Turning the knob assigns LFO 1'
OFF1=('chosen slot is 1 and its source is OFF',NOSRC); OFF2=('chosen slot is 2 or 3 and empty',EMPTY)
MUTEB=("OSC L LEVEL = 0, its VCA CV depth = 0, RM LEVEL and RM VCA CV depth = 0","Inaudible: LEVEL and VCA CV of this oscillator are 0 in MIX / RM")
for L in 'AB':
    M=(MUTEB[0].replace(' L ',f' {L} '),MUTEB[1])
    R=f'OSC {L} plays RADIO'; Q=f'OSC {L} plays PIANO'; S=f'OSC {L} plays SHOAL'; D=f'OSC {L} plays DRUMS'
    K(f'{L} frequency','FREQUENCY',f'Pitch of OSC {L}, semitones. FINE: display knob 1, page TUNING',M,(R,'WAV PLAYER: playback speed. Centre = 1x'))
    for n,r,w,z,y,d in (('harmonics','WAV PLAYER: station, 82 in 9 banks. BANK, WAV folder: page MAIN','WAVETABLE, CLEAN: bank 1 to 8, 64 waves each, interpolated. WAV import: page MAIN','PIANO: wow, flutter, hiss and dropouts. Instrument: page PIANO','ADDITIVE: target chord for the partials','DRUMS: wow, flutter, hiss and dropouts'),('timbre','WAV PLAYER: start position','WAVETABLE: X position in the 8 x 8 bank','PIANO: spectral tilt. Centre = as recorded','ADDITIVE: cutoff of a steep low-pass over the partials','DRUMS: spectral tilt. Centre = as recorded'),('morph','WAV PLAYER: detuning. Above 10 %: static and adjacent station. 100 %: adjacent only','WAVETABLE: Y position in the 8 x 8 bank','PIANO: level of damper and pedal noise','ADDITIVE: partials converge from the harmonic series to the chord over seconds','DRUMS: decay. Fully right = as recorded')):
        K(f'{L} {n}',n.upper(),'Model-dependent timbre parameter',M,(R,r),(D,d),(Q,z),(S,y),(f'OSC {L} plays CLEAN',w))
    K(f'{L} model 1-8','MODEL','Next model: teal bank, then WAV PLAYER, PIANO, ADDITIVE. Symbols are clickable',M)
    K(f'{L} model 9-16','MODEL','Next model: pink bank, then amber bank (models 17 to 24)',M)
    for n in ('timbre','morph'): K(f'{L} {n} mod','MOD',f'Attenuverter: source to {n.upper()}. Centre = 0, left = inverted',OFF1,OFF2,M)
    K(f'{L} FM','FM','Attenuverter: source to pitch. Audio rate in slot 1. Centre = 0',OFF1,OFF2,M)
for k,n in (('A','OSC A'),('B','OSC B'),('A x B','A x B, four-quadrant ring modulation')):
    K(f'multiply {k} gain','LEVEL',f'Bipolar gain of {n}. Centre = 0, left = inverted phase')
K('multiply POST gain','LEVEL','Gain of the VCA after the filter. Fully right = unity, centre = 0',('POST LEVEL = 0 and POST VCA CV depth = 0','Part is silent: gain = 0'))
K([f'multiply {k} mod' for k in ('A','B','A x B','POST')],'VCA CV','Attenuverter: source to this VCA. Audio rate in slot 1 = AM / RM. Centre = 0',OFF1,OFF2)
K('filter frequency','FREQUENCY','Cutoff / centre frequency of the filter',('the vactrol is amp and filter','DIODE LPG active: cutoff at full cell conduction'))
K('filter resonance','RESO','Resonance. Self-oscillates above 90 %',('the vactrol filters','DIODE VCF active: self-oscillates from 60 %, limited by diodes in the feedback path'))
K('filter mode','MODE','Continuous response: low-pass, band-pass, high-pass')
K('filter mod','MOD','Attenuverter: source to cutoff. Centre = 0',('chosen slot is 1 or 2 and its source is OFF',NOSRC),('chosen slot is 3 and empty',EMPTY))
K('filter key tracking','KEY','Keyboard tracking of the cutoff. 100 % = 1 octave per octave')
K('filter drive','DRIVE','Gain into the filter input stage',('the vactrol filters','DIODE VCF active: high input level suppresses the resonance. Threshold near 70 %'))
K('amp response','RESPONSE','Response of the amp. Function depends on TYPE',('AMP TYPE = ENVELOPE','ENVELOPE: VCA law, exponential (left) to linear (right)'),('AMP TYPE = VACTROL','VACTROL: decay time of the cells'),('AMP TYPE = FOLLOWER','FOLLOWER: attack and release of the envelope follower on OSC B'),('AMP TYPE = COMPRESS','COMPRESS: threshold'))
K('amp behaviour','TYPE','ENVELOPE (VCA), VACTROL (LPG), FOLLOWER (OSC B), COMPRESS',('AMP TYPE = VACTROL','VACTROL: circuit, strike level, material and memory on page VACTROL'))
K('amp ENV','ENV','Depth of the envelope on the amp. Down = 0',('AMP ENV source = OFF',NOSRC),('AMP ENV source = ENV 1','Source: ENV 1'))
K('amp VEL','VEL','Velocity sensitivity of the amp. Down = 0')
K('amp MOD','MOD','Depth of the source on the amp. Down = 0',OFF1,('chosen slot is 2 or 3 and empty','Slot empty. Moving the slider assigns LFO 1'))
K('amp LEVEL','OFFSET','DC offset on the amp CV. Above 0 the VCA stays open after note off',('AMP LEVEL > 0','Above 0: notes do not decay to silence'))
K('pan','PAN','Stereo position of the part')
K('stereo spread','SPREAD','Pan spread between voices. Pan per voice: SETUP, page VOICE TRIM')
K('effects send','FX SEND','Crossfade dry to effects bus. Fully right = 100 % to FX1 or FX2, see GOES TO',('DRY/WET = 0','MIX = 0: no effect output'))
# Envelopes. The knob above and the slider with the same number belong together.
A=['ATTACK','DECAY','SUSTAIN','RELEASE','DELAY','HOLD']
adsrS=['ATTACK time','DECAY time to the SUSTAIN level','SUSTAIN level while the gate is high','RELEASE time after gate low','DELAY before ATTACK','HOLD time at peak level, before DECAY']
tidS=['FUNCTION GEN: TIME, total duration','FUNCTION GEN: SLOPE, ratio of rise to fall','FUNCTION GEN: SHAPE, curvature of the slopes','FUNCTION GEN: SMOOTHNESS. Left = low-pass, right = wavefolder','FUNCTION GEN: attenuation. Down = full level','FUNCTION GEN: GATED, ONE SHOT or LOOP']
shaS=['RADAR: TIME, 0.1 to 25.6 s','RADAR: SHAPE, 8 stored curves, crossfaded at the boundaries','RADAR: WARP, time axis. Down = decelerating, centre = linear, up = accelerating','RADAR: BEND, amplitude axis. Down = concave, centre = linear, up = convex','RADAR: VARIATION per note. Down = 0','RADAR: GATED (loops a section while the gate is high), ONE SHOT or LOOP']
adsrK={1:'Curve of ATTACK. Left = exponential, centre = linear, right = logarithmic',2:'Curve of DECAY. Left = fast initial drop, centre = linear',4:'Curve of RELEASE. Left = fast initial drop, centre = linear'}
for i in range(6):
    n=i+1; z=f'segment {n} type'
    K(f'segment {n} shape',f'KNOB {n}',f'Secondary parameter of segment {n}. Primary: SLIDER {n}',
      ('TYPE = ADSR','ADSR: '+(adsrK[n] if n in adsrK else f'no function, {A[i]} has no curve')),('TYPE = TIDAL or SHAPES','FUNCTION GEN, RADAR: no function'),
      ('MULTISTAGE, KnobUse = USE_OFF',f'MULTISTAGE: inactive. Set SEGMENTS to {n} or more'),('MULTISTAGE, USE_CURVE','RAMP: curve'),('MULTISTAGE, USE_END','RAMP: end level'),('MULTISTAGE, USE_LENGTH','HOLD: duration'),('MULTISTAGE, USE_HELD','HOLD: no function, lasts while the gate is high'),('MULTISTAGE, USE_GLIDE','STEP: portamento time'),('MULTISTAGE, USE_OTHER','Single segment: shape'))
    K(f'segment {n} time',f'SLIDER {n}',f'Primary parameter of segment {n}. Function depends on TYPE',
      ('TYPE = ADSR',adsrS[i]),('TYPE = TIDAL',tidS[i]),('TYPE = SHAPES',shaS[i]),('MULTISTAGE, KnobUse = USE_OFF',f'MULTISTAGE: inactive. Set SEGMENTS to {n} or more'),('MULTISTAGE, block = RAMP','RAMP: time to the next level'),('MULTISTAGE, block = STEP','STEP: level, held until the next trigger'),('MULTISTAGE, block = HOLD','HOLD: level'))
    K(z,f'BLOCK {n}',f'Type of segment {n}: RAMP (teal), STEP (amber), HOLD (pink)',('TYPE is not MULTISTAGE','No function: requires TYPE = MULTISTAGE'),
      ('MULTISTAGE, KnobUse = USE_OFF',f'MULTISTAGE: inactive. Set SEGMENTS to {n} or more'),('MULTISTAGE, USE_OTHER','Single segment: KNOB = shape'),('MULTISTAGE, USE_HELD','HOLD, pink light. SLIDER = level, KNOB = no function, lasts while the gate is high'),('MULTISTAGE, block = RAMP','RAMP, teal light. SLIDER = time, KNOB = curve or end level'),('MULTISTAGE, block = STEP','STEP, amber light. SLIDER = level, KNOB = portamento time'),('MULTISTAGE, block = HOLD','HOLD, pink light. SLIDER = level, KNOB = duration'))
K('envelope type','TYPE','ADSR, MULTISTAGE (1 to 6 segments), FUNCTION GEN (rise / fall), RADAR (8 stored curves)')
for n,w in ((1,'Default destination: AMP ENV'),(2,'Default destination: cutoff'),(3,'No default destination')): K(f'envelope {n}',f'ENVELOPE {n}',f'Selects ENV {n} for editing. {w}',('SOURCE is on and a depth knob was touched',f'SOURCE on: assigns ENV {n} to the last touched input'))
T=lambda *q:[(f'TYPE is {k}',f'{s}: {t}') for k,s,t in zip(('S&H','ROAM','PENDULUM','FLURRY','SPRING','MOON'),('S&H','1/F NOISE','PENDULUM','BURST','DAMPED OSC','TRIPLE SINE'),q) if t]
K('mod rate','FREQUENCY','Frequency. Waveform algorithm: TYPE, on the display',('SYNC is not FREE','SYNC on: rate set by SYNC, FREQUENCY inactive'))
K('mod shape','SHAPE','Curvature of the slopes',*T('LOOP, probability of repeating the last 8 values. Right = locked','ROUGHNESS, gain of octaves 2 to 4','DRIVE, forcing amplitude. Periodic at left, chaotic from centre','PULSES per burst, 1 to 12','CYCLES per period, 1 to 16','SINES 2 + 3, level. Produces beating over 28 periods'))
K('mod slope','SLOPE','Ratio of rise to fall. Left = saw down, centre = triangle, right = saw up',*T('DISTRIBUTION. Left = correlated steps, centre = uniform, right = extremes','SKEW. Left = fast rise, slow fall. Right = slow rise, fast fall','BIAS, constant torque. Centre = 0','ACCELERATION. Left = decelerating, centre = irregular, right = accelerating','DECAY time constant','SKEW. Left = fast rise, slow fall. Right = slow rise, fast fall'))
K('mod smoothness','SMOOTHNESS','Left = low-pass, centre = unprocessed, right = wavefolder',*T('Left = SLEW, centre = hold, right = DROOP','','','PULSE SHAPE. Left = sine squared, right = short exponential','','NOISE, added level'))
K('mod shift','SHIFT','Phase offset')
K('mod level','LEVEL','Output level of the selected modulator, 0 to 100 %. Applies to all destinations')
K('mod range','RANGE','Off = 0.02 to 20 Hz. On = 1 Hz to 1 kHz')
K('mod cycle','CYCLE','On = free-running. Off = one cycle per note',('LFO 1 to 4 is shown','No function for LFO 1 to 4: always free-running'))
PICK=('SOURCE is on and a depth knob was touched','SOURCE on: assigns it to the last touched input')
K('choose mod','MOD','Selects MOD 1 or MOD 2 for editing. Green = 1, yellow = 2. One instance per voice',PICK)
K('choose lfo','LFO','Selects LFO 1 to 4: green, yellow, red, blue. One instance per part',PICK)
NS=('FX SEND = 0 for all parts that have voices','No input: FX SEND = 0 in all parts')
WET='Crossfade input to effect output'
# One effect: the texts of its ten knobs, in the order of the panel. None: the control has no text of its own here.
F=('density','size','shape','time','pitch','feedback','reverb','freeze','seed','quality')
P=dict(density='DENSITY',size='SIZE',shape='SHAPE',time='TIME',pitch='PITCH',feedback='FEEDBACK',reverb='REVERB',freeze='FREEZE',seed='TRIG',quality='MODE')
def FX(name,*texts):
    for k,t in zip(F,texts):
        if t: K([f'{n} {k}' for n in name.split('+')],P[k],t,NS)
    for n in name.split('+'): K(f'{n} dry/wet','MIX',WET,NS)
# BEADS. Two of its knobs say more.
K('fx density','DENSITY','GRANULAR: grain rate. Centre = 0, left = periodic, right = random',NS,('DENSITY is in the middle','Centre: no grains generated'))
K('fx size','SIZE','GRANULAR: grain length. Lowest third = reversed, fully right = delay line',NS)
K('fx shape','SHAPE','GRANULAR: grain envelope. Left to right: rectangular, decay, Hann, attack',NS)
K('fx time','TIME','GRANULAR: read position in the buffer. Left = most recent audio',NS)
K('fx pitch','PITCH','GRANULAR: grain transposition, -24 to +24 semitones',NS)
K('fx feedback','FEEDBACK','GRANULAR: output to input',NS)
K('fx dry/wet','MIX',WET,NS)
# The panel's knobs show the text of the value they edit (plugin/fx_knobs.h). These two stand where there is none.
K(['fx amount','fx decay','fx tone'],'NO FUNCTION','No function with this effect')
K('fx tilt','TONE','TILT: treble up and bass down, or the reverse. Centre = flat',NS)
K('fx reverb','REVERB','GRANULAR: reverb level and decay',NS)
K('fx freeze','FREEZE','GRANULAR: stops writing to the buffer',NS)
K('fx seed','TRIG','GRANULAR: manual grain trigger. Hold 1.5 s = latched generation',('SIZE is fully right','SIZE fully right = delay line: tap tempo'),NS)
K('fx quality','MODE','GRANULAR recording quality: BRIGHT, COLD, SUNNY, SCORCHED',NS)
K('fx type','TYPE','Algorithm of FX1 or FX2. Light colour = position in the list, off = BYPASS',('EFFECTS TYPE = REVERB',"REVERSE SHIFT: reverb into two reverse pitch shifters"),('EFFECTS TYPE = SPACE','Reverb algorithms. MODE selects'),('EFFECTS TYPE = ECHO','DELAY: SSB ECHO, WAVEGUIDE or MULTITAP'),('EFFECTS TYPE = RECORD','VINYL: turntable model, defects locked to rotation angle'),('EFFECTS TYPE = JUNK','LO-FI: codec, line, loudspeaker and receiver models'),('EFFECTS TYPE = BENT','PITCH BEND: note-triggered pitch envelopes, distortion, reverb'),('EFFECTS TYPE = TAPE','TAPE: record, tape and playback stages, variable speed'),('EFFECTS TYPE = SPRINGS','SPRING REVERB: spring tank and 10 sympathetic strings'))
FX('oddcoast','REVERSE MIX. Left = reverb only, fully right = reverse shifters only','SEGMENT length of the reverse shifters. Different for left and right','CROSSFADE time between segments','DELAY of the reverse shifters, 0 to 6 s','Transposition of the reverse shifters, -24 to +24 semitones','HF DECAY. Left = short, right = equal to the mid band','DECAY time (RT60), 0.5 to 200 s','Loops the buffer of the reverse shifters. Input reaches only the reverb','RETRIGGER: both shifters start a new segment','One mode')
ODD='LONG / SWELL REVERB, BRONZE PLATE, MOD HALL, SHIMMER, DETUNE HALL, SPECTRAL, DIFFUSE DELAY'
FX('space','DIFFUSION. Left = discrete echoes','SIZE: scales all delay lengths. Continuous, with Doppler shift','ER / TAIL. Left = early reflections, right = late reverb only','PRE-DELAY, 0 to 500 ms','No function in this mode','HF DECAY. Left = short, right = equal to the mid band','DECAY time (RT60)','Infinite decay, input muted','CLEAR: mutes the reverb tail',ODD)
K('shifter pitch','PITCH','SHIFT per feedback pass. Centre = default of the mode',NS)
FX('mist','PHASE NOISE per FFT bin. Left = tonal, right = noise','BIN SPREAD: diffusion between adjacent FFT bins','Left = SPECTRAL GATE, right = ATTACK time, up to 3 s','PRE-DELAY, 0 to 500 ms','Transposition of the reverb, -24 to +24 semitones','HF DECAY. Left = short, right = equal to the low band','DECAY time (RT60). Default 7 s','Infinite decay, input muted','CLEAR: mutes the reverb tail',ODD)
FX('silt','DIFFUSION per feedback pass. Left = 0','DELAY time between repeats. Continuous, with Doppler shift','DIFFUSE MIX. Left = repeats only, right = diffused signal only','PRE-DELAY of the first repeat, 0 to 500 ms','No function in this mode','HF DECAY per pass. Left = fast, right = no loss','DECAY time (RT60). Default about 18 s','Infinite decay, input muted','CLEAR: mutes the delay line',ODD)
FX('springs','STRING MIX. Left = springs only, fully right = strings only','DECAY time of the strings','BUZZ: bridge nonlinearity of the strings. Left = 0','PRE-DELAY, 0 to 500 ms','Interval of the pitch shifter in the string feedback path. Centre = +12','SHIFT FEEDBACK: gain through both pitch shifters','DECAY time of the springs. 40 % = measured value','Strings: infinite decay, input muted. Springs remain active','IMPULSE into the tank','Tank: 12 SPRINGS, 4 SPRINGS 30MS, 4 SPRINGS 35MS or 8 SPRINGS')
# The fourth TYPE, in groups. 'oldrecord' and 'oldjunk' are for older songs.
FX('record+oldrecord','DAMAGE: clicks, then mistracking, skips and dust noise','CLICK LENGTH. Left = short, right = long scratches','WEAR: HF loss, stereo loss and distortion','WARP: periodic pitch deviation at the rotation rate','Transposition, -24 to +24 semitones','TRACKING error: level dips and pitch jumps at each scratch','RESONANCE of the plinth, or of the horn','LOCKED GROOVE: loops the last rotation','BRAKE: platter stops while held','')
K('record quality','MODE','LP 33 or GRAMOPHONE 78 (horn)',NS)
K('oldrecord quality','MODE','LP 33, SINGLE 45, SHELLAC 78 or CYLINDER 160',NS)
FX('junk','DAMAGE: total level of all faults','FAULT LENGTH: frame repeats, dropouts, calls or fading','DRIVE into the output stage','FRAME ERRORS, BIT ERRORS, GSM BURSTS or TUNE OFFSET, by mode. Centre = set by DAMAGE','Transposition, -24 to +24 semitones','BAND LOSS, SPEAKERPHONE, BUZZ LEVEL or STATIC, by mode. Centre = set by DAMAGE','CABINET: small loudspeaker enclosure','BUFFER LOOP: repeats the last 500 ms','STUTTER while held. GSM BUZZ: starts a call','MP3, GSM PHONE, GSM BUZZ or SSB RADIO')
FX('oldjunk','WEAR: total level of all faults','FAULT LENGTH: dropouts, fading or repeats','DRIVE into the output stage','WOW / FLUTTER. CD SKIP: repeat rate','Transposition, -24 to +24 semitones','NOISE: hiss and static. CD SKIP: no function','CABINET: small loudspeaker enclosure','BUFFER LOOP: repeats the last 500 ms','STUTTER while held','CASSETTE, AM RADIO, CD SKIP or TOY SAMPLER')
FX('bent','BEND DEPTH','BEND TIME. Right = slow','REVERB TIME','VIBRATO: continuous pitch modulation depth','Transposition, -24 to +24 semitones','DISTORTION, after the reverb','REVERB level','Infinite reverb decay, input muted','PITCH DROP of 19 semitones while held','TREMOLO ARM, SAMPLER (-3 semitones), TAPE DROOP or PITCH FALL')
FX('tape','REC LEVEL into tape saturation. TAPE LOOP: generation loss','WOW PERIOD. TAPE LOOP: loop length','HF LOSS. TAPE LOOP: number of repeats','WOW / FLUTTER depth. Maximum deviation about -4 semitones','Tape speed: -12 = half, +12 = double. Scales recorded noise and reverb too','HISS recorded on tape','REVERB recorded on tape. Half speed doubles its decay','Recording off: repeats the last 2 s, or the loop','BRAKE: transport stops while held. TAPE LOOP: erase','1 DECK, 2 DECKS (independent wow), WIRE RECORDER or TAPE LOOP')
SRC='Source select mode: depth knobs choose the source. Right-drag = depth'
K(['A source','B source','mix source','filter source','amp source'],'SOURCE',SRC,('SOURCE is on here','Active. Click again to exit'))
ECHOS='SSB ECHO, WAVEGUIDE or MULTITAP'
FX('shift','DRIVE: saturation in the feedback path','LOW CUT in the feedback path, 2.5 kHz to 20 Hz','HIGH CUT in the feedback path, 250 Hz to 16 kHz','DELAY time, free or tempo-synced (SYNC). Fully left = no delay','FREQ SHIFT in Hz, accumulates per pass. Single-sideband','FEEDBACK gain, up to 112 %','REVERB level, in the feedback path','Infinite feedback, input muted','SELF-OSCILLATION: feedback above 100 % while held',ECHOS)
FX('tuned','DRIVE: saturation in the waveguide loop','PEAK FREQ, as multiple of the fundamental','PEAK GAIN at PEAK FREQ, -18 to +18 dB','DELAY. Fully left = one period of the played note, right = multiples up to echo','TUNE: offset from the played notes, -24 to +24 semitones','DECAY time. Above 90 % = infinite','REVERB level','Infinite feedback, input muted','SELF-OSCILLATION: feedback above 100 % while held',ECHOS)
FX('crowd','DETUNE: modulation depth per tap pair, 0 to 7 semitones','TAPS, 2 to 12','DIFFUSION: all-pass filters in the feedback path','DELAY: chorus (left) to multi-tap echo (right)','FREQ SHIFT in Hz, accumulates per pass. Requires FEEDBACK above 0','FEEDBACK gain, left and right swapped per pass, up to 112 %','REVERB level','Infinite feedback, input muted','SELF-OSCILLATION: feedback above 100 % while held',ECHOS)
K(['fx source','eq source','mod source'],'SOURCE','Source select mode: every knob here chooses its source. Right-drag = depth',('SOURCE is on here','Active. Click again to exit'))
K([f'{n} slot' for n in ('A timbre mod','A FM','A morph mod','B timbre mod','B FM','B morph mod','multiply A mod','multiply B mod','multiply A x B mod','multiply POST mod','filter mod','amp MOD')],'SLOT','Selects slot 1, 2 or 3; the knob sets it. Light = its source, faint = only another in use')
for k,n in (('low','LOW'),('lo mid','LO MID'),('hi mid','HI MID'),('high','HIGH')): K(f'eq {k}',n,f'Gain of the {n} band, -15 to +15 dB. Frequency: page FREQUENCIES',('EQ shows MASTER and EQ ON = OFF','Master EQ bypassed. Set EQ to ON, page Q'),('EQ shows MASTER','Edits the master EQ'),('EQ shows VOICE','Edits the voice EQ of this part'))
K('eq voice','VOICE','Selects the voice EQ, before the filter')
K('fx place motion','FX1','Selects FX1 for editing. FX1 and FX2 run simultaneously',NS)
K('fx place reverb','FX2','Selects FX2 for editing. FX1 and FX2 run simultaneously',NS)
K('eq master','MASTER','Selects the EQ on the main mix')
K('volume','VOLUME','Master level. Part level: SETUP')
K([f'display knob {i}' for i in (1,2,3,4)],'DISPLAY KNOB','Edits the parameter shown above it')
K('page','PAGE','Next page of the section. In the sequencer: next bar')
K('menu','MENU','Map of 16 sections. Press again = next. PAGE or a display knob opens it')
K('load','LOAD','Opens LOAD. Press again = sequencer')
K('save','SAVE','Opens SAVE. Display knob 4 stores. Press again = sequencer')
K('trig','TRIG','Layer edited by the step buttons: ALL, AMP, FILTER or MOD trigger')
K('seq fill','FILL','Density of pattern-map triggers on empty steps. 0 = none')
MAPS=[('FILL = 0 and no step has its own FILL','No function: FILL = 0'),('RHYTHM = COIN TOSS','No function: RHYTHM = BERNOULLI')]
K('seq map x','MAP X','X position in the drum pattern map. Used by FILL',*MAPS)
K('seq map y','MAP Y','Y position in the drum pattern map. Used by FILL',*MAPS)
ON=[('SEQ / MIDI = SEQ','Applies to sequencer notes only, see SEQ / MIDI'),('SEQ / MIDI = MIDI','Applies to MIDI input only, see SEQ / MIDI')]
K('seq chance','CHANCE','Probability that a note is played, 0 to 100 %',*ON)
RZ=('RANDOM = 0','No function: RANDOM = 0')
K('seq random','RANDOM','Range of random transposition. 0 = none',*ON)
K('seq timing','JITTER','Random deviation of note timing. 0 = none',*ON)
K('seq deja vu','DEJA VU','Probability of repeating earlier random values. Centre = locked loop',('nothing is drawn: CHANCE = 100 %, RANDOM, JITTER, VEL RND, LEN RND and FILL = 0, no WHEN with a percentage, no RANDOM arpeggio, no SEQ RANDOM or SEQ SLIDE in use','No function: no random process active'),*ON)
K('seq swing','SWING','Delay of every second step')
K('random length','LENGTH','Pattern length of this part, 1 to 64 steps')
K('tempo','RATE','Clock division of this part. Tempo: display knob 3')
K('scale','SCALE','SCALE and ROOT for RANDOM')
K('step note','NOTE','Note of the last selected step')
K('random spread','SPREAD','Distribution width of RANDOM. Left = constant, centre = bell curve, right = extremes',RZ)
K('random bias','BIAS','Skews the distribution of RANDOM. Left = down, right = up',RZ)
K('random steps','STEPS','Scale degrees allowed for RANDOM. Right = fewer, fully right = octaves only',RZ)
K([f'bar {i}' for i in range(1,5)],'BAR 1 TO 4','Selects steps 1-16, 17-32, 33-48 or 49-64',('the bar lies beyond LENGTH','Inactive: beyond LENGTH'))
K([f'step {i}' for i in range(1,17)],'STEPS 1 TO 16','Click: on, one-shot, off. Right-click: hold, knobs then set parameter locks',('SETUP is open','SETUP: steps 1 to 8 select the part'),('the step lies beyond LENGTH','Inactive: beyond LENGTH'),('the step is a one-shot','Yellow = one-shot. PLAY re-arms'))
K('notes from','SEQ / MIDI','Input of CHANCE, RANDOM, JITTER and DEJA VU: sequencer, MIDI or both')
K('mute','MUTE','Mutes the part. Its sequencer keeps running')
K('pattern','PATTERN','Pattern 1 to 4, all parts. 5 to 16: click the pattern name on the display')
K('arp','ARP','Arpeggiator',('ARP MODE = OFF','Off. Press ARP, set DIRECTION with display knob 1'))
K('matrix','MATRIX','List of all modulation routings. Lines 1 to 32 are free')
K('setup','SETUP','Steps 1 to 8 = part, Shift = mute. Pages: PART / HELP, POLYPHONY, MIDI, VOICE TRIM')
K('undo','UNDO','Reverts the last edit. 100 levels')
VIEW=[('a step is held','Scope: held step'),('PATTERN is open','Scope: pattern, all 8 parts')]
K('copy','COPY','Copies the current bar',*VIEW); K('paste','PASTE','Pastes at the current position',('nothing is copied','Clipboard empty'),*VIEW)
K('clear','CLEAR','Clears what the display shows. UNDO restores it',('a step is held','Scope: held step'),('PATTERN is open','Scope: pattern, all 8 parts'),('MATRIX is open','Scope: selected line'),('the list of voices is shown','Scope: selected voice'),('the steps are shown','Scope: current bar'),('anything else is shown','No function here. Select BAR 1 to 4 first'))
K('play','PLAY/STOP','Starts and stops the sequencer. Start re-arms one-shots',('CLOCK = HOST, there is a host and it stands still','Waiting for host transport'))
K('rec','REC','Records notes to steps. While playing: knob movements too')
for h in H:
    h['box']=h['text']
    for n in h['now']: n['box']=n['say']
FXKEYS=('fx','oddcoast','space','shifter','mist','silt','springs','oldrecord','oldjunk','record','junk','bent','tape','shift','tuned','crowd')
MOVED={p+' '+k for p in FXKEYS for k in ('density','size','shape','time','pitch','feedback','dry/wet','reverb')}|{'eq '+k for k in ('low','lo mid','hi mid','high')}|{'mod '+k for k in ('rate','shape','slope','smoothness','shift','level')}
for h in H:
    if h['keys'][0] in MOVED: h['move']='Modulation: SOURCE + turn = source. Press + turn = depth'; h['move_box']='Modulation: SOURCE + turn = source. Right-drag or Ctrl-drag = depth'
here=os.path.dirname(os.path.abspath(__file__))
bad=[(h['title'],len(s),s) for h in H for s in [h['text']]+[n['say'] for n in h['now']]+[h[k] for k in ('move','move_box') if k in h] if len(s)>MAX]
for b in bad: print('TOO LONG',*b)
if len(sys.argv)>1:
    have={k for h in H for k in h['keys']}
    need={n for n in re.findall(r'\d+\.\d+f, (?:true|false), (?:true|false), "([^"]+)"',open(sys.argv[1]).read())}
    src=open(sys.argv[1]).read()
    for a in ('kKnobs','kSliders','kCaps','kButtons'): need|=set(re.findall(r'"([^"]+)"',src.split(a+'[]')[1].split('\n};')[0]))
    print('without a text:',sorted(need-have),'unknown:',sorted(k for k in have-need if not k.startswith(('fx ','oddcoast ','space ','shifter ','mist ','silt ','springs ','oldrecord ','oldjunk ','record ','junk ','bent ','tape ','shift ','tuned ','crowd '))))
# Which Mutable Instruments module a control comes from: shown small beside the title. The names follow that module.
FROM=[('Plaits','A frequency|B frequency|. harmonics|. timbre|. morph|. model .*|. timbre mod|. morph mod|. FM'),('Blinds','multiply .*(gain|mod)'),('Blades','filter (frequency|resonance|mode|drive)'),('Veils','amp LEVEL'),('Streams','amp (response|behaviour)'),('Stages','segment .*'),('Tides','mod (rate|shape|slope|smoothness|shift|range|cycle)'),('Beads','fx (density|size|shape|time|pitch|feedback|dry/wet|reverb|freeze|seed|quality)'),('Shelves','eq (low|lo mid|hi mid|high)'),('Marbles','seq (random|timing|deja vu)|random (spread|bias|steps)'),('Grids','seq (fill|map x|map y)'),('Branches','seq chance'),('Yarns','arp')]
for h in H:
    for m,p in FROM:
        if re.fullmatch(p,h['keys'][0]): pass
if bad or need-have: sys.exit(1)
# As C++. Every condition gets a name; XxlUi::Holds in ui.cc knows what it means.
NAMES={'OSC A LEVEL = 0':'A_SILENT','OSC A plays DRUMS':'A_DRUMS','OSC B plays DRUMS':'B_DRUMS','OSC A plays CLEAN':'A_CLEAN','OSC B plays CLEAN':'B_CLEAN','OSC A plays RADIO':'A_RADIO','OSC A plays PIANO':'A_PIANO','OSC B plays PIANO':'B_PIANO','OSC A plays SHOAL':'A_SHOAL','OSC B plays SHOAL':'B_SHOAL','OSC B plays RADIO':'B_RADIO','OSC B LEVEL = 0':'B_SILENT','chosen slot is 1 ':'NO_SOURCE','chosen slot is 1 or 2':'NO_SOURCE','chosen slot is 2 or 3':'EMPTY_SLOT','chosen slot is 3':'EMPTY_SLOT','POST LEVEL':'POST_SILENT',
 'AMP TYPE = ENVELOPE':'AMP_0','AMP TYPE = VACTROL':'AMP_1','AMP TYPE = FOLLOWER':'AMP_2','AMP TYPE = COMPRESS':'AMP_3','the vactrol is amp':'LIGHT_BOTH','the vactrol filters':'LIGHT_FILTERS','AMP ENV source = OFF':'NO_SOURCE','AMP ENV source = ENV 1':'AMP_BY_ENV1','AMP LEVEL':'DRONES','DRY/WET':'DRY',
 'TYPE = ADSR':'ADSR','TYPE = TIDAL':'TIDAL','TYPE = SHAPES':'SHAPES','TYPE = TIDAL or SHAPES':'ONLY_SLIDERS','TYPE is not':'NOT_STAGES','MULTISTAGE, KnobUse = USE_OFF':'BLOCK_OFF','MULTISTAGE, USE_CURVE':'K_CURVE','MULTISTAGE, USE_END':'K_END','MULTISTAGE, USE_LENGTH':'K_LENGTH','MULTISTAGE, USE_HELD':'K_HELD','MULTISTAGE, USE_GLIDE':'K_GLIDE','MULTISTAGE, USE_OTHER':'K_OTHER','MULTISTAGE, block = RAMP':'RAMP','MULTISTAGE, block = STEP':'STEP','MULTISTAGE, block = HOLD':'HOLD',
 'SOURCE is on and':'PLUGS','SYNC is':'SYNCED','LFO 1 to 4':'IS_LFO','TYPE is S&H':'IS_SH','TYPE is ROAM':'IS_ROAM','TYPE is PENDULUM':'IS_PENDULUM','TYPE is FLURRY':'IS_FLURRY','TYPE is SPRING':'IS_SPRING','TYPE is MOON':'IS_MOON','FX SEND':'NO_SEND','DENSITY is':'NO_GRAINS','SIZE is':'IS_DELAY','always':'ALWAYS','EFFECTS TYPE = REVERB':'IS_ODDCOAST','EFFECTS TYPE = SPACE':'IS_SPACE','EFFECTS TYPE = SPRINGS':'IS_SPRINGS','EFFECTS TYPE = RECORD':'IS_RECORD','EFFECTS TYPE = JUNK':'IS_JUNK','EFFECTS TYPE = BENT':'IS_BENT','EFFECTS TYPE = TAPE':'IS_TAPE','EFFECTS TYPE = ECHO':'IS_ECHO','SOURCE is on here':'SOURCE_ON','EQ shows MASTER and':'EQ_OFF','EQ shows MASTER':'EQ_MASTER','EQ shows VOICE':'EQ_VOICE',
 'FILL = 0':'FILL_ZERO','RHYTHM':'COIN','SEQ / MIDI = SEQ':'ONLY_STEPS','SEQ / MIDI = MIDI':'ONLY_KEYS','nothing is drawn':'NOTHING_RANDOM','RANDOM = 0':'RANDOM_ZERO','CLOCK = HOST and':'HOST_TEMPO','the part has':'NO_VOICES','the bar lies':'BAR_BEYOND','the step lies':'STEP_BEYOND','SETUP is open':'PICKS_PART','the step is a':'IS_ONCE','ARP MODE':'ARP_OFF_NOW',
 'a step is held':'HELD','PATTERN is':'PATTERNS','MATRIX is':'LINES_SHOWN','the list of voices':'VOICES_SHOWN','the steps are':'STEPS_SHOWN','anything else':'ALWAYS','nothing is copied':'NO_COPY','CLOCK = HOST, there':'WAITS'}
def code(c): k=max((n for n in NAMES if c.startswith(n)),key=len,default=None); assert k,c; return NAMES[k]
q=lambda t:json.dumps(t,ensure_ascii=False) if t else 'nullptr'
codes=sorted(set(NAMES.values()))
o='// Made by tools/help_texts.py. Change the texts there.\n#pragma once\nnamespace tips {\nenum Now : short { NO_MORE, '+', '.join(codes)+' };\nstruct Line { Now when; const char* text; };\n'
o+='// keys: the names of the controls in layout.h, each between two bars. now: the first one that is true is shown too.\nstruct Tip { const char* keys; const char* title; const char* from; const char* text; const char* more; Line now[10]; };\nconst Tip kTips[] = {\n'
for h in H: o+='  { '+', '.join([q('|'+'|'.join(h['keys'])+'|'),q(h['title']),q(h.get('from')),q(h['box']),q(h.get('move_box'))])+',\n    { '+', '.join('{ '+code(n['if'])+', '+q(n['box'])+' }' for n in h['now'])+' } },\n'; assert len(h['now'])<10
open(sys.argv[2],'w').write(o+'};\n}  // namespace tips\n')
