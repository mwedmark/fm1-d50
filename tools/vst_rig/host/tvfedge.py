import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
# tvfedge.py NOTE k=v,... : saw partial; harmonic levels re an ideal saw (1/k), smoothed over 1/3 oct: the frequency (Hz) where they
# power centroid (Hz), per 100 ms frame (A vs B). With no k=v: the static map, cutoff 0..100 step 5, depth 0.
NOTE=int(sys.argv[1]); f0=440*2**((NOTE-69)/12); SECS=float(os.environ.get('SECS',2.0)); DB=float(os.environ.get('DB',10))
def edge(x):
  n=len(x); S=np.abs(np.fft.rfft(x*np.hanning(n))); fq=np.fft.rfftfreq(n,1/SR); K=int(min(19000,SR/2-500)/f0)
  h=np.array([20*np.log10(S[np.argmin(abs(fq-k*f0))]+1e-12)+20*np.log10(k) for k in range(1,K+1)]); h-=h[0]
  p=10**((h-20*np.log10(np.arange(1,K+1)))/10); return float((p*np.arange(1,K+1)).sum()/p.sum()*f0)
if len(sys.argv)==2:
  for c in range(0,101,5):
    r=[]
    for R in (render_a,render_b):
      x=R(make(p1={6:1,8:50,13:c,15:0,18:0}),NOTE,1.5).mean(1)[int(0.4*SR):int(0.6*SR)]; r.append(edge(x))
    print(f"c {c:3d} A {r[0]:7.0f} B {r[1]:7.0f} Hz  B/A {12*np.log2(r[1]/r[0]):+5.1f} st",flush=True)
for sp in sys.argv[2:]:
  p1={6:1,8:50,15:0}; p1.update({int(k):int(v) for k,v in (x.split('=') for x in sp.split(','))}); print(sp,flush=True)
  for w,R in (('A',render_a),('B',render_b)):
    x=R(make(p1=p1),NOTE,SECS,vel=int(os.environ.get('VEL',100))).mean(1)
    print(' ',w,' '.join(f"{edge(x[int(t*SR):int(t*SR)+int(0.1*SR)]):6.0f}" for t in np.arange(0.0,SECS-1.1,0.1)),flush=True)
