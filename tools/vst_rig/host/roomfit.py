import sys,os,subprocess; sys.path.insert(0,'host'); import revfit as R
R.DEF.append(1.0)
# roomfit.py "t:i=v,i=v" ...: patch kReverbTypes rows (field index = value; 2 wet, 8 fb_ov, 14 onset, 15 early, 20 size), build render_fit.js,
# print revwin B for those types (20 ms bins)
upd={}
for a in sys.argv[1:]:
  t,kv=a.split(':'); upd[int(t)]={int(k):float(v) for k,v in (x.split('=') for x in kv.split(',') if x)}
src=open(R.HDR).read(); R.build(R.patched(src,upd))
env=dict(os.environ,RJS='render_fit.js')
ps=[subprocess.Popen(['venv/bin/python','host/revwin.py','B',str(t)],env=env,stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True) for t in upd]
for a,p in zip(sys.argv[1:],ps): print(a,'|',p.communicate()[0].strip().split(' ',2)[2],flush=True)
