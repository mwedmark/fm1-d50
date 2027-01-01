# rvset.py TYPE wet fb_ov : set a row's wet and fb_ov in d5_effects.h (modes 0..2 rows)
import sys,re,os
p=os.path.expanduser(os.path.dirname(os.path.abspath(__file__)) + '/../../../third_party/picofaced5/include/d5_engine/d5_effects.h'); s=open(p).read()
t=int(sys.argv[1]); wet=float(sys.argv[2]); fb=float(sys.argv[3])
a=s.index('kReverbTypes[32] = {'); b=s.index('};',a)
rows=list(re.finditer(r'^(\s*\{)([^}]*)(\},)',s[a:b],re.M)); m=rows[t-1]
v=m.group(2).split(','); v[2]=f' {wet:.3f}f'; v[8]=f' {fb:.4f}f'
new=m.group(1)+','.join(v)+m.group(3)
s=s[:a+m.start()]+new+s[a+m.end():]; open(p,'w').write(s); print('row',t,new[:90])
