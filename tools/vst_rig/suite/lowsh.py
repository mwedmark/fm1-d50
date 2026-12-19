import sys; sys.path.insert(0,'suite'); from suite import *
if __name__ == '__main__':
  g=global_offset('render.js'); f0=F(24)
  jobs=[(C('x',f'lf{lf} hf{hf} cho{ch}','static',p1=dict(SQR),note=24,common={37:lf,38:12,39:hf,40:0,41:12,42:ch}),'render.js') for lf,hf,ch in ((0,0,0),(7,0,0),(15,0,0),(0,21,0),(0,0,1))]
  jobs.append((C('x','pcm61 n24','pcm',p1={7:60},common={10:2,46:1},note=24),'render.js'))
  def ab(X,f0):
    m=X.mean(1); seg=m[int(.3*SR):int(1.15*SR)]; P=np.abs(np.fft.rfft(seg*np.hanning(len(seg))))**2; fr=np.fft.rfftfreq(len(seg),1/SR)
    return np.array([10*np.log10(P[(fr>k*f0*.97)&(fr<k*f0*1.03)].sum()+1e-20) for k in (1,3,5,7,9,11,15,21,31)])
  with Pool(6) as P:
    for c,A,B in P.imap(run_case,jobs):
      print(c['name'],'B-A',' '.join(f"{v:+.2f}" for v in ab(B,f0)-ab(A,f0)-g),'| A',' '.join(f"{v:.1f}" for v in ab(A,f0)),flush=True)
  
