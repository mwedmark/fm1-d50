# tailstat.py JS types [env-per-type via RVT? no]: mean over notes of tail level re sustain, early (2.05-2.45) and late (2.6-3.4), B-A
import sys; sys.path.insert(0,'suite'); from suite import *
def job(a):
  c,js,env=a
  if env: os.environ['RVT']=env
  else: os.environ.pop('RVT',None)
  _,A,B=run_case((c,js))
  def r(X,t0,t1): return rms_db(X[int(t0*SR):int(t1*SR)].mean(1))
  s=lambda X:(r(X,2.05,2.45)-r(X,1.0,1.9), r(X,2.6,3.4)-r(X,1.0,1.9))
  return c['patch'][30]+1, c['note'], s(A), s(B)
if __name__=='__main__':
  js=sys.argv[1]; types=[int(x) for x in sys.argv[2].split(',')]; env=os.environ.get('RVTX','')
  notes=list(range(48,73,3))
  jobs=[(C('r',f't{t} n{n}','reverb',p1={**SAW,13:70,43:10},patch={30:t-1,31:50},note=n,secs=4.0,hold=2.0),js,env) for t in types for n in notes]
  with Pool(8) as P: R=list(P.imap(job,jobs))
  for t in types:
    X=[x for x in R if x[0]==t]
    eA=np.array([x[2][0] for x in X]); eB=np.array([x[3][0] for x in X]); lA=np.array([x[2][1] for x in X]); lB=np.array([x[3][1] for x in X])
    print(f't{t}: A early {np.mean(eA):.1f} late {np.mean(lA):.1f} | B-A early {np.mean(eB-eA):+.1f} late {np.mean(lB-lA):+.1f} (sd {np.std(eB-eA):.1f}/{np.std(lB-lA):.1f})',flush=True)
