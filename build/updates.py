"""Every version and what was fixed in it. One list, used by the page /updates and by Check for Updates in the apps (versions.json).
For each release: add it on top of its list here, set its number in CURRENT, then run this file."""
import json,pathlib,re,html,datetime
W=pathlib.Path(__file__).resolve().parent.parent/'public'
CURRENT=dict(studio='0.1.3',dj='1.1.5',apex='2.4.2',editor='4.0.2',effects='1.0',expansion='1.1')
H={
'studio':('Candilix Studio','studio','Candilix DAW',[
 ('0.1.3','2027-01-01',['The screen follows the song while it plays.',
  'The tempo can be typed, stepped with arrows, turned with the mouse wheel or dragged.',
  'The tempo you set stays put when the song starts again.',
  'The magnifier zooms in and out while the song plays, and has - and + buttons.',
  'You can change instruments and presets while the song plays.',
  'Right-click an instrument in the arranger to open or replace it.',
  'Instrument windows such as APEX Pro stay in front of the arranger.',
  'A plugin\'s own presets show in the Presets menu, and can be picked again.',
  'The pattern list is grouped by instrument, and empty tracks are hidden.',
  'The five buttons beside the tempo say what they do, and if they are on or off.',
  'Check for updates lists what was fixed before you download.']),
 ('0.1.1','2026-12-30',['Tells you when there is a new version.','FL Studio\'s own plugin is left out of the plugin scan, because scanning it started the whole of FL Studio.']),
 ('0.1.0','2026-12-29',['First version.'])]),
'dj':('Candilix DJ','dj','Candilix DJ',[
 ('1.1.5','2027-01-01',['Check for Updates lists what was fixed in each new version before you download.']),
 ('1.1.4','2026-12-31',['Automix stays on decks 1 and 2.','Press play on a deck and the slider fades across to it.','Played songs leave the Automix list, and the next one loads.','Song pictures show in the Automix list.','Repeat starts switched off and has a name on its button.','The song list is always visible, also with 4 decks.']),
 ('1.1.3','2026-12-31',['Decks have names and an Eject button.','Only songs you add go into Automix, never a whole folder.','The Automix button is in the mixer.','Hidden decks stay empty.','The PC\'s microphone is left alone when the program starts.']),
 ('1.1.2','2026-12-30',['Tells you when there is a new version.','Check for Updates is in the Help menu.']),
 ('1.1.1','2026-12-29',['The waveforms move steadily, also with the Windows DirectSound driver.','Tempo and key are measured only while no music plays, so nothing slows down during a gig.','Has its own manual, which works without internet.'])]),
'apex':('APEX Pro and the Studio Pack','plugins','Studio Pack',[
 ('2.4.2','2026-12-30',['APEX Pro tells you when there is a new version.']),
 ('2.4.1','2026-12-29',['All six tabs always show: Notes, Scope, Spectrum, Wave, Filter and Envelope.','Notes brings the bigger piano roll back to its small size.'])]),
'editor':('Candilix Editor','editor','Candilix Editor',[('4.0.2','2026-12-31',['First version, built from Audacity 4.0.2.'])]),
'effects':('Candilix Effects','plugins#effects','Candilix Effects',[('1.0','2026-12-31',['First version, with 29 effects.'])]),
'expansion':('Candilix Expansion Pack','plugins','Expansion Pack',[
 ('1.1','2027-01-01',['Sounds that were too much alike are now clearly different: 1,892 in Session and 351 in FM Pro.','There is a small update if you have version 1.0.','A song that used a rebuilt sound plays the new one. Names and places are the same.']),
 ('1.0','2027-01-01',['First version.'])]),
}
NOTE={'apex':'The numbers are APEX Pro\'s. 2.4.2 comes in Studio Pack 1.4.2.'}
n=lambda v:tuple(map(int,v.split('.')))
def out():
    p=W/'versions.json';old=json.loads(p.read_text());new={'about':old['about']}
    for k,v in CURRENT.items():
        L=[r for r in H[k][3] if n(r[0])<=n(v)];assert L[0][0]==v,(k,v);short=''
        for f in L[0][2]:           # older versions of the apps show only this line
            if len(short)+len(f)+1>(108 if k=='apex' else 198): break
            short=(short+' '+f).strip()
        new[k]={'version':v,'new':short,'history':[{'version':a,'date':d,'fixes':f} for a,d,f in L]}
    t=json.dumps(new,indent=1,ensure_ascii=True)+'\n';assert len(t)<60000
    for k in new:
        if k!='about':
            for h in new[k]['history']: assert all(len(f)<=200 for f in h['fixes'])
    p.write_text(t)
    day=lambda d:(lambda x:f'{x.day} {x:%B %Y}')(datetime.date.fromisoformat(d))
    s='<section class="w head"><h1>Updates</h1><p>What was fixed and added in every version, newest first.</p></section>\n<section class="w log">'
    for k,(title,url,_,_) in H.items():
        s+=f'<article id="{k}"><header><h2>{title}</h2><a class="btn line" href="{url}">Get {new[k]["version"]}</a></header>'.replace('Get 2.4.2','Get the Studio Pack')+(f'<p class="fine">{NOTE[k]}</p>' if k in NOTE else '')
        for h in new[k]['history']: s+=f'<h3>{h["version"]} <time datetime="{h["date"]}">{day(h["date"])}</time></h3><ul>'+''.join(f'<li>{html.escape(f,quote=False)}</li>' for f in h['fixes'])+'</ul>'
        s+='</article>'
    s+='</section>\n<section class="info"><div class="w"><h2>How to update</h2><div class="cols"><div><h3>Ask the app</h3><p>In Candilix Studio and Candilix DJ, open <b>Help</b> and choose <b>Check for updates</b>. In APEX Pro it is under <b>Setup</b>.</p></div><div><h3>Install it</h3><p>Save your work, close the app and run the new installer. It replaces the old version and keeps your songs and settings.</p></div></div></div></section>'
    b=(W/'studio.html').read_text();T='Candilix updates: what is fixed in every version';D='Bug fixes and new features in every version of Candilix Studio, Candilix DJ, Candilix Editor and the Candilix plugins.'
    h=b[:b.index('<main')]
    for a,c in ((r'<title>.*?</title>',f'<title>{T}</title>'),(r'(<meta name="description" content=")[^"]*',r'\g<1>'+D),(r'(og:title" content=")[^"]*',r'\g<1>'+T),(r'(og:description" content=")[^"]*',r'\g<1>'+D),(r'<meta name="keywords"[^>]*>',''),(r'<script type="application/ld\+json">.*?</script>','')): h=re.sub(a,c,h,flags=re.S)
    h=h.replace('candilix.co.uk/studio','candilix.co.uk/updates').replace(' aria-current=page','').replace('<a href="updates">','<a href="updates" aria-current=page>')
    (W/'updates.html').write_text(h+'<main id="main">'+s+'</main>'+b[b.index('</main>')+7:])
    return new
if __name__=='__main__': out();print('ok')
