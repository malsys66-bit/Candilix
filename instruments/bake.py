import numpy as np,soundfile as sf,scipy.signal as g,glob,os,re,shutil,sys,json
from concurrent.futures import ProcessPoolExecutor as PP
V='banks/sgossner_VSCO-2-CE/';C='banks/sgossner_VCSL/';R=44100;OUT='out/Instruments/'
PC=dict(c=0,d=2,e=4,f=5,g=7,a=9,b=11)
def pcof(s):
    m=re.match(r'([a-gA-G])([#b]?)(-?\d)',s);return PC[m[1].lower()]+(1 if m[2]=='#' else -1 if m[2]=='b' else 0)+12*(int(m[3])+1)
def load(f):
    x,r=sf.read(f,always_2d=True,dtype='float64')
    if x.shape[1]==1:x=np.repeat(x,2,1)
    x=x[:,:2]
    if r!=R:x=g.resample_poly(x,147,160) if r==48000 else g.resample_poly(x,147,320) if r==96000 else g.resample_poly(x,R,r)
    return x
def f0(x,guess):
    # fine pitch around a guess in Hz, from harmonics of the steady part
    m=x.mean(1);s=m[int(.15*R):int(.15*R)+int(1.2*R)]
    if len(s)<R//4:s=m
    n=1<<18;F=np.abs(np.fft.rfft(s*np.hanning(len(s)),n));best=(0,0)
    for c in np.arange(-90,91,2):
        h=guess*2**(c/1200);k=[int(round(h*j*n/R)) for j in range(1,9) if h*j<R/2-200];w=sum((F[q-1:q+2].max()/F.max() if guess>600 else np.log1p(1e3*F[q-1:q+2].max()/F.max()))/np.sqrt(j+1) for j,q in enumerate(k));
        if w>best[0]:best=(w,c)
    return best
def octave(items):
    # the libraries name octaves differently, so measure which octave is right
    sc={-24:0,-12:0,0:0,12:0,24:0}
    for f,n,*_ in items[:: max(1,len(items)//10)]:
        m=load(f).mean(1);s=m[int(.12*R):int(.12*R)+int(.6*R)];s=s-s.mean()
        if len(s)<4000:continue
        ac=np.fft.irfft(np.abs(np.fft.rfft(s,1<<17))**2)[:8000];ac/=ac[0]
        for o in sc:
            p=R/(440*2**((n+o-69)/12))
            if 8<p<7900:sc[o]+=ac[int(p)-1:int(p)+3].max()-(ac[int(p/2)-1:int(p/2)+3].max()*.9 if p/2>8 else 0)
    return max(sc,key=sc.get)
def onset(x,pre=.004):
    e=np.abs(x).max(1);t=e.max()*.02;i=int(np.argmax(e>t));x=x[max(0,i-int(pre*R)):].copy();k=int(.0015*R);x[:k]*=np.linspace(0,1,k)[:,None];return x
def loop(x,a=.35,b=.86,cf=.35,solo=False):
    k=int(cf*R);W=int(.25*R);e=np.sqrt(g.fftconvolve((x**2).mean(1),np.ones(W)/W,'same').clip(1e-14));ref=np.median(e[int(len(x)*.15):int(len(x)*.6)]);ok=np.where(e>ref*.4)[0];end=ok[-1] if len(ok) else len(x)
    n=min(len(x),int(end));A,B=int(max(n*.3,min(n*.45,.8*R))),int(n*.93)-W//2
    # hold the level steady through the loop, easing in before it
    tgt=np.median(e[A:B]);gn=(tgt/e.clip(tgt*.15))**.9;m=np.ones(len(x));r0=max(0,A-k-int(.5*R));m[r0:A-k]=np.linspace(0,1,max(1,A-k-r0)) if A-k>r0 else 1;m[:r0]=0;x=x*(gn**m)[:,None]
    if B-A<k*2 or A<k:return x,None
    if solo:   # slide the end so the waves line up
        m=x.mean(1);ref=m[A-2048:A+2048];w=m[B-6144:B+6144];c=g.correlate(w,ref,'valid')/np.sqrt(g.fftconvolve(w**2,np.ones(4096),'valid')*(ref**2).sum()+1e-12);B=B-6144+int(c.argmax())+2048
    t=np.linspace(0,1,k)[:,None];eq=np.sqrt if not solo else (lambda v:v);y=x[:B].copy();y[B-k:B]=x[B-k:B]*eq(1-t)+x[A-k:A]*eq(t);return y,(A,B-1)
def job(a):
    f,out,p=a;x=onset(load(f))
    if p.get('hp'):x=g.sosfilt(g.butter(2,p['hp'],'high',fs=R,output='sos'),x,axis=0)
    c=0
    if p.get('note') is not None and p.get('tune',True):
        w,c=f0(x,440*2**((p['note']-69)/12));c=int(c) if abs(c)<=p.get('maxtune',45) else 0
    lp=None
    if p.get('len'):x=x[:int(p['len']*R)]
    if p.get('loop'):x,lp=loop(x,solo=p.get('solo',False),cf=p.get('cf',.35))
    if lp is None:
        q=np.abs(x).max(1);z=np.where(q>q.max()*10**(-62/20))[0];x=x[:z[-1]+1 if len(z) else len(x)];fd=min(len(x)//3,int(p.get('fade',.35)*R));x[-fd:]*=(np.cos(np.linspace(0,np.pi/2,fd))**2)[:,None]
    s=x[:int(p.get('win',.8)*R)];rms=np.sqrt((s**2).mean()+1e-12);pk=np.abs(x).max();gn=.12/rms;gn=min(gn,.92/pk);x=x*gn
    vol=20*np.log10(.12/(rms*gn));os.makedirs(os.path.dirname(out),exist_ok=True)
    d=np.random.default_rng(1);sf.write(out,x+(d.random(x.shape)-d.random(x.shape))/32768,R,subtype='PCM_16',format='FLAC');return out,c,lp,vol
def zones(ns,lo,hi):
    ns=sorted(set(ns));z={}
    for i,n in enumerate(ns):z[n]=(lo if i==0 else (ns[i-1]+n)//2+1,hi if i==len(ns)-1 else (n+ns[i+1])//2)
    return z
def ticks(f):
    m=load(f).mean(1);m=m/np.abs(m).max();d=np.abs(np.diff(m,2));l=np.sqrt(np.convolve(d**2,np.ones(1024)/1024,'same'));return ((d>13*l)&(d>4e-3)).any()
def make(group,name,items,lo,hi,rel=.4,att=0,vt=85,extra='',vol=0,**p):
    """items: (file, named note, layer, rr[, part])"""
    if p.pop('noticks',False):
        good=[i for i in items if not ticks(i[0])];print('  dropped',len(items)-len(good),'takes with ticks');items=good
    items=[tuple(i)+(0,) if len(i)==4 else i for i in items];parts=sorted({i[4] for i in items});todo=[];reg=[]
    for part in parts:
        it=[i for i in items if i[4]==part];o=p.pop('oct',None) if 'oct' in p and not isinstance(p['oct'],dict) else (p['oct'].get(part) if 'oct' in p else None);o=octave(it) if o is None else o
        L=sorted({i[2] for i in it});kl,kh=(lo,hi) if not p.get('ranges') else p['ranges'][part]
        for li,l in enumerate(L):
            t=[i for i in it if i[2]==l];z=zones([i[1]+o for i in t],kl,kh);vl=1 if li==0 else int(127*(li/len(L))**.8)+1;vh=127 if li==len(L)-1 else int(127*((li+1)/len(L))**.8)
            rrs={}
            for i in t:rrs.setdefault(i[1],[]).append(i)
            for n,q in rrs.items():
                q.sort(key=lambda i:i[3])
                for ri,i in enumerate(q):
                    fn=f"{name}/{part or ''}{n+o:03d}_{li+1}_{ri+1}.flac";todo.append((i[0],OUT+group+'/Samples/'+fn,{**{k:v for k,v in p.items() if k not in('ranges','oct')},'note':n+o}));reg.append((fn,n+o,*z[n+o],vl,vh,ri,len(q)))
        print(name,'part',part,'octave shift',o,'layers',len(L),'roots',len({i[1] for i in it}))
    with PP(2) as e:res=list(e.map(job,todo,chunksize=4))
    s=f"// {name} - part of Candilix Session. Samples: see Credits.txt\n<control>\ndefault_path=Samples/\nset_cc72=0\nset_cc73=0\n<global>\nampeg_attack={att}\nampeg_attack_oncc73=3\nampeg_release={rel}\nampeg_release_oncc72=5\namp_veltrack={vt}\n{extra}\n"
    for (fn,n,a,b,vl,vh,ri,rc),(o,c,lp,v) in zip(reg,res):
        s+=f"<region> sample={fn} lokey={a} hikey={b} pitch_keycenter={n} lovel={vl} hivel={vh} tune={-c} volume={v+vol:.1f}"+(f" seq_length={rc} seq_position={ri+1}" if rc>1 else '')+(f" loop_mode=loop_continuous loop_start={lp[0]} loop_end={lp[1]}" if lp else ' loop_mode=no_loop')+"\n"
    os.makedirs(OUT+group,exist_ok=True);open(OUT+group+'/'+name+'.sfz','w').write(s)
    c=[r[1] for r in res];print(f"   {name}: {len(res)} files {sum(os.path.getsize(r[0]) for r in res)/1e6:.1f} MB, tuning {min(c)}..{max(c)} cents, loops {sum(r[2] is not None for r in res)}",flush=True)
G=lambda p:sorted(glob.glob(p))
def pick(pat,rx,layer=lambda m:m[2],rr=lambda m:m[3] if m.lastindex>2 else '1',part=0):
    o=[]
    for f in G(pat):
        m=re.search(rx,os.path.basename(f))
        if m:o.append((f,pcof(m[1]),layer(m),rr(m),part))
    return o
