import sys; sys.path.insert(0,'host'); from ab import *; from synth import make
from chpitch import pitchtrack
# lfoshape.py wave sync rate [delay]: P-Mod on LFO-1, saw partial, note 48: pitch (cents) at 0.1 s steps, A vs B
wv,sy,r=map(int,sys.argv[1:4]); dl=int(sys.argv[4]) if len(sys.argv)>4 else 0
p=make(p1={6:1,8:50,3:1},common={22:60,25:wv,26:r,27:dl,28:sy}); f0=130.81
out=[]
for X in ab(p,48,6.0):
  c,e,fs=pitchtrack(X.mean(1),f0); out.append(c)
fs=44100/147
ts=np.arange(0.05,5.0,0.1)
for w,c in zip('AB',out):
  print(w,' '.join(f"{c[int(t*fs)]:+4.0f}" for t in ts))
