import sys,os; sys.path.insert(0,"host"); from ab import *; import ab as abm, subprocess
# hdiff.py bank idx [js...]: harmonics 1..8 (energy bands, dB re total) of B minus A, for the working tree and each js given
def hband(X,f0,t0,t1,n=8):
  L=int(0.5*SR); w=np.hanning(L); P=0; k=0
  for i in range(int(t0*SR),int(t1*SR)-L+1,L//2):
    for ch in (0,1): P=P+np.abs(np.fft.rfft(X[i:i+L,ch]*w))**2
    k+=1
  fr=np.fft.rfftfreq(L,1/SR); P=P/k; h=np.array([10*np.log10(P[(fr>m*f0*0.97)&(fr<m*f0*1.03)].sum()+1e-30) for m in range(1,n+1)])
  return h-10*np.log10((10**(h/10)).sum())
if __name__=="__main__":
  T=[(float(a),float(b)) for a,b in (s.split('-') for s in os.environ.get('WIN','0.25-2.95').split(','))]
  bank=abrig.load_bank(sys.argv[1]); p=bank[int(sys.argv[2])*448:(int(sys.argv[2])+1)*448]; A=render_a(p,60,4.0)
  for js in ['render.js']+sys.argv[3:]:
    os.environ['RJS']=js; B=render_b(p,60,4.0)
    for t0,t1 in T: print(f"{js:14s} {t0}-{t1}"," ".join(f"{v:+5.1f}" for v in hband(B,261.63,t0,t1)-hband(A,261.63,t0,t1)))
