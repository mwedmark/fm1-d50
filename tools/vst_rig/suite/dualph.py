import sys; sys.path.insert(0,'suite'); from suite import *
def cplx(x,f,t0,t1):
  s=x[int(t0*SR):int(t1*SR)]; n=np.arange(len(s))/SR; return (s*np.exp(-2j*np.pi*f*n)).mean()*2
if __name__=='__main__':
  js=sys.argv[1]; note=int(sys.argv[2]) if len(sys.argv)>2 else 60; w=SAW if (len(sys.argv)<4 or sys.argv[3]=='saw') else SQR
  cs=[C('d',f'tb{tb}','static',p1=w,patch={18:1,33:tb},note=note,secs=1.0,hold=0.9) for tb in (0,100,50)]
  with Pool(3) as P: R=list(P.imap(run_case,[(c,js) for c in cs]))
  f0=fund(cs[0])
  for side in (1,2):
    L=R[0][side].mean(1); U=R[1][side].mean(1); D=R[2][side].mean(1)
    out=[]
    for k in range(1,13):
      cl=cplx(L,k*f0,.3,.8); cu=cplx(U,k*f0,.3,.8); cd=cplx(D,k*f0,.3,.8)
      out.append(f"h{k}:{np.degrees(np.angle(cl/cu)):+.0f}/{20*np.log10(abs(cd)/abs(cu)+1e-9):+.1f}")
    print('AB'[side-1],' '.join(out))
