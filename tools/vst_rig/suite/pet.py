import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; names=sys.argv[2].split(',')
  cs=[c for c in cases() if c['area']=='penv' and c['name'] in names]
  with Pool(4) as P:
    for c,A,B in P.imap(run_case,[(c,js) for c in cs]):
      mA,mB=A.mean(1),B.mean(1)
      tA=pitch_track(mA,fund(c),0.02,c['hold'],lo=0.3,hi=3.5); tB=pitch_track(mB,fund(c),0.02,c['hold'],lo=0.3,hi=3.5)
      print(c['name'],'A',' '.join(f"{v:.0f}" for v in tA[::5])); print(c['name'],'B',' '.join(f"{v:.0f}" for v in tB[::5]))
