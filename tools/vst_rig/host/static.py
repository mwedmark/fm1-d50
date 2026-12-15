import sys; sys.path.insert(0,'host'); from ir import *
from scipy.signal import find_peaks
for sp in sys.argv[1:]:
  w,t,r,d=map(lambda v:v if v in 'AB' else int(v),sp.split(','))
  tm,taus,h,f0=irs(w,t,r,d,K=1,hopper=0.5,secs=4.0)
  print(sp)
  for ch in (0,1):
    m=h[:,ch].mean(0); a=np.abs(m); pk,_=find_peaks(a,distance=6,height=0.04); pk=pk[np.argsort(a[pk])[-8:]]; pk=np.sort(pk)
    print("  "+'LR'[ch]+": "+" ".join(f"{taus[p]:.2f}:{m[p]:+.2f}" for p in pk))
