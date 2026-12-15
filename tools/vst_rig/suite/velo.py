import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; g=global_offset(js)
  S=[0,25,50,75,100]; V=[1,20,40,64,80,100,127]
  jobs=[(C('t',f's{s} v{v}','static',p1={**SAW,36:s},vel=v,secs=1.0,hold=0.9),js) for s in S for v in V]
  R={}
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      a=rms_db(A.mean(1)[9600:28000]); b=rms_db(B.mean(1)[9600:28000])-g; R[c['name']]=(a,b-a)
  for s in S: print(f's{s}',' '.join(f"v{v}:{R[f's{s} v{v}'][0]:.1f}/{R[f's{s} v{v}'][1]:+.1f}" for v in V))
