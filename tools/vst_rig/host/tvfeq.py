import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
# tvfeq.py base depth [k=v ...]: saw note 48, TVF KF 0: the static cutoff whose harmonic profile (h2..h24 re h1) best matches the
# sustained TVF-envelope sound (levels 100), per side; the envelope's swing in panel units, A vs B
base,d=int(sys.argv[1]),int(sys.argv[2]); ex={int(k):int(v) for k,v in (x.split('=') for x in sys.argv[3:])}; vel=int(os.environ.get('VEL',100))
f0=130.81
def H(X): x=X.mean(1); h=abrig.harmonics(x,f0,0.4,1.2) if False else None; 
def prof(X):
  x=X.mean(1)[int(0.4*SR):int(1.2*SR)]; n=len(x); S=np.abs(np.fft.rfft(x*np.hanning(n))); fq=np.fft.rfftfreq(n,1/SR)
  h=np.array([20*np.log10(S[np.argmin(abs(fq-k*f0))]+1e-12) for k in range(1,25)]); return h-h[0]
out=[]
for w,R in (('A',render_a),('B',render_b)):
  p1={6:1,8:50,13:base,15:0,18:d,22:0,27:100,28:100,29:100,30:100}; p1.update(ex)
  pe=prof(R(make(p1=p1),48,1.5,vel=vel)); best=None
  for c in range(base,101,2):
    ps=prof(R(make(p1={6:1,8:50,13:c,15:0,18:0}),48,1.5)); e=np.mean(np.abs(np.maximum(pe,-60)-np.maximum(ps,-60)))
    if best is None or e<best[0]: best=(e,c)
  out.append(f"{w} +{best[1]-base} (err {best[0]:.1f} dB)")
print(f"base {base} depth {d} vel {vel} {ex}:",' | '.join(out),flush=True)
