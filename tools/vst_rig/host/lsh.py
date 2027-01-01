import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
# lsh.py v...: low shelf +12 (and -12 with NEG=1) at index v: gain re flat at 65..4186 Hz per octave, A vs B
f0=65.406; K=70
def harm(X,t0=0.4,t1=1.6):
  m=X.mean(1)[int(t0*SR):int(t1*SR)]; n=len(m); S=np.abs(np.fft.rfft(m*np.hanning(n),1<<19)); fq=np.fft.rfftfreq(1<<19,1/SR)
  return np.array([20*np.log10(S[(fq>k*f0-8)&(fq<k*f0+8)].max()+1e-12) for k in range(1,K+1)])
g12=0 if os.environ.get('NEG') else 24
for v in map(int,sys.argv[1:]):
  for w,R in (('A',render_a),('B',render_b)):
    flat=harm(R(make(p1={13:100},common={37:8,38:12,39:12,40:3,41:12}),36,2.0))
    g=harm(R(make(p1={13:100},common={37:v,38:g12,39:12,40:3,41:12}),36,2.0))-flat
    print(f"v{v} {w} "+' '.join(f"{f0*k:.0f}:{g[k-1]:+.1f}" for k in (1,2,3,4,6,8,12,16,24,32,48,64)),flush=True)
