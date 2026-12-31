from lib import *; from scipy.signal import butter,sosfilt,fftconvolve,sosfreqz
import sys; only=sys.argv[1:]
R=[]
def T(fx):
    def d(f):
        if only and fx not in only: return
        try: res=f()
        except Exception as e: res=[(False,'CRASH '+repr(e)[:200])]
        for ok,m in res: print(('ok  ' if ok else 'FAIL'),f'{fx:12}',m,flush=True)
    return d
N=SR; v=voice(); nz=lambda d,a=.01:a*rng.standard_normal(int(d*SR))
def gain(fx,f,**k): x=st(sine(f,1.5)); y=run(fx,x,**k); return db(tone(y[N//2:,0],f)/tone(x[N//2:,0],f))
@T('CHANMIX')
def _(): x=st(sine(300),sine(700)); y=run('CHANMIX',x,preset=1); return [(tone(y[:,0],700)>.29 and tone(y[:,0],300)<1e-3,'swap sides swaps')]
@T('DEESSER')
def _():
    t=np.arange(3*SR)/SR; s=sosfilt(butter(4,[5000,8000],'band',fs=SR,output='sos'),nz(3,.5))*((t%1)>.7); b=sine(300,3,.2); y=run('DEESSER',st(b+s)); m=(t%1>.75)&(t%1<.95); h=butter(4,4000,'high',fs=SR,output='sos'); r=db(rms(sosfilt(h,y[:,0])[m])/rms(sosfilt(h,b+s)[m])); return [(r<-6,f'harsh S reduced by {r:.1f} dB'),(abs(db(tone(y[:,0],300)/.2))<.3,f'body changed {db(tone(y[:,0],300)/.2):.2f} dB')]
@T('DYNAMICS')
def _():
    a=lambda l,**k:db(tone(run('DYNAMICS',st(sine(1000,2,10**(l/20))),**k)[N:,0],1000)); k=dict(cgain=0,crat=4,cthr=-20,lon=0); r=a(-8,**k); g=a(-60,con=0,gon=1,gthr=-40,lon=0); p=run('DYNAMICS',st(sine(200,2,1.5)),lthr=-3,con=0); return [(abs(r-(-17))<1.2,f'-8 dB in, 4:1 over -20 gives {r:.1f} (theory -17)'),(g<-100,f'gate closes ({g:.0f} dB)'),(db(np.abs(p[N:]).max())<=-2.99,f'limiter ceiling -3: peak {db(np.abs(p[N:]).max()):.2f}')]
@T('MULTIBAND')
def _():
    k={}; 
    for i in '1234': k|={f'r{i}':1,f'g{i}':0}
    fl=[gain('MULTIBAND',f,lim=0,**k) for f in (50,120,400,1200,3000,6000,12000)]; q=dict(k); q|={'t1':-40,'r1':10}; lo=gain('MULTIBAND',50,lim=0,**q); hi=gain('MULTIBAND',3000,lim=0,**q); return [(max(map(abs,fl))<.3,f'flat when off, worst {max(map(abs,fl)):.2f} dB'),(lo<-15 and abs(hi)<.3,f'low band squeezed {lo:.1f} dB, 3 kHz {hi:.2f}')]
@T('LEVELER')
def _():
    q=v[:3*SR]; x=np.concatenate([q*.6,q*.06,q*.3,q*.06]); y=run('LEVELER',st(x),amount=100,boost=32,gate=-62)[:,0]; L=len(q); a=[db(rms(x[i*L+SR//2:(i+1)*L])) for i in range(4)]; b=[db(rms(y[i*L+SR//2:(i+1)*L])) for i in range(4)]; return [(np.ptp(b)<np.ptp(a)*.35,f'loud to quiet gap {np.ptp(a):.1f} -> {np.ptp(b):.1f} dB')]
@T('TUBECOMP')
def _():
    x=st(sine(200,2,.5)); y=run('TUBECOMP',x,drive=80); a=run('TUBECOMP',x,drive=0); th=lambda y:100*np.sqrt(sum(tone(y[N:,0],200*k)**2 for k in range(2,8)))/tone(y[N:,0],200); return [(th(y)>1 and th(a)<.3,f'warmth: distortion {th(a):.2f}% -> {th(y):.2f}%')]
def imp(fx,**k): x=np.zeros((3*SR,2)); x[100]=.5; return run(fx,x,**k)
@T('ANALOGDELAY')
def _():
    o=[]; 
    for m in (0,1,2): y=imp('ANALOGDELAY',mode=m,time=300,fb=50,wet=100,dry=0,spread=0)[:,0]; e=np.array([np.abs(y[100+int(.3*SR*k)-900:100+int(.3*SR*k)+900]).max() for k in (1,2,3,4)]); p=np.abs(y[:20000]).argmax(); o.append((abs(p-100-.3*SR)<400 and all(np.diff(e)<0) and e[1]>e[0]*.15,f'mode {m}: first echo {1000*(p-100)/SR:.0f} ms, repeats '+' '.join(f'{db(x):.0f}' for x in e)))
    y=run('ANALOGDELAY',np.concatenate([st(v),np.zeros((8*SR,2))]),fb=110,trash=100,wet=100); o.append((np.abs(y).max()<4,f'runaway stays bounded: {np.abs(y).max():.2f}')); return o
@T('ECHO')
def _(): y=imp('ECHO',tl=250,fl=50,el=100,lo=20,hi=20000); p=[np.abs(y[100+12000*k-20:100+12000*k+20,0]).max() for k in (1,2,3)]; z=imp('ECHO',tl=250,bounce=1,fl=50,el=100); return [(abs(p[1]/p[0]-.5)<.06,f'repeats fall by {db(p[1]/p[0]):.1f} dB (theory -6)'),(np.abs(z[12080:12200,0]).max()>5*np.abs(z[12080:12200,1]).max(),'ping-pong starts on one side')]
@T('PARAEQ')
def _(): return [(abs(gain('PARAEQ',1200,g3=6)-6)<.1,f'+6 dB bell gives {gain("PARAEQ",1200,g3=6):.2f}'),(gain('PARAEQ',20,hps=3,hpf=80)<-90,f'48 dB low cut, two octaves down: {gain("PARAEQ",20,hps=3,hpf=80):.0f} dB'),(abs(gain('PARAEQ',1000))<.01,'flat when flat')]
@T('SCIFILTER')
def _():
    o=[]; 
    for t,n in enumerate(('Butterworth','Bessel','Chebyshev 1','Chebyshev 2','Elliptic')): c=gain('SCIFILTER',300,type=t),gain('SCIFILTER',4000,type=t); o.append((c[0]>-3 and c[1]<-25,f'{n} low pass 1 kHz: 300 Hz {c[0]:.1f}, 4 kHz {c[1]:.0f} dB'))
    b=[gain('SCIFILTER',f,preset=4) for f in (30,50,80)]; o.append((b[1]<-40 and b[0]>-3 and b[2]>-3,f'mains band stop {b[0]:.1f}/{b[1]:.0f}/{b[2]:.1f}')); r=max(np.abs(run('SCIFILTER',st(nz(1,.1)),type=t,mode=m,order=12)).max() for t in range(5) for m in range(4)); o.append((r<3,f'stable at order 12, peak {r:.2f}')); return o
@T('CHORUS')
def _():
    o=[]
    for p in range(5): y=run('CHORUS',st(v),preset=p); sp=np.abs(np.fft.rfft(run('CHORUS',st(sine(1000,4)),preset=p)[:,0]*np.hanning(4*SR))); pk=sp[3950:4050].argmax(); side=db(np.sqrt((sp[3900:4100]**2).sum()-(sp[3997:4004]**2).sum())/sp.max()); o.append((side>-40 and abs(db(rms(y)/rms(v)))<5,f'preset {p}: movement {side:.0f} dB, level {db(rms(y)/rms(v)):+.1f}'))
    return o
@T('PHASER')
def _(): x=st(nz(4,.1)); y=run('PHASER',x); from scipy.signal import stft; f,t,A=stft(x[:,0],SR,nperseg=1024); _,_,B=stft(y[:,0],SR,nperseg=1024); g=20*np.log10(np.abs(B[5:80])+1e-9)-20*np.log10(np.abs(A[5:80])+1e-9); q=np.array([g[:,i:i+12].mean(1) for i in range(0,g.shape[1]-12,12)]); return [(q.min()<-8 and np.ptp(q,axis=0).max()>8,f'moving notches down to {q.min():.0f} dB')]
@T('DENOISE')
def _():
    o=[]; L=len(v); n=sosfilt(butter(1,3000,fs=SR,output='sos'),nz(L/SR,.03))[:L]; x=v+n; w=int(.8*SR); gap=np.abs(fftconvolve(np.abs(v),np.ones(2400)/2400,'same'))<.002
    for m in (0,1): y=run('DENOISE',st(x),mode=m,amt=80)[:,0]; q=gap.copy(); q[:w*2]=0; r=db(rms(y[q])/rms(x[q])); s0,s1=snr(v[w:],x[w:]),snr(v[w:],y[w:]); o.append((r<-8 and s1>s0-1,f'{"speech" if m else "music"} mode: noise {r:.1f} dB, voice-to-noise {s0:.1f} -> {s1:.1f} dB'))
    y=run('DENOISE',st(x),mode=1,sr=44100); o.append((rms(y)>.02,'speech mode at 44.1 kHz works')); d=run('DENOISE',st(v),mode=1,amt=0)[:,0]; o.append((snr(v[w:-9000],d[w:-9000])>40,f'amount 0 leaves it alone ({snr(v[w:-9000],d[w:-9000]):.0f} dB)')); return o
@T('DEREVERB')
def _():
    L=int(.8*SR); h=rng.standard_normal(L)*np.exp(-6.9*np.arange(L)/SR/.8); h[0]=0; h[:int(.004*SR)]=0; h/=np.sqrt((h**2).sum()); x=v+.7*fftconvolve(v,h)[:len(v)]; y=run('DEREVERB',st(x),t60=.8,amt=80)[:,0]; e=lambda z:fftconvolve(np.abs(z),np.ones(1200)/1200,'same'); q=(e(v)<.004)&(e(x)>.004); r=db(rms(y[q])/rms(x[q])); w=e(v)>.05; k=db(rms(y[w])/rms(x[w])); return [(r<-6 and k>-4,f'echo tails {r:.1f} dB, voice {k:.1f} dB')]
@T('DEHUM')
def _(): h=sum(sine(50*k,len(v)/SR+1,.05/k)[:len(v)] for k in range(1,7)); y=run('DEHUM',st(v+h))[:,0]; c=run('DEHUM',st(v))[:,0]; q=[db(tone((y-c)[SR:],50*k)/(.05/k)) for k in range(1,7)]; return [(max(q)<-20,'hum removed: '+' '.join(f'{a:.0f}' for a in q)+' dB'),(snr(v,c)>12,f'clean voice barely touched ({snr(v,c):.0f} dB)')]
@T('DECLICK')
def _():
    x=v.copy(); at=rng.integers(5000,len(v)-5000,60); 
    for a in at: x[a:a+int(rng.integers(1,12))]+=rng.choice([-1,1])*rng.uniform(.2,.7)
    y=run('DECLICK',st(x),sens=55)[:,0]; c=run('DECLICK',st(v),sens=55)[:,0]; s=slice(3000,-6000); return [(snr(v[s],y[s])>snr(v[s],x[s])+10,f'60 clicks: quality {snr(v[s],x[s]):.1f} -> {snr(v[s],y[s]):.1f} dB'),(snr(v[s],c[s])>25,f'clean voice kept ({snr(v[s],c[s]):.0f} dB)')]
@T('DECLIP')
def _():
    o=[]; m=(sine(110,4,.4)+sine(277,4,.3)+sine(660,4,.2)); 
    for n,z in (('music',m),('voice',v)): q=.5 if n=='music' else .3; c=np.clip(z,-q,q); y=run('DECLIP',st(c),gain=0)[:,0]; s=slice(6000,-6000); o.append((snr(z[s],y[s])>snr(z[s],c[s])+4,f'{n}: quality {snr(z[s],c[s]):.1f} -> {snr(z[s],y[s]):.1f} dB'))
    y=run('DECLIP',st(m*.5),gain=0)[:,0]; o.append((snr(m[6000:-6000]*.5,y[6000:-6000])>60,f'unclipped audio untouched ({snr(m[6000:-6000]*.5,y[6000:-6000]):.0f} dB)')); return o
def t60(y,sr=SR): e=np.cumsum((y**2)[::-1])[::-1]; e=10*np.log10(e/e[0]+1e-15); a=np.argmax(e<-5); b=np.argmax(e<-25); return 3*(b-a)/sr
@T('REVERB')
def _():
    o=[]
    for ty in (0,1):
        for d in (.8,2.5): y=imp('REVERB',type=ty,dec=d,dry=0,wet=100,early=0,pre=0); t=t60(y[150:,0]); o.append((.5*d<t<1.5*d,f'{"plate" if ty else "hall"} {d}s measures {t:.2f}s, level {db(rms(y)):.0f}'))
    y=run('REVERB',st(v),wet=25,dry=90); o.append((abs(db(rms(y)/rms(v)))<3,f'default level change {db(rms(y)/rms(v)):+.1f} dB')); return o
@T('CONVOLUTION')
def _():
    o=[]
    for k in range(8): y=run('CONVOLUTION',st(v),ir=k,dry=0,wet=100); l=db(rms(y)/rms(v)); o.append((-14<l<4 and np.abs(y).max()<2,f'space {k}: level {l:+.1f} dB, peak {np.abs(y).max():.2f}'))
    return o
@T('DISTORTION')
def _():
    o=[]
    for t in range(6): y=run('DISTORTION',st(sine(997,2,.3)),type=t,drive=24,out=0,tone=20000)[N:,0]; th=sum(tone(y,997*k) for k in range(2,9))/tone(y,997); al=max(tone(y,f) for f in (48000-997*41,48000-997*43,48000-997*45)); o.append((th>.05,f'type {t}: dirt {100*th:.0f}%, alias {db(al):.0f} dB, level {db(rms(y)):.0f}'))
    return o
@T('GUITAR')
def _():
    o=[]; g=sum(np.roll(sine(196*2**(s/12),3,.2)*np.exp(-2.5*(np.arange(3*SR)/SR%1)),0) for s in (0,4,7))
    for p in range(6): y=run('GUITAR',st(g),preset=p); o.append((db(rms(y)/rms(g))>-14 and np.abs(y).max()<2.5,f'preset {p}: level {db(rms(y)/rms(g)):+.1f} dB, peak {np.abs(y).max():.2f}'))
    return o
beat=None
def song():
    t=np.arange(8*SR)/SR; b=t%.5; k=np.sin(2*np.pi*(50*b+30*(1-np.exp(-b*30))/6))*np.exp(-b*7); h=sosfilt(butter(2,7000,'high',fs=SR,output='sos'),nz(8,.4))*np.exp(-((t+.25)%.5)*30); p=sum(sine(f,8,.08) for f in (220,277,330,440)); return .22*st(k*1.5+h+p+.6*sine(55,8,.5),k*1.5+h*.7+np.roll(p,300)+.6*sine(55,8,.5))
@T('MASTERING')
def _():
    s=song(); a=[]; o=[]
    run('LOUDNESS',s); l0=run.read[2]
    for p in range(6): y=run('MASTERING',s,preset=p); pk=np.abs(y).max(); run('LOUDNESS',y); a.append(run.read[2]); o.append((pk<=1 and run.read[4]<1,f'preset {p}: {l0:.1f} -> {run.read[2]:.1f} LUFS, true peak {run.read[4]:.2f}'))
    return o
@T('VOCAL')
def _(): y=run('VOCAL',st(v)); f=lambda z,a,b:db(rms(sosfilt(butter(4,[a,b],'band',fs=SR,output='sos'),z))); d=(f(y[:,0],2500,4000)-f(v,2500,4000))-(f(y[:,0],250,450)-f(v,250,450)); return [(3<d<15,f'presence against mud {d:+.1f} dB'),(abs(db(rms(y)/rms(v)))<6,f'level {db(rms(y)/rms(v)):+.1f} dB, peak {np.abs(y).max():.2f}')]
@T('CENTRE')
def _():
    s=song(); L=min(len(v),len(s)); c=v[:L]; a=sine(523,L/SR+1,.1)[:L]; b=nz(L/SR+1,.05)[:L]; x=st(c+a,c+b); k=run('CENTRE',x); aca=run('CENTRE',x,preset=1); P=lambda y,z:np.dot(y,z)/np.dot(z,z); q=slice(8000,-9000); r1=db(abs(P(k[q,0],c[q]))); r2=db(abs(P(k[q,0],a[q]))); r3=db(abs(P(aca[q,0],c[q]))); r4=db(abs(P(aca[q,0],a[q]))); return [(r1<-8 and r2>-3,f'karaoke: vocal {r1:.1f} dB, side sound {r2:.1f}'),(r3>-4 and r4<-8,f'acapella: vocal {r3:.1f} dB, side sound {r4:.1f}')]
@T('EXPANDER')
def _(): x=st(sine(1000),sine(1400)); sd=lambda y:rms(y[:,0]-y[:,1])/rms(y[:,0]+y[:,1]); y=run('EXPANDER',x,width=200); m=run('EXPANDER',st(sine(1000)),width=200); w=run('EXPANDER',st(nz(2,.1)),preset=4); return [(abs(sd(y)/sd(x)-2)<.1,f'200% doubles the sides (x{sd(y)/sd(x):.2f})'),(snr(st(sine(1000)),m)>80,'mono unchanged'),(sd(w)>.1,f'widens mono ({sd(w):.2f})')]
def hz(y): y=y[N:]; n=1<<19; s=np.abs(np.fft.rfft(y*np.hanning(len(y)),n)); return s.argmax()*SR/n
@T('PITCH')
def _():
    o=[]
    for s in (-12,-1,3,7): f=hz(run('PITCH',st(sine(440,4)),semi=s)[:3*SR,0]); w=440*2**(s/12); o.append((abs(1200*np.log2(f/w))<4,f'{s:+} semitones: {f:.1f} Hz (theory {w:.1f})'))
    f=hz(run('PITCH',st(sine(440,4)),hz432=1)[:3*SR,0]); o.append((abs(f-432)<.4,f'432 switch: {f:.2f} Hz')); y=run('PITCH',st(v)); o.append((np.argmax(fftconvolve(y[:,0],v[::-1]))-len(v)+1 in range(-200,200),f'timing off by {np.argmax(fftconvolve(y[:,0],v[::-1]))-len(v)+1} samples')); return o
@T('TUNE')
def _():
    def saw(f,d=4): p=np.cumsum(np.full(int(d*SR),f)/SR)%1; return sosfilt(butter(4,3500,fs=SR,output='sos'),.4*(p-.5))
    o=[]
    for f,w,k in ((452,440,{}),(150,146.83,{}),(277,261.63,dict(scale=1)),(208,220,dict(scale=2,key=9))): y=run('TUNE',st(saw(f)),speed=20,**k)[:3*SR,0]; h=hz(sosfilt(butter(6,f*1.4,fs=SR,output='sos'),y)); o.append((abs(1200*np.log2(h/w))<12,f'{f} Hz sung -> {h:.1f} (note is {w})'))
    return o
@T('DOPPLER')
def _(): y=run('DOPPLER',st(sine(1000,6)),path=1,speed=30,size=60,near=3,lvl=0); a,b=hz(np.r_[np.zeros(N),y[int(.5*SR):int(1.3*SR),0]]),hz(np.r_[np.zeros(N),y[int(2.6*SR):int(3.4*SR),0]]); return [(a>1050 and b<950,f'coming {a:.0f} Hz, going {b:.0f} Hz')]
@T('LOUDNESS')
def _(): x=st(sine(1000,8,10**(-23/20))); run('LOUDNESS',x); return [(abs(run.read[2]+23)<.15,f'EBU test tone -23: reads {run.read[2]:.2f} LUFS')]
