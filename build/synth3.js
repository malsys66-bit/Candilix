// The genre dial. Drums, bass, piano, guitar, strings and brass are recordings of real instruments; the drum machine and the other synths are made from scratch.
{
const SND = {"drums":[["kick",0.3,0.45],["snare",0.87,0.45],["ghost",1.44,0.25],["crack",1.81,0.45],["stick",2.38,0.3],["hat",2.8,0.16],["hat2",3.08,0.18],["open",3.38,0.34],["foot",3.84,0.2],["ride",4.16,1.1],["bell",5.38,1.1],["crash",6.6,1.9],["tom",8.62,0.5],["low",9.24,0.6],["clap",9.96,0.35],["tamb",10.43,0.3],["shake",10.85,0.14],["conga",11.11,0.35],["conga2",11.58,0.45],["cowbell",12.15,0.3],["k9",12.57,0.42],["k8",13.11,0.95],["s9",14.18,0.3],["c9",14.6,0.45],["h9",15.17,0.07],["o9",15.36,0.36],["r9",15.84,0.07]],"piano":[[48.08,0.3,1.9],[51.04,2.32,1.9],[54.0,4.34,1.9],[57.04,6.36,1.9],[60.04,8.38,1.9],[63.04,10.4,1.9],[66.04,12.42,1.9],[69.04,14.44,1.9],[72.04,16.46,1.9],[75.04,18.48,1.9],[78.04,20.5,1.9]],"ep":[[50.0,0.3,1.9],[55.0,2.32,1.9],[59.0,4.34,1.9],[65.0,6.36,1.9],[71.0,8.38,1.9],[76.0,10.4,1.9],[81.0,12.42,1.9],[86.0,14.44,1.9]],"guitar":[[48.08,0.3,1.2],[51.0,1.62,1.2],[57.04,2.94,1.2],[60.04,4.26,1.2],[63.04,5.58,1.2],[69.12,6.9,1.2],[72.08,8.22,1.2],[75.16,9.54,1.2],[81.08,10.86,1.2],[84.04,12.18,1.2]],"strings":[[54.96,0.3,1.9],[56.92,2.32,1.9],[59.08,4.34,1.9],[66.0,6.36,1.9],[69.12,8.38,1.9],[72.04,10.4,1.9],[76.04,12.42,1.9],[78.96,14.44,1.9],[83.04,16.46,1.9]],"horns":[[46.12,0.3,0.8],[53.08,1.22,0.8],[57.04,2.14,0.8],[60.16,3.06,0.8],[65.0,3.98,0.8],[67.08,4.9,0.8],[70.0,5.82,0.8],[77.16,6.74,0.8],[81.16,7.66,0.8],[84.08,8.58,0.8]],"clav":[[47.96,0.3,0.8],[52.0,1.22,0.8],[56.0,2.14,0.8],[60.0,3.06,0.8],[64.04,3.98,0.8],[68.04,4.9,0.8],[72.0,5.82,0.8],[76.0,6.74,0.8],[88.0,7.66,0.606]],"bass":[[28.28,0.3,1.3],[33.0,1.72,1.3],[35.92,3.14,1.3],[39.0,4.56,1.3],[45.04,5.98,1.3],[48.12,7.4,1.3],[51.08,8.82,1.3]]};
// Everything uses the white notes of the piano. Chords avoid the notes that would rub against the tune, so any key fits any groove.
const CH = { C:[36,[60,64,67]], C6:[36,[60,64,69]], Cmaj7:[36,[59,64,67]], Dm:[38,[62,65,69]], Dm7:[38,[60,65,69]], Dm9:[38,[60,64,65,69]], Em:[40,[59,64,67]], Em7:[40,[59,62,67]], F:[41,[60,65,69]], Fmaj7:[41,[60,64,69]], G:[31,[59,62,67]], G7:[31,[59,62,65]], G9:[31,[59,65,69]], Gs:[31,[60,62,67]], G7sus:[31,[60,65,67]], Am:[33,[60,64,69]], Am7:[33,[60,64,67]], Am9:[33,[60,64,67,71]] };
// The chord picker can build any other chord: a note and a type. n: semitones for the notes played (big chords leave the root to the bass).
const NOTES = ["C","Db","D","Eb","E","F","F#","G","Ab","A","Bb","B"], TYPES = { "":["Major",[0,4,7]], m:["Minor",[0,3,7]], "6":["6",[0,4,9]], "7":["7",[4,7,10]], maj7:["Maj 7",[4,7,11]], m7:["Min 7",[0,3,7,10]], "9":["9",[4,10,14]], m9:["Min 9",[3,7,10,14]], sus4:["Sus 4",[0,5,7]], "7sus":["7 sus",[5,7,10]], dim:["Dim",[0,3,6]], aug:["Aug",[0,4,8]] };
CH.Gsus4 = CH.Gs; delete CH.Gs;
const split = c => { const r = /^[A-G][b#]?/.exec(c)[0]; return [NOTES.indexOf(r), c.slice(r.length)]; };
function chord(c) { if (!CH[c]) { const [r, t] = split(c); CH[c] = [31 + (r + 5) % 12, TYPES[t][1].map(x => 60 + (r + x) % 12).map(x => x > 70 ? x - 12 : x).sort((a, b) => a - b)]; } return CH[c]; }
const has = (c, x) => TYPES[split(c)[1]][1].some(y => y % 12 == x), third = c => has(c, 3) ? 3 : has(c, 4) ? 4 : 5, fifth = c => has(c, 6) ? 6 : has(c, 8) ? 8 : 7;
// Chord sets, one chord per bar. These follow the styles in Candilix Chord Studio.
const SETS = { "UK Garage":["Am7","Fmaj7","Cmaj7","G7"], "Drum and Bass":["Am7","Cmaj7","Fmaj7","Dm7"], House:["Fmaj7","G","Am7","Em7"], Disco:["Am7","Dm7","G7","Cmaj7"], Funk:["Dm9","G9","Dm9","Em7"], "Electro Funk":["Dm7","G9","Cmaj7","Fmaj7"], "G-Funk":["Am9","Fmaj7","Em7","Am9"], Reggae:["C","F","Dm","G"], Soul:["Am7","G","Fmaj7","G7sus"], EDM:["F","G","Am","Em"], "Soft Rock":["C","G","Am7","F"] };
const VOICES = { "":"Match the groove", piano:"Piano", ep:"Electric piano", organ:"Organ", strings:"Strings", horns:"Brass", guitar:"Guitar", clav:"Clavinet", pan:"Steel pan", pad:"Soft pad", whine:"Synth lead", acid:"Acid synth" };
const PADS = ["C","Cmaj7","Dm7","Em7","F","Fmaj7","G","G7","Am7","Am9"];
// Drums: one line per drum, one character per step (X loud, x normal, o soft). fill: the last bar's change. c: chords. b: semitones above the chord's root ("f" is its fifth). n: steps in a bar (12 = triplets). sw: swing.
const G = {
  Ska:    { lift:1.12, bpm:144, n:16, bars:["C","Am","F","Gsus4"], say:"Two-tone upstrokes over a live kit", d:{ kick:"X.......X.....o.", crack:"....X.......X...", hat:"x.o.x.o.x.o.x.o.", tamb:"..x...x...x...x." }, fill:{ crack:"....X.......XoXX", tom:"..........xx...." }, c:"..x...x...x...x.", b:{0:0,4:"f",8:12,12:"f"}, v:"guitar" },
  Reggae: { lift:1.6, bpm:74,  n:16, bars:["Am","Am","Dm","Dm"], sw:.16, say:"One drop, with the bass out front", d:{ kick:"........X.......", stick:"........X.....o.", hat:"x.o.X.o.x.o.X.oo", shake:"o.x.o.x.o.x.o.x." }, fill:{ stick:"........X..x..x.", tom:"............x..x", low:"..............x." }, c:"....x.......x...", b:{0:0,6:0,8:"f",12:12,14:"f"}, v:"organ" },
  Soul:   { bpm:88,  n:16, bars:["C","Am","Dm7","Gsus4"], sw:.12, say:"A warm electric piano and a steady backbeat", d:{ kick:"X......xx.x.....", snare:"....X.......X...", ghost:".......o.o.....o", hat2:"X.x.X.x.X.x.X.x.", tamb:"....x.......x..." }, fill:{ snare:"....X.......X.xX", tom:".............x.." }, c:"x.......x.......", b:{0:0,6:0,8:"f",14:12}, v:"ep" },
  Funk:   { lift:1.12, bpm:102, n:16, bars:["Dm7","Dm7","Dm7","Gsus4"], say:"Everything lands on the one", d:{ kick:"X.x....x..x..x..", crack:"....X.......X...", ghost:".......o.o.o...o", hat:"XoxoXoxoXoxoXo.o", open:"..............x.", conga:"..o..x....o..x..", conga2:"......xx......xx" }, fill:{ crack:"....X..x..x.X.XX" }, c:"..x..x....x..x..", b:{0:0,3:0,6:12,10:0,14:"f"}, v:"clav" },
  Disco:  { lift:1.15, bpm:120, n:16, bars:["Am","F","C","Gsus4"], say:"Four on the floor, open hats and octaves in the bass", d:{ kick:"X...X...X...X...", snare:"....X.......X...", clap:"....x.......x...", hat:"xo..xo..xo..xo..", open:"..X...X...X...X.", conga:"...x..x....x..x.", conga2:".......x.......x", tamb:"o.x.o.x.o.x.o.x." }, fill:{ snare:"....X.......XxXx", tom:"..........xx...." }, c:"x.....x.....x...", b:{0:0,2:12,4:0,6:12,8:0,10:12,12:0,14:12}, v:"strings" },
  Acid:   { lift:0.8, bpm:126, n:16, bars:["Am","Am","Am","Gsus4"], say:"A squelching bass machine over a 909 style kit", d:{ k9:"X...X...X...X...", c9:"....X.......X...", h9:"xoooxoooxoooxooo", o9:"..X...X...X...X.", r9:"...x..x....x..o." }, fill:{ s9:"........o.o.xxXX", k9:"X...X...X......." }, c:"...x..x.........", cv:"organ", acid:[[0,1],0,[0],[12,0,1],[0],0,["t",1],[0],[12,1,1],[0],0,["f"],[0,1],0,[12,0,1],["t"]], v:"acid" },
  Swing:  { lift:1.35, bpm:148, n:12, bars:["C6","Am","Dm","Gsus4"], say:"A walking bass and a ride that won't sit still", d:{ ride:"x..X.ox..X.o", foot:"...x.....x..", kick:"o.....o.....", ghost:".....o.....o" }, fill:{ snare:"...x.ox.ox.X", kick:"o.....o....x" }, c:"x....x......", b:{0:0,3:"f",6:12,9:"f"}, v:"horns" },
  "G-Funk":{ lift:0.85, bpm:92, n:16, bars:["Am","Am","F","Gsus4"], sw:.1, say:"Deep bass and a high whining lead", d:{ k8:"X.....x.x.....o.", snare:"....x.......x...", c9:"....X.......X...", h9:"x.x.x.xox.x.x.x.", shake:"o.x.o.x.o.x.o.x.", cowbell:"..........o....." }, fill:{ h9:"x.x.x.xox.x.xxxx" }, c:"x...............", cv:"ep", b:{0:0,6:0,8:0,14:12}, v:"whine" } };
// How loud each drum sits, and which ones cut each other off
const LEVEL = { kick:.95, snare:.62, ghost:.2, crack:.6, stick:.55, hat:.2, hat2:.22, open:.24, foot:.2, ride:.26, bell:.2, crash:.24, tom:.5, low:.6, clap:.32, tamb:.12, shake:.12, conga:.3, conga2:.34, cowbell:.14, k9:.95, k8:.95, s9:.45, c9:.42, h9:.14, o9:.2, r9:.2 }, HATS = ["hat","hat2","open","foot","h9","o9"], HIT = { X:1, x:.72, o:.42 };
// The G-Funk tune, one row per bar
const lead = [{0:81,6:84,8:81,12:79},{0:76,8:79,12:81},{0:84,6:81,8:79,12:81},{0:79,8:74,12:76}];
const names = Object.keys(G), $ = s => document.querySelector(s), dial = $("#dial"), knob = $("#knob"), steps = $("#steps"), go = $("#go"), vol = $("#vol"), keys = $("#keys");
let g = G[names[0]], ac, master, out, on = false, mine = "", own = null, over = null, next = 0, step = 0, bar = 0, round = 0, timer, grid = [];

const chip = (group, value, text, on) => { const l = document.createElement("label"), q = document.createElement("input"), t = document.createElement("span"); l.className = "chip"; q.type = "radio"; q.name = group; q.value = value; q.checked = on; t.textContent = text; l.append(q, t); return l; };
const slots = [...document.querySelectorAll("#slots label")];
let sel = 0, cur = [];
// The four bars, and the note and type for the one that is picked
function show() { cur = own || g.bars; slots.forEach((q, i) => q.lastChild.textContent = cur[i]); slots[sel].firstChild.checked = true; const [r, t] = split(cur[sel]); document.querySelector(`[name=root][value="${r}"]`).checked = true; document.querySelector(`[name=type][value="${t}"]`).checked = true; $("#picked").textContent = "Bar " + (sel + 1) + ": " + cur[sel]; }
function choose() { const c = NOTES[document.querySelector("[name=root]:checked").value] + document.querySelector("[name=type]:checked").value; own = [...cur]; own[sel] = c; document.querySelectorAll("[name=set]").forEach(x => x.checked = x.value == "own"); show(); preview(c); }
const preview = c => { if (!on) { start(); chord(c)[1].forEach(n => note(voice(), ac.currentTime + .02, n, 1.2)); bass(ac.currentTime + .02, chord(c)[0], .6); } };
slots.forEach((q, i) => q.firstChild.onchange = () => { sel = i; show(); preview(cur[i]); });
$("#voices").append(...Object.entries(VOICES).map(([v, t]) => { const l = chip("voice", v, t, !v); l.firstChild.onchange = () => { mine = v; start(); fetchSound(voice()).then(() => { if (!on && voice() == (v || g.v)) chord(cur[sel])[1].forEach(n => note(voice(), ac.currentTime + .02, n)); }); }; return l; }));
NOTES.forEach((n, i) => { const l = chip("root", i, n, !i); l.firstChild.onchange = choose; $("#roots").append(l); });
["", "m", "7", "maj7", "m7", "9", "m9", "6", "sus4", "7sus", "dim", "aug"].map(t => [t, TYPES[t]]).forEach(([t, [n]], i) => { const l = chip("type", t, n, !i); l.firstChild.onchange = choose; $("#types").append(l); });
$("#sets").append(...[["", "The groove's own"], ...Object.keys(SETS).map(k => [k, k]), ["own", "My own"]].map(([v, t]) => { const l = chip("set", v, t, !v); l.firstChild.onchange = () => { own = v == "own" ? [...cur] : v ? SETS[v] : null; show(); }; return l; }));
const pads = PADS.map((c, i) => { const b = document.createElement("button"); b.type = "button"; b.textContent = c; b.title = "Key " + (i + 1) % 10; b.onclick = () => strum(i); $("#pads").append(b); return b; });
const voice = () => mine || g.v;
// A chord pad plays in your instrument, and the band follows it until the end of the bar
function strum(i) { start(); const c = PADS[i], [t] = when(); chord(c)[1].forEach(n => { note(voice(), t, n, 1.3); heard("pad", t, n); }); if (on) over = c; else bass(t, chord(c)[0], .5); const b = pads[i]; b.classList.add("on"); clearTimeout(b.t); b.t = setTimeout(() => b.classList.remove("on"), 220); }

names.forEach((n, i) => { const a = -126 + i * 36, r = a * Math.PI / 180, l = document.createElement("label"); l.style.left = 50 + 39 * Math.sin(r) + "%"; l.style.top = 58 - 45 * Math.cos(r) + "%"; const q = document.createElement("input"), t = document.createElement("span"); q.type = "radio"; q.name = "genre"; q.value = n; q.checked = !i; t.textContent = n; l.append(q, t); dial.append(l); q.onchange = () => pick(n, a); });
function pick(n, a) {
  g = G[n]; knob.style.setProperty("--a", a + "deg"); $("#name").textContent = n; $("#say").textContent = g.say;
  show(); if (ac) load();
  steps.style.gridTemplateColumns = `repeat(${g.n},1fr)`; steps.replaceChildren(...[...g.c].map((x, i) => { const e = document.createElement("i"); if (x == "x" || Object.entries(g.d).some(([k, l]) => /^(k|s|c|low|tom)/.test(k) && "Xx".includes(l[i]) && !/shake|cow|conga/.test(k))) e.className = "hit"; return e; }));
  if (on && timer) { const n0 = n; load().then(() => { if (on && G[n0] == g) { begin(); tick(); } }); }
}
// Each groove gets its own channel, and the last one fades fast, so two grooves never sound together
function begin() { const t = ac.currentTime; if (out) { out.gain.cancelScheduledValues(t); out.gain.setTargetAtTime(0, t, .012); } out = ac.createGain(); out.gain.value = g.lift || 1; out.connect(master); step = bar = round = 0; slideFrom = openHat = null; over = null; grid = []; next = t + .1; }
pick(names[0], -126);

function start() { if (!ac) { ac = new (window.AudioContext || window.webkitAudioContext)(); const c = ac.createDynamicsCompressor(); master = ac.createGain(); master.connect(c).connect(ac.destination); out = ac.createGain(); out.connect(master); level(); load(); } if (ac.state != "running") ac.resume(); }
// Recordings: one file per instrument, fetched the first time it is wanted. A click at the start of each file shows where the browser put the beginning.
const got = {}, asked = {};
function fetchSound(v) { if (!SND[v]) return Promise.resolve(); return asked[v] ||= fetch(`assets/snd/${v}-1.mp3`).then(r => { if (!r.ok) throw 0; return r.arrayBuffer(); }).then(d => new Promise((y, n) => ac.decodeAudioData(d, y, n))).then(b => { const d = b.getChannelData(0); let m = 0, at = 0; for (let i = 0; i < b.sampleRate * .28; i++) if (Math.abs(d[i]) > m) { m = Math.abs(d[i]); at = i; } got[v] = { b, off: at / b.sampleRate - .1, list: SND[v], by: Object.fromEntries(SND[v].map(x => [x[0], x])) }; }).catch(() => { delete asked[v]; }); }
const load = () => Promise.all(["drums", "bass", g.v, g.cv, mine].filter(Boolean).map(fetchSound));
function sample(s, x, t, rate, to, len) { const q = ac.createBufferSource(); q.buffer = s.b; q.playbackRate.value = rate; q.connect(to); q.start(t, x[1] + s.off, len ?? x[2]); return q; }
let openHat = null;
function drum(k, t, p) {
  const s = got.drums; if (!s) return; const e = ac.createGain(); e.gain.value = LEVEL[k] * p; e.connect(out);
  if (HATS.includes(k)) { if (openHat && t > openHat.t) openHat.e.gain.setTargetAtTime(0, t, .008); openHat = k == "open" || k == "o9" ? { e, t } : null; }
  sample(s, s.by[k], t, 1 + (Math.random() - .5) * .012, e); heard(k, t);
}
// The nearest recording, moved to the note that was asked for
function real(v, t, n, peak, hold, fade) { const s = got[v]; if (!s) return false; const x = s.list.reduce((a, b) => Math.abs(b[0] - n) < Math.abs(a[0] - n) ? b : a), rate = 2 ** ((n - x[0]) / 12), full = x[2] / rate, end = Math.min(hold, full - .02), e = ac.createGain(); e.gain.setValueAtTime(peak, t); e.gain.setValueAtTime(peak, t + Math.max(.01, end - .001)); e.gain.setTargetAtTime(0, t + end, fade); e.connect(out); sample(s, x, t, rate, e); return true; }
const REAL = { piano:[.5, 1.6, .15], ep:[.3, 1.5, .15], guitar:[.42, .13, .03], strings:[.3, .42, .09], horns:[.32, .34, .05], clav:[.3, .15, .02] };
// The acid line: one saw through a steep, ringing filter that opens a little more every bar
let slideFrom = null;
function squelch(t, n, len, loud, slide, open, vol = 1) { const f = hz(n), e = ac.createGain(), a = filt("lowpass", 300, 13, e), b = filt("lowpass", 300, 3, a), o = ac.createOscillator(), top = Math.min(7000, open * (loud ? 5.5 : 3.2)), p = (loud ? .3 : .21) * vol; e.connect(out); o.type = "sawtooth"; o.frequency.setValueAtTime(slideFrom || f, t); if (slideFrom) o.frequency.exponentialRampToValueAtTime(f, t + .06); for (const q of [a, b]) { q.frequency.setValueAtTime(top, t); q.frequency.exponentialRampToValueAtTime(open, t + (loud ? .16 : .11)); } e.gain.setValueAtTime(0, t); e.gain.linearRampToValueAtTime(p, t + .004); e.gain.setValueAtTime(p, t + len * .8); e.gain.linearRampToValueAtTime(0, t + len); o.connect(b); o.start(t); o.stop(t + len + .02); slideFrom = slide ? f : null; }
const level = () => { if (master) master.gain.setTargetAtTime((vol.value / 100) ** 2 * .9, ac.currentTime, .02); };
const hz = n => 440 * 2 ** ((n - 69) / 12);
function amp(t, peak, a, d) { const e = ac.createGain(); e.gain.setValueAtTime(0, t); e.gain.linearRampToValueAtTime(peak, t + a); e.gain.exponentialRampToValueAtTime(.0008, t + a + d); e.gain.linearRampToValueAtTime(0, t + a + d + .01); e.connect(out); return e; }
function osc(type, f, t, len, to, det = 0) { const o = ac.createOscillator(); o.type = type; o.frequency.setValueAtTime(f, t); o.detune.value = det; o.connect(to); o.start(t); o.stop(t + len); return o; }
function filt(type, f, q, to) { const b = ac.createBiquadFilter(); b.type = type; b.frequency.value = f; b.Q.value = q; b.connect(to); return b; }
function bass(t, n, len) { if (real("bass", t, n, .62, len, .03)) return; const e = amp(t, .5, .005, len), l = filt("lowpass", 520, 2, e); osc("sine", hz(n), t, len + .05, e); osc("sawtooth", hz(n), t, len + .05, l); }
function note(v, t, n, p = 1) {
  const f = hz(n);
  if (REAL[v] && real(v, t, n, REAL[v][0] * p, REAL[v][1], REAL[v][2])) return;
  if (v == "acid") { const was = slideFrom; slideFrom = null; squelch(t, n - 12, .34, p > 1, false, 520, .5); slideFrom = was; return; }
  if (v == "piano") { const e = amp(t, .2 * p, .002, 1.1), l = filt("lowpass", 3800, .5, e); l.frequency.exponentialRampToValueAtTime(900, t + .7); osc("triangle", f, t, 1.2, l); osc("sawtooth", f, t, 1.2, filt("lowpass", f * 3, .5, l), 4); osc("sine", f * 2, t, .5, l); }
  else if (v == "pan") { const e = amp(t, .2 * p, .002, .7); osc("sine", f, t, .8, e); osc("sine", f * 2, t, .8, amp(t, .12 * p, .001, .45)); osc("sine", f * 3.01, t, .4, amp(t, .05 * p, .001, .16)); }
  else if (v == "pad") { const l = filt("lowpass", 1100, .7, amp(t, .085 * p, .16, 1.3)); [-11, 0, 10].forEach(d => osc("sawtooth", f, t, 1.6, l, d)); }
  else if (v == "guitar") osc("sawtooth", f, t, .16, filt("bandpass", 1500, .9, amp(t, .3 * p, .002, .09)));
  else if (v == "organ") { const e = amp(t, .13 * p, .004, .17); [1, 2, 3, 4].forEach((m, i) => osc("sine", f * m, t, .25, i > 1 ? filt("lowpass", 2500, .5, e) : e)); }
  else if (v == "ep") { const e = amp(t, .17 * p, .003, .95), m = ac.createGain(); m.gain.setValueAtTime(f * 1.4, t); m.gain.exponentialRampToValueAtTime(1, t + .5); osc("sine", f, t, 1.05, m); const o = osc("sine", f, t, 1.05, e); m.connect(o.frequency); }
  else if (v == "clav") { const b = filt("lowpass", 3200, 7, amp(t, .16 * p, .001, .13)); b.frequency.setValueAtTime(3400, t); b.frequency.exponentialRampToValueAtTime(500, t + .12); osc("square", f, t, .2, b); }
  else if (v == "strings") { const l = filt("lowpass", 2600, .6, amp(t, .085 * p, .03, .34)); [-9, 8].forEach(d => osc("sawtooth", f, t, .45, l, d)); }
  else if (v == "horns") { const l = filt("lowpass", 700, 1, amp(t, .13 * p, .018, .24)); l.frequency.linearRampToValueAtTime(2600, t + .05); [-6, 7].forEach(d => osc("sawtooth", f, t, .32, l, d)); }
  else { const e = amp(t, .1 * p, .03, .85), o = osc("triangle", f * .985, t, .95, e), z = osc("sawtooth", f * .985, t, .95, filt("lowpass", 2200, 1, e)); for (const q of [o, z]) q.frequency.exponentialRampToValueAtTime(f, t + .035); }
}
const heard = (kind, t, n) => window.onnote && window.onnote(kind, t, n);          // for the tests
function tick() {
  while (next < ac.currentTime + .2) {
    const i = step, b = bar, t = next, one = g.n == 12 ? 60 / g.bpm / 3 : 60 / g.bpm / 4, name = over || (own || g.bars)[b], [root, ch] = chord(name), bv = $("#band").checked && mine ? mine : g.cv || g.v, late = t + (g.sw && i % 2 ? one * g.sw * 2 : 0), off = x => x == "f" ? fifth(name) : x == "t" ? 12 + third(name) : x;
    const beat = b == 3 ? { ...g.d, ...g.fill } : g.d; for (const k in beat) if (HIT[beat[k][i]]) drum(k, late, HIT[beat[k][i]] * (.94 + Math.random() * .06));
    if (!i && !b && round && g.d.kick && g.n == 16) drum("crash", t, 1);
    if (g.b && i in g.b) { const s = Object.keys(g.b).map(Number), z = s[s.indexOf(i) + 1] ?? g.n, m = root + off(g.b[i]); bass(late, m, Math.min(.9, (z - i) * one * .9)); heard("bass", t, m); }
    if (g.acid && g.acid[i]) { const [x, loud, slide] = g.acid[i], m = root + off(x); squelch(t, m, one * (slide ? 1.08 : .72), loud, slide, 260 + 900 * (.5 - .5 * Math.cos((round * g.n * 4 + b * g.n + i) / (g.n * 8) * 2 * Math.PI))); heard("bass", t, m); }
    if (g.c[i] == "x") ch.forEach(n => { note(bv, late, n, g.v == "whine" || g.acid ? .6 : 1); heard("chord", t, n); });
    if (g.v == "whine" && !own && !over && i in lead[b]) { note("whine", t, lead[b][i], .9); heard("lead", t, lead[b][i]); }
    grid.push([t, ch]); if (grid.length > 40) grid.shift();
    const lamps = steps.children; setTimeout(() => { if (on && lamps[i]) slots.forEach((q, k) => q.classList.toggle("now", k == b)); for (let k = 0; k < lamps.length; k++) lamps[k].classList.toggle("now", k == i); }, Math.max(0, (t - ac.currentTime) * 1000));
    next += one; if (++step == g.n) { step = 0; over = null; bar = (bar + 1) % 4; if (!bar) round++; }
  }
}
function play(yes) { on = yes; clearInterval(timer); timer = 0; go.textContent = on ? "Stop the groove" : "Play the groove"; go.setAttribute("aria-pressed", on); if (on) { start(); go.textContent = "Loading the band"; Promise.race([load(), new Promise(r => setTimeout(r, 4000))]).then(() => { if (!on || timer) return; go.textContent = "Stop the groove"; begin(); timer = setInterval(tick, 25); tick(); }); } else { if (out) begin(); [...steps.children].forEach(e => e.classList.remove("now")); slots.forEach(q => q.classList.remove("now")); } }
go.onclick = () => play(!on); vol.oninput = level; document.addEventListener("visibilitychange", () => { if (document.hidden && on) play(false); });

// keyboard: the ten white keys play a five-note scale over two octaves, and each black key plays its upper neighbour with the octave below. No key can clash.
const black = [1, 3, 6, 8, 10], letters = "awsedftgyhujkolp;", btn = []; let w = 0;
for (let i = 0; i < 17; i++) { const b = document.createElement("button"), bk = black.includes(i % 12); b.type = "button"; b.className = bk ? "bk" : "wh"; b.textContent = letters[i].toUpperCase(); b.setAttribute("aria-label", "Key " + (i + 1)); if (bk) b.style.left = w * 10 + "%"; else w++; b.dataset.n = i; keys.append(b); btn.push(b); }
const five = [60, 62, 64, 67, 69, 72, 74, 76, 79, 81]; let wn = 0; const tone = btn.map((b, i) => black.includes(i % 12) ? [five[wn], five[wn] - 12] : [five[wn++]]);
// While a groove plays, a key waits for the next step (a tenth of a second or so), unless it is only just late
function when() { const t = ac.currentTime + .004; if (!on || !timer) return [t]; const f = grid.find(x => x[0] >= t), p = grid.filter(x => x[0] < t).pop(); return p && t - p[0] < .035 ? [t, p[1]] : f || [t]; }
// A key that sits right next to one of the chord's notes would rub, so it steps onto that note instead. That keeps every key in tune with any chord.
const fit = (n, ch) => { if (!ch) return n; const has = p => ch.some(c => (c - p) % 12 == 0); return has(n) ? n : has(n + 1) ? n + 1 : has(n - 1) ? n - 1 : n; };
function hit(i) { const b = btn[i]; if (!b) return; start(); const [t, ch] = when(); tone[i].map(n => fit(n, ch)).forEach(n => { note(voice(), t, n, tone[i].length > 1 ? 1.1 : 1.6); heard("key", t, n); }); b.classList.add("on"); clearTimeout(b.t); b.t = setTimeout(() => b.classList.remove("on"), 170); }
let last = null; const at = e => { const b = document.elementFromPoint(e.clientX, e.clientY); return b && b.parentNode == keys ? +b.dataset.n : null; };
keys.addEventListener("pointerdown", e => { const n = at(e); if (n === null) return; e.target.releasePointerCapture?.(e.pointerId); last = n; hit(n); });
keys.addEventListener("pointermove", e => { if (!e.buttons) return; const n = at(e); if (n !== null && n !== last) { last = n; hit(n); } });
keys.addEventListener("click", e => { if (!e.detail && e.target.dataset.n) hit(+e.target.dataset.n); });
addEventListener("keydown", e => { if (e.repeat || e.ctrlKey || e.metaKey || e.altKey) return; const d = "1234567890".indexOf(e.key); if (d >= 0) return strum(d); const i = letters.indexOf(e.key.toLowerCase()); if (i >= 0) hit(i); });
}
