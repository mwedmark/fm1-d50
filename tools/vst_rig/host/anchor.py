import sys,os; sys.path.insert(0,'host'); from ir import *
from scipy.signal import find_peaks
# anchor.py who,type,rate,depth ...: IR of the balance-50 render against the balance-0 dry; the dry's own tap is the anchor:
# wet taps relative to it (ms, gain / dry gain)
def anchored(w,t,r,d,secs=4.0,note=36,bal=50):
  R=(lambda p:render_a(p,note,secs,trim=False)) if w=='A' else (lambda p:render_b(p,note,secs,trim=False))
  X=R(stim(t,r,d,bal)); D=R(stim(t,r,d,0))
  f0=f0_of(D,16.35); P=SRA/f0; L=int(round(P)); nh=int(8000/f0); ks=np.arange(1,nh+1); n=np.arange(L)
  E=np.exp(-2j*np.pi*np.outer(ks*f0/SRA,n)); taus=np.arange(0,1000/f0,0.05); B=np.exp(2j*np.pi*np.outer(taus/1000,ks*f0))
  hs=[]
  for s in range(int(0.4*SRA),int((secs-1.1)*SRA)-L,L):
    Hd=E@D[s:s+L,0]; hs.append([np.real(B@((E@X[s:s+L,ch])/Hd))/nh for ch in (0,1)])
  h=np.array(hs).mean(0); per=1000/f0; out=[]
  for ch in (0,1):
    a=np.abs(h[ch]); i0=np.argmax(a); g0=h[ch][i0]; pk,_=find_peaks(np.r_[a,a],distance=6,height=0.05*a[i0]); pk=pk[pk<len(a)]
    pk=pk[np.argsort(a[pk])[-7:]]; rel=sorted(((taus[p]-taus[i0])%per,h[ch][p]/g0) for p in pk)
    out.append((g0,rel))
  return out
if __name__=="__main__":
  for sp in sys.argv[1:]:
    w,t,r,d=sp.split(','); o=anchored(w,int(t),int(r),int(d)); print(sp)
    for ch in (0,1): print(f"  {'LR'[ch]} dry {o[ch][0]:+.2f}: "+" ".join(f"{ms:.2f}:{g:+.2f}" for ms,g in o[ch][1]))
