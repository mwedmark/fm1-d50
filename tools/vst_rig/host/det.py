import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import *; from ir import stim
r=int(sys.argv[1]); p=stim(0,r,25,int(sys.argv[3]))
x1=render_a_flushed(p,36,1.0,4.0,0.5) if False else None
a=render_a_flushed(bytes(p),36,100,4.0,3.0); b=render_a_flushed(bytes(p),36,100,4.0,3.0)
np.save(f'det_{r}_{sys.argv[2]}.npy',a)
print('same-process diff dB', 20*np.log10(np.abs(a-b).max()/np.abs(a).max()+1e-12))
