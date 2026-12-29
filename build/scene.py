import bpy,math,random,sys,os,json,time
import numpy as np
from mathutils import Vector,Matrix
from PIL import Image
W=8.0; N=4; L=W*N; FPS=24; T=20.0; FR=int(T*FPS)
random.seed(4)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.preferences.addon_enable(module='cycles')
S=bpy.context.scene
ROOM={}
for k in 'ABCD':
    c=bpy.data.collections.new(k); S.collection.children.link(c); ROOM[k]=c
CUR=['A']; X0={'A':0,'B':W,'C':2*W,'D':3*W}
def link(o,x=True):
    ROOM[CUR[0]].objects.link(o); return o
# ---------- materials
MC={}
def mat(col,rough=.6,metal=0,emit=0,name=None,coat=0):
    k=(col,rough,metal,emit,coat)
    if k in MC: return MC[k]
    m=bpy.data.materials.new(name or 'm'); m.use_nodes=True
    b=m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value=(*col,1); b.inputs['Roughness'].default_value=rough; b.inputs['Metallic'].default_value=metal
    if coat: b.inputs['Coat Weight'].default_value=coat
    if emit: b.inputs['Emission Color'].default_value=(*col,1); b.inputs['Emission Strength'].default_value=emit
    MC[k]=m; return m
def imgmat(img,strength=1.5,rough=.3):
    m=bpy.data.materials.new('img'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear()
    t=nt.nodes.new('ShaderNodeTexImage'); t.image=img; t.extension='EXTEND'
    e=nt.nodes.new('ShaderNodeEmission'); e.inputs[1].default_value=strength
    o=nt.nodes.new('ShaderNodeOutputMaterial'); nt.links.new(t.outputs[0],e.inputs[0]); nt.links.new(e.outputs[0],o.inputs[0]); return m
def beammat(col,strength,axis='z'):
    # additive light shaft: bright near the lamp, soft at the edges
    m=bpy.data.materials.new('beam'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); n=nt.nodes.new; l=nt.links.new
    tc=n('ShaderNodeTexCoord'); sep=n('ShaderNodeSeparateXYZ'); l(tc.outputs['Generated'],sep.inputs[0])
    lw=n('ShaderNodeLayerWeight'); lw.inputs[0].default_value=.5
    inv=n('ShaderNodeMath'); inv.operation='SUBTRACT'; inv.inputs[0].default_value=1; l(lw.outputs['Facing'],inv.inputs[1])
    p=n('ShaderNodeMath'); p.operation='POWER'; l(inv.outputs[0],p.inputs[0]); p.inputs[1].default_value=2.2
    f=n('ShaderNodeMath'); f.operation='POWER'; l(sep.outputs['Z'],f.inputs[0]); f.inputs[1].default_value=1.8
    mu=n('ShaderNodeMath'); mu.operation='MULTIPLY'; l(p.outputs[0],mu.inputs[0]); l(f.outputs[0],mu.inputs[1])
    s=n('ShaderNodeMath'); s.operation='MULTIPLY'; l(mu.outputs[0],s.inputs[0]); s.inputs[1].default_value=strength
    e=n('ShaderNodeEmission'); e.inputs[0].default_value=(*col,1); l(s.outputs[0],e.inputs[1])
    t=n('ShaderNodeBsdfTransparent'); a=n('ShaderNodeAddShader'); l(e.outputs[0],a.inputs[0]); l(t.outputs[0],a.inputs[1])
    o=n('ShaderNodeOutputMaterial'); l(a.outputs[0],o.inputs[0]); return m
def brick(c1,c2,mortar,scale=4,rough=.85):
    m=bpy.data.materials.new('brick'); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; n=nt.nodes.new; l=nt.links.new
    tc=n('ShaderNodeTexCoord'); mp=n('ShaderNodeMapping'); mp.inputs['Rotation'].default_value=(math.pi/2,0,0); l(tc.outputs['Object'],mp.inputs[0])
    t=n('ShaderNodeTexBrick'); t.inputs['Color1'].default_value=(*c1,1); t.inputs['Color2'].default_value=(*c2,1); t.inputs['Mortar'].default_value=(*mortar,1)
    t.inputs['Scale'].default_value=scale; t.inputs['Mortar Size'].default_value=.018; t.inputs['Brick Width'].default_value=.9; t.inputs['Row Height'].default_value=.3
    l(mp.outputs[0],t.inputs[0]); l(t.outputs[0],b.inputs['Base Color']); b.inputs['Roughness'].default_value=rough
    bp=n('ShaderNodeBump'); bp.inputs['Strength'].default_value=.5; bp.invert=True; bp.inputs['Distance'].default_value=.02; l(t.outputs['Fac'],bp.inputs['Height']); l(bp.outputs[0],b.inputs['Normal']); return m
def wetfloor(col,rough=.12,bump=.25,scale=3):
    m=bpy.data.materials.new('wet'); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; n=nt.nodes.new; l=nt.links.new
    b.inputs['Base Color'].default_value=(*col,1); tc=n('ShaderNodeTexCoord'); no=n('ShaderNodeTexNoise'); no.inputs['Scale'].default_value=scale; l(tc.outputs['Object'],no.inputs[0])
    r=n('ShaderNodeMapRange'); r.inputs[1].default_value=.35;r.inputs[2].default_value=.7; r.inputs[3].default_value=rough*.4;r.inputs[4].default_value=rough*3; l(no.outputs[0],r.inputs[0]); l(r.outputs[0],b.inputs['Roughness'])
    bp=n('ShaderNodeBump'); bp.inputs['Strength'].default_value=bump; bp.inputs['Distance'].default_value=.03; l(no.outputs[0],bp.inputs['Height']); l(bp.outputs[0],b.inputs['Normal']); return m
OR=(1,.26,.02); COAL=(.012,.013,.018); BLACK=(.004,.004,.005)
# ---------- shapes (positions are relative to the room centre)
def P(x,y,z): return Vector((x+X0[CUR[0]],y,z))
def mesh(name,v,f,m,loc=(0,0,0),smooth=False):
    me=bpy.data.meshes.new(name); me.from_pydata(v,[],f); me.materials.append(m)
    if smooth: me.shade_smooth()
    o=bpy.data.objects.new(name,me); o.location=P(*loc); return link(o)
def box(x,y,z,sx,sy,sz,m,bev=0,rot=None):
    a,b,c=sx/2,sy/2,sz/2
    v=[(i*a,j*b,k*c) for i in(-1,1) for j in(-1,1) for k in(-1,1)]
    f=[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)]
    o=mesh('box',v,f,m,(x,y,z))
    if bev: d=o.modifiers.new('b','BEVEL'); d.width=bev; d.segments=3
    if rot: o.rotation_euler=rot
    return o
def cyl(x,y,z,r,h,m,seg=48,r2=None,rot=None,bev=0):
    r2=r if r2 is None else r2; v=[];f=[]
    for i in range(seg):
        a=2*math.pi*i/seg; v+= [(r*math.cos(a),r*math.sin(a),-h/2),(r2*math.cos(a),r2*math.sin(a),h/2)]
    for i in range(seg): j=(i+1)%seg; f.append((2*i,2*j,2*j+1,2*i+1))
    f.append(tuple(2*i for i in range(seg))[::-1]); f.append(tuple(2*i+1 for i in range(seg)))
    o=mesh('cyl',v,f,m,(x,y,z))
    for p in o.data.polygons: p.use_smooth=len(p.vertices)==4
    if bev: d=o.modifiers.new('b','BEVEL'); d.width=bev; d.segments=3; d.limit_method='ANGLE'
    if rot:o.rotation_euler=rot
    return o
def plane(x,y,z,w,h,m,tilt=0,yaw=0):   # upright picture facing the camera
    o=mesh('pic',[(-w/2,0,-h/2),(w/2,0,-h/2),(w/2,0,h/2),(-w/2,0,h/2)],[(0,1,2,3)],m,(x,y,z))
    uv=o.data.uv_layers.new(); 
    for i,c in enumerate([(0,0),(1,0),(1,1),(0,1)]): uv.data[i].uv=c
    o.rotation_euler=(tilt,0,yaw); return o
FONT={}
def text(s,x,y,z,size,m,font='neon.ttf',tube=0,ext=0,align='CENTER'):
    if font not in FONT: FONT[font]=bpy.data.fonts.load(os.path.abspath(font))
    c=bpy.data.curves.new('t','FONT'); c.body=s; c.font=FONT[font]; c.size=size; c.align_x=align; c.align_y='CENTER'; c.extrude=ext; c.bevel_depth=tube; c.bevel_resolution=2
    c.materials.append(m); o=bpy.data.objects.new('t',c); o.location=P(x,y,z); o.rotation_euler=(math.pi/2,0,0); return link(o)
def light(kind,x,y,z,power,col,size=.3,target=None,spot=60,blend=.6,sy=None):
    d=bpy.data.lights.new('l',kind); d.energy=power; d.color=col
    if kind=='AREA': d.size=size; 
    if kind=='AREA' and sy: d.shape='RECTANGLE'; d.size_y=sy
    if kind=='POINT': d.shadow_soft_size=size
    if kind=='SPOT': d.spot_size=math.radians(spot); d.spot_blend=blend; d.shadow_soft_size=size
    o=bpy.data.objects.new('l',d); o.location=P(x,y,z)
    if target: o.rotation_euler=(P(*target)-o.location).to_track_quat('-Z','Y').to_euler()
    link(o); return o
def tube(pts,r,m,cyclic=False):
    c=bpy.data.curves.new('tu','CURVE'); c.dimensions='3D'; c.bevel_depth=r; c.bevel_resolution=3
    s=c.splines.new('POLY'); s.points.add(len(pts)-1)
    for p,q in zip(s.points,pts): p.co=(*P(*q),1)
    s.use_cyclic_u=cyclic; c.materials.append(m); o=bpy.data.objects.new('tu',c); return link(o)
# ---------- people: rounded limbs fused into one body
def body(limbs,m,name='body',vox=.022):
    import bmesh
    bm=bmesh.new()
    for (a,b,ra,rb) in limbs:
        a=Vector(a);b=Vector(b);n=max(2,int((b-a).length/(min(ra,rb)*.45))+1)
        for i in range(n+1):
            t=i/n; p=a.lerp(b,t); r=ra+(rb-ra)*t
            bmesh.ops.create_icosphere(bm,subdivisions=2,radius=r,matrix=Matrix.Translation(p))
    me=bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    o=bpy.data.objects.new(name,me); S.collection.objects.link(o)
    r=o.modifiers.new('r','REMESH'); r.mode='VOXEL'; r.voxel_size=vox
    s=o.modifiers.new('s','SMOOTH'); s.iterations=5; s.factor=.6
    dg=bpy.context.evaluated_depsgraph_get(); me2=bpy.data.meshes.new_from_object(o.evaluated_get(dg)); bpy.data.objects.remove(o)
    me2.materials.clear(); me2.materials.append(m); me2.shade_smooth(); return me2
def person_limbs(arms,seat=False,head_f=0,lean=0,wide=1.0,hat=False):
    # feet at z=0; faces +y (away from the camera) unless turned
    l=[]; H=.93
    sh=.19*wide
    l+=[((0,0,H),(0,lean*.5,1.2),.15*wide,.16*wide),((0,lean*.5,1.2),(0,lean,1.4),.17*wide,.14*wide),((-sh,lean,1.43),(sh,lean,1.43),.085,.085),((0,lean,1.45),(0,lean+head_f*.5,1.58),.07,.062),((-.07,0,H-.02),(.07,0,H-.02),.135,.135)]
    hc=(0,lean+head_f,1.70); l+=[((hc[0],hc[1],1.655),(hc[0],hc[1]-.012,1.725),.085,.103)]
    if seat: l+=[((-.1,0,H),(-.17,.42,H-.03),.095,.075),((.1,0,H),(.17,.42,H-.03),.095,.075),((-.17,.42,H-.03),(-.17,.36,H-.45),.07,.05),((.17,.42,H-.03),(.17,.36,H-.45),.07,.05)]
    else: l+=[((-.09,0,H),(-.12,.02,.5),.115,.085),((.09,0,H),(.13,-.02,.5),.115,.085),((-.12,.02,.5),(-.13,0,.06),.08,.068),((.13,-.02,.5),(.14,0,.06),.08,.068),((-.13,0,.05),(-.14,.14,.04),.05,.04),((.14,0,.05),(.15,.14,.04),.05,.04)]
    for s,(e,h) in zip((-1,1),arms):
        a=(s*(sh+.02),lean,1.42); l+=[(a,e,.075,.056),(e,h,.052,.036),(h,(h[0],h[1],h[2]+.05),.042,.036)]
    return l
def put(me,x,y,z,rz=0,s=1):
    o=bpy.data.objects.new('p',me); o.location=P(x,y,z); o.rotation_euler=(0,0,rz); o.scale=(s,s,s); return link(o)
def phones(parent,x,y,z,head_y,m,glow=None):
    pts=[(x+.112*math.cos(a),y+head_y,z+1.70+.135*math.sin(a)) for a in np.linspace(0,math.pi,14)]
    os_=[tube(pts,.012,m)]
    for s in(-1,1): os_.append(cyl(x+s*.112,y+head_y,z+1.69,.05,.04,glow or m,24,rot=(0,math.pi/2,0),bev=.01))
    return os_
def group(objs,x,y,z):
    e=bpy.data.objects.new('g',None); e.location=P(x,y,z); link(e); bpy.context.view_layer.update()
    for o in objs:
        o.parent=e; o.matrix_parent_inverse=e.matrix_world.inverted()
    return e
def shell(wall,floor,ceil,depth=5,edge=OR,h=3.9,back=True):
    if back: box(0,depth+.1,h/2,W,.2,h,wall)
    box(0,depth/2-1.2,-.1,W,depth+2.4,.2,floor)
    box(0,depth/2-.2,h+.1,W,depth+.6,.2,ceil)
    for s in(-1,1): box(s*(W/2-.09),depth/2-.2,h/2,.16,depth+.6,h,mat((.03,.028,.03),.8))
    tube([(-W/2+.17,-.52,h-.02),(W/2-.17,-.52,h-.02)],.012,mat(edge,.5,0,6))
UPD=[]   # functions of time
def image(arr,name):
    h,w=arr.shape[:2]; im=bpy.data.images.new(name,w,h,alpha=False,float_buffer=False); setimg(im,arr); return im
def setimg(im,arr):
    h,w=arr.shape[:2]; a=np.ones((h,w,4),np.float32); a[...,:3]=arr[::-1].astype(np.float32)/255.; im.pixels.foreach_set(a.ravel()); im.update()
def load(p,crop=None,size=None):
    i=Image.open(p).convert('RGB')
    if crop: i=i.crop(crop)
    if size: i=i.resize(size,Image.LANCZOS)
    return np.asarray(i)
beat=lambda t:(t*2)%1          # 120 bpm: 52 beats in the loop
hop=lambda t,ph=0:abs(math.sin(math.pi*(t*2+ph)))
cloth=lambda c:mat(c,.75)
SKIN=mat((.32,.17,.10),.5)
exec(open('rooms.py').read())
# ---------- repeat the ends so the shot loops
def copyroom(k,dx):
    e=bpy.data.objects.new('i'+k,None); e.instance_type='COLLECTION'; e.instance_collection=ROOM[k]; e.location=(dx,0,0); S.collection.objects.link(e)
copyroom('A',L); copyroom('D',-L)
cam=bpy.data.cameras.new('c'); cam.lens=33; co=bpy.data.objects.new('c',cam); S.collection.objects.link(co); S.camera=co
cam.dof.use_dof=False
def camx(t):
    u=4*t/T; return W*(u-.80*math.sin(2*math.pi*u)/(2*math.pi))
def settime(t):
    x=camx(t); u=4*t/T; push=.5+.5*math.cos(2*math.pi*u)
    co.location=(x,-7.2+2.1*push,1.72+.05*math.sin(2*math.pi*t/T*2)); co.rotation_euler=(math.radians(90.3),0,0)
    for f in UPD: f(t)
w=bpy.data.worlds.new('w'); S.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.02,.03,.06,1); w.node_tree.nodes['Background'].inputs[1].default_value=.15
S.render.engine='CYCLES'; c=S.cycles; c.device='CPU'
def quality(w_,h_,spp):
    S.render.resolution_x=w_;S.render.resolution_y=h_; c.samples=spp
quality(1280,720,24)
c.use_denoising=True; c.denoiser='OPENIMAGEDENOISE'; c.denoising_input_passes='RGB_ALBEDO_NORMAL'; c.denoising_prefilter='FAST'
c.max_bounces=3;c.diffuse_bounces=1;c.glossy_bounces=2;c.transparent_max_bounces=10;c.transmission_bounces=2;c.sample_clamp_indirect=3;c.sample_clamp_direct=12
c.caustics_reflective=False;c.caustics_refractive=False;c.use_adaptive_sampling=True;c.adaptive_threshold=.06;c.use_light_tree=True
S.render.use_persistent_data=True; S.view_settings.view_transform='AgX'; S.view_settings.look='AgX - Medium High Contrast'; S.view_settings.exposure=.75
S.render.use_motion_blur=False
def shoot(t,path):
    settime(t); S.render.filepath=path; S.render.image_settings.file_format='PNG'; bpy.ops.render.render(write_still=True)

for q in bpy.data.materials: q.cycles.emission_sampling='NONE'
