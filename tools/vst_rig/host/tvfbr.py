import sys,os,json; sys.path.insert(0,'host'); from ab import *; from synth import make
# tvfbr.py k=v,... : saw partial, NOTE (24), KF (11): brightness = power above BHZ (default 1.5 kHz) re total, dB, per 300 ms window
# every 100 ms, read as a static cutoff through each side's own monotone map (cutoff 10..100 step 2, cached host/tvfbr_<side>_...).
NOTE=int(os.environ.get('NOTE',24)); KF=int(os.environ.get('KF',11)); BHZ=float(os.environ.get('BHZ',1500)); S=float(os.environ.get('SECS',2.2))
def br(x):
  n=len(x); P=np.abs(np.fft.rfft(x*np.hanning(n)))**2; fq=np.fft.rfftfreq(n,1/SR); P=P[fq<14000]; fq=fq[fq<14000]
  return 10*np.log10(P[fq>BHZ].sum()/P.sum()+1e-15)
M={}
for w,R in (('A',render_a),('B',render_b)):
  fn=f'host/tvfbr_{w}_{NOTE}_{KF}_{int(BHZ)}.json'
  if os.path.exists(fn) and (w=='A' or not os.environ.get('NEWB')): M[w]=json.load(open(fn)); continue
  M[w]=[br(R(make(p1={6:1,8:50,13:c,15:KF,18:0}),NOTE,1.6).mean(1)[int(0.2*SR):int(0.5*SR)]) for c in range(10,101,2)]
  json.dump(M[w],open(fn,'w'))
def read(w,b): m=np.maximum.accumulate(np.array(M[w])); return float(np.interp(b,m,np.arange(10,101,2)))
if os.environ.get('MAP'): print(' '.join(f"{c}:{a:.0f}/{b:.0f}" for c,a,b in zip(range(10,101,2),M['A'],M['B'])))
for sp in sys.argv[1:]:
  p1={6:1,8:50,15:KF}; p1.update({int(k):int(v) for k,v in (x.split('=') for x in sp.split(','))}); print(sp,flush=True)
  for w,R in (('A',render_a),('B',render_b)):
    x=R(make(p1=p1),NOTE,S+0.5,vel=int(os.environ.get('VEL',100))).mean(1)
    print(' ',w,' '.join(f"{read(w,br(x[int(t*SR):int((t+0.3)*SR)])):3.0f}" for t in np.arange(0,S,0.1)),flush=True)
