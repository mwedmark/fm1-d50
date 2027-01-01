import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; ct=int(sys.argv[2]); g=global_offset(js); d=int(sys.argv[3])
  rates=[0,10,20,30,40,46,50,60]
  jobs=[(C('c',f'r{r}','static',p1=SAW,common={42:ct-1,43:r,44:d,45:50},note=48,secs=8.0,hold=7.8),js) for r in rates]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      res=[]
      for X,gg in ((A,0),(B,g)):
        sides=[]
        for W0 in np.arange(0.3,7.3,0.5):
          s=X[int(W0*SR):int((W0+0.5)*SR)]; L,R=s.T; sides.append(rms_db((L-R)/2)-gg)
        res.append(np.array(sides))
      a,b=res
      print(c['name'],'side A mean %.1f sd %.1f | B mean %.1f sd %.1f'%(a.mean(),a.std(),b.mean(),b.std()))
