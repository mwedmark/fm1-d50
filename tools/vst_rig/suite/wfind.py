import sys; sys.path.insert(0,'suite'); from suite import *
from scipy.signal import resample_poly, fftconvolve
if __name__=='__main__':
  w=int(sys.argv[1]); c=C('w',f'w{w}','pcm',p1={7:w-1},common={10:2,46:1},note=60,secs=1.0,hold=0.9)
  _,A,B=run_case((c,'s13.js'))
  blob=np.fromfile(os.path.expanduser(os.path.dirname(os.path.abspath(__file__)) + '/../../../roms/gen/d5_pcm.bin'),dtype='<i2').astype(float)
  rate=261.6256/250.0
  # A at 44100 -> blob index rate 32000*rate per second
  a=A.mean(1); fs_blob=32000*rate
  from fractions import Fraction
  fr=Fraction(fs_blob/44100).limit_denominator(2000)
  x=resample_poly(a,fr.numerator,fr.denominator)
  for t0 in (0.02,0.2,0.4):
    seg=x[int(t0*fs_blob):int(t0*fs_blob)+1500]; seg=seg-seg.mean()
    cc=fftconvolve(blob,seg[::-1],mode='valid'); e=np.sqrt(fftconvolve(blob**2,np.ones(len(seg)),mode='valid'))+1e-9
    r=cc/e/np.sqrt((seg**2).sum()); k=np.argsort(-np.abs(r))[:3]
    print('t0',t0,'best blob idx',[(int(i),round(float(r[i]),3)) for i in k],'-> start est',[int(i-t0*fs_blob) for i in k])
