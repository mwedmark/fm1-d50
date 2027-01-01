import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; cut=int(sys.argv[2]); ns=[int(x) for x in sys.argv[3].split(',')]; kfs=[int(x) for x in sys.argv[4].split(',')]
  jobs=[(C('tvf',f'n{n} kf{kf}','static',p1={**SAW,13:cut,14:0,15:kf},note=n),js) for n in ns for kf in kfs]
  R={}
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      f0=fund(c); a=harm_db(A.mean(1),f0,.3,1.1,8)+rms_db(A.mean(1)); b=harm_db(B.mean(1),f0,.3,1.1,8)+rms_db(B.mean(1))
      R[c['name']]=b-a
  for n in ns: print(f'n{n}',' | '.join(f"kf{kf} "+' '.join(f'{x:+.0f}' for x in R[f'n{n} kf{kf}'][:6]) for kf in kfs))
