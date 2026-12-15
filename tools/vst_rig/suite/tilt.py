import sys; sys.path.insert(0,'suite'); from suite import *
E=np.array([25,40,50,63,80,100,125,160,200,250,320,400,500,640,800,1000,1300,2000])
if __name__=='__main__':
  g=global_offset(sys.argv[1] if len(sys.argv)>1 else 'render.js')
  names=['pcm wave61 n36','pcm wave76 n36','pcm wave100 n36','osc sqr n24','osc saw n24','pcm wave51 n36']
  L=[c for c in cases() if c['area']+' '+c['name'] in names]
  with Pool(6) as P:
    for c,A,B in P.imap(run_case,[(c,'render.js') for c in L]):
      def bd(X):
        m=X.mean(1); seg=m[int(.3*SR):int(1.5*SR)]; P_=np.abs(np.fft.rfft(seg*np.hanning(len(seg))))**2; fr=np.fft.rfftfreq(len(seg),1/SR)
        return np.array([10*np.log10(P_[(fr>=a)&(fr<b)].sum()+1e-20) for a,b in zip(E[:-1],E[1:])])
      bA,bB=bd(A),bd(B); d=bB-bA-g; d[bA<bA.max()-40]=np.nan
      print(f"{c['name']:18s}",' '.join(f"{v:+5.1f}" for v in d),flush=True)
  print('band lo',' '.join(f"{v:5d}" for v in E[:-1]))
