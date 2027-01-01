# Makes the four acoustic kits for Candilix Session from three public-domain (CC0) drum libraries.
import subprocess,re,os,sys,json,collections,numpy as np,soundfile as sf,scipy.signal as sg
sys.path[:0]=['/home/claude/trio/tests'];from klev import lufs
S='/home/claude/kit/src/';OUT='/home/claude/ses/out/Instruments/Drums/';R=44100
V,B,U='virtuosity_drums','karoryfer.big-rusty-drums','karoryfer.unruly-drums'
def tree(r): return subprocess.run(['git','-C',S+r,'ls-tree','-r','--name-only','HEAD'],capture_output=True,text=True).stdout.split('\n')
T={r:[f for f in tree(r) if f.startswith('Samples')] for r in(V,B,U)}
# mic mixes: mic name -> (gain, pan)
def v(art,drum,mix=None,**k): return dict(r=V,rx=lambda m:rf'Samples/{m}/{drum}/{m}_{drum}_{art}_(?:vl(\d+))?_?(?:rr(\d+))?\.\w+$',mix=mix,**k)
def b(folder,art,mix,**k): return dict(r=B,rx=lambda m:rf'Samples/{folder}/{m}/{art}_(?:vl(\d+))?_?(?:rr(\d+))?\.\w+$',mix=mix,**k)
def u(d,art,mix,**k): return dict(r=U,rx=lambda m:rf'Samples/{d}/{m}/rr\d+/{art}_(?:vl(\d+))?_?(?:rr(\d+))?\.\w+$',mix=mix,**k)
VK={'kickmic':1,'mid':.35,'oh':.5,'room':.25};VS={'snaremic':.8,'oh':.8,'mid':.3,'room':.3};VT={'mid':.7,'oh':.9,'room':.3,'snaremic':.15};VC={'oh':1,'mid':.25,'room':.3}
BK={'kick':1,'oh':.35};BS={'top':.8,'btm':.3,'oh':.7};BT={'cl':1,'oh':.6};BC={'oh':1,'cl':.5};BH={'cl':.7,'oh':.8}
UK={'in':.8,'out':.7,'oh':.2};US={'top':1,'btm':.35,'ohl':.35,'ohr':.35};UT={'top':1,'ohl':.45,'ohr':.45};UH={'cl':.9,'ohl':.35,'ohr':.35};UC={'oh':.9,'cl':.6}
P=lambda n,lv,note,**k:None
# key: (label, source, layers, takes, seconds, level against the snare, choke)
KITS={
'Live Room Kit':{36:('Kick',v('snon','kick',VK),4,4,1.2,0,0),37:('Side stick',v('crossstick','snare',VS),4,4,.8,-7,0),38:('Snare',v('center','snare',VS),6,5,1.4,0,0),40:('Rimshot',v('rimshot','snare',VS),3,4,1.4,0,0),41:('Floor tom',v('center','ltom',VT),4,4,2.4,-2,0),42:('Closed hat',v('closed','hh',VC),4,4,.6,-8,1),43:('Floor tom edge',v('offcenter','ltom',VT),3,4,2.4,-3,0),44:('Pedal hat',v('pedal','hh',VC),3,4,.6,-11,1),45:('High tom',v('center','htom',VT),4,4,2,-2,0),46:('Open hat',v('open','hh',VC),4,3,3,-7,2),49:('Crash',v('crash','crash',VC),3,3,6,-4,0),51:('Ride',v('ride','ride',VC),3,4,4.5,-8,0),52:('Half-open hat',v('half','hh',VC),4,3,2,-8,2),53:('Ride bell',v('bell','ride',VC),3,3,4,-7,0),54:('Sizzle crash',v('sizzle','crash',VC),3,2,6,-5,0),55:('Flat ride',v('ride','flatride',VC),3,3,3.5,-10,0),57:('Buzz roll',v('buzz','snare',VS),3,4,1.4,-3,0)},
'Big Stage Kit':{36:('Kick',b('kick_24/kick','k',BK),6,4,1.6,0,0),37:('Side stick',b('snare_14/sidestick','sn_ss',BS),4,3,.8,-7,0),38:('Snare',b('snare_14/center','sn_center',BS),7,4,1.6,0,0),40:('Rimshot',b('snare_14/rimshot','sn_rims',BS),4,4,1.6,0,0),41:('Floor tom',b('tom_18/center','t18',BT),5,3,2.8,-1,0),42:('Closed hat',b('hihat_14/tc','ht_tc',BH),6,4,.6,-8,1),43:('Middle tom',b('tom_15/center','t15',BT),5,3,2.4,-1,0),44:('Pedal hat',b('hihat_14/chik','ht_chik',BH),4,3,.6,-11,1),45:('High tom',b('tom_14/center','t14',BT),5,3,2.2,-1,0),46:('Open hat',b('hihat_14/open','ht_open',BH),5,3,3.5,-6,2),49:('Crash',b('crash_17/cr','cr',BC),4,3,7,-3,0),51:('Ride',b('ride_22/rd','rd',BC),5,3,5,-8,0),52:('Half-open hat',b('hihat_14/ho','ht_ho',BH),4,3,2.5,-7,2),53:('Ride bell',b('ride_22/bl','rd_bl',BC),4,2,4.5,-7,0),54:('Sizzle crash',b('crash_sizzle_17/cr','crs',BC),4,2,7,-4,0),55:('China',b('china_18/cn','cn',BC),4,2,5,-3,0),57:('Low floor tom',b('tom_22/center','t22',BT),4,3,3,-1,0)},
'Brush Kit':{36:('Soft kick',b('kick_24_nodamp/kick','k_nodamp',{'kick':.8,'oh':.6}),5,4,2,-1,0),37:('Side stick',b('snare_14/sidestick','sn_ss',BS),4,3,.8,-9,0),38:('Brush snare',b('snare_14/brush','sn_b',BS),6,4,1.4,0,0),40:('Snare dig',b('snare_14/bdig','sn_bdig',BS),4,3,1.2,-2,0),41:('Floor tom',b('tom_18/brush','t18_b',BT),4,3,2.6,-2,0),42:('Closed hat',b('hihat_14/tc_brush','ht_tc_b',BH),4,4,.6,-8,1),43:('Middle tom',b('tom_15/brush','t15_b',BT),4,3,2.3,-2,0),44:('Pedal hat',b('hihat_14/chik','ht_chik',BH),4,3,.6,-10,1),45:('High tom',b('tom_14/brush','t14_b',BT),4,3,2.1,-2,0),46:('Open hat',b('hihat_14/open_brush','ht_open_b',BH),4,3,3,-7,2),49:('Crash',b('crash_17/brush','cr_b',BC),4,3,6,-5,0),51:('Ride',b('ride_22/brush','rd_b',BC),4,3,4.5,-7,0),52:('Half-open hat',b('hihat_14/ho_brush','ht_ho_b',BH),4,3,2.2,-8,2),53:('Sizzle ride',b('ride_sizzle_19/brush','rds_b',BC),4,3,5,-8,0),54:('Sizzle crash',b('crash_sizzle_17/brush','crs_b',BC),4,2,6,-6,0),55:('China',b('china_18/brush','cn_b',BC),4,2,4.5,-5,0),57:('Low floor tom',b('tom_22/brush','t22_b',BT),4,3,3,-2,0)},
'Tight Funk Kit':{36:('Kick',u('k20','kick_clean',UK),6,4,1,0,0),37:('Side stick',u('s13','s13_sstick',US),4,4,.7,-7,0),38:('Snare',u('s13','s13_center',US),7,4,1,0,0),40:('Rimshot',u('s13','s13_rimshot',US),4,4,1,0,0),41:('Floor tom',u('s22','s22_tom_clean',UT),5,3,2.2,-1,0),42:('Closed hat',u('h14','hh_tight_tip',UH),5,4,.45,-8,1),43:('Middle tom',u('s14','s14_tom_clean',UT),5,3,1.6,-1,0),44:('Pedal hat',u('h14','hh_footchik',UH),4,3,.5,-11,1),45:('High tom',u('s13','s13_tom_clean',UT),5,3,1.5,-1,0),46:('Open hat',u('h14','hh_open_tip',UH),5,3,2.6,-7,2),49:('Crash',u('c16','cr_edge',UC),4,3,5,-4,0),51:('Ride',u('r20','ride_bow',UC),5,3,4,-8,0),52:('Half-open hat',u('h14','hh_half_tip',UH),4,3,1.8,-8,2),53:('Ride bell',u('r20','ride_bell',UC),4,3,3.8,-7,0),54:('Low snare',u('s14','s14_center',US),6,4,1.2,1,0),55:('Loud closed hat',u('h14','hh_closed_shank',UH),4,4,.6,-7,1),57:('Fat snare',u('s22','s22_center',US),5,3,1.6,0,0)}}
def hits(src):
    """mics -> {(layer,take): file}; only hits that every mic has"""
    o={}
    for m in src['mix']:
        rx=re.compile(src['rx'](m));d={}
        for f in T[src['r']]:
            if q:=rx.match(f): d[(int(q[1] or 1),int(q[2] or 1))]=f
        o[m]=d
    keys=set.intersection(*[set(d) for d in o.values()]) if o else set();return o,sorted(keys)
def choose(keys,L,N):
    """[[(layer,take),...],...] soft to hard. Libraries with one take a level have neighbours grouped into takes"""
    vs=sorted({k[0] for k in keys});per=max(sum(1 for k in keys if k[0]==x) for x in vs)
    if per==1:
        g=[list(x) for x in np.array_split(vs,min(L,max(1,len(vs)//2)))];return [[(x,1) if (x,1) in keys else next(k for k in keys if k[0]==x) for x in q][-N:] for q in g]
    if len(vs)>L: vs=[vs[int(round(i))] for i in np.linspace(0,len(vs)-1,L)]
    return [[k for k in keys if k[0]==x][:N] for x in vs]
if __name__=='__main__':
    need=collections.defaultdict(set)
    for k,d in KITS.items():
        for n,(lab,src,L,N,*_) in d.items():
            o,keys=hits(src)
            if not keys: print('NONE',k,lab,{m:len(x) for m,x in o.items()});continue
            c=choose(keys,L,N);print(f'{k:15s} {n} {lab:18s} levels {len(c)} takes {[len(x) for x in c]}')
            for q in c:
                for h in q:
                    for m in src['mix']: need[src['r']].add(o[m][h])
    for r,f in need.items():
        have=[x for x in f if not os.path.exists(S+r+'/'+x)];print(r,len(f),'to get',len(have))
        for i in range(0,len(have),400): subprocess.run(['git','-C',S+r,'checkout','HEAD','--']+have[i:i+400],check=True)
