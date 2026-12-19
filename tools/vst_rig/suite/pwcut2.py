import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; n=int(sys.argv[2]); pws=[int(x) for x in sys.argv[3].split(',')]; cuts=[int(x) for x in sys.argv[4].split(',')]
  g=global_offset(js)
  jobs=[(C('p',f'pw{pw} c{c}','static',p1={**SQR,8:pw,13:c,**{int(k):int(v) for k,v in (x.split("=") for x in sys.argv[5:])}},note=n,secs=1.0,hold=0.9),js) for pw in pws for c in cuts]
  R={}
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      la=rms_db(A.mean(1)[9600:28000]); lb=rms_db(B.mean(1)[9600:28000])-g; R[c['name']]=(la,lb)
  for pw in pws: print(f'pw{pw}',' '.join(f"c{c}:{R[f'pw{pw} c{c}'][0]:.1f}/{R[f'pw{pw} c{c}'][1]-R[f'pw{pw} c{c}'][0]:+.1f}" for c in cuts))
