"""Plays the VST3 in a real host library with a song position. Usage: host.py Ambrosia.vst3 (needs dawdreamer)"""
import sys, numpy as np, dawdreamer as dd
SR = 44100
def names(p): return {d['name']: d['index'] for d in p.get_parameters_description()}
def onsets(x, bpm):          # for each beat: when the sound starts, looking from 20 ms before to 60 ms after
    out = []
    for k in range(int(np.ceil(len(x)/SR*bpm/60 - .1))):
        at = max(0, int((k*60/bpm - .02)*SR)); w = np.abs(x[at:at + int(.08*SR)]) > .002
        if w.any(): out.append((at + int(w.argmax()))/SR)
    return np.array(out)
def make(bpm, **s):
    g = dd.RenderEngine(SR, 512); g.set_bpm(bpm); p = g.make_plugin_processor('x', sys.argv[1]); n = names(p)
    for k, v in s.items(): p.set_parameter(n[k.replace('_', ' ')], v)
    g.load_graph([(p, [])]); return g, p, n
click = {'Env 1 Time 1': 0, 'Env 1 Time 2': .3, 'Env 1 Time 3': 0, 'Env 1 Time 4': .2, 'FX send': 0, 'Stereo spread': 0, 'Osc A Harmonics': .5, 'Filter Envelope': 0, 'Filter Frequency': 1}
for bpm in (120, 97):
    g, p, n = make(bpm, **{'Seq Mode': 1/3, 'Sequencer play': 1, **{f'Step {i} On': 1 for i in (1, 5, 9, 13)}, **click})
    g.render(4); o = onsets(g.get_audio()[0], bpm); off = 1000*np.abs(o - np.arange(len(o))*60/bpm).max()
    print(bpm, 'BPM: %d notes, off by at most %.2f ms' % (len(o), off), 'ok' if len(o) == int(np.ceil(4*bpm/60 - .1)) and off < 3 else 'FAIL')
    p.save_state('/tmp/xxl.state'); g2, p2, n2 = make(bpm); p2.load_state('/tmp/xxl.state')
    d = [k for k, i in n.items() if 'playing' not in k and 'Last' not in k and 'sounding' not in k and abs(p.get_parameter(i) - p2.get_parameter(n2[k])) > 1e-4]
    print('   saved and opened again: %d of %d values differ' % (len(d), len(n)), d[:4])
