# ripfit.py TYPE sizes: per-note tail (2.1-2.6 s re sustain) A vs B for geometry sizes (RVT), rms and corr over notes
import sys; sys.path.insert(0,'suite'); sys.path.insert(0,'suite'); from suite import *; from rvfit import table
def job(a):
  c,env=a
  if env: os.environ['RVT']=env
  else: os.environ.pop('RVT',None)
  _,A,B=run_case((c,'rvt.js'))
  def r(X,t0,t1): return rms_db(X[int(t0*SR):int(t1*SR)].mean(1))
  return c['note'], r(A,2.1,2.6)-r(A,1.0,1.9), r(B,2.1,2.6)-r(B,1.0,1.9)
if __name__=='__main__':
  t=int(sys.argv[1]); sizes=[float(x) for x in sys.argv[2].split(',')]; row=table()[t-1]
  notes=list(range(48,73))
  for s in sizes:
    env=f"{t}:{row['wet']:.4f},{row['fb_ov']:.4f},{row['early']:.3f},{row['damp']:.3f},{row['onset']:.2f},{s:.4f}"
    jobs=[(C('r',f'n{n}','reverb',p1={**SAW,13:70,43:10},patch={30:t-1,31:50},note=n,secs=4.0,hold=2.0),env) for n in notes]
    with Pool(8) as P: R=sorted(P.imap(job,jobs))
    a=np.array([x[1] for x in R]); b=np.array([x[2] for x in R])
    print(f'size {s}: corr {np.corrcoef(a,b)[0,1]:+.2f} rms {np.sqrt(np.mean((b-a-np.mean(b-a))**2)):.2f} mean {np.mean(b-a):+.1f}',flush=True)
