import sys,os,warnings; warnings.filterwarnings('ignore'); sys.path.insert(0,'host'); from revir import *
# gateenv.py who type...: wet IR envelope (both sides) in 20 ms bins 0..800 ms, dB re max
for t in map(int,sys.argv[2:]):
  h,D,W=rev_ir(sys.argv[1],t); e=(h**2).sum(0); b=int(0.02*SRA); E=10*np.log10(np.add.reduceat(e,np.arange(0,len(e),b))+1e-20); E-=E.max()
  print(f"{sys.argv[1]} t{t}: "+' '.join(f"{v:.0f}" for v in E[:40]),flush=True)
