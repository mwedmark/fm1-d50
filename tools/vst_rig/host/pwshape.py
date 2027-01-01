import sys,os; sys.path.insert(0,'host'); from ab import *; from synth import make
# pwshape.py WAVE [pw ...]: one synth partial (cutoff 100, KF = pitch, no LFO), note NOTE (36): harmonics 1..16 (dB re h1) per PW,
# A vs B, plus A's one-period waveform (from harmonic amplitudes and phases) saved to host/pw_<wave>_<pw>.npy
NOTE=int(os.environ.get('NOTE',36)); f0=440*2**((NOTE-69)/12); wv=int(sys.argv[1])
def harm(x,n=40):
  N=len(x); t=np.arange(N)/SR; M=[]
  for k in range(1,n+1): M+= [np.cos(2*np.pi*k*f0*t), np.sin(2*np.pi*k*f0*t)]
  c=np.linalg.lstsq(np.array(M).T,x,rcond=None)[0]; return c[0::2]-1j*c[1::2]
for pw in map(int,sys.argv[2:] or range(0,101,10)):
  p=make(p1={6:wv,8:pw,13:100,15:11,18:0}); out=[]
  for w,R in (('A',render_a),('B',render_b)):
    x=R(p,NOTE,1.2).mean(1)[int(0.4*SR):int(0.4*SR)+int(SR*8/f0)]; H=harm(x); out.append(H)
    if w=='A': np.save(f'host/pw_{wv}_{pw}.npy',H)
  for w,H in zip('AB',out):
    d=20*np.log10(np.abs(H)+1e-9); print(f"pw {pw:3d} {w} rms {20*np.log10(np.sqrt((np.abs(H)**2).sum()/2)):6.1f} |",' '.join(f"{v-d[0]:4.0f}" for v in d[1:16]),flush=True)
