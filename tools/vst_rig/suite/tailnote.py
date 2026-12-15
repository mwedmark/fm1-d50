import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; t=int(sys.argv[2]); notes=[int(x) for x in sys.argv[3].split(',')]
  jobs=[(C('r',f'n{n}','reverb',p1={**SAW,13:70,43:10},patch={30:t-1,31:50},note=n,secs=4.0,hold=2.0),js) for n in notes]
  with Pool(8) as P:
    out=[]
    for c,A,B in P.imap(run_case,jobs):
      def r(X,t0,t1): return rms_db(X[int(t0*SR):int(t1*SR)].mean(1))
      a=r(A,2.1,2.6)-r(A,1.0,1.9); b=r(B,2.1,2.6)-r(B,1.0,1.9); out.append(f"{c['name']}:{a:.0f}/{b-a:+.1f}")
  print(f't{t}',' '.join(out))
