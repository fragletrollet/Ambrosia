"""Numeric checks of the engine. Usage: check.py RENDER_PROGRAM"""
import subprocess,sys,numpy as np,tempfile,os
from concurrent.futures import ThreadPoolExecutor
R=sys.argv[1]; T=tempfile.mkdtemp(); D='FX_REVERB=0 AMP_FX=0 AMP_SPREAD=0 AMP_VEL=0 OSC_A_DRIFT=0 OSC_B_DRIFT=0 FILTER_ENV=0 FILTER_KEY=0 FILTER_FREQ=1 FILTER_RESO=0.1 ENV1_TIME1=0 ENV1_TIME3=1'
def go(a):
    name,on,tot,notes,extra=a; f=f'{T}/{name}.raw'; r=subprocess.run([R,f,str(on),str(tot),notes]+D.split()+extra.split(),capture_output=True,text=True)
    if r.returncode: print(r.stderr)
    return name,np.fromfile(f,np.float32).reshape(-1,2)[:,0]
def spec(x): w=np.hanning(len(x)); return np.fft.rfftfreq(len(x),1/48000),20*np.log10(np.abs(np.fft.rfft(x*w))*4/len(x)+1e-12)
SEG=' '.join(f'ENV1_{k}' for k in[])
jobs=[('va',2,2,'69','OSC_A_TIMBRE=0.5 OSC_A_MORPH=1 OSC_A_MODEL=1 OSC_A_HARMONICS=0 OSC_A_TIMBRE=0.3'),
 ('self',2,2,'60','MUL_A=0 FILTER_RESO=1 FILTER_FREQ=0.6 OSC_A_MODEL=9 AMP_LEVEL=1'),
 ('exc',2,2,'60','MUL_A=1 FILTER_RESO=1 FILTER_FREQ=0.6 OSC_A_MODEL=9'),
 ('lp',2,2,'60','OSC_A_MODEL=9 OSC_A_TIMBRE=1 OSC_A_HARMONICS=0 OSC_A_MORPH=0 OSC_A_TUNE=48 FILTER_FREQ=0.5712 FILTER_RESO=0'),
 ('open',2,2,'60','OSC_A_MODEL=9 OSC_A_TIMBRE=1 OSC_A_HARMONICS=0 OSC_A_MORPH=0 OSC_A_TUNE=48'),
 ('ring',2,2,'81','OSC_A_MODEL=1 OSC_A_TIMBRE=0 OSC_A_HARMONICS=0 OSC_A_MORPH=0 OSC_B_MODEL=1 OSC_B_TIMBRE=0 OSC_B_HARMONICS=0 OSC_B_MORPH=0 OSC_B_TUNE=7 MUL_A=0 MUL_AB=1'),
 ('post',2,2,'81','OSC_A_MODEL=1 OSC_A_TIMBRE=0 OSC_A_HARMONICS=0 OSC_A_MORPH=0 OSC_B_MODEL=1 OSC_B_TIMBRE=0 OSC_B_HARMONICS=0 OSC_B_MORPH=0 OSC_B_TUNE=7 MUL_POST=0 MUL_POST_MOD=1'),
]
for t,n in((0,'adsr'),(1,'stages'),(2,'tidal')): jobs.append((n,1,2.5,'69',f'ENV1_TYPE={t} ENV1_TIME1=0.55 ENV1_TIME2=0.55 ENV1_TIME3=0.5 ENV1_TIME4=0.6'))
for t,n in((1,'vactrol'),(2,'follower'),(3,'compress')): jobs.append((n,1,2.5,'69',f'AMP_TYPE={t} MUL_B=0 AMP_RESPONSE=0.2'))
jobs.append(('eq',2,2,'60','OSC_A_MODEL=9 OSC_A_TIMBRE=1 OSC_A_HARMONICS=0 OSC_A_MORPH=0 OSC_A_TUNE=48 EQ_LOW=1 EQ_HIMID=-1'))
jobs.append(('fx',1,3,'69','AMP_FX=1 FX_DRYWET=1 FX_REVERB=0.6 FX_DENSITY=0.85 FX_TIME=0.02'))
for q in(1,2,3): jobs.append((f'fx{q}',1,3,'69',f'AMP_FX=1 FX_DRYWET=1 FX_REVERB=0.6 FX_QUALITY={q} FX_DENSITY=0.85 FX_TIME=0.02'))
X=dict(ThreadPoolExecutor(4).map(go,jobs))
f,s=spec(X['va'][24000:]); i=np.argmax(np.where(f>50,s,-200)); print(f'A4 = {f[i]:.2f} Hz')
h=np.zeros(len(f),bool)
for k in range(1,55): h|=abs(f-440*k)<8
print('aliasing, loudest non-harmonic %.0f dB below the note'%(s[i]-s[~h&(f>50)&(f<16000)].max()))
for n in('self','exc'):
    f,s=spec(X[n][48000:]); i=s.argmax(); print(n,'peak %.0f Hz (cutoff knob %.0f), %.1f dB'%(f[i],16.35*2**(.6*10.4),s[i]))
def band(x): f,s=spec(x[24000:]); p=10**(s/10); return lambda c:10*np.log10(p[(f>c*.9)&(f<c*1.1)].mean())
a,b=band(X['lp']),band(X['open']); print('low pass at 1 kHz:',{c:round(a(c)-b(c),1) for c in(100,500,1000,2000,4000,8000)})
a=band(X['eq']); print('EQ low +15, hi mid -15:',{c:round(a(c)-b(c),1) for c in(30,100,400,1000,2000,4000,12000)})
for n in('ring','post'):
    f,s=spec(X[n][24000:]); print(n,[(round(f[j]),round(s[j],1)) for j in sorted(range(len(s)),key=lambda j:-s[j])[:40] if s[j]==s[max(0,j-9):j+10].max()][:4])
for n in('adsr','stages','tidal','vactrol','follower','compress','fx','fx1','fx2','fx3'):
    x=X[n]; e=[np.abs(x[int(t*48000):int(t*48000)+960]).max() for t in(0.01,.05,.1,.2,.4,.7,.98,1.05,1.2,1.5,2.4)]; print(f'{n:9}',*(f'{v:.3f}' for v in e))
