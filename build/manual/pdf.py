from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
    b=pw.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox']); q=b.new_page(viewport={'width':794,'height':1123}); q.goto('file:///home/claude/mb/manual.html'); q.wait_for_timeout(1500)
    for r in q.evaluate("[...document.querySelectorAll('.pg')].map((p,i)=>{const b=p.querySelector('.bd');if(!b)return null;const f=p.querySelector('.ft').getBoundingClientRect().top,k=Math.max(...[...b.querySelectorAll('*')].map(e=>e.getBoundingClientRect().bottom)),w=[...b.querySelectorAll('*')].filter(e=>e.getBoundingClientRect().right>p.getBoundingClientRect().right-60).length;return [i+1,p.querySelector('h1').textContent,Math.round(f-k),w]}).filter(Boolean)"): print(r[0],r[1],'space',r[2],'WIDE' if r[3] else '','<<<<<' if r[2]<4 else '')
    q.pdf(path='Candilix-Plugins-Manual.pdf',prefer_css_page_size=True,print_background=True,outline=False); b.close()
