import sys; sys.path.insert(0,'host'); from revir import *
for t in map(int,sys.argv[1:]):
  out=[]
  for w in 'AB':
    R=(lambda p:render_a(p,60,3.0,hold=0.3,trim=False)) if w=='A' else (lambda p:render_b(p,60,3.0,hold=0.3,trim=False))
    D=R(make(p1=BURST,patch={30:t,31:0})); on=np.argmax(np.abs(D[:,0])>np.abs(D[:,0]).max()*0.01)
    W=R(make(p1=BURST,patch={30:t,31:100})); tl=W[on:on+int(2.0*SRA)]
    E=lambda a,b:10*np.log10((tl[int(a*SRA):int(b*SRA)]**2).sum()+1e-20)
    out.append(f"{w}: corr {np.corrcoef(tl[:,0],tl[:,1])[0,1]:+.2f} L/R dB {10*np.log10((tl[:,0]**2).sum()/(tl[:,1]**2).sum()):+.1f} E0-50ms {E(0,.05):.1f} 50-300 {E(.05,.3):.1f} 0.3-1 {E(.3,1):.1f} 1-2 {E(1,2):.1f}")
  print(t,' | '.join(out),flush=True)
