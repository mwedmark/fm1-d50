import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; note=int(sys.argv[3]) if len(sys.argv)>3 else 36
  jobs=[]
  for spec in sys.argv[2].split(';'):
    cm=dict((int(a),int(b)) for a,b in (x.split(':') for x in spec.split(',')))
    jobs.append((C('e',spec,'bands',p1=SAW,common=cm,note=note,secs=1.5,hold=1.2),js))
  base=(C('e','flat','bands',p1=SAW,common={},note=note,secs=1.5,hold=1.2),js)
  with Pool(8) as P: R=list(P.imap(run_case,[base]+jobs))
  _,A0,B0=R[0]; f0=fund(R[0][0])
  K=int(12000/f0); hA0=harm_db(A0.mean(1),f0,.3,1.1,K); hB0=harm_db(B0.mean(1),f0,.3,1.1,K); la0=rms_db(A0.mean(1)); lb0=rms_db(B0.mean(1))
  for c,A,B in R[1:]:
    hA=harm_db(A.mean(1),f0,.3,1.1,K)+rms_db(A.mean(1))-la0-hA0; hB=harm_db(B.mean(1),f0,.3,1.1,K)+rms_db(B.mean(1))-lb0-hB0
    print(c['name']); print(' A',' '.join(f"{int((k+1)*f0)}:{a:+.1f}" for k,a in enumerate(hA) if k<12 or k%4==3)); print(' B',' '.join(f"{int((k+1)*f0)}:{b:+.1f}" for k,b in enumerate(hB) if k<12 or k%4==3))
