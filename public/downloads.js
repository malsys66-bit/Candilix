// The plugin downloads: one place for names and addresses.
const FILES = "https://github.com/malsys66-bit/candilix/releases/download/downloads/";
const LINKS = { suite: "Candilix-Plugin-Suite-1.1.zip", pack: "Candilix-AI-Pack-1.1.zip", studio: "Candilix-Studio-Pack-1.4.2.zip", chord: "Candilix-Chord-Studio-1.2.zip", fm: "Candilix-FM-Pro-1.1.zip", session: "Candilix-Session-1.0.zip", session2: "Candilix-Session-1.1-Update.zip", session3: "Candilix-Session-1.2-Update.zip", effects: "Candilix-Effects-1.0.msi" };
const NAMES = { suite: "Candilix Plugin Suite 1.1, 289 MB", pack: "Candilix AI Pack 1.1, 209 MB", studio: "Candilix Studio Pack 1.4.2, 38 MB", chord: "Candilix Chord Studio 1.2, 238 MB", fm: "Candilix FM Pro 1.1, 4 MB", session: "Candilix Session, part 1, 286 MB", session2: "Candilix Session, part 2, 167 MB", session3: "Candilix Session, part 3, 196 MB", effects: "Candilix Effects 1.0, 97 MB" };
const dlg = document.getElementById("terms"), ok = document.getElementById("ok"), go = document.getElementById("go"); let pick = "";
document.querySelectorAll("[data-get]").forEach(b => b.onclick = () => { pick = b.dataset.get; ok.checked = false; go.disabled = true; document.getElementById("what").textContent = NAMES[pick]; dlg.showModal(); dlg.querySelector(".tx").scrollTop = 0; });
ok.onchange = () => go.disabled = !ok.checked; document.getElementById("no").onclick = () => dlg.close();
go.onclick = () => { if (ok.checked) { location.href = FILES + encodeURIComponent(LINKS[pick]); dlg.close(); } };
