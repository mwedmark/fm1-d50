import sys,json; sys.path.insert(0,'host'); import revfit as R
R.DEF.append(1.0)
# roomapply.py JSON: write the rows of a roomopt result into the engine header
j=json.load(open(sys.argv[1])); src=open(R.HDR).read()
upd={int(t):{i:v[i] for i in (2,8,14,15,20)} for t,v in j.items()}
open(R.HDR,'w').write(R.patched(src,upd))
