import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from suite import *
for nm in sys.argv[1:]:
  c=[c for c in cases() if c['area']+' '+c['name']==nm][0]
  _,A,B=run_case((c,'render.js'))
  f0=find_f0(A.mean(1),F(c['note']),.3,1.1)
  hA=harm_db(A.mean(1)-A.mean(),f0,.3,1.15,200); hB=harm_db(B.mean(1)-B.mean(),f0,.3,1.15,200)
  d=hA-hB; d-=np.nanmedian(d[:4])
  for fq in (1000,2000,4000,6000,8000,10000,11000,12000,13000,14000,15000,16000,18000):
    k=int(round(fq/f0))-1
    if k<200 and not np.isnan(d[k]): print(nm,fq,f"{np.nanmedian(d[max(0,k-1):k+2]):.2f}",f"A {hA[k]:.0f} B {hB[k]:.0f}")
