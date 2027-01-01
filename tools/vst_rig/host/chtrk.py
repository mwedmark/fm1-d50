import sys; sys.path.insert(0,'host'); from ir import *
from scipy.signal import find_peaks
# chtrk.py who type rate depth secs: per frame (every ~0.25 s) the 4 strongest taps below 58 ms per side (ms:gain)
who=sys.argv[1]; t,r,d=map(int,sys.argv[2:5]); secs=float(sys.argv[5])
tm,taus,h,f0=irs(who,t,r,d,K=2,hopper=0.5,secs=secs)
print(f"{who} type{t+1} r{r} d{d}")
step=max(1,int(round(0.25/(tm[1]-tm[0]))))
for i in range(0,len(tm),step):
  row=[]
  for ch in (0,1):
    m=h[i,ch]; a=np.abs(m)*(taus<58); pk,_=find_peaks(a,distance=6,height=0.08); pk=pk[np.argsort(a[pk])[-4:]]; pk=np.sort(pk)
    row.append(" ".join(f"{taus[p]:5.2f}:{m[p]:+.2f}" for p in pk))
  print(f" {tm[i]:4.2f} L {row[0]:40s} | R {row[1]}")
