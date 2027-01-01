"""Plays the VST3 in a real host library with a song position. Usage: host.py Ambrosia.vst3 (needs dawdreamer)"""
import sys, numpy as np, dawdreamer as dd
SR = 44100
import re
# JUCE keeps the state of a VST3 as XML with its own base64. These two open it and put it back, to set what is no parameter: the pattern.
ABC = '.ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+'
def unpack(t):
    size, t = t.split('.', 1); v = 0
    v = sum(ABC.index(c) << (6*i) for i, c in enumerate(t)); return (v & ((1 << 8*int(size)) - 1)).to_bytes(int(size), 'little')
def pack(b):
    v = int.from_bytes(b, 'little'); return '%d.' % len(b) + ''.join(ABC[v >> 6*i & 63] for i in range((len(b)*8 + 5)//6))
def with_pattern(path, text):
    raw = open(path, 'rb').read(); xml = raw[8:].split(b'\0')[0].decode(); m = re.search('<IComponent>(.*?)</IComponent>', xml)
    s = unpack(m[1]); a = b'pattern1-1\0'; i = s.index(a) + len(a); s = s[:i] + text.encode() + s[s.index(b'\0', i):]
    xml = xml.replace(m[1], pack(s)).encode(); open(path, 'wb').write(raw[:4] + len(xml).to_bytes(4, 'little') + xml + b'\0')
def pattern_in(path):
    raw = open(path, 'rb').read(); m = re.search(b'<IComponent>(.*?)</IComponent>', raw); s = unpack(m[1].decode())
    a = b'pattern1-1\0'; i = s.index(a) + len(a); return s[i:s.index(b'\0', i)].decode()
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
click = {'Env 1 Time 1': 0, 'Env 1 Time 2': .3, 'Env 1 Time 3': 0, 'Env 1 Time 4': .2, 'FX send': 0, 'Stereo spread': 0, 'Osc A Harmonics': .5, 'Filter Mod': 0, 'Filter Frequency': 1}
STEPS = '1 16 7;' + ';'.join('s %d 15 0 800 500 0 0 0 0 0 0 0' % i for i in (0, 4, 8, 12))
for bpm in (120, 97):
    g, p, n = make(bpm, **{'Sequencer play': 1, **click}); g.render(.1); p.save_state('/tmp/xxl.state'); with_pattern('/tmp/xxl.state', STEPS); p.load_state('/tmp/xxl.state')
    g.render(4); o = onsets(g.get_audio()[0], bpm); off = 1000*np.abs(o - np.arange(len(o))*60/bpm).max() if len(o) else 999
    print(bpm, 'BPM: %d notes, off by at most %.2f ms' % (len(o), off), 'ok' if len(o) == int(np.ceil(4*bpm/60 - .1)) and off < 3 else 'FAIL')
    p.save_state('/tmp/xxl.state'); g2, p2, n2 = make(bpm); p2.load_state('/tmp/xxl.state'); p2.save_state('/tmp/xxl2.state')
    d = [k for k, i in n.items() if not re.search('playing|Last|sounding|Key event|[Ss]tep', k) and abs(p.get_parameter(i) - p2.get_parameter(n2[k])) > 1e-4]
    print('   saved and opened again: %d of %d values differ' % (len(d), len(n)), d[:4], 'pattern', 'ok' if pattern_in('/tmp/xxl2.state') == STEPS else 'FAIL ' + pattern_in('/tmp/xxl2.state'))
