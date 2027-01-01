import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; g=global_offset(js)
  ch={42:1,43:31,44:100,45:69}
  V={'p1 s0':dict(p1={**SAW,13:50},common={**ch}),
     'p2 s0 m2':dict(p2={**SAW,13:50},common={**ch,10:0,46:2}),
     'p2 s2 m2':dict(p2={**SAW,13:50},common={**ch,10:2,46:2}),
     'p1 s0 c12':dict(p1={**SAW,13:50,0:12},common={**ch}),
     'p1 s0 c12 kf7':dict(p1={**SAW,13:50,0:12,15:7},common={**ch}),
     'p1 s0 c12 nochorus':dict(p1={**SAW,13:50,0:12},common={})}
  jobs=[(C('c',k,'static',note=60,secs=3.0,hold=2.8,**v),js) for k,v in V.items()]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      a=rms_db(A[int(0.3*SR):int(2.7*SR)]); b=rms_db(B[int(0.3*SR):int(2.7*SR)])-g
      print(c['name'],'A %.1f B-A %+.1f'%(a,b-a))
