import sys,os; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]
  jobs=[(C('pv',f'pw{pw} v{pv} c{cu} vel{vel}','static',p1={**SQR,8:pw,9:pv,13:cu},note=60,vel=vel,secs=1.2,hold=0.9),js) for pw in (0,32,60) for pv in (7,9,14) for cu in (38,100) for vel in (100,)]
  g=global_offset(js)
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs): print(c['name'], f"{rms_db(B.mean(1)[int(.2*SR):int(.85*SR)])-rms_db(A.mean(1)[int(.2*SR):int(.85*SR)])-g:+.2f}",flush=True)
