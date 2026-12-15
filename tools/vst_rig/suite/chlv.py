import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; ct=int(sys.argv[2]); g=global_offset(js)
  jobs=[(C('c',f'n{n} r{r} d{d}','static',p1={**SAW,13:50},common={42:ct-1,43:r,44:d,45:69},note=n,secs=3.0,hold=2.8),js) for n in (36,48,60) for r,d in ((31,100),(31,50),(70,100))]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      a=rms_db(A.mean(1)[int(0.3*SR):int(2.7*SR)]); b=rms_db(B.mean(1)[int(0.3*SR):int(2.7*SR)])-g
      print(c['name'],'A %.1f B-A %+.1f'%(a,b-a))
