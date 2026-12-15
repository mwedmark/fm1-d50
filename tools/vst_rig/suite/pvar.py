# pvar.py BANK IDX "off=val,off=val;..." : level B-A (AC rms 0.25..2.95 s, note 60) of patch variants
import sys, os; sys.path.insert(0,'host'); sys.path.insert(0,'.'); from ab import *; import abrig
if __name__=='__main__':
  b=abrig.load_bank(sys.argv[1]); i=int(sys.argv[2]); p0=bytes(b[i*448:(i+1)*448])
  for spec in sys.argv[3].split(';'):
    p=bytearray(p0)
    if spec:
      for kv in spec.split(','):
        k,v=kv.split('='); p[int(k)]=int(v)
    A=render_a(bytes(p),60,4.0); B=render_b(bytes(p),60,4.0); s=slice(int(.25*SR),int(2.95*SR))
    l=lambda X: abrig.db(np.sqrt(((X[s]-X[s].mean(0))**2).mean()))
    print(f"{spec or 'as is':30s} A {l(A):6.1f} B-A {l(B)-l(A):+.1f}")
