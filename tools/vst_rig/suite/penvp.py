# penvp.py: pitch env segment-1 duration vs T1 and level distance, A vs B
import sys; sys.path.insert(0,'suite'); from suite import *
if __name__ == '__main__':
  jobs=[]
  for t1 in (10,20,30,40,50,60,70,80):
    for l0,l1 in ((0,100),(50,100),(50,60),(40,50)):
      c=C('penvp',f't{t1} {l0}->{l1}','pitchenv',p1={**SAW,4:1},common={13:t1,14:0,15:0,16:0,17:l0,18:l1,19:l1,20:l1,21:l1},secs=6.0,hold=5.5)
      jobs.append((c,'render.js'))
  def seg(tr,hop=0.02):
    a=tr[0]; b=np.median(tr[-20:]); d=b-a
    if abs(d)<1: return np.nan,a,b
    i=np.argmax(np.abs(tr-a)>=0.9*abs(d)); j=np.argmax(np.abs(tr-a)>=0.1*abs(d)); return (i-j)*hop/0.8,a,b
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      o=[]
      for X in (A,B):
        tr=pitch_track(X.mean(1),fund(c),0.02,c['hold'],lo=0.3,hi=3.5); o.append(seg(tr))
      print(f"{c['name']:14s} A {o[0][0]:6.2f}s ({o[0][1]:.0f}->{o[0][2]:.0f})  B {o[1][0]:6.2f}s ({o[1][1]:.0f}->{o[1][2]:.0f})",flush=True)
  
