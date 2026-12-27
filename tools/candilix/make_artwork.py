import subprocess,struct,io,glob,shutil,re
from PIL import Image
import cairosvg
O,K,W='#ff8c24','#17181d','#f3f0ea'
def mark(c): return f'<path d="M400 153A173.5 173.5 0 1 0 400 358.5" fill="none" stroke="{c}" stroke-width="67" stroke-linecap="round"/><g fill="{c}"><rect x="215" y="215" width="41" height="82" rx="16"/><rect x="281.500" y="174" width="41.500" height="164" rx="16"/><rect x="348" y="225" width="41" height="62" rx="16"/></g>'
def icon(bg=O,fg=K): return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512" width="512" height="512"><rect width="512" height="512" rx="102" fill="{bg}"/>{mark(fg)}</svg>'
# text to outlines, Lato Bold (bundled with other Candilix products, OFL)
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
F=TTFont('tools/candilix/fonts/Lato-Bold.ttf');gs=F.getGlyphSet();cm=F.getBestCmap();UPM=F['head'].unitsPerEm
def text(s,x,y,size,fill,track=0):
    k=size/UPM;o=[];
    for ch in s:
        g=gs[cm[ord(ch)]];p=SVGPathPen(gs,ntos=lambda v:('%.1f'%v).rstrip('0').rstrip('.'));g.draw(p)
        if p.getCommands(): o.append(f'<path transform="translate({x:.2f} {y}) scale({k:.5f} {-k:.5f})" d="{p.getCommands()}"/>')
        x+=g.width*k+track
    return f'<g fill="{fill}">'+''.join(o)+'</g>',x

def logo(w,h,colour=W,frac=.86):
    ic=h*frac;y=(h-ic)/2;sz=ic*.62
    def lay(sz,ic):
        a,x=text('CANDILIX',ic+sz*.35,h/2+sz*.36,sz,colour,sz*.04);b,x=text('DJ',x+sz*.22,h/2+sz*.36,sz,O,sz*.04);return a+b,x
    t,x=lay(sz,ic)
    if x>w: k=w/x;ic*=k;sz*=k;y=(h-ic)/2;t,x=lay(sz,ic)
    g=f'<g transform="translate(0 {y:.2f}) scale({ic/512:.5f})"><rect width="512" height="512" rx="102" fill="{O}"/>{mark(K)}</g>'
    return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}"><g transform="translate({(w-x)/2:.2f} 0)">{g}{t}</g></svg>'
def wr(p,s): open(p,'w').write(s)
R='res/images/'
for n in('mixxx','mixxx_macos','mixxx_ios'): wr(f'{R}icons/scalable/apps/{n}.svg',icon())
for s in(32,64,128,256,512): cairosvg.svg2png(icon().encode(),write_to=f'{R}icons/{s}x{s}/apps/mixxx.png',output_width=s,output_height=s)
def png(svg,w,h): return Image.open(io.BytesIO(cairosvg.svg2png(svg.encode(),output_width=w,output_height=h))).convert('RGBA')
def ico(p,svg):
    sizes=[16,24,32,48,64,128,256];d=[];
    for s in sizes: b=io.BytesIO();png(svg,s,s).save(b,'PNG');d.append(b.getvalue())
    # BMP for small sizes: old shell code and rc.exe want them
    im=[png(svg,s,s) for s in sizes];out=b'';off=6+16*len(sizes);blobs=[]
    for s,i,q in zip(sizes,im,d):
        if s<256:
            px=i.transpose(Image.FLIP_TOP_BOTTOM).tobytes('raw','BGRA');mask=b'\0'*(((s+31)//32*4)*s)
            q=struct.pack('<IiiHHIIiiII',40,s,s*2,1,32,0,len(px)+len(mask),0,0,0,0)+px+mask
        blobs.append(q)
    out=struct.pack('<HHH',0,1,len(sizes))
    for s,q in zip(sizes,blobs): out+=struct.pack('<BBBBHHII',s%256,s%256,0,0,1,32,len(q),off);off+=len(q)
    open(p,'wb').write(out+b''.join(blobs))
ico(R+'icons/ic_mixxx.ico',icon())
sym=lambda c:f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="30 30 430 450" width="32" height="32">{mark(c)}</svg>'

wr(R+'mixxx_logo.svg',logo(340,136,'#8d8f9a'))
for p,c in(('mixxx-icon-logo-symbolic.svg','#fff'),('mixxx-icon-logo-christmas.svg','#fff')): wr(R+p,logo(236,48,c))
for p,c in(('preferences/dark/ic_mixxx_symbolic.svg','#ffffff'),('preferences/light/ic_mixxx_symbolic.svg','#17181d'),('templates/ic_template_mixxx.svg',O)): wr(R+p,sym(c))
wr(R+'templates/logo_mixxx.svg',logo(360,140));cairosvg.svg2png(logo(346,139).encode(),write_to=R+'templates/logo_mixxx.png')
wr(R+'skins/LateNight/mixxx_logo_24px.svg',logo(110,24))
S='res/skins/'
for p,w,h in(('Deere/image/mixxx_logo.svg',107,25),('LateNight/classic/style/mixxx_logo.svg',162,42),('LateNight/classic/style/mixxx_logo_small.svg',74,24),('LateNight/palemoon/style/mixxx_logo.svg',160,40),('LateNight/palemoon/style/mixxx_logo_small.svg',74,24),('Tango/graphics/logo_102x24.svg',102,24),('Tango/graphics/logo_160x40.svg',160,40),('Tango/graphics/logo_102x24_grey.svg',102,24)): wr(S+p,logo(w,h))
cairosvg.svg2png(logo(208,48).encode(),write_to=S+'Shade/style/mixxx-icon-logo-symbolic.png')
# Windows installer pictures
def bmp(p,svg,w,h): i=png(svg,w,h).convert('RGB');i.save(p)
bmp(R+'mixxx_install_logo.bmp',logo(160,54).replace('<g transform','<rect width="160" height="54" fill="#17181d"/><g transform',1),160,54)
inner=lambda s:s[s.index('>')+1:-6]
# WiX draws black text over the white part, so only the edge is dark
bmp('packaging/wix/images/banner.bmp',f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 493 58"><rect width="493" height="58" fill="#fff"/><g transform="translate(437 7) scale(.0859)"><rect width="512" height="512" rx="102" fill="{O}"/>{mark(K)}</g></svg>',493,58)
sl,x=text('GENRES BOW TO NO ONE',0,0,9.5,O,.6)
bmp('packaging/wix/images/dialog.bmp',f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 493 312"><rect width="493" height="312" fill="#fff"/><rect width="164" height="312" fill="{K}"/><g transform="translate(37 70) scale(.17578)"><rect width="512" height="512" rx="102" fill="{O}"/>{mark(K)}</g><g transform="translate(12 176)">{inner(logo(140,30,W,.001)) if 0 else ""}</g>{text("CANDILIX",27,200,20,W,1)[0]}{text("DJ",68,224,20,O,1)[0]}<g transform="translate({82-x/2:.1f} 290)">{sl}</g></svg>',493,312)
for f,w,h in(('mixxx_logo.svg',160,40),('mixxx_logo_small.svg',110,24)): wr('res/skins/Candilix/theme/style/'+f,logo(w,h))
