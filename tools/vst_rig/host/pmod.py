import sys; sys.path.insert(0,'host'); from ab import *; from synth import make
from chpitch import pitchtrack
# pmod.py lfo_sel depth...: single saw partial, WG LFO mod = lfo_sel (byte 3), P-Mod depth c[22] = depth, LFO1 tri at rate 50: pitch p2p A vs B
sel=int(sys.argv[1])
for d in map(int,sys.argv[2:]):
  q=make(p1={6:1,8:50,3:sel},common={22:d,25:0,26:50,27:0,28:0,45:0})
  A,B=ab(q,60,4.0); res=[]
  for X in (A,B):
    c,e,fs=pitchtrack(X.mean(1),261.63); c=c[int(0.8*fs):int(2.8*fs)]
    res.append(np.percentile(c,98)-np.percentile(c,2))
  print(f"sel{sel} depth {d}: p2p A {res[0]:.1f}c B {res[1]:.1f}c ratio {res[1]/max(res[0],1e-3):.3f}",flush=True)
