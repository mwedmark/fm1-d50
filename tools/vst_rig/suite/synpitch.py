import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  js=sys.argv[1]; notes=range(int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4]) if len(sys.argv)>4 else 1)
  jobs=[(C('sp',f'n{n}','static',p1=dict(SQR),note=n,secs=2.0,hold=1.7),js) for n in notes]
  out=[]
  with Pool(8) as P:
    for c,A,B in P.imap(run_case,jobs):
      f0=F(c['note']); k=max(1,int(3000/f0)); k=k if k%2 else k+1
      fa=peak_freq(A.mean(1),k*f0,.2,1.65,0.99,1.01); fb=peak_freq(B.mean(1),k*f0,.2,1.65,0.99,1.01); out.append(f"{c['note']}:{1200*np.log2(fb/fa):+.2f}")
  print(' '.join(out))
