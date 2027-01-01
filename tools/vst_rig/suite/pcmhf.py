import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from suite import *
E=np.array([500,1000,2000,4000,6000,8000,10000,12000,13000,14000,15000,16000])
acc=[]
for nm in sys.argv[1:]:
  c=[c for c in cases() if c['area']+' '+c['name']==nm][0]
  _,A,B=run_case((c,'render.js'))
  bA=band_db(A.mean(1),.3,1.5,E); bB=band_db(B.mean(1),.3,1.5,E); d=bA-bB; d-=d[0]; acc.append(d)
  print(nm,' '.join(f"{v:+.1f}" for v in d), '| A',' '.join(f"{v:.0f}" for v in bA))
print('median',' '.join(f"{v:+.1f}" for v in np.median(acc,0)))
