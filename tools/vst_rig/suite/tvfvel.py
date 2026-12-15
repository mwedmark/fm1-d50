import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; g=global_offset(js)
  S=[25,50,75]; V=[1,10,20,30,40,50,64]
  base={**SAW,13:40,18:40,23:0,24:0,25:0,26:0,27:100,28:100,29:100,30:100}
  jobs=[(C('t',f's{s} v{v}','static',p1={**base,19:s},vel=v,secs=1.0,hold=0.9),js) for s in S for v in V]
  R={}
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      f0=fund(c); a=harm_db(A.mean(1),f0,0.3,0.85,12); b=harm_db(B.mean(1),f0,0.3,0.85,12)
      R[c['name']]=(a[3]-a[0], (b[3]-b[0])-(a[3]-a[0]))
  for s in S: print(f's{s}',' '.join(f"v{v}:{R[f's{s} v{v}'][0]:.1f}/{R[f's{s} v{v}'][1]:+.1f}" for v in V))
