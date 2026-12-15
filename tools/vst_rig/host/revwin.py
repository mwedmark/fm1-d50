import sys,warnings; warnings.filterwarnings('ignore'); sys.path.insert(0,'host'); from revir import *
# revwin.py who type...: IR energy (both sides) per 20 ms bin from the onset of the dry (0..200 ms), dB re total; T30; corr
for t in map(int,sys.argv[2:]):
  h,D,W=rev_ir(sys.argv[1],t); e=(h**2).sum(0); tot=e.sum(); b=int(0.02*SRA)
  E=[10*np.log10(e[i*b:(i+1)*b].sum()/tot+1e-12) for i in range(10)]+[10*np.log10(e[int(a*SRA):int(c*SRA)].sum()/tot+1e-12) for a,c in ((0.2,0.3),(0.3,1.0))]
  print(f"{sys.argv[1]} t{t:2d} "+' '.join(f"{v:+5.1f}" for v in E)+f" | corr {np.corrcoef(h[0],h[1])[0,1]:+.2f} E {10*np.log10(tot):+.1f}",flush=True)
