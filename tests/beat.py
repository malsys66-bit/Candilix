import numpy as np,subprocess,sys,os
sys.path.insert(0,'/home/claude/trio/tests');from klev import lufs
R=48000;T=os.environ['T']
def beat(name,bpm=110,bars=4,*k):
    q=60/bpm/4;e=[]
    for b in range(bars):
        for s in range(16):
            t=(b*16+s)*q;h=lambda n,v:e.append((t,n,v,.1))
            if s in((0,7,10) if b%2 else (0,10)):h(36,.85)
            if s in(4,12):h(38,.88)
            if s in(9,15) and b%2:h(38,.25)
            if s%2==0 and not(s==14 and b%2):h(42,.7 if s%4==0 else .5)
            if s==14 and b%2:h(46,.7)
        if b==bars-1:
            for i,n in enumerate((45,45,43,41)):e.append(((b*16+12+i)*q,n,.8,.1))
    e.append((0,49,.8,.1));L=bars*16*q+1.5;open('/tmp/d.txt','w').write(f"{L}\n"+'\n'.join(f"{a+.02:.4f} {x} {v} {d}" for a,x,v,d in sorted(e)));subprocess.run(['xvfb-run','-a',T,'render','/tmp/d.txt','/tmp/d.f',name,*k],capture_output=True,cwd='/');return np.fromfile('/tmp/d.f','<f4').reshape(-1,2).astype(float)
if __name__=='__main__':
    for n in('Live Room Kit','Big Stage Kit','Tight Funk Kit','Brush Kit','Dub Room Drums','Dusty Breaks'):
        x=beat(n);z=x[:int(8.7*R)];m=z.mean(1);S=np.abs(np.fft.rfft(m))**2;f=np.fft.rfftfreq(len(m),1/R);b=[round(10*np.log10(S[(f>=a)&(f<c)].sum()/S.sum())) for a,c in((20,60),(60,120),(120,400),(400,2000),(2000,6000),(6000,16000))];print(n,'pk',round(abs(x).max(),3),'LUFS',round(lufs(z),1),b,'corr',round(np.corrcoef(z.T)[0,1],2))
