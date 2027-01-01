# eqbq.py JS "hf,hq,gbyte;..." [note]: fit a general analog biquad (wz,Qz,wp,Qp)+offset to A's EQ response
import sys; sys.path.insert(0,'suite'); from suite import *
from scipy.optimize import minimize
def bq_db(f,fz,qz,fp,qp):
    s=1j*f
    return 20*np.log10(np.abs((s*s+s*fz/qz+fz*fz)/(s*s+s*fp/qp+fp*fp)))
def fit(f,d,off=None):
    best=None
    for fz in (100,300,1000,3000):
      for r in (0.5,1,2):
        x0=[np.log(fz),0,np.log(fz*r),0,0 if off is None else off]
        o=minimize(lambda x: np.mean((bq_db(f,np.exp(x[0]),np.exp(x[1]),np.exp(x[2]),np.exp(x[3]))+x[4]-d)**2),x0,method='L-BFGS-B',
                   bounds=[(np.log(10),np.log(20000)),(np.log(0.02),np.log(30)),(np.log(10),np.log(20000)),(np.log(0.02),np.log(30)),(-20,20) if off is None else (off,off)])
        if best is None or o.fun<best.fun: best=o
    x=best.x; return np.exp(x[0]),np.exp(x[1]),np.exp(x[2]),np.exp(x[3]),x[4],np.sqrt(best.fun)
if __name__=='__main__':
  js=sys.argv[1]; note=int(sys.argv[3]) if len(sys.argv)>3 else 12
  specs=[tuple(int(v) for v in s.split(',')) for s in sys.argv[2].split(';')]
  base=(C('e','flat','bands',p1=SAW,common={},note=note,secs=1.5,hold=1.2),js)
  jobs=[base]+[(C('e',f'{s}','bands',p1=SAW,common={39:s[0],40:s[1],41:s[2]},note=note,secs=1.5,hold=1.2),js) for s in specs]
  with Pool(8) as P: R=list(P.imap(run_case,jobs))
  _,A0,B0=R[0]; f0=fund(R[0][0]); K=int(12000/f0); fr=f0*np.arange(1,K+1)
  hA0=harm_db(A0.mean(1),f0,.3,1.1,K)+rms_db(A0.mean(1))
  for (c,A,B),s in zip(R[1:],specs):
    dA=harm_db(A.mean(1),f0,.3,1.1,K)+rms_db(A.mean(1))-hA0; ok=np.isfinite(dA)
    a=fit(fr[ok],dA[ok],-(s[2]-12)/2 if s[2]>12 else 0.0)
    print(f"hf{s[0]} q{s[1]} g{s[2]-12}: fz {a[0]:.0f} Qz {a[1]:.2f} fp {a[2]:.0f} Qp {a[3]:.2f} off {a[4]:+.1f} rms {a[5]:.2f}",flush=True)
