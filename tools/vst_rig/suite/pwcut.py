import sys,os; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; PW=(0,20,35,50,80); CU=(30,35,40,50,60,80,100)
  jobs=[(C('pc',f'{pw} {cu}','static',p1={**SQR,8:pw,13:cu},note=60,secs=1.2,hold=0.9),js) for pw in PW for cu in CU]
  g=global_offset(js); R={}
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs): R[c['name']]=rms_db(B.mean(1)[int(.2*SR):int(.85*SR)])-rms_db(A.mean(1)[int(.2*SR):int(.85*SR)])-g
  print('pw\\cut '+' '.join(f"{c:6d}" for c in CU))
  for pw in PW: print(f"{pw:6d} "+' '.join(f"{R[f'{pw} {cu}']:+6.2f}" for cu in CU))
