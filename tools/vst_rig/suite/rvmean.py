# rvmean.py TYPE [maxev]: fit wet and fb_ov of a hall/room type so the tail of a held saw, averaged over notes 48..72, meets the VST's
import sys, json; sys.path.insert(0,'suite'); from suite import *; from rvfit import table
from scipy.optimize import minimize
from tailstat import job
if __name__=='__main__':
  t=int(sys.argv[1]); maxev=int(sys.argv[2]) if len(sys.argv)>2 else 30; row=table()[t-1]
  notes=list(range(48,73,3))
  def ev(wet,fb):
    env=f"{t}:{wet:.4f},{fb:.4f},{row['early']:.3f},{row['damp']:.3f},{row['onset']:.2f},{row['size']:.4f}"
    jobs=[(C('r',f't{t} n{n}','reverb',p1={**SAW,13:70,43:10},patch={30:t-1,31:50},note=n,secs=4.0,hold=2.0),'rvt.js',env) for n in notes]
    with Pool(8) as P: R=list(P.imap(job,jobs))
    e=np.mean([x[3][0]-x[2][0] for x in R]); l=np.mean([x[3][1]-x[2][1] for x in R]); return e,l
  fb0=row['fb_ov'] if row['fb_ov']>0 else 0.6
  hist=[]
  def obj(x):
    wet=np.exp(x[0]); fb=x[1]
    if not (0.05<fb<0.97): return 99
    e,l=ev(wet,fb); hist.append((wet,fb,e,l)); print(f'  wet {wet:.3f} fb {fb:.4f}: early {e:+.2f} late {l:+.2f}',flush=True); return abs(e)+abs(l)
  x0=np.array([np.log(row['wet']),fb0])
  r=minimize(obj,x0,method='Nelder-Mead',options=dict(maxfev=maxev,initial_simplex=np.array([x0,x0+[0.25,0],x0+[0,0.03]]),xatol=1e-3,fatol=0.1))
  b=min(hist,key=lambda h:abs(h[2])+abs(h[3])); print(json.dumps(dict(t=t,wet=b[0],fb_ov=b[1],early=b[2],late=b[3],wet0=row['wet'],fb0=fb0)))
