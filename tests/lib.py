import numpy as np, subprocess, os
B='/home/claude/fx/b/'; W='/tmp/fxw/'; os.makedirs(W,exist_ok=True); SR=48000
def run(fx,x,sr=SR,preset=0,bs=512,align=True,**k):
    x=np.asarray(x,np.float32); ch=1 if x.ndim==1 else 2; x.tofile(W+fx+'i.f32')
    r=subprocess.run([B+'t'+fx,'run',W+fx+'i.f32',W+fx+'o.f32',str(sr),str(ch),str(preset),str(bs)]+[f'{a}={b}' for a,b in k.items()],capture_output=True,text=True,timeout=300)
    if r.returncode: raise RuntimeError(f'{fx} {r.returncode} {r.stdout[-200:]} {r.stderr[-300:]}')
    v=[float(q) for q in r.stdout.split()]; y=np.fromfile(W+fx+'o.f32',np.float32).astype(np.float64); y=y.reshape(-1,ch) if ch==2 else y
    run.lat=int(v[0]); run.cpu=v[1]; run.read=v[2:]
    if align and run.lat: y=np.concatenate([y[run.lat:],np.zeros((run.lat,)+y.shape[1:])])
    return y
db=lambda v:20*np.log10(max(float(v),1e-12)); rms=lambda v:np.sqrt(np.mean(np.square(v)))
def st(a,b=None): return np.stack([a,a if b is None else b],1)
def sine(f,d=2,a=.3,sr=SR): return a*np.sin(2*np.pi*f*np.arange(int(d*sr))/sr)
def tone(y,f,sr=SR):
    n=len(y); w=np.hanning(n); return 2*abs(np.sum(y*w*np.exp(-2j*np.pi*f*np.arange(n)/sr)))/w.sum()
def snr(ref,y): e=y-ref; return db(rms(ref)/max(rms(e),1e-12))
rng=np.random.default_rng(3)
def voice(txt="The quick brown fox jumps over the lazy dog. She sells sea shells by the sea shore, and Mark plays disco in Manchester.",sr=SR,v='en-gb'):
    from scipy.io import wavfile; from scipy.signal import resample_poly
    subprocess.run(['espeak-ng','-v',v,'-s','150','-w',W+'v.wav',txt],check=True); r,d=wavfile.read(W+'v.wav'); d=d.astype(float)/32768
    from math import gcd; g=gcd(sr,r); y=resample_poly(d,sr//g,r//g); return .5*y/np.abs(y).max()
