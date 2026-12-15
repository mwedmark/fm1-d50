import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; types=[int(x) for x in sys.argv[2].split(',')]; bal=int(sys.argv[3]) if len(sys.argv)>3 else 50
  jobs=[(C('r',f't{t}','reverb',p1={**SAW,13:70,43:10},patch={30:t-1,31:bal},secs=5.0,hold=2.0),js) for t in types]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      def r(X,t0,t1): return rms_db(X[int(t0*SR):int(t1*SR)].mean(1))
      def tl(X): return [r(X,2.05+k*0.2,2.25+k*0.2)-r(X,1.0,1.9) for k in range(8)]
      a=tl(A); b=tl(B); print(c['name'],'A',' '.join(f'{v:.0f}' for v in a),'| B-A',' '.join(f'{y-x:+.1f}' for x,y in zip(a,b)))
