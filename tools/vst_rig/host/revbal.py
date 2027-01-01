import sys; sys.path.insert(0,'host'); from revir import *
for sp in sys.argv[1:]:
  w,t=sp.split(','); t=int(t)
  R=(lambda p:render_a(p,60,3.0,hold=0.3,trim=False)) if w=='A' else (lambda p:render_b(p,60,3.0,hold=0.3,trim=False))
  D=R(make(p1=BURST,patch={30:t,31:0})); on=np.argmax(np.abs(D[:,0])>np.abs(D[:,0]).max()*0.01)
  res=[]
  for b in (10,25,40,50,60,75,100):
    W=R(make(p1=BURST,patch={30:t,31:b})); tail=W[on+int(0.08*SRA):on+int(2.0*SRA)]
    res.append(f"{b}:{10*np.log10((tail**2).sum()+1e-20):.1f}")
  print(sp,'tail energy dB',' '.join(res))
