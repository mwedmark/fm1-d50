import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]
  AB = {**SAW, 39: 30, 40: 40, 41: 40, 42: 40, 43: 40, 44: 100, 45: 50, 46: 70, 47: 30, 48: 0}
  jobs=[]
  for t5 in (30,45,60):
    jobs.append((C('r',f'zero T5={t5}','env',p1={**AB,40:50,44:40,45:0,46:0,47:0,42:100,43:t5},secs=3.0,hold=2.0),js))
    jobs.append((C('r',f'sus20 T5={t5}','env',p1={**AB,47:20,43:t5},secs=3.0,hold=2.0),js))
  with Pool(6) as P:
    for c,A,B in P.imap(run_case,jobs):
      eA=env_db(A.mean(1),0.02,0.02); eB=env_db(B.mean(1),0.02,0.02); i=int(2.0/0.02); g=eA[i-5]; gb=eB[i-5]
      print(c['name'],'A',' '.join(f"{v-g:.0f}" for v in eA[i-2:i+14])); print(c['name'],'B',' '.join(f"{v-gb:.0f}" for v in eB[i-2:i+14]))
