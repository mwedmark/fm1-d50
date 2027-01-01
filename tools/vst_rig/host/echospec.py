import sys; sys.path.insert(0,'host'); from revir import *
# echospec.py who,type,ms ...: the wet IR around ms (+-8 ms window), its gain per octave band (dB) per side, and the exact peak time
for sp in sys.argv[1:]:
  w,t,ms=sp.split(','); t=int(t); ms=float(ms); h,D,W=rev_ir(w,t)
  for ch in (0,1):
    c=int(ms/1000*SRA); seg=h[ch][c-int(0.008*SRA):c+int(0.008*SRA)]
    if np.abs(seg).max()<1e-4: print(f"{sp} {'LR'[ch]} none"); continue
    pk=c-int(0.008*SRA)+np.argmax(np.abs(seg))
    S=np.abs(np.fft.rfft(seg*np.hanning(len(seg)),8192)); f=np.fft.rfftfreq(8192,1/SRA)
    bands=[(125,250),(250,500),(500,1000),(1000,2000),(2000,4000),(4000,8000)]
    g=[20*np.log10(S[(f>=a)&(f<b)].mean()/ (len(seg)/2)*2+1e-12) for a,b in bands]
    print(f"{sp} {'LR'[ch]} peak {pk/SRA*1000:.2f}ms {h[ch][pk]:+.2f} | bands 125..8k: "+" ".join(f"{v:+.1f}" for v in g))
