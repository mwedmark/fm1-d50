import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  ws=list(range(int(sys.argv[1]),int(sys.argv[2])+1)); js=sys.argv[3] if len(sys.argv)>3 else 'render.js'
  cs=[C('w',f'w{w}','pcm',p1={7:w-1},common={10: 2, 46: 1},note=60,secs=1.0,hold=0.9) for w in ws]
  with Pool(8) as P: R=list(P.imap(run_case,[(c,js) for c in cs]))
  VA=[band_db(A.mean(1),0,.6,THIRD) for _,A,B in R]; VB=[band_db(B.mean(1),0,.6,THIRD) for _,A,B in R]
  for i,w in enumerate(ws):
    d=[np.mean(np.abs(np.maximum(VB[j],-50)-np.maximum(VA[i],-50))) for j in range(len(ws))]
    j=int(np.argmin(d)); print('A wave',w,'best B wave',ws[j],'dist %.1f self %.1f'%(d[j],d[i]))
