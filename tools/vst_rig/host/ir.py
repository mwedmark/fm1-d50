import sys; sys.path.insert(0,'host'); from ab import *; from synth import *
# ir.py: time-varying impulse response of the chorus (wet-only vs dry) from a 16.35 Hz saw (PW 50), harmonics up to 8 kHz
SRA=44100
def f0_of(d, f_guess):
  m=d[int(0.3*SRA):int(1.9*SRA),0]; n=1<<22; S=np.abs(np.fft.rfft(m*np.hanning(len(m)),n)); fq=np.fft.rfftfreq(n,1/SRA)
  # use harmonic 20 for precision
  b=(fq>20*f_guess*0.98)&(fq<20*f_guess*1.02); return fq[b][np.argmax(S[b])]/20
def stim(t,rate,depth,bal, extra=None):
  c={42:t,43:rate,44:depth,45:bal}; 
  if extra: c.update(extra)
  return make(p1={6:1,8:50,0:12},common=c)
def irs(who,t,rate,depth,K=2,fmax=8000,note=36,hopper=0.5,extra=None,secs=3.0):
  R=(lambda p:render_a(p,note,secs,trim=False)) if who=='A' else (lambda p:render_b(p,note,secs,trim=False))
  W=R(stim(t,rate,depth,100,extra)); D=R(stim(t,rate,depth,0,extra))
  f0=f0_of(D,16.35); P=SRA/f0; L=int(round(K*P)); nh=int(fmax/f0)
  ks=np.arange(1,nh+1); n=np.arange(L)
  E=np.exp(-2j*np.pi*np.outer(ks*f0/SRA,n))
  taus=np.arange(0,1000/f0,0.05)  # ms grid
  B=np.exp(2j*np.pi*np.outer(taus/1000,ks*f0))   # inverse over harmonics
  out=[]; times=[]
  for s in range(int(0.35*SRA),int((secs-1.05)*SRA)-L,int(L*hopper)):
    Hd=E@D[s:s+L,0]
    row=[]
    for ch in (0,1):
      Hw=E@W[s:s+L,ch]; H=Hw/Hd
      h=np.real(B@H)/nh   # tap amplitude; 1.0 = unit tap
      row.append(h)
    out.append(row); times.append((s+L/2)/SRA)
  return np.array(times),taus,np.array(out),f0
def summary(who,t,rate,depth,**kw):
  tm,taus,h,f0=irs(who,t,rate,depth,**kw)
  lines=[f"{who} type{t+1} r{rate} d{depth} f0 {f0:.3f}"]
  for ch in (0,1):
    a=np.abs(h[:,ch,:]); mean=a.mean(0)
    # strongest taps of the mean IR
    from scipy.signal import find_peaks
    pk,_=find_peaks(mean,distance=10); pk=pk[np.argsort(mean[pk])[-4:]][::-1]
    desc=[]
    for p in pk:
      # track that tap: argmax within +-2.5ms per frame
      w=(taus>taus[p]-2.5)&(taus<taus[p]+2.5); idx=np.where(w)[0]
      pos=np.array([taus[idx][np.argmax(a[i,idx])] for i in range(len(tm))]); g=np.array([h[i,ch,idx][np.argmax(a[i,idx])] for i in range(len(tm))])
      desc.append(f"{taus[p]:.1f}ms g{np.median(g):+.2f} pos {pos.min():.2f}..{pos.max():.2f}")
    lines.append(f" {'LR'[ch]}: "+" ; ".join(desc))
  return "\n".join(lines), (tm,taus,h)
if __name__=="__main__":
  t,r,d=map(int,sys.argv[1:4])
  for w in (sys.argv[4] if len(sys.argv)>4 else 'AB'): print(summary(w,t,r,d)[0],flush=True)
