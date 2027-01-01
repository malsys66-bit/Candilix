import subprocess,numpy as np,re,os
new=os.environ['T'];old='/tmp/old/testSes10';names=re.findall(r'\{ "([^"]+)", ',open('/tmp/ses10src/Trim.h').read() if os.path.exists('/tmp/ses10src/Trim.h') else open(subprocess.getoutput('find /tmp/ses10src -name Trim.h').split()[0]).read())
open('/tmp/s.txt','w').write("3\n"+"\n".join(f"{.05+i*.4} {n} {v} .35" for i,(n,v) in enumerate([(36,.9),(48,.5),(60,.8),(64,.6),(67,1.),(72,.4)])))
w=[]
for n in names:
    r=[]
    for b in(old,new): subprocess.run(['xvfb-run','-a',b,'render','/tmp/s.txt','/tmp/s.f',n],capture_output=True,cwd='/');r.append(np.fromfile('/tmp/s.f','<f4'))
    if len(r[0])!=len(r[1]) or abs(r[0]).max()<1e-4: w.append((n,'len/silent',float(abs(r[0]).max())));continue
    w.append((n,float(abs(r[0]-r[1]).max())))
print(len(names),'old sounds; different:',[x for x in w if x[-1]>1e-6 or len(x)>2])
