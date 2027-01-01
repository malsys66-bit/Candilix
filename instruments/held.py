import numpy as np,math
exec(open('chk.py').read().split('for n,(a,b) in RG.items')[0])
for n in('Pipe Organ','Full Strings','Solo Violin','Brass Section','Real Flute','Tenor Sax'):
    a,b=RG[n];tot=0;w=[];dips=[]
    for k in range(a+2,b,5):
        x=rend(f"22\n0.1 {k} .8 20\n",n,'reverb=0','chorus=0')[int(1.2*R):int(19.5*R)];m=x.mean(1);d=np.abs(np.diff(m,2));l=np.sqrt(np.convolve(d**2,np.ones(2048)/2048,'same'));c=(d>12*l)&(d>2e-3);q=int((np.diff(c.astype(int))==1).sum());tot+=q
        e=np.sqrt((x[:len(x)//4800*4800].reshape(-1,4800,2)**2).mean((1,2)));lv=20*np.log10(e/np.median(e)+1e-9);dips.append(round(lv.min(),1))
        if q:w.append((k,q))
    print(n,'clicks',tot,w[:6],'deepest dip dB',min(dips),'median',np.median(dips),flush=True)
