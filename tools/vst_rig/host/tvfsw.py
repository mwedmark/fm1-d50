import sys,os,json; sys.path.insert(0,'host'); from ab import *; from synth import make
# tvfsw.py k=v,... : saw partial at NOTE (default 24), TVF KF index KF (default 11 = the pitch's, so the cutoff sits on a fixed
# harmonic): the sustained cutoff (frame FR s) read through each side's own static library (cutoff 0..100 step 1, cached in
# host/tvfsw_<side>_<note>_<kf>.json). Prints base, reading and swing per side.
NOTE=int(os.environ.get('NOTE',24)); KF=int(os.environ.get('KF',11)); f0=440*2**((NOTE-69)/12); FR=float(os.environ.get('FR',1.0))
K=int(float(os.environ.get("KMAX",14000))/f0)
def prof(x):
  n=len(x); S=np.abs(np.fft.rfft(x*np.hanning(n))); fq=np.fft.rfftfreq(n,1/SR); idx=np.round(np.arange(1,K+1)*f0*n/SR).astype(int)
  h=20*np.log10(np.array([S[i-1:i+2].max() for i in idx])+1e-12); return np.maximum(h-h.max(),-70)
lib={}
for w,R in (('A',render_a),('B',render_b)):
  fn=f'host/tvfsw_{w}_{NOTE}_{KF}_{K}.json'
  if os.path.exists(fn) and (w=='A' or not os.environ.get('NEWB')): lib[w]=np.array(json.load(open(fn))); continue
  L=[list(prof(R(make(p1={6:1,8:50,13:c,15:KF,18:0}),NOTE,1.0).mean(1)[int(0.3*SR):int(0.6*SR)])) for c in range(101)]
  json.dump(L,open(fn,'w')); lib[w]=np.array(L)
def read(w,pe):
  d=np.abs(lib[w]-pe).mean(1); i=int(np.argmin(d))
  if 0<i<100: # parabolic refine
    a,b,c=d[i-1],d[i],d[i+1]; den=a-2*b+c; i=i+(0.5*(a-c)/den if den>0 else 0)
  return i
if os.environ.get('MAP'):
  for c in range(0,101,5): print(c,' '.join(f"{w} {read(w,lib[o][c]):5.1f}" for o in 'AB' for w in 'AB'))
for sp in ([] if os.environ.get("TRAJ") else sys.argv[1:]):
  p1={6:1,8:50,15:KF,27:100,28:100,29:100,30:100,22:0}; p1.update({int(k):int(v) for k,v in (x.split('=') for x in sp.split(','))})
  r=[]
  for w,R in (('A',render_a),('B',render_b)):
    x=R(make(p1=p1),NOTE,FR+1.6,vel=int(os.environ.get('VEL',100))).mean(1)[int(FR*SR):int((FR+0.3)*SR)]; r.append(read(w,prof(x)))
  print(f"{sp:28s} A {r[0]:5.1f} B {r[1]:5.1f} swing A {r[0]-p1[13]:+5.1f} B {r[1]-p1[13]:+5.1f} B-A {r[1]-r[0]:+5.1f}",flush=True)
# TRAJ=1: the reading per 100 ms frame over SECS (default 3), the tone's own bytes (no forced levels)
if os.environ.get('TRAJ'):
  S=float(os.environ.get('SECS',3))
  for sp in sys.argv[1:]:
    p1={6:1,8:50,15:KF}; p1.update({int(k):int(v) for k,v in (x.split('=') for x in sp.split(','))}); print(sp,flush=True)
    for w,R in (('A',render_a),('B',render_b)):
      x=R(make(p1=p1),NOTE,S+0.5,vel=int(os.environ.get('VEL',100))).mean(1)
      print(' ',w,' '.join(f"{read(w,prof(x[int(t*SR):int((t+0.3)*SR)])):3.0f}" for t in np.arange(0,S,0.1)),flush=True)
