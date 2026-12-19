import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
# eqcmp.py WHO: EQ probes on a saw note 36 (cutoff 100): low shelf +12 midpoint per value, high peak +12 centre/Q per value, flat tilt
who=sys.argv[1]; R=render_a if who=='A' else render_b; f0=65.406; K=280
def harm(X,t0=0.4,t1=1.6):
  m=X.mean(1)[int(t0*SR):int(t1*SR)]; n=len(m); S=np.abs(np.fft.rfft(m*np.hanning(n),1<<19)); fq=np.fft.rfftfreq(1<<19,1/SR)
  return np.array([20*np.log10(S[(fq>k*f0-8)&(fq<k*f0+8)].max()+1e-12) for k in range(1,K+1)])
fq=f0*np.arange(1,K+1)
flat=harm(R(make(p1={13:100},common={37:8,38:12,39:12,40:3,41:12}),36,2.0))
for v in (2,5,8,11,14):
  g=harm(R(make(p1={13:100},common={37:v,38:24,39:12,40:3,41:12}),36,2.0))-flat; lo,hi=g[:3].mean(),g[-40:].mean(); mid=(lo+hi)/2
  i=np.argmax(g<mid); print(f"{who} lowshelf v{v}: mid {fq[i]:.0f} Hz  low {lo:+.1f} high {hi:+.1f}",flush=True)
for v in (4,8,12,16,19):
  g=harm(R(make(p1={13:100},common={37:8,38:12,39:v,40:4,41:24}),36,2.0))-flat; k=np.argmax(g); base=np.median(g)
  half=g>base+(g[k]-base)-3; idx=np.where(half)[0]; bw=(fq[idx[-1]]/fq[idx[0]]) if len(idx)>1 else 0
  print(f"{who} peak v{v}: centre {fq[k]:.0f} Hz  peak {g[k]-base:+.1f} base {base:+.1f}  -3dB span x{bw:.2f}",flush=True)
ref=flat[:3].mean(); print(f"{who} flat: "+' '.join(f"{int(f)}Hz {flat[int(round(f/f0))-1]-ref+20*np.log10(int(round(f/f0))):+.1f}" for f in (1000,3000,6000,10000,15000)))
