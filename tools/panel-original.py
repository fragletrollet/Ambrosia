"""The front panel drawing that the plugin shows. Millimetres from its top left corner. Used by make_panel.py."""
import math, json, sys, os
out = sys.argv[1]
W, H = RW, RH = 483.0, 179.2
OX = 36.45                          # left edge of the drawing before it is stretched, see mx and my
INK, GREY, BG = '#1d2124', '#5d656b', '#e8eaeb'
TEAL, AMB, PINK = '#00757d', '#8a5a00', '#b81c4d'
LTEAL, LAMB, LPINK = '#00a5ad', '#f0a020', '#e0306a'
KN = {'XL': (13, 21, 9.5), 'L': (10, 15, 7), 'S': (7, 11, 4.6), 'P': (6.1, 11, 4.6)}
CV = {'fall': 'M-1 0.002L-0.99 -0.989L-0.01 0.981L0.01 -0.989L0.99 0.981L1 0.002', 'tri': 'M-1 0.99L-0.51 -0.97L-0.5 -0.994L-0.01 0.966L0 0.99L0.49 -0.97L0.5 -0.994L0.99 0.966L1 0.99', 'rise': 'M-1 0.995L-0.01 -0.995L0 0.995L0.99 -0.995L1 0.995', 'lean': 'M-1 0.998L-0.8 0.794L-0.68 0.591L-0.61 0.395L-0.57 0.216L-0.54 -0.0038L-0.52 -0.272L-0.51 -0.532L-0.5 -0.999L-0.3 -0.795L-0.18 -0.593L-0.11 -0.398L-0.07 -0.222L-0.04 -0.0056L-0.02 0.254L-0.01 0.498L0 0.998L0.2 0.794L0.32 0.591L0.39 0.395L0.43 0.216L0.46 -0.0038L0.48 -0.272L0.49 -0.532L0.5 -0.999L0.7 -0.795L0.82 -0.593L0.89 -0.398L0.93 -0.222L0.96 -0.0056L0.98 0.254L0.99 0.498L1 0.998', 'squ': 'M-1 0.95L-0.97 0.441L-0.94 0.0643L-0.9 -0.291L-0.85 -0.575L-0.79 -0.773L-0.69 -0.925L-0.51 -0.999L-0.5 -0.97L-0.47 -0.456L-0.44 -0.0749L-0.4 0.284L-0.35 0.571L-0.29 0.771L-0.19 0.924L-0.01 0.999L0 0.95L0.03 0.441L0.06 0.0643L0.1 -0.291L0.15 -0.575L0.21 -0.773L0.31 -0.925L0.49 -0.999L0.5 -0.97L0.53 -0.456L0.56 -0.0749L0.6 0.284L0.65 0.571L0.71 0.771L0.81 0.924L0.99 0.999L1 0.95', 'sine': 'M-1 0.999L-0.94 0.906L-0.87 0.653L-0.67 -0.479L-0.6 -0.797L-0.54 -0.96L-0.5 -0.999L-0.44 -0.909L-0.37 -0.657L-0.17 0.474L-0.1 0.794L-0.04 0.958L0 0.999L0.06 0.906L0.13 0.653L0.33 -0.479L0.4 -0.797L0.46 -0.96L0.5 -0.999L0.56 -0.909L0.63 -0.657L0.83 0.474L0.9 0.794L0.96 0.958L1 0.999', 'soft': 'M-1 0.303L-0.93 0.528L-0.87 0.612L-0.8 0.583L-0.71 0.402L-0.56 -0.0839L-0.46 -0.449L-0.4 -0.588L-0.33 -0.614L-0.25 -0.501L-0.13 -0.164L0.04 0.445L0.1 0.584L0.17 0.61L0.25 0.497L0.37 0.16L0.54 -0.449L0.6 -0.588L0.67 -0.614L0.75 -0.501L0.87 -0.164L1 0.303', 'fold': 'M-1 0.893L-0.96 0.858L-0.92 0.759L-0.86 0.521L-0.84 0.487L-0.82 0.5L-0.78 0.606L-0.76 0.62L-0.74 0.554L-0.72 0.398L-0.68 -0.0361L-0.66 -0.173L-0.64 -0.176L-0.62 -0.038L-0.58 0.401L-0.56 0.507L-0.54 0.445L-0.52 0.225L-0.48 -0.351L-0.46 -0.498L-0.44 -0.473L-0.42 -0.302L-0.4 -0.0692L-0.38 0.122L-0.36 0.193L-0.34 0.119L-0.32 -0.0661L-0.3 -0.293L-0.28 -0.486L-0.26 -0.598L-0.24 -0.621L-0.18 -0.488L-0.16 -0.498L-0.12 -0.635L-0.08 -0.792L-0.04 -0.87L0 -0.894L0.04 -0.86L0.08 -0.766L0.14 -0.527L0.16 -0.488L0.18 -0.497L0.22 -0.601L0.24 -0.621L0.26 -0.565L0.28 -0.417L0.32 0.0176L0.34 0.165L0.36 0.182L0.38 0.0562L0.42 -0.383L0.44 -0.503L0.46 -0.459L0.48 -0.252L0.52 0.329L0.54 0.491L0.56 0.482L0.58 0.323L0.6 0.0914L0.62 -0.108L0.64 -0.193L0.66 -0.132L0.68 0.0453L0.72 0.471L0.74 0.592L0.76 0.622L0.82 0.489L0.84 0.495L0.88 0.627L0.92 0.786L0.96 0.868L1 0.893', 'slow': 'M-1 0.999L-0.92 0.951L-0.84 0.849L-0.74 0.653L-0.62 0.341L-0.38 -0.369L-0.28 -0.629L-0.18 -0.832L-0.1 -0.941L-0.02 -0.996L0.06 -0.97L0.14 -0.882L0.24 -0.702L0.36 -0.403L0.62 0.364L0.72 0.625L0.82 0.829L0.9 0.939L0.98 0.995L1 0.999', 'fast': 'M-1 0.999L-0.955 0.815L-0.895 0.225L-0.825 -0.581L-0.78 -0.919L-0.745 -0.993L-0.7 -0.782L-0.575 0.577L-0.53 0.916L-0.5 0.999L-0.455 0.815L-0.395 0.225L-0.325 -0.581L-0.28 -0.919L-0.245 -0.993L-0.2 -0.782L-0.075 0.577L-0.03 0.916L0 0.999L0.045 0.815L0.105 0.225L0.175 -0.581L0.22 -0.919L0.255 -0.993L0.3 -0.782L0.425 0.577L0.47 0.916L0.5 0.999L0.545 0.815L0.605 0.225L0.675 -0.581L0.72 -0.919L0.755 -0.993L0.8 -0.782L0.925 0.577L0.97 0.916L1 0.999'}
st, parts, rings, sliders = [], [], [], []; HOLD = False; LY = 5.7
f = lambda v: ('%.2f' % v).rstrip('0').rstrip('.')
def add(s): st.append(s)
TS = 1.3                            # all names and numbers are this much larger than the sizes written below; section titles are not
def text(x, y, s, size=2.7, w=600, fill=INK, a='middle', sp=.12):
    if size < 4 and s not in '−+': y += .35*size*(TS-1); size = round(size*TS, 2)
    add(f'<text x="{f(x)}" y="{f(y)}" font-size="{size}" font-weight="{w}" fill="{fill}" text-anchor="{a}" letter-spacing="{sp}">{s}</text>')
def line(d, col='#9aa2a7', w=.3, dash=None):
    add(f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{w}"' + (f' stroke-dasharray="{dash}" stroke-linecap="round"' if dash else '') + '/>')
def pill(x, y, s, col, w=None, size=2.6):
    w = w or len(s) * 1.5 + 3
    add(f'<rect x="{f(x-w/2)}" y="{f(y-2.3)}" width="{f(w)}" height="4.6" rx="2.3" fill="{col}"/>')
    text(x, y + .95, s, size, 600, '#fff')
def part(kind, x, y, name): parts.append(dict(kind=kind, x=x, y=y, name=name))
def polar(x, y, r, deg): t = math.radians(deg); return x + r * math.sin(t), y - r * math.cos(t)
def arc(x, y, r, a0, a1):
    x0, y0 = polar(x, y, r, a0); x1, y1 = polar(x, y, r, a1)
    return f'M{f(x0)} {f(y0)}A{r} {r} 0 {int(abs(a1-a0)>180)} {int(a1>a0)} {f(x1)} {f(y1)}'
CLICK = ('step note', 'display knob', 'random length', 'tempo')   # encoders with clicks, all others are smooth
def knob(size, x, y, name, label=None, bip=False, vals=(.5, .3, .7), ly=None, lsize=2.7, dark=False, signs=True):
    r, n, k = KN[size]
    g = 1.5 * math.pi * r / (n - 1)
    line(arc(x, y, r, -135, 135.6), '#4a5156' if dark else '#b9c0c4', 1.5, f'0 {g:.4f}')
    add(f'<circle cx="{f(x)}" cy="{f(y)}" r="{k}" fill="#2b3034"/><circle cx="{f(x)}" cy="{f(y)}" r="{f(k*.74)}" fill="#3a4045"/>')
    click = name.startswith(CLICK)
    if click: add(f'<circle cx="{f(x)}" cy="{f(y)}" r="{f(k-.35)}" fill="none" stroke="#dfe3e5" stroke-width=".7" stroke-dasharray=".35 {2*math.pi*(k-.35)/24-.35:.4f}"/>')
    if bip and signs and name != 'mod smoothness':
        o = r * (.83 if size == 'S' else .5)   # clear of the three slot lights
        for s, dx in (('−', -o), ('+', o)): text(x + dx, y + r * .98 + .9, s, 2.6, 600, GREY)
    if label: text(x, ly or y + r + (3.9 if size != 'S' else 3.7), label, lsize, fill='#fff' if dark else INK)
    rings.append(dict(x=round(x,2), y=round(y,2), r=r, n=n, k=k, b=int(bip), v=vals)); part('knob ' + size + (' clicking' if click else ' smooth'), x, y, name)
def cap(x, y, name, label=None, col=None, dy=-7.6, size=2.5, dark=False, turn=False):
    add(f'<circle cx="{f(x)}" cy="{f(y)}" r="5.2" fill="#c3c9cc"/><circle cx="{f(x)}" cy="{f(y)}" r="4.8" fill="#f1f1ee" stroke="#9aa2a6" stroke-width=".25"/>')
    if label: text(x, y + dy, label, size, fill='#fff' if dark else col or INK)
    part('MEC button', x, y, name)
def tact(x, y, name):
    add(f'<circle cx="{f(x)}" cy="{f(y)}" r="2.3" fill="#2b3034"/>'); part('small button', x, y, name)
def led(x, y, col='#fff', name='', r=1.0):
    add(f'<circle cx="{f(x)}" cy="{f(y)}" r="{r}" fill="{col}" stroke="#7b858a" stroke-width=".22"/>'); part('LED', x, y, name)
def slider(x, y, name, vals):
    add(f'<rect x="{f(x-1)}" y="{f(y-16.5)}" width="2" height="33" rx=".6" fill="#23282b"/>')
    for i in range(6): line(f'M{f(x-3.2)} {f(y-15+6*i)}h1.5', '#8d969b', .22)
    sliders.append(dict(x=round(x,2), y=y, v=vals)); part('slider', x, y, name)
def wave(x, y, k, w=2.0, h=1.15, col=INK):   # small printed wave, drawn from the sound engine's own output
    d = 'M' + 'L'.join('%s %s' % (f(x+w*float(p.split()[0])), f(y+h*float(p.split()[1]))) for p in CV[k][1:].split('L'))
    add(f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{.24 if k == 'fold' else .36}" stroke-linejoin="round" stroke-linecap="round"/>')
def ends(x, y, a, b, top=None, sine=False):   # the numbers inside are plate millimetres
    x, y = mx(x), my(y)
    wave(x-8.2, y+11.1, a); wave(x+8.2, y+11.1, b)
    if top: wave(x, y-13.1, top, 1.6 if sine else 2.0)
    if sine: wave(x+6.1, y-11.9, 'sine', 1.5)
def raw(fn, *a, **k): depth[0] += 1; fn(*a, **k); depth[0] -= 1
def sym(x, y, d, col='#fff', w=.38, k=1.0): add(f'<path transform="translate({f(x)} {f(y)}) scale({k})" d="{d}" fill="none" stroke="{col}" stroke-width="{w}" stroke-linejoin="round" stroke-linecap="round"/>')
def title(x0, w, s): text(x0 + w/2 + .12, 13.6, s, 3.5, 600, INK, 'middle', .25)
def sep(x): line(f'M{f(x)} 10V117', '#a9b1b5', .25)
G = {  # small own-drawn glyphs, unit circle
 'g0': 'M-.6 .4L0 -.4V.4L.6 -.4', 'g1': 'M-.65 0L-.4 -.5L-.15 .1L.15 -.1L.4 .5L.65 0', 'g2': 'M-.6 0a.35 .35 0 1 0 .7 0a.35 .35 0 1 0 -.7 0M-.1 0a.35 .35 0 1 0 .7 0a.35 .35 0 1 0 -.7 0',
 'g3': 'M-.65 .4C-.2 .4 -.3 -.5 0 -.5S.2 .4 .65 .4', 'g4': 'M-.6 .4H.6M-.4 0H.4M-.2 -.4H.2', 'g5': 'M-.5 -.5H.5V.5H-.5ZM-.5 0H.5M0 -.5V.5',
 'g6': 'M-.45 .45H.05M-.2 0H.3M.05 -.45H.55', 'g7': 'M-.6 0Q0 -.6 .6 0Q0 .6 -.6 0M-.6 0H.6',
 'r0': 'M-.6 -.3Q-.3 -.6 0 -.3T.6 -.3M-.6 .05Q-.3 -.25 0 .05T.6 .05M-.6 .4Q-.3 .1 0 .4T.6 .4', 'r1': 'M-.65 .1L-.45 -.45L-.3 .4L-.1 -.2L.05 .5L.25 -.5L.4 .3L.65 -.1',
 'r2': 'M-.4 -.35h.01M.35 -.4h.01M0 0h.01M-.35 .4h.01M.45 .3h.01', 'r3': 'M-.6 0Q0 -.7 .6 0Q0 .7 -.6 0M-.6 -.4V.4M.6 -.4V.4', 'r4': 'M-.55 0a.55 .55 0 1 0 1.1 0a.55 .55 0 1 0 -1.1 0M-.2 0a.2 .2 0 1 0 .4 0a.2 .2 0 1 0 -.4 0',
 'r5': 'M-.5 0a.5 .5 0 1 0 1 0a.5 .5 0 1 0 -1 0M0 0h.01', 'r6': 'M-.55 -.3H.55V.3H-.55ZM-.3 -.3L-.05 .3M.05 -.3L.3 .3', 'r7': 'M-.6 -.15Q0 -.45 .6 -.15M-.6 .15Q0 .45 .6 .15M0 -.6V.6'}
def glyph(x, y, k):
    c = '#5a8487' if k[0] == 'g' else '#a06a7b'      # matte, softer than the print
    add(f'<circle cx="{f(x)}" cy="{f(y)}" r="2.1" fill="{c}"/><path transform="translate({f(x)} {f(y)}) scale(1.9)" d="{G[k]}" fill="none" stroke="#fff" stroke-width=".2" stroke-linecap="round" stroke-linejoin="round"/>')

# ---- stretch: the coordinates below are those of layout 5; every centre is moved so that the sections fill the clear width and the upper rows use the space under the titles
KX, KY = 1.0064, 72.95/67.5
def mx(x): return round(241.5+(x-241.5)*KX, 2)
def my(y): return round(104.5-(104.5-y)*KY, 2) if y < 104.5 else y
def at(y): return 104.5-(104.5-y)/KY   # the drawing height that ends up at y on the plate
SB = 94.12; SY = at(SB)                       # SOURCE buttons, one line in all sections
YS = 68.21                          # middle of the sliders
U1 = 31.55                          # upper knob row on the plate; groups round it keep their own spacing
import functools
depth = [0]
def moved(fn, i):
    @functools.wraps(fn)
    def g(*a, **k):
        a = list(a)
        if depth[0] == 0:
            a[i], a[i+1] = mx(a[i]), my(a[i+1])
            if k.get('ly') and fn.__name__ == 'knob': k['ly'] = my(k['ly'])
        depth[0] += 1
        try: return fn(*a, **k)
        finally: depth[0] -= 1
    return g
for n_ in 'text pill arc cap tact led slider glyph'.split(): globals()[n_] = moved(globals()[n_], 0)
knob = moved(knob, 1)
def wave(x, y, k, w=2.0, h=1.15, col=INK):   # small printed wave, drawn from the sound engine's own output
    d = 'M' + 'L'.join('%s %s' % (f(x+w*float(p.split()[0])), f(y+h*float(p.split()[1]))) for p in CV[k][1:].split('L'))
    add(f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{.24 if k == 'fold' else .36}" stroke-linejoin="round" stroke-linecap="round"/>')
def one(x, y, k, w=1.25, h=.8):   # one period of the engine's output, not two: as the symbols on Tides, drawn here
    if k == 'fold': p = [(-1, 1), (-.62, -.3), (-.4, .2), (0, -1), (.4, .2), (.62, -.3), (1, 1)]   # a triangle through the wavefolder, with fewer folds than the engine makes
    else: p = [tuple(map(float, q.split())) for q in CV['sine' if k == 'soft' else k][1:].split('L')]; p = [(2*a+1, b) for a, b in p if a <= 0]
    if k == 'soft': h *= .61   # the low-pass rounds the wave and lowers it
    lo, hi = min(b for _, b in p), max(b for _, b in p)
    add('<path d="M' + 'L'.join(f'{f(x+w*a)} {f(y+h*(2*(b-lo)/(hi-lo)-1))}' for a, b in p) + f'" fill="none" stroke="{INK}" stroke-width=".36" stroke-linejoin="round" stroke-linecap="round"/>')
def ends(x, y, a, b, top):   # what the knob gives at its left end, in the middle and at its right end
    x, y = mx(x), my(y); one(x-4.3, y+9.3, a); one(x, y-12.9, top); one(x+4.3, y+9.3, b)
def raw(fn, *a, **k): depth[0] += 1; fn(*a, **k); depth[0] -= 1
def sym(x, y, d, col='#fff', w=.38, k=1.0): add(f'<path transform="translate({f(x)} {f(y)}) scale({k})" d="{d}" fill="none" stroke="{col}" stroke-width="{w}" stroke-linejoin="round" stroke-linecap="round"/>')
def title(x0, w, s): depth[0] += 1; text(mx(x0+w/2)+.12, 10, s, 4.8, 600, INK, 'middle', .25); depth[0] -= 1
def sep(x): line(f'M{f(mx(x))} 4V117', '#a9b1b5', .25)

# ---- plate ----------------------------------------------------------------
add(f'<rect width="{W}" height="{H}" rx="2" fill="#c9ced1"/><rect x="35" width="413" height="{H}" fill="{BG}"/>')

R1, R2, R3 = 37, 69.5, 105.92        # knob rows
def osc(x0, nm, v):
    X = lambda x: x0 + WO/2 - 28.25 + x
    title(x0, WO, 'OSC ' + nm); source(X(28.25), at(87.0), nm)
    knob('L', X(12), R1, nm+' frequency', 'FREQUENCY', vals=v[0]); knob('L', X(44.5), R1, nm+' harmonics', 'HARMONICS', vals=v[1])
    knob('L', X(12), R2, nm+' timbre', 'TIMBRE', vals=v[2]); knob('L', X(44.5), R2, nm+' morph', 'MORPH', vals=v[3])
    for i in range(8):
        y = 33.75 + 6.5*i
        glyph(X(24.75), y, f'g{i}'); glyph(X(31.75), y, f'r{i}')
        led(X(28.25), y, [LTEAL, LPINK][nm == 'B'] if i == (0 if nm == 'A' else 3) else '#fff', nm+' model (RGB: teal, pink, amber bank)')
    tact(X(24.5), at(19.95), nm+' model 1-8'); tact(X(32), at(19.95), nm+' model 9-16')
    Q = [mx(x0+WO/2)+15.72*k for k in (-1, 0, 1)]
    for k, q in ((12, Q[0]), (44.5, Q[2])): line(f'M{f(q)} 82.9V90.9', INK, .35, '0 1')
    for q, n, lab, v_, c in zip(Q, (' timbre mod', ' FM', ' morph mod'), ('MOD', 'FM', 'MOD'), v[4:], (('mod', 'lfo'), ('env',), ('play',)) if nm == 'A' else (('env', 'lfo'), ('play',), ('mod',))):
        raw(knob, 'S', q, R3, nm+n, lab, True, v_); slots(241.5+(q-241.5)/KX, R3, nm+n, *c); slotb(q+.3*(q == Q[0]), SB, nm+n)
LFOC = '#3c6fe0'
SL = {'env': LTEAL, 'mod': LPINK, 'play': LAMB, 'cv': '#fff', 'lfo': LFOC, None: '#fff'}
def pale(c, q=.38): return '#'+''.join('%02x' % round(int(c[k:k+2], 16)*q+int('e7eaeb'[k-1:k+1], 16)*(1-q)) for k in (1, 3, 5))
def slotlight(X, Y, n, k): led(X, Y, SL[k] if k else '#c3c9cc', n+' slot light', .85)   # one multicolour light: the source in the chosen slot, dark when that slot is empty
def slots(x, y, n, k=None, *rest):   # where the source lights of the other sections are
    depth[0] += 1; slotlight(mx(x), my(y)+5.7, n, k); depth[0] -= 1
def slotb(x, y, n, side=False):   # the slot button of one depth knob (plate mm): steps through slot 1, 2, 3
    depth[0] += 1; tact(x, y, n+' slot'); text(x+(2.9 if side else 3.3), y+(1.25 if side else .8), 'SLOT', 1.5 if side else 1.9, a='start', sp=.05 if side else .12); depth[0] -= 1
def sourceup(cx, n, on=False):   # name and light above the button, where slot buttons stand beside it
    depth[0] += 1; X = mx(cx); led(X, SB-6.6, LTEAL if on else '#fff', n+' source'); tact(X, SB, n+' source'); text(X, SB-3.05, 'SOURCE', 1.9); depth[0] -= 1
def srclight(x, y, n, c, dy=LY): depth[0] += 1; led_src(mx(x), my(y)+dy, n, c); depth[0] -= 1
def led_src(x, y, n, c): led(x, y, SL[c], n+' source light', .85)   # three colours: which kind of source is connected here
def source(cx, y, n, on=False, ly=4.8): depth[0] += 1; source_(mx(cx), my(y), n, on, ly); depth[0] -= 1
def source_(cx, y, n, on, ly):   # hold it to choose where the modulation comes from; light, button and name side by side, the button on the section's centre line
    led(cx-4.8, y, LTEAL if on else '#fff', n+' source'); tact(cx, y, n+' source'); text(cx+3.6, y+.85, 'SOURCE', 2.2, a='start')
U = lambda v: v/KX   # plate mm to drawing mm
WO, WX, WM, WE = U(57), U(33), U(49), U(68)   # every oscillator, MIX / RM, the four middle modules, ENVELOPES: together 411 mm, the width of the boards
PW = 11.45   # both columns of large knobs in the four middle modules stand this far from the centre
x = 241.5+U(36-241.5)
osc(x, 'A', [(.5,.42,.6),(.35,.8,.2),(.6,.25,.9),(.4,.7,.5),(.5,.75,.3),(.5,.5,.62),(.7,.5,.2)]); x += WO; sep(x)
# four-quadrant section
title(x, WX, 'MIX / RM'); depth[0] += 1; tact(mx(x+WX/2), SB, 'mix source'); led(mx(x+WX/2)-4.7, SB, '#fff', 'mix source'); text(mx(x+WX/2)-6.3, SB+.85, 'SOURCE', 1.9, a='end'); depth[0] -= 1   # between the RM and POST rows, on the same line as in the oscillators and the filter
for i, (l, c, v1, v2) in enumerate([('A', TEAL, (.95,.2,.8), (.5,.7,.5)), ('B', PINK, (.8,.9,.5), (.5,.4,.5)), ('A × B', INK, (.5,.85,.1), (.75,.5,.5)), ('POST', AMB, (.5,.5,.9), (.5,.5,.8))]):
    y = R3 if i == 3 else at(29.6 + (R3-29.6)/3*i)      # A level with the upper envelope knobs, POST on R3 like the MOD knobs beside it, SOURCE in the gap above, the name POST between its two labels
    t = 'RM' if i == 2 else l; pill(x+WX/2-.35*(i == 3), y+9.65 if i == 3 else y-7, t, c, {1: 6, 2: 7}.get(len(t), 6.3), 1.75 if i == 3 else 2.6); knob('S', x+WX/2-8, y, f'multiply {l} gain', 'LEVEL', True, v1, lsize=2.3); knob('S', x+WX/2+8, y, f'multiply {l} mod', 'VCA CV', True, v2, lsize=2.3); slotb(mx(x+WX/2+8), SB if i == 3 else my(y)-10.9, f'multiply {l} mod', True); slots(x+WX/2+8, y, f'multiply {l} mod', ('mod', 'play', 'env', 'env')[i], ('lfo', None, None, None)[i])
x += WX; sep(x)
osc(x, 'B', [(.46,.5,.3),(.6,.15,.7),(.3,.8,.4),(.75,.3,.55),(.5,.5,.8),(.4,.5,.5),(.5,.3,.5)]); x += WO; sep(x)
# filter
title(x, WM, 'FILTER'); source(x+WM/2, at(87.0), 'filter'); T = [WM/2+U(16)*k for k in (-1, 0, 1)]
knob('XL', x+WM/2, R1, 'filter frequency', 'FREQUENCY', vals=(.62,.35,.85), ly=53.6)
knob('L', x+WM/2-U(PW), R2, 'filter resonance', 'RESO', vals=(.3,.75,.1)); knob('L', x+WM/2+U(PW), R2, 'filter mode', 'MODE', vals=(0,.5,1))
FM_ = (mx(x+WM/2+U(PW)), my(R2)); FD_ = mx(x+T[2])
knob('S', x+T[0], R3, 'filter mod', 'MOD', True, (.8,.3,.6)); slotb(mx(x+T[0]), SB, 'filter mod'); slots(x+T[0], R3, 'filter mod', 'env', 'mod', 'lfo'); knob('S', x+T[1], R3, 'filter key tracking', None, vals=(.5,1,0)); text(x+T[1], R3+10.7, 'KEY', fill=AMB); knob('S', x+T[2], R3, 'filter drive', 'DRIVE', vals=(.2,.6,.45))
x += WM; sep(x)
# amp
AR_ = (mx(x+12.5), my(R1)); title(x, WM, 'AMP'); depth[0] += 1; A1, A2 = mx(x+WM/2)-5.18, mx(x+WM/2)+5.18; tact(A1, SB, 'amp source'); led(A1-4.7, SB, '#fff', 'amp source'); text(A1-6.3, SB+.85, 'SOURCE', 1.9, a='end'); tact(A2, SB, 'amp MOD slot'); text(A2+6.3, SB+.85, 'MOD SLOT', 1.9, a='start'); depth[0] -= 1; AX = [WM/2+10.3*(i-1.5) for i in range(4)]; AY = YS   # same spacing and height as in ENVELOPES
knob('L', x+WM/2-U(PW), R1, 'amp response', 'RESPONSE', vals=(.3,.7,.5))
line(arc(x+WM/2-U(PW), R1, 11.9, -112, -8), LPINK, .5); line(arc(x+WM/2-U(PW), R1, 11.9, 8, 112), LTEAL, .5)
tact(x+WM/2+5.2, at(19.95), 'amp behaviour'); text(x+WM/2+9.4, at(20.85), 'TYPE', 2.7, a='start')
for i, s in enumerate(['ENVELOPE', 'VACTROL', 'FOLLOWER', 'COMPRESS']):
    led(x+WM/2+5.2, 31.4+4.5*i, LTEAL if i == 0 else '#fff', 'amp type'); text(x+WM/2+7.6, 32.2+4.5*i, s, 2.3, a='start', sp=.05)
for i, (s, v) in enumerate([('ENV', (1,.8,.9)), ('VEL', (.6,.2,.4)), ('MOD', (0,.5,.1)), ('LEVEL', (.1,0,.3))]):
    slider(x+AX[i], at(AY), 'amp '+s, v); text(x+AX[i], at(AY+19.9), 'OFFSET' if s == 'LEVEL' else s, 2.5, fill={'ENV': TEAL, 'VEL': AMB}.get(s, INK))
raw(slotlight, A2+4.7, SB, 'amp MOD', 'mod'); srclight(x+T[0], R3, 'pan', 'lfo'); srclight(x+T[1], R3, 'stereo spread', None); srclight(x+T[2], R3, 'effects send', 'env')   # the mirror image of SOURCE, and what moves the three knobs below
knob('S', x+T[0], R3, 'pan', 'PAN', True, (.5,.35,.65)); knob('S', x+T[1], R3, 'stereo spread', 'SPREAD', vals=(.4,.9,0)); knob('S', x+T[2], R3, 'effects send', 'FX SEND', vals=(.35,.6,.1))
x += WM; sep(x)
# stage envelope
EQ_ = 1.66   # as large as the badges' width allows
title(x, WE, 'ENVELOPES')
sx = [WE/2+10.3*(i-2.5) for i in range(6)]; GE_ = (mx(x+sx[5])-mx(x+sx[0]))/5; CE_ = (mx(x+sx[5])+mx(x+sx[0]))/2   # one grid: button, light, button, light, a quarter of the sliders' distance to each side of a slider
for i in range(6):
    knob('S', x+sx[i], at(23.8) if i % 2 == 0 else at(38.3), f'segment {i+1} shape', None, False, [(.5,.2,.8),(.3,.6,.4),(.5,.5,.5),(.7,.3,.2),(.4,.9,.6),(.5,.1,.3)][i])
    slider(x+sx[i], at(YS), f'segment {i+1} time', [(.1,.7,.3),(.5,.4,.8),(.65,.9,.2),(.4,.6,.6),(.3,.2,.9),(0,.5,.4)][i])
    text(x+sx[i], at(YS+19.1), str(i+1), 2.5)
    text(x+sx[i], at(YS+22.0), ['ATTACK', 'DECAY', 'SUSTAIN', 'RELEASE', 'DELAY', 'HOLD'][i], 2.0, fill=GREY, sp=.03)
    raw(tact, mx(x+sx[i])-GE_/4, 95.6, f'segment {i+1} type'); raw(led, mx(x+sx[i])+GE_/4, 95.6, [LTEAL, LTEAL, LAMB, LTEAL, '#fff', '#fff'][i], 'segment type')
for i in range(6): line(f'M{f(mx(x+sx[i]))} {f((23.8 if i % 2 == 0 else 38.3)+6.4)}V51', INK, .42, '0 1.25')   # which knob belongs to which slider
for i in range(3):   # the same pairs, half a step to the side
    X_ = CE_+GE_*(i-1); raw(tact, X_-GE_/4, R3, f'envelope {i+1}'); raw(led, X_+GE_/4, R3, LTEAL if i == 0 else '#fff', f'envelope {i+1}'); raw(text, X_, R3-3.7, f'ENV {i+1}', 2.4, fill=TEAL)
raw(tact, CE_, 115.3, 'envelope type'); raw(text, CE_, 111.9, 'TYPE', 2.4)
for s, d in zip(['ADSR', 'MULTI', 'FUNC', 'RADAR'], [-2, -1, 1, 2]):
    raw(led, CE_+GE_*d, 115.3, LTEAL if s == 'MULTI' else '#fff', 'envelope type'); raw(text, CE_+GE_*d, 111.9, s, 2.2, sp=.04)
x += WE; sep(x)
# tidal modulator
W_ = WM; MC = x+W_/2; ML, MR = MC-U(PW), MC+U(PW)   # MODULATOR and EFFECTS have the same width, and the same places for the large knobs
title(x, W_, 'MODULATOR')
knob('L', ML, R1, 'mod rate', 'FREQUENCY', vals=(.55,.3,.8)); knob('L', MR, R1, 'mod shape', 'SHAPE', vals=(.5,.1,.9))
knob('L', ML, R2, 'mod slope', 'SLOPE', vals=(.5,.9,.1)); knob('L', MR, R2, 'mod smoothness', 'SMOOTHNESS', True, (.5,.3,.8))
ends(MR, R1, 'lean', 'squ', 'tri'); ends(ML, R2, 'fall', 'rise', 'tri'); ends(MR, R2, 'soft', 'fold', 'tri')
MX = mx(MC)
for d_, n, c, tc in ((-1, 'MOD', '#fff', PINK), (1, 'LFO', '#e8c020', '#2a55b8')):   # MOD 1 and 2, LFO 1 to 4: one button each. Lit = the section's controls belong to it, the colour is the number
    X_ = MX+PW*d_; raw(tact, X_, 91.4, 'choose '+n.lower()); raw(led, X_, 87.3, c, 'choose '+n.lower()); raw(text, X_, 85.5, n, 2.1, fill=tc)
raw(tact, MX, 91.4, 'mod source'); raw(led, MX, 87.3, '#fff', 'mod source'); raw(text, MX, 85.5, 'SOURCE', 2.1)
for X_, y, n, c, d_ in ((ML, 31.55, 'rate', LAMB, 8.5), (MR, 31.55, 'shape', '#c3c9cc', 8.5), (ML, 66.67, 'slope', '#c3c9cc', 8.5), (MR, 66.67, 'smoothness', '#c3c9cc', 8.5), (ML, R3, 'shift', '#c3c9cc', 5.7), (MR, R3, 'level', LTEAL, 5.7)):   # the source lights, as in EFFECTS
    raw(led, mx(X_), y+d_, c, f'mod {n} source light', .85)
knob('S', ML, R3, 'mod shift', 'SHIFT', True, (.6,.4,.9))
knob('S', MR, R3, 'mod level', 'LEVEL', vals=(1, .7, .5))   # SHIFT and LEVEL straight under the large knobs
MC_ = mx(MC)
for n, yb, yl, yt in (('RANGE', 100.7, 104.9, 97.3), ('CYCLE', 111.6, 107.3, 116.3)):   # each light between its button and the centre
    raw(tact, MC_, yb, 'mod '+n.lower()); raw(led, MC_, yl, LAMB, 'mod '+n.lower(), .95); raw(text, MC_, yt, n, 2.0)
x += W_; EL = x; line(f'M{f(mx(x))} 4V174.9', '#a9b1b5', .25)   # one straight line from top to bottom, effects and output to its right
# effects
EXTRA = True      # symbols from the other modules
DOTS = lambda q: ''.join(f'M{a} {b}h.01' for a, b in q)
MK = {  # own drawings in mm, centre 0 0. What they show is the sound code's behaviour; the idea of each comes from the original panels, no line is copied
 'even': 'M-1.5 -.85V.85M-.75 -.85V.85M0 -.85V.85M.75 -.85V.85M1.5 -.85V.85', 'uneven': 'M-1.6 -.85V.85M-1.05 -.85V.85M.05 -.85V.85M.5 -.85V.85M.95 -.85V.85M1.7 -.85V.85',
 'rect': 'M-1.2 .75V-.75H1.2V.75', 'decay': 'M-1.1 .75V-.75Q-.75 .6 1.1 .75', 'bell': 'M-1.3 .75C-.4 .75 -.55 -.75 0 -.75S.4 .75 1.3 .75', 'rev': 'M-1.2 .75L1.1 -.75V.75',
 'turn': 'M0 -.9V.9M-.65 -.6L-1.75 0L-.65 .6ZM.65 -.6L1.75 0L.65 .6Z', 'inf': 'M0 0C.45 -.85 1.5 -.85 1.5 0S.45 .85 0 0S-1.5 -.85 -1.5 0S-.45 .85 0 0Z',
 'loop': 'M.5 -.87A1 1 0 1 1 -.5 -.87M-1.14 -.98L-.5 -.87L-.72 -.26', 'cloud': 'M-.95 .5A.6 .6 0 0 1 -.85 -.65A.9 .9 0 0 1 .8 -.6A.58 .58 0 0 1 .95 .5Z', 'room': 'M0 -1.2L1.1 -.6V.6L0 1.2L-1.1 .6V-.6ZM-1.1 -.6L0 0L1.1 -.6M0 0V1.2',
 'grains': DOTS([(-1.2,-.3),(-.6,.5),(-.1,-.6),(.35,.3),(.9,-.25),(1.3,.55)]), 'tick': 'M0 -.9V.9',
 'lp': 'M-1.4 -.6H.15L1.3 .7', 'bp': 'M-1.5 .7H-.9C-.3 .7 -.4 -.7 0 -.7S.3 .7 .9 .7H1.5', 'hp': 'M1.4 -.6H-.15L-1.3 .7',
 'sin': 'M-1.3 0C-1 -1 -.3 -1 0 0S1 1 1.3 0', 'clip': 'M-1.4 0L-1.15 -.75H-.3L.3 .75H1.15L1.4 0', 'expo': 'M-1.1 .8C.5 .75 .85 .2 1 -.85', 'lin': 'M-1 .8L1 -.8',
 'lowshelf': 'M-1.7 -.7H-.9C0 -.7 0 .5 .9 .5H1.7', 'peak': 'M-1.7 .5H-.9C-.3 .5 -.4 -.8 0 -.8S.3 .5 .9 .5H1.7', 'highshelf': 'M1.7 -.7H.9C0 -.7 0 .5 -.9 .5H-1.7'}
def mark(X, Y, k, q=1.0, col=INK, w=.36): add(f'<path transform="translate({f(X)} {f(Y)}) scale({q})" d="{MK[k]}" fill="{col if k == 'turn' else "none"}" stroke="{col}" stroke-width="{f((.62 if k == 'grains' else .24 if k == 'turn' else w)/q)}" stroke-linejoin="round" stroke-linecap="round"/>')
title(x, W_, 'EFFECTS'); FC = mx(x+W_/2); FP = PW   # centre, and the distance of both columns from it. Large knobs, small knobs and the row below stand where MODULATOR's do
OFF = '#c3c9cc'
def sl(px, py, n, c, dy): led(px, py+dy, {'env': LTEAL, 'mod': LPINK, 'play': LAMB, 'cv': '#fff', None: OFF}[c], n+' source light', .85)
# What each of the six knobs does depends on the effect (plugin/fx_knobs.h). MIX is dry/wet.
for size, X_, y, n, lab, c, bip, v, d_ in (('L', FC-FP, 31.55, 'amount', 'AMOUNT', 'mod', False, (.6,.5,.1), 8.5), ('L', FC+FP, 31.55, 'time', 'TIME', None, False, (.4,.2,.7), 8.5), ('L', FC-FP, 66.67, 'decay', 'FEEDBACK', 'play', False, (.6,.8,.5), 8.5),
                                           ('L', FC+FP, 66.67, 'tone', 'TONE', None, False, (.7,.5,.5), 8.5), ('S', FC-FP, R3, 'pitch', 'PITCH', 'env', True, (.6,.5,.5), 5.7), ('S', FC+FP, R3, 'dry/wet', 'MIX', None, False, (.5,.5,.5), 5.7)):
    raw(knob, size, X_, y, 'fx '+n, lab, bip, v, None, 2.7, signs=False); raw(led, X_, y+d_, {'env': LTEAL, 'mod': LPINK, 'play': LAMB, None: OFF}[c], f'fx {n} source light', .85)
for d_, n, lab, c in ((-1, 'fx type', 'TYPE', '#e8c020'), (1, 'fx quality', 'MODE', '#35b04a')):   # side by side in the middle, lights outside them: one light each, its colour is the choice
    raw(tact, FC+3.75*d_, 18.6, n); raw(led, FC+8.6*d_, 18.6, c, n, 1.2); raw(text, FC+10.6*d_, 19.4, lab, 2.3, a='end' if d_ < 0 else 'start')
for X_, n, lab, c in ((FC-FP, 'fx place motion', 'FX1', LTEAL), (FC, 'fx source', 'SOURCE', '#fff'), (FC+FP, 'fx place reverb', 'FX2', '#fff')):   # the lines of MOD 1 to LFO 4
    raw(tact, X_, 91.4, n); raw(led, X_, 87.3, c, n); raw(text, X_, 85.5, lab, 2.1)
for n, lab, yb, yl, yt in (('fx freeze', 'FREEZE', 100.7, 104.9, 97.3), ('fx seed', 'TRIG', 111.6, 107.3, 116.3)):   # as RANGE and CYCLE
    raw(tact, FC, yb, n); raw(led, FC, yl, '#fff', n, .95); raw(text, FC, yt, lab, 2.0)
x += W_
add(f'<path d="M36 119.2H447" stroke="#9aa2a7" stroke-width=".7" fill="none"/>')
# ---- lower strip ----------------------------------------------------------
SY = 9.6                            # the strip sits this much lower than in layout 3
add(f'<rect x="36" y="{f(112+SY)}" width="142.3" height="53.4" rx="2" fill="#3a4045"/>')
RB = 165.0; RM_ = (133.4+RB)/2
a_, b_ = FM_; mark(a_-5.3, b_+9.9, 'lp', .9); mark(a_+5.3, b_+9.9, 'hp', .9)
if EXTRA:
    mark(a_, b_-12.5, 'bp', .9); mark(FD_-3.9, R3+6.9, 'sin', .9); mark(FD_+3.9, R3+6.9, 'clip', .9)
    a_, b_ = AR_; mark(a_-5.3, b_+9.7, 'expo', .9); mark(a_+5.3, b_+9.7, 'lin', .9)
DX = mx(OX+46); DY = 135.08
add(f'<rect x="{f(DX-39.5)}" y="{f(DY-10.75)}" width="79" height="21.5" rx=".8" fill="#0b0d0e"/>'); part('display', DX, DY, 'display')
# AMBROSIA, print only.
# The logo is in a file of its own, because it is not under the GPL (see LOGO.md). Without the file the panel is drawn without it.
logo_file = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'unknown-cause-logo.svg')
logo = ''.join(l for l in open(logo_file) if l.startswith('<path')).strip() if os.path.exists(logo_file) else ''
add('<g id="logo1" transform="translate(0 .4)"><text x="41.93" y="154.05" font-size="7.857" font-weight="600" letter-spacing="2.203" fill="#e8eaeb">AMBR</text><circle cx="70.37" cy="153.16" r="0.566" fill="#f0a020"/><circle cx="69.72" cy="152.12" r="0.566" fill="#f0a020"/><circle cx="69.63" cy="150.89" r="0.566" fill="#f0a020"/><circle cx="70.10" cy="149.75" r="0.566" fill="#f0a020"/><circle cx="71.04" cy="148.96" r="0.566" fill="#f0a020"/><circle cx="72.23" cy="148.67" r="0.566" fill="#f0a020"/><circle cx="73.43" cy="148.96" r="0.566" fill="#f0a020"/><circle cx="74.37" cy="149.75" r="0.566" fill="#f0a020"/><circle cx="74.83" cy="150.89" r="0.566" fill="#f0a020"/><circle cx="74.74" cy="152.12" r="0.566" fill="#f0a020"/><circle cx="74.09" cy="153.16" r="0.566" fill="#f0a020"/><text x="78.09" y="154.05" font-size="7.857" font-weight="600" letter-spacing="2.203" fill="#e8eaeb">SIA</text></g>')
DK = [OX+15.5+19.75*i for i in range(4)]
for i, v in enumerate([(.5,.6,.4), (.2,.7,.5), (.5,.3,.8), (.6,.1,.9)]): knob('S', DK[i], RB+.3, f'display knob {i+1}', None, False, v, dark=True)
for y, s in ((133.4, 'MENU'), (RM_, 'PAGE'), (RB, 'LOAD')): cap(OX+96.8, y, s.lower().replace('/', ' '), s, dy=7.9, dark=True, size=1.95 if '/' in s else 2.4, turn=True)
PX = 13.4/KX; X0 = 241.5+U(187.65-241.5)     # columns 13.4 mm apart, in the middle of the space between the grey field and EFFECTS / EQ
ROW = 133.4   # one centre line for the knobs
KX_ = lambda i: X0+PX*15/13*i   # fourteen knobs between the first and the last step
for i, (a, n, c, v) in enumerate([('NOTE', 'step note', INK, .5), ('FILL', 'seq fill', INK, 0), ('MAP X', 'seq map x', INK, .6), ('MAP Y', 'seq map y', INK, .35), ('CHANCE', 'seq chance', TEAL, 1), ('RANDOM', 'seq random', TEAL, 0), ('JITTER', 'seq timing', TEAL, 0), ('DEJA VU', 'seq deja vu', TEAL, 0), ('SPREAD', 'random spread', TEAL, .5), ('BIAS', 'random bias', TEAL, .5), ('STEPS', 'random steps', TEAL, .3), ('SWING', 'seq swing', INK, 0), ('LENGTH', 'random length', INK, .24), ('RATE', 'tempo', INK, .45)]):   # one step, drums, random, time
    knob('P', KX_(i), ROW, n, None, a in ('NOTE', 'BIAS'), (v,v,v), signs=False); text(KX_(i), ROW+8.15, a, 2.5, fill=c)
COL = lambda k: X0+PX*(k-1)     # over step k
cap(COL(1), RM_, 'trig', 'TRIG', dy=7.9, turn=True)
for i, (s, e) in enumerate([('ALL', ''), ('AMP', 'ENV 1'), ('FILTER', 'ENV 2'), ('MOD', 'ENV 3')]):   # what TRIG has chosen: a step starts everything, or one envelope
    a_, b_ = mx(X0)+7.6, RM_-4.9+3.6*i; raw(led, a_, b_, '#c4564f' if not i else '#fff', 'trig light'); raw(text, a_+2.2, b_+.8, s, 2.0, a='start')
    if e: raw(text, a_+12.6, b_+.75, e, 1.75, fill=TEAL, a='start', sp=.04)
for k, s in ((4, 'SCALE'), (5, 'MUTE'), (6, 'ARP'), (7, 'PATTERN')): cap(COL(k), RM_, s.lower(), s, dy=7.9, turn=True)
for i, c in enumerate(['#ffb04d', '#ffcf94', '#fff', '#fff']):   # patterns 1 to 4: lit = playing, blinking = waits
    a_, b_ = mx(COL(7))+7.6, RM_-5.1+3*i; raw(led, a_, b_, c, 'pattern light'); raw(text, a_+2.2, b_+.8, str(i+1), 2.0, a='start')
for s_, d_ in (('SEQ', -2.2), ('MIDI', 2.2)): raw(led, mx(COL(9))+8.2, RM_+d_, LTEAL, 'notes from', 1.3); raw(text, mx(COL(9))+10.6, RM_+d_+.85, s_, 2.3, 600, TEAL, 'start')
cap(COL(9), RM_, 'notes from', 'SEQ / MIDI', col=TEAL, dy=7.9, turn=True)   # which notes the teal knobs work on
for i in range(4): cap(COL(13+i), RM_, f'bar {i+1}', f'BAR {i+1}', dy=7.9, turn=True)
# the logo in the free place between SEQ / MIDI and BAR 1, 12 mm tall, in the dark print
import re as re_
if logo: add(re_.sub(r'translate\([^)]*\) scale\([^)]*\)', f'translate({f(mx(COL(11.5))-54.4*.12)} {f(RM_+1.2-50*.12)}) scale(.12)', logo).replace('fill="#e8eaeb"', f'fill="{INK}"'))
# analog Shelves pair on the final mix, under the effects: one gain knob per band round the volume knob; press picks the band for frequency and Q
CX = EL+W_/2; text(CX+.12, 123.9, 'EQ', 4.8, 600, INK, 'middle', .25)
EY = 133.1; text(CX, EY-5.9, 'SOURCE', 2.1); led(CX, EY-4.1, '#fff', 'eq source'); tact(CX, EY, 'eq source')   # name, light, button: as in MODULATOR and EFFECTS
for dx, y, n, c in ((-U(PW), 133.4, 'hi mid', 'mod'), (U(PW), 133.4, 'high', None), (-U(PW), RB, 'lo mid', None), (U(PW), RB, 'low', 'env')): sl(CX+dx, y, 'eq '+n, c, LY)
for i, n in enumerate(['VOICE', 'MASTER']):
    yb, yl, yt = ((159.72, 163.7, 156.5), (170.03, 166.05, 174.7))[i]; tact(CX, yb, 'eq '+n.lower()); led(CX, yl, '#fff' if i == 0 else LTEAL, 'eq '+n.lower(), .95); text(CX, yt, n, 2.0)   # as RANGE and CYCLE
for t, dx, y, v in (('HI MID', -U(PW), 133.4, (.4,.4,.4)), ('HIGH', U(PW), 133.4, (.7,.7,.7)), ('LO MID', -U(PW), RB, (.5,.5,.5)), ('LOW', U(PW), RB, (.62,.62,.62))): knob('S', CX+dx, y, 'eq '+t.lower(), t, True, v, ly=y+10.3, lsize=2.5)
if EXTRA:
    for dx, y, k in ((-U(PW), 133.4, 'peak'), (U(PW), 133.4, 'highshelf'), (-U(PW), RB, 'peak'), (U(PW), RB, 'lowshelf')): mark(CX+dx, y-9.4, k, .9)
knob('S', CX, 149.2, 'volume', 'VOLUME', ly=139.45, lsize=2.1, vals=(.7,.7,.7))
steps = []
for i in range(16):
    xx = X0+PX*i; cap(xx, RB, f'step {i+1}', turn=True); text(xx, RB+7.9, str(i+1), 2.6, 600)
    steps.append(mx(xx))
for r, names in ((ROW, ['MATRIX', 'SETUP', 'UNDO']), (RM_, ['COPY', 'PASTE', 'CLEAR']), (RB, ['SAVE', 'PLAY/STOP', 'REC'])):   # in the grey field, right of MENU, PAGE and LOAD. PLAY/STOP is one button: lit while it plays
    for i, s in enumerate(names): cap(OX+96.8+U(13)*(i+1), r, 'play' if '/' in s else s.lower(), s, dy=7.9, dark=True, size=1.95 if '/' in s else 2.4, turn=True)

# ---- screw heads, as drawn
SCREWS = [(40.2, 18.9), (130.3, 18.9), (229.62, 18.9), (round(mx(EL), 2), 49.1), (55.4, 87.4), (125.21, 91.1), (344.9, 87.4), (round(FC, 2), 79.6), (229.62, 119.0), (179.4, round((133.4+RB)/2, 2)), (round(mx(EL)+.8, 2), round((133.4+RB)/2, 2)), (39.42, 170), (122.24, 161)]
SHOW_SCREWS = False
for sx_, sy_ in SCREWS if SHOW_SCREWS else []:
    dk = sx_ < 140 and sy_ > 121
    add(f'<circle cx="{sx_}" cy="{sy_}" r="2.75" fill="{"#23282b" if dk else "#aeb5b9"}" stroke="{"#5b6469" if dk else "#8d969b"}" stroke-width=".25"/>')
    add('<path d="M' + 'L'.join('%.2f %.2f' % polar(sx_, sy_, 1.15, 60*k) for k in range(6)) + f'Z" fill="{"#0b0d0e" if dk else "#6d767b"}"/>')
depth[0] = 1
# ---- lamps of the still picture
POS = {p['name']: (p['x'], p['y']) for p in parts}
lamp = lambda n, c: f'<circle cx="{f(POS[n][0])}" cy="{f(POS[n][1])}" r="4" fill="{c}"/>'
for n, c in (('bar 1', '#ffb04d'), ('play', LTEAL), ('notes from', LTEAL)): add(lamp(n, c))
# ---- sliders: make_panel.py reads their travel from this line
def slider_height(s): y = s['y']+15-30*s['v'][0]; return y
json.dump(dict(parts=parts), open(os.path.join(out, 'panel.json'), 'w'))
json.dump(dict(static=''.join(st), rings=rings, sliders=sliders, steps=steps), open(os.path.join(out, 'layers.json'), 'w'))
