# every drum in every kit: plays, no clicks at the end, steps evenly from soft to hard, takes differ, hats cut each other off
import numpy as np,subprocess,os,sys
sys.path.insert(0,'tests');from beat import T,R,lufs
def ren(ev,name,L): open('/tmp/e.txt','w').write(f"{L}\n"+'\n'.join(f"{a:.4f} {n} {v} {d}" for a,n,v,d in ev));subprocess.run(['xvfb-run','-a',T,'render','/tmp/e.txt','/tmp/o.f',name,'reverb=0'],capture_output=True,cwd='/');return np.fromfile('/tmp/o.f','<f4').reshape(-1,2).astype(float)
for name in('Live Room Kit','Big Stage Kit','Tight Funk Kit','Brush Kit'):
    ks=list(range(36,58))+list(range(60,76));vs=[.12,.25,.4,.55,.7,.85,1.];D=1.0;x=ren([((i*7+j)*D+.05,k,v,.1) for i,k in enumerate(ks) for j,v in enumerate(vs)],name,len(ks)*7*D+1);bad=[];rows=[]
    for i,k in enumerate(ks):
        l=[]
        for j in range(7): s=x[int(((i*7+j)*D+.05)*R):int(((i*7+j)*D+.35)*R)];l.append(20*np.log10(abs(s).max()+1e-6))
        st=np.diff(l);on=[]
        for j in(4,5,6): s=np.abs(x[int(((i*7+j)*D+.05)*R):int(((i*7+j)*D+.2)*R)]).max(1);on.append(np.argmax(s>s.max()*.3)/48)
        rows.append((k,round(l[0]),round(l[5]),round(l[6])));
        if l[5]<-34 or st.min()<-2.5 or st.max()>13 or max(on)>9: bad.append((k,[round(q) for q in l],[round(float(q),1) for q in on]))
    y=ren([(.05,46,.9,.1),(.55,42,.8,.1),(1.5,46,.9,.1)],name,3);op=np.sqrt((y[int(1.95*R):int(2.05*R)]**2).mean());aft=np.sqrt((y[int(.9*R):int(1.0*R)]**2).mean())
    z=ren([(.05+.5*i,38,.8,.1) for i in range(4)],name,2.5);h=[z[int((.05+.5*i)*R):int((.45+.5*i)*R)] for i in range(4)];diff=min(np.abs(h[0]-h[i]).max()/np.abs(h[0]).max() for i in(1,2))
    m=x.mean(1);d=np.abs(np.diff(m,3));clk=[(ks[i//7],i%7) for i in range(len(ks)*7) if (lambda s:(s>14*np.sqrt((s**2).mean()+1e-14)).any() and s.max()>1e-3)(d[int((i*D+.5)*R):int((i*D+1.03)*R)])]
    print(name,"uneven or late:",str(bad)[:900],'| open hat after closed %.0f dB'%(20*np.log10(aft/op+1e-9)),'| takes differ %.2f'%diff,'| ticks in tails',clk);print('   peaks at .85:',' '.join(f'{a}:{c}' for a,b,c,d in rows[:22]),'| at .12:',' '.join(f'{a}:{b}' for a,b,c,d in rows[:22]))
