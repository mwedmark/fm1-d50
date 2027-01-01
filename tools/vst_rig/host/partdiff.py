import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
# partdiff.py bank idx part(0..3 = U1 U2 L1 L2) [k=v...]: that one partial alone (its 54 bytes, LFO/mod routes as stored, a neutral
# common), note 60: harmonics 1..8 (energy bands re total) B-A per window, and level B-A per window
from hdiff import hband
bank=abrig.load_bank(sys.argv[1]); i=int(sys.argv[2]); pt=int(sys.argv[3]); p=bank[i*448:(i+1)*448]
off=[0,64,192,256][pt]; P=dict(enumerate(p[off:off+54])); P.update({int(k):int(v) for k,v in (x.split('=') for x in sys.argv[4:])})
q=make(p1=P); A=render_a(q,60,4.0); B=render_b(q,60,4.0)
for t0,t1 in ((0.0,0.3),(0.3,0.8),(0.8,1.5),(1.5,2.2),(2.2,2.95)):
  s=slice(int(t0*SR),int(t1*SR)); l=abrig.db(np.sqrt(((B[s]-B[s].mean(0))**2).mean()))-abrig.db(np.sqrt(((A[s]-A[s].mean(0))**2).mean()))
  print(f"{t0:.1f}-{t1:.1f} lvl {l:+5.1f} |"," ".join(f"{v:+5.1f}" for v in hband(B,261.63,t0,t1)-hband(A,261.63,t0,t1)) if t1-t0>=0.5 else f"{t0:.1f}-{t1:.1f} lvl {l:+5.1f}")
