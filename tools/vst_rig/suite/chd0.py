import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; g=global_offset(js)
  jobs=[(C('c',f't{t} n{n}','static',p1=SAW,common={42:t-1,43:30,44:0,45:50},note=n,secs=2.0,hold=1.8),js) for t in range(1,9) for n in (48,55,60)]
  R={}
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      o=[]
      for X,gg in ((A,0),(B,g)):
        s=X[int(0.3*SR):int(1.7*SR)]; L,R_=s.T; o.append((rms_db((L+R_)/2)-gg, rms_db((L-R_)/2)-gg))
      R[c['name']]=(o[1][0]-o[0][0], o[1][1]-o[0][1])
  for t in range(1,9): print(f't{t}',' '.join(f"n{n}: mid {R[f't{t} n{n}'][0]:+.1f} side {R[f't{t} n{n}'][1]:+.1f}" for n in (48,55,60)))
