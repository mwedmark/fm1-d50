import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; ct=int(sys.argv[2]); g=global_offset(js); n=int(sys.argv[3]) if len(sys.argv)>3 else 48
  jobs=[(C('c',f'b{b} d{d}','static',p1=SAW,common={42:ct-1,43:30,44:d,45:b},note=n,secs=2.0,hold=1.8),js) for b in (25,50,75,100) for d in (0,50)]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      out=[]
      for X,gg in ((A,0),(B,g)):
        s=X[int(0.3*SR):int(1.7*SR)]; L,R=s.T; m=(L+R)/2; sd=(L-R)/2
        out.append((rms_db(m)-gg, rms_db(sd)-gg, np.corrcoef(L,R)[0,1]))
      (ma,sa,ca),(mb,sb,cb)=out
      print(c['name'],'mid A %.1f B-A %+.1f | side A %.1f B-A %+.1f | corr %.2f %.2f'%(ma,mb-ma,sa,sb-sa,ca,cb))
