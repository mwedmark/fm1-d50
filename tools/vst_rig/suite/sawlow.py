import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; ex={int(k):int(v) for k,v in (x.split('=') for x in sys.argv[2:])}; g=global_offset(js)
  jobs=[(C('p',f'c{c} kf{kf}','static',p1={**SAW,13:c,15:kf,**ex},note=60,secs=1.0,hold=0.9),js) for c in (30,40,50,60,70) for kf in (0,3,7,11)]
  R={}
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      a=rms_db(A.mean(1)[9600:28000]); b=rms_db(B.mean(1)[9600:28000])-g; R[c['name']]=(a,b-a)
  for c in (30,40,50,60,70): print(f'c{c}',' '.join(f"kf{kf}:{R[f'c{c} kf{kf}'][0]:.1f}/{R[f'c{c} kf{kf}'][1]:+.1f}" for kf in (0,3,7,11)))
