# tvfmap2.py JS NOTE RES: static brightness and level vs cutoff, A vs B
import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; n=int(sys.argv[2]); res=int(sys.argv[3]); cuts=list(range(int(sys.argv[4]),int(sys.argv[5]),int(sys.argv[6]) if len(sys.argv)>6 else 1))
  jobs=[(C('m',f'c{c}','static',p1={**SAW,13:c,14:res},note=n,secs=1.0,hold=0.8),js) for c in cuts]
  g=global_offset(js); R={}
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      f0=fund(c); R[c['p1'][13]]=(np.median(bright_track(A.mean(1),f0,.2,.75)),np.median(bright_track(B.mean(1),f0,.2,.75)),rms_db(B.mean(1)[int(.2*SR):int(.75*SR)])-rms_db(A.mean(1)[int(.2*SR):int(.75*SR)])-g, harm_db(A.mean(1),f0,.2,.75,6),harm_db(B.mean(1),f0,.2,.75,6))
  for c in cuts:
    a,b,l,hA,hB=R[c]; print(f"c{c}: bright A {a:6.1f} B {b:6.1f} | lvl {l:+.1f} | h2-6 A",' '.join(f"{v:.0f}" for v in hA[1:]),'B',' '.join(f"{v:.0f}" for v in hB[1:]))
