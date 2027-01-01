import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; kts=[int(x) for x in sys.argv[2].split(',')]; ns=[int(x) for x in sys.argv[3].split(',')]
  AB = {**SAW, 39: 30, 40: 40, 41: 40, 42: 40, 43: 40, 44: 100, 45: 50, 46: 70, 47: 30, 48: 0}
  jobs=[(C('k',f'kt{kt} n{n}','env',p1={**AB,50:kt},note=n,secs=1.5,hold=1.2),js) for kt in kts for n in ns]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      eA=env_db(A.mean(1),0.01,0.01); eB=env_db(B.mean(1),0.01,0.01); g=eA.max(); gb=eB.max()
      print(c['name'],'A',' '.join(f"{v-g:.0f}" for v in eA[:30])); print(c['name'],'B',' '.join(f"{v-gb:.0f}" for v in eB[:30]))
