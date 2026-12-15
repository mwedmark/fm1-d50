# eqcurve.py JS out.npz: A's (and B's) absolute high-band responses at note 0 saw harmonics for a grid
import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]
  specs=[(h,q,g) for h in (0,3,5,8,12) for q in (0,4,8) for g in (6,18,24)]
  jobs=[(C('e','flat','bands',p1=SAW,common={},note=0,secs=1.5,hold=1.2),js)]+[(C('e',f'{s}','bands',p1=SAW,common={39:s[0],40:s[1],41:s[2]},note=0,secs=1.5,hold=1.2),js) for s in specs]
  with Pool(8) as P: R=list(P.imap(run_case,jobs))
  f0=fund(R[0][0]); K=int(12000/f0)
  H=lambda X: harm_db(X.mean(1),f0,.3,1.1,K)+rms_db(X.mean(1))
  a0=H(R[0][1]); b0=H(R[0][2])
  np.savez(sys.argv[2],f=f0*np.arange(1,K+1),specs=np.array(specs),A=np.array([H(r[1])-a0 for r in R[1:]]),B=np.array([H(r[2])-b0 for r in R[1:]]))
  print('ok',K)
