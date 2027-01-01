import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from suite import *
G=np.arange(500,16001,250.); acc=[]
for nm in ("osc saw n36","osc saw n48","osc sqr n36","osc saw n24"):
  c=[c for c in cases() if c['area']+' '+c['name']==nm][0]
  _,A,B=run_case((c,'render.js'))
  f0=find_f0(A.mean(1),F(c['note']),.3,1.1); N=int(16500/f0)
  hA=harm_db(A.mean(1)-A.mean(),f0,.3,1.15,N); hB=harm_db(B.mean(1)-B.mean(),f0,.3,1.15,N)
  d=hA-hB; fr=f0*np.arange(1,N+1); ok=(hB>-45)&~np.isnan(d)
  d=d-np.median(d[ok&(fr<2000)])
  acc.append(np.interp(G,fr[ok],d[ok]))
m=np.median(acc,0)
np.save(os.path.join(os.path.dirname(os.path.abspath(__file__)),'lpf_target.npy'),np.c_[G,m])
print(' '.join(f"{g/1000:.1f}:{v:.1f}" for g,v in zip(G[::4],m[::4])))
