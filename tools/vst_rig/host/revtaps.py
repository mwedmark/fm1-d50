import sys; sys.path.insert(0,'host'); from revir import *
from scipy.signal import correlate, find_peaks, hilbert
def rtaps(w,t,bal=100,secs=3.0):
  R=(lambda p:render_a(p,60,secs,hold=0.3,trim=False)) if w=='A' else (lambda p:render_b(p,60,secs,hold=0.3,trim=False))
  W=R(make(p1=BURST,patch={30:t,31:bal})); D=R(make(p1=BURST,patch={30:t,31:0}))
  d=D[:,0]; on=np.argmax(np.abs(d)>np.abs(d).max()*0.01); seg=d[on:on+int(0.05*SRA)]; E=(seg**2).sum()
  out=[]
  for ch in (0,1):
    c=correlate(W[on:,ch],seg,mode='valid')/E; env=np.abs(hilbert(c))
    pk,_=find_peaks(env,distance=int(0.01*SRA),height=0.05); 
    out.append([(0.0, c[0], 1.0)]+[(p/SRA*1000, env[p], c[p]/env[p]) for p in pk[:8]])
  return out
if __name__=="__main__":
  for sp in sys.argv[1:]:
    a=sp.split(','); w=a[0]; t=int(a[1]); bal=int(a[2]) if len(a)>2 else 100
    o=rtaps(w,t,bal); print(sp)
    for ch in (0,1): print("  "+'LR'[ch]+": "+" ".join(f"{ms:.1f}ms:{g:.2f}({ph:+.1f})" for ms,g,ph in o[ch]))
