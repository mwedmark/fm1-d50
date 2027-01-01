# tvfmapl.py JS: TVF LFO swing in cutoff units, each side through its own static map (saw n60 r0)
import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; cuts=list(range(20,92,3))
  jobs=[(C('m',f'c{c}','static',p1={**SAW,13:c},note=60,secs=1.0,hold=0.8),js) for c in cuts]
  jobs+=[(C('l',f'd{d}','mod',p1={**SAW,13:50,33:d},common={26:50,28:1},secs=4.0,hold=3.6),js) for d in (25,50,75,100)]
  MA={};MB={};T={}
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      f0=fund(c)
      if c['area']=='m': MA[c['p1'][13]]=np.median(bright_track(A.mean(1),f0,.2,.75)); MB[c['p1'][13]]=np.median(bright_track(B.mean(1),f0,.2,.75))
      else: T[c['name']]=(bright_track(A.mean(1),f0,.3,3.5,0.02),bright_track(B.mean(1),f0,.3,3.5,0.02))
  ca=np.array(cuts); ba=np.array([MA[c] for c in cuts]); bb=np.array([MB[c] for c in cuts])
  print('static map A',' '.join(f"{c}:{v:.1f}" for c,v in zip(cuts[::3],ba[::3]))); print('static map B',' '.join(f"{c}:{v:.1f}" for c,v in zip(cuts[::3],bb[::3])))
  for k,(ta,tb) in sorted(T.items()):
    ua=np.interp(ta,ba,ca); ub=np.interp(tb,bb,ca)
    print(k,'A cut',f"{np.percentile(ua,5):.1f}..{np.percentile(ua,95):.1f}",'B cut',f"{np.percentile(ub,5):.1f}..{np.percentile(ub,95):.1f}")
