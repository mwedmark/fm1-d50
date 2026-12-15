# eqerr.py JS [note]: rms / max dB error of B's high-band response vs A's over a grid (each vs its own flat patch)
import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; note=int(sys.argv[2]) if len(sys.argv)>2 else 12
  specs=[(h,q,g) for h in (0,3,5,8,12,15,18) for q in (0,4,8) for g in (0,6,18,24)]
  base=(C('e','flat','bands',p1=SAW,common={},note=note,secs=1.5,hold=1.2),js)
  jobs=[base]+[(C('e',f'{s}','bands',p1=SAW,common={39:s[0],40:s[1],41:s[2]},note=note,secs=1.5,hold=1.2),js) for s in specs]
  with Pool(8) as P: R=list(P.imap(run_case,jobs))
  _,A0,B0=R[0]; f0=fund(R[0][0]); K=int(12000/f0)
  hA0=harm_db(A0.mean(1),f0,.3,1.1,K)+rms_db(A0.mean(1)); hB0=harm_db(B0.mean(1),f0,.3,1.1,K)+rms_db(B0.mean(1))
  E=[]; byh={}
  for (c,A,B),s in zip(R[1:],specs):
    dA=harm_db(A.mean(1),f0,.3,1.1,K)+rms_db(A.mean(1))-hA0; dB=harm_db(B.mean(1),f0,.3,1.1,K)+rms_db(B.mean(1))-hB0
    e=np.nan_to_num(dB-dA); E.append(np.sqrt(np.mean(e**2))); byh.setdefault(s[0],[]).append(E[-1])
  print('rms mean %.3f max %.2f |'%(np.mean(E),np.max(E)),' '.join(f'h{h}:{np.mean(v):.2f}' for h,v in byh.items()))
