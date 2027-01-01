"""Turns the approved panel drawing into the plugin's background picture and control positions.
Usage: make_panel.py PANEL_PY FONT_DIR OUT_DIR   (needs node with playwright)"""
import sys,os,json,subprocess,tempfile,re,shutil
src,fonts,out=sys.argv[1:4]; T=tempfile.mkdtemp()
s=open(src).read()
# All lights off: the plugin draws them. Buttons keep their plain colour.
s=s.replace('def led(x, y, col=\'#fff\', name=\'\', r=1.0):','def led(x, y, col=\'#fff\', name=\'\', r=1.0):\n    col=\'#fff\'')
s=s.replace("('PLAY', LTEAL)","('PLAY', None)")
for n in("('RANDOM', LTEAL)","('DRUMS', LPINK)","('BRANCH', LAMB)"): assert n in s; s=s.replace(n,n.split(',')[0]+', None)')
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
