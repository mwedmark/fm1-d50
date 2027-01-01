import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; n=int(sys.argv[2]); res=int(sys.argv[3]); cuts=[int(x) for x in sys.argv[4].split(',')]; K=int(sys.argv[5]) if len(sys.argv)>5 else 24
  jobs=[(C('m',f'c{c}','static',p1={**SAW,13:c,14:res},note=n,secs=1.0,hold=0.8),js) for c in cuts]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      f0=fund(c); hA=harm_db(A.mean(1),f0,.2,.75,K); hB=harm_db(B.mean(1),f0,.2,.75,K)
      print(c['name'],'A',' '.join(f"{v:3.0f}" for v in hA)); print(c['name'],'B',' '.join(f"{v:3.0f}" for v in hB))
