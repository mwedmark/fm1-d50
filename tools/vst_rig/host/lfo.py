import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import *; from chpitch import pitchtrack
# lfo.py rate[,depth,wave] ...: P-Mod LFO-1 on a saw (PW 50), note 48: vibrato rate and p2p cents, A vs B
for sp in sys.argv[1:]:
  v=list(map(int,sp.split(',')))+[50,0][len(sp.split(','))-1:]; r,d,wv=v[0],v[1],v[2]
  p=make(p1={6:1,8:50,3:1},common={25:wv,26:r,22:d}); f0=130.81; line=sp
  for w,X in zip('AB',ab(p,48,8.0)):
    c,e,fs=pitchtrack(X[:,0],f0); c=c[int(0.6*fs):int(6.8*fs)]; cm=c-np.median(c)
    S=np.abs(np.fft.rfft(cm*np.hanning(len(cm)),1<<16)); fq=np.fft.rfftfreq(1<<16,1/fs); b=(fq>0.05)&(fq<30)
    line+=f" | {w} {fq[b][np.argmax(S[b])]:.2f}Hz p2p {np.percentile(c,98)-np.percentile(c,2):.1f}c"
  print(line,flush=True)
