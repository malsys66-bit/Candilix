// The genre dial. Every sound is made in the browser: no samples and no recordings.
{
// Everything uses the white notes of the piano. Chords avoid the notes that would rub against the tune, so any key fits any groove.
const CH = { C:[36,[60,64,67]], C6:[36,[60,64,69]], Am:[33,[60,64,69]], F:[41,[60,65,69]], Dm:[38,[62,65,69]], Dm7:[38,[60,65,69]], Gs:[31,[60,62,67]] };
// Drums and chords: one character per step. bass: semitones above the chord's root on the steps given. n: steps in a bar (12 = triplets).
const G = {
  Ska:    { bpm:144, n:16, bars:["C","Am","F","Gs"], say:"Two-tone upstrokes on every off-beat", k:"x.......x.......", s:"....x.......x...", h:"x.x.x.x.x.x.x.x.", c:"..x...x...x...x.", b:{0:0,4:7,8:12,12:7}, v:"guitar" },
  Reggae: { bpm:74,  n:16, bars:["Am","Am","Dm","Dm"], say:"One drop, with the bass out front", k:"........x.......", s:"........x.......", h:"x.x.x.x.x.x.x.x.", c:"....x.......x...", b:{0:0,6:0,8:7,12:12,14:7}, v:"organ" },
  Soul:   { bpm:88,  n:16, bars:["C","Am","Dm7","Gs"], say:"A warm electric piano and a steady backbeat", k:"x.......x.x.....", s:"....x.......x...", h:"x.x.x.x.x.x.x.x.", c:"x.......x.......", b:{0:0,6:0,8:7,14:12}, v:"ep" },
  Funk:   { bpm:102, n:16, bars:["Dm7","Dm7","Dm7","Gs"], say:"Everything lands on the one", k:"x.....x...x.....", s:"....x.......x...", h:"x.x.x.x.x.x.x.x.", c:"..x..x....x..x..", b:{0:0,3:0,6:12,10:0,14:7}, v:"clav" },
  Disco:  { bpm:120, n:16, bars:["Am","F","C","Gs"], say:"Four on the floor, octaves in the bass", k:"x...x...x...x...", s:"....x.......x...", h:"..x...x...x...x.", c:"x.....x.....x...", b:{0:0,2:12,4:0,6:12,8:0,10:12,12:0,14:12}, v:"strings" },
  Swing:  { bpm:148, n:12, bars:["C6","Am","Dm","Gs"], say:"A walking bass and a ride that won't sit still", k:"x.....x.....", s:"...x.....x..", h:"x..x.xx..x.x", c:"x....x......", b:{0:0,3:7,6:12,9:7}, v:"horns" },
  "G-Funk":{ bpm:92, n:16, bars:["Am","Am","F","Gs"], say:"Deep bass and a high whining lead", k:"x.....x.x.......", s:"....x.......x...", h:"x.x.x.x.x.x.x.x.", c:"x...............", b:{0:0,6:0,8:0,14:12}, v:"whine" } };
// The G-Funk tune, one row per bar
const lead = [{0:81,6:84,8:81,12:79},{0:76,8:79,12:81},{0:84,6:81,8:79,12:81},{0:79,8:74,12:76}];
const names = Object.keys(G), $ = s => document.querySelector(s), dial = $("#dial"), knob = $("#knob"), steps = $("#steps"), go = $("#go"), vol = $("#vol"), keys = $("#keys");
let g = G[names[0]], ac, master, out, noise, on = false, next = 0, step = 0, bar = 0, timer, grid = [];

names.forEach((n, i) => { const a = -120 + i * 40, r = a * Math.PI / 180, l = document.createElement("label"); l.style.left = 50 + 39 * Math.sin(r) + "%"; l.style.top = 58 - 45 * Math.cos(r) + "%"; const q = document.createElement("input"), t = document.createElement("span"); q.type = "radio"; q.name = "genre"; q.value = n; q.checked = !i; t.textContent = n; l.append(q, t); dial.append(l); q.onchange = () => pick(n, a); });
function pick(n, a) {
  g = G[n]; knob.style.setProperty("--a", a + "deg"); $("#name").textContent = n; $("#say").textContent = g.say;
  steps.style.gridTemplateColumns = `repeat(${g.n},1fr)`; steps.replaceChildren(...[...g.k].map((x, i) => { const e = document.createElement("i"); if (x == "x" || g.c[i] == "x") e.className = "hit"; return e; }));
  if (on) { begin(); tick(); }
}
// Each groove gets its own channel, and the last one fades fast, so two grooves never sound together
function begin() { const t = ac.currentTime; if (out) { out.gain.cancelScheduledValues(t); out.gain.setTargetAtTime(0, t, .012); } out = ac.createGain(); out.connect(master); step = bar = 0; grid = []; next = t + .1; }
pick(names[0], -120);

function start() { if (!ac) { ac = new (window.AudioContext || window.webkitAudioContext)(); const c = ac.createDynamicsCompressor(); master = ac.createGain(); master.connect(c).connect(ac.destination); out = ac.createGain(); out.connect(master); level(); noise = ac.createBuffer(1, ac.sampleRate, ac.sampleRate); const d = noise.getChannelData(0); for (let i = 0; i < d.length; i++) d[i] = Math.random() * 2 - 1; } if (ac.state != "running") ac.resume(); }
const level = () => { if (master) master.gain.setTargetAtTime((vol.value / 100) ** 2 * .9, ac.currentTime, .02); };
const hz = n => 440 * 2 ** ((n - 69) / 12);
function amp(t, peak, a, d) { const e = ac.createGain(); e.gain.setValueAtTime(0, t); e.gain.linearRampToValueAtTime(peak, t + a); e.gain.exponentialRampToValueAtTime(.0008, t + a + d); e.gain.linearRampToValueAtTime(0, t + a + d + .01); e.connect(out); return e; }
function osc(type, f, t, len, to, det = 0) { const o = ac.createOscillator(); o.type = type; o.frequency.setValueAtTime(f, t); o.detune.value = det; o.connect(to); o.start(t); o.stop(t + len); return o; }
function filt(type, f, q, to) { const b = ac.createBiquadFilter(); b.type = type; b.frequency.value = f; b.Q.value = q; b.connect(to); return b; }
function hiss(t, peak, d, type, f) { const s = ac.createBufferSource(); s.buffer = noise; s.connect(filt(type, f, .8, amp(t, peak, .001, d))); s.start(t, Math.random() * .5); s.stop(t + d + .05); }
const kick = t => { const o = osc("sine", 130, t, .32, amp(t, .85, .002, .26)); o.frequency.exponentialRampToValueAtTime(46, t + .09); };
const snare = t => { hiss(t, .34, .16, "highpass", 1500); osc("triangle", 190, t, .13, amp(t, .25, .001, .1)); };
const hat = t => hiss(t, .1, .045, "highpass", 7500);
function bass(t, n, len) { const e = amp(t, .5, .005, len), l = filt("lowpass", 520, 2, e); osc("sine", hz(n), t, len + .05, e); osc("sawtooth", hz(n), t, len + .05, l); }
function note(v, t, n, p = 1) {
  const f = hz(n);
  if (v == "guitar") osc("sawtooth", f, t, .16, filt("bandpass", 1500, .9, amp(t, .3 * p, .002, .09)));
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
    const i = step, b = bar, t = next, one = g.n == 12 ? 60 / g.bpm / 3 : 60 / g.bpm / 4, [root, ch] = CH[g.bars[b]];
    if (g.k[i] == "x") { kick(t); heard("kick", t); } if (g.s[i] == "x") snare(t); if (g.h[i] == "x") hat(t);
    if (i in g.b) { const s = Object.keys(g.b).map(Number), z = s[s.indexOf(i) + 1] ?? g.n; bass(t, root + g.b[i], Math.min(.6, (z - i) * one * .85)); heard("bass", t, root + g.b[i]); }
    if (g.c[i] == "x") ch.forEach(n => { note(g.v == "whine" ? "ep" : g.v, t, n, g.v == "whine" ? .6 : 1); heard("chord", t, n); });
    if (g.v == "whine" && i in lead[b]) { note("whine", t, lead[b][i], .9); heard("lead", t, lead[b][i]); }
    grid.push([t, ch]); if (grid.length > 40) grid.shift();
    const lamps = steps.children; setTimeout(() => { if (on && lamps[i]) for (let k = 0; k < lamps.length; k++) lamps[k].classList.toggle("now", k == i); }, Math.max(0, (t - ac.currentTime) * 1000));
    next += one; if (++step == g.n) { step = 0; bar = (bar + 1) % g.bars.length; }
  }
}
function play(yes) { on = yes; clearInterval(timer); go.textContent = on ? "Stop the groove" : "Play the groove"; go.setAttribute("aria-pressed", on); if (on) { start(); begin(); timer = setInterval(tick, 25); tick(); } else { if (out) begin(); [...steps.children].forEach(e => e.classList.remove("now")); } }
go.onclick = () => play(!on); vol.oninput = level; document.addEventListener("visibilitychange", () => { if (document.hidden && on) play(false); });

// keyboard: the ten white keys play a five-note scale over two octaves, and each black key plays its upper neighbour with the octave below. No key can clash.
const black = [1, 3, 6, 8, 10], letters = "awsedftgyhujkolp;", btn = []; let w = 0;
for (let i = 0; i < 17; i++) { const b = document.createElement("button"), bk = black.includes(i % 12); b.type = "button"; b.className = bk ? "bk" : "wh"; b.textContent = letters[i].toUpperCase(); b.setAttribute("aria-label", "Key " + (i + 1)); if (bk) b.style.left = w * 10 + "%"; else w++; b.dataset.n = i; keys.append(b); btn.push(b); }
const five = [60, 62, 64, 67, 69, 72, 74, 76, 79, 81]; let wn = 0; const tone = btn.map((b, i) => black.includes(i % 12) ? [five[wn], five[wn] - 12] : [five[wn++]]);
// While a groove plays, a key waits for the next step (a tenth of a second or so), unless it is only just late
function when() { const t = ac.currentTime + .004; if (!on) return [t]; const f = grid.find(x => x[0] >= t), p = grid.filter(x => x[0] < t).pop(); return p && t - p[0] < .035 ? [t, p[1]] : f || [t]; }
function hit(i) { const b = btn[i]; if (!b) return; start(); const [t, ch] = when(), f = ch && ch.some(n => n % 12 == 5); tone[i].map(n => f && n % 12 == 4 ? n + 1 : n).forEach(n => {          // over an F or D minor chord, E steps up to F
   note(g.v, t, n, tone[i].length > 1 ? 1.1 : 1.6); heard("key", t, n); }); b.classList.add("on"); clearTimeout(b.t); b.t = setTimeout(() => b.classList.remove("on"), 170); }
let last = null; const at = e => { const b = document.elementFromPoint(e.clientX, e.clientY); return b && b.parentNode == keys ? +b.dataset.n : null; };
keys.addEventListener("pointerdown", e => { const n = at(e); if (n === null) return; e.target.releasePointerCapture?.(e.pointerId); last = n; hit(n); });
keys.addEventListener("pointermove", e => { if (!e.buttons) return; const n = at(e); if (n !== null && n !== last) { last = n; hit(n); } });
keys.addEventListener("click", e => { if (!e.detail && e.target.dataset.n) hit(+e.target.dataset.n); });
addEventListener("keydown", e => { if (e.repeat || e.ctrlKey || e.metaKey || e.altKey) return; const i = letters.indexOf(e.key.toLowerCase()); if (i >= 0) hit(i); });
}
