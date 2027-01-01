import sys; sys.path.insert(0,'host'); from ir import *
from scipy.signal import find_peaks
t,r,d=map(int,sys.argv[1:4]); w=sys.argv[4]; K=float(sys.argv[5]) if len(sys.argv)>5 else 2
tm,taus,h,f0=irs(w,t,r,d,K=K,hopper=0.25)
for ch in (0,1):
  print('LR'[ch])
  for i in range(0,len(tm),max(1,len(tm)//14)):
    a=np.abs(h[i,ch]); pk,_=find_peaks(a,distance=8,height=0.08); pk=pk[np.argsort(a[pk])[-5:]]; pk=np.sort(pk)
    print(f" {tm[i]:.2f}s "+" ".join(f"{taus[p]:.2f}:{h[i,ch,p]:+.2f}" for p in pk))
