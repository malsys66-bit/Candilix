import sys,threading,http.server,functools,pathlib
from playwright.sync_api import sync_playwright
R='/home/claude/candweb/public'
class H(http.server.SimpleHTTPRequestHandler):
    def translate_path(s,p):
        q=super().translate_path(p); return q+'.html' if not pathlib.Path(q).exists() and pathlib.Path(q+'.html').exists() else q
    def log_message(s,*a): pass
sv=http.server.ThreadingHTTPServer(('127.0.0.1',8123),functools.partial(H,directory=R)); threading.Thread(target=sv.serve_forever,daemon=True).start()
pages='index studio dj editor plugins try about manual editor-manual effects-manual donate 404'.split()
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome')
    for w in (1280,390):
        g=b.new_page(viewport={'width':w,'height':900}); bad=[]; g.on('response',lambda r: bad.append(r.url) if r.status>=400 else None)
        for n in pages:
            g.goto(f'http://127.0.0.1:8123/{n if n!="index" else ""}'); g.wait_for_timeout(300)
            g.evaluate("document.querySelectorAll('img').forEach(i=>i.loading='eager')"); g.wait_for_timeout(500)
            o=g.evaluate("[document.documentElement.scrollWidth,innerWidth,[...document.querySelectorAll('a[href^=\"#\"]')].filter(a=>!document.getElementById(a.hash.slice(1))).map(a=>a.hash)]")
            if o[0]>o[1] or o[2]: print(w,n,o)
            if n in sys.argv[1:]: g.screenshot(path=f'/tmp/s-{n}-{w}.png',full_page=True)
        # cross-page anchors
        if w==1280:
            for n in pages:
                t=pathlib.Path(R,n+'.html').read_text()
                import re
                for a,h in set(re.findall(r'href="([a-z-]+)#([a-z0-9-]+)"',t)):
                    if f'id="{h}"' not in pathlib.Path(R,a+'.html').read_text() and f'id={h}' not in pathlib.Path(R,a+'.html').read_text(): print('missing',n,a,h)
        print(w,'bad',set(bad))
    if 'pdf' in sys.argv:
        g=b.new_page()
        for n,o,t in (('editor-manual','Candilix-Editor-Manual','Candilix Editor manual'),('effects-manual','Candilix-Effects-Manual','Candilix Effects manual')):
            g.goto(f'http://127.0.0.1:8123/{n}'); g.evaluate("document.querySelectorAll('img').forEach(i=>i.loading='eager')"); g.wait_for_timeout(1500)
            g.pdf(path=f'{R}/{o}.pdf',prefer_css_page_size=True,print_background=True,display_header_footer=True,header_template='<span></span>',footer_template=f'<div style="font:9px Lato,Arial;width:100%;padding:0 15mm;color:#555;display:flex;justify-content:space-between"><span>{t}</span><span class="pageNumber"></span></div>',tagged=True,outline=True)
    b.close()
