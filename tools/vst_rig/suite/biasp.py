# biasp.py: TVA bias (point C4 '>' , byte 91) level drop vs key distance, A vs B (dB rel. to bias level 12 at same key)
import sys; sys.path.insert(0,'suite'); from suite import *
if __name__ == '__main__':
  lvls=[int(x) for x in sys.argv[1].split(',')]; dists=[0,3,6,12,18,24,30,36]
  jobs=[(C('b',f'{bl} {d}','static',p1={**SAW,13:50,37:91,38:bl},note=60+d,secs=1.2,hold=0.9),'render.js') for bl in lvls+[12] for d in dists]
  R={}
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      R[c['name']]=(rms_db(A.mean(1)[int(.2*SR):int(.8*SR)]),rms_db(B.mean(1)[int(.2*SR):int(.8*SR)]))
  for bl in lvls:
    print(f"lvl{bl:2d} " + ' '.join(f"d{d}: A {R[f'{bl} {d}'][0]-R[f'12 {d}'][0]:6.1f} B {R[f'{bl} {d}'][1]-R[f'12 {d}'][1]:6.1f} |" for d in dists))
  
