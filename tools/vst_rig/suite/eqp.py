# eqp.py "lf,lg,hf,hq,hg" ...: EQ transfer (dB vs flat) per frequency, A vs B, from a saw at note 24 (harmonics every 65 Hz)
import sys; sys.path.insert(0,'suite'); from suite import *
FQ=[65,100,150,200,250,300,400,500,700,1000,1400,2000,2800,4000,5700,8000,11000,14000]
def tr(X,f0):
  m=X.mean(1); seg=m[int(.3*SR):int(1.15*SR)]; P=np.abs(np.fft.rfft(seg*np.hanning(len(seg))))**2; fr=np.fft.rfftfreq(len(seg),1/SR)
  h=np.array([10*np.log10(P[(fr>k*f0*.98)&(fr<k*f0*1.02)].sum()+1e-20) for k in range(1,int(15000/f0))]); return f0*np.arange(1,len(h)+1),h
if __name__=='__main__':
  specs=[list(map(int,a.split(','))) for a in sys.argv[1:]]
  jobs=[(C('eq',a,'bands',p1={**SAW,13:100},note=24,common={37:s[0],38:s[1],39:s[2],40:s[3],41:s[4]}),'render.js') for a,s in zip(['0,12,0,0,12']+sys.argv[1:],[[0,12,0,0,12]]+specs)]
  R={}
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs): R[c['name']]=(A,B)
  f0=find_f0(R['0,12,0,0,12'][0].mean(1),F(36),.3,1.1)
  fr,a0=tr(R['0,12,0,0,12'][0],f0); _,b0=tr(R['0,12,0,0,12'][1],f0)
  print('Hz      '+' '.join(f"{f:6d}" for f in FQ))
  for a in sys.argv[1:]:
    _,a1=tr(R[a][0],f0); _,b1=tr(R[a][1],f0); da=a1-a0; db_=b1-b0
    sa=[np.median(da[np.abs(np.log2(fr/f))<0.15]) for f in FQ]; sb=[np.median(db_[np.abs(np.log2(fr/f))<0.15]) for f in FQ]
    print(f"{a:12s}A "+' '.join(f"{v:6.1f}" for v in sa)); print(f"{'':12s}B "+' '.join(f"{v:6.1f}" for v in sb))
