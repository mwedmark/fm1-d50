import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]
  EB={**SAW, 13: 40, 18: 60, 22: 30, 23: 40, 24: 40, 25: 40, 26: 40, 27: 100, 28: 50, 29: 70, 30: 30, 31: 0}
  vs={'L1=L2 T2=60':{27:100,28:100,23:60,29:0,24:30},'L2=L3 T3=60':{28:0,29:0,24:60,30:100,25:30},'L3=sus T4=60':{29:20,30:20,25:60}}
  jobs=[(C('t',k,'tvfenv',p1={**EB,**v},secs=4.0,hold=3.5),js) for k,v in vs.items()]
  with Pool(3) as P:
    for c,A,B in P.imap(run_case,jobs):
      f0=fund(c); a=bright_track(A.mean(1),f0,0.0,3.4,0.1); b=bright_track(B.mean(1),f0,0.0,3.4,0.1)
      print(c['name'],'A',' '.join(f"{v:.0f}" for v in a)); print(c['name'],'B',' '.join(f"{v:.0f}" for v in b))
