# four songs, one per room; heard dull through the wall, then clear as the camera comes in
import numpy as np,soundfile as sf,librosa,json
from scipy.signal import butter,sosfilt,sosfiltfilt
SR=44100; T=50.0; N=int(T*SR); R=T/5
src=[('Chasin',160,'Chasing Sunsets'),('Smooth',88,'Smooth Glide'),('TakeM',104,'Take Me Slow'),('Pill',156,"We've Had a Pill"),('ImSt',208,"I'm Still Here")]
mix=np.zeros((N,2)); beats=[]
t=np.arange(N)/SR
for k,(f,at,title) in enumerate(src):
    q=sf.info(f's_{f}.wav').samplerate; y,sr=sf.read(f's_{f}.wav',start=(at-2)*q,stop=(at+18)*q); y=y if q==SR else librosa.resample(y.T,orig_sr=q,target_sr=SR).T; m=y.mean(1).astype(np.float32)
    tempo,b=librosa.beat.beat_track(y=m,sr=SR,hop_length=256); b=librosa.frames_to_time(b,sr=SR,hop_length=256)
    lo=librosa.onset.onset_strength(y=m,sr=SR,hop_length=256,fmax=140); ph=np.argmax([lo[(b[j::4]*SR/256).astype(int).clip(0,len(lo)-1)].mean() for j in range(4)])
    st=b[ph::4]; st=st[st>=.8][0]                       # start on the first beat of a bar
    c=k*R; a=c-R/2-1.0; L=int((R+2.0)*SR); s=y[int(st*SR):int(st*SR)+L]
    s=s/np.sqrt((s**2).mean())*.115
    d=sosfilt(butter(4,420,'low',fs=SR,output='sos'),s,axis=0)*1.1
    tt=np.arange(L)/SR; e=np.clip(np.minimum(tt,(R+2)-tt)/2.0,0,1); op=np.clip((np.minimum(tt,(R+2)-tt)-1.0)/1.3,0,1); op=op*op*(3-2*op)
    g=np.sin(e*np.pi/2)[:,None]; out=(d*(1-op[:,None])+s*op[:,None])*g*(.72+.28*op[:,None])
    idx=(int(round(a*SR))+np.arange(L))%N; np.add.at(mix,idx,out)
    bb=[(a+x-st)%T for x in b if st-1e-3<=x<st+R+2]; beats.append(dict(title=title,tempo=float(np.atleast_1d(tempo)[0]),beats=[round(float(x),3) for x in bb],start=round((a%T),2)))
    print(title,'from',round(at-2+st,2),'bpm',round(beats[-1]['tempo'],1),len(bb))
pk=np.abs(mix).max(); mix=np.tanh(mix*1.15)/np.tanh(1.15) if pk>.95 else mix; print('peak',pk)
sf.write('mix.wav',mix,SR); json.dump(beats,open('beats.json','w'))
print('loop step',np.abs(mix[0]-mix[-1]).max())
