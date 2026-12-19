import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; n=int(sys.argv[2]); w=sys.argv[3]
  base=SAW if w=='saw' else SQR
  cuts=[int(x) for x in sys.argv[4].split(',')]; res=int(sys.argv[5]) if len(sys.argv)>5 else 0
  jobs=[(C('m',f'c{c}','static',p1={**base,13:c,14:res},note=n,secs=1.0,hold=0.8),js) for c in cuts]
  g=global_offset(js)
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      f0=F(n); hA=harm_db(A.mean(1),f0,.2,.75,10); hB=harm_db(B.mean(1),f0,.2,.75,10)
      la=rms_db(A.mean(1)[6400:24000]); lb=rms_db(B.mean(1)[6400:24000])-g
      print(c['name'],f"lvl A {la:.1f} B {lb:.1f}",'| A',' '.join(f"{v+la:.0f}" for v in hA),'| B',' '.join(f"{v+lb:.0f}" for v in hB))
