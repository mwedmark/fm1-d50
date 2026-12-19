import sys; sys.path.insert(0,'host'); from ir import *
# chtrack.py who type lo hi rate,depth ...: track the moving tap within [lo,hi] ms: rate (Hz), half p2p swing (ms), centre, L/R phase
def track(who,t,r,d,lo,hi,secs=12.0):
  secs=float(os.environ.get('SECS',secs))
  tm,taus,h,f0=irs(who,t,r,d,K=1,hopper=0.25,secs=secs)
  idx=np.where((taus>=lo)&(taus<=hi))[0]; fs=1/(tm[1]-tm[0]); res=[]
  for ch in (0,1):
    a=np.abs(h[:,ch][:,idx]); tt=taus[idx]; j=[int(np.argmax(a.mean(0)))]
    for i in range(len(tm)):
      k=j[-1]; w=np.where(np.abs(tt-tt[k])<=1.2)[0]; j.append(w[np.argmax(a[i,w])])
    j=np.array(j[1:]); pos=tt[j]; g=np.median(h[np.arange(len(tm)),ch,idx[j]])
    p=pos-pos.mean(); n=1<<16; S=np.abs(np.fft.rfft(p*np.hanning(len(p)),n)); fq=np.fft.rfftfreq(n,1/fs); b=(fq>0.05)&(fq<15)
    f=fq[b][np.argmax(S[b])]
    ph=np.angle(np.sum(p*np.exp(-2j*np.pi*f*np.arange(len(p))/fs)))
    res.append(dict(f=f,sw=(np.percentile(pos,97)-np.percentile(pos,3))/2,c=(np.percentile(pos,97)+np.percentile(pos,3))/2,g=g,ph=ph))
  dph=((res[1]['ph']-res[0]['ph'])/(2*np.pi))%1
  return res,dph
if __name__=="__main__":
  who,t,lo,hi=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
  for rd in sys.argv[5:]:
    r,d=map(int,rd.split(',')); res,dph=track(who,t,r,d,lo,hi)
    print(f"{who} t{t+1} r{r} d{d}: "+" | ".join(f"{'LR'[c]} {x['f']:.3f}Hz ±{x['sw']:.2f}ms c{x['c']:.2f} g{x['g']:+.2f}" for c,x in enumerate(res))+f" | R-L {dph:.2f}turn",flush=True)
