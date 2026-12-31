import re,pathlib,html
W=pathlib.Path('/home/claude/brand/web'); S=pathlib.Path('/home/claude/www')
REL='https://github.com/malsys66-bit/candilix/releases/download/downloads/'
old=(W/'index.html').read_text(); plug=(W/'plugins.html').read_text()
NAV=(('studio','Studio (DAW)'),('dj','Candilix DJ'),('editor','Editor'),('plugins','Plugins'),('try','Try it'),('about','About'),('manual','Manual'),('donate','Donate'))
def top(cur): return '<a class="brand" href="./"><img src="assets/logo.png" alt="" width="44" height="44">Candilix</a><nav aria-label="Main">'+''.join(f'<a href="{u}"{" aria-current=page" if u==cur else ""}>{n}</a>' for u,n in NAV)+'</nav>'
NOTE={'st':'Candilix Studio is a modified version of Lemon Studio, and is not made or endorsed by the Lemon Studio project.','ai':'The people and places in the film are AI-generated.','dj':'Candilix DJ is a modified version of Mixxx, and is not made or endorsed by the Mixxx project.','pl':'VST is a trademark of Steinberg Media Technologies GmbH. FL Studio is a trademark of Image-Line. Neither company makes or endorses these plugins.'}
def daw(t):
    for a,b in (('It runs inside FL Studio or on its own','It runs inside the Candilix DAW, FL Studio or on its own'),('The plugins are made for FL Studio. They may load','The plugins are made for the Candilix DAW and FL Studio. They may load')):
        assert a in t,a; t=t.replace(a,b)
    return t
TUBE='<section class="tube noprint"><div class="w"><div><h2>More updates and music</h2><p>Subscribe to my YouTube channel, DJ Candilix, for the latest on the Candilix apps and plugins, and my own music.</p></div><a class="btn" href="https://www.youtube.com/channel/UCNGYlx14elXYjPKMHumppEQ?sub_confirmation=1" rel="noopener">Subscribe on YouTube</a></div></section>\n'
def page(path,title,desc,main,js=(),notes=('dj',),cls=''):
    url='https://candilix.co.uk/'+path
    return f'''<!DOCTYPE html>
<html lang="en-GB"><head><meta charset="utf-8"><title>{title}</title><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="description" content="{desc}"><link rel="canonical" href="{url}"><meta property="og:title" content="{title}"><meta property="og:description" content="{desc}"><meta property="og:type" content="website"><meta property="og:url" content="{url}"><meta property="og:image" content="https://candilix.co.uk/assets/share-film.jpg"><meta name="twitter:card" content="summary_large_image"><meta name="theme-color" content="#17181d"><link rel="icon" href="assets/logo.png"><link rel="apple-touch-icon" href="assets/logo.png"><link rel="preload" href="assets/bowlby-400.woff2" as="font" type="font/woff2" crossorigin><link rel="stylesheet" href="style.css"><link rel="stylesheet" href="home.css"></head><body class="{cls}">
<a class="skip" href="#main">Skip to the content</a>
<header class="w top">{top(path)}</header>
<main id="main">{main}</main>
{TUBE}<footer><div class="w"><p>© 2026 DJ Candilix AKA Big Mark. <a href="mailto:DJ_Candilix@outlook.com">DJ_Candilix@outlook.com</a></p><p>This site sets no cookies of its own and has no trackers. Cloudflare, which protects it, checks that visitors are human and sets a security cookie to remember that. {' '.join(NOTE[n] for n in notes)}</p></div></footer>
{''.join(f'<script src="{j}"></script>' for j in js)}
</body></html>
'''
terms=re.search(r'<dialog.*?</dialog>',plug,re.S).group(0).replace('The software is made for FL Studio on 64-bit','The software is made for the Candilix DAW and FL Studio on 64-bit')
for a,b in (('Brass80, Keys and Sampler are copyright','Brass80, Keys, Sampler and Chord Studio are copyright'),('the Candilix Plugin Suite, Candilix Stems or the Candilix AI Pack','the Candilix Plugin Suite, AI Pack, Studio Pack, Chord Studio, FM Pro or Session'),('Reggae Keys, Stems and the Candilix Connector are','Reggae Keys, Stems, FM Pro, Session, Strike, EQ, Dub Echo, Strings, Drums, Acid, Pump, Finisher and the Candilix Connector are')):
    assert a in terms,a; terms=terms.replace(a,b)
LIVE=True   # True once the files are on the GitHub release
DJBTN=f'<a class="btn" href="{REL}Candilix.DJ.1.1.4.Setup.msi">Download Candilix DJ</a>'
if not LIVE: DJBTN='<button class="btn" type="button" disabled>Download coming soon</button>'
STBTN='<button class="btn" type="button" disabled>Download coming soon</button>' if not LIVE else f'<a class="btn" href="{REL}Candilix.Studio.0.1.1.Setup.msi">Download Candilix Studio</a>'
def pack(t,p,key,btn,small,extra=''):
    if not LIVE: return f'<div class="pack"><h3>{t}</h3><p>{p}</p><button class="btn" type="button" disabled>Download coming soon</button><small>{small}</small></div>'
    return f'<div class="pack"><h3>{t}</h3><p>{p}</p><button class="btn" type="button" data-get="{key}">{btn}</button>{extra}<small>{small}</small></div>'
scenes=(('studio','Open the Candilix DAW'),('plugins','Get the plugins'),('dj','Meet Candilix DJ'),('dj#screen','See the big screen'),('about','Meet Big Mark'))
home=f'''<section class="film" aria-label="Film with music by DJ Candilix: a songwriter with Candilix Studio, a producer with the plugins, a DJ booth, a packed club and a rainy night street"><video id="film" muted loop playsinline data-src="assets/film-5.mp4" data-small="assets/film-small-5.mp4" poster="assets/film-poster-4.jpg" width="1600" height="900" aria-hidden="true" tabindex="-1"></video>
<div class="rooms">{''.join(f'<a class="room" href="{u}" data-scene="{i}"><span class="btn">{t}</span></a>' for i,(u,t) in enumerate(scenes))}</div>
<button class="pause" id="pause" type="button" aria-label="Pause the film"><svg viewBox="0 0 24 24" width="24" height="24" aria-hidden="true"><path class="pa" d="M7 5h4v14H7zM13 5h4v14h-4z"/><path class="pl" d="M8 5l11 7-11 7z"/></svg><b>Play the film</b></button><button class="sound" id="sound" type="button" aria-pressed="false"><svg viewBox="0 0 24 24" width="24" height="24" aria-hidden="true"><path d="M4 9v6h4l5 4V5L8 9z"/><path class="on" d="M16 8.5a5 5 0 010 7M18.5 6a8.500 8.500 0 010 12" fill="none" stroke="currentColor" stroke-width="2"/><path class="mu" d="M16 9l5 6M21 9l-5 6" fill="none" stroke="currentColor" stroke-width="2"/></svg><b>Turn sound on</b></button><p class="song">Song: <span id="song">Chasing Sunsets</span></p></section>
<section class="w intro"><h1>Genres Bow to No One</h1><div><p>Candilix makes free music software for Windows, built in Manchester by DJ Candilix AKA Big Mark. Write a song in the Candilix DAW, shape it with the plugins, and play it out with Candilix DJ. It's all free.</p><div class="row"><a class="btn" href="#download">Go to the downloads</a><a class="btn line" href="try">Try it in your browser</a></div></div></section>
<div class="check" aria-hidden="true"></div>
<section class="w feature flip"><img src="assets/daw/arranger.webp" width="1600" height="900" alt="Candilix Studio with a house track laid out along the timeline" loading="lazy"><div><h2>The Candilix DAW</h2><p>Candilix Studio is a free DAW, similar to FL Studio. Make a whole track in one place. Tap in a beat, draw a melody, lay out the song and mix it. It runs your plugins too.</p><a class="btn line" href="studio">See the studio</a></div></section>
<section class="w feature"><img src="assets/apex-3.webp" width="1500" height="1000" alt="Candilix APEX Pro, a synth with wooden sides, orange dials, a piano roll and a keyboard" loading="lazy"><div><h2>Thirty-one plugins</h2><p>Synths, drums, basses, chords, effects and a stem splitter, made for the Candilix DAW and FL Studio on Windows. Use them in anything you make, including music you sell.</p><a class="btn line" href="plugins">See the plugins</a></div></section>
<section class="w feature flip"><img src="assets/dj/clean.webp" width="1600" height="900" alt="Candilix DJ with two songs loaded, a kaleidoscope picture in the middle and the next song list" loading="lazy"><div><h2>Candilix DJ</h2><p>Mix music, music videos and karaoke on a Windows PC, and send the pictures to a TV or projector. It suggests the next song by tempo and key, and Automix can run the night by itself.</p><a class="btn line" href="dj">See what it does</a></div></section>
<section class="get" id="download"><div class="w"><h2>Download</h2><div class="packs"><div class="pack"><h3>Candilix Studio 0.1</h3><p>The Candilix DAW. Free, and similar to FL Studio. An early version, for 64-bit Windows 10 and 11.</p>{STBTN}<small>9 MB installer. <a href="studio#install">How to install it</a></small></div><div class="pack"><h3>Candilix DJ 1.1.4</h3><p>The DJ program. For 64-bit Windows 10 and 11.</p>{DJBTN}<small>129 MB installer. <a href="manual#install">How to install it</a></small></div>{pack('Plugin Suite 1.1','Fifteen plugins and the APEX Pro app. The best place to start.','suite','Download the plugins','289 MB zip. <a href="plugins#download">More packs</a>')}</div>
<p class="warn">Windows shows a blue warning because the installers aren't digitally signed. If you got yours from this page, click <b>More info</b>, then <b>Run anyway</b>.</p></div></section>
<section class="about"><div class="w"><h2>Big Mark, from Manchester</h2><div><p>I'm a DJ, songwriter and producer, and I don't stick to one style. Candilix is the software I make along the way, and I share it free.</p><div class="row"><a class="btn" href="about">More about me</a><a class="btn line" href="mailto:DJ_Candilix@outlook.com">Email me</a></div></div></div></section>{terms}'''
(S/'index.html').write_text(page('','Candilix: free music software for Windows','A free DAW similar to FL Studio, 31 plugins and DJ software for Windows, made in Manchester by DJ Candilix AKA Big Mark.',home,('film.js','downloads.js'),('ai','st','dj','pl'),'home'))
def feat(img,w,h,alt,t,*p): return f'<li><div class="cap"><img src="assets/dj/{img}.webp" width="{w}" height="{h}" alt="{alt}" loading="lazy"></div><h3>{t}</h3>'+''.join(f'<p>{x}</p>' for x in p)+'</li>'
from PIL import Image
def f2(img,alt,t,*p): w,h=Image.open(S/f'assets/dj/{img}.webp').size; x=feat(img,w,h,alt,t,*p); return x.replace('<li>','<li id="screen">',1) if img=='second' else x
dj=f'''<section class="w head"><h1>Candilix DJ</h1><p>Free DJ software for Windows. Music, video and karaoke, from the first song to the last dance.</p><div class="row" style="margin-top:26px">{DJBTN}<a class="btn line" href="manual">Read the manual</a></div><p class="fine">Version 1.1.4, 129 MB, for 64-bit Windows 10 and 11.</p></section>
<section class="w"><img class="wide" src="assets/dj/clean.webp" width="1600" height="900" alt="The Candilix DJ screen: waveforms, two decks, a mixer, folders, a kaleidoscope and the next song list"></section>
<section class="w list"><h2>What it does for you</h2><ul class="grid two">
<li><div class="cap"><img src="assets/dj/autofade.webp" width="1000" height="563" alt="The mixer with the Auto Fade button on and the slider halfway between two decks" loading="lazy"></div><h3>Fades for you</h3><p>Press play on a deck and the slider moves across to it. The old song fades out and makes room for the next one. Take the slider yourself whenever you like.</p></li>
<li><div class="cap"><img src="assets/dj/automix2.webp" width="1000" height="563" alt="The Automix list with a cover picture for each song" loading="lazy"></div><h3>Runs the night on its own</h3><p>Drag songs into Automix and it mixes them one after the other on decks 1 and 2, so you can take a break.</p></li>
{f2('next2','The Next Song list with match, tempo, key and reason','Picks the next song','It checks your whole collection against the song that is playing and lists the best matches by tempo and key, with the reason for each.')}
{f2('second','The second screen showing a kaleidoscope and the song title','Fills the big screen','Videos and karaoke words go to a second screen. When a song has no video, a kaleidoscope moves to the beat with the title underneath.')}
{f2('msgdlg','The message window with party backgrounds','Says happy birthday','Type a message, choose a background for a birthday, wedding, engagement or venue, and show it between songs.')}
{f2('skins','Eight colour schemes for Candilix DJ','Suits the room','Eight skins, from dark club colours to a light one for daytime.')}
{f2('controllers','The list of DJ controllers','Knows your controller','Layouts for 160 DJ controllers are built in. Plug in a match and it sets itself up.')}
{f2('files2','The folders window with songs in green, karaoke in yellow and videos in red','Shows your folders','Browse your drives as you do in Windows and drag songs onto a deck. Music is green, karaoke is yellow and video is red.')}
</ul></section>
<section class="get"><div class="w split"><div><h2>Get Candilix DJ</h2><p>It plays MP3, FLAC, WAV, MP4 and CDG karaoke, and Automix finds good points to blend one song into the next.</p></div><div><div class="row">{DJBTN.replace('class="btn"','class="btn dark"')}<a class="btn line" href="donate">Support it</a></div><p class="warn">Windows shows a blue warning because the installer isn't digitally signed. If you got yours from this page, click <b>More info</b>, then <b>Run anyway</b>.</p></div></div></section>
<section class="info"><div class="w"><h2>Free, and open source</h2><div class="cols"><div><h3>What it costs</h3><p>Nothing. Candilix DJ is run on a not-for-profit basis. <a href="donate">Donations</a> are voluntary and go towards running costs, equipment and testing.</p></div><div><h3>Where it comes from</h3><p>It is built on Mixxx 2.5.7 and uses the same licence, the GNU GPL. The <a href="https://github.com/malsys66-bit/candilix/tree/candilix">source code is on GitHub</a>.</p></div></div></div></section>'''
(S/'dj.html').write_text(page('dj','Candilix DJ: free DJ software for Windows','Mix music, video and karaoke, with next-song suggestions, Automix, a second screen and 160 controller layouts.',dj))
# plugins
grids=re.search(r'<section class="w list">.*?</section>',plug,re.S).group(0)
more=lambda t,items:f'<h3 class="grp">{t}</h3><ul class="grid">'+''.join(f'<li class="txt"><h3>{a}</h3><p>{b}</p></li>' for a,b in items)+'</ul>'
extra=more('In the Studio Pack',(('Strike','Plucks, mallets, steel pans and bells, worked out note by note with no samples.'),('Drums','Sixteen drums made from scratch, 72 beats and a song builder.'),('Acid','An acid bass machine with a 16-step sequencer.'),('Strings','A 1970s style string ensemble with the famous swirl.'),('Dub Echo','Tape echo, spring reverb and shimmer. Hold Throw to catch one word.'),('EQ','Cuts only when a sound turns harsh or boomy.'),('Pump','Pumping, gating and wobble in time with your song.'),('Finisher','Warmth, glue and loudness for a finished track, with one-button mastering.')))+more('On their own',(('Chord Studio','Over 300 chord progressions, sorted by mood and style. Lock the chords you like and ask for new ones around them.'),('FM Pro','A six-operator FM synth with 19 original sounds. It also opens .syx banks.'),('Session','Real recorded instruments and drum kits, and it plays any SFZ soundbank.')))
grids=grids.replace('</section>',extra+'</section>')
info=re.search(r'<section class="info">.*?</section>',plug,re.S).group(0)
sha={l.split()[1]:l.split()[0] for l in open('/tmp/sha.txt')}
det=re.search(r'<details>.*?</details>',info,re.S).group(0)
newdet=re.sub(r'<p>Many of these.*?</p>',f'<p>Many of these plugins are open source, under the GNU GPL or AGPL. '+(f'<a href="{REL}Candilix-Plugins-Source-Code-4.zip">Download the source code</a> (103 MB zip).' if LIVE else 'The source code will be here with the downloads.')+f'</p>',det,count=1,flags=re.S)
newdet=re.sub(r'(<p>[^<]*(<b>)?SHA-256.*)</details>',''.join(f'<p>SHA-256, {n}:<br><code>{h}</code></p>' for n,h in sha.items() if n.endswith('.zip') and 'Source' not in n)+'</details>',newdet,flags=re.S)
newdet=newdet.replace('Full credits are in the manual.','Full credits for every plugin are in the manual.')
info=info.replace(det,newdet)
pl=f'''<section class="w head"><h1>Thirty-one plugins. All free.</h1><p>Made for the Candilix DAW and FL Studio on Windows 10 and 11, by DJ Candilix. Use them in anything, including music you sell.</p><p>No DAW yet? <a href="studio">Get the Candilix DAW</a>. It's free, and similar to FL Studio.</p></section>
<section class="get" id="download"><div class="w"><h2>Get them</h2><div class="packs">
{pack('Plugin Suite 1.1','Fifteen plugins and the APEX Pro app. Install this first.','suite','Download the suite','289 MB zip')}
{pack('AI Pack 1.1','Adds DnB, Reggae and Stems, and updates APEX Pro, Rack, Talkbox 3 and VoxSong. Its AI button lets you describe a sound in words.','pack','Download the AI Pack','209 MB zip')}
{pack('Studio Pack 1.4.2','Eight more plugins for drums, bass, strings and mastering, and the newest APEX Pro, now with its own piano roll. Install it after the other two.','studio','Download the Studio Pack','38 MB zip')}
{pack('Chord Studio 1.2','Writes chords, bass lines and rhythms in eleven styles, then drags them into the Candilix DAW or FL Studio. Works without the other packs.','chord','Download Chord Studio','238 MB zip. <a href="try">Try its chords here</a>')}
{pack('FM Pro 1.1','A six-operator FM synth. Works on its own.','fm','Download FM Pro','4 MB zip')}
{pack('Session 1.2','Over 250 sounds: real pianos, strings, harps, saxes and drum kits, plus 19 beat kits from 808 to UK Garage. It comes in three parts. Install them in order.','session','Download part 1','286 MB, 167 MB and 196 MB zips','<button class="btn line second" type="button" data-get="session2">Download part 2</button><button class="btn line second" type="button" data-get="session3">Download part 3</button>')}
</div><ol><li>Right-click each zip, choose <b>Extract All</b>, then run the Setup file inside.</li><li>The <a href="studio">Candilix DAW</a> finds them by itself when it starts. In FL Studio, go to <b>Options &gt; Manage plugins &gt; Find installed plugins</b>.</li></ol><p style="margin-top:22px"><a class="btn line" href="Candilix-Plugins-Manual.pdf">Open the user manual (PDF)</a></p><p class="warn">It covers every plugin, and how to use them in the Candilix DAW and FL Studio.</p></div></section>
{grids}{info}{terms}'''
pl=pl.replace('assets/apex.webp','assets/apex-3.webp').replace('wooden sides, orange dials and a keyboard','wooden sides, orange dials, a piano roll and a keyboard')
(S/'plugins.html').write_text(daw(page('plugins','Free plugins for the Candilix DAW and FL Studio','Thirty-one free synths, chords, drums and effects for the Candilix DAW and FL Studio on Windows.',pl,('downloads.js',),('pl',))))
# music
hero=re.search(r'<section class="hero">.*?</section>',old,re.S).group(0).replace('<h1>Genres Bow to No One</h1>','<h1>Music</h1>')
def tryit(h):
    h=h.replace('<section class="hero">','<section class="hero" id="try">').replace('<h1>Music</h1>','<h1>Try it with me</h1>')
    panel='''<div class="choose"><fieldset class="picks"><legend>Your instrument</legend><div class="chips" id="voices"></div><label class="band"><input type="checkbox" id="band"> The band plays it too</label></fieldset><div class="two"><fieldset class="picks"><legend>Ready-made chords</legend><div class="chips" id="sets"></div></fieldset><fieldset class="picks"><legend>Drum kit</legend><div class="chips" id="kits"></div></fieldset></div></div><section class="picker" aria-labelledby="ph"><h2 id="ph">Choose your own chords</h2><p id="picked" class="sr" aria-live="polite"></p><fieldset class="picks"><legend class="sr">Bar</legend><div class="slots" id="slots">'''+''.join(f'<label><input type="radio" name="bar" value="{n}" aria-label="Bar {n+1}"><small>Bar {n+1}</small><b></b></label>' for n in range(4))+'''</div></fieldset><div class="nt"><fieldset class="picks"><legend>Note</legend><div class="grid" id="roots"></div></fieldset><fieldset class="picks"><legend>Type</legend><div class="grid" id="types"></div></fieldset></div></section><h2 class="join">Join in</h2><div class="pads" id="pads" role="group" aria-label="Chord pads"></div>'''
    h=h.replace('<div class="keys" id="keys"',panel+'<div class="keys" id="keys"')
    return re.sub(r'<p class="hint">.*?</p>','<p class="hint">Turn the dial to a groove and press play. To change the chords, pick a ready-made set, or tap a bar and choose a note and a type. The pads play whole chords and the band follows you, and every key fits.<span class="pc"> On a computer, 1 to 0 play the pads and the letters play the keys.</span> The ready-made chords follow the styles in <a href="plugins">Candilix Chord Studio</a>.</p><p class="hint">These are real recordings: a drum kit, bass guitar, double bass, Steinway grand, electric piano, guitar, strings, brass, saxes, harmonica, harps, mallets and steel drum. Many come from the <a href="https://github.com/sgossner/VCSL">Versilian Community Sample Library</a>, and the drum kits you can pick are from <a href="https://mixpit.nl/info">Mixpit</a>. The organ and clavinet are modelled, and the synths are synths. Electric piano: <a href="https://github.com/sfzinstruments/jlearman.jRhodes3d">jRhodes3d by Jeff Learman</a>, trimmed and used under <a href="https://creativecommons.org/licenses/by/4.0/">CC BY 4.0</a>.</p>',h,flags=re.S)
(S/'try.html').write_text(page('try','Try it with me: play Candilix in your browser','Pick a groove, an instrument and some chords from Candilix Chord Studio, then join in.',tryit(hero),('synth.js',),('pl',)))
for f in ('music.html','site.js'): (S/f).unlink(missing_ok=True)
(S/'_redirects').write_text('/music /try 301\n')
ab=re.search(r'<section class="about".*?</section>',old,re.S).group(0)
abp=["<p>I'm DJ Candilix, also known as Big Mark. I'm a DJ, songwriter and producer, and I don't stick to one style.</p>","<p>Candilix is my set of tools for making and playing music: a free DAW for writing tracks, plugins for shaping them, and a DJ program for playing them out. They're all free.</p>","<p>Found a problem, or got an idea? Email <a href='mailto:DJ_Candilix@outlook.com'>DJ_Candilix@outlook.com</a>.</p>"]
(S/'synth.js').write_text(pathlib.Path('/home/claude/synth5.js').read_text())
import shutil; (S/'assets/snd').mkdir(exist_ok=True); [shutil.copy(f,S/'assets/snd') for f in pathlib.Path('/home/claude/sndout').glob('*.mp3') if f.name=='drums-1.mp3' or f.name.endswith('-2.mp3')]
def d2(n,alt,t,p): return f'<li><div class="cap"><img src="assets/daw/{n}.webp" width="1600" height="900" alt="{alt}" loading="lazy"></div><h3>{t}</h3><p>{p}</p></li>'
st=f'''<section class="w head"><h1>Candilix Studio</h1><p>The Candilix DAW: a free DAW for Windows, similar to FL Studio. Make the beat, write the tune, build the song and mix it.</p><div class="row" style="margin-top:26px">{STBTN}<a class="btn line" href="try">Try some chords first</a></div><p class="fine">Version 0.1, 9 MB, for 64-bit Windows 10 and 11. This is an early version, so some buttons are greyed out. Keep copies of your songs.</p></section>
<section class="w"><img class="wide" src="assets/daw/arranger.webp" width="1600" height="900" alt="The arranger in Candilix Studio, with drums, bass, chords and melody laid out along a timeline"></section>
<section class="w list"><h2>From first beat to finished track</h2><ul class="grid two">
{d2('steps','The step sequencer with kick, clap, hat, shaker and rim rows','Tap in a beat','Click the steps to place each drum. Add any instrument with one press.')}
{d2('roll','The piano roll with orange notes making chords','Draw the notes','Write chords and melodies in the piano roll. You can see every note and drag it anywhere.')}
{d2('arranger','Coloured patterns arranged along a timeline','Build the song','Paint your patterns along the timeline: intro, groove, break and drop.')}
{d2('mixer','The mixer with a fader for each track','Mix it','Every track has its own fader, ten effect slots and an EQ.')}
</ul></section>
<section class="get"><div class="w split"><div><h2>Bring your plugins</h2><p>It comes with 28 instruments and effects, and runs VST3, VST2 and CLAP plugins, including the Candilix ones.</p></div><div><div class="row"><a class="btn dark" href="plugins">See the plugins</a></div><p class="warn">It opens FL Studio .flp songs (work on a copy) and saves WAV, MP3, FLAC, OGG and MIDI.</p></div></div></section>
<section class="info" id="install"><div class="w"><h2>Before you start</h2><div class="cols"><div><h3>Install it</h3><p>Run the installer. If Windows shows a blue warning, click <b>More info</b>, then <b>Run anyway</b>. It appears because the installer isn't digitally signed.</p></div><div><h3>First start</h3><p>Click <b>Options</b>, then <b>Audio settings</b>, and choose your speakers. It finds your plugins by itself.</p></div><div><h3>Is it ready for real work?</h3><p>Not yet. Enjoy it and tell me what breaks, but keep your main program for anything important.</p></div><div><h3>Where it comes from</h3><p>It is built on Lemon Studio by ItsAlphaNeon and contributors, under the GNU GPL. The <a href="https://github.com/malsys66-bit/Candilix-Studio">source code is on GitHub</a>.</p></div></div></div></section>'''
(S/'studio.html').write_text(page('studio','Candilix Studio: a free DAW similar to FL Studio','The free Candilix DAW for Windows, similar to FL Studio: step sequencer, piano roll, arranger, mixer and plugin support.',st,(),('st','pl')))
(S/'about.html').write_text(page('about','About Big Mark, DJ Candilix','A DJ, songwriter and producer from Manchester.',f'''<section class="w aboutpg"><img src="assets/street-2.jpg" width="1600" height="690" alt="A record shop with a Big Mark neon sign on a rainy night"><h1>Big Mark, from Manchester</h1><div class="txtcol">{''.join(abp)}</div><div class="row"><a class="btn" href="./#download">Go to the downloads</a><a class="btn line" href="mailto:DJ_Candilix@outlook.com">Email me</a></div></section>''',(),('ai',)))
# existing pages: shared menu
for f in ('manual','donate'):
    p=pathlib.Path(f'/home/claude/manual/site/{f}.html').read_text(); p=re.sub(r'<div class="w top">.*?</nav></div>',lambda m:'<header class="w top">'+top(f)+'</header>',p,count=1,flags=re.S); (S/f'{f}.html').write_text(p)
p=pathlib.Path('/home/claude/manual/site/404.html').read_text(); p=re.sub(r'<div class="w top">.*?</nav></div>',lambda m:'<header class="w top">'+re.sub(r'(href|src)="(?!mailto)(?:\./)?',r'\1="/',top(''))+'</header>',p,count=1,flags=re.S).replace('<a class="btn" href="/manual">Go to the manual</a>','<a class="btn" href="/">Go to the front page</a>'); (S/'404.html').write_text(p)
(S/'_headers').write_text((W/'_headers').read_text().replace(' frame-src https://www.youtube-nocookie.com;','').replace("font-src 'self';","font-src 'self'; media-src 'self' blob:;"))
(S/'sitemap.xml').write_text('<?xml version="1.0" encoding="UTF-8"?><urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">'+''.join(f'<url><loc>https://candilix.co.uk/{u}</loc></url>' for u in ('',*[n[0] for n in NAV]))+'</urlset>')
js=(W/'downloads.js').read_text().split('\n')
(S/'downloads.js').write_text(f'''// The plugin downloads: one place for names and addresses.
const FILES = "{REL}";
const LINKS = {{ suite: "Candilix-Plugin-Suite-1.1.zip", pack: "Candilix-AI-Pack-1.1.zip", studio: "Candilix-Studio-Pack-1.4.2.zip", chord: "Candilix-Chord-Studio-1.2.zip", fm: "Candilix-FM-Pro-1.1.zip", session: "Candilix-Session-1.0.zip", session2: "Candilix-Session-1.1-Update.zip", session3: "Candilix-Session-1.2-Update.zip" }};
const NAMES = {{ suite: "Candilix Plugin Suite 1.1, 289 MB", pack: "Candilix AI Pack 1.1, 209 MB", studio: "Candilix Studio Pack 1.4.2, 38 MB", chord: "Candilix Chord Studio 1.2, 238 MB", fm: "Candilix FM Pro 1.1, 4 MB", session: "Candilix Session, part 1, 286 MB", session2: "Candilix Session, part 2, 167 MB", session3: "Candilix Session, part 3, 196 MB" }};
'''+re.sub(r'\bbox\b','dlg','\n'.join(l for l in js if l.startswith(('const box','document.querySelectorAll("[data-get','ok.onchange','go.onclick'))))+'\n')
(S/'film.js').write_text('''// The links ride along with the scenes: this repeats the film camera's own path.
const v = document.getElementById("film"), rooms = [...document.querySelectorAll(".room")], pause = document.getElementById("pause"), sound = document.getElementById("sound"), song = document.getElementById("song"), box = v.parentElement;
const T = 50, N = 5, SONGS = ["Chasing Sunsets", "Smooth Glide", "Take Me Slow", "We've Had a Pill", "I'm Still Here"], still = matchMedia("(prefers-reduced-motion: reduce)");
let stopped = still.matches, held = false, now = -1;
const cam = t => { const u = N * t / T; return u - .8 * Math.sin(2 * Math.PI * u) / (2 * Math.PI); };
function place() {
  const w = box.clientWidth, h = box.clientHeight, vw = Math.max(w, h * 16 / 9), t = v.currentTime % T, c = cam(t);
  rooms.forEach((a, i) => {
    let d = i - c; d -= N * Math.round(d / N);
    const x = w / 2 + d * vw * 1.1, half = vw * .54;
    a.style.width = 2 * half + "px"; a.style.transform = `translateX(${x - half}px)`; a.style.visibility = x + half < 0 || x - half > w ? "hidden" : "visible";
  });
  const k = Math.round(N * t / T) % N; if (k !== now) { now = k; song.textContent = SONGS[k]; }
}
const sync = () => {
  if (v.src) stopped || held ? v.pause() : v.play().catch(() => {});
  box.classList.toggle("off", stopped); pause.setAttribute("aria-label", stopped ? "Play the film" : "Pause the film");
  box.classList.toggle("loud", !v.muted); sound.setAttribute("aria-pressed", String(!v.muted)); sound.querySelector("b").textContent = v.muted ? "Turn sound on" : "Turn sound off";
};
// Browsers that need it get the whole film first, so it loops and jumps to scenes everywhere.
(async () => {
  const url = innerWidth < 760 ? v.dataset.small : v.dataset.src;
  try { const r = await fetch(url, { headers: { Range: "bytes=0-1" } });
    if (r.status === 206) v.src = url; else v.src = URL.createObjectURL(await r.blob());
  } catch (e) { v.src = url; }
  sync();
})();
(function loop() { place(); requestAnimationFrame(loop); })();
pause.onclick = () => { stopped = !stopped; sync(); };
sound.onclick = () => { v.muted = !v.muted; v.volume = .8; if (!v.muted) stopped = false; sync(); };
// With the sound off, hold the film while someone aims at a button. The Tab key always holds it.
rooms.forEach((a, i) => { const b = a.firstElementChild;
  b.onpointerenter = e => { if (e.pointerType === "mouse" && v.muted) { held = true; sync(); } }; b.onpointerleave = () => { held = false; sync(); };
  a.onfocus = () => { if (a.matches(":focus-visible")) { held = true; v.currentTime = i * T / N; sync(); } }; a.onblur = () => { held = false; sync(); };
});
new IntersectionObserver(([e]) => { if (!e.isIntersecting) v.pause(); else sync(); }).observe(box);
''')
(S/'home.css').write_text('''/* player */
.choose{display:grid;grid-template-columns:1fr 1fr;gap:20px clamp(20px,3vw,40px);margin-top:26px}.picks{border:0;margin:0;padding:0}.picks legend{font-weight:700;font-size:18px;padding:0 0 10px}.chips{display:flex;flex-wrap:wrap;gap:8px}.chip{position:relative;cursor:pointer}.chip input{position:absolute;opacity:0;inset:0}.chip span{display:flex;align-items:center;min-height:44px;padding:0 14px;border-radius:6px;background:#17181d;color:var(--soft)}.chip:hover span{color:#fff}.chip input:checked+span{background:var(--orange);color:#17181d;font-weight:700}.chip input:focus-visible+span{outline:3px solid #fff;outline-offset:2px}
.band{display:flex;align-items:center;gap:10px;margin-top:12px;min-height:44px;color:var(--soft);cursor:pointer}.band input{width:22px;height:22px;accent-color:var(--orange)}.sr{position:absolute;left:-999px}.picker{margin-top:26px;padding:20px clamp(14px,2vw,22px) 22px;border-radius:8px;background:#17181d}.picker h2,.join{font:700 21px/1.3 Lato,Arial;margin:0 0 12px}.join{margin-top:26px}
.slots{display:grid;grid-template-columns:repeat(4,1fr);gap:8px}.slots label{position:relative;display:grid;place-items:center;align-content:center;min-height:74px;border-radius:6px;background:#2a2c35;box-shadow:inset 0 0 0 2px transparent;cursor:pointer}.slots input{position:absolute;opacity:0;inset:0}.slots small{font-size:14px;color:var(--soft)}.slots b{font-size:21px}.slots label:has(input:checked){background:var(--orange);color:#17181d}.slots label:has(input:checked) small{color:#17181d}.slots label:has(input:focus-visible){outline:3px solid #fff;outline-offset:2px}.slots .now{box-shadow:inset 0 -6px 0 #fff}
.two{display:grid;gap:20px;align-content:start;min-width:0}.nt{display:grid;grid-template-columns:1fr 1fr;gap:18px clamp(20px,3vw,40px);margin-top:18px}.grid{display:grid;grid-template-columns:repeat(6,1fr);gap:8px}.grid .chip span{justify-content:center;padding:0 4px;background:#2a2c35;white-space:nowrap}.grid .chip input:checked+span{background:var(--orange)}
.list .grid{grid-template-columns:repeat(3,1fr);gap:30px 24px}@media(max-width:860px){.list .grid{grid-template-columns:1fr 1fr}}@media(max-width:560px){.list .grid{grid-template-columns:minmax(0,1fr)}}
.pads{display:grid;grid-template-columns:repeat(10,1fr);gap:8px;margin-top:10px}.pads button{min-height:58px;border:0;border-radius:6px;background:#3a3d49;color:var(--ink);font:700 18px Lato,Arial;cursor:pointer;touch-action:manipulation}.pads button:hover{background:#4a4e5d}.pads button.on{background:var(--orange);color:#17181d}
@media(max-width:860px){.choose,.nt{grid-template-columns:minmax(0,1fr)}.pads{grid-template-columns:repeat(5,1fr)}}@media(max-width:560px){.slots{gap:6px}.slots b{font-size:18px}.grid{gap:6px}.grid .chip span{font-size:16px}#types{grid-template-columns:repeat(4,1fr)}.pads button{font-size:16px}}
/* front page film */
.home .top{padding:12px 0}.film{position:relative;overflow:hidden;background:#000;height:min(56.25vw,100svh - 120px);min-height:min(440px,70svh)}.film video{position:absolute;inset:0;width:100%;height:100%;object-fit:cover;object-position:50% 3%}
.rooms{position:absolute;inset:0}.room{position:absolute;top:0;left:0;height:100%;display:flex;align-items:flex-end;justify-content:center;padding-bottom:clamp(22px,4.5vh,46px);text-decoration:none;outline-offset:-8px;will-change:transform}.room .btn{font-size:clamp(18px,1.6vw,23px);min-height:56px;padding:12px 28px;box-shadow:0 10px 30px #000a;white-space:nowrap}.room:hover .btn{background:#ffa552}
.pause{position:absolute;right:16px;top:16px;width:48px;height:48px;border:0;border-radius:50%;background:#17181dcc;color:#fff;cursor:pointer;display:grid;place-items:center}.pause:hover{background:#17181d}.pause svg{fill:currentColor}.pause b{display:none}.off .pause{width:auto;border-radius:24px;padding:0 20px 0 12px;display:flex;align-items:center;gap:6px;background:var(--orange);color:#17181d;font:16px Lato,Arial}.off .pause b{display:inline}.off .sound{display:none}.pl,.off .pa{display:none}.off .pl{display:block}
.sound{position:absolute;right:76px;top:16px;height:48px;border:0;border-radius:24px;padding:0 20px 0 14px;background:var(--orange);color:#17181d;font:16px Lato,Arial;cursor:pointer;display:flex;align-items:center;gap:8px}.sound:hover{background:#ffa552}.sound svg{fill:currentColor}.sound .on,.loud .mu{display:none}.loud .on{display:block}.loud .sound{background:#17181dcc;color:#fff}.song{position:absolute;left:16px;top:16px;margin:0;padding:11px 16px;border-radius:24px;background:#17181dcc;font-size:16px;display:none}.loud .song{display:block}
.intro{display:grid;grid-template-columns:1.25fr 1fr;gap:clamp(20px,5vw,72px);align-items:center;padding:clamp(34px,5vw,76px) 0 clamp(48px,6vw,90px)}.intro h1{font-size:clamp(42px,6.8vw,92px)}.intro p{font-size:20px;margin-bottom:24px}
.feature{display:grid;grid-template-columns:1.45fr 1fr;gap:clamp(24px,5vw,64px);align-items:center;padding:clamp(48px,6vw,88px) 0}.feature+.feature{padding-top:0}.feature img{border-radius:6px;box-shadow:0 24px 60px #0008}.feature p{margin:18px 0 24px;color:var(--soft);font-size:19px}.flip{grid-template-columns:1fr 1.45fr}.flip img{order:2}
.warn{margin:26px 0 0;max-width:70ch}.pack small a{color:var(--ink)}.get .btn.line:hover{background:#17181d1f}.pack .btn.line:hover{background:var(--raised)}
.fine{font-size:16px!important;margin-top:14px!important}.wide{border-radius:6px;box-shadow:0 24px 60px #0008;width:100%}.grid.two{grid-template-columns:1fr 1fr;gap:44px 34px}.cap{position:relative;aspect-ratio:16/9;background:#0c0d10;border-radius:4px;overflow:hidden}.cap img{position:absolute;inset:0;width:100%;height:100%;object-fit:cover;object-position:top}.cap img[src*=skins]{object-fit:contain}.grid.two h3{font-size:24px;margin-top:16px}.grid.two p{max-width:56ch}
.split{display:grid;grid-template-columns:1fr 1fr;gap:24px clamp(24px,5vw,64px);align-items:end}.split p{font-size:19px;margin:0}.split .warn{font-size:17px;margin-top:20px}.split h2{margin-bottom:14px}
#download .packs{grid-template-columns:repeat(auto-fit,minmax(min(100%,300px),1fr))}.txt{border-top:3px solid var(--orange);padding-top:4px}.pack .second{margin-top:10px}
.aboutpg{padding-bottom:80px}.aboutpg img{width:100%;height:auto;border-radius:6px}.aboutpg h1{font-size:clamp(38px,6.4vw,82px);margin:36px 0 22px}.txtcol p{font-size:20px;max-width:66ch}.txtcol+.row{margin-top:26px}.music h1{font-size:clamp(40px,7vw,86px)}.hero h2{margin-bottom:28px}
.top nav{flex-wrap:wrap}
@media(max-width:860px){.intro,.feature,.split,.grid.two{grid-template-columns:minmax(0,1fr)}.flip img{order:0}.film{height:64svh}}
@media(max-width:700px){.room{padding-bottom:82px}.sound{top:auto;bottom:16px;right:auto;left:16px}.pause{top:auto;bottom:16px}.song{left:50%;translate:-50% 0;top:auto;bottom:16px;white-space:nowrap}.loud .sound b{display:none}.loud .sound{padding:0 12px}.song{font-size:15px;padding:13px 14px}}@media(max-width:560px){.top nav{gap:0}.top nav a{padding:10px 9px;font-size:16px}}
''')
st=(S/'style.css').read_text()
if 'home nav' not in st: (S/'style.css').write_text(st+'\n/* home nav */.top nav{flex-wrap:wrap}@media(max-width:560px){.top nav{gap:0}.top nav a{padding:10px 9px;font-size:16px}}\n')

# the older pages (manual, donate, 404) get the same cookie wording as the rest
COOKIE='This site sets no cookies of its own and has no trackers. Cloudflare, which protects it, checks that visitors are human and sets a security cookie to remember that.'
for f in S.glob('*.html'):
    t=f.read_text(); n=re.sub(r'This site sets no cookies(?: of its own)? and has no trackers\.(?! Cloudflare, which)',COOKIE,t)
    if n!=t: f.write_text(n)

# proof of ownership for Google Search Console (malsys66@gmail.com). Must stay on the front page.
f=S/'index.html'; t=f.read_text(); TAG='<meta name="google-site-verification" content="bduF0boxhriZd5Q7nB4eV_EVKRxyAbmVn8Wo08swIDg">'
if TAG not in t: assert '<meta name="description"' in t; f.write_text(t.replace('<meta name="description"',TAG+'<meta name="description"',1))

# ---- words people search for: titles, descriptions, visible answers, app details ----
import json, datetime
SEO={
'index':('Candilix: free DAW, VST plugins and DJ software for Windows','Download a free DAW similar to FL Studio, 31 free VST3 plugins and free DJ software with video and karaoke. For Windows 10 and 11, made in Manchester.','free music software, free DAW, free VST plugins, free DJ software, free music production software, free beat maker, Windows'),
'studio':('Free DAW for Windows, similar to FL Studio | Candilix Studio','A free DAW for making beats and songs on Windows 10 and 11: step sequencer, piano roll, arranger and mixer. Runs VST3, VST2 and CLAP plugins.','free DAW, free DAW for Windows, free music making software, free beat maker, free alternative to FL Studio, DAW for beginners, piano roll, step sequencer'),
'plugins':('Free VST3 plugins: synths, drums, bass, chords | Candilix','31 free VST3 plugins for Windows: synths, 808 and drum kits, real pianos, a chord generator, talkbox, stem splitter, acid bass and mastering.','free VST plugins, free VST3, free synth VST, free drum VST, free 808, free piano VST, free chord generator, free talkbox VST, free stem splitter, free mastering plugin, FL Studio plugins'),
'dj':('Free DJ, video and karaoke software for Windows | Candilix DJ','Free DJ software for Windows 10 and 11. Mix music and video, run karaoke nights, use Automix and plug in any of 160 DJ controllers.','free DJ software, free DJ software for Windows, free DJ mixer, free karaoke software, free video DJ software, Automix, DJ controller software, DJ software for beginners'),
'try':('Free online chord player and groove maker | Candilix','Play chords and beats in your browser for free. Pick a groove, an instrument and a set of chords, then join in. Nothing to install.','online chord player, free chord progressions, online beat maker, play chords online, groove maker'),
'manual':('Candilix DJ manual: mixing, karaoke, video and Automix','How to use Candilix DJ: set up the sound, make your first mix, run karaoke and video, use Automix, and connect a DJ controller.','DJ software manual, how to DJ, how to run karaoke, Automix, DJ controller setup'),
'about':('About Big Mark, DJ Candilix: DJ and producer, Manchester','DJ Candilix, also known as Big Mark, is a DJ, songwriter and producer from Manchester who makes free music software.','DJ Candilix, Big Mark, Manchester DJ, music producer Manchester')}
def qa(h,items,idn): return f'<section class="info faq" id="{idn}"><div class="w"><h2>{h}</h2><div class="cols">'+''.join(f'<div><h3>{q}</h3><p>{a}</p></div>' for q,a in items)+'</div></div></section>'
FAQ={
'dj':qa('Questions about free DJ software',(
 ('Is it really free?','Yes. There is no trial period and no paid version. You can use it at home or at a paid gig.'),
 ('Can I run a karaoke night with it?','Yes. It plays CDG karaoke, zipped or as an MP3 and CDG pair, and MP4 karaoke videos. The words go to a second screen, so singers can follow a TV or projector.'),
 ('Will it work with my DJ controller?','Layouts for 160 controllers are built in. You can also mix with just a mouse and keyboard.'),
 ('Is it good for beginners?','It suggests the next song by tempo and key, and Automix can blend songs for you while you learn. The <a href="manual">manual</a> has a chapter on your first mix.'),
 ('Can it mix videos?','Yes. Load MP4 music videos onto the decks and send the picture to a TV or projector.'),
 ('Does it play Spotify or other streaming services?','No. It plays files on your own computer, such as MP3, FLAC, WAV and MP4.')),'questions'),
'studio':qa('Questions about free DAWs',(
 ('What is a DAW?','DAW stands for digital audio workstation. It is the program you make songs in: you program the drums, write the notes, arrange the parts and mix them.'),
 ('Is it a free alternative to FL Studio?','It works in a similar way, with a step sequencer, piano roll, timeline and mixer, and it opens .flp songs. It is still an early version, so it doesn\'t do everything FL Studio does.'),
 ('Can I use my VST plugins in it?','Yes. It runs VST3, VST2 and CLAP plugins, including our <a href="plugins">31 free ones</a>.'),
 ('Can beginners make beats with it?','Yes. Click the steps to place each drum, press play, and add a bass line or chords in the piano roll.'),
 ('What can I export?','WAV, MP3, FLAC, OGG and MIDI.'),
 ('Is there a Mac version?','Not at the moment. It runs on 64-bit Windows 10 and 11.')),'questions'),
'plugins':qa('Find the right free plugin',(
 ('Free synths','APEX Pro and Hybrid for any sound from scratch, Supersaw for trance and rave, Ladder for fat bass and G-Funk leads, and FM Pro for electric pianos and bells.'),
 ('Free drums and 808s','Session has 19 beat kits, from 808 and 909 to UK Garage and Trap. Drums has 72 beats and a song builder.'),
 ('Free pianos and real instruments','Session has over 250 sounds, with recorded pianos, strings, harps, saxes and guitar.'),
 ('A free chord generator','Chord Studio writes chord progressions, bass lines and rhythms in eleven styles, then hands them to your DAW as MIDI.'),
 ('A free stem splitter','Stems, in the AI Pack, splits a song into vocals, drums, bass and more on your own computer.'),
 ('Free talkbox and vocal effects','Talkbox 3 makes your synth talk. VoxSong FX tunes a voice to the key of your song.'),
 ('Free mastering','Finisher adds warmth, glue and loudness, with a one-button mode for streaming, demos and clubs.'),
 ('Can I sell music I make with them?','Yes. You can use every plugin in music you sell, stream or perform, and you owe nothing.')),'find')}
def app(name,cat,url,desc,ver,feat,down=None):
    d={'@type':'SoftwareApplication','name':name,'applicationCategory':cat,'operatingSystem':'Windows 10, Windows 11','url':url,'description':desc,'softwareVersion':ver,'isAccessibleForFree':True,'featureList':feat,'offers':{'@type':'Offer','price':'0','priceCurrency':'GBP'},'author':{'@type':'Person','name':'DJ Candilix','alternateName':'Big Mark'}}
    if down: d['downloadUrl']=down
    return d
U='https://candilix.co.uk/'
LD={
'index':[{'@type':'WebSite','name':'Candilix','url':U},{'@type':'Organization','name':'Candilix','url':U,'logo':U+'assets/logo.png','slogan':'Genres Bow to No One','email':'DJ_Candilix@outlook.com'}],
'studio':[app('Candilix Studio','MultimediaApplication',U+'studio',SEO['studio'][1],'0.1',['Step sequencer','Piano roll','Arranger','Mixer','VST3, VST2 and CLAP plugin support'],REL+'Candilix.Studio.0.1.1.Setup.msi')],
'dj':[app('Candilix DJ','MultimediaApplication',U+'dj',SEO['dj'][1],'1.1.4',['Music, video and karaoke','Automix','Next song suggestions by tempo and key','Second screen','160 DJ controller layouts'],REL+'Candilix.DJ.1.1.4.Setup.msi')],
'plugins':[app(n,'MultimediaApplication',U+'plugins',d,v,f) for n,v,d,f in (
 ('Candilix Plugin Suite','1.1','Fifteen free VST3 plugins and the APEX Pro synth app.',['Synths','Sampler','Talkbox','VoxSong singing plugin']),
 ('Candilix AI Pack','1.1','Free VST3 plugins for drum and bass and reggae, with a stem splitter.',['Stem splitter','DnB Bass and Keys','Reggae Bass and Keys']),
 ('Candilix Studio Pack','1.4.2','Free VST3 drums, acid bass, strings, EQ, dub echo and mastering, with APEX Pro.',['Drum machine','Acid bass','Mastering','Piano roll in APEX Pro']),
 ('Candilix Chord Studio','1.2','A free chord generator plugin that writes chords, bass lines and rhythms.',['Chord generator','Over 300 progressions','MIDI drag and drop']),
 ('Candilix FM Pro','1.1','A free six-operator FM synth plugin.',['FM synth','Opens .syx banks']),
 ('Candilix Session','1.2','Free recorded instruments, drum kits and beat kits, and an SFZ player.',['Pianos and strings','Drum kits','808 and 909 kits','SFZ player']))]}
for k,(t,d,w) in SEO.items():
    f=S/f'{k}.html'; s=f.read_text(); old=re.search(r'<title>(.*?)</title>',s,re.S).group(1); od=re.search(r'name="description" content="(.*?)"',s).group(1)
    s=s.replace(f'<title>{old}</title>',f'<title>{t}</title>').replace(f'content="{old}"',f'content="{t}"').replace(f'content="{od}"',f'content="{d}"')
    s=s.replace(f'<meta name="description" content="{d}">',f'<meta name="description" content="{d}"><meta name="keywords" content="{w}">',1)
    if k in LD: s=s.replace('</head>','<script type="application/ld+json">'+json.dumps({'@context':'https://schema.org','@graph':LD[k]},ensure_ascii=False).replace('</','<\\/')+'</script></head>',1)
    if k in FAQ: assert '</main>' in s; s=s.replace('</main>',FAQ[k]+'</main>',1) if k!='plugins' else s.replace('<section class="info">',FAQ[k]+'<section class="info">',1)
    if k=='index':
        a='Candilix makes free music software for Windows, built in Manchester by DJ Candilix AKA Big Mark.'; assert a in s
        s=s.replace(a,'Candilix makes free music software for Windows: a DAW, VST plugins and DJ software, built in Manchester by DJ Candilix AKA Big Mark.')
    assert s.count('name="keywords"')==1 and t in s,k; f.write_text(s)
c=S/'style.css'; t=c.read_text()
if '.faq{' not in t: c.write_text(t+'\n.info.faq{background:none}.info.faq+.info{background:var(--panel)}\n')
sm=S/'sitemap.xml'; sm.write_text(re.sub(r'(</loc>)(?:<lastmod>.*?</lastmod>)?',r'\1<lastmod>'+datetime.date.today().isoformat()+'</lastmod>',sm.read_text()))

# ---- the list the apps read to see if there is a newer version. Change a number only once its download is live. ----
(S/'versions.json').write_text(json.dumps({
 'about':'Latest Candilix versions. Candilix DJ, Candilix Studio and APEX Pro read this file.',
 'studio':{'version':'0.1.1','new':''},
 'dj':{'version':'1.1.4','new':'Press play and the slider fades to that deck, Automix stays on decks 1 and 2, song pictures in the Automix list, and played songs leave the list.'},
 'apex':{'version':'2.4.2','new':''}},indent=1,ensure_ascii=False)+'\n')
