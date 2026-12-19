import sys; sys.path.insert(0,'host'); from ab import *; from synth import make
from chpitch import pitchtrack
# lfodelay.py delay...: tri LFO-1 rate 70 on pitch: times where the 1-period running p2p reaches 5/50/90 % of full, A vs B
for dl in map(int,sys.argv[1:]):
  p=make(p1={6:1,8:50,3:1},common={22:60,25:0,26:70,27:dl,28:1}); line=f"delay {dl}"
  for w,X in zip('AB',ab(p,48,9.0)):
    c,e,fs=pitchtrack(X.mean(1),130.81); n=int(0.335*fs)
    rp=np.array([np.ptp(c[i:i+n]) for i in range(int(0.15*fs),int(7.5*fs)-n)]); full=np.median(rp[-int(fs):])
    t=lambda q: (np.argmax(rp>q*full)+n)/fs+0.15
    line+=f" | {w} 5% {t(.05):.3f} 50% {t(.5):.3f} 90% {t(.9):.3f} s, {full:.0f}c"
  print(line,flush=True)
