"""Turns the approved panel drawing into the plugin's background picture and control positions.
Usage: make_panel.py PANEL_PY FONT_DIR OUT_DIR   (needs node with playwright)"""
import sys,os,json,subprocess,tempfile,re,shutil
src,fonts,out=sys.argv[1:4]; T=tempfile.mkdtemp()
s=open(src).read()
# All lights off: the plugin draws them. Buttons keep their plain colour.
s=s.replace('def led(x, y, col=\'#fff\', name=\'\', r=1.0):','def led(x, y, col=\'#fff\', name=\'\', r=1.0):\n    col=\'#fff\'')
# The slots of the depth knobs, and the lamps of the still picture.
for a,b in(('r="{1.2 if i == sel else 1.05}" fill="{c if i == sel or not k else pale(c)}" stroke="{INK if i == sel else c if k else "#a9b1b5"}" stroke-width="{.3 if i == sel else .2}"','r="1.05" fill="#c3c9cc" stroke="#a9b1b5" stroke-width=".2"'),
  ("for n, c in (('layer all', '#ffb04d'), ('bar 1', '#ffb04d'), ('play', LTEAL), ('notes from', LTEAL)): add(lamp(n, c))","")): assert a in s,a; s=s.replace(a,b)
# In the plugin the small things are larger than on the plate, where a finger and a part's body set the limits. Only their size
# changes: every control keeps its place. What is smaller than the rest has a neighbour that is close.
def big(a,b):
    global s
    assert s.count(a)==1,(s.count(a),a); s=s.replace(a,b)
def tact_r(n): return 2.75 if n.startswith('multiply') else 2.9 if n.startswith(('segment','choose','mix')) else 2.7 if re.match('envelope [123]',n) else 3 if n.startswith(('fx','eq')) else 3.1
def led_r(n,r): return 1.5 if n=='notes from' else 1.2 if n.startswith('pattern light') else 1.1 if n.startswith('fx ') and n.endswith('light') else 1 if re.match('envelope [123]|choose',n) else 1.2 if 'model' in n or n.startswith('segment') else 1.25
import inspect
big("def tact(x, y, name):","import re\n"+inspect.getsource(tact_r)+inspect.getsource(led_r)+"def tact(x, y, name):")
big('r="2.3" fill="#2b3034"','r="{tact_r(name)}" fill="#2b3034"')
big("def led(x, y, col=\'#fff\', name=\'\', r=1.0):\n    col=\'#fff\'","def led(x, y, col=\'#fff\', name=\'\', r=1.0):\n    col=\'#fff\'; r=led_r(name,r)")
big("text(x+(2.9 if side else 3.3), y+(1.25 if side else .8), 'SLOT', 1.5 if side else 1.9,","text(x+(3.15 if side else 3.85), y+(1.35 if side else .85), 'SLOT', 1.75 if side else 2.1,")
big("text(cx+3.6, y+.85, 'SOURCE', 2.2,","text(cx+4, y+.95, 'SOURCE', 2.45,")
big("text(mx(x+16.5)-6.3, SB+.85, 'SOURCE', 1.9,","text(mx(x+16.5)-6.3, SB+.85, 'SOURCE', 2,")
big("text(A1-6.3, SB+.85, 'SOURCE', 1.9,","text(A1-6.4, SB+.9, 'SOURCE', 2.15,")
big("text(A2+3.5, SB+1.6, 'SLOT', 1.9,","text(A2+3.9, SB+1.95, 'SLOT', 2.15,")
big("text(CX, EY+5.45, 'SOURCE', 2.2)","text(CX, EY+5.6, 'SOURCE', 2.45)")
big("enumerate(['#ffb04d', '#ffcf94', '#fff', '#fff'])","enumerate(['#fff']*4)"); big('cy="{f(RM_-6.12)}" r=".8"','cy="{f(RM_-6.12)}" r="1.2"')
big("n, 1.72, sp=.02","n, 1.88, sp=.02")
logo=os.path.join(os.path.dirname(os.path.abspath(src)),'unknown-cause-logo.svg')      # optional, see LOGO.md
if os.path.exists(logo): shutil.copy(logo,T)
open(T+'/p.py','w').write(s); subprocess.run([sys.executable,T+'/p.py',T],check=True,stdout=subprocess.DEVNULL)
L=json.load(open(T+'/layers.json')); P=json.load(open(T+'/panel.json'))['parts']
X0,W,H,S=34.0,415.0,179.2,8
import base64
ff=''.join(f"@font-face{{font-family:B;font-weight:{w};src:url(data:font/ttf;base64,{base64.b64encode(open(f'{fonts}/{w}.ttf','rb').read()).decode()})}}" for w in(500,600))
open(T+'/p.html','w').write(f'<style>{ff}body{{margin:0}}</style><svg xmlns="http://www.w3.org/2000/svg" width="{W*2}" height="{H*2}" viewBox="{X0} 0 {W} {H}" style="display:block;font-family:B">{L["static"]}</svg>')
open(T+'/s.js','w').write(f"const {{chromium}}=require('playwright');(async()=>{{const b=await chromium.launch();const p=await b.newPage({{viewport:{{width:{int(W*2)},height:{int(H*2)}}},deviceScaleFactor:{S//2}}});await p.goto('file://{T}/p.html');await p.evaluate(()=>document.fonts.ready);await p.waitForTimeout(300);await p.screenshot({{path:'{out}/panel.png'}});await b.close()}})()")
subprocess.run(['node',T+'/s.js'],check=True)
K=[p for p in P if p['kind'].startswith('knob')]; assert len(K)==len(L['rings'])
q=lambda t:'"'+t.replace('×','x')+'"'
h='// Made by tools/make_panel.py from the approved panel drawing. Millimetres.\n#pragma once\nnamespace panel {\n'
h+=f'const float kWidth = {W}f, kHeight = {H}f;\n'
h+='struct Knob { float x, y, ring; int leds; float radius; bool bipolar, clicks; const char* name; };\nconst Knob kKnobs[] = {\n'
h+=''.join(f'  {{ {r["x"]-X0:.2f}f, {r["y"]:.2f}f, {r["r"]}, {r["n"]}, {r["k"]}, {str(bool(r["b"])).lower()}, {str("clicking" in p["kind"]).lower()}, {q(p["name"])} }},\n' for r,p in zip(L['rings'],K))+'};\n'
h+='struct Spot { float x, y; const char* name; };\n'
for a,k in(('Sliders','slider'),('Caps','MEC button'),('Buttons','small button'),('Leds','LED')):
    h+=f'const Spot k{a}[] = {{\n'+''.join(f'  {{ {p["x"]-X0:.2f}f, {p["y"]:.2f}f, {q(p["name"])} }},\n' for p in P if p['kind']==k)+'};\n'
travel=re.search(r"y = s\['y'\]\+[\d.]+-([\d.]+)\*s\['v'\]",open(src).read())[1]; h+=f'const float kTravel = {float(travel)}f;      // of the sliders\n'
d=next(p for p in P if p['kind']=='display'); h+=f'const float kDisplayX = {d["x"]-X0:.2f}f, kDisplayY = {d["y"]}f;\n}}\n'
open(out+'/layout.h','w').write(h)
