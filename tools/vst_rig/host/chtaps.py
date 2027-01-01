import sys; sys.path.insert(0,'host'); from ir import *
from scipy.signal import find_peaks
# chtaps.py who type rate depth [secs]: wet/dry IR over time (type 0-based). Prints strongest taps of mean|h| per side with
# position range, signed median gain, and the tap-position modulation rate; plus env of total wet gain.
who=sys.argv[1]; t,r,d=map(int,sys.argv[2:5]); secs=float(sys.argv[5]) if len(sys.argv)>5 else 5.0
tm,taus,h,f0=irs(who,t,r,d,K=2,hopper=0.25,secs=secs)
print(f"{who} type{t+1} r{r} d{d} f0 {f0:.3f} frames {len(tm)} dt {tm[1]-tm[0]:.3f}")
for ch in (0,1):
  a=np.abs(h[:,ch]); mean=a.mean(0); mx=a.max(0)
  pk,_=find_peaks(mx,distance=8,height=0.06); pk=pk[np.argsort(mx[pk])[-8:]]; pk=np.sort(pk)
  out=[]
  for p in pk:
    w=np.where((taus>taus[p]-1.5)&(taus<taus[p]+1.5))[0]
    pos=np.array([taus[w][np.argmax(a[i,w])] for i in range(len(tm))]); g=np.array([h[i,ch,w][np.argmax(a[i,w])] for i in range(len(tm))])
    out.append(f"{taus[p]:.2f}ms g{np.median(g):+.2f}(max{np.abs(g).max():.2f}) pos{pos.min():.2f}..{pos.max():.2f}")
  print(" "+"LR"[ch]+": "+" ; ".join(out))
  e=np.sqrt((h[:,ch]**2).sum(1)); print("   energy per frame min/max dB %.1f/%.1f"%(20*np.log10(e.min()),20*np.log10(e.max())))
