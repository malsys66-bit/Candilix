"""The skins of Candilix DJ: colours, and how LateNight's colours turn into them."""
import colorsys, re
from types import SimpleNamespace


def theme(name, slug, hue, sat, accent, accent2, lift=1.0, light=False, window="#17181d", low=None, mid="#ffe0b0", high=None):
    return SimpleNamespace(name=name, slug=slug, hue=hue, sat=sat, accent=accent, accent2=accent2, lift=lift,
            light=light, window=window, low=low or accent, mid=mid, high=high or accent2)


THEMES = [
    theme("Candilix", "theme", 230, .16, "#ff8c24", "#6fb1d8"),
    theme("Neon Nights", "neon", 275, .46, "#ff5cc8", "#3fe0ff", 1.15, window="#1b0f2b", mid="#c9a6ff"),
    theme("Ocean Blue", "ocean", 212, .50, "#33d1f0", "#8fb4ff", 1.2, window="#0d1c30", mid="#d6f6ff"),
    theme("Ruby Red", "ruby", 348, .34, "#ff6470", "#ffb56b", 1.05, window="#210f14", mid="#ffd9c9"),
    theme("Emerald", "emerald", 160, .34, "#3fe39a", "#ffd257", 1.05, window="#0d211a", mid="#e4ffd6"),
    theme("Midnight Gold", "gold", 40, .10, "#f0c75e", "#b9c7d6", .8, window="#121110", mid="#fff3cf"),
    theme("Daylight", "daylight", 220, .22, "#ff8a1f", "#4aa3e8", light=True, window="#e9ebf0"),
    theme("High Contrast", "contrast", 0, 0, "#ffe600", "#4fe3ff", .45, window="#000000", mid="#ffffff"),
]


def split(h):
    r, g, b = (int(h[i:i + 2], 16) / 255 for i in (1, 3, 5))
    H, L, V = colorsys.rgb_to_hls(r, g, b)
    return H * 360, L, V, max(r, g, b) - min(r, g, b)


def join(H, L, V):
    return "#" + "".join("%02x" % round(255 * min(1, max(0, c))) for c in colorsys.hls_to_rgb(H / 360, min(1, max(0, L)), V))


def back(L, T):
    """Dark greys: the surfaces"""
    if T.light: return join(T.hue, .955 - L * .62, T.sat)
    return join(T.hue, (L * .82 + .022) * T.lift, T.sat)


def words(L, T):
    """Mid and light greys: labels and symbols, always easy to read"""
    if T.light: return join(T.hue, max(.08, .36 - (L - .35) * .5), T.sat)
    return join(T.hue, min(.98, .74 + (L - .35) * .5) if T.slug != "contrast" else .97, min(T.sat, .3) * .6)


def tint(L, accent):
    """A shade of an accent colour. The orange of the first theme has a lightness of .57."""
    H, l, V, _ = split(accent)
    return join(H, L * l / .57 if L < .57 else l + (L - .57) * (1 - l) / .43, V)


def recolour(h, T, kind):
    symbol, kind = kind == "symbol", "icon" if kind == "symbol" else kind
    h = h.lower()
    if len(h) == 4: h = "#" + "".join(c * 2 for c in h[1:])
    H, L, V, chroma = split(h)
    dark = SimpleNamespace(**{**vars(T), "light": False, "lift": 1.0}) if T.light and kind == "metal" else T
    if h == "#000000": return "#ffffff" if T.light and kind == "back" else h
    if h == "#000001" and symbol: return h
    if h == "#000001": return "#8d93a3" if T.light and kind == "icon" else "#8a8a8a" if T.slug == "contrast" and kind == "icon" else h
    if h == "#ffffff": return "#101218" if T.light and kind in ("icon", "text") else h
    if chroma < .13:
        if kind == "metal": return join(T.hue, L * .82 + .022, dark.sat * .7) if L < .35 else join(T.hue, min(.97, L + .06), .07)
        if kind == "text":
            if L < .15: return "#101218" if not T.light else h   # words on a lit button
            if L < .35: return join(T.hue, .52 if not T.light else .55, .12)
            return words(L, T)
        if symbol and .2 < L < .35:   # switched off, but still to be seen
            return join(T.hue, .45 if T.light else .62, .10)
        if L < .35: return back(L, T)
        if kind == "icon": return words(L, T)
        return join(T.hue, min(.8, L + .2) if not T.light else .72, .10)
    accent = T.accent if 20 <= H < 165 else T.accent2 if 165 <= H < 260 else None
    if accent is None: return h
    if 65 <= H < 165: L = min(L * 1.12, .75)
    if kind == "text": L = max(L, .57) if not T.light else min(L, .42)
    if kind == "back" and L > .2:
        # Lit buttons carry black symbols
        if 165 <= H < 260 and L < .3: return selected(T)
        L = max(L, .5)
    if kind == "back" and L <= .2: return selected(T) if 165 <= H < 260 else tint(L, accent) if not T.light else mix(accent, "#ffffff", .65)
    return tint(L, accent)


def mix(a, b, part):
    return "#" + "".join("%02x" % round(int(a[i:i + 2], 16) * (1 - part) + int(b[i:i + 2], 16) * part) for i in (1, 3, 5))


def selected(T):
    if T.light: return mix(T.accent2, "#ffffff", .55)
    if T.slug == "contrast": return "#00566b"
    return mix(T.accent2, back(.08, T), .68)


def palette(T):
    if T.light:
        return dict(accent=T.accent, onaccent="#101218", list=back(.02, T), list2=back(.07, T), text="#14161d", dim="#3d4454",
                edge="#a3a9b8", button="#ffffff", header=back(.16, T), panel=back(.10, T), selected=selected(T), onselected="#101218", off="#7d8393", title="#b24d00")
    c = T.slug == "contrast"
    return dict(accent=T.accent, onaccent="#101218", list=back(.045, T), list2=back(.03, T), text="#ffffff" if c else words(.8, T), dim="#ffffff" if c else words(.45, T),
            edge="#9a9a9a" if c else join(T.hue, .40, max(T.sat, .1) * .8), button="#000000" if c else join(T.hue, .215, T.sat), header=back(.12, T), panel=back(.05, T),
            selected=selected(T), onselected="#ffffff", off=join(T.hue, .52, .1), title=T.accent)


def fill_in(text, T):
    p = palette(T)
    return re.sub(r"@(\w+)", lambda m: p[m[1]], text)


def button_face(name, svg, T):
    """Unlit buttons get a face that stands out from the panel, and a visible edge"""
    if not name.startswith("btn_embedded_") or re.search("active|pressed|focus|_set|disabled|header", name): return svg
    m = re.search(r'<svg[^>]*?width="([\d.]+)"[^>]*?height="([\d.]+)"', svg) or re.search(r'<svg[^>]*?height="([\d.]+)"[^>]*?width="([\d.]+)"', svg)
    if not m: return svg
    w, h = float(m[1]), float(m[2])
    if m.re.pattern.find("height") < m.re.pattern.find("width"): w, h = h, w
    if w < 6: return svg   # an empty picture
    p = palette(T)
    face = f'<rect x="1.5" y="1.5" width="{w - 3:g}" height="{h - 3:g}" rx="1.5" fill="{p["button"]}" stroke="{p["edge"]}"/>'
    at = svg.index(">", svg.index("<svg")) + 1
    # Behind text and the arrows of a spin box
    if "spinbox" in name: return svg[:at] + face + svg[at:]
    # The other frames are drawn over the symbol, and the style sheet paints the face
    return svg[:at] + face.replace(f'fill="{p["button"]}"', 'fill="none"') + "</svg>\n"


def button_backs(style, T):
    """The same face for all unlit buttons with symbols"""
    def one(m):
        if not re.search(r'\[(?:displayValue|value)="0"\]|#CueDeleteButton|QPushButton[^,]*:enable', m[1]) or "gradient" in m[2]: return m[0]
        return m[1] + "{" + re.sub(r"(background-color:\s*)#[0-9a-f]{6}", r"\g<1>" + palette(T)["button"], m[2]) + "}"
    return re.sub(r"([^{}]+)\{([^{}]*)\}", one, style)


def light_logo(svg):
    return re.sub("#(?:ffffff|f3f0ea|f9f9f9)", "#17181d", svg, flags=re.I)


def scheme_values(T):
    a, b = T.accent, T.accent2
    wave = "#101116" if T.slug == "theme" else "#000000" if T.slug == "contrast" else "#14161d" if T.light else back(.055, T)
    return dict(BgColorOverview_12=mix(wave, "#ffffff", .06), BgColorOverview_34=mix(wave, b, .10), BgColorWaveform_12=wave, BgColorWaveform_34=mix(wave, b, .05),
            SignalHighColor="lightsteelblue", SignalMidColor="navajowhite", SignalLowColor="darkorange", SignalColor_12=a, SignalColor_34=b, PlayPosColor="#ffffff",
            CueColor="#ff5a3c", LoopColor=mix(a, "#ffffff", .5), IntroOutroColor=mix(b, "#000000", .45), SlipBorderOutlineColor=mix(a, "#ffffff", .5),
            ArcColorEq=a, ArcColorGain=mix(a, "#ffffff", .5) if not T.light else mix(a, "#000000", .3), ArcColorFx12Quick=a, ArcColorFx34=b, ArcColorFxParameter="#b9bac6" if not T.light else "#5a6070",
            ArcColorGainLow=mix(a, "#000000", .3), ArcColorMstBal="#ff5a3c", ArcColorFxMix="#ff5a3c", BarColorVolume=a, BarColorCrossfader=a,
            BarColorPitch="#b9bac6" if not T.light else "#5a6070", BarBgColor="#0c0d10", PassthroughLabelColor=a, RgbLow=T.low, RgbMid=T.mid, RgbHigh=T.high)
