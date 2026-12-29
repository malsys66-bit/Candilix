import re,html,base64,io,sys
from pathlib import Path
from PIL import Image
W=Path('/home/claude/www/assets'); O=Path('old'); I=Path('img'); P=Path('/home/claude/apx/pics')
def uri(p,mx=1500,crop=None):
    im=Image.open(p).convert('RGB')
    if crop: im=im.crop(crop)
    if im.width>mx: im=im.resize((mx,round(im.height*mx/im.width)),Image.LANCZOS)
    b=io.BytesIO(); im.save(b,'JPEG',quality=88,subsampling=0); return 'data:image/jpeg;base64,'+base64.b64encode(b.getvalue()).decode()
REAL={12: 13, 14: 15, 16: 17, 22: 23, 28: 32, 29: 33, 34: 37, 38: 41, 42: 45, 46: 49, 52: 53, 54: 55, 58: 59, 62: 63, 64: 67, 68: 71, 72: 75, 76: 79, 80: 83, 84: 87, 88: 91, 92: 95, 106: 109}
o=lambda n:O/f'i-{REAL[n]:03d}.png'
def m(t): return re.sub(r'\*\*(.+?)\*\*',r'<b>\1</b>',re.sub(r'_(.+?)_(?![\w])',r'<i>\1</i>',t)) if '_' in t and 'http' not in t and '@' not in t else re.sub(r'\*\*(.+?)\*\*',r'<b>\1</b>',t)
def H(t): return f'<h2>{m(t)}</h2>'
def T(t): return f'<p>{m(t)}</p>'
def N(*a): return '<ol>'+''.join(f'<li>{m(x)}</li>' for x in a)+'</ol>'
def B(*a): return '<ul>'+''.join(f'<li>{m(x)}</li>' for x in a)+'</ul>'
def R(*rows,head=None,w=None):
    c=f'<colgroup>{"".join(f"<col style=width:{x}%>" for x in w)}</colgroup>' if w else ''
    return f'<table>{c}'+('<thead><tr>'+''.join(f'<th>{m(x)}</th>' for x in head)+'</tr></thead>' if head else '')+'<tbody>'+''.join('<tr>'+''.join(f'<td>{m(x)}</td>' for x in r)+'</tr>' for r in rows)+'</tbody></table>'
def C(a,b): return f'<div class="cols"><div>{a}</div><div>{b}</div></div>'
def G(t,l='Good to know'): return f'<div class="note"><b>{l}:</b> {m(t)}</div>'
def D(t): return f'<div class="dark">{m(t)}</div>'
def F(p,w=100,cap='',crop=None,alt=''): return f'<figure style="width:{w}%"><img src="{uri(p,crop=crop)}" alt="{alt or cap}">'+(f'<figcaption>{m(cap)}</figcaption>' if cap else '')+'</figure>'
def TRY(t): return G(t,'Presets to try')
pages=[]  # (id,title,sub,toc,level,body)
def page(t,sub,body,toc=None,lv=0,key=None): pages.append((t,sub,body,toc if toc is not None else t,lv,key))
ME='DJ_Candilix@outlook.com'

page('Welcome','What you have and which plugin to open first',
 T('Candilix is a free set of synths, drums, samplers, voice tools and effects for DJs and music makers, by DJ Candilix AKA Big Mark. They run in the **Candilix DAW**, a free DAW similar to FL Studio, and in FL Studio itself.')+
 R(('**Plugin Suite 1.1**','APEX Pro, Rack, Hybrid, M100, Talkbox 3, VoxSong, VoxSong FX, SoundFont, Sampler, FM, Ladder, Supersaw, Brass80, Keys, VXT','{a}'),
   ('**AI Pack 1.1**','DnB Bass, DnB Keys, Reggae Bass, Reggae Keys, Stems, and newer versions of APEX Pro, Rack, Talkbox 3 and VoxSong','{b}'),
   ('**Studio Pack 1.4.1**','Strike, Drums, Acid, Strings, Dub Echo, EQ, Pump, Finisher, and the newest APEX Pro','{c}'),
   ('**Chord Studio 1.2**','Writes chords, bass lines and rhythms','{chord}'),('**FM Pro 1.1**','Six-operator FM synth','{fmpro}'),('**Session 1.2**','Over 250 real instruments, drum kits and beat kits','{session}'),
   head=('Download','What is inside','Page'),w=(22,68,10))+
 H('Which one should I open?')+
 R(('Any sound from scratch','APEX Pro, Hybrid'),('Real instruments','Session'),('Chords, when you are stuck for ideas','Chord Studio'),('Drums and beats','Drums, Session beat kits, Sampler'),('Bass','DnB Bass, Reggae Bass, Ladder, Acid'),('G-Funk and electro-funk leads','Ladder, Talkbox 3'),('Vocals','VoxSong, VoxSong FX, Dub Echo'),('Splitting a song into parts','Stems'),('A finished, loud track','Finisher'),w=(45,55))+
 G('New to plugins? Start with **APEX Pro**. Click the name on its screen, try a few sounds, then draw a tune in its piano roll.','Start here'))

page('What is new','In the December 2026 downloads',
 F(P/'rollbig.png',80,'APEX Pro 2.4.1 with its bigger piano roll open')+
 R(('**Candilix DAW**','Candilix Studio 0.1 is our own free DAW, similar to FL Studio. All the plugins here are made to run in it','{daw}'),
   ('**APEX Pro 2.4.1**','A piano roll in the middle of the synth. Draw notes, play them back and watch them light up the keys','{roll}'),
   ('**Session 1.2**','22 more real instruments, World Percussion, 19 beat kits, and 190 bass, key and synth sounds','{sounds}'),
   ('**Drums**','A Beats page with 72 beats and a song builder','{beats}'),
   ('**Finisher**','One button mastering for streaming, demos or clubs','{fin}'),
   ('**APEX Pro**','The Stack and Colour pages','{stack}'),w=(20,70,10),head=('Where','What','Page'))+
 G('Songs you have already saved keep their sound. New controls start switched off.'))

page('The Candilix DAW','Candilix Studio: a free DAW, similar to FL Studio',
 F('/tmp/roll_daw.png',78,'APEX Pro running inside the Candilix DAW',crop=(0,42,1700,1062))+
 T('A DAW is the program you make songs in. If you know FL Studio, you will know your way around ours: click steps to make a beat, draw melodies in a piano roll, paint patterns along a timeline and mix them. It also opens FL Studio .flp songs. Work on a copy.')+
 C(H('Get it')+N('Go to **candilix.co.uk/studio** and click **Download Candilix Studio**.','Run the installer.','Click **Options > Audio settings** and choose your speakers.','It looks for your plugins by itself.'),
   H('Make a tune')+B('Instrument rack: click the steps. **+** adds an instrument','Right-click an instrument and choose **Piano roll**, or press **F7**','Arranger: paint your patterns along the timeline','**F9** shows the mixer'))+
 G('This is version 0.1, an early version. Some buttons are greyed out because they do not work yet. Keep copies of your songs, and keep another DAW for anything important.','Please read'),key='daw')

page('Will it work for me?','Requirements and DAW compatibility',
 C(H('What you need')+B('Windows 10 or 11, 64-bit','The Candilix DAW, FL Studio (64-bit), or see below','Disk space: about 700 MB for the Plugin Suite, 260 MB for Stems, 250 MB for Chord Studio and 650 MB for Session','8 GB of memory recommended. Stems uses about 3 GB while it splits a song','An administrator account, to install'),
   H("What it doesn't support")+B('Mac, Linux and mobile','32-bit music software',"Software that can't load VST3 plugins"))+
 H('DAW compatibility')+T('The plugins use the VST3 format.')+
 R(('**Candilix DAW** (Candilix Studio)','<span class="tag g">MADE FOR THIS</span>','Our own free DAW, similar to FL Studio. It is an early version'),
   ('**FL Studio** (64-bit, Windows)','<span class="tag g">MADE FOR THIS</span>','Instruments go in the Channel Rack, effects go in a Mixer slot'),
   ('**Other 64-bit Windows DAWs that load VST3**, such as Ableton Live, Cubase, Studio One, Reaper, Bitwig or Cakewalk','<span class="tag a">MAY WORK</span>','Not tested by Candilix. You are welcome to try'),
   ('**DAWs without VST3 on Windows**, such as Pro Tools (AAX only)','<span class="tag r">WON\'T WORK</span>',"The plugins won't appear"),
   ('**No DAW**','<span class="tag g">APEX PRO APP</span>','The standalone app plays on its own. Or get the Candilix DAW, which is free'),
   head=('Your software','Result','Notes'),w=(42,20,38))+
 D("**Other DAWs:** The plugins may work in other DAWs, but this is not guaranteed. Candilix accepts no responsibility if a plugin doesn't work, or causes a problem, in another DAW. Try it in a new, empty project first and keep backups."))

page('Installing','It takes a few minutes',
 N('**Download** what you want from the Plugins page at candilix.co.uk and accept the terms of use.','**Save your song and close your DAW.**','Right-click each zip and choose **Extract All**, then run the Setup file inside. If Windows asks whether the app can make changes, choose **Yes**.','Accept the terms if you are asked, choose your plugins and click **Install**.','Follow the steps on the next page.')+
 '<div class="three">'+F(o(12),100,'1. Welcome')+F(o(14),100,'2. Accept the terms')+F(o(16),100,'3. Choose plugins')+'</div>'+
 H('Install in this order')+
 R(('1','**Plugin Suite 1.1**','Everything is ticked except VXT'),('2','**AI Pack 1.1**','Updates APEX Pro, Rack, Talkbox 3 and VoxSong'),('3','**Studio Pack 1.4.1**','Has the newest APEX Pro, so install it after the other two'),('Any time','**Chord Studio 1.2**, **FM Pro 1.1**','These work without the other packs'),('Any time','**Session**: part 1, then 2, then 3','Parts 2 and 3 are updates. Each one needs the parts before it'),w=(13,42,45),head=('Order','Download','Notes'))+
 D("**Blue warning box?** Windows may say **Windows protected your PC**, because the installers aren't digitally signed. If you downloaded yours from the official Candilix website, click **More info**, then **Run anyway**. If it came from anywhere else, delete it.")+
 H('Where things go')+
 R(('Plugins','C:\\Program Files\\Common Files\\VST3'),('Session and Chord Studio sounds','C:\\ProgramData\\DJ Candilix'),('SoundFont sound set','Your Documents folder, inside Candilix SoundFont. If you have an Image-Line folder there, look inside that'),('Sounds you save','Your Documents folder, inside DJ Candilix. M100 uses Music\\Candilix M100'),w=(32,68)))

page('Finding the plugins','In the Candilix DAW, FL Studio and other DAWs',
 C(H('Candilix DAW')+N('Open Candilix Studio. It looks for new plugins when it starts.','Press **F8**, or choose **Add > Plugin palette**.','Type part of the name, such as _apex_, and press **Enter**.','Missing one? Choose **Options > Manage plugins** and add its folder.'),
   H('FL Studio')+N('Open **Options > Manage plugins**.','Click **Find installed plugins** and wait for it to finish.','In the Browser, look under **Plugin database > Installed**.','Click the star next to a plugin to add it to your favourites.'))+
 H('Other DAWs')+T('Turn on VST3 in the plugin settings, rescan, and look for the maker **DJ Candilix**.')+
 H('Your first sound')+
 N('Add an instrument. In the Candilix DAW use **+** in the instrument rack. In FL Studio use **+** in the Channel Rack.','Play your MIDI keyboard, or press the letter keys on your computer. If the letter keys do nothing, turn on **Computer MIDI keyboard** (Ctrl + T) in the Candilix DAW, or the **typing keyboard to piano** button in FL Studio.','Pick a preset in the plugin window.','Right-click the instrument, choose **Piano roll** and draw some notes.','Press the space bar to play them back.')+
 H('Which type is it?')+
 R(('Instruments','Instrument rack in the Candilix DAW, Channel Rack in FL Studio','Everything not listed below'),('Effects','A mixer slot in either one','Dub Echo, EQ, Finisher, Pump, Stems, VoxSong FX'),head=('Type','Where it goes','Plugins'),w=(16,44,40))+
 H('Automating a knob')+
 R(('Candilix DAW','Move the knob in the plugin. Then choose **Add > Automation for the most recent parameter**'),('FL Studio','Move the knob in the plugin. Then choose **Tools > Last tweaked > Create automation clip**'),w=(22,78)))

page('Dragging notes into your song','From Chord Studio, Drums, Acid and Stems',
 T('Some plugins can write notes and hand them to your DAW. Look for a button such as **Drag to FL**, **Drag beat**, **Drag song** or **Drag MIDI**. The name on the button says FL, but it drags an ordinary MIDI file.')+
 C(H('Candilix DAW')+N('Click the button, hold it, and drag onto the main window. A box called **Import MIDI data** opens.','Turn off **Start new project**, so the notes go into the song you have open.','Click **Accept**, then point the new notes at the instrument you want.'),
   H('FL Studio')+N("Drag the button onto an instrument's button in the Channel Rack, or into a piano roll.",'If the import window opens, turn off **Realign events** so the notes keep their place, then confirm.'))+
 G("After you drag a beat or a song in, press Stop in the plugin. If you don't, you will hear the notes twice.")+
 H('Drum notes')+T('Drums, Chord Studio and the Session kits use the same notes, so a beat made in one plays on the others.')+
 R(('36','Kick','44','Pedal hat'),('37','Side stick','45','High tom'),('38','Snare','46','Open hat'),('39','Claps','47','Low conga'),('40','Second snare sound','48','High conga'),('41','Floor tom','49','Crash'),('42','Closed hat','50','Shaker'),('43','Lower tom','51','Ride'),head=('MIDI note','Drum','MIDI note','Drum'),w=(16,34,16,34))+
 G('In Session, notes 52 to 57 are extras that differ by kit. The beat kits keep kick, snare, claps and hats on these notes, and the named pads show the rest.')+
 G('MIDI note 60, middle C, is called C5 in FL Studio and C3 or C4 in some other DAWs. The Candilix Rack uses FL Studio names.','Note names'))

page('Using a MIDI keyboard','Switch it on once, then play any instrument',
 C(H('Candilix DAW')+N('Plug in your keyboard, then open the DAW.','Open **Options > MIDI settings**, or press **F10**.','Under **Installed MIDI input devices**, click your keyboard.','Tick **Enable**.'),
   H('FL Studio')+N('Plug in your keyboard, then open FL Studio.','Open **Options > MIDI settings**, or press **F10**.',"Under **Input**, click your keyboard's name.",'Click **Enable**. A green power symbol appears.')+F(o(22),100,'FL Studio: the green symbol means it is on'))+
 D('**No sound?** Your keyboard plays the **selected** instrument. Click the instrument in the rack, then hold a note for a second, because some sounds fade in slowly.')+
 H('What the mod wheel does')+
 R(('APEX Pro, M100, Talkbox 3, VoxSong, SoundFont, FM, Brass80, Keys, FM Pro','Adds vibrato'),('Ladder','Adds vibrato and gets brighter'),('Supersaw, DnB Keys','Gets brighter'),('DnB Bass','Adds wobble'),('Reggae Bass, Reggae Keys','Throws notes into the echo'),('Hybrid, Rack','Depends on the sound, or on the plugins inside'),('Sampler','Nothing'),w=(60,40),head=('Plugin','Mod wheel'))+
 B('**Small keyboards:** use the octave buttons to reach low bass notes and high leads','**Sampler and Drums:** the pads start at MIDI note 36, so press octave down on a 25-key keyboard','**Knobs on your keyboard:** in FL Studio, move the plugin knob with the mouse, choose **Tools > Last tweaked > Link to controller**, then turn the real knob. APEX Pro and M100 have their own MIDI learn: right-click a knob','**APEX Pro app:** choose **Setup > Audio and MIDI devices** and tick your keyboard'))

page('APEX Pro','Flagship synth. Plugin and standalone app',
 F(P/'roll.png',84)+
 C(H('Try this first')+N('Click the name on the centre screen to open **Sounds**.','Choose a group, such as Bass or Keys, and click a sound.','Turn **Macro 1 to 8** under the panel. They are the quickest way to change a sound.','Like it? Type a name in Sounds and click **Save**.'),
   H('Working with knobs')+B('Drag up or down. Hold **Shift** for fine moves','Double-click to reset','Right-click to type a value, use **MIDI learn**, or let an LFO, envelope or macro move it'))+
 R(('Oscillators A, B, C','The raw sound. Pick a wave, then set shape, level, tune and unison'),('Mixer','Sub, noise, ring and FM amounts, detune and spread'),('Filters A and B','Make the sound darker, brighter or more vocal. Run them in series or parallel'),('Envelopes','How the sound starts, holds and fades'),('LFO 1 to 4','Repeating movement: vibrato, wobble, pulsing'),('Centre screen','Six tabs. **Notes** is the piano roll (next page). Scope, Spectrum, Wave, Filter and Envelope show the sound. In Filter you can drag the curve'),w=(26,74)),lv=1,key='apex')

page('APEX Pro: the piano roll','Draw notes, play them back and see them on the keys',
 F(P/'rollbig.png',84,'Press **Bigger** for the large roll. The notes light up the keys as they play')+
 C(H('Draw a tune')+N('Click to draw a note. Drag as you draw to make it longer.','Drag a note to move it. Drag its right-hand end to change its length.','Right-click a note to remove it.','Press **Play**, or the space bar after you click in the roll.'),
   H('Record what you play')+N('Press **Rec**. The loop starts.','Play your keyboard. Your notes are added each time round.','Press **Stop** when you like it.')+
   G('The notes are saved in your song. Changing the sound keeps them.'))+
 R(('Bars','1, 2, 4 or 8 bars, then it loops'),('Grid','Where notes land, from 1/4 to 1/32, with triplets. Hold **Alt** to place notes off the grid'),('Tempo','Sets the speed in the app. In a DAW it follows your song'),('Edit','Undo and redo, copy the loop to twice the length, up or down an octave, remove all notes, and **Play whenever the song plays**'),('Bigger, Smaller','Opens the large roll. The other tabs still work above it. Click **Smaller** or the **Notes** tab to go back'),('Velocity strip','In the bigger roll, drag the bars to set how hard each note is played'),('Moving around','The mouse wheel scrolls up and down the notes. Click the small keys on the left to hear a note'),w=(20,80)),toc='The piano roll',lv=2,key='roll')

page('APEX Pro: pages and tools','Seven pages, the handy buttons and the app',
 F(o(28),92,'Routes: connect any source to any control')+F(o(29),92,'Arp + steps: drag the bars for loudness and the numbers for notes')+F(P/'page7.png',92,'Colour: filter models and wave shapes',crop=(40,565,1460,712))+
 R(('Effects','Drive, chorus, flanger, phaser, echo, space, EQ and compressor'),('Routes','16 connections from sources to controls'),('Arp + steps','Arpeggiator and 16-step pattern, in time with your song'),('Sample layers','Drop in a WAV, MP3, FLAC or AIFF. It is saved in your project'),('Playing','Mono, legato, glide, voices, quality and output'),('Stack','Each key starts 2 to 8 whole voices, a little apart in pitch and place. 3 or 4 is plenty for chords. More uses more computer power'),('Colour','Pick a model for filter A or B, and a shape to bend the wave. A model takes the place of the normal filter type. Cutoff, resonance and envelope still work'),w=(18,82))+
 C(H('Handy buttons')+B('**Undo / Redo:** step back and forward','**A / B:** compare two versions','**Mutate:** make a new variation','**Rec** (top row): record what you play to a file','**Setup:** window size, MIDI and audio'),
   H('The standalone app')+N('Open **Candilix APEX Pro** from the desktop or Start menu.','Play with the mouse, a MIDI keyboard or your computer keys. The Z row is the low octave, the Q row the high one.','No sound? Choose **Setup > Audio and MIDI devices** and pick your speakers.'))+
 G('If your computer struggles, open **Playing** and set Quality to Standard. Recordings are saved in Documents\\DJ Candilix\\Candilix APEX Pro\\Recordings.'),toc='Pages and tools',lv=2,key='stack')

page('Session','Real recorded instruments, drum kits and beat kits',
 F(I/'Session.png',84)+
 C(H('Try this first')+N('Click a group, such as **Keys** or **Strings**.','Use the arrows to step through it, or click the name for the full list.','Play. Turn **Reverb** for more room around it.','Click **Save** to keep your version.'),
   H('Play a beat kit')+N('Click **Beat kits** and choose **808 Kit**.','Click the named pads above the keys to hear each sound.','Draw a beat, or drag one in from Candilix Drums. The notes match.'))+
 R(('Tone','Low, mid and high, and a filter to darken the sound'),('Attack and Release','How slowly notes start, and how long they carry on'),('Octave, Tune, Touch','Move the keyboard, fine tune it, and set how much playing harder matters'),('Tremolo','Moves the sound in waves, like an old electric piano'),('Effects','Drive, chorus, echo and reverb'),('Load SFZ','Plays any SFZ soundbank on your PC'),w=(26,74))+
 G("To add soundbanks to the list, put their folders in Documents\\DJ Candilix\\Candilix Session\\Soundbanks and reopen your DAW. Check a soundbank's own licence before you share it."),lv=1,key='session')

page('Session: the sounds','More than 250, and 13 ready-made mixes',
 R(('**Keys**','Concert Grand, Steinway Grand, House Upright, Stage Tines, Reed Electric, FM Piano, FM Clav, Harpsichord, Pipe Organ, Chamber Organ'),
   ('**Strings**','Full Strings, Short Strings, Plucked Strings, Solo Violin, Concert Harp, Folk Harp, Dan Tranh Zither, Strumstick, Bowed Psaltery'),
   ('**Brass and wind**','Brass Section, Brass Stabs, Tenor Sax, Soprano Sax, Sax Stabs, Real Flute, Tenor Recorder, Ocarina, Harmonica'),
   ('**Mallets**','Marimba, Xylophone, Balafon, Vibes, Bright Vibes, Glockenspiel, Tubular Bells, Hand Chimes, Kalimba, Mbira, Wine Glasses'),
   ('**Bass and guitar**','Finger Bass, Clean Guitar'),
   ('**Drums**','Live Room Kit, Big Stage Kit, Tight Funk Kit, Brush Kit, Latin Percussion, World Percussion'),
   ('**Beat kits**','19 kits, from 808, 909 and House to Jungle, Trap and UK Garage'),
   ('**Beat bass, Beat keys, Beat synths**','190 sounds from the same packs, playable across the keyboard'),
   ('**Candilix mixes**','13 ready-made mixes, including Dub Room Drums and Dusty Breaks'),head=('Group','Sounds'),w=(26,74))+
 F(I/'Session2.png',72,'A beat kit. The named pads show what each key plays')+
 B('The real drum kits have soft to loud recordings and several takes, so repeats do not sound the same','The kits also answer from C5 up, where FL Studio step buttons play','Latin Percussion has one sound on each key from MIDI note 36 to 51')+
 G('You can use every sound in your own music, including music you sell.'),toc='The sounds',lv=2,key='sounds')

page('Chord Studio','Writes chords, bass lines and rhythms',
 F(I/'ChordStudio.png',76)+
 C(H('Try this first')+N('Pick a starting idea at the top and press **Play**.','Press **Write new** until you like the chords. Click the padlock on any chord you want to keep.','Pick a rhythm under one of the eleven styles.','Drag chords, bass and beat into your song (see page {drag}).'),
   H('Good to try')+B('**Library** has 194 progressions sorted by mood and 116 sorted by style','Click a chord to hear it. Click it again to swap it or change its notes and length','Each white key from C5 plays one of your chords, in rhythm'))+
 R(('Adventure','How daring Write new is'),('Sevenths, ninths','Makes the chords richer'),('Close, Smooth','How the notes of each chord are spread, and how they move to the next'),('House stab','A voicing that slides one hand shape around, like a sampled chord'),('Play with song','Plays by itself when your song plays. Turn it off once you have dragged the notes in'),w=(26,74))+
 G('Reggae rhythms are written for about 70 to 85 BPM. If your project is at 140 to 170, halve it.'),lv=1,key='chord')

page('Drums','Sixteen drums made from scratch',
 F(I/'Drums.png',82)+
 C(H('Try this first')+N('Pick a kit at the top and click the pads.','Click a pad, then drag the points on the picture to redraw the drum.','Press **New sound** for a fresh version of that pad.','Press **Listen** to hear the kit play.'),
   H('Put it in your song')+B('**Drag beat** gives your DAW the beat as notes','**Drag sound** gives it the one drum as audio','In FL Studio the step buttons play the kick. Use the piano roll for the other pads'))+
 R(('Punch and Snap','The thump in a kick, and the very first crack of the hit'),('Tone and Body','Dark to bright, and thin to solid'),('Dirt','Warm grit through to distortion'),('Cut','Pads in the same group cut each other off, like open and closed hats'),('Squash','Makes the whole kit pump and hit harder'),('Room','Space around the kit. Kicks stay dry'),('Human','Small changes from hit to hit'),w=(26,74)),lv=1,key='drums')

page('Drums: the Beats page','72 beats and a song builder',
 F(I/'Drums2.png',84)+
 C(H('Pick a beat')+N('Press **Beats** at the top.','Choose House, UK Garage, G-Funk or Drum and Bass.','Click a beat to hear it. Click it again to stop.','Press **Matching kit** for drums that suit the style.'),
   H('Change it')+B('Click a square for soft, normal, hard, then off','Right-click clears a square','**+ Drum** adds another sound'))+
 H('Build a whole song')+
 N('Double-click a beat, or press **Add to song**.','Drag the parts to reorder them. **-** and **+** change how many bars each part lasts.','Or press **Starter song** for a whole 96-bar layout. **Undo** brings yours back.','Leave **Fills** on for a short fill before each change and a crash where the new part lands.','Press **Hear song**, then drag **Drag song** into your DAW. The whole song arrives as notes.')+
 G('Press Stop in the plugin after you drag it in, or you will hear the beat twice. The beats also play on the Session kits.'),toc='The Beats page',lv=2,key='beats')

def knobs(*r): return R(*r,w=(26,74))
page('Acid','Acid bass with a 16-step sequencer',
 F(I/'Acid.png',82)+
 H('Try this first')+N('Choose _First Squelch_ and press **Listen**.','Turn **Cutoff** and **Resonance** while it plays. That is the acid sound.','Press **New line** for a fresh pattern.','Drag **Drag MIDI** into your song, then set **Play** to Keyboard.')+
 knobs(('Pattern','Drag the notes up and down. The rows below switch each step on, and give it an accent or a slide'),('Env and Decay','How far each note opens the filter, and how quickly it closes'),('Accent and Slide','How hard accented notes hit, and how long joined notes glide'),('Sub','A clean, deep tone under the line'),('Drive','Warm grit through to full distortion'),('Wow','Sweeps the cutoff in time with your song'),('Play','Keyboard: normal notes. Hold a key: a key starts the pattern. With the song: it runs when your project plays'),('Steps','Pattern length. Odd lengths keep shifting against the beat'))+
 TRY('_Silver Smile_, _Mill Yard Jack_, _Wow Machine_, _Peak Time Scream_, _Jungle Acid_.'),lv=1)
page('Strike','Plucks, mallets, pans, bells and skins',
 F(I/'Strike.png',82)+
 H('Try this first')+N('Choose _Rosewood Marimba_ and play a few notes.','Turn **Hardness**, from a soft mallet to a hard pick.','Turn **Strike spot**. The edge is thin and bright, the middle round and hollow.','Change **Body** to hear the same hit on something else.')+
 knobs(('How it works','There are no samples. Each note is worked out as a stick, pick, bow or breath setting something ringing'),('Body','String, bars, bell, steel pan, plate, drum skin, flute or pipe'),('Ring and Material','How long it rings. Metal stays bright, wood and nylon go dull quickly'),('Bow or blow','Keeps the sound going while you hold the key'),('Second body','Something else that rings along, like the box behind a string'),('Drop','Starts sharp and falls into tune, for drums and toms'),('Mute','How quickly it stops when you let go. 0 lets everything ring on'))+
 TRY('_Thumb Piano_, _Harp of the North_, _Carnival Pan_, _Log Drum Bass_, _Tabla Bend_.'),lv=1)
page('Strings','1970s style string ensemble',
 F(I/'Strings.png',84)+
 H('Try this first')+N('Choose _Disco Ballroom_ and hold a chord.','Blend the four **Players**: violin, viola, cello and brass.','Turn **Ensemble**, the famous swirl. Add **Phaser**, its classic partner.')+
 knobs(('Attack and Release','How slowly notes fade in, and how long they carry on'),('Swell','Notes keep growing while you hold them'),('Bright and Bite','Mellow to shimmering, and extra edge'),('Low end','Turn it down to leave room for your bass'),('Drift','Tuning that wanders a little, like old circuits'),('Echo, Reverb, Size','Echoes in time with your song, and the space around it'))+
 TRY('_Glitter Stabs_, _Philly Morning_, _Sunset Boulevard_, _Garage Strings_, _Phase Voyage_.'),lv=1)
page('DnB Bass and DnB Keys','For drum and bass, and anything fast',
 '<div class="two">'+F(W/'dnb-bass.webp',100,'DnB Bass')+F(W/'dnb-keys.webp',100,'DnB Keys')+'</div>'+
 C(H('DnB Bass')+N('Choose _Midnight Reese_ and hold a low note.','Turn **Detune** for a slower or faster growl.','Turn **Movement** for wobble, and pick its **Speed**.','Turn **Growl** for talking vowels.'),
   H('DnB Keys')+N('Choose _Warehouse Piano_ and play short chords.','Set **Chord** to play a full chord from one key.','Turn **Pulse** to chop the sound in time.','Move the mod wheel to brighten it.'))+
 H('DnB Bass')+knobs(('Sub level, Sub octave','A clean, deep sine underneath, always in the centre'),('Punch','Opens the filter at the start of each note'),('Phase','A slow, sweeping, hollow sound'),('Drive, Crush','Distortion, and gritty old-sampler sound'),('Width','Spreads the mid layer. The low end stays in the centre'))+
 H('DnB Keys')+knobs(('Tone','Mellow to bright'),('Punch','Opens the filter at the start of each note'),('Pulse, Speed','Chops the sound in time with your song'),('Chorus, Echo, Reverb','Width, echoes and space'))+
 TRY('Bass: _Jump Up Wobble_, _Neuro Talker_, _Liquid Glide_. Keys: _Rave Stab_, _Pirate Organ_, _Dawn Strings_.'),lv=1)
page('Reggae Bass and Reggae Keys','Roots, dub, ska and lovers rock',
 '<div class="two">'+F(W/'reggae-bass.webp',100,'Reggae Bass')+F(W/'reggae-keys.webp',100,'Reggae Keys')+'</div>'+
 C(H('Reggae Bass')+N('Choose _Lovers Flatwound_ and play low notes.','Turn **Palm mute** for shorter, thuddier notes.','Turn **Sub level** for sound-system weight.','Push the mod wheel to throw a note into the echo.'),
   H('Reggae Keys')+N('Choose _Island Skank_ and hold a chord. It plays the rhythm for you.','Set **Skank** to Off to play freely.','Turn **Chop** for shorter or longer skanks.','Push the mod wheel to throw a chord into the echo.'))+
 H('On both')+knobs(('Echo, Echo time','Dub echo, in time with your song'),('Repeats','How many echoes. Near the top it keeps going'),('Spring','Splashy spring reverb'),('Drive','Warm old amp. On the bass it goes on to fuzz'))+
 H('On one')+knobs(('Bass: Finger, Slide','How much of the finger or pick you hear, and slides between notes that overlap'),('Keys: Chord, Swing','A full chord from one key, and a lazy feel on the in-between notes'),('Keys: Low cut','Thins the sound so the bass has room'))+
 TRY('Bass: _Heavyweight Dub_, _Ska Runner_, _Bogle Bounce_. Keys: _Lovers Bubble_, _Far East Melodica_, _Horn Section_.')+
 G('While your song plays, skanks stay in time with the beat. With it stopped, they start as soon as you press a key.'),lv=1)
page('FM Pro','Six-operator FM synth',
 F(I/'FMPro.png',84)+
 C(H('Try this first')+N('Choose _Velvet Tines_ and play some chords.','Turn **Bright** and **Bite**. At 0 you hear the sound as it was made.','Click **Bass** or **Bell and mallet** to jump to other sounds.','Click **Save** to keep your version.'),
   H('Open a .syx bank')+N('Click **Open bank** and pick a file, or drop a .syx file on the window.','Choose **FM bank** to see its 32 sounds.','Keep banks in Documents\\Image-Line\\ Candilix FM\\Banks to see them in the menu.'))+
 knobs(('Bright, Bite, Grit','Darker or brighter, softer or sharper, smoother or rougher'),('Attack to Release','Start at 0, which is how the sound was made'),('Voices and Glide','Poly plays chords, Mono plays one note. Use Glide with Mono'),('Vibrato and Tremolo','Pitch wobble, and movement from left to right'),('Effects','Chorus, echo and reverb'))+
 G("The bank is saved inside your song. Bank files are other people's work, so check you are allowed to before you share one. Candilix Starter Bank.syx is original, and you can share it."),lv=1,key='fmpro')

# --- suite plugins
page('Rack','Up to six instruments, played as one',F(o(34),66)+
 C(H('Try this first')+N('Click **Racks** and choose a ready-made rack.','Play low and high notes. Many racks put a bass on the left and chords on the right.','Click a layer on the left to see its plugin.'),
   H('Build your own')+N('Click **+ Add a plugin** and choose a Candilix instrument, or any other VST3 instrument.',"Add more layers, then set each one's volume and pan.",'Click **Keys** to split the keyboard, or play every layer everywhere.','Click **Racks** to save it.'))+
 knobs(('M / S / X','Mute, solo or remove the layer'),('Low key / High key','The lowest and highest notes the layer plays'),('Transpose','Moves the layer up or down in semitones'),('Knobs 1 to 8',"Click a knob's name, then move a control inside a plugin. The knob now moves it, and your DAW can automate it"),('Keyboard','Shows or hides the on-screen keys. Dimmed keys are outside the selected layer'),('Pop out','Opens the plugin in its own window'),('T','Appears when Talkbox 3 is in the rack. Sends that layer through the Talkbox'))+
 G("The Rack loads your plugins, it doesn't contain them, so keep them installed. It takes instruments only, and a rack can't hold another rack. If one plugin crashes it can close the whole DAW, so save often."),lv=1)
page('Hybrid','Deep synth with over 3,000 sounds',F(o(38),80)+
 C(H('Try this first')+N('Click the sound name at the top to open the sound browser.','Choose a category, such as Basses, Leads or Pads.','Use the arrows next to **Patch** and **Category** to step through sounds.','Click the heart to mark a favourite.'),
   H('Change a sound')+N('Move **Filter 1 Cutoff** for brighter or darker.','Change the **Amp EG** sliders for longer or shorter notes.','Click an empty effect slot at the top right and choose an effect.','Click **Save** to keep your version.'))+
 knobs(('Scene A / B','Two complete sounds. Use Split or Dual to play both'),('Oscillator 1, 2, 3','Classic, wavetable, FM, string and other types. Click the type name to change it'),('Macro 1 to 8','Eight performance knobs. Many sounds use them already'),('LFO and envelope row','Pick one, then drag it onto a slider to make it move'),('Menu','Window zoom, tuning, MIDI and other settings'))+
 G("Hybrid is a Candilix-styled build of Surge XT, a respected open-source synth. The Surge XT manual explains every control in depth. Please don't send problems with this version to the Surge team."),lv=1)
page('M100','Classic workstation: programs and combinations',F(o(42),80)+
 C(H('Try this first')+N('Click the orange screen to open the list of 145 programs. Try _House Piano_.','Use **<** and **>** to step through them.','Click **COMBI** next to the screen, then the screen itself, for 60 layered and split combinations.'),
   H('Make it yours')+N('Pick the **Program** page, then Osc, Filter, Amp, Seq, Osc 2 or Tone.','Turn the knobs, or drag the curves.','Click **Save**. Your sounds go in Music\\Candilix M100\\Presets.'))+
 knobs(('Program page','The sound itself: source, filter, volume shape and wave sequence'),('Effects page','Two effects with 33 types, such as hall, chorus and rotary speaker, plus EQ'),('Combi page','Up to eight programs together, each with its own key range, loudness and pan'),('Mod page','Eight connections, for example mod wheel to filter'),('Load SFZ','Use your own SFZ sampled instrument'),('Knobs','Double-click to reset. Right-click for MIDI learn'),('INIT','Starts again from a plain sound'))+
 G('M100 is a Candilix-styled build of Kong M100, an open-source synth inspired by late-1980s workstations. It contains no code or sounds from the original hardware.'),lv=1)
page('Talkbox 3','Make your synth talk',F(o(46),70)+
 C(H('Try this first')+N('Set Voice to **Word maker** and choose _Wow_ or _Yeah_.','Play one note at a time, around the middle of the keyboard.','Turn up **Glide** and slide between notes.'),
   H('Use your own words')+N('Set Voice to **Recording** and drop a clear vocal on the window (WAV, MP3, FLAC, AIFF or OGG).','Choose when it plays: each phrase, every note, loop, or follow the song.','Play your tune. The synth speaks your words.'))+
 knobs(('Voice','**Word maker** speaks by itself. **Recording** uses your file. **Live input** uses audio sent into the plugin'),('Sound','**Built-in synth**, or **Rack layers** when it is inside the Candilix Rack'),('Synth row','Tone, glide, pitch bend and vibrato'),('Tube row','The plastic tube of a real talkbox: length, damping and echo'),('Mouth row','How open and driven the voice is, and how much you hear'))+
 G("It plays one note at a time. For talking chords, put it in the Rack, set Sound to Rack layers and click **T** on another layer. Your project remembers where a recording is, so don't move the file."),lv=1)
page('VoxSong and VoxSong FX','Turn speech into singing','<div class="two">'+F(o(52),100,'VoxSong, the instrument')+F(o(54),100,'VoxSong FX, the effect')+'</div>'+
 C(H('VoxSong')+N('Play a few notes. The demo phrase sings.','Click **Load** and choose a recording of one clear voice, up to 90 seconds, with no music behind it.','Each key sings the next syllable and holds it as long as you hold the key. Chords sing in harmony.'),
   H('VoxSong FX')+N('Put it in the mixer slot of a vocal or microphone track.',"Set Pitch from to **Scale** and pick your song's key.",'Lower **Tune** for natural, raise it for robotic.'))+
 knobs(('One syllable each','Every key sings the next syllable. Click a syllable to sing it next. Double-click to add or remove a split'),('Whole phrase / Restart phrase','Speaks the phrase straight through on your notes'),('Follow song','Keeps the recording in time with your song'),('Pitch from Keys or Scale','**Keys**: you play the tune. **Scale**: it finds a tune in the key you pick'),('Tune, Glide, Vibrato','How tightly it follows the note, how it slides, and how it wobbles'),('Brightness, Body','Tone. Body makes the voice sound bigger or smaller'),('Clarity, Gate, Mix','Live voices only'))+
 G("Speech is usually low, so play low notes or use the octave menu. VoxSong keeps your recording inside the project. VoxSong FX adds 24 ms of delay and can't go in the Rack. Only use voices you have permission to use."),lv=1)
page('SoundFont','Plays SF2 sound sets','<div class="side">'+F(o(58),100)+'<div>'+H('Try this first')+N('Click the box under **Patch**.','Choose **GeneralUser GS**, which comes with the suite.','Click the sound name and choose one of more than 250 instruments, or one of 13 drum kits.','Play.')+H('Add your own')+N('Put your .sf2 files in the _Soundfonts_ folder (see page {inst}).','Open the list again to find them.')+'</div></div>'+
 knobs(('Two number boxes','Patch and bank. Drum kits are in bank 128'),('Reverb and Chorus','Send amount, once an output is chosen. In FL Studio, the numbers pick which extra output the effect uses'),('Envelope 2',"Attack, decay, sustain and release. Leave it alone to use the sound's own settings"),('LFO 2','Adds vibrato: delay, amount and speed'),('Misc','Filter cutoff and modulation'),('Linear','Playback quality. Leave it on linear if unsure'),('Multi','Plays several sounds on different MIDI channels'))+
 G("Free SoundFonts are easy to find online. Check each one's licence before you release music with it. Candilix SoundFont is a restyled build of SFLT by Ash Taylor. GeneralUser GS is by S. Christian Collins."),lv=1)
page('Sampler','16 pads for drums, loops and one-shots','<div class="side">'+F(W/'sampler.webp',100)+'<div>'+H('Build a drum kit')+N('Drag a kick from a folder onto pad 1. Add a snare, hats and more on other pads.','Click a pad to hear it. Pads 1 to 16 are MIDI notes 36 to 51.','Give open and closed hats the same **Choke** number, so one cuts the other.')+H('Chop a loop')+N('Drop a drum loop on a pad.','Click **CHOP x16** for 16 equal slices, or **CHOP HITS** to cut at each hit.','Play the slices in a new order.')+'</div></div>'+
 knobs(('SAMPLE tab','Level, tune, pan, velocity, attack, release and reverb send for the chosen pad'),('FILTER tab','Low-pass, high-pass, band-pass or notch, with its own envelope'),('OSC tab','Add a synth wave under the sample, for example a sine under a kick'),('MOD tab','Slow or fast movement of pitch, filter, volume or pan'),('MODE','**One-shot** plays to the end, **Gate** stops when you let go, **Loop** repeats'),('Bit depth, Sample rate, Vintage','Gritty, old-school sampler sound for the whole kit'),('KEYS','**Pads** plays all 16 pads. **Chromatic** plays the chosen pad up and down the keyboard'))+
 G('It loads WAV, MP3 and FLAC. Keep your sample files where they are after you load them, and keep a copy with your project.'),lv=1)
page('The five classic synths','Controls that FM, Ladder, Supersaw, Brass80 and Keys share',T('These five plugins look alike and work alike. Learn one and you know them all.')+F(o(64),80)+
 knobs(('Choose a sound','Click the **arrows** at the top, or click the **name** for the full list'),('Turn a knob','Drag up or down, or use the mouse wheel. Double-click to reset'),('Change a wave or mode','Click the box to step to the next choice'),('Play it','Pitch wheel, mod wheel and sustain pedal all work'),('Keep your own sound','Save it with your song. In FL Studio, you can also use the plugin window menu and choose **Save preset as**'))+
 H('Words you will see on all of them')+
 knobs(('Cutoff','The filter. Lower is darker, higher is brighter'),('Resonance','Emphasises the cutoff point. High settings whistle'),('Env Amount','How far the filter envelope moves the cutoff'),('Attack','How slowly the sound starts'),('Decay and Sustain','How it settles, and the level it holds at'),('Release','How long it rings after you let go'),('Velocity','How much harder playing changes the sound'),('Chorus, Delay, Reverb','Width, echoes and room. **Delay ms** is the echo time and **FB** is how many echoes'))+
 G('Quarter-note echo time in ms = 60,000 ÷ tempo. At 125 BPM that is 480 ms. Halve it for eighth notes.','Echo in time'),lv=1)
def syn(n,t,sub,img,w,first,rows,tr): page(t,sub,F(o(img),w)+H('Try this first')+N(*first)+knobs(*rows)+TRY(tr),lv=2)
syn(0,'FM','Four-operator synth: electric pianos, bells and basses',68,78,('Choose _Tine Electric Piano_ and play some chords.','Turn **Mod Depth**. Lower is soft and round, higher is bright and metallic.','Change **Algorithm** to hear the same settings connected in a different way.'),(('How it works','Four sound sources, called operators, shape each other instead of using a filter'),('Algorithm','How the four are connected. **2>1** means operator 2 shapes operator 1. **Additive** plays all four side by side, like an organ'),('Ratio',"The operator's pitch compared with the note. Whole numbers sound musical, in-between numbers sound like bells"),('Level','On an operator you hear, volume. On one that shapes another, brightness'),('Feedback','Adds edge, from smooth to buzzy'),('Key Scale','Makes high notes softer, like a real electric piano'),('Vel>Mod','Play harder for a brighter sound')),'_UK Garage FM Stab_, _House Organ Stab_, _FM Slap Bass_, _Glass Bell_, _Clav Funk_.')
syn(0,'Ladder','Three oscillators and a warm filter',72,90,('Choose _Low G-Funk Bass_ and play low notes.','Turn **Cutoff** and **Resonance** while a note plays.','Choose _G-Funk Whine Lead_, set Voice Mode to **Legato** and turn up **Glide** for sliding leads.'),(('Osc 1, 2, 3','Wave, octave, detune and level for each. A little detune makes the sound thicker'),('Noise','Adds hiss, useful for wind and drum sounds'),('Drive','Pushes the filter for warmth and grit'),('Voice Mode','**Poly** plays chords. **Mono** plays one note. **Legato** slides without restarting the sound'),('Glide','How long the slide between notes takes'),('LFO>Pitch, LFO>Filter','Vibrato, or a wobble bass')),'_Fat Bass_, _Garage Wobble Bass_, _Acid Squelch_, _Reese Bass_, _Talking Bass_.')
syn(0,'Supersaw','Seven stacked saws and an arpeggiator',76,90,('Choose _Supersaw Lead_ and hold a chord.','Turn up **Detune** and **Side Mix** for a wider, bigger sound.','Set **Arp** to On and hold the chord again. It plays in time with your song.'),(('Unison','How many copies play at once, from 1 to 7'),('Detune and Side Mix','How far apart the copies are tuned, and how loud the side ones are'),('Stereo','Spreads the copies left and right'),('Sub','Adds a deep note underneath'),('Arp Mode','Up, down, up and down, random, or the order you played'),('Arp Rate','Step speed. T means triplet'),('Arp Octaves and Gate','How far it climbs, and how long each step lasts')),'_Trance Pluck_, _UK Garage Chord Stab_, _Epic Rave Pad_, _Uplifting Arp 1/8_, _Pop Lead Bright_.')
syn(0,'Brass80','Two layers, for 1980s-style brass and pads',80,80,('Choose _Skyscape Brass Swell_ and hold a low chord.','Turn **Brilliance** to make the whole sound darker or brighter.','Turn down **L2 Level** to hear layer 1 on its own.'),(('Layer I and Layer II','Two full sounds. Tune them slightly apart for a rich sound'),('HPF','Cuts the low end. Raise it for thinner strings'),('LPF','Cuts the high end. Lower it for warmer brass'),('Swell Amt','How much the sound opens up as each note starts'),('PWM','Slow movement for Pulse waves, like a string machine'),('Bend Range','How far your pitch wheel moves, in semitones')),'_Funk Brass Stab_, _Soul Strings Swell_, _Analog Poly Pluck_, _80s Chord Stab_, _Ice Choir Pad_.')
syn(0,'Keys','Pianos, organs, choirs and bells',84,66,('Choose _K House Piano Stab_ and play short chords.','Try _K Soul Organ Swell_ and use your mod wheel.','Raise **Osc2 Level** to layer a second sound under the first.'),(('Osc 1 and Osc 2','18 waves each, including organ, tine, strings, choir, brass, flute and marimba'),('FM 1>2','Lets the oscillators shape each other, for bells and metal'),('Morph (Env)','Moves from one wave to the other as the note plays'),('Unison','Up to three copies, for width'),('Noise / Hit','Adds a breath or key click at the start'),('Filter and Slope','Low, high or band pass. 24 dB cuts more sharply than 12 dB'),('LFO Delay','Waits before the vibrato starts')),'_K Digital Piano_, _K Full Organ_, _K Choir Aah_, _K Glass Pad_, _K Digital Sub Bass_.')
page('VXT',"Optional: runs a hardware synth's own software",D("**Read this first:** VXT makes no sound until you add a system file. The file belongs to Roland, so it isn't included, and you must get it from Roland yourself. Please don't share it.")+F(o(88),46,'What you see before the file is added')+
 H('Setting it up')+N('Run the suite installer and tick **Candilix VXT**.',"Go to Roland's support website, find **V-Synth XT**, and open Updates & Drivers.","Download **V-Synth XT System Update Version 2.02 (PC)**. The file is called VSYNTHXTv202.zip. **Don't unzip it.**",'Open VXT in your DAW and click the gear to open **Setup**.','Next to **Package**, click **Choose** and pick the zip.','Wait about a minute. This only happens the first time.')+
 H('Using it')+knobs(('Patch browser','Choose one of the factory patches'),('Random','Makes a new patch from the current one'),('LCD','Switches to the original front panel and screen'),('IN and OUT','Input and output level'),('Setup > Buffer','Raise it if you hear crackles. Higher settings add more delay'))+
 G("VXT copies the hardware in software, so it needs a fairly fast computer. It is a restyled build of VXT Emulator by Zerosize Audio. Roland and V-Synth are trademarks of Roland Corporation, which doesn't make or endorse this plugin."),toc='VXT (optional)',lv=1)
# effects
page('Dub Echo','Effect: tape echo, spring reverb and shimmer',F(I/'DubEcho.png',82)+
 C(H('Try this first')+N('Put it on a vocal, snare or skank.','Choose _Sound System_.','Move **Bend** while it plays for the dub pitch dive.','Press **KICK IT** to crash the spring.'),
   H('Catch one word')+N('Set **Listen to** to Only on Throw.','Hold **THROW** when the word comes round.','To do it in a song, automate the Throw knob.'))+
 knobs(('Time','Gap between echoes, locked to your song'),('Repeats','Above 100 the echoes build up by themselves. Turn it down to stop them'),('Low cut, High cut','Thin out and darken each echo, so the bass stays clear'),('Shimmer','Each echo climbs an octave. Try it on a breakdown piano or vocal'),('Spring, Twang','How loud the spring is, from a soft wash to a metallic splash'),('Duck','Echoes drop while the sound plays, then swell up in the gaps'),('Dry','The original sound. Turn it to 0 on a send track'))+
 TRY('_Snare Throw_, _Last Word_, _Garage Triplets_, _Surf Splash_, _Rising Breakdown_.'),lv=1)
page('EQ','Effect: cuts only when a sound gets harsh or boomy',F(I/'EQ.png',80)+
 H('Try this first')+N('Put it on a vocal, a synth or a whole mix and choose _Catch Everything_.','Drag the points to move a band.','Turn **Sensitivity** up to make it cut more often.','Set **Listen** to Only what\'s cut to hear what it takes away.')+
 knobs(('Boom, Mud, Harsh, Sizzle','The most each band may cut. It only cuts while the sound is too strong there'),('Boom at, Mud at, Harsh at, Sizzle at','Where each band listens'),('Low cut, High cut','Remove everything below or above'),('Low, Air','Weight at the bottom, sparkle at the top'),('Let go','How quickly the sound comes back after a cut'))+
 D('**Before you export:** set Listen back to **Finished**.')+
 TRY('_Smooth Vocal_, _Tame the S Sounds_, _Room for the Kick_, _Calm Harsh Synth_, _Gentle Whole Mix_.'),lv=1)
page('Pump','Effect: pumping, gating and wobble',F(I/'Pump.png',86)+
 H('Try this first')+N('Put it on pads or bass, not on the kick. Choose _House Pump_.','Turn **Amount** for a deeper dip.','Drag the points to draw your own shape.')+
 knobs(('Speed','How long one trip through the shape takes. 1/4 is once per kick in house'),('Swing, Shift','Adds bounce, or moves the shape earlier or later'),('Smooth','Rounds off the corners. Turn it up if you hear ticks'),('Works on, Split','Pump the whole sound, or only its lows or highs'),('Filter, Resonance','The shape also closes a filter, for wow and wobble'),('Spread','Runs the right side later than the left, so it moves across'),('Flip','Turns the shape upside down'))+
 TRY('_Gentle Breathe_, _Trance Gate_, _Skank Chop_, _Garage Shuffle_, _Wow Wobble_.'),lv=1)
page('Finisher','Effect: warmth, glue and loudness for a finished track',F(I/'Finisher.png',86)+
 C(H('The quick way')+N('Put it last on the Master, with other limiters off.','Click **One button** and pick Streaming, Dance demo or Club.','Play the loudest part for about 10 seconds so it can learn the song.','It evens out the tone and sets the loudness. It remembers the result with your song.'),
   H('By hand')+N('Choose a preset, such as _House Finish_.','Turn **Warmth** and **Glue** until it sounds like one record.','Turn **Loudness** up. It sounds best when the limiter holds under about 5 dB.'))+
 knobs(('Low, Body, Presence, Air','Weight, thickness, bite and sparkle'),('Bigger','Lifts the quiet detail and holds the loud hits. 20 to 40 suits a whole song. Go higher on a drum bus'),('Width','Narrow to extra wide'),('Mono bass','Keeps the lows in the middle, for clubs. 0 is off'),('Ceiling','The loudest any peak may go'),('Listen','Compare Before and Finished at the same loudness'))+
 D('**Before you export:** set Hearing back to **Finished**.')+
 TRY('_Club Weight_, _Soul and Reggae_, _G-Funk Glide_, _Streaming Safe_, _Peak Time_.'),lv=1,key='fin')
page('Stems','Effect: split a song into parts',F(o(92),74)+
 C(H('Split a song')+N('Load **Stems** in a mixer slot. It is an effect.','Drop a song on it, or click **Load song**.','Choose **Vocals + Instrumental**, **4 stems** or **6 stems**.','Click **Separate**. You can keep working while it runs.'),
   H('Use the stems')+B('Mute, solo and mix them with **M**, **S** and the sliders','Click and drag **Drag WAV** to put a stem in your song or a folder','**Play** listens while your DAW is stopped','**Line up here** starts the song at the playhead'))+
 knobs(('Fast / Best','Best is cleaner and takes about three times as long'),('Record','Captures the sound of that mixer track while your DAW plays'),('Stems / Track','While your DAW plays, you hear your stem mix or the original track'),('Use graphics card','Experimental. Leave it off if you have any trouble'))+
 G("Stems are WAV files in Documents\\DJ Candilix\\Candilix Stems. Your project uses those files, so don't move them. No separator is perfect. Expect a little bleed, and piano is the weakest stem. Nothing is sent over the internet.")+
 D("**Copyright:** Splitting a song doesn't give you rights to it. Get permission before you release anything made from someone else's music."),lv=1)
page('Stems: MIDI and exporting','Turn a stem into notes, or save everything at once',
 H('Convert a stem to MIDI')+N("Set your project to the song's tempo. The notes are written at your project's tempo.",'Separate a song, then click **To MIDI** next to a stem. The notes appear over its waveform.','The button changes to **Drag MIDI**. Drag it into your song (see page {drag}).','Put the pattern where the song starts, and choose any instrument you like.')+
 G('Changed the tempo? Drag the MIDI out again. It is written fresh each time.')+
 H('What to expect')+R(('Bass','Good. One note at a time, with the odd wrong octave'),('Vocals','Good for the main tune. Slides and vibrato need tidying, and starts can be slightly late'),('Drums','Very good for kick, snare and closed hats (notes 36, 38 and 42). Other drums are left out or land on those three'),('Piano and Guitar','Rough chords. Expect missing and extra notes'),('Other and Instrumental','Weak, because several instruments are mixed together'),head=('Stem','Result'),w=(26,74))+
 H('Export everything')+N('Click **Export all** and choose a folder.',"Stems converts anything you haven't converted yet, then makes a new folder named after your song.","That folder opens when it's done. An earlier export is never overwritten.")+
 knobs(('A WAV for each stem','Full quality, all the same length, so they line up'),('A MIDI file for each stem','Stems with no clear notes are skipped'),('All stems.mid','Every part in one file, each on its own track. Import it into a new, empty project'))+
 G('In the FL Studio piano roll, press **Alt + Q** to pull loose notes onto the grid.','Tip'),toc='MIDI and exporting',lv=2)
page('AI button','Describe a sound and let Claude set it up',F(o(106),58)+
 C(H('Set it up once')+N('Install the free Claude desktop app from claude.ai/download and sign in with your own account.','In Claude, open **Settings**, find **Extensions**, and drag _Candilix Connector 1.1.mcpb_ from the AI Pack onto that page. Click **Install**.','Close Claude fully and open it again.'),
   H('Use it')+N('Open a Candilix plugin in your DAW and click **AI**.','Type what you want, or pick one of the three ideas.','Click **Send to Claude**. Claude opens with your prompt filled in.','Press send there. Claude may ask before it uses the connector.','Not what you wanted? Ask Claude to undo it.'))+
 knobs(('Plugins with the AI button','APEX Pro, Rack, Talkbox 3, VoxSong, VoxSong FX, Stems, the DnB and Reggae plugins, and everything in the Studio Pack, Chord Studio, FM Pro and Session'),('Other plugins','Load them in Candilix Rack and ask Claude to change that layer'),('Link on / Link off','Lets the connector reach the plugin. Send to Claude turns it on. Click it to turn it off'),('Cost',"Candilix charges nothing. Claude has its own free and paid plans, and your prompts count towards your own plan's limits"))+
 G("Claude can't hear. It sets the knobs and can play you a note, but you judge the sound. It can't place notes in your song or save your project.",'Limits')+
 G('The plugins never go online for this. Whatever Claude reads through the connector, such as knob settings, becomes part of your Claude chat.','Privacy'))
page('Fixing problems','Most things have a quick answer',
 R(("A plugin doesn't appear",'**Candilix DAW:** choose **Add > Rescan plugins**, or add its folder in **Options > Manage plugins**. **FL Studio:** run **Options > Manage plugins > Find installed plugins** again. In another DAW, check that it is 64-bit and loads VST3'),
   ('No sound from any plugin',"Check the DAW's audio device, the mixer track and the master volume. Try another instrument to compare"),
   ('No sound from SoundFont, Sampler, Rack or VXT','These start empty. Load a SoundFont, a sample, a rack or the system file first'),
   ('Session has no sounds, or only some','Install part 1, then part 2, then part 3'),
   ('No sound from the APEX Pro app','Open **Setup > Audio and MIDI devices**. Choose **Windows Audio** and your speakers, then click **Test**'),
   ('APEX Pro has no piano roll, or the Notes tab disappears','You have an older version. Install Studio Pack 1.4.1 last'),
   ('I hear every note twice','The plugin and your song are both playing. Press **Stop** in the plugin, or turn off **Play with song**'),
   ('My MIDI keyboard does nothing','It is probably switched off in your DAW. Follow page {kbd}'),
   ('Crackles, or notes sound late',"Raise the buffer length in your DAW's audio settings to stop crackles. Lower it a little at a time if notes sound late"),
   ('MIDI from Stems is out of time',"Set your project to the song's tempo, then drag the MIDI out again"),
   ("The installer can't write a file",'Close your DAW and the APEX Pro app, then click **Retry**. If it still fails, restart the computer'),
   ('My antivirus blocks it',"Check that you downloaded it from the official Candilix website. If you aren't sure, don't run it"),
   ('A plugin crashes the DAW','Make a new project and load only that plugin. If it still crashes, email the details below'),head=('Problem','What to do'),w=(32,68))+
 H('Asking for help')+f"<p>Email <b>{ME}</b> with the plugin's name, your DAW and its version, your Windows version, and what you did just before the problem. A screenshot helps. Support is offered when time allows and isn't guaranteed.</p>"+
 H('Updating and removing')+B('**Update:** close your DAW and run the new installer. Your own sounds are kept','**Remove:** open Windows **Settings > Apps**, find the Candilix pack and choose Uninstall. Songs that use a plugin need it installed, so export your tracks as audio first'))
d=re.search(r'<div class="tx".*?>(.*?)</div>',open('/home/claude/www/index.html').read(),re.S).group(1)
parts=d.split('<h3>'); page('Terms of use','The same terms you accept when you download',parts[0]+'<div class="terms">'+''.join('<div><h3>'+x+'</div>' for x in parts[1:])+'</div>')
page('Credits and licences','The people and projects behind the plugins',
 T('Several Candilix plugins are built on open-source work. Thank you to everyone who made it. None of these makers endorse Candilix.')+'<div class="small">'+
 R(('APEX Pro, Rack, Talkbox 3, VoxSong, VoxSong FX, DnB and Reggae plugins, Stems','DJ Candilix, using JUCE. APEX Pro filters and wave shapes: sst-filters and sst-waveshapers by the Surge Synth Team. Stack and 17 APEX sounds follow Pawphet-800 by SpeakingColors','AGPL-3.0'),
   ('Hybrid','Built from Surge XT by the Surge Synth Team and Vember Audio','GPL-3.0, with AGPL-3.0 parts'),('M100','Built from Kong M100 by Michi71. Samples from MuseScore_General (Frank Wen, Michael Cowgill, S. Christian Collins and others)','AGPL-3.0. Samples MIT'),
   ('SoundFont','Built from SFLT by Ash Taylor, using NIH-plug. GeneralUser GS sounds by S. Christian Collins','GPL-3.0. GeneralUser GS licence'),('VXT','Built from VXT Emulator by Zerosize Audio','GPL-3.0'),
   ('FM, Ladder, Supersaw, Brass80, Keys, Sampler','DJ Candilix, using the Steinberg VST 3 SDK (MIT). Sampler also uses dr_flac and dr_mp3 by David Reid','Copyright DJ Candilix. Free to use'),
   ('Stems engine','python-audio-separator (Andrew Beveridge), Ultimate Vocal Remover (Anjok07, aufr33), Kim Vocal 2 (KimberleyJSN), Demucs (Meta), ONNX Runtime (Microsoft), pocketfft, Basic Pitch (Spotify)','MIT, BSD and Apache 2.0'),
   ('Strike, EQ, Pump','Follow RipplerX and GATE-12 by tiagolr, Cloud Seed by Ghost Note Audio, and ZL Equalizer by zsliu98','AGPL-3.0'),
   ('Dub Echo, Strings','Follow AELAPSE by smiarx, String Machine by Jean Pierre Cimalando (after a model by Peter Whiting), and Cloud Seed by Ghost Note Audio. Shimmer follows Pawphet-800 by SpeakingColors','AGPL-3.0'),
   ('Drums, Acid','Follow Geonkick by Iurie Nistor and contributors, jdrummer by jmantra (the idea for the Beats page), and Open303 by Robin Schmidt, as extended in JC303 by midilab, David Lowenfels and contributors','AGPL-3.0'),
   ('Finisher','Follows master_me by Klaus Scheuermann, CHOW Tape Model by Jatin Chowdhury, ZL Compressor by zsliu98, ClipOnly2 by Airwindows (Chris Johnson) and Pawphet-800 by SpeakingColors','AGPL-3.0'),
   ('FM Pro','Uses msfa by Google, as extended in Dexed by Pascal Gauthier and contributors','AGPL-3.0'),
   ('Chord Studio','DJ Candilix, using JUCE under the JUCE licence. Its sounds are in the list on the next page','Copyright DJ Candilix. Free to use'),
   ('Session','DJ Candilix. The SFZ engine is sfizz (BSD 2-Clause)','AGPL-3.0'),
   ('Candilix Studio, the DAW','A modified version of Lemon Studio by ItsAlphaNeon and contributors, who do not endorse it','GPL-3.0'),
   ('Fonts','Lato, Roboto Condensed, Roboto Mono, JetBrains Mono','Open Font, Apache 2.0'),head=('Plugin or part','Made by, or built on','Licence'),w=(21,60,19))+'</div>')
page('Recordings and trademarks','Where the real instruments come from',
 T('The recordings were trimmed, tuned, levelled, looped and re-mapped for Candilix by DJ Candilix.')+'<div class="small">'+
 R(('Concert Grand, Main Room Piano','Salamander Grand Piano V3 by Alexander Holm','CC BY 3.0'),('Stage Tines, Velvet Tines (Chord Studio)','jRhodes3d by Jeff Learman','CC BY 4.0'),('Reed Electric, Grit Keys','E-piano recordings by Greg Sullivan, SFZ version by kinwie','CC BY 3.0'),
   ('House Upright','Upright Piano KW, FreePats project','CC0'),('Orchestral strings, brass, flute, harp, marimba and glockenspiel','VSCO 2 Community Edition by Versilian Studios','CC0'),
   ('Steinway Grand and the other keys, organs, folk strings, winds, saxes, mallets and percussion','Versilian Community Sample Library','CC0'),
   ('Finger bass, clean guitar','Growlybass and Emily Guitar by D. Smolken / Karoryfer','CC0'),('Live Room Kit','Virtuosity Drums by Virtuosity Musical Instruments and Versilian Studios, drummer Austin McMahon','CC0'),
   ('Big Stage Kit, Brush Kit, Tight Funk Kit','Big Rusty Drums and Unruly Drums by D. Smolken / Karoryfer','CC0'),('Beat kits, Beat bass, Beat keys, Beat synths','Mixpit sample packs','CC0'),head=('Sounds','Recorded or made by','Licence'),w=(38,46,16))+'</div>'+
 T('Links to each one are in Credits.txt, next to the plugin. The licences are at creativecommons.org.')+
 H('Getting the source code')+T('Use the source code link on the Plugins page at candilix.co.uk, or email DJ_Candilix@outlook.com. If you pass an open-source plugin on, pass on its licence and source code too.')+
 H('Trademarks')+T('FL Studio is a trademark of Image-Line. VST and ASIO are trademarks of Steinberg Media Technologies GmbH. SoundFont is a trademark of Creative Technology. Windows is a trademark of Microsoft. Roland and V-Synth are trademarks of Roland Corporation. Ableton Live, Bitwig, Cakewalk, Cubase, Pro Tools, Reaper, Steinway and Studio One belong to their owners. These names are used only to describe compatibility, similarity or sources. None of these companies makes, sponsors or endorses the Candilix plugins or the Candilix DAW.')+
 '<div class="end"><img src="LOGO" alt=""><b>GENRES BOW TO NO ONE</b><span>Thank you for downloading. Now go and make something.</span></div>')

logo='data:image/png;base64,'+base64.b64encode((W/'logo.png').read_bytes()).decode()
import math
PER=44; toc=[p for p in pages]; ntoc=1
first=2+ntoc
nums={}; by={}
for i,p in enumerate(pages): nums[p[0]]=first+i; by[p[5]]=first+i
ref={'a':str(by['apex']),'b':str(nums['DnB Bass and DnB Keys']),'c':str(nums['Drums']),'drag':str(nums['Dragging notes into your song']),'inst':str(nums['Installing']),'kbd':str(nums['Using a MIDI keyboard'])}
ref.update({k:str(v) for k,v in by.items() if k})
def fill(t): return re.sub(r'\{([a-z]+)\}',lambda k:ref[k.group(1)],t).replace('LOGO',logo)
css='''@font-face{font-family:L;src:url(@@R)}@font-face{font-family:L;font-weight:700;src:url(@@B)}
@page{size:210mm 297mm;margin:0}*{box-sizing:border-box}body{margin:0;font:10.6pt/1.42 L;color:#26282f;-webkit-print-color-adjust:exact}
.pg{width:210mm;height:297mm;position:relative;overflow:hidden;break-after:page}.pg:last-child{break-after:auto}
.hd{background:#17181d;border-bottom:1.6mm solid #ff8a1f;height:33mm;padding:0 18mm;display:flex;align-items:center;gap:5mm;color:#fff}.hd img{width:14mm}.hd h1{font-size:21pt;line-height:1.1;margin:0}.hd p{margin:1mm 0 0;color:#ffb566;font-size:10.6pt}
.bd{padding:6mm 18mm 0;height:248mm}.ft{position:absolute;left:18mm;right:18mm;bottom:8mm;border-top:.3mm solid #d5d6dc;padding-top:2mm;display:flex;justify-content:space-between;font-size:8pt;color:#5d606b}
h2{font-size:12.2pt;color:#a34a00;margin:3.4mm 0 1.4mm;line-height:1.2;break-after:avoid}p{margin:0 0 2.4mm}ol,ul{margin:0 0 2.6mm;padding-left:5.6mm}li{margin:0 0 1mm;padding-left:.6mm}li::marker{color:#c25a00;font-weight:700}
table{width:100%;border-collapse:collapse;margin:2mm 0 3mm;table-layout:fixed}th{background:#17181d;color:#fff;text-align:left;padding:1.5mm 2.6mm;font-size:10pt}td{padding:1.35mm 2.6mm;border-bottom:.25mm solid #dcdde2;vertical-align:top;line-height:1.34}tbody tr:nth-child(odd){background:#f5f5f8}table:not(:has(thead)) td:first-child{font-weight:700}
.cols{display:grid;grid-template-columns:1fr 1fr;gap:9mm}.two{display:grid;grid-template-columns:1fr 1fr;gap:5mm}.three{display:grid;grid-template-columns:repeat(3,1fr);gap:4mm;width:84%;margin:auto}.side{display:grid;grid-template-columns:42% 1fr;gap:8mm;margin-bottom:2mm}
figure{margin:0 auto 2.6mm}figure img{width:100%;display:block;border-radius:1.6mm}figcaption{text-align:center;font-size:8.6pt;color:#5d606b;margin-top:1.2mm}
.note{background:#fff3e4;border-left:1mm solid #ff8a1f;padding:2.2mm 3.4mm;margin:2.4mm 0}.dark{background:#17181d;color:#f3f1ec;border-radius:1.4mm;padding:2.4mm 3.6mm;margin:2.4mm 0}.dark b{color:#ffb566}
.tag{display:inline-block;color:#fff;font-weight:700;font-size:7.6pt;padding:.7mm 2mm;border-radius:1mm}.g{background:#1c7a43}.a{background:#a35a00}.r{background:#b3312c}
.terms{columns:2;column-gap:8mm;font-size:8.8pt;line-height:1.35}.terms h3{font-size:9.4pt;color:#a34a00;margin:0 0 .5mm}.terms p{margin:0 0 1.7mm}.terms>div:nth-child(n){break-inside:avoid-column}.terms>div:nth-child(3){break-inside:auto}
.small table{font-size:9pt}.end{background:#17181d;border-radius:3mm;text-align:center;color:#fff;padding:5mm;margin-top:5mm;display:grid;justify-items:center;gap:1.4mm}.end img{width:11mm}.end b{color:#ff8a1f}
.cover{background:#17181d;color:#fff;padding:20mm 18mm}.cover .br{display:flex;gap:5mm;align-items:center;font-size:22pt;font-weight:700}.cover .br img{width:18mm}.cover .br small{display:block;font-size:9.5pt;font-weight:400;color:#ff9d42}.cover .shot{width:100%;border-radius:2mm;margin:15mm 0 13mm;display:block}.cover h1{font-size:42pt;margin:0;line-height:1}.cover h2{font-size:18pt;color:#ff9d42;margin:3mm 0 7mm}.cover p{font-size:12pt;max-width:165mm;line-height:1.45}.cover .cf{position:absolute;left:18mm;right:18mm;bottom:14mm;border-top:.5mm solid #ff8a1f;padding-top:3mm;display:flex;justify-content:space-between;font-size:9.5pt}
.toc{columns:2;column-gap:12mm;font-size:10.6pt}.toc a{display:flex;color:inherit;text-decoration:none;gap:2mm;padding:1.32mm 0;border-bottom:.2mm solid #e3e4e8;break-inside:avoid}.toc a span{flex:1}.toc .l0{font-weight:700}.toc .l1{padding-left:4mm}.toc .l2{padding-left:9mm;color:#4b4e59}.toc a b{color:#a34a00}'''
b64=lambda p:'data:font/woff2;base64,'+base64.b64encode(p.read_bytes()).decode()
css=css.replace('@@R',b64(W/'lato-400.woff2')).replace('@@B',b64(W/'lato-700.woff2'))
def wrap(t,sub,body,n,id): return f'<section class="pg" id="{id}"><div class="hd"><img src="{logo}" alt=""><div><h1>{t}</h1><p>{sub}</p></div></div><div class="bd">{body}</div><div class="ft"><span>CANDILIX PLUGINS | USER MANUAL</span><span>{n}</span></div></section>'
out=[f'<section class="pg cover"><div class="br"><img src="{logo}" alt=""><div>CANDILIX<small>GENRES BOW TO NO ONE</small></div></div><img class="shot" src="{uri(P/"roll.png")}" alt="Candilix APEX Pro with its piano roll"><h1>Plugins</h1><h2>User manual</h2><p>Thirty-one plugins and the APEX Pro app, for the Candilix DAW and FL Studio</p><div class="cf"><span>Version 1.2 | December 2026</span><span>Windows 10 and 11 | candilix.co.uk</span></div></section>',
 wrap('Contents','Click a line to go to its page','<div class="toc">'+''.join(f'<a class="l{p[4]}" href="#p{nums[p[0]]}"><span>{p[3]}</span><b>{nums[p[0]]}</b></a>' for p in pages)+'</div>',2,'toc')]
for i,p in enumerate(pages): out.append(wrap(p[0],p[1],fill(p[2]),first+i,f'p{first+i}'))
Path('manual.html').write_text(f'<!DOCTYPE html><html lang="en-GB"><head><meta charset="utf-8"><title>Candilix Plugins User Manual</title><meta name="author" content="DJ Candilix"><style>{css}</style></head><body>{"".join(out)}</body></html>')
print(len(pages)+2,'pages')
