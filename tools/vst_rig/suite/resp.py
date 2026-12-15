import sys,os; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; spec=[tuple(map(int,a.split(','))) for a in sys.argv[2:]]   # cut,res,note
  jobs=[(C('rp',f'{c},{r},{n}','static',p1={**SAW,13:c,14:r},note=n,secs=1.2,hold=0.9),js) for c,r,n in spec]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      f0=fund(c); N=min(24,int(15000/f0))
      hA=harm_db(A.mean(1),f0,.25,.85,N); hB=harm_db(B.mean(1),f0,.25,.85,N)
      print(c['name'],f"f0 {f0:.0f}"); print(' A',' '.join(f"{v:4.0f}" for v in hA)); print(' B',' '.join(f"{v:4.0f}" for v in hB),flush=True)
