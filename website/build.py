import re,html,pathlib,subprocess,shutil
W=pathlib.Path('/home/claude/brand/web'); S=pathlib.Path('site'); V='1.1.2'
A=S/'assets'
for f in ('logo.png','bowlby-400.woff2','lato-400.woff2','lato-700.woff2'): shutil.copy(W/'assets'/f,A)
shutil.copy(W/'style.css',S)
def pic(n,alt,cap='',cls=''):
    from PIL import Image
    w,h=Image.open(A/'dj'/f'{n}.webp').size
    return f'<figure class="{cls}"><img src="assets/dj/{n}.webp" width="{w}" height="{h}" alt="{html.escape(alt)}" loading="lazy">'+(f'<figcaption>{cap}</figcaption>' if cap else '')+'</figure>'
def table(head,rows): return '<div class="tbl"><table><thead><tr>'+''.join(f'<th>{h}</th>' for h in head)+'</tr></thead><tbody>'+''.join('<tr>'+''.join(f'<td>{c}</td>' for c in r)+'</tr>' for r in rows)+'</tbody></table></div>'
def keys(rows): return table(['Do this','Deck 1','Deck 2'],[[a]+[' '.join(f'<kbd>{k}</kbd>' for k in x.split()) for x in b] for a,*b in rows])
def ul(*x): return '<ul>'+''.join(f'<li>{i}</li>' for i in x)+'</ul>'
def ol(*x): return '<ol>'+''.join(f'<li>{i}</li>' for i in x)+'</ol>'
def tip(t): return f'<p class="tip">{t}</p>'
def p(*x): return ''.join(f'<p>{i}</p>' for i in x)
def h(t,i=''): return f'<h3{f" id={i}" if i else ""}>{t}</h3>'
C=[]
def ch(i,t,*b): C.append((i,t,''.join(b)))

ch('welcome','Welcome',
 p('Candilix DJ is free DJ software for Windows. It mixes music, music videos and karaoke, and sends pictures to a TV or projector.','This manual starts with the basics. If you have never mixed before, read chapters 1 to 6 in order and you will be playing within the hour. If you have, jump to what you need.'),
 h('What it plays'),
 table(['Type','Files','Title colour'],[['Music','MP3, FLAC, WAV, AIFF, OGG, Opus, M4A','<b class="g">Green</b>'],['Karaoke','Zip files with an MP3 and a CDG inside, an MP3 with a CDG of the same name next to it, and MP4 files with the word "karaoke" in the file name','<b class="y">Yellow</b>'],['Video','MP4 and M4V','<b class="r">Red</b>']]),
 p('Songs protected against copying, such as some old shop downloads and songs from streaming services, can\'t be played.'))
ch('install','Install and first start',
 h('What you need'),ul('64-bit Windows 10 or 11','A sound output. For checking songs in headphones before the audience hears them, you need a second output (see <a href="#headphones">Headphones</a>)','For pictures: a second screen, TV or projector'),
 h('Install'),ol('Close Candilix DJ if an older version is open.','Double-click the file called <b>Candilix DJ '+V+' Setup.msi</b>.','If Windows shows a blue warning, click <b>More info</b>, then <b>Run anyway</b>. It appears because the installer has no paid digital signature. Only do this with a file you got from Candilix.','Start Candilix DJ and choose your music folder when it asks.'),
 p('A new version replaces the old one. Your songs, playlists, cue points and settings are kept.'),
 h('New versions','updates'),p('Candilix DJ tells you when there is a new version. It looks shortly after it starts, at most once a day. If music is already playing, the message waits until the next start, so it won\'t get in the way of a gig.'),
 ul('<b>Download</b> opens candilix.co.uk in your browser. Nothing is installed until you do it yourself','<b>Skip this version</b> hides the message until there is an even newer one','To look yourself, choose <b>Help &gt; Check for Updates</b>. To stop the messages, untick <b>Help &gt; Tell Me About New Versions</b>'),
 p('It reads a small list of version numbers kept on GitHub. It sends nothing about you or your music.'),
 h('Set up the sound','sound'),ol('Open <b>Options &gt; Preferences</b> and choose <b>Sound Hardware</b>.','Set <b>Sound API</b> to <b>Windows DirectSound</b>. It works with almost every sound card. If your DJ sound card or controller came with an ASIO driver and <b>ASIO</b> is in the list, try that for a faster response.','On the <b>Output</b> tab, set <b>Main</b> to your speakers, with <b>Channels 1 - 2</b>.','Click <b>Apply</b>, then play a song.'),
 tip('Hear clicks or dropouts? Raise <b>Audio Buffer</b> one step at a time until they stop. A bigger buffer is safer; a smaller one reacts faster.'),
 h('Add your songs','library'),ol('In the NEXT SONG panel, click <b>SCAN</b>.','Choose <b>Add another folder or drive</b> and pick where your songs are.','Leave the program open with no music playing. It works out the tempo and key of every song.'),
 p('A few thousand songs take some hours the first time, so do this the day before a gig. The measuring waits whenever music plays.'))
ch('screen','The screen',
 pic('screen','The Candilix DJ window with thirteen numbered parts','The main window. Your folders will look different.','wide'),
 table(['','Part','What it is for'],[[n,f'<b>{a}</b>',b] for n,(a,b) in enumerate([('View buttons','Show or hide the waveforms, four decks, mixer, effects, samplers, files, video, next song and cue points. A lit button is on.'),('Record, on air, skins, settings','Record your mix, broadcast it, change the look, choose what is shown.'),('Waveforms','The songs close up. The line in the middle is what you hear now.'),('Deck 1','The song on the left.'),('Mixer','Volume, tone, headphones and the crossfader.'),('Deck 2','The song on the right.'),('Effects','Echo, reverb and more.'),('Files','Your drives, folders and songs.'),('Library list','All tracks, Automix, playlists, crates, recordings and history.'),('Video screen','What the audience sees.'),('Video and Automix buttons','Second screen, picture effects, messages and Automix.'),('Next Song','Songs that go well with what is playing.'),('Track list','The songs of whatever you picked in the library list.')],1)]),
 p('Rest the mouse on any button to read what it does. Press <kbd>Space</kbd> or click <b>BIG LIBRARY</b> to give the song list the whole window. Press <kbd>F11</kbd> for full screen.'))
ch('songs','Find and load songs',
 pic('files','The files panel with the right-click menu open','Right-click a song for more choices.','side'),
 h('The files panel'),p('It works like Windows Explorer. Pick a drive and folder at the top, and its songs appear below.'),
 ul('<b>Go to</b> jumps to Desktop, Documents, Downloads, Music and Videos.','<b>Search</b> looks through the open folder and every folder inside it.','<b>Drag</b> a song onto a deck, a playlist or Automix.','<b>Double-click</b> a song to load it into the next free deck.','<b>Right-click</b> to choose a deck, Automix or a playlist.'),
 h('The library','search'),p('<b>Tracks</b> in the library list holds every song you have added. Type in the search box above the list to find one. You can be exact:'),
 table(['Type this','To find'],[['<code>bpm:115-128</code>','Songs between 115 and 128 beats a minute'],['<code>artist:madness</code>','One artist'],['<code>genre:reggae</code>','One genre'],['<code>year:1979</code>','One year'],['<code>key:Am</code>','One key'],['<code>-year:1990</code>','Everything except 1990']]),
 h('Playlists and crates'),p('A <b>playlist</b> keeps songs in order, for example the first dance and everything after it. A <b>crate</b> is a box without an order, such as "Floor fillers". Press <kbd>Ctrl</kbd> <kbd>N</kbd> for a new playlist or <kbd>Ctrl</kbd> <kbd>Shift</kbd> <kbd>N</kbd> for a new crate, then drag songs onto it.','<b>History</b> writes down what you played each night.'))
ch('decks','The decks',
 pic('deck','A deck with title, waveform, cue buttons, loops and the speed slider','','wide'),
 table(['Control','What it does'],[['Play / pause','The wide button with the triangle.'],['CUE','Jumps back to the cue point and stops. While the song is stopped somewhere else, it saves that spot as the new cue point.'],['1 to 8 (hot cues)','Click an empty one to save this spot. Click it again to jump there. Right-click to name it, colour it or clear it.'],['Small waveform','The whole song. Click anywhere to jump.'],['SYNC','Click to match the tempo of the other song. Hold for a second to keep them locked together.'],['Speed slider','Makes the song faster or slower. The small + and - buttons go in steps.'],['Loop button and number','Repeats that many beats. Change the number to change the length.'],['Beat jump','The two arrows skip forward or back by the number of beats shown.'],['Key display','The key of the song, with arrows to move it up or down.'],['Padlock (keylock)','Stops the voice going squeaky when you change the speed.'],['Magnet (quantize)','Cues and loops snap to the beat.'],['Eject','Takes the song off the deck.']]),
 h('Cue points','cues'),p('Song cues are saved with the song, so you only set them once. If you never use them, the <b>CUES</b> button at the top hides them all, and every song then starts at the beginning.','You can choose how the CUE button behaves in <b>Preferences &gt; Decks</b>.'),
 h('The big waveforms','waveforms'),pic('wave','Two waveforms with beat lines','','wide'),p('The thin upright lines are the beats. When the lines of both songs meet, the songs are in time. Scroll the mouse wheel over a waveform to zoom, and drag it to nudge the song.','If the lines don\'t sit on the beat, use the small buttons at the right-hand end to move them.'),
 h('Sync','sync'),p('SYNC works best when the two songs are close in tempo, up to about 6% apart. If they are further apart, play the change as a quick cut or fade instead of a long blend. Turn on the padlock first so that nobody notices the change of speed.'))
ch('mixing','Your first mix',
 pic('mixer','The mixer with tone controls, volume faders, headphones and crossfader','','side'),
 h('The mixer','eq'),ul('<b>Faders</b>: how loud each deck is.','<b>Crossfader</b>: slides from the left song to the right song.','<b>H, M, L</b>: treble, middle and bass. The lettered button beside each knob cuts that part out completely.','<b>Top knob</b>: gain. Use it so that both songs are equally loud.','<b>Filter</b>: turn left to muffle a song, right to thin it out.','<b>MAIN</b> and <b>BAL</b>: overall volume and balance.'),
 tip('Keep the level meters green with a touch of yellow. If they stay red, the sound distorts. Turn down the gain, not the speakers.'),
 h('Mix two songs'),ol('Load a song on deck 1 and play it. Slide the crossfader fully to the left.','Pick a song from <a href="#next">Next Song</a> and load it on deck 2.','Listen to it in your headphones: click the headphone button of deck 2.','Click <b>SYNC</b> on deck 2 to match the tempo.','Turn the bass (<b>L</b>) of deck 2 all the way down.','When the first song reaches a new part, press play on deck 2.','Slide the crossfader slowly to the middle. Swap the bass: turn it down on deck 1 while you turn it up on deck 2.','Slide the crossfader to the right and stop deck 1.'),
 p('Two bass lines at once sound muddy. Swapping the bass is what makes a mix sound smooth.'),
 h('Headphones','headphones'),p('To hear a song before the audience does, you need two separate outputs, for example a USB sound card or a controller. In <b>Preferences &gt; Sound Hardware</b>, set <b>Headphones</b> to the second one.',"<b>HEAD</b> sets the headphone volume. <b>MIX</b> blends the song you are checking with what the audience hears. <b>SPLIT</b> puts one in each ear."))
ch('next','Next Song',
 pic('next','The Next Song panel with suggestions, tempo, key and reason','','wide'),
 p('While a song plays, this panel ranks your other songs by how well their tempo and key fit. Double-click one to load it, or drag it to a deck or a playlist.'),
 table(['Match','What it means'],[['Great','Nearly the same tempo and a matching key. Blend as long as you like.'],['Good','Works well with SYNC.'],['Fair','Fine for a shorter mix.'],['Poor','The best that is left. Use a quick change.']]),
 ul('The box at the top right chooses where suggestions come from: all songs and videos, all playlists, or one playlist.','<b>SCAN</b> adds folders and drives, and looks for new songs in them.','Songs you have already played are left out.','Songs shorter than a minute or longer than 20 minutes are left out when you search everything.'),
 tip('More songs give better matches. The panel shows how many are ready, for example "from 5,200 of 6,000 songs".'))
ch('automix','Automix',
 p('Automix plays a list of songs by itself, so you can take a break or run a whole evening.'),
 ol('Click <b>Automix</b> in the library list.','Drag songs or a whole playlist into it.','Stop one of the decks.','Click <b>AUTOMIX</b> under the video screen.'),
 p('<b>FADE NOW</b> starts the next change straight away. <b>SKIP</b> drops the next song from the list.'),
 h('Smart Mix'),p('Candilix DJ listens to every song in advance and finds where its intro ends and its outro begins. It then picks the moment to change, starts on a full bar, and matches the beats if the tempos are close enough. Karaoke songs always play from the start to the very end.','If you set a cue point yourself on the waiting song, Automix starts it from there.','At the top of the Automix list you can choose another way to mix: Full Intro + Outro, Fade At Outro Start, Full Track or Skip Silence.'),
 tip('Automix needs decks on opposite sides of the crossfader, and one of them has to be stopped before you switch it on.'))
ch('video','Video and the second screen',
 pic('second','The second screen showing a kaleidoscope with the song title below it','A song without video on the second screen.','side'),
 h('Connect a screen'),ol('Plug in the TV or projector.','Press <kbd>Windows</kbd> <kbd>P</kbd> and choose <b>Extend</b>.','Click <b>2ND SCREEN</b>. If the picture is on the wrong display, choose another one with the button next to it.'),
 p('To close the picture, click <b>2ND SCREEN</b> again, or press <kbd>Esc</kbd> or double-click on it.','Put a video on both decks and the picture follows the crossfader, just like the sound.'),
 h('How videos change'),pic('fxmenu','The Effects menu with ten ways to change from one video to the next','','side'),p('Click <b>EFFECTS</b> under the video screen and choose Fade, Wipe, Push, Circle, Blinds, Doors, Tiles, Zoom, Spin or Pixels. <b>A different one each time</b> keeps people guessing.'),
 h('Songs without video'),p('While the second screen is on, music without a video shows a kaleidoscope that moves with the beat, with the title below it. You can switch it off in the same menu.'))
ch('karaoke','Karaoke',
 p('Load a karaoke song like any other. The words appear on the video screen and on the second screen, and always start with the song.'),
 h('Which files work'),ul('<b>Zip</b>: one song with its MP3 and CDG files inside. No need to unpack it.','<b>MP3 and CDG</b>: two files with the same name in the same folder. Load the MP3.','<b>MP4</b>: a karaoke video. It counts as karaoke, with a yellow title, if its file name contains the word "karaoke".'),
 h('Tips for a karaoke night'),ul('Make a playlist for each singer, or one for the whole queue.','Use the key arrows on the deck to move a song up or down to suit the singer.','Leave Automix off, so that nothing starts before the next singer is ready.','Plug microphones into your mixing desk or PA. Candilix DJ has no microphone input.'))
ch('messages','Messages for the audience',
 pic('msgdlg','The message window with a birthday card','','side'),
 p('Put your own words on the screen: birthdays, weddings, engagements, the name of the venue.'),
 ol('Click <b>MESSAGE</b> under the video screen, then <b>Write messages</b>.','Click <b>New message</b> and choose a background: Party, Birthday, Wedding, Engagement, Anniversary, New Year, Venue or your own picture.','Type the large text and, if you like, a line of small text.','Click <b>SHOW IT NOW</b>. Click it again to take the message off.'),
 p('Your messages stay in the MESSAGE menu, so on the night it takes two clicks. Tick <b>Also show it between songs in Automix</b> and the message appears by itself during each change.'))
ch('effects','Effects and samplers',
 pic('fxrow','One effect unit with three effects','','wide'),
 h('Effects'),ol('Click the FX1 or FX2 button at the top of a deck to connect it.','Choose an effect from one of the three lists.','Click the power button beside it.','Turn the big knob on the right to blend the effect in.'),
 p('Good ones to start with: <b>Echo</b> to leave a song, <b>Filter</b> for a build-up, <b>Reverb</b> for space, and <b>Flanger</b> or <b>Phaser</b> for a swoosh. Less is more.'),
 h('Samplers'),p('Click <b>SAMPLERS</b> at the top to see small players for jingles, air horns and shout-outs. Drag a sound onto one and press its play button.'))
ch('record','Record and broadcast',
 h('Record your mix'),ol('Click <b>REC</b> at the top. The time starts running.','Click it again to stop.'),
 p('Recordings go into <b>Music\\Candilix DJ\\Recordings</b> and appear under <b>Recordings</b> in the library list. Choose the folder and the file type in <b>Preferences &gt; Recording</b>.'),
 h('Broadcast','broadcast'),p('Candilix DJ can send your mix to an internet radio server of the Icecast or Shoutcast kind. Enter the details from your provider in <b>Preferences &gt; Live Broadcasting</b>, then click <b>ON AIR</b>.'),
 tip('Recording at home for yourself is one thing. Playing in public or putting mixes online usually needs a music licence. In the UK, ask PPL PRS.'))
ch('skins','Skins and layout',
 pic('skins','The eight skins side by side','','wide'),
 p('Click <b>SKINS</b> at the top right and pick one: Candilix, Neon Nights, Ocean Blue, Ruby Red, Emerald, Midnight Gold, Daylight or High Contrast. Daylight suits outdoor gigs, High Contrast is the easiest to read.','The music keeps playing, but the picture stops for a few seconds, so change between sets.'),
 pic('settings','The Settings list with tick boxes','','side'),
 p('Click <b>SETTINGS</b> to choose what is on the screen: two or four decks, how many hot cues, loop buttons, samplers and more. Hiding what you don\'t use makes everything else easier to find. Drag the edges between the panels to resize them.'))
ch('controllers','DJ controllers',
 pic('controllers','The DJ Controllers window with the list of layouts','','side'),
 ol('Plug in the controller and switch it on.','Start Candilix DJ. If it knows the exact model, it sets the controller up by itself.','Open <b>Options &gt; DJ Controllers</b> to check. It should say <b>ready</b>.'),
 p('The same window lists all 160 controllers with a ready-made layout, from Pioneer, Hercules, Numark, Denon, Reloop, Traktor and others.'),
 h('If it doesn\'t work'),ul('Choose your model in the list and click <b>Driver from the maker</b>. Many controllers don\'t need a driver, but some do.','Click <b>Controller settings</b>, pick your controller on the left and choose a layout yourself.','Close other music programs. On Windows, only one program at a time can use a controller.'),
 p('To use the headphone socket of a controller, choose the controller in <b>Preferences &gt; Sound Hardware</b>: channels 1 - 2 for Main and 3 - 4 for Headphones on most models.'),
 h('Turntables with time-code records','vinyl'),p('Candilix DJ can follow time-code vinyl through a sound card with phono inputs. Set the inputs under <b>Sound Hardware &gt; Input</b>, then choose your record in <b>Preferences &gt; Vinyl Control</b>.'))
ch('shortcuts','Keyboard shortcuts',
 p('Shortcuts work while <b>Options &gt; Enable Keyboard Shortcuts</b> is ticked. The left half of the keyboard is deck 1, the right half is deck 2.'),
 h('Decks'),keys([('Play or pause','D','L'),('Cue','F',';'),('Set the cue point here','Shift D','Shift L'),('Hot cues 1 to 4','Z X C V','M , . /'),('Clear hot cues 1 to 4','Shift Z X C V','Shift M , . /'),('Sync','1','6'),('Start and end of a loop','2 3','7 8'),('Jump to the start or end of the loop','Shift 2 3','Shift 7 8'),('Loop on or off','4','9'),('Loop a number of beats','Q','U'),('Loop half or twice as long','W E','I O'),('Jump back or forward','A S','J K'),('Jump one beat','Shift A S','Shift J K'),('Slower or faster','F1 F2','F5 F6'),('Slower or faster while held','F3 F4','F7 F8'),('Listen in the headphones','T','Y'),('Cut the bass','B','N'),('Filter on or off','5','0'),('Load the selected song','Shift ←','Shift →'),('Eject','Alt Shift ←','Alt Shift →')]),
 h('Everything else'),table(['Do this','Keys'],[[a,' '.join(f'<kbd>{k}</kbd>' for k in b.split())] for a,b in [('Crossfader left or right','G H'),('Automix on or off','Shift F12'),('Fade now','Shift F11'),('Skip the next song','Shift F10'),('Shuffle the Automix list','Shift F9'),('Preview the selected song','P'),('Big library','Space'),('Full screen','F11'),('Record','Ctrl R'),('On air','Ctrl L'),('Open a song in deck 1','Ctrl O'),('Open a song in deck 2','Ctrl Shift O'),('New playlist','Ctrl N'),('New crate','Ctrl Shift N'),('Show or hide the effects','Ctrl 5'),('Quit','Ctrl Q')]]))
ch('gig','Before a gig',
 h('The day before'),ul('Add new folders with <b>SCAN</b> and leave the program open, with no music playing, until everything is measured.','Write your messages: names, dates, the venue.','Make a playlist for the must-haves and one for Automix as a safety net.','Copy your songs to a USB drive as a spare.'),
 h('At the venue'),ul('Plug in the sound card, controller and second screen <b>before</b> you start Candilix DJ.','Check the sound with one song, then the second screen.','Turn on Windows focus or do-not-disturb, and stop the PC from going to sleep.','Plug in the charger. Laptops slow down on battery.','Close other programs, above all browsers.'))
ch('problems','When something goes wrong',
 *[f'<details open><summary>{q}</summary>{a}</details>' for q,a in [
 ('No sound',p('Open <b>Preferences &gt; Sound Hardware</b>. Set Sound API to <b>Windows DirectSound</b> and <b>Main</b> to your speakers, then click Apply. Check the deck fader, the crossfader and <b>MAIN</b>.')),
 ('"No output devices" at the start',p('The sound card you used last time isn\'t plugged in. Choose <b>Reconfigure</b> and pick another one under Main.')),
 ('Clicks, crackles or dropouts',p('Raise <b>Audio Buffer</b> one step. Close other programs and plug in the charger.')),
 ('The waveforms judder',p('Update to version 1.1.1 or later. Then look in <b>Preferences &gt; Waveforms</b>: a frame rate of 60 suits most screens. On a slow PC, hide the waveforms of decks you don\'t use.')),
 ('A song won\'t load',p('It may be copy-protected or damaged. Try it in another player. If that can\'t play it either, get a fresh copy.')),
 ('No words on a karaoke song',p('The MP3 and CDG files need exactly the same name and the same folder. If they come in a zip, there should be one song per zip.')),
 ('No picture on the second screen',p('Press <kbd>Windows</kbd> <kbd>P</kbd> and choose <b>Extend</b>, not Duplicate. Then click <b>2ND SCREEN</b> and choose the display.')),
 ('Automix won\'t start',p('One deck has to be stopped, and there must be songs in the Automix list.')),
 ('The program stops for a while',p('It can pause for about ten seconds at the start while a virus scanner checks its files. If it happens again later, let us know: the program notes it in a file called <b>freeze.txt</b> in the settings folder.')),
 ('The wrong tempo or no key',p('Right-click the song in the track list and choose <b>Analyse</b>. If a tempo is exactly half or double, correct it with <b>Adjust BPM</b> in the same menu.'))]],
 h('Ask for help','help'),p('Email <a href="mailto:DJ_Candilix@outlook.com">DJ_Candilix@outlook.com</a>. Say which version you have (see <b>Help &gt; About</b>), what you did and what happened. If you can, attach <b>mixxx.log</b> from the settings folder.'),
 h('The settings folder','settings-folder'),p('Open it with <b>Help &gt; Settings directory</b>. It holds your song database, playlists, cue points and settings. Copy the whole folder now and then as a backup, with Candilix DJ closed.'))
ch('about','About Candilix DJ',
 p('Candilix DJ is made by DJ Candilix AKA Big Mark, in Manchester. Genres Bow to No One.','It is a modified version of <a href="https://mixxx.org">Mixxx</a>, the free DJ software by the Mixxx Development Team. Mixxx is a registered trademark of Mixxx e.V. Candilix DJ is not made or endorsed by the Mixxx project.','It is free software under the GNU General Public License. You may use it, share it and change it. The source code is at <a href="https://github.com/malsys66-bit/Candilix">github.com/malsys66-bit/Candilix</a>.','There is no guarantee of any kind. Test your set-up before you rely on it for a paid event.','This manual describes version '+V+'. FL Studio, Windows, Pioneer DJ, Traktor and other names belong to their owners.'))

CSS='''
.cover{display:none}.man{display:grid;grid-template-columns:250px minmax(0,1fr);gap:clamp(24px,5vw,72px);align-items:start;padding-bottom:70px}
.toc{position:sticky;top:18px;max-height:calc(100vh - 36px);overflow:auto;font-size:16px}.toc h2{font:700 15px Lato,Arial;color:var(--soft);margin:0 0 8px}.toc ol{list-style:none;margin:0;padding:0}.toc a{display:block;padding:7px 10px;border-radius:6px;text-decoration:none}.toc a:hover{background:var(--raised)}
.chap{padding:0 0 46px;border-bottom:1px solid var(--line);margin-bottom:46px;display:flow-root}.chap:last-child{border:0}.chap h2{font-size:clamp(30px,4vw,46px);margin-bottom:20px}.chap h3{font-size:23px;margin:30px 0 10px;clear:none}.chap li{margin-bottom:7px;max-width:66ch}.chap ul,.chap ol{padding-left:24px;margin:0 0 16px}
figure{margin:0 0 22px}figure img{border-radius:6px;box-shadow:0 0 0 1px var(--line)}figcaption{color:var(--soft);font-size:15px;margin-top:8px}figure.side{float:right;width:min(42%,360px);margin:4px 0 18px 30px}
.tbl{overflow-x:auto;margin:0 0 20px}table{border-collapse:collapse;width:100%}th{text-align:left;color:var(--soft);font-size:15px;padding:6px 14px 8px 0}td{padding:9px 14px 9px 0;border-top:1px solid var(--line);vertical-align:top}
kbd{display:inline-block;font:700 14px Lato,Arial;background:var(--raised);border:1px solid var(--line);border-bottom-width:3px;border-radius:5px;padding:1px 8px;min-width:28px;text-align:center}code{white-space:nowrap;font-size:15px;background:var(--raised);padding:2px 7px;border-radius:4px}
.tip{background:var(--panel);border-radius:6px;padding:14px 18px;max-width:66ch}.g{color:#5be37d}.y{color:#ffd93b}.r{color:#ff7a7a}.chap details{margin:0;padding:12px 0;border-top:1px solid var(--line)}.chap summary{font-size:19px}.chap details p{font-size:17px;margin:0 0 6px}
.head .row{margin-top:24px}.give{display:grid;grid-template-columns:minmax(0,1fr) 220px;gap:30px;max-width:780px;margin-top:10px;align-items:start}.give h2{font:700 24px/1.2 Lato,Arial;margin:14px 0 12px}.give ol{padding-left:22px;margin:0 0 18px}.give li{margin-bottom:6px}.give figure{margin:14px 0 0}.give img{border-radius:8px}@media(max-width:620px){.give{grid-template-columns:minmax(0,1fr)}.give figure{max-width:220px}}
@media(max-width:900px){.man{grid-template-columns:minmax(0,1fr)}.toc{position:static;max-height:none}.toc ol{columns:2}}
@media(max-width:620px){figure.side{float:none;width:100%;max-width:360px;margin:0 0 20px}.toc ol{columns:1}}
@page{size:A4;margin:16mm 15mm 17mm}
@media print{.cover{display:block;width:34mm;border-radius:6mm;margin-bottom:12mm}:root{color-scheme:light;--coal:#fff;--panel:#f1eee8;--raised:#ececef;--line:#c9cad2;--ink:#17181d;--soft:#4b4d58}body{font-size:10.6pt;background:#fff;-webkit-print-color-adjust:exact;print-color-adjust:exact}.top,.skip,footer,.noprint{display:none!important}.w{width:100%}.man{display:block;padding:0}.toc{position:static;max-height:none;break-after:page;font-size:12pt}.toc a{padding:4px 0}.head{padding:52mm 0 0;break-after:page}.head h1{font-size:54pt;color:#17181d}.chap{border:0;margin:0 0 9mm;padding:0}.chap h2{font-size:26pt;break-after:avoid;padding-top:2mm}#screen,#decks,#mixing,#video,#skins,#shortcuts,#problems{break-before:page}figure.wide:has(img[src*=skins]) img{width:62%}.chap h3{font-size:14pt;break-after:avoid}figure,tr,li,.tip,details{break-inside:avoid}#shortcuts td{padding:4px 14px 4px 0}.g{color:#0b6b2b}.y{color:#7a5800}.r{color:#b8121f}a{color:#8a3f00}}
'''
def page(path,title,desc,main,cur=''):
    nav=''.join(f'<a href="{u}"{" aria-current=page" if u==cur else ""}>{n}</a>' for u,n in (('manual','Manual'),('donate','Donate')))
    return f'''<!DOCTYPE html>
<html lang="en-GB"><head><meta charset="utf-8"><title>{title}</title><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="description" content="{desc}"><link rel="canonical" href="https://candilix.co.uk/{path}"><meta property="og:title" content="{title}"><meta property="og:description" content="{desc}"><meta property="og:type" content="website"><meta property="og:url" content="https://candilix.co.uk/{path}"><meta name="theme-color" content="#17181d"><link rel="icon" href="assets/logo.png"><link rel="apple-touch-icon" href="assets/logo.png"><link rel="preload" href="assets/bowlby-400.woff2" as="font" type="font/woff2" crossorigin><link rel="stylesheet" href="style.css"><link rel="stylesheet" href="manual.css"></head><body>
<a class="skip" href="#main">Skip to the content</a>
<div class="w top"><a class="brand" href="manual"><img src="assets/logo.png" alt="" width="44" height="44">Candilix DJ</a><nav aria-label="Main">{nav}<a href="mailto:DJ_Candilix@outlook.com">Contact</a></nav></div>
<main id="main">{main}</main>
<footer><div class="w"><p>© 2026 DJ Candilix AKA Big Mark. <a href="mailto:DJ_Candilix@outlook.com">DJ_Candilix@outlook.com</a></p><p>This site sets no cookies and has no trackers. Candilix DJ is a modified version of Mixxx, and is not made or endorsed by the Mixxx project.</p></div></footer>
</body></html>
'''
toc='<nav class="toc" aria-label="Chapters"><h2>Chapters</h2><ol>'+''.join(f'<li><a href="#{i}">{n}. {t}</a></li>' for n,(i,t,_) in enumerate(C,1))+'</ol></nav>'
body=''.join(f'<section class="chap" id="{i}"><h2>{t}</h2>{b}</section>' for i,t,b in C)
head=f'<section class="w head"><img class="cover" src="assets/logo.png" alt=""><h1>Candilix DJ manual</h1><p>Version {V}. Music, video and karaoke, from the first song to the last dance.</p><div class="row noprint"><a class="btn" href="Candilix-DJ-Manual.pdf">Open as PDF</a><a class="btn line" href="#shortcuts">Keyboard shortcuts</a></div></section>'
(S/'manual.css').write_text(CSS)
(S/'manual.html').write_text(page('manual','Candilix DJ manual','How to use Candilix DJ: set up the sound, mix, Automix, video, karaoke, messages, controllers and keyboard shortcuts.',head+f'<div class="w man">{toc}<div>{body}</div></div>','manual'))
shutil.copy(S/'manual.html',S/'index.html')   # candilix.co.uk itself opens the manual
(S/'donate.html').write_text(page('donate','Support Candilix DJ','Candilix DJ is free. Here is how to support it.','''<section class="w head" style="min-height:52vh"><h1>Support Candilix DJ</h1><p>Candilix DJ is free and run on a not-for-profit basis. Donations are voluntary and go towards running costs, equipment and testing.</p><p>Candilix is not a registered charity, so donations don't qualify for Gift Aid or tax relief.</p><div class="give"><div><h2>Donate with PayPal</h2><ol><li>Open the camera or the PayPal app on your phone.</li><li>Scan the code.</li><li>Choose any amount. PayPal takes the payment, and Candilix never sees your card details.</li></ol><p>Prefer not to donate? <a href="mailto:DJ_Candilix@outlook.com?subject=Candilix%20DJ">Report a problem</a> or tell another DJ. It helps just as much.</p></div><figure><img src="assets/dj/paypal.webp" width="440" height="440" alt="PayPal QR code for donating to Candilix"></figure></div></section>''','donate'))
(S/'404.html').write_text(page('404','Page not found, Candilix','That page is not on this site.','<section class="w head" style="min-height:52vh"><h1>Wrong groove</h1><p>That page isn\'t here.</p><div class="row"><a class="btn" href="/manual">Go to the manual</a></div></section>').replace('href="style','href="/style').replace('href="manual','href="/manual').replace('href="donate','href="/donate').replace('="assets','="/assets'))
(S/'_headers').write_text((W/'_headers').read_text())
(S/'robots.txt').write_text('User-agent: *\nAllow: /\nSitemap: https://candilix.co.uk/sitemap.xml\n')
(S/'sitemap.xml').write_text('<?xml version="1.0" encoding="UTF-8"?><urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9"><url><loc>https://candilix.co.uk/manual</loc></url><url><loc>https://candilix.co.uk/donate</loc></url></urlset>')
# PDFs
i=[x for x in C if x[0]=='shortcuts'][0]
pathlib.Path('site/_keys.html').write_text(page('','Candilix DJ keyboard shortcuts','',f'<div class="w man"><div><section class="chap"><h2>Candilix DJ: keyboard shortcuts</h2>{i[2]}</section></div></div>'))
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
    b=pw.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox']); q=b.new_page()
    foot='<div style="font:8pt Arial;color:#555;width:100%;padding:0 15mm;display:flex;justify-content:space-between"><span>Candilix DJ manual, version '+V+'</span><span class="pageNumber"></span></div>'
    for src,out,ff in (('manual.html','Candilix-DJ-Manual.pdf',foot),('_keys.html','Candilix-DJ-Keyboard-Shortcuts.pdf',foot.replace('manual, version','version'))):
        q.goto('file:///home/claude/manual/site/'+src); q.evaluate("document.querySelectorAll('img').forEach(i=>i.loading='eager')"); q.wait_for_timeout(1500)
        q.pdf(path='site/'+out,prefer_css_page_size=True,print_background=True,display_header_footer=True,header_template='<span></span>',footer_template=ff,outline=True,tagged=True)
    q.set_viewport_size({'width':1366,'height':900}); q.goto('file:///home/claude/manual/site/manual.html'); q.evaluate("document.querySelectorAll('img').forEach(i=>i.loading='eager')"); q.wait_for_timeout(800); q.screenshot(path='web.png',full_page=True)
    q.set_viewport_size({'width':390,'height':800}); q.wait_for_timeout(300); print('phone overflow',q.evaluate('document.documentElement.scrollWidth')); q.screenshot(path='phone.png',clip={'x':0,'y':0,'width':390,'height':3000},full_page=True)
    q.set_viewport_size({'width':1100,'height':760}); q.goto('file:///home/claude/manual/site/donate.html'); q.screenshot(path='donate.png'); b.close()
pathlib.Path('site/_keys.html').unlink()
ids=set(re.findall(r'id="?([\w-]+)',(S/'manual.html').read_text())); print('bad links',[x for x in re.findall(r'href="#([\w-]+)"',(S/'manual.html').read_text()) if x not in ids])
