import sys; sys.path.insert(0,'host'); from ab import *; from synth import *
from scipy.signal import find_peaks
# revir.py who,type[,bal] ...: reverb impulse response from a short saw burst (dry vs wet), top taps per side
BURST={6:1,8:50,39:0,40:3,44:100,45:0,46:0,47:0}
def rev_ir(w,typ,bal=100,common=None,secs=3.0):
  R=(lambda p:render_a(p,60,secs,hold=0.3,trim=False)) if w=='A' else (lambda p:render_b(p,60,secs,hold=0.3,trim=False))
  W=R(make(p1=BURST,common=common,patch={30:typ,31:bal})); D=R(make(p1=BURST,common=common,patch={30:typ,31:0}))
  n=len(D); N=1<<int(np.ceil(np.log2(2*n)))
  Df=np.fft.rfft(D[:,0],N); out=[]
  for ch in (0,1):
    Wf=np.fft.rfft(W[:,ch],N); H=Wf*np.conj(Df)/(np.abs(Df)**2+1e-3*np.abs(Df).max()**2)
    out.append(np.fft.irfft(H,N)[:int(2.0*SRA)])
  return np.array(out),D,W
SRA=44100
if __name__=="__main__":
  for sp in sys.argv[1:]:
    a=sp.split(','); w=a[0]; t=int(a[1]); bal=int(a[2]) if len(a)>2 else 100
    h,D,W=rev_ir(w,t,bal); print(sp, 'energy dB L %.1f R %.1f'%tuple(10*np.log10((h**2).sum(1))))
    for ch in (0,1):
      x=np.abs(h[ch]); pk,_=find_peaks(x,distance=int(0.003*SRA),height=x.max()*0.12); pk=pk[np.argsort(x[pk])[-8:]]; pk=np.sort(pk)
      print("  "+'LR'[ch]+": "+" ".join(f"{p/44.1:.1f}:{h[ch,p]:+.2f}" for p in pk))
