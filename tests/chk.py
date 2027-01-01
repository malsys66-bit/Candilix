import numpy as np,scipy.io.wavfile as w,scipy.signal as g,sys,subprocess,re
o=sys.argv[1];L=[l.strip().split('|') for l in open(f'{o}/list.txt')];R=48000
def lufs(f):
    t=subprocess.run(['ffmpeg','-nostdin','-i',f,'-af','ebur128','-f','null','-'],capture_output=True,text=True).stderr;return float(re.findall(r'I:\s+(-?[\d.]+|-inf) LUFS',t)[-1])
V=[];T=[]
for i,(n,gr,nb,sl) in enumerate(L):
    if int(sl)>63: continue
    k=f'{i+1:02d}';x=w.read(f'{o}/p{k}.wav')[1].astype(float);s=w.read(f'{o}/s{k}.wav')[1].astype(float).mean(1);q=w.read(f'{o}/q{k}.wav')[1].astype(float).mean(1);h=w.read(f'{o}/h{k}.wav')[1].astype(float).mean(1)
    f0=440*2**((int(nb)-69)/12);seg=s[int(.15*R):int(.75*R)];n2=2**18;S=np.abs(np.fft.rfft(seg*np.hanning(len(seg)),n2));fr=np.fft.rfftfreq(n2,1/R)
    b=(fr>f0*.94)&(fr<f0*1.06);pk=fr[b][S[b].argmax()];cent=1200*np.log2(pk/f0)
    cen=lambda y:(lambda F,P:(F*P).sum()/P.sum())(*g.welch(y[int(.05*R):int(.4*R)],R,nperseg=4096))
    m=x.mean(1);d=np.abs(np.diff(m,3));loc=np.sqrt(g.fftconvolve(d**2,np.ones(2048)/2048,'same').clip(1e-14));cl=int((d>16*loc).sum())
    end=20*np.log10(np.abs(s[-2000:]).max()+1e-9);F,P=g.welch(h[int(.05*R):int(.4*R)],R,nperseg=8192);fh=440*2**((96-69)/12);low=10*np.log10(P[(F>60)&(F<fh*.42)].sum()/P.sum()+1e-12)
    lu=lufs(f'{o}/p{k}.wav');T.append(lu);tail=np.abs(x).max()
    print(f"{n:22s} LUFS {lu:6.1f} pk {20*np.log10(tail):5.1f} tune {cent:+5.1f}c bright loud/soft {cen(s):6.0f}/{cen(q):6.0f} clicks {cl:3d} end {end:6.0f} highnote-rumble {low:6.1f} DC {m.mean():.4f}")
    M=[]
    for a in(.06,.2,.6,1.3):
        z=s[int(a*R):int(a*R)+4096]*np.hanning(4096);Z=np.abs(np.fft.rfft(z));e=np.array([Z[int(c*4096/R):max(int(c*4096/R)+1,int(c*1.33*4096/R))].mean() for c in f0*2**np.arange(-1,6,.4)]);M.append(np.log10(e+1e-5))
    v=np.r_[tuple(M)];V.append(v-v[:18].max())
V=np.array(V);D=np.sqrt(((V[:,None]-V[None])**2).mean(-1));D[np.diag_indices(len(V))]=9
for i in range(len(V)):
    j=D[i].argmin();
    if D[i,j]<.45:print('close:',L[i][0],'~',L[j][0],round(D[i,j],2))
np.savetxt(f'{o}/lufs.txt',T)
