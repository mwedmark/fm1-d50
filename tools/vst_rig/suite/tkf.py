import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; t1=int(sys.argv[2])
  from suite import cases
  EB={**SAW, 13: 40, 18: 60, 22: 30, 23: 40, 24: 40, 25: 40, 26: 40, 27: 100, 28: 50, 29: 70, 30: 30, 31: 0}
  jobs=[(C('k',f'tkf{kt} n{n}','tvfenv',p1={**EB,21:kt,22:t1},note=n,secs=1.5,hold=1.2),js) for kt in (0,4) for n in (36,60,84)]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      f0=fund(c); a=bright_track(A.mean(1),f0,0.0,0.8,0.02); b=bright_track(B.mean(1),f0,0.0,0.8,0.02)
      print(c['name'],'A',' '.join(f"{v:.0f}" for v in a[:20])); print(c['name'],'B',' '.join(f"{v:.0f}" for v in b[:20]))
