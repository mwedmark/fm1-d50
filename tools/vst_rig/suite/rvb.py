import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; types=[int(x) for x in sys.argv[2].split(',')]; step=float(sys.argv[3]) if len(sys.argv)>3 else 0.1
  g=global_offset(js)
  jobs=[(C("reverb", f"type{t}", "reverb", p1={**SAW, 44: 100, 13: 70}, patch={30: t-1, 31: 100}, secs=6.0, hold=0.15),js) for t in types]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      h=int(step*SR)
      def bins(x):
        p=(x**2).sum(1); return 10*np.log10(np.array([p[i:i+h].sum() for i in range(0,len(p)-h,h)])+1e-20)
      eA,eB=bins(A),bins(B); ref=eA.max()
      print(c['name'],' '.join(f"{a-ref:.0f}/{b-g-ref:+.0f}" for a,b in zip(eA,eB) if a>ref-60)[:600])
