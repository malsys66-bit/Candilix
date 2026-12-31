# go.sh editorMB effectsMB effectsSHA  : rebuilds everything from the live version
set -e; cd /home/claude/candweb; git checkout -q -- public; rm -f public/editor*.html public/effects-manual.html
python3 /home/claude/man/site.py "$@"; python3 /home/claude/man/build.py
python3 - <<'Q'
from pathlib import Path
W=Path('public'); O={'manual':('manual','Candilix DJ'),'editor':('editor-manual','Candilix Editor'),'effects':('effects-manual','Candilix Effects')}
for k in ('editor','effects'):
    p=W/f'{O[k][0]}.html'; t=p.read_text(); links=', '.join(f'<a href="{a}">{b}</a>' for q,(a,b) in O.items() if q!=k)+', <a href="Candilix-Plugins-Manual.pdf">Plugins (PDF)</a>'
    i=t.index('</section><div class="w man">'); p.write_text(t[:i]+f'<p class="others noprint">Other manuals: {links}</p>'+t[i:])
Q
