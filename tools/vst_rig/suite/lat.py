import sys; sys.path.insert(0,'suite'); from suite import *
if __name__=='__main__':
  os.environ['RJS']=sys.argv[1]
  for name,c in (('dry',C('x','dry','static',p1=SAW,patch={30:0,31:0},secs=1.0,hold=0.3)),
                 ('t26',[x for x in cases() if x['name']=='type26'][0]),('t11',[x for x in cases() if x['name']=='type11'][0])):
    p=patch_of(c)
    A=abm.render_a(p,c['note'],c['secs'],c['hold'],c['vel'],trim=False); B=abm.render_b(p,c['note'],c['secs'],c['hold'],c['vel'],trim=False)
    def on(x):
      m=np.abs(x).max(1); return int(np.argmax(m>m.max()*0.01))
    print(name,'A onset',on(A),'B onset',on(B),'len',len(A),len(B))
