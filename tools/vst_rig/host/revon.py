import sys; sys.path.insert(0,'host'); from revir import *
# revon.py who,type ...: wet impulse response energy in 5 ms bins, 0..80 ms (dB re the strongest bin), and the first bin above -20 dB
for sp in sys.argv[1:]:
  w,t=sp.split(','); h,D,W=rev_ir(w,int(t))
  e=(h**2).sum(0); b=int(0.005*SRA); E=np.array([e[i:i+b].sum() for i in range(0,int(0.08*SRA),b)]); E=10*np.log10(E/E.max()+1e-12)
  L,R=h; c=np.corrcoef(L[:int(0.08*SRA)],R[:int(0.08*SRA)])[0,1]; c2=np.corrcoef(L[int(0.08*SRA):int(0.5*SRA)],R[int(0.08*SRA):int(0.5*SRA)])[0,1]
  print(f"{sp:5s} "+" ".join(f"{v:4.0f}" for v in E)+f" | corr early {c:+.2f} late {c2:+.2f}",flush=True)
