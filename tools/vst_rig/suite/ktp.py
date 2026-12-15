import sys; sys.path.insert(0,'suite'); from suite import *
def att(e,hop):
  pk=e.max(); return np.argmax(e>=pk-20)*hop, np.argmax(e>=pk-1)*hop
if __name__=='__main__':
  js=sys.argv[1]; t1=int(sys.argv[2])
  AB = {**SAW, 39: t1, 40: 40, 41: 40, 42: 40, 43: 40, 44: 100, 45: 50, 46: 70, 47: 30, 48: 0}
  jobs=[(C('k',f'kt{kt} n{n}','env',p1={**AB,50:kt},note=n,secs=1.5,hold=1.2),js) for kt in (0,1,2,3,4) for n in (36,60,84)]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      eA=env_db(A.mean(1),0.001,0.002); eB=env_db(B.mean(1),0.001,0.002)
      a=att(eA,0.001); b=att(eB,0.001); print(c['name'],'A -20dB %.3f -1dB %.3f | B %.3f %.3f'%(a[0],a[1],b[0],b[1]))
