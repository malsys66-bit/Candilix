// The links ride along with the scenes: this repeats the film camera's own path.
const v = document.getElementById("film"), rooms = [...document.querySelectorAll(".room")], pause = document.getElementById("pause"), box = v.parentElement;
const T = 20, W = 8, still = matchMedia("(prefers-reduced-motion: reduce)");
let stopped = still.matches, held = false;
const cam = t => { const u = 4 * t / T; return [W * (u - .8 * Math.sin(2 * Math.PI * u) / (2 * Math.PI)), -7.2 + 2.1 * (.5 + .5 * Math.cos(2 * Math.PI * u))]; };
function place() {
  const w = box.clientWidth, h = box.clientHeight, vw = Math.max(w, h * 16 / 9), [cx, cy] = cam(v.currentTime % T);
  rooms.forEach((a, i) => {
    let d = i * W - cx; d -= 4 * W * Math.round(d / (4 * W));
    const s = vw * (33 / 36) / (1.5 - cy), x = w / 2 + d * s, half = W / 2 * s;
    a.style.width = 2 * half + "px"; a.style.transform = `translateX(${x - half}px)`; a.style.visibility = x + half < 0 || x - half > w ? "hidden" : "visible";
  });
}
const sync = () => { if (!v.src) return; stopped || held ? v.pause() : v.play().catch(() => {}); box.classList.toggle("off", stopped); pause.setAttribute("aria-label", stopped ? "Play the film" : "Pause the film"); };
// Load the whole film first, so it loops without a gap and can jump to any scene in every browser.
fetch(v.dataset.src).then(r => r.ok ? r.blob() : Promise.reject()).then(b => { v.src = URL.createObjectURL(b); sync(); }).catch(() => { v.src = v.dataset.src; sync(); });
(function loop() { place(); requestAnimationFrame(loop); })();
pause.onclick = () => { stopped = !stopped; sync(); };
// Hold the film while someone aims at a button, or reaches one with the Tab key.
rooms.forEach((a, i) => { const b = a.firstElementChild;
  b.onpointerenter = e => { if (e.pointerType === "mouse") { held = true; sync(); } }; b.onpointerleave = () => { held = false; sync(); };
  a.onfocus = () => { if (a.matches(":focus-visible")) { held = true; v.currentTime = i * T / 4; sync(); } }; a.onblur = () => { held = false; sync(); };
});
new IntersectionObserver(([e]) => { if (!e.isIntersecting) v.pause(); else sync(); }).observe(box);
