import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; ex={int(k):int(v) for k,v in (x.split('=') for x in sys.argv[2:])}
  jobs=[(C('p',f'n{n} pw{pw}','static',p1={**SQR,8:pw,**ex},note=n,secs=1.0,hold=0.9),js) for n in (36,60,84) for pw in (0,)]
  with Pool(6) as P:
    for c,A,B in P.imap(run_case,jobs):
      f0=fund(c); a=harm_db(A.mean(1),f0,0.3,0.85,8); b=harm_db(B.mean(1),f0,0.3,0.85,8)
      print(c['name'],'A',' '.join(f"{v-a[0]:.0f}" for v in a)); print(c['name'],'B',' '.join(f"{v-b[0]:.0f}" for v in b))
