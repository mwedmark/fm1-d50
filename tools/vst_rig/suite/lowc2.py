import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; g=global_offset(js); res=int(sys.argv[2]) if len(sys.argv)>2 else 0
  cs=[0,2,4,6,8,10,12,15,20]; ns=[24,36,48,60,72]
  jobs=[(C('p',f'n{n} c{c}','static',p1={**SAW,13:c,14:res},note=n,secs=1.0,hold=0.9),js) for n in ns for c in cs]
  R={}
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      a=rms_db(A.mean(1)[9600:28000]); b=rms_db(B.mean(1)[9600:28000])-g; R[c['name']]=(a,b-a)
  for n in ns: print(f'n{n}',' '.join(f"c{c}:{R[f'n{n} c{c}'][0]:.0f}/{R[f'n{n} c{c}'][1]:+.1f}" for c in cs))
