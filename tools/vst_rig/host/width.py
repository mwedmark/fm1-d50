import sys; sys.path.insert(0,'host'); from ab import *; from synth import *
# width.py "dict(common=..., patch=...)" ...: S/M and corr A vs B, saw PW50 note 60
for kv in sys.argv[1:]:
  d=eval(kv); p1=d.pop('p1',{}); p1={6:1,8:50,**p1}
  A,B=ab(make(p1=p1,**d),60,4.0)
  sa,ca=side_mid(A); sb,cb=side_mid(B)
  ra=abrig.db(np.sqrt((A[13000:120000]**2).mean())); rb=abrig.db(np.sqrt((B[13000:120000]**2).mean()))
  print(f"{kv}: S/M A {sa:+.1f} B {sb:+.1f} | corr A {ca:+.2f} B {cb:+.2f} | rms A {ra:.1f} B {rb:.1f}",flush=True)
