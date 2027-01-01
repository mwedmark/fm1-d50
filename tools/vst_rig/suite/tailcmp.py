# tailcmp.py JS TYPE [n]: factory patches of reverb TYPE (1-based): tail re sustain, B - A (dB)
import sys,glob; sys.path.insert(0,'suite'); sys.path.insert(0,'.'); from suite import *; import abrig
def job(a):
  p,js=a; os.environ['RJS']=js
  A=abm.render_a(p,60,4.0,2.0,100); B=abm.render_b(p,60,4.0,2.0,100)
  def r(X,t0,t1): return rms_db(X[int(t0*SR):int(t1*SR)].mean(1))
  return (r(B,2.3,3.0)-r(B,1.0,1.9))-(r(A,2.3,3.0)-r(A,1.0,1.9)), abrig.patch_name(p)[:14], r(A,2.3,3.0)-r(A,1.0,1.9)
if __name__=='__main__':
  js=sys.argv[1]; t=int(sys.argv[2]); n=int(sys.argv[3]) if len(sys.argv)>3 else 8
  P=[]
  for f in sorted(glob.glob('../d05/bin/D05-U*.bin')):
    b=abrig.load_bank(f)
    for i in range(len(b)//448):
      p=bytes(b[i*448:(i+1)*448])
      if p[414]+1==t and p[415]>=30: P.append(p)
  P=P[:n]
  with Pool(8) as Q: R=list(Q.imap(job,[(p,js) for p in P]))
  d=[x[0] for x in R if np.isfinite(x[0])]
  print(f'type{t}', ' '.join(f'{nm.strip()}:{x:+.1f}({a:.0f})' for x,nm,a in R), '| median %+.1f'%np.median(d))
