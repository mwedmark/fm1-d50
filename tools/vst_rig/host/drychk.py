import sys; sys.path.insert(0,'host'); from ir import *
R=lambda p:render_a(p,36,3.0,trim=False)
D1=R(stim(0,50,50,0)); D6=R(stim(5,50,50,0)); D0=R(stim(0,50,0,0)); H=R(stim(0,50,50,50)); W=R(stim(0,50,50,100))
s=slice(20000,80000)
for n,x in (('D6',D6),('D0',D0)): print(n,'diff vs D1 dB',20*np.log10(np.sqrt(((x[s]-D1[s])**2).mean())/np.sqrt((D1[s]**2).mean())+1e-12))
print('D1 L-R rel', 20*np.log10(np.sqrt(((D1[s,0]-D1[s,1])**2).mean())/np.sqrt((D1[s]**2).mean())+1e-12))
# balance 50 = a*D + b*W ?
for ch in (0,1):
  M=np.c_[D1[s,ch],W[s,ch]]; c,res,_,_=np.linalg.lstsq(M,H[s,ch],rcond=None); e=H[s,ch]-M@c
  print('bal50 ch',ch,'= %.3f dry + %.3f wet, resid %.1f dB'%(c[0],c[1],20*np.log10(np.sqrt((e**2).mean())/np.sqrt((H[s,ch]**2).mean()))))
# onset
for n,x in (('D1',D1),('W',W)):
  m=np.abs(x).max(1); print(n,'onset ms',np.argmax(m>m.max()*0.01)/44.1)
