import sys; sys.path.insert(0,'host'); from ir import *
R=lambda p:render_a(p,36,3.0,trim=False); s=slice(20000,100000)
D=R(stim(0,50,0,0)); W=R(stim(0,50,0,100))
for b in (10,25,40,50,60,75,90):
  H=R(stim(0,50,0,b)); M=np.c_[D[s,0],W[s,0]]; c=np.linalg.lstsq(M,H[s,0],rcond=None)[0]; e=H[s,0]-M@c
  print(b,'dry %.3f wet %.3f resid %.0f dB'%(c[0],c[1],20*np.log10(np.sqrt((e**2).mean())/np.sqrt((H[s,0]**2).mean()))),flush=True)
