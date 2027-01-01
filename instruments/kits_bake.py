import sys;sys.path.insert(0,'/home/claude/kit');from kits import *;from concurrent.futures import ProcessPoolExecutor as PP
REF=-8.0
def rd(r,f):
    x,s=sf.read(S+r+'/'+f,always_2d=True,dtype='float64');x=np.repeat(x,2,1) if x.shape[1]==1 else x[:,:2]
    return sg.resample_poly(x,147,160) if s==48000 else x
def lev(x): # how loud the hit feels: its loudest 0.2 s, weighted
    y=x[:int(.4*R)];y=np.vstack([y,np.zeros((max(0,int(.4*R)-len(y)),2))]);return max(lufs(sg.resample_poly(y[i:i+int(.2*R)],160,147)) for i in(0,int(.02*R)))
lo=sg.butter(2,350,fs=R,output='sos');hp=sg.butter(2,26,'high',fs=R,output='sos')
def hit(a):
    r,mix,files,sec,sign,out=a;xs=[]
    for m in mix:
        x=rd(r,files[m])
        if m=='ohl': x=x*[1,.25]
        if m=='ohr': x=x*[.25,1]
        xs.append(x)
    n=min(map(len,xs));y=sum(x[:n]*mix[m]*sign[m] for x,m in zip(xs,mix));y=sg.sosfilt(hp,y,axis=0);e=np.abs(y).max(1);i=max(0,int(np.argmax(e>e.max()*.06))-int(.0012*R),int(np.argmax(e>e.max()*.3))-int(.004*R));y=y[i:i+int(sec*R)].copy();k=int(.0006*R);y[:k]*=np.linspace(0,1,k)[:,None]
    q=np.sqrt(np.convolve((y**2).mean(1),np.ones(441)/441,'same'));z=np.where(q>q.max()*10**(-58/20))[0][-1]+1;y=y[:min(len(y),z+200)];f=int(min(len(y)*.45,.8*R if sec>3 else .25*R));y[-f:]*=(np.cos(np.linspace(0,np.pi/2,f))**2)[:,None]
    pk=np.abs(y).max();y*=.9/pk
    if True: # a studio-style peak limiter: turns the first few milliseconds down smoothly, no clipping
        w=int(.0015*R);from_=np.lib.stride_tricks.sliding_window_view(np.pad(np.abs(y).max(1),(w,w)),2*w+1).max(1);g=np.minimum(1,(.46/from_.clip(1e-9))**.8);rel=np.exp(-1/(.03*R));o=np.empty_like(g);c=1.
        for i,v in enumerate(g): c=v if v<c else 1-(1-c)*rel if 1-(1-c)*rel<v else v;o[i]=c
        o=np.convolve(np.pad(o,(w,w),'edge'),np.hanning(2*w+1)/np.hanning(2*w+1).sum(),'valid');y=y*o[:,None];y*=.9/np.abs(y).max()
    L=lev(y);os.makedirs(os.path.dirname(out),exist_ok=True);d=np.random.default_rng(1);sf.write(out,y+(d.random(y.shape)-d.random(y.shape))/32768,R,subtype='PCM_16',format='FLAC');return L,20*np.log10(pk/.9)
def polarity(src,o,h):
    ref=None;s={}
    for m in src['mix']:
        x=sg.sosfilt(lo,rd(src['r'],o[m][h])[:int(.12*R)].mean(1))
        if ref is None: ref=x;s[m]=1;continue
        n=min(len(x),len(ref));c=sg.correlate(x[:n],ref[:n]);mid=n-1;w=c[mid:mid+int(.012*R)];s[m]=1 if w.max()>=-w.min() else -1     # overheads hear the hit a little later
    if 'oh' in s or 'room' in s or 'mid' in s or 'ohl' in s:
        for m in s:
            if m in('oh','room','mid','ohl','ohr'): s[m]=1 if src['r']!=0 else s[m]
    return s
EXTRA='''<region> sample=Latin Percussion/{f} key={k} {v}'''
def latin(src,key,db):          # the hand percussion that Session already has
    t=open(OUT+'Latin Percussion.sfz').read();o=''
    for l in t.split('\n'):
        if f' key={src} ' in l: vol=float(re.search(r'volume=(\S+)',l)[1]);x,_=sf.read(OUT+'Samples/'+re.search(r'sample=(.*?\.flac)',l)[1],always_2d=True);q=np.abs(x).max(1);on=max(0,int(np.argmax(q>q.max()*.3))-int(.006*R));o+=re.sub(r'volume=\S+',f'volume={vol+db:.1f}'+(f' offset={on} ampeg_attack=.003' if on>200 else ''),l.replace(f' key={src} ',f' key={key} '))+'\n'
    return o
def mirror(t):          # pads 36 to 51 again from C5, where FL Studio's step buttons play
    o=''
    for l in t.split('\n'):
        if m:=re.search(r' key=(\d+) ',l):
            if 36<=int(m[1])<=51: o+=l.replace(f' key={m[1]} ',f' key={int(m[1])+24} ')+'\n'
    return t+o
def kit(name):
    s='';lab={};tot=0;pool=PP();rep=[]
    for n,(label,src,L,N,sec,db,ch) in KITS[name].items():
        o,keys=hits(src);c=choose(keys,L,N);sign=polarity(src,o,c[-1][0]);lab[n]=label;jobs=[];K=len(c)
        for li,q in enumerate(c):
            for ri,h in enumerate(q): jobs.append((li,ri,len(q),(src['r'],src['mix'],{m:o[m][h] for m in src['mix']},sec,sign,OUT+f'Samples/{name}/{n}_{li+1}_{ri+1}.flac')))
        res=list(pool.map(hit,[j[3] for j in jobs]));lm={li:np.mean([r[0]+0 for j,r in zip(jobs,res) if j[0]==li]) for li in range(K)}
        nat=[np.mean([r[0]+r[1] for j,r in zip(jobs,res) if j[0]==li]) for li in range(K)]
        for (li,ri,rr,_),(l,g) in zip(jobs,res):
            own=l+g-nat[li];vol=REF+db-l+max(-1.5,min(1.5,own*.5));a=1 if li==0 else int(127*(li/K)**.85)+1;b=127 if li==K-1 else int(127*((li+1)/K)**.85);s+=f"<region> sample={name}/{n}_{li+1}_{ri+1}.flac key={n} lovel={a} hivel={b} volume={vol:.1f} seq_length={rr} seq_position={ri+1}"+(f" group={ch} off_by=1 off_mode=time off_time=.02" if ch==2 else f" group=1" if ch==1 else '')+"\n"
        rep.append(f"{n} {label}: natural range {nat[0]:.0f}..{nat[-1]:.0f}{' FLIP '+str([m for m in sign if sign[m]<0]) if min(sign.values())<0 else ''}")
    # the levels above are for the kit; the hand percussion is set to sit with it
    for a,k,l in((39,39,'Hand claps'),(36,47,'Low conga'),(38,48,'High conga'),(42,50,'Shaker'),(48,56,'Cowbell')): lab[k]=l;s+=latin(a,k,PERC[k])
    t=f"// {name} - part of Candilix Session. Samples: see Credits.txt\n<control>\ndefault_path=Samples/\n"+''.join(f"label_key{k}={v}\n" for k,v in sorted(lab.items()))+"set_cc72=0\nset_cc73=0\n<global>\nampeg_attack_oncc73=3\nampeg_release=.4\nampeg_release_oncc72=5\namp_veltrack=96\nloop_mode=one_shot\npitch_random=5\n"+mirror(s);open(OUT+name+'.sfz','w').write(t);print('==',name,sum(os.path.getsize(OUT+f'Samples/{name}/'+f) for f in os.listdir(OUT+f'Samples/{name}'))/1e6,'MB');print('\n'.join(rep))
def perc():
    out={}
    for a,k,db in((39,39,-5),(36,47,-7),(38,48,-7),(42,50,-10),(48,56,-9)):
        q=[l for l in open(OUT+'Latin Percussion.sfz').read().split('\n') if f' key={a} ' in l];v=[]
        for l in q: x,_=sf.read(OUT+'Samples/'+re.search(r'sample=(.*?\.flac)',l)[1],always_2d=True);v.append(lev(np.repeat(x,2,1)[:,:2] if x.shape[1]==1 else x)+float(re.search(r'volume=(\S+)',l)[1]))
        out[k]=REF+db-np.mean(v)
    return out
PERC=perc()
if __name__=='__main__':
    for n in sys.argv[1:] or KITS: kit(n)
