import sys; sys.path.insert(0,'host'); from ir import *
from scipy.signal import find_peaks
def taps(who,t,r,d,n=3,extra=None,quiet=False,secs=10.0):
  tm,taus,h,f0=irs(who,t,r,d,K=1,hopper=0.25,extra=extra,secs=secs)
  fs=1/(tm[1]-tm[0]); res=[]
  for ch in (0,1):
    a=np.abs(h[:,ch]); prof=a.mean(0)
    pk,_=find_peaks(prof,distance=int(5/0.05)); pk=pk[np.argsort(prof[pk])[-n:]]; pk=np.sort(pk)
    row=[]
    for p in pk:
      idx=np.where((taus>taus[p]-4)&(taus<taus[p]+4))[0]
      j=np.argmax(a[:,idx],1); pos=taus[idx][j]; g=h[np.arange(len(tm)),ch,idx[j]]
      f,amp,ph=sine_fit(pos,fs)
      row.append(dict(pos=np.median(pos),lo=pos.min(),hi=pos.max(),g=np.median(g),f=f,amp=amp,ph=ph))
    res.append(row)
  if not quiet:
    print(f"{who} type{t+1} r{r} d{d}"+(f" {extra}" if extra else ""))
    for ch in (0,1):
      print("  "+'LR'[ch]+": "+" ; ".join(f"{x['pos']:.2f}ms g{x['g']:+.2f} [{x['lo']:.2f}..{x['hi']:.2f}] {x['f']:.2f}Hz ±{x['amp']:.2f} ph{x['ph']/2/np.pi%1:.2f}" for x in res[ch]))
  return res
if __name__=="__main__":
  for spec in sys.argv[1:]:
    w,t,r,d=spec.split(','); taps(w,int(t),int(r),int(d))
