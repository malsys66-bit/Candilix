from bake import *
def keys():
    lay={'3':'a','7':'b','11':'c','15':'d'}
    it=[(f,pcof(m[1]),lay[m[2]],'1') for f in G('banks/sfzinstruments_SalamanderGrandPiano/Samples/*.flac') if (m:=re.match(r'([A-G]#?\d)v(\d+)\.',os.path.basename(f))) and m[2] in lay]
    make('Keys','Concert Grand',it,21,108,rel=.35,vt=70,len=11,maxtune=14,fade=3,oct=0)
    make('Keys','House Upright',pick('banks/freepats_upright-piano-KW/samples/*.flac',r'([A-G]#?\d)v([LH])',lambda m:{'L':'a','H':'b'}[m[2]]),21,108,rel=.3,vt=75,len=9,fade=2.5,maxtune=14,oct=0)
    make('Keys','Stage Tines',pick('banks/sfzinstruments_jlearman.jRhodes3d/jRhodes3d-mono/*.flac',r'__([A-G]#?\d)_(\d)'),28,100,rel=.25,vt=75,len=12,fade=3,oct=0)
    make('Keys','Reed Electric',[i for i in pick('banks/sfzinstruments_GregSullivan.E-Pianos/Wurlitzer EP200/Samples/*.flac',r'([a-g]b?\d)(pp|mp|ff|f)\.',lambda m:dict(pp='a',mp='b',f='c',ff='d')[m[2]])],33,96,rel=.2,vt=75,len=8,fade=2,oct=0)
    make('Keys','Pipe Organ',pick(C+'Aerophones/Edge-blown Aerophones/Pipe Organ/Loud/*.wav',r'Open_([A-G]#?\d)()'),24,96,rel=.35,vt=0,loop=True,solo=True,cf=.5,att=.01,vol=-4)
def strings():
    S=V+'Strings/';RG={'C':(24,54),'V':(48,66),'N':(58,100)}
    a=pick(S+'Violin Section/susVib/*',r'_([A-G]#?\d)_v(\d)',part='N')+pick(S+'Viola Section/susvib/*',r'_([A-G]#?\d)_v(\d)',part='V')+pick(S+'Cello Section/susvib/*',r'_([A-G]#?\d)_v(\d)_1',part='C')
    make('Strings','Full Strings',a,24,100,rel=.7,att=.04,vt=70,loop=True,cf=1.0,ranges=RG,win=2,vol=-2)
    for nm,d1,d2,d3 in(('Short Strings','Spic','spic','spic'),('Plucked Strings','Pizz','pizz','pizzT')):
        rx=r'_([A-G]#?\d)_v(\d)_[rR]{2}(\d)';a=pick(S+f'Violin Section/{d1}/*',rx,part='N')+pick(S+f'Viola Section/{d2}/*',rx,part='V')+pick(S+f'Cello Section/{d3}/*',rx,part='C')
        make('Strings',nm,a,24,100,rel=.3,vt=80,ranges=RG,win=.25,len=3,vol=0)
    make('Strings','Solo Violin',[i for i in pick(S+'Solo Violin/Arco Vib/*',r'_([A-G]#?\d)_([pf])\.',lambda m:{'p':'a','f':'b'}[m[2]]) if i[1]!=91],55,103,rel=.35,att=.02,vt=65,loop=True,solo=True,cf=.6,win=2,len=9,maxtune=70)
    make('Strings','Concert Harp',pick(S+'Harp/*',r'_([A-G]#?\d)_()'),24,103,rel=1.2,vt=85,len=7,fade=1.5)
def winds():
    B=V+'Brass/'
    a=pick(B+'Trumpet/sus/*',r'_([A-G]#?\d)_v(\d)',part='T')+[i for i in pick(B+'Tenor Trombone/sus/*',r'_([A-G]#?\d)_v(\d)',part='B') if i[2] in'13']
    make('Brass and wind','Brass Section',a,34,84,rel=.25,att=.01,vt=75,loop=True,solo=True,cf=.4,win=1,len=6,ranges={'B':(34,58),'T':(59,84)})
    a=pick(B+'Trumpet/stac/*',r'_([A-G]#?\d)_v(\d)_rr(\d)',part='T')+[i for i in pick(B+'Tenor Trombone/stac/*',r'_([A-G]#?\d)_v(\d)_rr(\d)',part='B') if i[2]!='1']
    make('Brass and wind','Brass Stabs',a,34,84,rel=.25,vt=80,win=.25,len=2,maxtune=45,noticks=True,ranges={'B':(34,58),'T':(59,84)})
    make('Brass and wind','Real Flute',pick(V+'Woodwinds/Flute/susvib/*',r'_([A-G]#?\d)_v1_1()'),59,98,rel=.2,att=.01,vt=60,loop=True,solo=True,cf=.5,win=1.5)
    make('Brass and wind','Tenor Sax',pick(C+'Aerophones/Reed Aerophones/Tenor Saxophone/Vibrato/*',r'_([A-G]#?\d)_()'),42,78,rel=.2,vt=60,loop=True,solo=True,cf=.4,win=1.5)
def mallets():
    make('Mallets','Marimba',pick(V+'Percussion/Marimba/*',r'_([A-G]#?\d)_()'),36,98,rel=.8,vt=85,len=3,win=.3)
    make('Mallets','Vibes',pick(C+'Idiophones/Struck Idiophones/Vibraphone/Soft Mallets/*',r'_([A-G]#?\d)_v(\d)'),48,96,rel=.9,vt=80,len=8,fade=2,win=.5)
    make('Mallets','Glockenspiel',pick(V+'Percussion/Glock/*',r'_([A-G]#?\d)()\.'),48,108,rel=1.5,vt=85,len=5,fade=1,win=.4)
def basses():
    lay=lambda m:dict(pp='a',p='b',f='c',ff='d')[m[2]]
    make('Bass and guitar','Finger Bass',[i for i in pick('banks/sfzinstruments_karoryfer.growlybass/sustain/*',r'^([a-g]b?\d)_(pp|p|ff|f)_rr(\d)',lay) if i[3] in'12'],24,72,rel=.1,vt=75,len=6,fade=1.5)
    make('Bass and guitar','Clean Guitar',[i for i in pick('banks/sfzinstruments_karoryfer.emilyguitar/notes/*',r'^([a-g]b?\d)_(p|mp|mf|f)_rr(\d)',lambda m:dict(p='a',mp='b',mf='c',f='d')[m[2]]) if i[3] in'12'],36,88,rel=.12,vt=75,len=4.2,fade=1)
def perc():
    M=C+'Membranophones/Struck Membranophones/';I=C+'Idiophones/Struck Idiophones/'
    P=[(36,'Conga low',M+'Conga/Conga_HitN_*',0),(37,'Conga muted',M+'Conga/Conga_HitFM_*',0),(38,'Quinto',M+'Conga/Quinto_HitN_*',0),(39,'Hand claps',I+'Claps/Clap_rr*',0),(40,'Quinto muted',M+'Conga/Quinto_HitFM1*',0),(41,'Bongo low',M+'Bongos/BongoL_Hit1_*',0),(42,'Shaker down',I+'Shaker, Small/Mid_ShakerHighFaster_Down*',1),(43,'Bongo high',M+'Bongos/BongoH_Hit1_*',0),(44,'Shaker up',I+'Shaker, Small/Mid_ShakerHighFaster_Up*',1),(45,'Bongo muted',M+'Bongos/BongoH_HitMuted1*',0),(46,'Tambourine',I+'Tambourine 1/Tamb1_Hit*',0),(47,'Tambourine shake',I+'Tambourine 1/Tamb1_Shake*',0),(48,'Cowbell',I+'Cowbells/Cowbell1_Normal*',0),(49,'Cowbell muted',I+'Cowbells/Cowbell1_Muted*',0),(50,'Low cowbell',I+'Cowbells/Cowbell2_Normal*',0),(51,'Large shaker',I+'Shaker, Large/LShaker_Shake1*',0)]
    s="// Latin Percussion - part of Candilix Session. Samples: see Credits.txt\n<control>\ndefault_path=Samples/\n"+''.join(f"label_key{k}={n}\n" for k,n,_,_ in P)+"set_cc72=0\nset_cc73=0\n<global>\nampeg_attack_oncc73=3\nampeg_release=.4\nampeg_release_oncc72=5\namp_veltrack=80\nloop_mode=one_shot\n";tot=0;n=0
    for k,nm,pat,q in P:
        fs=G(pat);L={}
        for f in fs:m=re.search(r'_v(\d)',os.path.basename(f));L.setdefault(m[1] if m else '1',[]).append(f)
        if not fs:print('missing',nm);continue
        for li,l in enumerate(sorted(L)):
            for ri,f in enumerate(L[l]):
                fn=f"Latin Percussion/{k}_{li+1}_{ri+1}.flac";o,_,_,v=job((f,OUT+'Drums/Samples/'+fn,dict(note=None,len=2.5,win=.12)));tot+=os.path.getsize(o);n+=1
                s+=f"<region> sample={fn} key={k} lovel={1 if li==0 else int(127*li/len(L))+1} hivel={127 if li==len(L)-1 else int(127*(li+1)/len(L))} volume={v-(8 if 'haker' in nm or 'Tamb' in nm else 3):.1f} seq_length={len(L[l])} seq_position={ri+1}\n"
    open(OUT+'Drums/Latin Percussion.sfz','w').write(s);print('Latin Percussion',n,'files',tot/1e6)
for a in sys.argv[1:]:globals()[a]()
