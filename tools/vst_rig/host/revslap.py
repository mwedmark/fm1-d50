import sys; sys.path.insert(0,'host'); from revir import *
# revslap.py who,type ...: wet IR energy per 10 ms bin 0..400 ms per side (dB re the strongest bin), total energy L/R, corr
for sp in sys.argv[1:]:
  w,t=sp.split(','); h,D,W=rev_ir(w,int(t))
  b=int(0.010*SRA)
  for ch in (0,1):
    e=h[ch]**2; E=np.array([e[i:i+b].sum() for i in range(0,int(0.4*SRA),b)]); E=10*np.log10(E/E.max()+1e-12)
    print(f"{sp:5s} {'LR'[ch]} "+" ".join(f"{v:3.0f}" for v in E)+f" | tot {10*np.log10((h[ch]**2).sum()):.1f}")
  print("   corr %.2f"%np.corrcoef(h[0][:int(0.4*SRA)],h[1][:int(0.4*SRA)])[0,1])
