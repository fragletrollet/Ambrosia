# The one table of help texts. python3 tools/help_texts.py plugin/res/layout.h plugin/tips.h writes the table for the plugin, and
# stops if a line is too long or a control has none. Also the texts for the display of the hardware, in capitals.
# K: names of the controls in plugin/res/layout.h. T: the name printed on the panel. What: always true.
# Now: the first line whose condition holds is shown under it. Conditions are written for the programmer.
import json, re, sys, os
MAX=92        # two lines of 46 characters on the 256 x 64 display
H=[]
def K(keys, t, what, *now): H.append(dict(keys=keys if isinstance(keys,list) else [keys], title=t, text=what, now=[dict(zip(('if','say'),n)) for n in now]))
MUTEB=("OSC L LEVEL = 0, its VCA CV depth = 0, RM LEVEL and RM VCA CV depth = 0","YOU DON'T HEAR THIS OSCILLATOR NOW: ITS LEVEL IN MIX / RM IS 0")
for L in 'AB':
    M=(MUTEB[0].replace(' L ',f' {L} '),MUTEB[1])
    K(f'{L} frequency','FREQUENCY',f'PITCH OF OSC {L}, IN SEMITONES. FINE TUNING IS ON DISPLAY KNOB 1',M)
    for n in ('harmonics','timbre','morph'): K(f'{L} {n}',n.upper(),'ONE OF THREE TONE KNOBS. WHAT IT CHANGES DEPENDS ON THE MODEL',M)
    K(f'{L} model 1-8','MODEL','NEXT SOUND IN THE TEAL COLUMN. YOU CAN ALSO CLICK A SYMBOL',M)
    K(f'{L} model 9-16','MODEL','NEXT SOUND IN THE PINK COLUMN, THEN 8 MORE WITH AN AMBER LIGHT',M)
    for n in ('timbre','morph'): K(f'{L} {n} mod','MOD',f'HOW MUCH THE PLUGGED-IN SOURCE MOVES {n.upper()}. MIDDLE = NOTHING, LEFT = UPSIDE DOWN',('chosen slot is 1 and its source is OFF','NOTHING IS PLUGGED IN. PRESS SOURCE AND PICK SOMETHING'),('chosen slot is 2 or 3 and empty','THIS SLOT IS EMPTY. TURN THE KNOB, AND LFO 1 IS PLUGGED IN'),M)
    K(f'{L} FM','FM','HOW MUCH THE PLUGGED-IN SOURCE BENDS THE PITCH. MIDDLE = NOTHING',('chosen slot is 1 and its source is OFF','NOTHING IS PLUGGED IN. PRESS SOURCE AND PICK SOMETHING'),('chosen slot is 2 or 3 and empty','THIS SLOT IS EMPTY. TURN THE KNOB, AND LFO 1 IS PLUGGED IN'),M)
for k,n in (('A','OSC A'),('B','OSC B'),('A x B','A TIMES B, THE RING MODULATOR')):
    K(f'multiply {k} gain','LEVEL',f'HOW MUCH YOU HEAR OF {n}. MIDDLE = SILENT, LEFT = UPSIDE DOWN')
K('multiply POST gain','LEVEL','A VCA AFTER THE FILTER. FULLY RIGHT = EVERYTHING PASSES, MIDDLE = SILENT',('POST LEVEL = 0 and POST VCA CV depth = 0','THE WHOLE PART IS SILENT, BECAUSE THIS IS IN THE MIDDLE'))
K([f'multiply {k} mod' for k in ('A','B','A x B','POST')],'VCA CV','HOW MUCH THE PLUGGED-IN SOURCE OPENS THIS VCA. MIDDLE = NOTHING',('chosen slot is 1 and its source is OFF','NOTHING IS PLUGGED IN. PRESS SOURCE AND PICK SOMETHING'),('chosen slot is 2 or 3 and empty','THIS SLOT IS EMPTY. TURN THE KNOB, AND LFO 1 IS PLUGGED IN'))
K('filter frequency','FREQUENCY','WHERE THE FILTER CUTS. LEFT = DARK, RIGHT = OPEN (IN LOW PASS)')
K('filter resonance','RESO','BOOSTS THE SOUND AT THE CUTOFF. ABOVE 90 % THE FILTER WHISTLES BY ITSELF')
K('filter mode','MODE','GLIDES FROM LOW PASS (LEFT) OVER BAND PASS TO HIGH PASS (RIGHT)')
K('filter mod','MOD','HOW MUCH THE PLUGGED-IN SOURCE MOVES THE CUTOFF. MIDDLE = NOTHING',('chosen slot is 1 or 2 and its source is OFF','NOTHING IS PLUGGED IN. PRESS SOURCE AND PICK SOMETHING'),('chosen slot is 3 and empty','THIS SLOT IS EMPTY. TURN THE KNOB, AND LFO 1 IS PLUGGED IN'))
K('filter key tracking','KEY','THE CUTOFF FOLLOWS THE KEYS. 100 % = EXACTLY ONE OCTAVE FOR EACH OCTAVE')
K('filter drive','DRIVE','OVERDRIVES THE SOUND BEFORE IT REACHES THE FILTER')
K('amp response','RESPONSE','HOW THE AMP REACTS. WHAT IT CHANGES DEPENDS ON TYPE',('AMP TYPE = ENVELOPE','ENVELOPE: FROM A SNAPPY (LEFT) TO A STRAIGHT (RIGHT) VOLUME CURVE'),('AMP TYPE = VACTROL','VACTROL: HOW LONG IT RINGS AND HOW FAST IT OPENS'),('AMP TYPE = FOLLOWER','FOLLOWER: HOW FAST IT FOLLOWS THE LOUDNESS OF OSC B'),('AMP TYPE = COMPRESS','COMPRESS: THE LEVEL WHERE IT BEGINS TO SQUEEZE'))
K('amp behaviour','TYPE','WHAT OPENS THE AMP: A VCA, A LOW-PASS GATE, THE LOUDNESS OF OSC B, OR A COMPRESSOR')
K('amp ENV','ENV','HOW MUCH THE ENVELOPE OPENS THE AMP. DOWN = THE ENVELOPE DOES NOTHING',('AMP ENV source = OFF','NOTHING IS PLUGGED IN. PRESS SOURCE AND PICK SOMETHING'),('AMP ENV source = ENV 1','ENVELOPE 1 IS PLUGGED IN HERE'))
K('amp VEL','VEL','HOW MUCH SOFTER A SOFT KEY SOUNDS. DOWN = ALL NOTES EQUALLY LOUD')
K('amp MOD','MOD','HOW MUCH THE PLUGGED-IN SOURCE MOVES THE LOUDNESS. DOWN = NOTHING',('chosen slot is 1 and its source is OFF','NOTHING IS PLUGGED IN. PRESS SOURCE AND PICK SOMETHING'),('chosen slot is 2 or 3 and empty','THIS SLOT IS EMPTY. MOVE THE SLIDER, AND LFO 1 IS PLUGGED IN'))
K('amp LEVEL','OFFSET','HOLDS THE AMP OPEN, LIKE THE OFFSET OF A VCA. UP = NOTES DRONE ON. NOT A VOLUME KNOB',('AMP LEVEL > 0','IT IS UP NOW, SO NOTES DO NOT STOP'))
K('pan','PAN','PLACE BETWEEN THE LEFT AND RIGHT SPEAKER')
K('stereo spread','SPREAD','SPREADS THE VOICES LEFT AND RIGHT. TO PLACE THEM ONE BY ONE: SETUP, THEN PAGE')
K('effects send','FX SEND','HOW MUCH OF THIS PART GOES THROUGH THE EFFECTS. FULLY RIGHT = ALL OF IT',('DRY/WET = 0','YOU HEAR NO GRAINS NOW, BECAUSE DRY/WET IS 0'))
# Envelopes. The knob above and the slider with the same number belong together.
A=['ATTACK','DECAY','SUSTAIN','RELEASE','DELAY','HOLD']
adsrS=['ATTACK: HOW LONG THE SOUND TAKES TO RISE','DECAY: HOW LONG IT TAKES TO FALL TO SUSTAIN','SUSTAIN: THE LEVEL WHILE YOU HOLD THE KEY','RELEASE: HOW LONG IT FADES AFTER YOU LET GO','DELAY: HOW LONG IT WAITS BEFORE THE ATTACK','HOLD: HOW LONG IT STAYS AT THE TOP BEFORE DECAY']
tidS=['TIME: HOW LONG THE WHOLE SHAPE LASTS','SLOPE: MORE RISE OR MORE FALL','SHAPE: HOW THE SLOPES BEND','SMOOTHNESS: ROUND TO THE LEFT, FOLDED TO THE RIGHT','REDUCE: MAKES IT SMALLER. DOWN = FULL LEVEL','MODE: GATED, ONE SHOT OR LOOP']
adsrK={1:'CURVE OF THE ATTACK. LEFT = SLOW START, MIDDLE = STRAIGHT, RIGHT = FAST START',2:'CURVE OF THE DECAY. LEFT = DROPS FAST AT FIRST, MIDDLE = STRAIGHT',4:'CURVE OF THE RELEASE. LEFT = DROPS FAST AT FIRST, MIDDLE = STRAIGHT'}
for i in range(6):
    n=i+1; z=f'segment {n} type'
    K(f'segment {n} shape',f'KNOB {n}',f'WORKS TOGETHER WITH SLIDER {n}, RIGHT BELOW',
      ('TYPE = ADSR','IN ADSR: '+(adsrK[n] if n in adsrK else f'NOTHING. {A[i]} HAS NO CURVE')),('TYPE = TIDAL','IN TIDAL: NOTHING. ONLY THE SLIDERS WORK'),
      (f'STAGES, KnobUse = USE_OFF',f'STAGES: NOT IN USE. TOUCH AN ENVELOPE SLIDER AND TURN SEGMENTS UP TO {n}'),('STAGES, USE_CURVE','RAMP: THE CURVE ON THE WAY TO THE NEXT LEVEL'),('STAGES, USE_END','RAMP: THE LEVEL WHERE IT ENDS'),('STAGES, USE_LENGTH','HOLD: HOW LONG IT STAYS AT THIS LEVEL'),('STAGES, USE_HELD','HOLD: NOTHING NOW. IT LASTS AS LONG AS YOU HOLD THE KEY'),('STAGES, USE_GLIDE','STEP: GLIDE, HOW SLOWLY IT SLIDES TO THIS LEVEL'),('STAGES, USE_OTHER','ONLY ONE BLOCK: IT BENDS THE WHOLE SHAPE'))
    K(f'segment {n} time',f'SLIDER {n}',f'PART {n} OF THE ENVELOPE. TYPE DECIDES WHAT IT SETS',
      ('TYPE = ADSR',adsrS[i]),('TYPE = TIDAL',tidS[i]),('STAGES, KnobUse = USE_OFF',f'STAGES: NOT IN USE. TOUCH AN ENVELOPE SLIDER AND TURN SEGMENTS UP TO {n}'),('STAGES, block = RAMP','RAMP: HOW LONG IT TAKES TO REACH THE NEXT LEVEL'),('STAGES, block = STEP','STEP: THE LEVEL. IT STAYS THERE UNTIL THE NEXT NOTE'),('STAGES, block = HOLD','HOLD: THE LEVEL IT STAYS AT'))
    K(z,f'BLOCK {n}',f'PICKS WHAT PART {n} IS: RAMP (TEAL), STEP (AMBER) OR HOLD (PINK)',('TYPE is not STAGES','NOTHING NOW: THIS ONLY WORKS WHEN TYPE IS STAGES'))
K('envelope type','TYPE','ADSR = THE CLASSIC ONE. STAGES = BUILD YOUR OWN FROM BLOCKS. TIDAL = ONE BENDABLE SHAPE')
for n,w in ((1,'IT NORMALLY OPENS THE AMP'),(2,'IT NORMALLY MOVES THE FILTER'),(3,'IT IS FREE FOR ANYTHING YOU LIKE')): K(f'envelope {n}',f'ENVELOPE {n}',f'SHOWS ENVELOPE {n} ON THESE SLIDERS. {w}',('SOURCE is on and a depth knob was touched',f'SOURCE IS ON: PRESS TO PLUG ENVELOPE {n} INTO THE KNOB YOU TOUCHED'))
K('mod rate','FREQUENCY','HOW FAST THE WAVE RUNS',('SYNC is not FREE','SYNC IS ON, SO DISPLAY KNOB 1 SETS THE SPEED AND FREQUENCY DOES NOTHING'))
K('mod shape','SHAPE','BENDS THE SLOPES OF THE WAVE. LOOK AT THE DISPLAY WHILE YOU TURN')
K('mod slope','SLOPE','RISE AGAINST FALL. LEFT = SAW DOWN, MIDDLE = TRIANGLE, RIGHT = SAW UP')
K('mod smoothness','SMOOTHNESS','LEFT = ROUNDER, MIDDLE = UNTOUCHED, RIGHT = FOLDED INTO MORE PEAKS')
K('mod shift','SHIFT','MOVES THE WAVE EARLIER OR LATER IN TIME. NOTHING TO DO WITH A SHIFT KEY')
K('mod range','RANGE','LIGHT OFF = 0.02 TO 20 HZ. LIGHT ON = 1 TO 1,000 HZ, FAST ENOUGH TO HEAR')
K('mod cycle','CYCLE','LIGHT ON = RUNS ROUND AND ROUND. LIGHT OFF = ONCE FOR EACH NOTE',('LFO 1 to 4 is shown','NOTHING FOR AN LFO: IT ALWAYS RUNS. THIS IS FOR MOD 1 AND 2'))
K(['choose mod 1','choose mod 2'],'MOD 1 / MOD 2','SHOWS THIS MODULATOR ON THE KNOBS ABOVE. EVERY NOTE HAS ITS OWN COPY OF IT',('SOURCE is on and a depth knob was touched','SOURCE IS ON: PRESS TO PLUG IT INTO THE KNOB YOU TOUCHED'))
K([f'choose lfo {i}' for i in (1,2,3,4)],'LFO 1 TO 4','SHOWS THIS LFO ON THE KNOBS ABOVE. ALL NOTES OF THE PART SHARE IT',('SOURCE is on and a depth knob was touched','SOURCE IS ON: PRESS TO PLUG IT INTO THE KNOB YOU TOUCHED'))
NS=('FX SEND = 0 for all parts that have voices',"YOU HEAR NOTHING OF IT NOW: TURN UP FX SEND IN AMP")
K('fx density','DENSITY','HOW MANY GRAINS: SHORT BITS CUT FROM YOUR SOUND. MIDDLE = NONE, RIGHT = AT RANDOM',NS,('DENSITY is in the middle','IT IS IN THE MIDDLE NOW, SO NO NEW GRAINS START'))
K('fx size','SIZE','LENGTH OF EACH GRAIN, NOT OF THE REVERB. LOWEST THIRD = BACKWARDS, FULLY RIGHT = A DELAY',NS)
K('fx shape','SHAPE','THE EDGES OF EACH GRAIN. LEFT TO RIGHT: HARD, FADING OUT, SOFT, SWELLING',NS)
K('fx time','TIME','HOW FAR BACK THE GRAINS ARE CUT FROM WHAT YOU PLAYED. FULLY LEFT = THE NEWEST SOUND',NS)
K('fx pitch','PITCH','PITCH OF THE GRAINS, UP TO 2 OCTAVES UP OR DOWN',NS)
K('fx feedback','FEEDBACK','SENDS THE EFFECT BACK INTO ITSELF, FOR REPEATS',NS)
K('fx dry/wet','DRY/WET','LEFT = ONLY THE SOUND YOU SENT IN, RIGHT = ONLY THE GRAINS',NS)
K('fx reverb','REVERB','HOW MUCH ROOM IS ADDED AT THE END. IT IS ONE KNOB: SIZE BELONGS TO THE GRAINS',NS)
K('fx freeze','FREEZE','STOPS RECORDING, SO THE GRAINS KEEP PLAYING THE SAME MOMENT',NS)
K('fx seed','SEED','HOLD IT TO PLAY GRAINS BY HAND. HOLD 1.5 SECONDS, AND THEY RUN BY THEMSELVES AGAIN',('SIZE is fully right','SIZE IS FULLY RIGHT, SO IT IS A DELAY NOW: TAP THE DELAY TIME'),NS)
K('fx quality','QUALITY','FOUR RECORDERS: BRIGHT, COLD, SUNNY, SCORCHED. FROM CLEAN TO WORN OUT',NS)
K('fx type','TYPE','WHICH EFFECT THIS SECTION IS',('always, in this version','NOTHING NOW: GRAINS IS THE ONLY TYPE YET'))
SRC='CLICK IT. NOW A DEPTH KNOB HERE PICKS WHAT MOVES IT, AND A RIGHT-DRAG SETS HOW MUCH'
K(['A source','B source','mix source','filter source','amp source'],'SOURCE',SRC,('SOURCE is on here','IT IS ON: THE DEPTH KNOBS PICK SOURCES UNTIL YOU CLICK IT AGAIN'))
K(['fx source','eq source'],'SOURCE','CLICK IT. NOW EVERY KNOB HERE PICKS WHAT MOVES IT, AND A RIGHT-DRAG SETS HOW MUCH',('SOURCE is on here','IT IS ON: THESE KNOBS PICK SOURCES UNTIL YOU CLICK IT AGAIN'))
K([f'{n} slot' for n in ('A timbre mod','A FM','A morph mod','B timbre mod','B FM','B morph mod','multiply A mod','multiply B mod','multiply A x B mod','multiply POST mod','filter mod','amp MOD')],'SLOT','THIS KNOB HAS 3 INPUTS. SLOT STEPS THROUGH THEM, AND THE KNOB SETS THE ONE WITH THE RIM')
for k,n in (('low','LOW'),('lo mid','LO MID'),('hi mid','HI MID'),('high','HIGH')): K(f'eq {k}',n,f'TURNS {n} UP OR DOWN. MIDDLE = UNTOUCHED. THE FREQUENCY IS ON THE DISPLAY',('EQ shows MASTER and EQ ON = OFF','THE MASTER EQ IS SWITCHED OFF: PRESS PAGE AND SET EQ TO ON'),('EQ shows MASTER','IT CHANGES THE WHOLE MIX, BECAUSE MASTER IS LIT'),('EQ shows VOICE','IT CHANGES ONLY THE PART YOU SEE, BECAUSE VOICE IS LIT'))
K('eq voice','VOICE','THE EQ KNOBS NOW BELONG TO THE PART YOU SEE, BEFORE ITS FILTER')
K('eq master','MASTER','THE EQ KNOBS NOW BELONG TO THE WHOLE MIX')
K('volume','VOLUME','HOW LOUD ALL OF AMBROSIA IS. THE LOUDNESS OF ONE PART IS UNDER ITS PART BUTTON')
K([f'display knob {i}' for i in (1,2,3,4)],'DISPLAY KNOB','CHANGES WHAT THE DISPLAY SHOWS RIGHT ABOVE IT')
K('page','PAGE','MORE SETTINGS OF WHAT THE DISPLAY SHOWS. IN THE STEPS: THE NEXT BAR')
K('load','LOAD','OPENS THE LIST OF SOUNDS AND SETUPS. A SETUP IS ALL 8 PARTS WITH THEIR PATTERNS')
K('save','SAVE','SAVES THE SOUND OF THIS PART, OR ALL PARTS AS A SETUP. PRESS IT AGAIN TO STORE')
K('layer all','ALL','A CLICK ON A STEP SETS A WHOLE STEP: NOTE, AMP, FILTER AND MOD')
K('layer amp','AMP','A CLICK ON A STEP SETS ONLY ITS AMP TRIG. IT FIRES ENVELOPE 1 AND THE OSCILLATORS')
K('layer filter','FILTER','A CLICK ON A STEP SETS ONLY ITS FILTER TRIG. IT FIRES ENVELOPE 2')
K('layer mod','MOD','A CLICK ON A STEP SETS ONLY ITS MOD TRIG. IT FIRES ENVELOPE 3 AND RESTARTS MODULATORS')
K('seq fill','FILL','ADDS HITS ON THE EMPTY STEPS, LIKE A DRUMMER. 0 = ONLY YOUR OWN STEPS')
MAPS=[('FILL = 0 and no step has its own FILL','NOTHING NOW, BECAUSE FILL IS 0. TURN FILL UP FIRST'),('RHYTHM = COIN TOSS','NOTHING NOW: RHYTHM IS COIN TOSS, WHICH DOES NOT USE THE DRUM MAP')]
K('seq map x','MAP X','MOVES SIDEWAYS THROUGH A MAP OF DRUM RHYTHMS. FILL TAKES ITS HITS FROM THERE',*MAPS)
K('seq map y','MAP Y','MOVES UP AND DOWN THROUGH A MAP OF DRUM RHYTHMS. FILL TAKES ITS HITS FROM THERE',*MAPS)
ON=[('SEQ / MIDI = SEQ','WORKS ON THE STEPS ONLY. KEYS YOU PLAY SKIP IT: SEE SEQ / MIDI'),('SEQ / MIDI = MIDI','WORKS ON KEYS YOU PLAY ONLY. THE STEPS SKIP IT: SEE SEQ / MIDI')]
K('seq chance','CHANCE','HOW MANY NOTES GET THROUGH. 100 % = ALL OF THEM, 0 % = NONE',*ON)
RZ=('RANDOM = 0','NOTHING NOW: RANDOM IS 0')
K('seq random','RANDOM','HOW FAR NOTES MAY JUMP UP OR DOWN. 0 = NOT AT ALL.',*ON)
K('seq timing','JITTER','HOW LOOSELY NOTES ARE PLAYED. 0 = EXACTLY ON TIME',*ON)
K('seq deja vu','DEJA VU','REPEATS WHAT CHANCE, RANDOM AND JITTER JUST DID. MIDDLE = THE SAME LOOP EVERY TIME',('nothing is drawn: CHANCE = 100 %, RANDOM, JITTER, VEL RND, LEN RND and FILL = 0, no WHEN with a percentage, no RANDOM arpeggio, no SEQ RANDOM or SEQ SLIDE in use','NOTHING NOW: THERE IS NOTHING RANDOM TO REPEAT. TURN UP RANDOM FIRST'),*ON)
K('seq swing','SWING','PLAYS EVERY SECOND STEP LATER')
K('random length','LENGTH','HOW MANY STEPS THIS PART HAS, 1 TO 64. EACH PART CAN HAVE ITS OWN')
K('tempo','RATE','HOW FAST THIS PART RUNS. ONE CLICK = HALF OR TWICE AS FAST. TEMPO IS ON DISPLAY KNOB 2')
K('part','PART','PICKS ONE OF 8 INSTRUMENTS: CLICK IT ON THE DISPLAY OR PRESS STEP 1 TO 8',('the part has 0 voices','THE PART YOU SEE IS SILENT: IT HAS NO VOICES. PRESS PART AND TURN VOICES UP'))
K('help','HELP','SHOWS THESE TEXTS. PRESS IT AGAIN TO TURN THEM OFF')
K('scale','SCALE','SHOWS SCALE AND ROOT ON THE DISPLAY: THE NOTES THAT RANDOM MAY PICK')
K('step note','NOTE','THE NOTE OF THE STEP YOU TOUCHED LAST. OR DRAG THE STEP ON THE DISPLAY UP AND DOWN')
K('random spread','SPREAD','HOW FAR RANDOM JUMPS. LEFT = ALWAYS THE SAME, MIDDLE = MOSTLY SHORT, RIGHT = FAR',RZ)
K('random bias','BIAS','WHICH WAY RANDOM JUMPS. LEFT = MOSTLY DOWN, RIGHT = MOSTLY UP',RZ)
K('random steps','STEPS','HOW MANY NOTES OF THE SCALE RANDOM MAY PICK. RIGHT = FEWER, FULLY RIGHT = ONLY OCTAVES',RZ)
K([f'bar {i}' for i in range(1,5)],'BAR 1 TO 4','SHOWS THESE 16 STEPS ON THE STEP BUTTONS',('the bar lies beyond LENGTH','NOT IN USE: TURN LENGTH UP TO REACH IT'))
K([f'step {i}' for i in range(1,17)],'STEPS 1 TO 16','CLICK = ON, ONE-SHOT, OFF. RIGHT-CLICK = HOLD IT, SO KNOBS CHANGE ONLY THIS STEP',('the step lies beyond LENGTH','NOT IN USE: TURN LENGTH UP TO REACH IT'),('the step is a one-shot','YELLOW = IT PLAYS ONCE. STOP WHILE STOPPED ARMS IT AGAIN'))
K('notes from','SEQ / MIDI','WHICH NOTES THE FOUR TEAL KNOBS WORK ON: THE STEPS, KEYS YOU PLAY, OR BOTH')
K('mute','MUTE','SILENCES THE PART YOU SEE. ITS STEPS KEEP RUNNING')
K('pattern','PATTERN','GOES TO PATTERN 1, 2, 3, 4, FOR ALL PARTS. FOR 5 TO 16 CLICK THE PATTERN NAME ON THE DISPLAY')
K('arp','ARP','SPLITS A CHORD INTO SINGLE NOTES, ONE AFTER ANOTHER',('ARP MODE = OFF','IT IS OFF: PRESS ARP, THEN TURN DISPLAY KNOB 1'))
K('matrix','MATRIX','THE LIST OF EVERYTHING THAT IS PLUGGED IN. LINE 1 TO 32 ARE YOURS TO FILL')
K('setup','SETUP','VOICES, UNISON, PORTAMENTO, MIDI CHANNEL, AND EVERY VOICE BY ITSELF')
K('undo','UNDO','TAKES BACK THE LAST CHANGE, UP TO 100 OF THEM')
VIEW=[('a step is held','IT MEANS THE STEP YOU HOLD'),('PATTERN is open','IT MEANS THE WHOLE PATTERN, ALL 8 PARTS')]
K('copy','COPY','COPIES THE BAR YOU ARE IN',*VIEW); K('paste','PASTE','PUTS WHAT YOU COPIED HERE',('nothing is copied','NOTHING IS COPIED YET'),*VIEW)
K('clear','CLEAR','EMPTIES ONLY WHAT THE DISPLAY SHOWS. UNDO BRINGS IT BACK',('a step is held','NOW: THE STEP YOU HOLD'),('PATTERN is open','NOW: THIS PATTERN IN ALL 8 PARTS'),('MATRIX is open','NOW: THE CHOSEN LINE'),('the list of voices is shown','NOW: THE CHOSEN VOICE'),('the steps are shown','NOW: THE BAR YOU SEE'),('anything else is shown','NOTHING NOW: PRESS BAR 1 TO 4 TO SEE THE STEPS FIRST'))
K('play','PLAY','STARTS THE STEPS',('CLOCK = HOST, there is a host and it stands still','IT WAITS FOR YOUR MUSIC PROGRAM: START THE SONG TOO'))
K('stop','STOP','STOPS THE STEPS. PRESS IT AGAIN TO ARM ALL ONE-SHOTS')
K('rec','REC','WRITES THE NOTES YOU PLAY INTO THE STEPS. WHILE PLAYING, KNOB MOVES TOO')
# Small letters for the box at the pointer, names of controls in capitals. The hardware display shows everything in capitals.
NAMES='OSC|LFO|VCA|CV|RM|FX SEND|EQ|MIDI|ADSR|STAGES|TIDAL|RAMP|STEP:|STEP \\(AMBER|HOLD:|HOLD \\(PINK|TEAL\\), STEP|OR HOLD|SLOT|LFO|DRY/WET|REVERB|PAGE|MATRIX|SETUP|VACTROL|FOLLOWER|COMPRESS|RHYTHM|COIN TOSS|MAP X|BRIGHT|COLD|SUNNY|SCORCHED|ARP|SEQ / MIDI|MIX / RM|SEGMENTS|SUSTAIN|ATTACK|DECAY|RELEASE|DELAY|TIMBRE|HARMONICS|MORPH|TIME:|SLOPE:|SHAPE:|SMOOTHNESS:|REDUCE:|MODE:|ENVELOPE:|CLOCK|SWING|CHANCE|RANDOM|JITTER|TEMPO|RATE|SYNC|AMBROSIA|HZ|MOD 1|MOD 2|MOD TRIG|AMP TRIG|FILTER TRIG|HELP|DENSITY'
FIX=[('and frequency does','and FREQUENCY does'),('press bar 1','press BAR 1'),('amp trig','AMP trig'),('filter trig','FILTER trig'),('mod trig','MOD trig'),('press source','press SOURCE'),('source is on','SOURCE is on'),('because fill is','because FILL is'),('turn fill up','turn FILL up'),('fill takes','FILL takes'),('sustain: the','SUSTAIN: the'),('scale is on','SCALE is on'),('turn length up','turn LENGTH up'),('because master is','because MASTER is'),('because voice is','because VOICE is'),('because this is','because this is'),('in random','in RANDOM'),('depends on type','depends on TYPE'),('when type is','when TYPE is'),('. type decides','. TYPE decides'),('its level in','its LEVEL in'),('turn voices up','turn VOICES up'),('size belongs','SIZE belongs'),('size is fully','SIZE is fully'),('stop while','STOP while'),('press random','press RANDOM'),('and amp, filter','and AMP, FILTER'),('hz','Hz'),('dry/wet','DRY/WET'),('by random','by RANDOM'),('at RANDOM','at random'),('nothing RANDOM','nothing random'),('delay time','delay time'),('a plain DELAY','a plain delay'),('a DELAY now','a delay now'),('the DELAY time','the delay time'),('the ATTACK. left','the attack. left'),('set eq to on','set EQ to ON'),('ring modulator','ring modulator'),('a times b','A times B'),('before DECAY','before the decay'),('before the ATTACK','before the attack'),('of the ATTACK','of the attack'),('of the DECAY','of the decay'),('of the RELEASE','of the release'),('amp, filter and mod','AMP, FILTER and MOD'),('osc a','OSC A'),('osc b','OSC B'),('= dark, right = open (in low pass)','= dark, right = open (in low pass)')]
def small(t):
    q=re.sub(r'\b(?:'+NAMES+r')(?![A-Z])',lambda m:'\1'.join(['','']) if 0 else m.group().swapcase(),t)      # names to small, then everything swaps
    q=q.swapcase()
    for a,b in FIX: q=q.replace(a,b)
    q=re.sub(r'(^|[.?] )([a-z])',lambda m:m.group(1)+(m.group(2).upper() if m.group(1)!='= ' else m.group(2)),q)
    return q.replace('OSC a','OSC A').replace('OSC b','OSC B').replace('his SLOT is','his slot is').replace('in amp','in AMP').replace('whole STEP','whole step').replace('A SETUP is','A setup is').replace('a SETUP','a setup').replace('grains is','GRAINS is').replace('AMBROSIA','Ambrosia').replace('hold has','HOLD has').replace('= a DELAY','= a delay').replace('Hold has','HOLD has').replace('Undo brings','UNDO brings').replace('EQ to on','EQ to ON').replace('Turns low ','Turns LOW ').replace('Turns high ','Turns HIGH ').replace('Turns lo mid','Turns LO MID').replace('Turns hi mid','Turns HI MID').replace('1,000 HZ','1,000 Hz').replace('20 HZ','20 Hz').replace('osc ','OSC ').replace('STEP (AMBER','STEP (amber').replace('HOLD (PINK','HOLD (pink').replace('TEAL), STEP','teal), STEP').replace('OR HOLD','or HOLD').replace('AMP TRIG','AMP trig').replace('FILTER TRIG','FILTER trig').replace('MOD TRIG','MOD trig')
for h in H:
    h['box']=small(h['text'])
    for n in h['now']: n['box']=small(n['say'])
# EFFECTS and EQ knobs: how to let a source move them. move_box for the mouse (works like this in 0.12.1), move for the hardware.
# Shown last in the box; on the hardware display only when no 'now' line is showing.
MOVED=['fx '+k for k in ('density','size','shape','time','pitch','feedback','dry/wet','reverb')]+['eq '+k for k in ('low','lo mid','hi mid','high')]
for h in H:
    if h['keys'][0] in MOVED:
        h['move']='TO MODULATE IT: SOURCE + TURN = WHAT MOVES IT. PRESS + TURN = HOW MUCH'
        h['move_box']='To modulate it: click SOURCE and turn = what moves it. Right-drag or Ctrl-drag = how much'
here=os.path.dirname(os.path.abspath(__file__))
bad=[(h['title'],len(s),s) for h in H for s in [h['text']]+[n['say'] for n in h['now']]+[h[k] for k in ('move','move_box') if k in h] if len(s)>MAX]
for b in bad: print('TOO LONG',*b)
if len(sys.argv)>1:
    have={k for h in H for k in h['keys']}
    need={n for n in re.findall(r'\d+\.\d+f, (?:true|false), (?:true|false), "([^"]+)"',open(sys.argv[1]).read())}
    src=open(sys.argv[1]).read()
    for a in ('kKnobs','kSliders','kCaps','kButtons'): need|=set(re.findall(r'"([^"]+)"',src.split(a+'[]')[1].split('\n};')[0]))
    print('without a text:',sorted(need-have),'unknown:',sorted(have-need))
# Which Mutable Instruments module a control comes from: shown small beside the title. The names follow that module.
FROM=[('Plaits','A frequency|B frequency|. harmonics|. timbre|. morph|. model .*|. timbre mod|. morph mod|. FM'),('Blinds','multiply .*(gain|mod)'),('Blades','filter (frequency|resonance|mode|drive)'),('Veils','amp LEVEL'),('Streams','amp (response|behaviour)'),('Stages','segment .*'),('Tides','mod .*'),('Beads','fx (density|size|shape|time|pitch|feedback|dry/wet|reverb|freeze|seed|quality)'),('Shelves','eq (low|lo mid|hi mid|high)'),('Marbles','seq (random|timing|deja vu)|random (spread|bias|steps)'),('Grids','seq (fill|map x|map y)'),('Branches','seq chance'),('Yarns','arp')]
for h in H:
    for m,p in FROM:
        if re.fullmatch(p,h['keys'][0]): h['from']=m
if bad or need-have: sys.exit(1)
# As C++. Every condition gets a name; XxlUi::Holds in ui.cc knows what it means.
NAMES={'OSC A LEVEL = 0':'A_SILENT','OSC B LEVEL = 0':'B_SILENT','chosen slot is 1 ':'NO_SOURCE','chosen slot is 1 or 2':'NO_SOURCE','chosen slot is 2 or 3':'EMPTY_SLOT','chosen slot is 3':'EMPTY_SLOT','POST LEVEL':'POST_SILENT',
 'AMP TYPE = ENVELOPE':'AMP_0','AMP TYPE = VACTROL':'AMP_1','AMP TYPE = FOLLOWER':'AMP_2','AMP TYPE = COMPRESS':'AMP_3','AMP ENV source = OFF':'NO_SOURCE','AMP ENV source = ENV 1':'AMP_BY_ENV1','AMP LEVEL':'DRONES','DRY/WET':'DRY',
 'TYPE = ADSR':'ADSR','TYPE = TIDAL':'TIDAL','TYPE is not':'NOT_STAGES','STAGES, KnobUse = USE_OFF':'BLOCK_OFF','STAGES, USE_CURVE':'K_CURVE','STAGES, USE_END':'K_END','STAGES, USE_LENGTH':'K_LENGTH','STAGES, USE_HELD':'K_HELD','STAGES, USE_GLIDE':'K_GLIDE','STAGES, USE_OTHER':'K_OTHER','STAGES, block = RAMP':'RAMP','STAGES, block = STEP':'STEP','STAGES, block = HOLD':'HOLD',
 'SOURCE is on and':'PLUGS','SYNC is':'SYNCED','LFO 1 to 4':'IS_LFO','FX SEND':'NO_SEND','DENSITY is':'NO_GRAINS','SIZE is':'IS_DELAY','always':'ALWAYS','SOURCE is on here':'SOURCE_ON','EQ shows MASTER and':'EQ_OFF','EQ shows MASTER':'EQ_MASTER','EQ shows VOICE':'EQ_VOICE',
 'FILL = 0':'FILL_ZERO','RHYTHM':'COIN','SEQ / MIDI = SEQ':'ONLY_STEPS','SEQ / MIDI = MIDI':'ONLY_KEYS','nothing is drawn':'NOTHING_RANDOM','RANDOM = 0':'RANDOM_ZERO','CLOCK = HOST and':'HOST_TEMPO','the part has':'NO_VOICES','the bar lies':'BAR_BEYOND','the step lies':'STEP_BEYOND','the step is a':'IS_ONCE','ARP MODE':'ARP_OFF_NOW',
 'a step is held':'HELD','PATTERN is':'PATTERNS','MATRIX is':'LINES_SHOWN','the list of voices':'VOICES_SHOWN','the steps are':'STEPS_SHOWN','anything else':'ALWAYS','nothing is copied':'NO_COPY','CLOCK = HOST, there':'WAITS'}
def code(c): k=max((n for n in NAMES if c.startswith(n)),key=len,default=None); assert k,c; return NAMES[k]
q=lambda t:json.dumps(t,ensure_ascii=False) if t else 'nullptr'
codes=sorted(set(NAMES.values()))
o='// Made by tools/help_texts.py. Change the texts there.\n#pragma once\nnamespace tips {\nenum Now : short { NO_MORE, '+', '.join(codes)+' };\nstruct Line { Now when; const char* text; };\n'
o+='// keys: the names of the controls in layout.h, each between two bars. now: the first one that is true is shown too.\nstruct Tip { const char* keys; const char* title; const char* from; const char* text; const char* more; Line now[10]; };\nconst Tip kTips[] = {\n'
for h in H: o+='  { '+', '.join([q('|'+'|'.join(h['keys'])+'|'),q(h['title']),q(h.get('from')),q(h['box']),q(h.get('move_box'))])+',\n    { '+', '.join('{ '+code(n['if'])+', '+q(n['box'])+' }' for n in h['now'])+' } },\n'; assert len(h['now'])<10
open(sys.argv[2],'w').write(o+'};\n}  // namespace tips\n')
