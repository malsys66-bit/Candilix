# plays every instrument across its keys and looks for wrong tuning, clicks, gaps and dead keys
import numpy as np,subprocess,os,glob,sys,math
T=glob.glob('/home/claude/ses/plug/bl/**/testSes',recursive=True);T=[t for t in T if os.path.isfile(t)][0];R=48000
RG={'Concert Grand':(21,108),'House Upright':(24,105),'Stage Tines':(28,100),'Reed Electric':(33,96),'Pipe Organ':(24,96),'Full Strings':(24,100),'Short Strings':(24,100),'Plucked Strings':(24,100),'Solo Violin':(55,103),'Concert Harp':(24,103),'Brass Section':(34,84),'Brass Stabs':(34,84),'Real Flute':(59,98),'Tenor Sax':(42,78),'Marimba':(36,98),'Vibes':(48,96),'Glockenspiel':(48,108),'Finger Bass':(24,72),'Clean Guitar':(36,88)}
def rend(ev,name,*k):
    open('/tmp/e.txt','w').write(ev);subprocess.run([T,'render','/tmp/e.txt','/tmp/o.f',name,*k],capture_output=True,cwd='/',env={**os.environ});return np.fromfile('/tmp/o.f','<f4').reshape(-1,2).astype(float)
for n,(a,b) in RG.items():
    ks=list(range(a,b+1,2));D=1.0;ev=f"{len(ks)*D+2}\n"+'\n'.join(f"{i*D:.3f} {k} {.8} .8" for i,k in enumerate(ks));x=rend(ev,n,'reverb=0','chorus=0','trem=0','drive=0','echo=0');off=[];lv=[]
    for i,k in enumerate(ks):
        s=x[int((i*D+.06)*R):int((i*D+.7)*R)];m=s.mean(1);lv.append(20*math.log10(np.sqrt((s**2).mean())+1e-6));f=440*2**((k-69)/12);N=1<<18;F=np.abs(np.fft.rfft(m*np.hanning(len(m)),N));best=(0,0)
        for c in range(-160,161,4):
            h=f*2**(c/1200);w=sum(F[int(round(h*j*N/R))] for j in range(1,7) if h*j<20000)
            if w>best[0]:best=(w,c)
        off.append(best[1])
    off=np.array(off);lv=np.array(lv);bad=[(ks[i],int(off[i])) for i in range(len(ks)) if abs(off[i])>22];d=[(ks[i],round(lv[i],0)) for i in range(len(ks)) if lv[i]<np.median(lv)-14]
    print(f"{n:16s} tuning median {np.median(off):.0f} off {bad[:8]} level spread {lv.max()-lv.min():.0f} dB jumps {np.abs(np.diff(lv)).max():.0f} quiet {d[:6]}",flush=True)
