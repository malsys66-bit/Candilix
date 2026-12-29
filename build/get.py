import subprocess as S,re,json
def ls(r): return S.run(['git','-C',r,'ls-tree','-r','--name-only','HEAD'],capture_output=True,text=True).stdout.splitlines()
U,P,R,V,E,W,B='karoryfer.unruly-drums','upright-piano-KW','jlearman.jRhodes3d','VSCO-2-CE','karoryfer.emilyguitar','VCSL','karoryfer.growlybass'
pat={P:r'samples/(C3|D#3|F#3|A3|C4|D#4|F#4|A4|C5|D#5|F#5|A5)v[HL]',R:r'mono/A_0(45|50|55|59|62|65|71|76|81|86)__.*_3\.',
 V:r'Trumpet/stac/.*_v3_rr1|Violin Section/susVib/.*v1|Tenor Trombone/stac/.*v3_rr1',E:r'notes/.*_mf_rr1',B:r'sustain/.*rr1',
 W:r'Claps/|Cowbells/.*Hit.*v2.*Mid|Shaker, Small/.*Mid|Tambourine 1/|Conga/.*(HitN|HitFM).*v3_rr1|Clavisynth_.*vl3',
 U:r'k20/(in|oh)/rr1/kick_(clean|dirty)|s14/(top|btm|ohl)/rr1/s14_(center|rimshot|sstick)|s13/(top|btm|ohl)/rr1/s13_(rimshot|center)|h14/(cl|ohl)/rr[12]/hh_(tight_tip|closed_tip|half_tip|open_tip|footchik)|r20/oh/rr[12]/ride_(bow|bell)|c16/oh/rr1/cr_edge|s14/(top|ohl)/rr1/s14_tom_clean|s22/(top|ohl)/rr1/s22_tom_clean'}
for r,p in pat.items():
    f=[x for x in ls(r) if re.search(p,x) and re.search(r'\.(wav|flac)$',x)]; print(r,len(f))
    x=S.run(['git','-C',r,'checkout','HEAD','--pathspec-from-file=-'],input='\n'.join(':(literal)'+y for y in f),text=True,capture_output=True); print(x.stderr[-200:])
