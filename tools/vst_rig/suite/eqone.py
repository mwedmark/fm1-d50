# eqone.py JS h q g [note]: A and B high-band response (dB vs flat) at the harmonics of a saw
import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; h,q,g=map(int,sys.argv[2:5]); note=int(sys.argv[5]) if len(sys.argv)>5 else 24
  jobs=[(C('e','flat','bands',p1=SAW,common={},note=note,secs=1.5,hold=1.2),js),(C('e','x','bands',p1=SAW,common={39:h,40:q,41:g},note=note,secs=1.5,hold=1.2),js)]
  with Pool(2) as P: R=list(P.imap(run_case,jobs))
  f0=fund(R[0][0]); K=int(12000/f0)
  d=[]
  for X in (1,2):
    d.append(harm_db(R[1][X].mean(1),f0,.3,1.1,K)+rms_db(R[1][X].mean(1))-harm_db(R[0][X].mean(1),f0,.3,1.1,K)-rms_db(R[0][X].mean(1)))
  for k in [0,1,2,3,5,7,11,15,23,31,47,63,95,127,191,255]:
    if k<K: print(f'{f0*(k+1):7.0f} Hz A {d[0][k]:+6.2f} B {d[1][k]:+6.2f}')
  print('rms A %+.2f B %+.2f'%(rms_db(R[1][1].mean(1))-rms_db(R[0][1].mean(1)),rms_db(R[1][2].mean(1))-rms_db(R[0][2].mean(1))))
