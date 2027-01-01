# New in Candilix Session 1.2: more of the Versilian Community Sample Library, and the Mixpit CC0 packs.
from bake import *
import bake
def put(group,name,items,**p):
    if not items: print('NOTHING FOR',name); return
    o=octave(items) if 'shift' not in p else p.pop('shift'); ns=[i[1]+o for i in items]; a=p.pop('span',7); make(group,name,items,max(0,min(ns)-a),min(127,max(ns)+a),oct=o,**p)
Z=C+'Chordophones/Zithers/';Q=C+'Chordophones/Composite Chordophones/';A=C+'Aerophones/';I=C+'Idiophones/Struck Idiophones/';K=C+'Idiophones/Plucked Idiophones/'
def vcsl():
    put('Keys','Steinway Grand',pick(Z+'Grand Piano, Steinway B/Sus/*',r'Close_([A-G]#?-?\d)_vl(\d)'),rel=.35,vt=72,len=9,fade=2.5,maxtune=14,span=4)
    put('Keys','FM Piano',pick(C+'Electrophones/TX81Z/FM Piano/*',r'FMPiano_([A-G]#?-?\d)_vl(\d)'),rel=.25,vt=75,len=6,fade=1.5)
    put('Keys','FM Clav',pick(C+'Electrophones/TX81Z/Clavisynth/*',r'synth_([A-G]#?-?\d)_vl(\d)'),rel=.1,vt=75,len=4,fade=1)
    put('Keys','Harpsichord',pick(Z+'Harpsichord, French/Sustains/*',r'Normal_([A-G]#?\d)()_rr(\d)'),rel=.18,vt=30,len=6,fade=1.5)
    put('Keys','Chamber Organ',pick(C+"Aerophones/Edge-blown Aerophones/Renaissance Organ/Full/*",r'Room_([A-G]#?\d)()_rr'),rel=.3,vt=0,loop=True,solo=True,cf=.5,att=.01,vol=-4)
    put('Strings','Folk Harp',pick(Q+'Folk Harp/*',r'Normal_([A-G]#?\d)_v(\d)_RR(\d)'),rel=1.0,vt=85,len=6,fade=1.5)
    put('Strings','Dan Tranh Zither',pick(Z+'Dan Tranh/Normal/*',r'^([a-gA-G][#b]?\d)_(pp|p|mp|mf|ff|f)_(\d)',lambda m:dict(pp='a',p='b',mp='c',mf='d',f='e',ff='f')[m[2]]),rel=.8,vt=80,len=5,fade=1.5)
    put('Strings','Strumstick',pick(Q+'Strumstick/Finger/*',r'Main_([A-G]#?\d)_vl(\d)_rr(\d)'),rel=.3,vt=80,len=4,fade=1)
    put('Strings','Bowed Psaltery',pick(Z+'Psaltery, Bowed and Plucked/LongBow/*',r'Psaltery_([A-G]#?\d)()_'),rel=.6,att=.02,vt=60,loop=True,solo=True,cf=.4,win=1.5,maxtune=60)
    put('Brass and wind','Tenor Recorder',pick(A+'Edge-blown Aerophones/Baroque Tenor Recorder/SusVib/*',r'SusVib_([A-G]#?\d)()_'),rel=.15,att=.01,vt=60,loop=True,solo=True,cf=.4,win=1.5)
    put('Brass and wind','Ocarina',pick(A+'Edge-blown Aerophones/Ocarina, Typical/Sustains/SusVib/*',r'SusVib_([A-G]#?\d)()'),rel=.15,att=.01,vt=60,loop=True,solo=True,cf=.4,win=1.5)
    put('Brass and wind','Harmonica',pick(A+'Free Aerophones/Harmonica-Hohner-Super64/Sustains/Vib/*',r'Vib_([A-G]#?\d)()'),rel=.15,att=.01,vt=60,loop=True,solo=True,cf=.4,win=1.5)
    put('Brass and wind','Soprano Sax',pick(A+'Reed Aerophones/Saxello/Vibrato/*',r'Spirit_([A-G]#?\d)()_'),rel=.18,vt=60,loop=True,solo=True,cf=.4,win=1.5)
    put('Brass and wind','Sax Stabs',pick(A+'Reed Aerophones/Tenor Saxophone/Staccato/*',r'Main_([A-G]#?\d)_vl(\d)_rr(\d)'),rel=.2,vt=80,win=.25,len=1.5)
    put('Mallets','Xylophone',pick(I+'Xylophone/Medium Mallets/*',r'Medium_([A-G]#?\d)_(pp|ff)_',lambda m:dict(pp='a',ff='b')[m[2]]),rel=.6,vt=85,len=3,win=.2)
    put('Mallets','Balafon',pick(I+'Balafon/Traditional Mallet/*',r'tradM_([A-G]#?\d)_vl(\d)'),rel=.6,vt=85,len=3,win=.25)
    put('Mallets','Kalimba',pick(K+'Kalimba, Tanzania/*',r'Main_([A-G]#?\d)_k()\d+_50_100_rr(\d)'),rel=.8,vt=85,len=4,fade=1,win=.4,maxtune=95)
    put('Mallets','Mbira',pick(K+'Mbira dzaVadzimu*/*',r'Main_([A-G]#?\d)_()\d+_50_100_rr(\d)'),rel=.8,vt=85,len=4,fade=1,win=.4,maxtune=95)
    put('Mallets','Tubular Bells',pick(I+'Tubular Bells 2/*',r'hit_([A-G]#?\d)_v(\d)_(\d)'),rel=2,vt=85,len=8,fade=2,win=.8,noticks=False)
    put('Mallets','Hand Chimes',pick(I+'Hand Chimes/*',r'sus_([A-G]#?\d)_()'),rel=1.2,vt=80,len=6,fade=2,win=.8)
    put('Mallets','Bright Vibes',pick(I+'Vibraphone/Hard Mallets/*',r'hard_([A-G]#?\d)_v(\d)'),rel=.9,vt=80,len=7,fade=2,win=.5)
    put('Mallets','Wine Glasses',pick(C+'Idiophones/Friction Idiophones/Wine Glasses/Sustains/Slow/*',r'_([A-G]#?\d)_Slow()_(\d)'),rel=.9,att=.05,vt=50,loop=True,solo=True,cf=.8,win=2,maxtune=70,span=14)
def region(x,k,v,extra=''): return f"<region> sample={x} key={k} volume={v:.1f} loop_mode=one_shot{extra}\n"
HEAD="// {} - part of Candilix Session. Samples: see Credits.txt\n<control>\ndefault_path={}\n{}set_cc72=0\nset_cc73=0\n<global>\nampeg_attack_oncc73=3\nampeg_release={}\nampeg_release_oncc72=5\namp_veltrack={}\n"
def world():
    M=C+'Membranophones/Struck Membranophones/'
    P=[('Cajon low',I+'Cajon/Cajon_hit1_*'),('Cajon slap',I+'Cajon/Cajon_hit2_*'),('Cajon tap',I+'Cajon/Cajon_hit3_*'),('Darbuka low',M+'Darbuka/Darbuka_1_*'),('Darbuka high',M+'Darbuka/Darbuka_3_*'),('Frame low',M+'Frame Drum/HDrumL_Hit_*'),('Frame high',M+'Frame Drum/HDrumS_Hit_*'),('Slit low',I+'Slit Drum/LogDrumLo_*'),('Slit high',I+'Slit Drum/LogDrumHi_*'),('Agogo low',I+'Agogo Bells/Agogo_Low_*'),('Agogo high',I+'Agogo Bells/Agogo_High_*'),('Claves',I+'Claves/Claves1_*'),('Guiro',I+'Guiro/Guiro_Hit*'),('Cabasa',I+'Cabasa/Cabasa1_Hit*'),('Triangle',I+'Triangles/Triangle1_Hit_*'),('Vibraslap',I+'Vibraslap/Legacy/*')]
    s=HEAD.format('World Percussion','Samples/',''.join(f'label_key{36+i}={n}\n' for i,(n,_) in enumerate(P)),.4,85); rank={'pp':0,'p':1,'mp':2,'mf':3,'f':4,'ff':5,'fff':6}
    for i,(n,pat) in enumerate(P):
        L={}
        for f in G(pat):
            b=os.path.basename(f); m=re.search(r'_vl?(\d)',b); m2=re.search(r'_(pp|p|mp|mf|fff|ff|f)_',b); L.setdefault(int(m[1]) if m else rank[m2[1]] if m2 else 1,[]).append(f)
        if not L: print('missing',n); continue
        for li,l in enumerate(sorted(L)):
            for ri,f in enumerate(sorted(L[l])):
                fn=f'World Percussion/{36+i}_{li+1}_{ri+1}.flac'; o,_,_,v=job((f,OUT+'Drums/Samples/'+fn,dict(note=None,len=3,win=.12))); lo,hi=(1 if li==0 else int(127*li/len(L))+1),(127 if li==len(L)-1 else int(127*(li+1)/len(L)))
                for k in(36+i,60+i): s+=region(fn,k,9,f' lovel={lo} hivel={hi} seq_length={len(L[l])} seq_position={ri+1}')
    open(OUT+'Drums/World Percussion.sfz','w').write(s); print('World Percussion',s.count('<region>')//2)
STYLE={'808_1':'808','808_2':'808 Two','909_1':'909','Afrobeats_1':'Afrobeats','Boom_Bap_1':'Boom Bap','DnB_Jungle_1':'Jungle','Future_Bass_1':'Future Bass','House_1':'House','Latin_1':'Latin','Lo-fi_Jazz_1':'Lo-fi Jazz','Moombahton_1':'Moombahton','Phonk_1':'Phonk','Pop_1':'Pop','Raggaeton_1':'Reggaeton','Synthwave_1':'Synthwave','Synthwave_2':'Synthwave Two','Techno_1':'Techno','Trap_1':'Trap','UK_Garage_1':'UK Garage'}
KIND={'Kick':'Kick','Snare':'Snare','Hat Closed':'Closed hat','Hat Open':'Open hat','Clap':'Clap','Cymbal':'Cymbal','Shaker':'Shaker','Perc':'Perc','Rim':'Rim','Vocal Chop':'Vocal'}
MP='/home/claude/mixpit/m/'
def kinds(d):
    r={}
    for f in sorted(glob.glob(MP+d+'/*.mp3'),key=lambda f:(re.sub(r'(_\d+)?\.mp3$','',f),int((re.search(r'_(\d+)\.mp3$',f) or [0,1])[1]))): r.setdefault(re.sub(r'^\d\. |(_\d+)?\.mp3$','',os.path.basename(f)),[]).append(f)
    return r
def mixkits():
    for d,nm in STYLE.items():
        k=kinds(d); H={q:[(f"{KIND[q]} {i+1}" if len(v)>1 else KIND[q],f,q) for i,f in enumerate(v)] for q,v in k.items() if q in KIND}; pads={}
        def take(key,*qs):
            for q in qs:
                if H.get(q): pads[key]=H[q].pop(0); return
        take(36,'Kick');take(38,'Snare');take(39,'Clap');take(42,'Hat Closed');take(46,'Hat Open','Cymbal');take(40,'Snare','Clap');take(41,'Kick');take(44,'Hat Closed','Shaker');take(37,'Rim','Clap','Snare');take(49,'Cymbal','Hat Open','Hat Closed');take(50,'Shaker','Perc','Vocal Chop','Snare');take(43,'Kick','Snare');take(45,'Perc','Snare','Clap','Kick');take(47,'Perc','Vocal Chop','Clap','Snare','Kick');take(48,'Perc','Vocal Chop','Rim','Snare','Clap','Kick','Hat Closed');take(51,'Vocal Chop','Rim','Shaker','Hat Open','Clap','Snare','Kick','Hat Closed')
        rest=[x for v in H.values() for x in v]; mel=[(q,f) for q,v in k.items() if q not in KIND and q!='Bass' for f in v]; mel.sort(key=lambda z:sf.info(z[1]).duration)
        if 44 not in pads: pads[44]=pads[42]
        for key in range(36,52):
            if key not in pads: 
                if rest: pads[key]=rest.pop(0)
                else: q,f=mel.pop(0); pads[key]=(q.replace('_',' '),f,'x')
        extra={35-i:x for i,x in enumerate(rest[:12])}; name=nm+' Kit'
        s=HEAD.format(name,'../Samples/',''.join(f'label_key{a}={pads[a][0]}\n' for a in range(36,52)),.15,80)
        for a,(lab,f,q) in sorted({**extra,**pads}.items()):
            fn=f'{name}/{a}.flac'; o,_,_,v=job((f,OUT+'Drums/Samples/'+fn,dict(note=None,len=4,win=.12))); x=' group=1 off_by=1 off_mode=fast' if q.startswith('Hat') else ''; v=20*np.log10(.9/np.abs(sf.read(o)[0]).max())+{'Kick':0,'Snare':-2,'Clap':-4,'Hat Closed':-9,'Hat Open':-9,'Shaker':-10,'Cymbal':-8,'Rim':-5,'Perc':-5,'Vocal Chop':-5}.get(q,-7)
            for b in ([a] if a<36 else [a,a+24]): s+=region(fn,b,v,x)
        os.makedirs(OUT+'Drums/Beat kits',exist_ok=True); open(OUT+f'Drums/Beat kits/{name}.sfz','w').write(s); print(name,[pads[a][0] for a in range(36,52)],len(extra))
def pitches():
    r={}
    for l in open('/home/claude/mixpit/pitch.txt'):
        m=re.match(r'(\S.*?)\s+([\d.]+)s midi\s+(-?[\d.]+) spread\s+([\d.]+)',l)
        if m: r[m[1]]=(float(m[2]),float(m[3]),float(m[4]))
    return r
SOUNDS=[]
def mixmel():
    P=pitches(); GR={'Bass':'Beat bass','Piano':'Beat keys','Piano_pluck':'Beat keys','Organ':'Beat keys','Bells':'Beat keys','Chords':'Beat keys','Chord':'Beat keys','Guitar':'Beat keys','Pluck':'Beat keys'}; LAB={'Piano_pluck':'Pluck','Violing':'Violin','Chords':'Chord'}
    for d,nm in STYLE.items():
        n={}
        for q,v in kinds(d).items():
            if q in KIND: continue
            for f in v:
                dur,mi,sp=P[f[len(MP):-4]]
                if dur<.2: continue
                lab=LAB.get(q,q); n[lab]=n.get(lab,0)+1; name=f'{nm} {lab} {n[lab]}'; g_=GR.get(q,'Beat synths'); root=60 if mi<0 else int(round(mi/12)*12)
                if d=='Boom_Bap_1' and q=='Bass': root=33
                off=mi-root; c=-int(round(off*100)) if mi>0 and .15<abs(off)<.5 and sp<1.1 else 0
                sus=q in('Pad','Strings','Organ') and dur>1.7; fn=f'Samples/{name}.flac'; o,_,lp,v_=job((f,OUT+g_+'/'+fn,dict(note=None,len=4,win=.5,loop=sus,cf=.3)))
                rel=.1 if q=='Bass' else .5 if q in('Pad','Strings') else .25
                s=HEAD.format(name,'',"",rel,75)+f"<region> sample={fn} lokey=0 hikey=127 pitch_keycenter={root} tune={c} volume={6 if q=='Bass' else 0}"+(f" loop_mode=loop_continuous loop_start={lp[0]} loop_end={lp[1]}" if lp else ' loop_mode=no_loop')+"\n"
                open(OUT+g_+f'/{name}.sfz','w').write(s); SOUNDS.append((g_,name,root,bool(lp)))
    json.dump(SOUNDS,open('mel.json','w')); print(len(SOUNDS),'melodic',sum(x[3] for x in SOUNDS),'looped')
if __name__=='__main__':
    for a in sys.argv[1:]: globals()[a]()
