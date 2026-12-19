import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; g=global_offset(js); OMS=[int(x) for x in sys.argv[2].split(",")]; TBS=[int(x) for x in sys.argv[3].split(",")]; RBS=[int(x) for x in sys.argv[4].split(",")]
  jobs=[(C('p',f'om{om} tb{tb} rb{rb}','static',p1=SAW,patch={18:1,29:om,33:tb,25:58,31:rb},secs=2.0,hold=1.8),js) for om in OMS for tb in TBS for rb in RBS]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      s=slice(int(0.3*SR),int(1.7*SR))
      a=[rms_db(A[s,k]) for k in (0,1)]; b=[rms_db(B[s,k])-g for k in (0,1)]
      print(c['name'],'A L %.1f R %.1f | B-A L %+.1f R %+.1f'%(a[0],a[1],b[0]-a[0],b[1]-a[1]))
