import numpy as np,subprocess,os,glob,scipy.io.wavfile as w
R=48000;T=os.path.abspath([t for t in glob.glob('/home/claude/ses/plug/bl/**/testSes',recursive=True) if os.path.isfile(t)][0]);o=[];t=0
for l in open('/tmp/bt.txt'):
    f,k,b=l.strip().split('|');subprocess.run(['xvfb-run','-a',T,'render','/tmp/bt_'+f,'/tmp/d.f',k],capture_output=True,cwd='/');x=np.fromfile('/tmp/d.f','<f4').reshape(-1,2).copy();ev=[a.split() for a in open('/tmp/bt_'+f)][1:]
    miss=0
    m=np.abs(x).max(1)
    for a in ev: i=int(float(a[0])*R); miss+=m[i:i+1500].max()<2e-3
    n=int(1.2*R);x[-n:]*=np.linspace(1,0,n)[:,None];print(f'{int(t//60)}:{int(t%60):02d}',k,'-',b,'| hits',len(ev),'silent',miss,'peak %.2f'%m.max(),'over',int((m>1).sum()));o.append(x*min(1.25,.94/m.max()));t+=len(x)/R
w.write('/tmp/demo.wav',R,np.vstack(o).astype('f4'));subprocess.run(['ffmpeg','-nostdin','-v','error','-y','-i','/tmp/demo.wav','-b:a','256k','/mnt/user-data/outputs/Session/Candilix Session kits demo.mp3'])
