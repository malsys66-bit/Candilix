from PIL import Image,ImageDraw,ImageFont
import os
I='img/'; O='site/assets/dj/'
F=ImageFont.truetype('/home/claude/mixxx-src/res/fonts/OpenSans-Bold.ttf',26)
win=Image.open('/tmp/w0.png').convert('RGB')
def fix(im,y0=528,h=108):   # the folder list as it looks on Windows
    im=im.copy(); t=win.crop((3,543,338,586)); bg=im.getpixel((200,636)); d=ImageDraw.Draw(im)
    d.rectangle((3,y0+1,338,y0+h+6),fill=t.getpixel((200,5))); im.paste(t,(3,y0+2)); return im
main=fix(Image.open(I+'main.png').convert('RGB'))
def badge(d,x,y,n):
    d.ellipse((x-21,y-21,x+21,y+21),fill=(255,140,36),outline='white',width=3); d.text((x,y),str(n),font=F,fill=(23,24,29),anchor='mm')
m=main.copy(); d=ImageDraw.Draw(m)
for n,(x,y) in enumerate([(625,31),(1660,31),(36,110),(400,250),(912,232),(1540,250),(150,449),(240,720),(240,960),(650,505),(735,1067),(1500,590),(1500,900)],1): badge(d,x,y,n)
def save(im,n,w=None):
    if w and im.width>w: im=im.resize((w,round(im.height*w/im.width)),Image.LANCZOS)
    im.convert('RGB').save(O+n+'.webp',quality=86,method=6); print(n,im.size,os.path.getsize(O+n+'.webp')//1024)
save(m,'screen',1600)
main.crop((0,225,770,430)).save('t.png')
for n,b in dict(deck=(0,225,772,430),mixer=(775,225,1148,430),wave=(0,45,1920,218),fxrow=(185,430,962,468),next=(945,470,1920,620),vidbar=(366,1053,936,1080),top=(0,18,1920,46)).items(): save(main.crop(b),n)
save(fix(Image.open(I+'ctx_full.png').convert('RGB')).crop((0,470,362,990)),'files')
save(Image.open(I+'second.png'),'second',1000); save(Image.open(I+'fxmenu.png'),'fxmenu'); save(Image.open(I+'msgmenu.png'),'msgmenu')
save(Image.open(I+'msgdlg_full.png').crop((594,268,1308,730)),'msgdlg'); save(Image.open(I+'settings_full.png').crop((1680,18,1920,680)),'settings')
save(Image.open(I+'scan_full.png').crop((1300,470,1920,660)),'scan'); save(Image.open(I+'ctl_full.png').crop((668,167,1236,820)),'controllers')
save(Image.open('/mnt/user-data/outputs/Candilix DJ skins.png'),'skins',1400)
