import sys,os,re,subprocess,json,shutil
# revfit.py ITER types...: one fitting pass of kReverbTypes rows (fb_ov, early, onset_ms, wet) against host/rev_A.log, B rendered from
# a patched copy of the engine (host/fit/inc); writes host/fit/rows.json (current rows) and prints before/after metrics
REPO=os.path.abspath(os.path.join(os.path.dirname(__file__),'../../..')); H=os.path.join(REPO,'roms/abrig/host'); F=os.path.join(H,'fit')
HDR=os.path.join(REPO,'third_party/picofaced5/include/d5_engine/d5_effects.h')
DEF=[None,None,None,0,0,0.0,0.0,0.0,0.0,1.0,1.0,'false',0.0,1.0,-1.0,1.0,'false',0.0,0.0,0.0]
BOSS={0:[0x28,0x48,0x60,0x78,0x80,0x88,0x90,0x98],1:[0x28,0x48,0x60,0x70,0x78,0x80,0x90,0x98],2:[0x30,0x58,0x78,0x88,0xA0,0xB8,0xC0,0xD0]}
def rows_of(src):
  a=src.index('inline constexpr ReverbType kReverbTypes[32] = {'); b=src.index('\n};',a); blk=src[a:b]
  out=[]
  for m in re.finditer(r'^(\s*)\{([^{}]*)\},(.*)$',blk,re.M):
    f=[x.strip() for x in m.group(2).split(',')]; out.append((m.start()+a,m.end()+a,m.group(1),f,m.group(3)))
  assert len(out)==32,len(out); return out
def fval(x): return float(x.rstrip('f')) if x not in ('true','false') else x
def fmt(i,v):
  if i in (0,1): return str(int(v))
  if isinstance(v,str): return v
  return f"{v:.4f}f" if i==8 else f"{v:.2f}f"
def patched(src,upd):
  R=rows_of(src); pieces=[]; last=0
  for k,(s0,e0,ind,f,tail) in enumerate(R):
    if k not in upd: continue
    v=[fval(x) for x in f]+DEF[len(f):]
    for i,x in upd[k].items(): v[i]=x
    pieces.append(src[last:s0]); pieces.append(f"{ind}{{{', '.join(fmt(i,x) for i,x in enumerate(v))}}},{tail}"); last=e0
  pieces.append(src[last:]); return ''.join(pieces)
def cur(src,k):
  f=rows_of(src)[k][3]; return [fval(x) for x in f]+DEF[len(f):]
def build(src):
  inc=os.path.join(F,'inc'); shutil.rmtree(inc,ignore_errors=True); shutil.copytree(os.path.join(REPO,'third_party/picofaced5/include'),inc)
  open(os.path.join(inc,'d5_engine/d5_effects.h'),'w').write(src)
  cmd=f"cd {REPO} && em++ -std=c++17 -O2 -fno-exceptions -fno-rtti -nostdinc++ -DD5_REVERB_INT16 -DD5_REVERB_EXTERNAL_POOL -DFM1_BASE=1 -sALLOW_MEMORY_GROWTH=1 -sNODERAWFS=1 -Id50 -Id50/cxx -I{inc} -Iroms/gen {H}/render.cpp -o {H}/render_fit.js"
  r=subprocess.run(cmd,shell=True,capture_output=True,text=True); assert r.returncode==0,r.stderr[-800:]
def metrics(types):
  env=dict(os.environ,RJS='render_fit.js'); out={}
  procs={t:subprocess.Popen([os.path.join(H,'..','venv','bin','python'),'host/revcmp.py','B',str(t)],cwd=os.path.dirname(H),env=env,stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True) for t in types}
  for t,p in procs.items(): out[t]=parse(p.communicate()[0].strip().splitlines()[-1])
  return out
def parse(l):
  w=list(map(float,l.split(' win ')[1].split()[:5])); on=int(re.search(r'on\s+(\d+)ms',l).group(1)); g=lambda k: float(re.search(k+r' ([-+]?[\d.]+|nan)',l).group(1))
  return dict(on=on,w=w,t20=g('T20'),t30=g('T30'),corr=g('corr'),E=g('E'))
A={}
for l in open(os.path.join(H,'rev_A.log')):
  t=int(re.search(r't\s*(\d+)',l).group(1)); A[t]=parse(l)
if __name__=='__main__':
  it=int(sys.argv[1]); types=list(map(int,sys.argv[2:])); src=open(os.path.join(F,'cur.h')).read() if os.path.exists(os.path.join(F,'cur.h')) else open(HDR).read()
  build(src); B=metrics(types); upd={}
  for t in types:
    v=cur(src,t); v[0]=int(v[0]); v[1]=int(v[1]); a,b=A[t],B[t]; u={}
    fb=v[8] if v[8]>0 else BOSS[v[0]][v[1]]/256
    # decay: late windows (300-1000, 1000-2000) relative to 100-300, A vs B
    la=(a['w'][3]-a['w'][2]) if a['w'][4]<-100 else (a['w'][4]-a['w'][2]); lb=(b['w'][3]-b['w'][2]) if a['w'][4]<-100 else (b['w'][4]-b['w'][2])
    span=0.45 if a['w'][4]<-100 else 1.3   # s between the window centres
    # dB per s: slope = late/span; T60 = 60/slope -> fb^(Tb/Ta)
    if la<-1 and lb<-1:
      ta=60*span/-la; tb=60*span/-lb; fbn=min(0.62 if v[0]==1 else 0.72,max(0.05,fb**min(1.35,max(0.75,(tb/ta)**0.5))))
      if abs(fbn-fb)>0.003: u[8]=round(fbn,4)
    # early: 0-50 window against 50-100 and 100-300
    de=(a['w'][0]-b['w'][0]); u[15]=round(max(0.2,min(4.0,v[15]*10**(de/20*0.7))),2)
    if a['on']>=1 and abs(a['on']-b['on'])>2: u[14]=float(a['on'])
    dE=(a['E']-7.3)-b['E']; u[2]=round(max(0.2,min(4.0,v[2]*10**(dE/20))),2)
    upd[t]=u
    err=sum(abs(max(x,-60)-max(y,-60)) for x,y in zip(a['w'],b['w']))+abs(a['E']-7.3-b['E'])
    rec=json.load(open(os.path.join(F,'best.json'))) if os.path.exists(os.path.join(F,'best.json')) else {}
    if str(t) not in rec or err<rec[str(t)][0]: rec[str(t)]=[err,rows_of(src)[t][3],it]
    json.dump(rec,open(os.path.join(F,'best.json'),'w'))
    print(f"it{it} t{t:2d} A on{a['on']:3d} w {' '.join(f'{x:+.1f}' for x in a['w'])} E{a['E']-7.3:+.1f} | B on{b['on']:3d} w {' '.join(f'{x:+.1f}' for x in b['w'])} E{b['E']:+.1f} | fb {fb:.3f} -> {u.get(8,fb):.3f} early {v[15]:.2f}->{u[15]:.2f} wet {v[2]:.2f}->{u[2]:.2f} on {u.get(14,v[14])}",flush=True)
  open(os.path.join(F,'cur.h'),'w').write(patched(src,upd))
