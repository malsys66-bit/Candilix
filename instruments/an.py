import glob,os,re,numpy as np,librosa,warnings; warnings.filterwarnings('ignore')
for f in sorted(glob.glob('m/*/*.mp3')):
    b=os.path.basename(f)
    if re.match(r'\d\. ',b) or re.search('Shaker|Perc|Rim|Vocal',b): continue
    y,sr=librosa.load(f,sr=22050,mono=True); y=y/(np.abs(y).max()+1e-9); d=len(y)/sr
    p,v,pr=librosa.pyin(y,fmin=30,fmax=1800,sr=sr,frame_length=4096 if d>.3 else 2048); ok=v&(pr>.3)
    m=librosa.hz_to_midi(np.median(p[ok])) if ok.sum()>2 else -1; sp=np.std(librosa.hz_to_midi(p[ok])) if ok.sum()>2 else 9
    e=librosa.feature.rms(y=y,hop_length=256)[0]; on=len(librosa.onset.onset_detect(y=y,sr=sr,backtrack=False))
    print(f'{f[2:-4]:34s} {d:.2f}s midi {m:6.2f} spread {sp:4.1f} voiced {ok.mean():.2f} onsets {on} peak@{np.argmax(e)*256/sr:.2f} end {e[-3:].mean()/e.max():.2f}')
