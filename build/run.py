exec(open('scene.py').read())
k,n=int(sys.argv[1]),int(sys.argv[2]); quality(1280,720,4); S.render.threads_mode='FIXED'; S.render.threads=1
# coarse to fine, so problems show early
order=sorted(range(FR),key=lambda i:([i%s!=0 for s in(60,20,4,2)],i))
for i in order[k::n]:
    f=f'fr/{i:04d}.png'
    if os.path.exists(f): continue
    c.seed=i%7; shoot(i/FPS,f'fr/tmp{k}.png'); os.rename(f'fr/tmp{k}.png',f)
