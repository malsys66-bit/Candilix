# More Try it sounds: eight VCSL instruments from Candilix Session 1.2, and Mixpit drum kits.
import re,json,glob,numpy as np,sys
src=open('/home/claude/snd/build2.py').read(); exec(src.split("if __name__=='__main__':")[0]); man=json.load(open(f'{OUT}/man2.json'))
D='/home/claude/ses2/out/Instruments/'
def ses(name,g,n,sec,fade,want):
    R=[]
    for l in open(f'{D}{g}/{n}.sfz'):
        m=re.search(r'sample=(.*?\.flac).*keycenter=(\d+) .*hivel=(\d+) tune=(-?\d+)',l)
        if m: R.append((int(m[2])-int(m[4])/100,int(m[3]),m[1]))
    top=max(r[1] for r in R); R=[r for r in R if r[1]==top]; o=[];seen=set()
    for w in want:
        z=min(R,key=lambda r:abs(r[0]-w))
        if z[2] in seen or abs(z[0]-w)>5: continue
        seen.add(z[2]); o.append((z[0],cut(rds(f'{D}{g}/Samples/{z[2]}'),sec,fade)))
    sprite(name,o,'112k')
W=range(48,86,4)
ses('harp','Strings','Folk Harp',2.8,1.2,W); ses('harpsi','Keys','Harpsichord',2.6,1.0,W); ses('vibes','Mallets','Bright Vibes',3.0,1.3,W); ses('kalimba','Mallets','Kalimba',2.0,.8,W); ses('balafon','Mallets','Balafon',1.2,.4,W); ses('mouth','Brass and wind','Harmonica',2.0,.4,W); ses('soprano','Brass and wind','Soprano Sax',2.0,.4,W); ses('ocarina','Brass and wind','Ocarina',2.0,.4,W)
KS={'k808':'808_1','k909':'909_1','khouse':'House_1','ktech':'Techno_1','kjungle':'DnB_Jungle_1','kukg':'UK_Garage_1','ktrap':'Trap_1','kboom':'Boom_Bap_1','kafro':'Afrobeats_1','kregg':'Raggaeton_1','ksynth':'Synthwave_1','klofi':'Lo-fi_Jazz_1'}
for n,d in KS.items():
    f=lambda k:sorted(glob.glob(f'/home/claude/mixpit/m/{d}/{k}*.mp3'),key=lambda x:(len(x),x)); it=[]
    for key,pat,sec in(('K','1. Kick',.7),('S','2. Snare',.5),('C','5. Clap',.4),('H','3. Hat Closed',.2),('O','4. Hat Open',.45)):
        q=f(pat) or (f('Rim') if key=='C' else f('3. Hat Closed'))
        it.append((key,cut(rds(q[0]),sec,sec*.35)))
    L=[]; y=[np.zeros((int(.3*SR),2))]; y[0][int(.1*SR)]=.95; y[0][int(.1*SR)+1]=-.95; pos=.3
    for k,x in it: x=x/np.abs(x).max()*.9; y+=[x,np.zeros((int(.12*SR),2))]; L.append([k,round(pos,4),round(len(x)/SR,3)]); pos+=len(x)/SR+.12
    sf.write('/tmp/s.wav',np.vstack(y),SR); subprocess.run(['ffmpeg','-y','-loglevel','error','-i','/tmp/s.wav','-c:a','libmp3lame','-b:a','128k',f'{OUT}/{n}-2.mp3'],check=True); man[n]=L
json.dump(man,open(f'{OUT}/man3.json','w'),separators=(',',':')); print(list(man))
