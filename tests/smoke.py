import re; from lib import *
ids=re.findall(r'^fx\((\w+)',open('/home/claude/fx/CMakeLists.txt').read(),re.M); v=voice(); music=sum(sine(f,4,.06) for f in (55,110,220,277,330,1000,4000))*(1+.5*np.sign(np.sin(2*np.pi*2*np.arange(4*SR)/SR))); bad=0
import sys
for fx in ids:
    out=[]
    for sr in (44100,48000,96000):
        for ch in (1,2):
            x=music[:3*SR]; y=run(fx,x if ch==1 else st(x,np.roll(x,37)),sr=sr,bs=(512 if ch==2 else 333),align=False)
            if not np.isfinite(y).all() or np.abs(y).max()>4: out.append(f'BAD {sr}/{ch} peak {np.abs(y).max():.2f}')
            if rms(y)<1e-4: out.append(f'SILENT {sr}/{ch}')
            c=run.cpu
            if sr==48000 and ch==2: cpu=c; lat=run.lat
    z=run(fx,np.zeros((SR,2)),align=False); 
    if rms(z)>1e-5: out.append(f'noise from silence {db(rms(z)):.0f} dB')
    byp=run(fx,st(music),bypass=1); 
    if snr(st(music)[2000:-9000],byp[2000:-9000])<100: out.append(f'bypass misaligned {snr(st(music)[2000:-9000],byp[2000:-9000]):.0f}')
    print(f'{fx:12} cpu {cpu:5.2f}%  latency {lat:5d}  {"; ".join(out) or "ok"}',flush=True)
