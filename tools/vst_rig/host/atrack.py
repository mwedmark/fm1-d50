import sys,os; sys.path.insert(0,'host'); from ir import *
# atrack.py who type rate lo hi depth...: anchored (bal 50 vs dry) frame IRs; the moving tap within [lo,hi] ms of the dry tap:
# swing (half p2p, 3..97 pct), centre, median |gain|/dry, rate, R-L phase
def frames(w,t,r,d,secs,note=36):
  R=(lambda p:render_a(p,note,secs,trim=False)) if w=='A' else (lambda p:render_b(p,note,secs,trim=False))
  X=R(stim(t,r,d,50)); D=R(stim(t,r,d,0))
  f0=f0_of(D,16.35); P=SRA/f0; L=int(round(P)); nh=int(8000/f0); ks=np.arange(1,nh+1); n=np.arange(L)
  E=np.exp(-2j*np.pi*np.outer(ks*f0/SRA,n)); taus=np.arange(0,1000/f0,0.05); B=np.exp(2j*np.pi*np.outer(taus/1000,ks*f0))
  hs=[]; ss=list(range(int(0.4*SRA),int((secs-1.1)*SRA)-L,L//4))
  for s in ss:
    Hd=E@D[s:s+L,0]; hs.append([np.real(B@((E@X[s:s+L,ch])/Hd))/nh for ch in (0,1)])
  return np.array(hs),taus,1000/f0,SRA/(L//4)
def track(w,t,r,d,lo,hi,secs):
  h,taus,per,fs=frames(w,t,r,d,secs); res=[]
  for ch in (0,1):
    m=np.abs(h[:,ch]).mean(0); from scipy.signal import find_peaks
    pk,_=find_peaks(np.r_[m,m],height=0.3*m.max()); pk=np.unique(pk%len(m)); ps=np.sort(pk)
    gaps=(np.r_[ps[1:],ps[0]+len(m)]-ps); i0=ps[(np.argmax(gaps)+1)%len(ps)]   # dry anchor: the strong tap after the longest silence
    rel=(taus-taus[i0])%per; idx=np.where((rel>=lo)&(rel<=hi))[0]; order=idx[np.argsort(rel[idx])]
    a=np.abs(h[:,ch][:,order]); pos=rel[order][np.argmax(a,1)]; g=np.median(a.max(1))/np.abs(h[:,ch,i0]).mean()
    p=pos-pos.mean(); N=1<<16; S=np.abs(np.fft.rfft(p*np.hanning(len(p)),N)); fq=np.fft.rfftfreq(N,1/fs); b=(fq>0.03)&(fq<15); f=fq[b][np.argmax(S[b])]
    ph=np.angle(np.sum(p*np.exp(-2j*np.pi*f*np.arange(len(p))/fs)))
    res.append((f,(np.percentile(pos,97)-np.percentile(pos,3))/2,(np.percentile(pos,97)+np.percentile(pos,3))/2,g,ph))
  return res,((res[1][4]-res[0][4])/(2*np.pi))%1
if __name__=="__main__":
  w,t,r,lo,hi=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5]); secs=float(os.environ.get('SECS',24))
  for d in map(int,sys.argv[6:]):
    res,dph=track(w,t,r,d,lo,hi,secs)
    print(f"{w} t{t+1} r{r} d{d}: "+" | ".join(f"{'LR'[c]} {f:.3f}Hz ±{sw:.2f}ms c{c_:.2f} g{g:.2f}" for c,(f,sw,c_,g,_) in enumerate(res))+f" | R-L {dph:.2f}",flush=True)
