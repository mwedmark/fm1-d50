import sys,os,subprocess,json,re; sys.path.insert(0,'host'); import revfit as R, numpy as np
R.DEF.append(1.0)
# roomopt.py ITERS type...: coordinate search on rows (size 20, fb_ov 8, early 15, onset 14) against revwin A; wet (2) follows the level
types=list(map(int,sys.argv[2:])); iters=int(sys.argv[1])
def runwin(who,env=None):
  ps=[subprocess.Popen(['venv/bin/python','host/revwin.py',who,str(t)],env=env,stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True) for t in types]
  out={}
  for t,p in zip(types,ps):
    l=p.communicate()[0].strip().splitlines()[-1]; v=l.split('|'); b=list(map(float,v[0].split()[-12:])); E=float(v[1].split('E')[1]); out[t]=(np.array(b),E)
  return out
A=runwin('A'); src=open(R.HDR).read()
cur={t:R.cur(src,t) for t in types}
def evalc(cands):
  upd={t:{i:cands[t][i] for i in (2,8,14,15,20)} for t in types}
  R.build(R.patched(src,upd)); return runwin('B',dict(os.environ,RJS='render_fit.js'))
def err(t,b): a=A[t][0]; return float(np.abs(np.maximum(a,-45)-np.maximum(b[0],-45)).sum())
B=evalc(cur); best={t:err(t,B[t]) for t in types}
for t in types: cur[t][2]*=10**(((A[t][1]-7.3)-B[t][1])/20)
print('start',{t:round(best[t],1) for t in types},flush=True)
steps={20:[0.85,1.15],8:[0.9,1.1],15:[0.8,1.25],14:[-4,4]}
for it in range(iters):
  for k,mul in steps.items():
    for m in mul:
      cand={t:list(cur[t]) for t in types}
      for t in types:
        v=cand[t][k]
        if k==14: v=max(0.0,v+m)
        elif k==8: v=min(0.85 if cand[t][0]==2 else 0.62,max(0.02,v*m))
        elif k==20: v=min(1.0,max(0.15,v*m))
        else: v=min(6.0,max(0.1,v*m))
        cand[t][k]=round(v,4)
      B=evalc(cand)
      for t in types:
        e=err(t,B[t])
        if e<best[t]-0.05:
          best[t]=e; cur[t]=cand[t]; cur[t][2]=round(cur[t][2]*10**(((A[t][1]-7.3)-B[t][1])/20),3)
          print(f'it{it} t{t} k{k} {m}: err {e:.1f} row size {cur[t][20]} fb {cur[t][8]} early {cur[t][15]} on {cur[t][14]} wet {cur[t][2]} | '+' '.join(f'{x:+.1f}' for x in B[t][0]),flush=True)
json.dump({t:cur[t] for t in types},open('host/fit/roomopt.json','w'))
print('A',{t:' '.join(f'{x:+.1f}' for x in A[t][0]) for t in types})
print('best',{t:round(best[t],1) for t in types})
