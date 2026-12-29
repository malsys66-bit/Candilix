IMG='/home/claude/manual/img/'
# ================= A: the studio
CUR[0]='A'
wood=brick((.16,.07,.03),(.11,.05,.02),(.02,.01,.006),1.2,.5)
shell(mat((.018,.03,.036),.9),mat((.10,.05,.025),.35),mat((.012,.013,.016),.9))
for i in range(-13,14):                       # timber slats
    if abs(i)>5: box(i*.27,4.93,1.95,.11,.1,3.9,mat((.20,.085,.03),.5),.01)
for i in range(3):
    for j in range(2):                        # foam panels
        for q in range(4): box(-1.05+i*1.05+(q%2)*.44-.22,4.9,1.15+j*.96+(q//2)*.44,.4,.14,.4,mat((.03,.04,.055),.95),.05,rot=(0,.0,0))
box(0,3.15,.78,4.3,1.15,.08,mat((.13,.06,.025),.35),.02)          # desk
for s in(-1,1): box(s*2,3.15,.38,.08,1,.76,mat(BLACK,.5))
daw=load('/mnt/user-data/outputs/Candilix Studio/Candilix Studio.png',(372,150,1900,900),(1024,502))
dawi=image(daw,'daw'); apex=image(load('/home/claude/brand/web/assets/apex.webp',(34,0,1466,812),(1024,580)),'apex')
for sx,im,yaw in((-.86,dawi,.2),(.86,apex,-.2)):
    b=box(sx,3.42,1.55,1.62,.05,.95,mat(BLACK,.4),.015,rot=(0,0,yaw)); 
    plane(sx+.028*math.sin(yaw),3.385,1.55,1.55,.88,imgmat(im,2.0),yaw=yaw); box(sx,3.5,.95,.1,.1,.4,mat(BLACK,.4)); box(sx,3.45,.83,.5,.3,.02,mat(BLACK,.4))
def dawup(t):
    a=daw.copy(); x=int(1024*((t/6.5)%1)); a[:,max(0,x-1):x+3]=(255,190,90); a[:,max(0,x-26):max(0,x-1)]=np.minimum(255,a[:,max(0,x-26):max(0,x-1)].astype(int)+34); setimg(dawi,a)
UPD.append(dawup)
cones=[]
for s in(-1,1):                               # monitors speakers
    box(s*1.92,3.35,1.3,.46,.42,.78,mat((.018,.018,.022),.35),.03,rot=(0,0,-s*.25)); 
    for z,r in((1.17,.165),(1.5,.075)):
        c_=cyl(s*1.92-s*.055,3.35-.205,z,r,.05,mat((.05,.05,.055),.3),40,rot=(math.pi/2,0,-s*.25)); cyl(s*1.92-s*.06,3.35-.225,z,r*.45,.05,mat((.9,.25,.02),.4),32,rot=(math.pi/2,0,-s*.25)); cones.append((c_,s))
    box(s*2.02,3.4,.86,.3,.3,.1,mat(BLACK,.8))
# keyboard synth with glowing dials
box(0,2.78,.87,1.75,.36,.10,mat((.02,.021,.027),.4),.015); 
for s in(-1,1): box(s*.89,2.78,.87,.05,.38,.13,mat((.25,.1,.035),.4),.01)
for i in range(29): box(-.8+i*.0572,2.69,.925,.052,.17,.025,mat((.8,.77,.7),.3),.003)
for i in range(29):
    if i%7 in(0,1,3,4,5): box(-.772+i*.0572,2.73,.945,.028,.1,.03,mat(BLACK,.3))
for i in range(12): cyl(-.75+i*.136,2.89,.935,.022,.04,mat((.07,.07,.08),.3),20); cyl(-.75+i*.136,2.89,.957,.008,.004,mat(OR,.4,0,8),12)
leds=[box(-.4+i*.075,2.955,1.0,.05,.012,.03,mat((1,.35,.05),.4,0,3+.01*i)) for i in range(12)]
# producer, seen from behind, seated
arms=[((-.36,.2,1.18),(-.2,.5,1.03)),((.36,.2,1.18),(.22,.5,1.03))]
pm=body(person_limbs(arms,True,.03,.06,1.12),cloth((.035,.05,.075)),'prod')
pz=-.20; pr=put(pm,0,2.12,pz); hd=body([((0,.09,1.655),(0,.072,1.735),.108,.119)],mat((.10,.035,.015),.85),'hair'); hr=put(hd,0,2.12,pz)
ph=phones(None,0,2.12,pz,.088,mat((.02,.02,.022),.3),mat(OR,.4,0,2.5)); G=group([pr,hr]+ph,0,2.12,.5)
UPD.append(lambda t:(setattr(G,'rotation_euler',(.03*math.sin(2*math.pi*t*2),.045*math.sin(2*math.pi*t),0)),setattr(G,'location',Vector((X0['A'],2.12,.5-.02*hop(t))))))
box(0,2.0,.62,.56,.5,.1,mat((.03,.03,.035),.6),.04); box(0,1.80,1.02,.50,.07,.55,mat((.025,.025,.03),.6),.06); cyl(0,2.0,.33,.035,.5,mat((.3,.3,.32),.3,1)); cyl(0,2.0,.06,.32,.05,mat((.1,.1,.1),.4,1))
# shelf of records, plant, lamp, guitar
box(-3.15,4.45,.95,1.15,.5,.05,mat((.2,.09,.035),.4)); box(-3.15,4.45,.45,1.15,.5,.05,mat((.2,.09,.035),.4)); box(-3.15,4.45,1.45,1.15,.5,.05,mat((.2,.09,.035),.4))
for s in(-1,1): box(-3.15+s*.56,4.45,.75,.05,.5,1.5,mat((.2,.09,.035),.4))
pal=[(.7,.12,.03),(.05,.2,.3),(.6,.5,.35),(.02,.02,.03),(.35,.05,.12),(.75,.35,.03),(.1,.25,.15)]
for z in(.66,1.16):
    x=-3.62
    while x<-2.68: w_=random.uniform(.012,.035); box(x,4.38,z,w_,.36,.36,mat(random.choice(pal),.6)); x+=w_+.004
cyl(-3.3,4.4,1.62,.13,.26,mat((.6,.55,.5),.6),r2=.16)
for i in range(16):
    a=i*2.4; tube([(-3.3,4.4,1.7),(-3.3+.18*math.cos(a),4.4+.15*math.sin(a),2.05+.05*(i%4)),(-3.3+.42*math.cos(a),4.4+.25*math.sin(a),2.0+.09*(i%5))],.014,mat((.03,.13,.05),.5))
cyl(3.05,4.1,.95,.02,1.9,mat((.4,.3,.15),.3,1)); cyl(3.05,4.1,2.02,.30,.38,mat((1,.45,.12),.6,0,2.2),r2=.17); cyl(3.05,4.1,.03,.2,.04,mat((.2,.15,.1),.3,1)); light('POINT',3.05,3.9,1.95,110,(1,.5,.2),.2)
box(2.75,2.6,.42,.95,.6,.8,mat((.02,.022,.028),.4),.02)           # rack unit
for i in range(5):
    box(2.75,2.285,.16+i*.145,.86,.02,.125,mat((.05,.052,.06),.35,.3)); 
    for j in range(7): cyl(2.42+j*.1,2.265,.16+i*.145,.02,.02,mat((.3,.3,.32),.3,1),16,rot=(math.pi/2,0,0))
    box(3.1,2.268,.16+i*.145,.05,.01,.03,mat((.1,1,.3) if i%2 else OR,.4,0,6))
light('AREA',0,2.6,3.5,150,(1,.62,.35),1.6,(0,3,.8)); light('AREA',-2.8,-.2,3.2,230,(.25,.55,1),1.2,(-.3,2.6,1.2)); light('AREA',3.2,-.3,2.6,170,(1,.45,.15),1,(0,2.4,1.1)); light('AREA',0,4.6,2.5,60,(1,.4,.12),3.0,(0,5,2.9),sy=.2)
NE=mat((1,.10,.002),.5,0,1.9); text('Plugins',0,4.70,3.02,.92,NE,tube=.012)
# ================= B: the DJ booth
CUR[0]='B'
shell(brick((.05,.045,.06),(.03,.028,.04),(.012,.012,.016),1.6),wetfloor((.02,.018,.025),.16,.1),mat((.01,.01,.013),.9),edge=(.1,.5,1))
full=load(IMG+'main.png'); H_,W_=full.shape[:2]; print('main',full.shape); full=np.asarray(Image.fromarray(full).resize((1280,int(1280*H_/W_)),Image.LANCZOS)).copy(); fh=full.shape[0]
wall=image(full,'app'); plane(0,4.86,1.98,4.75,4.75*fh/1280,imgmat(wall,1.7)); box(0,4.93,1.98,4.95,.1,4.75*fh/1280+.2,mat(BLACK,.3),.02)
def wave(t):                                  # the moving waveforms on the app's screen
    a=full.copy(); y0,y1=int(fh*.046),int(fh*.195); seg=full[y0:y1,:1186]; a[y0:y1,:1186]=np.roll(seg,-int(1186*2*t/T),axis=1); a[y0:y1,594:597]=255; setimg(wall,a)
UPD.append(wave)
box(0,1.9,.50,4.4,.95,1.0,mat((.014,.014,.018),.3),.03)            # booth front
for i in range(-10,11): 
    for j in range(2):
        if (i+j)%2==0: box(i*.2,1.415,.18+j*.2,.2,.02,.2,mat((.75,.72,.66),.4))
logo=image(load('/home/claude/brand/web/assets/logo.png',None,(256,256)),'logo'); plane(0,1.40,.74,.40,.40,imgmat(logo,1.6))
tube([(-2.2,1.41,1.0),(2.2,1.41,1.0)],.016,mat(OR,.5,0,12)); tube([(-2.2,1.41,.05),(2.2,1.41,.05)],.012,mat((.1,.5,1),.5,0,10))
before=set(ROOM['B'].objects)
spin=[]
rec=mat((.008,.008,.009),.22,0,0,None,1)
for s in(-1,1):
    e=[]; X=s*1.05
    e.append(box(X,1.9,1.05,.92,.74,.09,mat((.05,.052,.06),.3,.6),.015)); pl=[cyl(X-.08,1.9,1.115,.315,.03,mat((.25,.25,.27),.25,1),64),cyl(X-.08,1.9,1.137,.30,.012,rec,64)]
    for r in(.13,.18,.23,.275): pl.append(cyl(X-.08,1.9,1.1445,r,.0015,mat((.03,.03,.033),.12+r,.4),64))
    pl+= [cyl(X-.08,1.9,1.147,.105,.004,mat(OR,.5,0,.6),48),box(X-.02,1.9,1.150,.06,.03,.003,mat((.9,.88,.8),.5)),cyl(X-.08,1.9,1.155,.008,.03,mat((.7,.7,.7),.2,1),12)]
    g=group(pl,X-.08,1.9,1.13); spin.append(g)
    tube([(X+.34,2.17,1.19),(X+.35,1.85,1.2),(X+.18,1.70,1.17)],.011,mat((.7,.7,.72),.2,1)); cyl(X+.34,2.17,1.14,.05,.1,mat((.3,.3,.32),.25,1)); box(X+.38,1.72,1.105,.03,.2,.02,mat((.9,.85,.75),.4)); cyl(X-.38,1.61,1.11,.035,.02,mat((1,.35,.05),.4,0,4),20)
UPD.append(lambda t:[setattr(g,'rotation_euler',(0,0,-2*math.pi*(t*14/T)*1.0)) for g in spin])
box(0,1.9,1.07,.80,.74,.13,mat((.03,.031,.037),.35,.3),.015)
for i in range(4):
    for j in range(4): cyl(-.27+i*.18,2.18-j*.105,1.145,.022,.035,mat((.1,.1,.11),.3),20); cyl(-.27+i*.18,2.18-j*.105,1.164,.007,.004,mat(OR if j%2 else (.2,.6,1),.4,0,7),10)
    box(-.27+i*.18,1.66,1.137,.012,.17,.004,mat(BLACK,.5)); box(-.27+i*.18,1.63+.03*i,1.15,.045,.03,.03,mat((.8,.78,.72),.4),.004)
meters=[[box(-.05+k*.1,1.75+q*.045,1.14,.05,.03,.006,mat((.1,1,.25) if q<6 else (1,.15,.03),.4,0,4+.01*k)) for q in range(8)] for k in range(2)]
def met(t):
    for k,m in enumerate(meters):
        lv=3+5*(1-beat(t+.02*k))*(.75+.25*math.sin(2*math.pi*t*7/T+k)); 
        for q,o in enumerate(m): o.hide_render=q>lv
UPD.append(met)
TL=bpy.data.objects.new('tilt',None); TL.location=P(0,1.9,1.05); link(TL); bpy.context.view_layer.update()
for o in [o for o in ROOM['B'].objects if o not in before and o!=TL and o.parent is None]: o.parent=TL; o.matrix_parent_inverse=TL.matrix_world.inverted()
TL.rotation_euler=(math.radians(27),0,0); TL.location.z+=.17
box(0,2.0,1.02,4.4,.75,.3,mat((.014,.014,.018),.3),.03)
# DJ facing us: one hand on a record, one on the headphones
dj=person_limbs([((-.40,-.08,1.20),(-.70,-.44,1.13)),((.42,-.10,1.36),(.20,-.05,1.62))],False,-.05,-.08,1.15)
dm=body(dj,cloth((.02,.07,.10)),'dj'); o1=put(dm,0,2.85,.34)
face=body([((0,-.150,1.645),(0,-.148,1.725),.095,.112),((0,-.262,1.67),(0,-.254,1.655),.018,.02),((-.70,-.44,1.13),(-.72,-.50,1.12),.062,.05),((.20,-.05,1.62),(.18,-.06,1.70),.062,.05),((0,-.1,1.5),(0,-.12,1.57),.066,.064)],SKIN,'face',.014); o2=put(face,0,2.85,.34)
cap=body([((0,-.125,1.775),(0,-.125,1.805),.120,.108),((0,-.21,1.79),(0,-.315,1.775),.068,.058)],mat((.75,.17,.015),.6),'cap',.014); o3=put(cap,0,2.85,.34); 
gl=[box(s*.045,2.85-.282,2.062,.072,.02,.04,mat((.004,.004,.005),.08,0,0,None,1),.01) for s in(-1,1)]
ph2=phones(None,0,2.85,.34,-.115,mat((.02,.02,.022),.3),mat((.15,.55,1),.4,0,3)); shirt=[plane(0,2.85-.268,1.61,.2,.2,imgmat(logo,.9))]
G2=group([o1,o2,o3]+ph2+gl+shirt,0,2.85,1.0)
UPD.append(lambda t:(setattr(G2,'rotation_euler',(.035*math.sin(2*math.pi*t*2),.05*math.sin(2*math.pi*t),.06*math.sin(2*math.pi*t*3/T))),setattr(G2,'location',Vector((X0['B'],2.85,1.0-.025*hop(t))))))
for s in(-1,1):                               # speaker stacks
    for k in range(2):
        box(s*3.15,3.2,.72+k*1.42,1.15,.9,1.36,mat((.016,.016,.02),.45),.03)
        cyl(s*3.15,2.74,.62+k*1.42,.43,.06,mat((.05,.05,.055),.35),56,rot=(math.pi/2,0,0),bev=.015); cyl(s*3.15,2.71,.62+k*1.42,.36,.05,mat((.012,.012,.014),.5),56,rot=(math.pi/2,0,0)); q=cyl(s*3.15,2.68,.62+k*1.42,.15,.07,mat((.7,.2,.02),.35),40,rot=(math.pi/2,0,0),bev=.02)
        UPD.append(lambda t,q=q:setattr(q,'location',Vector((q.location.x,2.68-.05*max(0,1-3*beat(t)),q.location.z))))
        box(s*3.15,2.74,1.2+k*1.42,.75,.03,.18,mat((.03,.03,.035),.4),.02)
light('SPOT',-2.4,-.3,3.7,1500,(1,.42,.12),.15,(-.2,2.5,1.4),45); light('SPOT',2.4,-.3,3.7,1500,(.2,.5,1),.15,(.2,2.5,1.4),45); light('AREA',0,4.2,3.6,260,(1,.4,.1),1.5,(0,2.6,1.6)); light('AREA',-3.4,.6,2.9,160,(.2,.45,1),1.2,(-3.1,3,1.4)); light('AREA',3.4,.6,2.9,160,(1,.35,.1),1.2,(3.1,3,1.4)); light('AREA',0,-1.0,2.6,130,(.9,.8,1),1.6,(0,1.9,1.1))
text('Candilix DJ',0,2.05,3.42,.74,mat((1,.10,.002),.5,0,1.9),tube=.010)
for s in(-1,1): tube([(s*1.7,2.05,3.88),(s*1.7,2.05,3.62)],.006,mat((.2,.2,.2),.4))
# ================= C: the club
CUR[0]='C'
box(0,9.1,2.9,W+0,.2,6.0,mat((.008,.008,.014),.9)); box(0,3.9,-.1,W+0,10.4,.2,wetfloor((.012,.01,.02),.14,.08)); box(0,4.3,5.5,W,10,.2,mat((.006,.006,.009),.9))
for s in(-1,1): box(s*(W/2-.09),4.2,2.7,.16,9.6,5.6,mat((.014,.012,.02),.7))
tube([(-W/2+.17,-.52,3.88),(W/2-.17,-.52,3.88)],.012,mat((1,.05,.5),.5,0,6)); box(0,-.42,4.7,W,.2,1.6,mat((.03,.028,.03),.8))
box(0,7.1,.55,6.6,2.6,1.1,mat((.01,.01,.014),.4),.02)
tube([(-3.3,5.78,1.08),(3.3,5.78,1.08)],.02,mat((1,.05,.5),.5,0,10))
R=300; yy,xx=np.mgrid[0:R,0:int(R*1.9)]; cx=(xx-R*.95)/(R/2); cy=(yy-R/2)/(R/2); rr=np.hypot(cx,cy); th=np.arctan2(cy,cx)
def kal(t):
    p=2*math.pi*t/T; a=np.abs(((th+p)*8/math.pi)%2-1); d=rr*3.2-6*t/T*2*math.pi/2
    v1=np.sin(rr*9-p*8+3*a); v2=np.sin(a*5+rr*6+p*4); v3=np.sin(rr*16*(.6+.4*a)-p*12)
    col=np.zeros((*rr.shape,3)); 
    for wt,c_ in((np.clip(v1,0,1),(255,96,10)),(np.clip(v2,0,1)*.8,(210,10,120)),(np.clip(-v1*v2,0,1),(20,70,255)),(np.clip(v3,.6,1)*2-1.2,(255,215,150))): col+=wt[...,None]*np.array(c_)
    return np.clip(col*(.75+.5*(1-beat(t)))*np.clip(1.25-rr*.35,0,1)[...,None],0,255)
ki=image(kal(0),'kal'); plane(0,8.9,2.62,7.0,2.7,imgmat(ki,.8)); UPD.append(lambda t:setimg(ki,kal(t)))
box(0,6.6,1.55,2.3,.6,.9,mat((.02,.02,.026),.35),.03); tube([(-1.1,6.28,1.98),(1.1,6.28,1.98)],.018,mat(OR,.5,0,12))
djm=body(person_limbs([((-.42,-.1,1.62),(-.40,-.12,1.98)),((.42,-.12,1.2),(.5,-.42,1.1))],False,0,0,1.1),cloth(BLACK),'djc'); dc=put(djm,0,7.15,1.1); UPD.append(lambda t:setattr(dc,'location',Vector((X0['C'],7.15,1.1+.05*hop(t)))))
# truss, beams, lasers
for z in(4.85,5.1): tube([(-3.8,5.6,z),(3.8,5.6,z)],.025,mat((.25,.25,.27),.35,1))
for i in range(-19,20): tube([(i*.2,5.6,4.85),(i*.2+.1,5.6,5.1)],.01,mat((.25,.25,.27),.35,1))
BC=[(1,.28,.03),(1,.05,.45),(.1,.35,1),(1,.28,.03),(.1,.35,1),(1,.05,.45),(1,.28,.03)]
for i,cb in enumerate(BC):
    x=-3.3+i*1.1; o=cyl(0,0,0,.72,6.0,beammat(cb,1.1),40,r2=.05); 
    for v in o.data.vertices: v.co.z-=3.0
    for p in list(o.data.polygons): pass
    o.location=P(x,5.5,4.8); o.visible_shadow=False; o.visible_diffuse=False
    cyl(x,5.5,4.77,.1,.16,mat((.03,.03,.03),.4)); 
    def sw(t,o=o,i=i): o.rotation_euler=(-.55+.28*math.sin(2*math.pi*(t*4/T)+i*.9),.30*math.sin(2*math.pi*(t*6/T)+i*1.1)*(1-abs(i-3)/5)-(i-3)*-.07,0)
    UPD.append(sw)
for k in range(9):
    o=cyl(0,0,0,.005,8.4,mat((.05,1,.35),.5,0,7),8); 
    for v in o.data.vertices: v.co.z-=4.2
    o.location=P(0,8.6,4.25); o.visible_diffuse=False
    def ls(t,o=o,k=k): o.rotation_euler=(-1.12+.10*math.sin(2*math.pi*t*5/T),0,(k-4)*.17*(.75+.35*math.sin(2*math.pi*t*4/T))); o.hide_render=((t*2)%16)<8
    def ls2(t,o=o,k=k): o.rotation_euler=(Matrix.Rotation((k-4)*.095*(.75+.3*math.sin(2*math.pi*t*4/T)),4,'Z')@Matrix.Rotation(-1.28+.08*math.sin(2*math.pi*t*5/T),4,'X')).to_euler()
    UPD.append(ls2)
# crowd
crowd=[]; AR=[[((-.34,.1,1.72),(-.30,.12,2.05)),((.34,.1,1.72),(.28,.12,2.06))],[((-.36,.05,1.18),(-.3,.28,1.2)),((.34,.1,1.74),(.36,.14,2.08))],[((-.38,.08,1.66),(-.14,.12,1.92)),((.38,.08,1.66),(.14,.12,1.92))],[((-.36,.05,1.17),(-.28,.26,1.12)),((.36,.05,1.17),(.28,.26,1.12))],[((-.40,.05,1.6),(-.52,.1,1.92)),((.36,.05,1.18),(.3,.28,1.25))]]
CL=[(.03,.02,.05),(.05,.018,.02),(.015,.03,.05),(.05,.045,.05),(.02,.02,.02)]
CM=[body(person_limbs(a,False,0,.02,random.uniform(.92,1.08)),cloth(CL[i]),'c%d'%i,.03) for i,a in enumerate(AR)]
HM=[body([((0,.02,1.66),(0,.0,1.735),.093,.11)],mat(c_,.7),'h',.025) for c_ in((.02,.012,.01),(.12,.05,.02),(.01,.008,.01))]
rows=[(-.25,7),(.6,8),(1.4,9),(2.2,9),(3.0,9),(3.8,9),(4.6,9)]
for r,(y,n) in enumerate(rows):
    for i in range(n):
        x=(i-(n-1)/2)*(7.1/n)+random.uniform(-.17,.17)+(.0 if r%2 else .2); 
        if r==0 and abs(x)<1.0: continue
        k=random.randrange(5); 
        if r<2: k=random.choice((3,1,3,4))
        s=random.uniform(.92,1.03); a=random.uniform(-.25,.25); o=put(CM[k],x,y+random.uniform(-.2,.2),0,a,s); h=put(random.choice(HM),x,o.location.y,0,a,s); crowd.append((o,h,random.choice((0,0,.06,-.06)),random.uniform(.05,.15),o.location.copy(),a))
def cr(t):
    for o,h,ph,amp,l,a in crowd:
        z=amp*hop(t,ph); r=(0,.05*math.sin(2*math.pi*t+ph*30+l.x),a)
        for q in(o,h): q.location=(l.x,l.y,z); q.rotation_euler=r
UPD.append(cr)
flash=light('AREA',0,6.0,4.3,400,(1,.35,.1),5,(0,1.5,0),sy=.6); UPD.append(lambda t:(setattr(flash.data,'energy',260+800*(1-beat(t))**3),setattr(flash.data,'color',[(1,.35,.08),(1,.08,.4),(.15,.35,1),(1,.08,.4)][int(t*2/4)%4])))
light('AREA',-3.5,2.0,4.4,60,(.15,.35,1),1.5,(0,2.5,.8)); light('AREA',3.5,2.0,4.4,55,(1,.08,.4),1.5,(0,2.5,.8))
text('Music',0,5.3,4.2,1.0,mat((1,.10,.002),.5,0,2.0),tube=.016)
# ================= D: the street
CUR[0]='D'
bk=brick((.17,.055,.03),(.11,.035,.022),(.05,.045,.04),1.55)
box(0,4.1,2.4,W,.2,4.9,bk); box(0,1.4,-.1,W,6.2,.2,wetfloor((.018,.02,.026),.10,.35,5)); box(0,3.45,.04,W,1.1,.1,wetfloor((.05,.05,.055),.16,.2,4),.02)
box(0,3.93,1.52,4.6,.22,2.9,mat((.012,.045,.05),.4),.02)                  # shop front
box(-.65,3.86,1.55,2.75,.12,2.0,mat((.9,.42,.13),.8,0,.55))
for i in range(5):
    for j in range(3):                       # sleeves in the window
        c1=random.choice(pal); x=-1.72+i*.535; z=.88+j*.62; box(x,3.76,z,.42,.02,.42,mat(c1,.5)); cyl(x,3.745,z,.12+.03*((i+j)%2),.012,mat(random.choice(pal),.5),32,rot=(math.pi/2,0,0))
for x in(-2.05,-.65-.0,.75): box(x,3.72,1.55,.05,.06,2.0,mat((.02,.07,.075),.4))
box(-.65,3.72,.5,2.85,.08,.1,mat((.02,.07,.075),.4)); box(-.65,3.72,2.58,2.85,.08,.08,mat((.02,.07,.075),.4))
box(1.55,3.80,1.28,1.05,.08,2.45,mat((.02,.075,.08),.4),.01); box(1.55,3.75,1.72,.75,.03,1.2,mat((1,.5,.17),.8,0,.9)); cyl(1.15,3.72,1.12,.03,.04,mat((.7,.5,.2),.2,1),16,rot=(math.pi/2,0,0))
aw=mesh('aw',[(-2.35,3.8,3.0),(2.35,3.8,3.0),(2.35,2.85,2.62),(-2.35,2.85,2.62)],[(0,1,2,3)],mat((.5,.12,.015),.7),(0,0,0))
for i in range(12): 
    if i%2: x=-2.35+i*.3917; mesh('aws',[(x,3.79,3.004),(x+.3917,3.79,3.004),(x+.3917,2.84,2.624),(x,2.84,2.624)],[(0,1,2,3)],mat((.7,.68,.62),.7),(0,0,0))
for x in(-3.2,3.2):
    box(x,3.98,3.35,.95,.06,1.2,mat((1,.55,.25) if x>0 else (.03,.05,.09),.5,0,.8 if x>0 else 0)); box(x,3.94,3.35,.04,.06,1.2,mat((.5,.5,.48),.5)); box(x,3.94,3.35,.95,.06,.04,mat((.5,.5,.48),.5)); box(x,3.92,2.7,1.15,.2,.1,mat((.35,.33,.3),.7))
# posters, lamp, bench
sl=[load('/home/claude/brand/web/assets/share.jpg',None,(512,268))]
cyl(-3.15,2.55,1.9,.045,3.8,mat((.02,.025,.028),.4,.5)); tube([(-3.15,2.55,3.75),(-3.15,2.5,3.95),(-2.75,2.45,3.98)],.03,mat((.02,.025,.028),.4,.5)); cyl(-2.7,2.45,3.9,.16,.12,mat((.03,.03,.03),.4),r2=.08); cyl(-2.7,2.45,3.83,.12,.03,mat((1,.62,.28),.4,0,22)); 
light('SPOT',-2.7,2.45,3.78,900,(1,.6,.28),.12,(-2.4,2.2,0),105); lb=cyl(-2.7,2.45,3.8,1.5,3.8,beammat((1,.6,.28),.22),40,r2=.1)
for v in lb.data.vertices: v.co.z-=1.9
lb.visible_shadow=False; lb.visible_diffuse=False
# Big Mark walking home with a record bag, headphones on
wk=[((-.34,.12,1.17),(-.32,.22,.96)),((.34,-.12,1.17),(.33,-.02,.93))]
def walklimbs(ph):
    l=[q for q in person_limbs(wk,False,.02,.03,1.18)][:5]; sg=math.sin(ph)
    for s,g in((-1,sg),(1,-sg)):
        k=(s*.1,.30*g,.52+.03*abs(g)); f=(s*.1,.50*g-(.10 if g<0 else 0),.07+(.10 if g<0 else 0)*abs(g)); l+=[((s*.09,0,.93),k,.098,.07),(k,f,.062,.047),(f,(f[0],f[1]+.15,f[2]-.02),.05,.04)]
        a=(s*.245,.03,1.42); e=(s*.34,-.17*g+.02,1.16); h=(s*.33,-.28*g+.12,.93); l+=[(a,e,.064,.048),(e,h,.045,.035),(h,(h[0],h[1]+.02,h[2]-.05),.042,.036)]
    return l
WK=[body(walklimbs(2*math.pi*i/12),cloth((.03,.07,.10)),'w%d'%i,.026) for i in range(12)]
wo=put(WK[0],0,2.2,.09,-math.pi/2); wp=put(body([((0,.075,1.785),(0,.075,1.81),.120,.108),((0,.15,1.79),(0,.25,1.775),.062,.055)],mat((.75,.17,.015),.6),'cap2',.016),0,2.2,.09,-math.pi/2)
bag=box(0,1.86,1.0,.38,.10,.38,mat((.8,.3,.03),.6),.02); strap=tube([(-.02,1.88,1.17),(-.05,2.05,1.56)],.012,mat((.8,.3,.03),.6)); mf=put(body([((0,.085,1.645),(0,.083,1.72),.095,.108),((0,.19,1.66),(0,.185,1.65),.02,.02)],SKIN,'mf',.014),0,2.2,.09,-math.pi/2); hp=[cyl(.03,2.2-.108,1.79,.05,.035,mat((.1,.5,1),.4,0,4),20,rot=(math.pi/2,0,0))]
hp.append(tube([(.03+0,2.2-.115*math.cos(a),1.80+.135*math.sin(a)) for a in np.linspace(0,math.pi,12)],.012,mat((.02,.02,.022),.3)))
G4=group([wo,wp,mf,bag,strap]+hp,0,2.2,0)
def wal(t):
    u=(t-3*T/4+T/2)%T-T/2; x=.35+u*.78; [setattr(q,'hide_render',abs(x)>3.55) for q in G4.children]; wo.data=WK[int(round(12*(t*1.1)))%12]; G4.location=P(x,2.2,.02*abs(math.cos(2*math.pi*t)))
UPD.append(wal)
# rain
rm=mat((.55,.65,.85),  .3,0,.55); rd=[]
v=[];f=[]
for i in range(330):
    x=random.uniform(-4,4);y=random.uniform(.2,3.2);z=random.uniform(0,5.2);h=.22;k=len(v); v+=[(x,y,z),(x+.0022,y,z),(x+.0022+.02,y,z+h),(x+.02,y,z+h)]; f.append((k,k+1,k+2,k+3))
for q in(0,1): o=mesh('rain',v,f,rm,(0,0,q*5.2)); o.visible_diffuse=False;o.visible_shadow=False;rd.append((o,q))
UPD.append(lambda t:[setattr(o,'location',P(0,0,q*5.2-(t*26/T*5.2*1.0*1)%5.2)) for o,q in rd])
light('AREA',-.6,3.3,2.3,190,(1,.5,.18),2.4,(-.6,0,0),sy=.5); light('AREA',2.5,-1.5,4.2,420,(.2,.4,1),2.5,(0,2.5,.8)); light('POINT',0,2.7,3.6,110,(1,.35,.08),.5)
text('Big Mark',0,3.45,3.55,.88,mat((1,.10,.002),.5,0,1.9),tube=.012)
