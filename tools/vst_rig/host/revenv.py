import sys; sys.path.insert(0,'host'); from revir import *
for sp in sys.argv[1:]:
  a=sp.split(','); w=a[0]; t=int(a[1]); bal=int(a[2]) if len(a)>2 else 100
  R=(lambda p:render_a(p,60,3.0,hold=0.3,trim=False)) if w=='A' else (lambda p:render_b(p,60,3.0,hold=0.3,trim=False))
  W=R(make(p1=BURST,patch={30:t,31:bal})); D=R(make(p1=BURST,patch={30:t,31:0}))
  ref=np.sqrt((D[:,0]**2).max())
  def env(x): b=int(0.02*SRA); return [20*np.log10(np.sqrt((x[i:i+b]**2).mean())/ref+1e-9) for i in range(0,int(1.2*SRA),b)]
  print(sp)
  for nm,x in (('D',D[:,0]),('WL',W[:,0]),('WR',W[:,1])): print(f" {nm}: "+" ".join(f"{v:.0f}" for v in env(x)))
  L,Rr=W[:,0],W[:,1]; print(" corr W L/R %.2f"%np.corrcoef(L,Rr)[0,1])
