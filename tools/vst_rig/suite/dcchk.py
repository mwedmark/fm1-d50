import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; jobs=[(C('p',f'pw{pw} c{c}','static',p1={**SQR,8:pw,13:c},note=60,secs=1.0,hold=0.9),js) for pw in (0,50,76,90) for c in (60,100)]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      a=A.mean(1)[9600:28000]; b=B.mean(1)[9600:28000]
      print(c['name'],'A dc %.4f ac %.1f'%(a.mean(),rms_db(a-a.mean())),'B dc %.4f ac %.1f'%(b.mean(),rms_db(b-b.mean())))
