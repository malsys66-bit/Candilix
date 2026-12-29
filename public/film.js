// The links ride along with the scenes: this repeats the film camera's own path.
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
