# pvarb.py BANK IDX "spec;spec": third-octave bands B-A (B shifted by the global offset) of patch variants, note 60
import sys, os; sys.path.insert(0,'host'); sys.path.insert(0,'.'); sys.path.insert(0,'suite'); from ab import *; import abrig
from suite import band_db, THIRD, global_offset
if __name__=='__main__':
  b=abrig.load_bank(sys.argv[1]); i=int(sys.argv[2]); p0=bytes(b[i*448:(i+1)*448]); g=global_offset(os.environ.get('RJS','render.js'))
  for spec in sys.argv[3].split(';'):
    p=bytearray(p0)
    for kv in spec.split(','):
      if kv: k,v=kv.split('='); p[int(k)]=int(v)
    A=render_a(bytes(p),60,4.0); B=render_b(bytes(p),60,4.0)
    a=band_db(A.mean(1),0.3,2.9,THIRD); bb=band_db(B.mean(1),0.3,2.9,THIRD)
    print(spec, ' '.join(f"{int(THIRD[j])}:{bb[j]-a[j]:+.0f}" for j in range(len(a)) if a[j]>-45))
