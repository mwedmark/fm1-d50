import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  jobs=[(C('b',f'L{lv} b{bl} d{d}','static',p1={**SAW,13:50,35:lv,37:91,38:bl},note=60+d,secs=1.2,hold=0.9),'render.js') for lv in (100,60,30) for bl in (0,12) for d in (12,18,24)]
  R={}
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs): R[c['name']]=(rms_db(A.mean(1)[int(.2*SR):int(.8*SR)]),rms_db(B.mean(1)[int(.2*SR):int(.8*SR)]))
  for lv in (100,60,30):
    print(lv,' '.join(f"d{d} A {R[f'L{lv} b0 d{d}'][0]-R[f'L100 b12 d{d}'][0]:.1f} B {R[f'L{lv} b0 d{d}'][1]-R[f'L100 b12 d{d}'][1]:.1f} |" for d in (12,18,24)))
