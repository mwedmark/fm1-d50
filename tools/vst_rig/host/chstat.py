import sys; sys.path.insert(0,'host'); from ir import *
from scipy.signal import find_peaks
# chstat.py who type rate depth: signed mean IR (wet vs dry) per side, the 12 strongest taps (ms:gain), and the energy share
who=sys.argv[1]; t,r,d=map(int,sys.argv[2:5])
tm,taus,h,f0=irs(who,t,r,d,K=2,hopper=0.5,secs=4.0)
print(f"{who} type{t+1} r{r} d{d}")
for ch in (0,1):
  m=np.median(h[:,ch],0); a=np.abs(m); pk,_=find_peaks(a,distance=4,height=0.03); pk=pk[np.argsort(a[pk])[-12:]]; pk=np.sort(pk)
  print("  "+'LR'[ch]+": "+" ".join(f"{taus[p]:.2f}:{m[p]:+.2f}" for p in pk)+f"  | sumsq {np.sum(m[pk]**2):.2f}")
