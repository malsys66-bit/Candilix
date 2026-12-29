// YouTube loads only after someone presses play, so the page itself sets no cookies.
document.querySelectorAll("[data-yt]").forEach(b => b.addEventListener("click", () => {
  const f = document.createElement("iframe"); f.src = "https://www.youtube-nocookie.com/embed/" + b.dataset.yt + (b.dataset.yt.includes("?") ? "&" : "?") + "autoplay=1"; f.title = b.dataset.title; f.allow = "autoplay; encrypted-media; picture-in-picture; fullscreen"; f.referrerPolicy = "strict-origin-when-cross-origin";
  const spot = b.closest(".latest"); if (spot) { spot.append(f); b.remove(); } else b.replaceWith(f); f.focus();
}));
