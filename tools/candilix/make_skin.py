#!/usr/bin/env python3
"""Generate res/skins/Candilix from LateNight's PaleMoon theme (CC BY-SA 3.0)."""
import colorsys, pathlib, re, shutil
S = pathlib.Path("res/skins"); D = S / "Candilix"
shutil.rmtree(D, ignore_errors=True)
shutil.copytree(S / "LateNight", D, ignore=shutil.ignore_patterns("classic", "style_classic.qss", "skin_preview_*"))
(D / "palemoon").rename(D / "theme"); (D / "style_palemoon.qss").rename(D / "style_theme.qss")
for f in (S / "LateNight/classic/style").glob("mark_*.svg"): shutil.copy(f, D / "theme/style")
def recolour(h):
    h = h.lower().lstrip("#")
    if len(h) == 3: h = "".join(c * 2 for c in h)
    r, g, b = (int(h[i:i + 2], 16) / 255 for i in (0, 2, 4))
    H, L, V = colorsys.rgb_to_hls(r, g, b)[0] * 360, colorsys.rgb_to_hls(r, g, b)[1], colorsys.rgb_to_hls(r, g, b)[2]
    chroma = max(r, g, b) - min(r, g, b)
    if h in ("000000", "000001", "ffffff"): return "#" + h
    if chroma < .13:                      # greys and beiges: Candilix charcoal
        if L < .16: L = L * .82 + .022
        H, V = 230, .16 if L < .35 else .07
    elif 65 <= H < 165: H, V, L = 30, max(V, .85), min(L * 1.12, .75)   # green: orange
    elif 20 <= H < 65: H, V = 32, V                                       # ambers: one orange
    elif 165 <= H < 260: H, V = 205, V * .8                               # teal and blue: steel blue
    return "#" + "".join("%02x" % round(255 * c) for c in colorsys.hls_to_rgb(H / 360, L, V))
HEX = re.compile(r"#(?:[0-9a-fA-F]{6}|[0-9a-fA-F]{3})\b(?![0-9a-zA-Z_-])")
for f in D.rglob("*"):
    if not f.is_file() or f.suffix not in (".xml", ".qss", ".svg"): continue
    t = f.read_text(encoding="utf-8")
    t = t.replace("skins:LateNight/", "skins:Candilix/").replace("[LateNight]", "[Candilix]").replace("Candilix/classic/style/", "Candilix/theme/style/")
    t = t.replace("palemoon", "theme").replace("style_palemoon", "style_theme")
    if f.suffix == ".svg" and "logo" not in f.name:
        t = HEX.sub(lambda m: recolour(m[0]), t)
    elif f.suffix == ".qss":
        t = re.sub(r"(:[^;{}\n]*)", lambda m: HEX.sub(lambda k: recolour(k[0]), m[1]), t)
    f.write_text(t, encoding="utf-8")
p = D / "skin.xml"; t = p.read_text()
a = t.index("    <Scheme>\n      <Name>Classic</Name>"); b = t.index("</Scheme>", a) + len("</Scheme>"); b = t.index("\n", b) + 1
t = t[:a] + t[b:]
v = dict(BgColorOverview_12="#1d1e25", BgColorOverview_34="#1a222b", BgColorWaveform_12="#101116", BgColorWaveform_34="#10161c",
  SignalHighColor="lightsteelblue", SignalMidColor="navajowhite", SignalLowColor="darkorange", SignalColor_12="#ff8c24", SignalColor_34="#6fb1d8", PlayPosColor="#ffffff", CueColor="#ff5a3c", LoopColor="#ffd08a", IntroOutroColor="#3d6f92",
  SlipBorderOutlineColor="#ffcf9c", ArcColorEq="#ff8c24", ArcColorGain="#ffcf9c", ArcColorFx12Quick="#ff8c24", ArcColorFx34="#6fb1d8", ArcColorFxParameter="#9b9ca8",
  ArcColorGainLow="#b45f14", ArcColorMstBal="#ff5a3c", ArcColorFxMix="#ff5a3c", BarColorVolume="#ff8c24", BarColorCrossfader="#ff8c24", BarColorPitch="#9b9ca8", BarBgColor="#0c0d10")
for k, c in v.items():
    t, n = re.subn(r'(<SetVariable name="%s">)[^<]*' % k, r"\g<1>" + c, t); assert n, k
t = t.replace("<Name>PaleMoon</Name>", "<Name>Candilix</Name>").replace("background-color: #0f0f0f", "background-color: #17181d")
t = t.replace("<title>LateNight</title>", "<title>Candilix</title>").replace("<author>owilliams, ronso0</author>", "<author>DJ Candilix, based on LateNight by owilliams and ronso0</author>")
t = t.replace("A wide nighttime skin with", "Candilix DJ in charcoal and orange:").replace("  LateNight, Resizable skin for Mixxx 2.3.x", "  Candilix skin for Candilix DJ. Modified (colours, names, defaults) from:\n  LateNight, Resizable skin for Mixxx 2.3.x")
p.write_text(t)
shutil.copy("tools/candilix/skin_preview.png", D / "skin_preview_Candilix.png")
# RGB waveforms: bass orange, mids cream, highs steel blue
for n in ("waveform.xml", "decks/overview.xml", "samplers/overview.xml"):
    q = D / n; x = q.read_text()
    for k, c in (("Low", "#ff8c24"), ("Mid", "#ffe0b0"), ("High", "#6fb1d8")):
        x = x.replace(f"<SignalRGB{k}Color></SignalRGB{k}Color>", f"<SignalRGB{k}Color>{c}</SignalRGB{k}Color>")
    q.write_text(x)

# File explorer, video screen and Automix buttons
X = pathlib.Path("tools/candilix/skin_extra")
shutil.copy(X / "library.xml", D / "library.xml")
q = D / "style_theme.qss"; q.write_text(q.read_text() + (X / "style.qss").read_text())
q = D / "toolbar.xml"; x = q.read_text(); end = "        </Children>\n        <Connection>\n          <ConfigKey>[Skin],show_maximized_library</ConfigKey>"
assert x.count(end) == 2
q.write_text(x.replace(end, (X / "toolbar_buttons.xml").read_text() + end))
x = p.read_text()
x = x.replace('config_key="[Skin],show_library_coverart">1<', 'config_key="[Skin],show_library_coverart">0<')
mark = "    <!-- Library -->\n"; assert mark in x
x = x.replace(mark, mark + '      <attribute persist="true" config_key="[Skin],show_explorer">1</attribute>\n      <attribute persist="true" config_key="[Skin],show_video">1</attribute>\n      <attribute persist="true" config_key="[Skin],show_next_song">1</attribute>\n', 1)
p.write_text(x)

# A song can be dropped anywhere on a deck, not only on the title and the waveform
for n in ("deck_full.xml", "deck_compact.xml", "deck_mini.xml"):
    q = D / "decks" / n; x = q.read_text(); assert "\n  <WidgetGroup>\n" in x
    q.write_text(x.replace("\n  <WidgetGroup>\n", '\n  <WidgetGroup>\n    <DropGroup><Variable name="Group"/></DropGroup>\n', 1))

# The CUES button hides everything about cue points
vis = "<VisibilityControl>[Candilix],cue_points</VisibilityControl>"
for n in ("waveform.xml", "decks/overview.xml", "samplers/overview.xml"):
    q = D / n; x = q.read_text()
    x = x.replace("<VisibilityControl>[Skin],show_intro_outro_cues</VisibilityControl>", vis)
    x = re.sub(r"(<Control>cue_point</Control>|<DefaultMark>)", r"\1\n              " + vis, x)
    q.write_text(x)
for n in ("controls/button_hotcue.xml", "controls/button_special_cue.xml"):
    q = D / n; x = q.read_text(); end = x.rindex("  </WidgetGroup>")
    q.write_text(x[:end] + "    <Connection>\n      <ConfigKey>[Candilix],cue_points</ConfigKey>\n      <BindProperty>visible</BindProperty>\n    </Connection>\n" + x[end:])
