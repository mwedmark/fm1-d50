import sys; sys.path.insert(0,'suite'); from suite import *
from ktp import att
if __name__=='__main__':
  js=sys.argv[1]
  AB = {**SAW, 39: 50, 40: 40, 41: 40, 42: 40, 43: 40, 44: 100, 45: 50, 46: 70, 47: 30, 48: 0}
  jobs=[(C('k',f'kt{kt} vk{vk} v{v} n{n}','env',p1={**AB,50:kt,49:vk},note=n,vel=v,secs=1.5,hold=1.2),js) for kt,vk,v,n in
        ((4,0,40,60),(4,0,127,60),(4,0,100,48),(4,0,100,72),(4,2,40,60),(4,2,127,60),(0,4,127,60),(0,4,40,60),(4,4,127,60),(4,4,40,60))]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      eA=env_db(A.mean(1),0.001,0.002); eB=env_db(B.mean(1),0.001,0.002)
      a=att(eA,0.001); b=att(eB,0.001); print(c['name'],'A -20dB %.3f -1dB %.3f | B %.3f %.3f'%(a[0],a[1],b[0],b[1]))
