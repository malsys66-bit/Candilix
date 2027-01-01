import subprocess,re,numpy as np
for k in range(2):
    r=subprocess.run(['python3','tests/chk.py','out'],capture_output=True,text=True)
    if r.returncode:print(r.stderr[-600:]);break
    l=np.loadtxt('out/lufs.txt');pk=np.array([float(x.split(' pk ')[1].split()[0]) for x in r.stdout.splitlines() if ' pk ' in x]);sl=[int(x.split('|')[3]) for x in open('out/list.txt')][:19]
    if k==0:
        t=[float(x.strip().rstrip('f')) for x in re.search(r'\{(.*)\}',open('src/Trim.h').read())[1].split(',')]
        for i,s in enumerate(sl):t[s]*=10**(min(-17-l[i],-4-pk[i])/20)
        open('src/Trim.h','w').write('#pragma once\nstatic const float kTrims[] { '+', '.join(f'{x:.4f}f' for x in t)+' };\n');print(subprocess.run(['bash','tests/trim.sh'],capture_output=True,text=True).stdout)
print(r.stdout)
