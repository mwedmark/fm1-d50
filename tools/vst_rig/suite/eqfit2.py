# eqfit.py JS "hf,hq,g;..." [note]: fit an RBJ peak (f, Q, gain dB, offset) to A's and B's EQ response vs flat (saw harmonics)
import sys; sys.path.insert(0,'suite'); from suite import *
from scipy.optimize import minimize
def peak_db(f,f0,q,g,sr=SR):
    A=10**(g/40); w=2*np.pi*f0/sr; cs,sn=np.cos(w),np.sin(w); al=sn/(2*q)
    b=np.array([1+al*A,-2*cs,1-al*A]); a=np.array([1+al/A,-2*cs,1-al/A]); z=np.exp(-1j*2*np.pi*f/sr)
    return 20*np.log10(np.abs((b[0]+b[1]*z+b[2]*z*z)/(a[0]+a[1]*z+a[2]*z*z)))
def fit(f,d,gfix):
    ok=np.isfinite(d); f=f[ok]; d=d[ok]
    best=None
    for f0 in (100,200,400,800,1600,3200,6400):
        for g in (gfix,):
            r=minimize(lambda x: np.mean((peak_db(f,np.exp(x[0]),np.exp(x[1]),x[2])+x[3]-d)**2),[np.log(f0),0,g,0],method='L-BFGS-B',bounds=[(np.log(30),np.log(15000)),(np.log(0.05),np.log(20)),(-30,30),(-20,20)])
            if best is None or r.fun<best.fun: best=r
    x=best.x; return np.exp(x[0]),np.exp(x[1]),x[2],x[3],np.sqrt(best.fun)
if __name__=='__main__':
  js=sys.argv[1]; note=int(sys.argv[3]) if len(sys.argv)>3 else 24
  specs=[tuple(int(v) for v in s.split(',')) for s in sys.argv[2].split(';')]
  base=(C('e','flat','bands',p1=SAW,common={},note=note,secs=1.5,hold=1.2),js)
  jobs=[base]+[(C('e',f'{s}','bands',p1=SAW,common={39:s[0],40:s[1],41:s[2]},note=note,secs=1.5,hold=1.2),js) for s in specs]
  with Pool(8) as P: R=list(P.imap(run_case,jobs))
  _,A0,B0=R[0]; f0=fund(R[0][0]); K=int(14000/f0); fr=f0*np.arange(1,K+1)
  hA0=harm_db(A0.mean(1),f0,.3,1.1,K)+rms_db(A0.mean(1)); hB0=harm_db(B0.mean(1),f0,.3,1.1,K)+rms_db(B0.mean(1))
  for (c,A,B),s in zip(R[1:],specs):
    dA=harm_db(A.mean(1),f0,.3,1.1,K)+rms_db(A.mean(1))-hA0; dB=harm_db(B.mean(1),f0,.3,1.1,K)+rms_db(B.mean(1))-hB0
    a=fit(fr,dA,s[2]-12); b=fit(fr,dB,s[2]-12)
    print(f"hf{s[0]} q{s[1]} g{s[2]-12}: A f {a[0]:.0f} Q {a[1]:.2f} g {a[2]:+.1f} off {a[3]:+.1f} rms {a[4]:.2f} | B f {b[0]:.0f} Q {b[1]:.2f} g {b[2]:+.1f} off {b[3]:+.1f} rms {b[4]:.2f}",flush=True)
