# Real instruments for the Try it page, in stereo, plus a drawbar organ and a clavinet worked out from scratch.
import numpy as np,soundfile as sf,glob,re,json,subprocess,os
from scipy.signal import resample_poly,butter,sosfilt,resample
s0=open('build.py').read(); a=s0.index('NN={'); b=s0.index('def inst('); SR=44100
exec(s0[a:b]); OUT='/home/claude/sndout'; G=glob.glob; rng=np.random.default_rng(5)
def rds(p):
    x,r=sf.read(p,always_2d=True); x=np.repeat(x,2,1) if x.shape[1]==1 else x[:,:2]
    return resample_poly(x,SR,r,axis=0) if r!=SR else x
def ons(x,th): m=np.abs(x).max(1); return max(0,int(np.argmax(m>th*m.max()))-80)
def cut(x,sec,fade,th=.03,skip=0,fin=.0015):
    x=x[ons(x,th)+int(skip*SR):][:int(sec*SR)].copy(); f=min(len(x),int(fade*SR)); x[-f:]*=(np.linspace(1,0,f)**1.6)[:,None]; i=max(8,int(fin*SR)); x[:i]*=np.linspace(0,1,i)[:,None]; return x
def fl(x,k,f,o=2): return sosfilt(butter(o,f,k,fs=SR,output='sos'),x,axis=0)
NN['BB']=10
def guess(p):
    b=os.path.basename(p); m=re.search(r'(?:^|_)([A-Ga-g][#b]?)(\d)(?=_|v|-|\.)',b); return NN[m[1].upper()]+12*(int(m[2])+1)
cache={}
def load(files):
    r=[]
    for p in files:
        x=rds(p); x=x[ons(x,.02):][:int(7*SR)]; g=int(re.search(r'_0?(\d{2,3})_',os.path.basename(p))[1]) if 'jRhodes' in p or 'SteelDrum_' in p else None
        g0=g if g else guess(p); r.append((float(g) if g else f0(x.mean(1),g0),x,p,g0))
    off=np.median([round((z[0]-z[3])/12)*12 for z in r]); return sorted([(z[3]+off+((z[0]-z[3]+6)%12-6),z[1],z[2]) for z in r],key=lambda z:z[0])
def move(x,semi):  # change pitch by resampling
    r=2**(semi/12); n=len(x); i=np.arange(int(n/r)-2)*r; j=i.astype(int); f=(i-j)[:,None]; return x[j]*(1-f)+x[np.minimum(j+1,n-1)]*f
def voice(r,want,lim=4.6):
    z=min(r,key=lambda z:abs(z[0]-want)); return None if abs(z[0]-want)>lim else move(z[1],want-z[0])
def rms(x,a=.05,b=.6): return np.sqrt(np.mean(x[int(a*SR):int(b*SR)]**2))+1e-9
def pan(x,p): m=x.copy(); m[:,0]*=min(1,1-p); m[:,1]*=min(1,1+p); return m
def blend(parts,sec,fade,skip=0,fin=.0015):
    ys=[]
    for x,g,p,d in parts:
        if x is None: continue
        x=cut(x,sec,fade,.05,skip,fin); x=pan(x/rms(x)*g,p); ys.append(np.vstack([np.zeros((int(d*SR),2)),x]))
    n=max(map(len,ys)); y=np.zeros((n,2))
    for x in ys: y[:len(x)]+=x
    return y
man=json.load(open(f'{OUT}/man.json')); man={'drums':man['drums']}
def sprite(name,items,rate='128k',ver=2):
    y=[np.zeros((int(.3*SR),2))]; y[0][int(.1*SR)]=.95; y[0][int(.1*SR)+1]=-.95; pos=.3; L=[]
    lv=np.median([rms(x) for _,x in items]); pk=max(np.abs(x/ (rms(x)**.75*lv**.25)).max() for _,x in items)
    for k,x in items: x=x/(rms(x)**.75*lv**.25)/pk*.93; y+=[x,np.zeros((int(.12*SR),2))]; L.append([round(float(k),2),round(pos,4),round(len(x)/SR,3)]); pos+=len(x)/SR+.12
    sf.write('/tmp/s.wav',np.vstack(y),SR); subprocess.run(['ffmpeg','-y','-loglevel','error','-i','/tmp/s.wav','-c:a','libmp3lame','-joint_stereo','1','-b:a',rate,f'{OUT}/{name}-{ver}.mp3'],check=True); man[name]=L; print(name,len(items),os.path.getsize(f'{OUT}/{name}-{ver}.mp3')//1000,'KB',flush=True)
def direct(r,want,sec,fade,f=lambda x:x):
    o=[]; seen=set()
    for w in want:
        z=min(r,key=lambda z:abs(z[0]-w))
        if z[2] in seen: continue
        seen.add(z[2]); print('  %.2f %s'%(z[0],os.path.basename(z[2])),end=''); o.append((z[0],f(cut(z[1],sec,fade))))
    print(); return o
if __name__=='__main__':
    P=load(G('VCSL/Chordophones/Zithers/Grand Piano, Steinway B/Sus/*')); sprite('piano',direct(P,range(46,86,4),4.2,1.6),'144k')
    sprite('ep',direct(load(G('jlearman.jRhodes3d/jRhodes3d-st/*')),range(45,88,4),3.6,1.4))
    amp=lambda x: fl(fl(np.tanh(x/np.abs(x).max()*1.6)/1.2,'highpass',95),'lowpass',5200)
    sprite('guitar',direct(load(G('karoryfer.shinyguitar/Samples/electric/*_2.wav')),range(45,86,3),2.4,1.0,amp),'112k')
    sprite('pan',direct(load(G('jSteelDrum2/flac/*')),range(60,84,2),1.7,.6))
    sprite('upright',direct([z for z in load(G('dsmolken.double-bass/pizz/*_fa.wav'))],range(24,56,3),1.6,.5,lambda x:fl(x,'lowpass',4200)),'96k')
    sprite('bass',direct(load(G('karoryfer.growlybass/sustain/*_p_rr1.wav')),range(28,54,4),2.2,.6,lambda x:fl(x,'lowpass',3200)),'96k')
    V=load(G('VSCO-2-CE/Strings/Violin Section/susVib/*')); A=load(G('VSCO-2-CE/Strings/Viola Section/susvib/*')); C=load(G('VSCO-2-CE/Strings/Cello Section/susvib/*'))
    sprite('strings',[(w,blend([(voice(V,w),1,-.35,0),(voice(A,w),.8,.3,.006),(voice(C,w),.7,.15,.01),(voice(V,w+12),.28,-.1,.004)],3.4,1.1,.05,.035)) for w in range(48,86,3)])
    B=load(G('VSCO-2-CE/Brass/Trumpet/sus/*')); Tb=load(G('VSCO-2-CE/Brass/Tenor Trombone/sus/*')); Sx=load(G('VCSL/Aerophones/Reed Aerophones/Tenor Saxophone/Non-Vibrato/*')); Sv=load(G('VCSL/Aerophones/Reed Aerophones/Tenor Saxophone/Vibrato/*'))
    sprite('horns',[(w,blend([(voice(B,w),1,-.25,0),(voice(Tb,w),.75,.3,.004),(voice(Tb,w-12),.4,.2,.006),(voice(Sx,w),.75,.05,.003)],2.0,.5,.015,.008)) for w in range(48,86,3)])
    sprite('sax',direct(Sv+[z for z in Sx if z[0]<Sv[0][0]-1],range(46,82,3),2.6,.6))
    # drawbar organ through a turning speaker
    def organ(n,sec=2.6):
        t=np.arange(int(sec*SR))/SR; f=440*2**((n-69)/12); y=np.zeros((len(t),2)); hr,dr=6.7,5.6; ph=2*np.pi*hr*t+rng.uniform(0,6); pd=2*np.pi*dr*t
        for m,a in ((.5,.8),(1.5,.72),(1,1.),(2,.5),(3,.34),(4,.22),(6,.08),(8,.10)):
            q=f*m
            if q>9000: continue
            hi=np.clip((np.log2(q/500)+.7)/1.4,0,1); r=rng.uniform(0,6)
            for c,o in ((0,0),(1,np.pi*.62)):
                horn=(1+.34*np.cos(ph+o))*np.sin(2*np.pi*q*(t+.00042*np.sin(ph+o))+r); drum=(1+.16*np.cos(pd+o))*np.sin(2*np.pi*q*(t+.00012*np.sin(pd+o))+r); y[:,c]+=a*(hi*horn+(1-hi)*drum)
        clk=fl(rng.normal(0,1,(len(t),2))*np.exp(-t/.0035)[:,None],'bandpass',[900,4200])*.35; y=y/2.6+clk; y=np.tanh(1.5*y+.12)-np.tanh(.12); y=fl(fl(y,'lowpass',5600),'highpass',70); e=int(.12*SR); y[-e:]*=np.linspace(1,0,e)[:,None]; y[:120]*=np.linspace(0,1,120)[:,None]; return y
    sprite('organ',[(n,organ(n)) for n in range(48,86,4)])
    # clavinet: a plucked string over two pickups
    from numba import njit
    @njit
    def ks(ex,L,N,loss,s):
        y=np.zeros(N); d=int(L); fr=L-d
        for i in range(N):
            v=ex[i] if i<len(ex) else 0.
            if i>d+2: a=(1-fr)*y[i-d]+fr*y[i-d-1]; b=(1-fr)*y[i-d-1]+fr*y[i-d-2]; v+=loss*((1-s)*a+s*b)
            y[i]=v
        return y
    def clavi(n,sec=1.4):
        f=440*2**((n-69)/12); sr=SR*2; N=int(sec*sr); L=sr/f-.28; ex=np.zeros(int(sr/f)); m=max(6,int(sr*.00035)); ex[:m]=np.hanning(m); ex+=rng.normal(0,.05,len(ex)); y=ks(ex,L,N,.5**(1/(f*.33*(60/n)**1.2)),.28)
        a,b=int(sr/f*.13),int(sr/f*.31); z=y.copy(); z[a:]-=.9*y[:-a]; q=y.copy(); q[b:]-=.8*y[:-b]; z=resample_poly(z+.55*q,1,2); z=z/np.abs(z).max(); z=np.tanh(2.0*z); z=fl(fl(z,'highpass',160),'lowpass',6500); z=z+.7*fl(z,'bandpass',[900,2400]); e=int(.3*SR); z[-e:]*=np.linspace(1,0,e); return np.repeat(z[:,None],2,1)
    ck=[(n,clavi(n)) for n in range(48,86,4)]; print('clav pitch',[(n,round(float(f0(x.mean(1),n)),2)) for n,x in ck]); sprite('clav',[(f0(x.mean(1),n),x) for n,x in ck],'112k')
    json.dump(man,open(f'{OUT}/man2.json','w'),separators=(',',':'))
