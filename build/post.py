import cv2,numpy as np
def grade(im,i):
    f=im.astype(np.float32)/255; h,w=f.shape[:2]
    f=np.clip(f+.35*(f-cv2.GaussianBlur(f,(0,0),1.1)),0,1)
    lum=f.max(2,keepdims=True); hi=f*np.clip((lum-.58)/.42,0,1)**1.5
    sat=hi.copy(); g=hi.mean(2,keepdims=True); sat=np.clip(g+(hi-g)*2.2,0,2)
    s=cv2.resize(sat,(w//4,h//4),interpolation=cv2.INTER_AREA); b=cv2.GaussianBlur(s,(0,0),3)*.42+cv2.GaussianBlur(s,(0,0),11)*.40+cv2.GaussianBlur(s,(0,0),34)*.42
    b=cv2.resize(b,(w,h),interpolation=cv2.INTER_LINEAR); f=1-(1-np.clip(f,0,1))*(1-np.clip(b,0,1))
    y,x=np.mgrid[0:h,0:w]; r=np.hypot((x-w/2)/(w/2),(y-h/2)/(h/2)); f*=np.clip(1.06-.30*r**2.4,0,1)[...,None]
    g=f.mean(2,keepdims=True); f=g+(f-g)*1.14
    n=np.random.default_rng(i).normal(0,.0018,(h,w,1)).astype(np.float32); f+=n
    return (np.clip(f,0,1)*255+.5).astype(np.uint8)
