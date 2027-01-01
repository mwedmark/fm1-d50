import sys,os,json; sys.path.insert(0,'host'); from ab import *; from synth import make
# tvftrack.py k=v,k=v ...: one saw partial (note 48, KF 0 unless given): the equivalent static cutoff per 100 ms frame (harmonic
# profile h2..h24 re h1 against a static library per side, cached in host/tvflib_<side>.json), A vs B
f0=130.81; vel=int(os.environ.get('VEL',100)); SECS=float(os.environ.get('SECS',3))
def prof(x):
  n=len(x); S=np.abs(np.fft.rfft(x*np.hanning(n))); fq=np.fft.rfftfreq(n,1/SR)
  h=np.array([20*np.log10(S[np.argmin(abs(fq-k*f0))]+1e-12) for k in range(1,25)]); return np.maximum(h-h[0],-60)
lib={}
for w,R in (('A',render_a),('B',render_b)):
  fn=f'host/tvflib_{w}.json'
  if os.path.exists(fn) and w=='A': lib[w]=json.load(open(fn)); continue
  L={}
  for c in range(0,101,2):
    x=R(make(p1={6:1,8:50,13:c,15:0,18:0}),48,1.5).mean(1)[int(0.4*SR):int(0.5*SR)]; L[c]=list(prof(x))
  json.dump(L,open(fn,'w')); lib[w]=L
for sp in sys.argv[1:]:
  p1={6:1,8:50,15:0}; p1.update({int(k):int(v) for k,v in (x.split('=') for x in sp.split(','))}); print(sp,flush=True)
  for w,R in (('A',render_a),('B',render_b)):
    x=R(make(p1=p1),48,SECS,vel=vel).mean(1); out=[]
    for t in np.arange(0.0,SECS-1.2,0.1):
      pe=prof(x[int(t*SR):int(t*SR)+int(0.1*SR)]); c=min(lib[w],key=lambda c: np.mean(np.abs(pe-np.array(lib[w][c])))); out.append(int(c))
    print(' ',w,' '.join(f"{c:3d}" for c in out),flush=True)
