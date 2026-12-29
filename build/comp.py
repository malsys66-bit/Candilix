import cv2,numpy as np,json,sys,os,subprocess
W,H=1600,900; T=50.; FPS=24; FR=1200; N=5; R=10.; S=W
BE=json.load(open('beats.json'))
def rd(n): 
    i=cv2.imread(f'pic/{n}.png'); return cv2.resize(i,(W,H),interpolation=cv2.INTER_AREA)
def key(i):
    f=i.astype(np.float32); b,g,r=f[...,0],f[...,1],f[...,2]; m=np.maximum(b,r); d=g-m
    a=1-np.clip((d-22)/110,0,1); a=cv2.GaussianBlur(a,(0,0),.7); a=np.clip((a-.12)/.80,0,1)
    e=np.clip(cv2.GaussianBlur((a<.97).astype(np.float32),(0,0),4)*2.2,0,1); lim=(m*1.02+2)*(1-e)+(np.minimum(m,(b+r)/2*1.04))*e; f[...,1]=np.minimum(g,lim); return f*a[...,None],a
def align(src,ref,mask=None):
    A=np.eye(2,3,dtype=np.float32); g=lambda x:cv2.GaussianBlur(cv2.cvtColor(x,cv2.COLOR_BGR2GRAY),(0,0),2)
    try: _,A=cv2.findTransformECC(g(ref),g(src),A,cv2.MOTION_AFFINE,(3,80,1e-5),mask,5)
    except cv2.error as e: print('noalign',e)
    return cv2.warpAffine(src,A,(W,H),flags=cv2.INTER_LINEAR|cv2.WARP_INVERSE_MAP,borderMode=cv2.BORDER_REPLICATE)
def morph(a,b,n=9):
    (pa,aa),(pb,ab)=key(a),key(b); g=lambda p,al:cv2.cvtColor(np.clip(p+60*(1-al[...,None]),0,255).astype(np.uint8),cv2.COLOR_BGR2GRAY)
    D=cv2.DISOpticalFlow_create(cv2.DISOPTICAL_FLOW_PRESET_MEDIUM); D.setFinestScale(1)
    fl=cv2.GaussianBlur(D.calc(g(pa,aa),g(pb,ab),None),(0,0),5); fb=cv2.GaussianBlur(D.calc(g(pb,ab),g(pa,aa),None),(0,0),5)
    y,x=np.mgrid[0:H,0:W].astype(np.float32); out=[]
    rm=lambda p,f,s:cv2.remap(p,x+f[...,0]*s,y+f[...,1]*s,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE)
    for k in range(n):
        w=k/(n-1); A=np.dstack(key(a)); B=np.dstack(key(b))
        m=np.clip((w-.5)/.36+.5,0,1); m=m*m*(3-2*m)
        q=rm(A,fb,w)*(1-m)+rm(B,fl,1-w)*m; out.append(q.astype(np.float32))
    return out
def smooth(x): x=np.clip(x,0,1); return x*x*(3-2*x)
def beatpos(k,t):
    b=np.array(sorted(((x-(k*R)+T/2)%T)-T/2 for x in BE[k]['beats'])); tt=((t-k*R+T/2)%T)-T/2
    j=np.searchsorted(b,tt)-1
    if j<0 or j>=len(b)-1: 
        p=60/BE[k]['tempo']; e=b[0] if j<0 else b[-1]; return (0 if j<0 else len(b)-1)+(tt-e)/p
    return j+(tt-b[j])/(b[j+1]-b[j])
def rect(pl,x0,y0,x1,y1):
    g=cv2.cvtColor(pl,cv2.COLOR_BGR2GRAY).astype(float); cx,cy=(x0+x1)//2,(y0+y1)//2; th=22
    def walk(v,s,lim):
        i=v[1]; bad=0
        return None
    row=g[cy-40:cy+40].mean(0); col=g[:,cx-60:cx+60].mean(1)
    a=max([i for i in range(x0-60,x0+60) if row[i]>th]+[x0]); b=min([i for i in range(x1-60,x1+60) if row[i]>th]+[x1]); c=max([i for i in range(y0-40,y0+40) if col[i]>th]+[y0]); d=min([i for i in range(y1-40,y1+40) if col[i]>th]+[y1]); return a+3,c+3,b-3,d-3
PL=[rd('daw-A'),rd('studio-B'),rd('dj-empty'),rd('club-A2'),rd('street-A')]
def findrect(pl):
    g=cv2.GaussianBlur(cv2.cvtColor(pl,cv2.COLOR_BGR2GRAY),(0,0),1.5); m=(g<26).astype(np.uint8); n,l,st_,_=cv2.connectedComponentsWithStats(m); k=l[330,800]; 
    r=(l==k); row=np.where(r[260:400].mean(0)>.9)[0]; col=np.where(r[:,700:900].mean(1)>.9)[0]; return int(row[0])+2,int(col[0])+2,int(row[-1])-2,int(col[-1])-2
DR=findrect(PL[0])
RC=dict(m1=rect(PL[1],388,208,816,448),m2=rect(PL[1],828,208,1244,448),dj=rect(PL[2],312,164,1288,560),led=rect(PL[3],440,228,1164,484),daw=DR)
def ld(p,crop=None):
    i=cv2.imread(p); 
    if crop: x0,y0,x1,y1=crop; i=i[y0:y1,x0:x1]
    return i
DAW=ld('/mnt/user-data/outputs/Candilix Studio/Candilix Studio.png',(372,150,1900,1010)); APX=cv2.imread('/home/claude/brand/web/assets/apex.webp')[0:812,34:1466]
from PIL import Image
APP=np.array(Image.open('/home/claude/www/assets/dj/clean.webp').convert('RGB'))[...,::-1].copy()
def insert(pl,rc,img,gain=1.,glow=.10):
    x0,y0,x1,y1=rc; s=cv2.resize(img,(x1-x0,y1-y0),interpolation=cv2.INTER_AREA).astype(np.float32)*gain
    pl[y0:y1,x0:x1]=pl[y0:y1,x0:x1]*.6+s
yy,xx=np.mgrid[0:220,0:620]; kx=(xx-310)/110; ky=(yy-110)/110; rr=np.hypot(kx,ky); th=np.arctan2(ky,kx)
from PIL import ImageDraw,ImageFont
_l=Image.new('L',(620,220)); _d=ImageDraw.Draw(_l); _d.text((310,178),'Midnight Caravan',font=ImageFont.truetype('/home/claude/brand/src/res/Lato-Bold.ttf',26),fill=255,anchor='mm'); TT=np.asarray(_l).astype(np.float32)/255; _l2=Image.new('L',(620,220)); ImageDraw.Draw(_l2).text((310,203),'DJ Candilix AKA Big Mark',font=ImageFont.truetype('/home/claude/brand/src/res/Lato-Regular.ttf',15),fill=255,anchor='mm'); T2=np.asarray(_l2).astype(np.float32)/255
TC=np.where((T2>TT)[...,None],np.array([235,235,235],np.float32),np.array([36,140,255],np.float32)); TT=np.maximum(TT,T2); FADE=np.clip((160-np.arange(220))/14,.10,1)[:,None,None]
def kal(t,bp):
    p=2*np.pi*t/T*2; a=np.abs(((th+p)*8/np.pi)%2-1); v1=np.sin(rr*7-p*5+3*a); v2=np.sin(a*5+rr*5+p*4); v3=np.sin(rr*12*(.6+.4*a)-p*7); c=np.zeros((*rr.shape,3),np.float32)
    for w,q in((np.clip(v1,0,1),(10,96,255)),(np.clip(v2,0,1)*.8,(130,10,220)),(np.clip(-v1*v2,0,1),(255,70,20)),(np.clip(v3,.6,1)*2-1.2,(150,215,255))): c+=w[...,None]*np.array(q,np.float32)
    c=c*(.6+.45*(1-bp%1))*FADE; return c*(1-TT[...,None])+TT[...,None]*TC
DAWS=[cv2.resize(cv2.imread(f'daw/{n}.png'),(1600,900),interpolation=cv2.INTER_AREA) for n in('mix','roll','arr','ins')]
PH=560
def pg(n):
    i=np.array(Image.open(f'/home/claude/brand/web/assets/{n}.webp').convert('RGB'))[...,::-1]; h,w=i.shape[:2]; k=min(1000/w,PH/h); i=cv2.resize(i,None,fx=k,fy=k,interpolation=cv2.INTER_AREA if k<1 else cv2.INTER_CUBIC); c=np.full((PH,1000,3),(20,18,17),np.uint8); y,x=(PH-i.shape[0])//2,(1000-i.shape[1])//2; c[y:y+i.shape[0],x:x+i.shape[1]]=i; return c
PG=[pg(n) for n in('apex','rack','talkbox','voxsong','dnb-bass','dnb-keys','reggae-bass','reggae-keys','stems','sampler','supersaw','ladder','fm','brass80','keys','hybrid','m100','soundfont')]
# people
gt=morph(rd('daw-B'),align(rd('daw-C'),rd('daw-B')))
st=morph(rd('studio-C'),align(rd('studio-D'),rd('studio-C'))); dj=morph(rd('dj-green1'),align(rd('dj-green2'),rd('dj-green1')))
cb=morph(rd('club-B'),rd('club-C')); mn=morph(rd('street-B'),align(rd('street-C'),rd('street-B')))
cd=np.dstack(key(rd('club-D'))); cd[822:]=0; cp=np.dstack(key(rd('street-D'))); _g=cp[...,:3].mean(2,keepdims=True); _m=np.clip((470-np.arange(H))/90,0,1)[:,None,None]*np.clip((cp[...,0:1]-cp[...,2:3])/12,0,1); cp[...,:3]=cp[...,:3]*(1-_m)+_g*np.array([1.,.97,.95])*_m; cp=cp.astype(np.float32)
def place(out,layer,sc,ox,oy,clip,dy=None,gain=1.):
    # layer (premultiplied BGR+A) scaled by sc, its left/top at ox,oy; clip=(x0,x1) in screen
    M=np.float32([[sc,0,ox],[0,sc,oy]]); x0,x1=max(0,int(clip[0])),min(W,int(np.ceil(clip[1])))
    if x1<=x0: return
    if dy is not None:
        gx,gy=np.meshgrid(np.arange(W,dtype=np.float32),np.arange(H,dtype=np.float32)); layer=cv2.remap(layer,gx,gy+dy,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE)
    q=cv2.warpAffine(layer,M,(W,H),flags=cv2.INTER_LINEAR,borderMode=cv2.BORDER_CONSTANT)[:,x0:x1]
    g=gain if np.isscalar(gain) else np.asarray(gain,np.float32)
    out[:,x0:x1]=out[:,x0:x1]*(1-q[...,3:])+q[...,:3]*g
EX=170                                                      # side walls: the picture's edge folded back and darkened
fall=np.concatenate([np.linspace(.10,.62,EX),np.ones(W),np.linspace(.62,.10,EX)]).astype(np.float32)[None,:,None]
def wall(pl): return cv2.copyMakeBorder(pl,0,0,EX,EX,cv2.BORDER_REFLECT)*fall
rng=np.random.default_rng(3); RAIN=[(rng.uniform(0,W*1.4),rng.uniform(0,H),rng.uniform(.6,1.6)) for _ in range(260)]
gx=np.arange(W,dtype=np.float32)
def bounce(bp,amp,seed,bw=110):
    r=np.random.default_rng(seed); n=W//bw+2; ph=r.uniform(-.12,.12,n); am=r.uniform(.5,1,n); v=np.array([am[i]*amp*abs(np.sin(np.pi*(bp+ph[i]))) for i in range(n)]); 
    d=np.interp(gx,np.arange(n)*bw,v); f=np.linspace(1,.55,H)[:,None]; return (d[None]*f).astype(np.float32)
def pose(seq,bp,sharp=1.): 
    w=.5-.5*np.cos(np.pi*bp); i=w*(len(seq)-1); a=int(i); b=min(a+1,len(seq)-1); f=i-a
    return seq[a] if f<.02 else seq[a]*(1-f)+seq[b]*f
FL=[(255,60,255),(60,120,255),(255,120,60),(60,90,255)]
def cam(t): u=N*t/T; return u-.80*np.sin(2*np.pi*u)/(2*np.pi)
PF=1.15
def frame(t):
    c=cam(t); out=np.zeros((H,W,3),np.float32); sh=(1.6*np.sin(2*np.pi*t*7/T)+.9*np.sin(2*np.pi*t*17/T+1),1.2*np.sin(2*np.pi*t*9/T+2)+.7*np.sin(2*np.pi*t*21/T))
    pil=[]
    for k in range(N):
        d=k-c; d-=N*round(d/N)
        if abs(d)>1.06: continue
        push=.5+.5*np.cos(2*np.pi*d) if abs(d)<.5 else 0; z=1+.045*push; bp=beatpos(k,t); hit=max(0,1-3*(bp%1))
        L_=W/2+PF*(d-.5)*S+sh[0]; R_=W/2+PF*(d+.5)*S+sh[0]; clip=(L_+20,R_-20)
        def org(sc,p,ix=W/2,iy=H*.42,dx=0,dy=0): s=sc*(1+(z-1)*p*p); return s,W/2+d*S*p+sh[0]*p-ix*s+dx,iy*1.0-iy*s+sh[1]*p+dy
        pl=PL[k].astype(np.float32)
        if k==0:
            q=(t+5)%T/2.5; n=int(q)%4; f=min(1,(q%1)*2.5/.35); f=f*f*(3-2*f); w=DAWS[0].shape[1]; m=int(w*f); a=np.hstack([DAWS[(n-1)%4][:,m:],DAWS[n][:,:m]]) if f<1 else DAWS[n].copy()
            if n in(1,2) and f==1: px=int(w*(.27+.70*(q%1))); a[int(a.shape[0]*.10):,px:px+2]=(90,190,255)
            insert(pl,RC['daw'],a,1.0)
        elif k==1:
            q=bp/2; n=int(np.floor(q)); f=min(1,(q%1)*3.2); f=f*f*(3-2*f)
            for r_,o_ in(('m1',0),('m2',1)):
                A_,B_=PG[(2*n-2+o_)%len(PG)],PG[(2*n+o_)%len(PG)]; m=int(PH*f); insert(pl,RC[r_],np.vstack([A_[m:],B_[:m]]) if 0<m<PH else B_,1.0)
        elif k==2:
            a=APP.copy(); a[41:178,:1488]=np.roll(APP[41:178,:1488],-int(1488*2*t/T),1); a[41:178,743:747]=255; insert(pl,RC['dj'],a,.95)
            pl*=1+.10*hit
        elif k==3:
            insert(pl,RC['led'],kal(t,bp),.95); q=FL[int(np.floor(bp))%4]; g=.82+.55*hit; pl=pl*g+np.array(q,np.float32)*.035*(.3+hit)
        w_=wall(pl); s,ox,oy=org(1,1.)
        x0,x1=max(0,int(clip[0])),min(W,int(np.ceil(clip[1])))
        if x1<=x0: continue
        out[:,x0:x1]=cv2.warpAffine(w_,np.float32([[s,0,ox-EX*s],[0,s,oy]]),(W,H),flags=cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE)[:,x0:x1]
        if k==0: s,ox,oy=org(.76,1.07,iy=0); place(out,pose(gt,bp),s,W/2+d*S*1.07+sh[0]-430,900-900*s-2*hit+4,clip,gain=.95)
        if k==1: s,ox,oy=org(1,1.07); place(out,pose(st,bp),s,ox,oy-3*hit,clip)
        if k==2: s,ox,oy=org(1,1.06); place(out,pose(dj,bp),s,ox,oy,clip,gain=1+.06*hit)
        if k==3:
            # light shafts from the truss
            hz=np.zeros((H//4,W//4,3),np.float32)
            for i in range(7):
                a=.42*np.sin(2*np.pi*t*(3+i%3)/T+i*1.3)+(i-3)*.10; x=(W/2+d*S+(i-3)*205)/4; y=62/4; ln=190; wd=.10; col=[(20,110,255),(210,40,255),(255,110,40)][i%3]
                lay=np.zeros_like(hz); cv2.fillPoly(lay,[np.int32([[x,y],[x+ln*np.sin(a-wd),y+ln*np.cos(a-wd)],[x+ln*np.sin(a+wd),y+ln*np.cos(a+wd)]])],col); hz+=lay
            hz=cv2.GaussianBlur(hz,(0,0),3)*np.linspace(1,.05,H//4)[:,None,None]**1.5; hz=cv2.resize(hz,(W,H)); out[:,x0:x1]=255-(255-np.clip(out[:,x0:x1],0,255))*(1-np.clip(hz[:,x0:x1]*(.16+.16*hit)/255,0,1))
            f=np.array(FL[int(np.floor(bp))%4],np.float32)/255
            for sc,p,dy_,sd,gn in((1.0,1.04,-95,5,.42),(1.28,1.08,-190,9,.60)):
                s,ox,oy=org(sc,p,iy=0,dy=dy_); place(out,cd,s,ox+(37 if sd==5 else 0),oy,clip,bounce(bp,17,sd),gain=gn*(.8+.5*hit*f+.3*f))
            s,ox,oy=org(1.22,PF,iy=0,dy=215); place(out,pose(cb,bp),s,ox,oy,clip,bounce(bp,16,2,150),gain=.80+.22*hit)
        if k==4:
            dx=300; s,ox,oy=org(.53,1.05,iy=0); m=pose(mn,bp); ft=792
            rf=m[::-1]; place(out,rf,s,W/2+d*S*1.05+dx-800*s+sh[0],ft-900*s*.02+0,clip,gain=.16)
            place(out,m,s,W/2+d*S*1.05+dx-800*s+sh[0],ft-890*s,clip,gain=.92)
            tt=((t-40+25)%50)-25; xx_=tt*290+330; st_=abs(np.sin(np.pi*tt*1.75)); s,ox,oy=org(.80,PF,iy=0); place(out,cp,s,ox+xx_,900-900*s+18-10*st_,clip,gain=.86)
            r=np.zeros((H,W),np.uint8)
            for a_,b_,v in RAIN:
                y=(b_+v*t*T*0+ v_int(v)*H*t/T)%H; x=(a_+PF*d*S)%(W*1.4); cv2.line(r,(int(x),int(y)),(int(x-3*v),int(y+20*v)),int(70*v),1,cv2.LINE_AA)
            r=cv2.GaussianBlur(r,(0,0),.7).astype(np.float32); out[:,x0:x1]+=r[:,x0:x1,None]*np.array([1.,.95,.85],np.float32)*.55
        pil+=[L_,R_]
    for p in pil:                                           # wall ends between the rooms
        a,b=int(p-24),int(p+24)
        if b<0 or a>=W: continue
        a_,b_=max(0,a),min(W,b); pr=np.linspace(-1,1,b-a)[a_-a:b_-a]; out[:,a_:b_]=np.array([14,13,15],np.float32)*(1-.5*np.abs(pr))[None,:,None]
    f=np.clip(out,0,255)/255
    hi=f*np.clip((f.max(2,keepdims=True)-.72)/.28,0,1); s=cv2.resize(hi,(W//4,H//4),interpolation=cv2.INTER_AREA); b=cv2.GaussianBlur(s,(0,0),4)*.22+cv2.GaussianBlur(s,(0,0),18)*.22; f=1-(1-f)*(1-np.clip(cv2.resize(b,(W,H)),0,1))
    return (np.clip(f*VIG,0,1)*255+.5).astype(np.uint8)
def v_int(v): return int(round(v*55))
vy,vx=np.mgrid[0:H,0:W]; VIG=np.clip(1.04-.22*np.hypot((vx-W/2)/(W/2),(vy-H/2)/(H/2))**2.4,0,1)[...,None].astype(np.float32)
if __name__=='__main__':
    if sys.argv[1]=='t':
        import time
        for a in sys.argv[2:]:
            t0=time.time(); cv2.imwrite(f'q_{a}.jpg',frame(float(a)),[1,92]); print(a,round(time.time()-t0,2))
        print(RC)
    else:
        k=int(sys.argv[1]); a,b=k*FR//2,(k+1)*FR//2; o=f'part{k}.mkv'
        p=subprocess.Popen(f'ffmpeg -y -loglevel error -f rawvideo -pix_fmt bgr24 -s {W}x{H} -r {FPS} -i - -c:v libx264 -preset ultrafast -crf 8 -pix_fmt yuv420p tmp_{o}'.split(),stdin=subprocess.PIPE)
        for i in range(a,b):
            p.stdin.write(frame(i/FPS).tobytes())
            if i%40==0: print(i,flush=True)
        p.stdin.close(); p.wait(); os.rename('tmp_'+o,o)
