import numpy as np,soundfile as sf,glob,re,json,subprocess,os
from scipy.signal import resample_poly,butter,sosfilt
SR=44100; rng=np.random.default_rng(3); OUT='/home/claude/sndout'; os.makedirs(OUT,exist_ok=True)
def rd(p):
    x,r=sf.read(p,always_2d=True); x=x.mean(1)
    return resample_poly(x,SR,r) if r!=SR else x
def onset(x,th=.03):
    m=np.abs(x).max(); return max(0,int(np.argmax(np.abs(x)>th*m))-60)
def cut(x,sec,fade=.06,th=.03):
    x=x[onset(x,th):][:int(sec*SR)].copy(); f=min(len(x),int(fade*SR)); x[-f:]*=np.linspace(1,0,f)**2; x[:30]*=np.linspace(0,1,30); return x
def flt(x,k,f): return sosfilt(butter(2,f,k,fs=SR,output='sos'),x)
def mix(*a):
    n=max(len(x) for x,_ in a); y=np.zeros(n)
    for x,g in a: y[:len(x)]+=x*g
    return y
D='karoryfer.unruly-drums/Samples/'
def dr(m,mic,name,v,rr=1): return rd(f'{D}{m}/{mic}/rr{rr}/{name}_vl{v}_rr{rr}.flac')
T=lambda s:np.arange(int(s*SR))/SR
def sweep(f0,f1,tau,s): t=T(s); f=f1+(f0-f1)*np.exp(-t/tau); return np.sin(2*np.pi*np.cumsum(f)/SR)
def nz(s): return rng.uniform(-1,1,int(s*SR))
def metal(s): t=T(s); return sum(np.sign(np.sin(2*np.pi*f*t+i)) for i,f in enumerate((205.3,304.4,369.6,522.7,540,800)))/6
def clap():
    t=T(.45); e=.55*np.exp(-t/.075)*(t>.024)
    for d in (0,.009,.019): e+=np.where(t>=d,np.exp(-(t-d)/.0035),0)
    return flt(flt(nz(.45),'highpass',750),'lowpass',5200)*e
kit={
 'kick':cut(np.tanh(1.5*mix((dr('k20','in','kick_clean',6),1),(dr('k20','oh','kick_clean',6),.8))/.5*.5),.45,.15),
 'snare':cut(mix((dr('s14','top','s14_center',7),1),(dr('s14','btm','s14_center',7),.35),(dr('s14','ohl','s14_center',7),.9)),.45,.2),
 'ghost':cut(mix((dr('s14','top','s14_center',3),1),(dr('s14','btm','s14_center',3),.5),(dr('s14','ohl','s14_center',3),.9)),.25,.12),
 'crack':cut(mix((dr('s13','top','s13_rimshot',5),1),(dr('s13','btm','s13_rimshot',5),.35),(dr('s13','ohl','s13_rimshot',5),.9)),.45,.2),
 'stick':cut(mix((dr('s14','top','s14_sstick',5),1),(dr('s14','ohl','s14_sstick',5),1)),.3,.12),
 'hat':cut(mix((dr('h14','cl','hh_tight_tip',5),1),(dr('h14','ohl','hh_tight_tip',5),.7)),.16,.08),
 'hat2':cut(mix((dr('h14','cl','hh_closed_tip',4,2),1),(dr('h14','ohl','hh_closed_tip',4,2),.7)),.18,.09),
 'open':cut(mix((dr('h14','cl','hh_half_tip',5),1),(dr('h14','ohl','hh_half_tip',5),.8)),.34,.12),
 'foot':cut(mix((dr('h14','cl','hh_footchik',5),1),(dr('h14','ohl','hh_footchik',5),.7)),.2,.1),
 'ride':cut(dr('r20','oh','ride_bow',6),1.1,.7), 'bell':cut(dr('r20','oh','ride_bell',4),1.1,.7), 'crash':cut(dr('c16','oh','cr_edge',4),1.9,1.3),
 'tom':cut(mix((dr('s14','top','s14_tom_clean',5),1),(dr('s14','ohl','s14_tom_clean',5),.8)),.5,.25),
 'low':cut(mix((dr('s22','top','s22_tom_clean',6),1),(dr('s22','ohl','s22_tom_clean',6),.8)),.6,.3),
}
W='VCSL/Idiophones/Struck Idiophones/'; M='VCSL/Membranophones/Struck Membranophones/Conga/'
kit|={'clap':cut(mix((cut(rd(W+'Claps/Clap_rr2.wav'),.4),1),(cut(rd(W+'Claps/Clap_rr4.wav'),.4),.8)),.35,.15),
 'tamb':cut(rd(W+'Tambourine 1/Tamb1_Hit_v2_rr1_Mid.wav'),.3,.15),'shake':cut(rd(W+'Shaker, Small/Mid_ShakerHighFaster_Down_rr1.wav'),.14,.07,.12),
 'conga':cut(rd(M+'Quinto_HitN_v3_rr1_Sum.wav'),.35,.15),'conga2':cut(rd(M+'Tumba_HitN_v3_rr1_Sum.wav'),.45,.2),
 'cowbell':cut(rd(W+'Cowbells/Cowbell1_Hit_v2_rr1_Mid.wav'),.3,.15)}
# drum machine, worked out from scratch
t=T(.42); k9=np.tanh(2.2*sweep(230,49,.022,.42)*np.exp(-t/.16))+.25*flt(nz(.42),'highpass',2500)*np.exp(-t/.003)
t8=T(.95); k8=np.tanh(1.3*sweep(110,46,.018,.95)*np.exp(-t8/.36))
ts=T(.3); s9=.7*sweep(240,178,.02,.3)*np.exp(-ts/.06)+.8*flt(nz(.3),'highpass',1400)*np.exp(-ts/.09)
th=T(.07); to=T(.36); hh=flt(.6*metal(.07)+.7*nz(.07),'highpass',7200)*np.exp(-th/.018); oh=flt(.6*metal(.36)+.7*nz(.36),'highpass',6800)*np.exp(-to/.13)
kit|={'k9':cut(k9,.42),'k8':cut(k8,.95,.3),'s9':cut(s9,.3),'c9':cut(clap(),.45,.15),'h9':cut(hh,.07,.02),'o9':cut(oh,.36,.08),'r9':cut((np.sin(2*np.pi*1700*th)+.6*np.sin(2*np.pi*520*th))*np.exp(-th/.009),.07,.02)}
NN={n:i for i,n in enumerate(('C','C#','D','D#','E','F','F#','G','G#','A','A#','B'))}|{'DB':1,'EB':3,'GB':6}
def f0(x,g):  # g: rough midi guess; find the true pitch near it in any octave
    y=x[int(.05*SR):int(.05*SR)+16384]; y=y*np.hanning(len(y)); F=np.abs(np.fft.rfft(y,1<<18)); fr=SR/(1<<18); best=None
    for m in np.arange(g-24.6,g+24.6,.04):
        if min((m-g)%12,(g-m)%12)>.7: continue
        f=440*2**((m-69)/12)
        if m>97 or m<22: continue
        H=min(9,int(SR/2.1/f))
        s=1/(H-1)*(sum(np.log(F[int(round(h*f/fr))]+1e-4*F.max()) for h in range(1,H))-.8*sum(np.log(F[int(round((h-.5)*f/fr))]+1e-4*F.max()) for h in range(1,H)))
        if best is None or s>best[0]: best=(s,m)
    return best[1]
def inst(files,sec,sm=1): 
    r=[]
    for p in files:
        b=os.path.basename(p); m=re.search(r'(?:^|_)([A-Ga-g][#b]?)(\d)',b.replace('v',' v')); g=NN[m[1].upper()]+12*(int(m[2])+1); g=int(b[2:5]) if b[:2]=='A_' else g; x=cut(rd(p),sec,.35,.02); r.append((float(g) if b[:2]=='A_' else f0(x,g),x,g,b))
    return sorted(r,key=lambda z:z[0])
def near(r,want):  # one recording near each wanted note
    o=[]
    for w in want:
        z=min(r,key=lambda z:abs(z[0]-w))
        if not any(z is q for q in o): o.append(z)
    return o
G=glob.glob; want=range(48,85,4)
I={'piano':near(inst(G('upright-piano-KW/samples/*vH.flac')+G('upright-piano-KW/samples/[AC]4vL.flac'),1.9),range(48,82,3)),
 'ep':near(inst(G('jlearman.jRhodes3d/jRhodes3d-mono/*_4.flac'),1.9),want),
 'guitar':near(inst(G('karoryfer.emilyguitar/notes/*mf_rr1.wav'),1.2),want),
 'strings':near(inst(G('VSCO-2-CE/Strings/Violin Section/susVib/*.wav'),1.9),want),
 'horns':near(inst(G('VSCO-2-CE/Brass/Trumpet/stac/*.wav')+G('VSCO-2-CE/Brass/Tenor Trombone/stac/*.wav'),.8),want),
 'clav':near(inst(G('VCSL/Electrophones/TX81Z/Clavisynth/*.wav'),.8),want),
 'bass':near(inst(G('karoryfer.growlybass/sustain/*_f_rr1.wav'),1.3),range(28,56,4))}
man={}
def sprite(name,items,rate):
    y=[np.zeros(int(.3*SR))]; y[0][int(.1*SR)]=.95; y[0][int(.1*SR)+1]=-.95; pos=.3; L=[]
    for key,x in items:
        x=x/np.abs(x).max()*.9; y+=[x,np.zeros(int(.12*SR))]; L.append([key,round(pos,4),round(len(x)/SR,3)]); pos+=len(x)/SR+.12; 
    y=np.concatenate(y); sf.write('/tmp/s.wav',y,SR); subprocess.run(['ffmpeg','-y','-loglevel','error','-i','/tmp/s.wav','-c:a','libmp3lame','-b:a',rate,f'{OUT}/{name}-1.mp3'],check=True)
    man[name]=L; print(name,os.path.getsize(f'{OUT}/{name}-1.mp3')//1000,'KB')
sprite('drums',list(kit.items()),'128k')
for n,r in I.items(): print(n,[(round(m,2),g) for m,_,g,_ in r]); sprite(n,[(round(m,2),x/np.sqrt(np.mean(x[:int(.3*SR)]**2))) for m,x,_,_ in r],'96k')
json.dump(man,open(f'{OUT}/man.json','w'),separators=(',',':')); print(len(json.dumps(man)))
