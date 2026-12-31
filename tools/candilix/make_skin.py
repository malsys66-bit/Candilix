#!/usr/bin/env python3
"""Generate res/skins/Candilix from LateNight's PaleMoon theme (CC BY-SA 3.0)."""
import pathlib, re, shutil, subprocess, sys
S = pathlib.Path("res/skins"); D = S / "Candilix"
shutil.rmtree(D, ignore_errors=True)
shutil.copytree(S / "LateNight", D, ignore=shutil.ignore_patterns("classic", "style_classic.qss", "skin_preview_*"))
(D / "palemoon").rename(D / "theme"); (D / "style_palemoon.qss").rename(D / "style_theme.qss")
for f in (S / "LateNight/classic/style").glob("mark_*.svg"): shutil.copy(f, D / "theme/style")
sys.path.insert(0, "tools/candilix")
from skin_themes import THEMES, recolour, button_face, button_backs, scheme_values, fill_in, light_logo
HEX = re.compile(r"#(?:[0-9a-fA-F]{6}|[0-9a-fA-F]{3})\b(?![0-9a-zA-Z_-])")
for f in D.rglob("*"):
    if not f.is_file() or f.suffix not in (".xml", ".qss", ".svg"): continue
    t = f.read_text(encoding="utf-8")
    t = t.replace("skins:LateNight/", "skins:Candilix/").replace("[LateNight]", "[Candilix]").replace("Candilix/classic/style/", "Candilix/theme/style/")
    t = t.replace("palemoon", "theme").replace("style_palemoon", "style_theme")
    f.write_text(t, encoding="utf-8")
p = D / "skin.xml"; t = p.read_text()
a = t.index("    <Scheme>\n      <Name>Classic</Name>"); b = t.index("</Scheme>", a) + len("</Scheme>"); b = t.index("\n", b) + 1
t = t[:a] + t[b:]
t = t.replace("<Name>PaleMoon</Name>", "<Name>Candilix</Name>")
t = t.replace("<title>LateNight</title>", "<title>Candilix</title>").replace("<author>owilliams, ronso0</author>", "<author>DJ Candilix, based on LateNight by owilliams and ronso0</author>")
t = t.replace("A wide nighttime skin with", "Candilix DJ in charcoal and orange:").replace("  LateNight, Resizable skin for Mixxx 2.3.x", "  Candilix skin for Candilix DJ. Modified (colours, names, defaults) from:\n  LateNight, Resizable skin for Mixxx 2.3.x")
p.write_text(t)
# RGB waveforms use the colours of the theme
for n in ("waveform.xml", "decks/overview.xml", "samplers/overview.xml"):
    q = D / n; x = q.read_text()
    for k in ("Low", "Mid", "High"):
        x = x.replace(f"<SignalRGB{k}Color></SignalRGB{k}Color>", f'<SignalRGB{k}Color><Variable name="Rgb{k}"/></SignalRGB{k}Color>')
    q.write_text(x)

# File explorer, video screen and Automix buttons
X = pathlib.Path("tools/candilix/skin_extra")
shutil.copy(X / "library.xml", D / "library.xml")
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

# No microphone section
q = D / "toolbar.xml"; x = q.read_text()
x, n = re.subn(r'          <Template src="skins:Candilix/controls/button_2state_persist.xml">\n            <SetVariable name="TooltipId">show_microphone</SetVariable>.*?</Template>\n\n?', "", x, flags=re.S); assert n == 1, n
# The SKINS button
mark = (X / "skins_button_before.txt").read_text().strip("\n"); assert x.count(mark) == 1, x.count(mark)
q.write_text(x.replace(mark, "      <SkinMenu></SkinMenu>\n\n" + mark))
x = p.read_text(); x, n = re.subn(r' *<Template src="skins:Candilix/mic_aux_rack.xml"/>\n', "", x); assert n
p.write_text(x)
shutil.rmtree(D / "mic_aux"); (D / "mic_aux_rack.xml").unlink()

# Each deck has its number and an eject button in the title row
label = """              <Label>
                <ObjectName>DeckLabel<Variable name="ChanNum"/></ObjectName>
                <Size>%s</Size>
                <Text>DECK <Variable name="ChanNum"/></Text>
                <Alignment>center</Alignment>
              </Label>
"""
eject = """              <PushButton>
                <TooltipId>eject</TooltipId>
                <ObjectName>DeckEject</ObjectName>
                <Size>%s</Size>
                <NumberStates>1</NumberStates>
                <State><Number>0</Number><Text>EJECT</Text><Alignment>center</Alignment></State>
                <Connection><ConfigKey><Variable name="Group"/>,eject</ConfigKey><ButtonState>LeftButton</ButtonState></Connection>
              </PushButton>
"""
for n, size, button in (("row_2_3_TitleArtistTime.xml", "62f,21f", "50f,21f"), ("row_2_3_TitleArtistTime_compact.xml", "62f,19f", "50f,19f")):
    q = D / "decks" / n; x = q.read_text()
    a = x.index("<ObjectName>TitleRow</ObjectName>"); b = x.index("<Children>\n", a) + len("<Children>\n"); c = x.index("            </Children>\n          </WidgetGroup><!-- TitleRow", b)
    q.write_text(x[:b] + label % size + x[b:c] + eject % button + x[c:])
q = D / "decks/deck_mini.xml"; x = q.read_text()
a = x.index("<ObjectName>TitleTextSmall</ObjectName>"); b = x.rindex("                      <TrackProperty>", 0, a); c = x.index("                    </Children>\n                  </WidgetGroup><!-- Title / PlayPos", a)
q.write_text(x[:b] + label % "56f,19f" + x[b:c] + eject % "46f,19f" + x[c:])
# ... and beside its waveform and at its mixer channel
q = D / "waveform.xml"; x = q.read_text(); mark = "        <Children>\n          <Visual>"; assert x.count(mark) == 1
number = """          <Label>
            <ObjectName>DeckNumber<Variable name="ChanNum"/></ObjectName>
            <Size>%s</Size>
            <Text><Variable name="ChanNum"/></Text>
            <Alignment>center</Alignment>
          </Label>
"""
q.write_text(x.replace(mark, "        <Children>\n" + number % "20f,0me" + "          <Visual>"))
q = D / "mixer/channel_4decks.xml"; x = q.read_text(); a = x.index("    <Children>\n") + len("    <Children>\n")
q.write_text(x[:a] + number % "40me,16f" + x[a:])

# Automix at the top of the mixer
q = D / "mixer.xml"; x = q.read_text(); mark = '              <Template src="skins:Candilix/mixer/mixer_2decks.xml"/>\n'; assert x.count(mark) == 1
q.write_text(x.replace(mark, (X / "automix_box.xml").read_text() + mark))

# One folder of pictures and one style sheet for each theme
raw, style = D / "theme", D / "style_theme.qss"
raw_style = style.read_text(); extra = (X / "style.qss").read_text()
pictures = {f.relative_to(raw): f.read_text(encoding="utf-8") if f.suffix == ".svg" else f.read_bytes() for f in raw.rglob("*") if f.is_file()}
logos = {n: subprocess.run(["git", "show", "HEAD:res/skins/Candilix/theme/style/" + n], capture_output=True, text=True, check=True).stdout for n in ("mixxx_logo.svg", "mixxx_logo_small.svg")}
x = p.read_text(); a = x.index("    <Scheme>"); b = x.index("</Scheme>", a); b = x.index("\n", b) + 1
scheme, schemes = x[a:b], ""
JUNK = re.compile(r' (?:color|color-rendering|dominant-baseline|image-rendering|shape-rendering|solid-color)="[^"]*"')
for T in THEMES:
    folder = D / T.slug
    for name, data in pictures.items():
        f = folder / name; f.parent.mkdir(parents=True, exist_ok=True)
        if isinstance(data, bytes): f.write_bytes(data); continue
        t = JUNK.sub("", data)
        if name.name in logos: t = light_logo(logos[name.name]) if T.light else logos[name.name]
        elif "logo" not in name.name:
            kind = "metal" if name.parts[0] in ("knobs", "sliders") else "symbol" if name.name.startswith("btn__") else "icon"
            t = HEX.sub(lambda m: recolour(m[0], T, kind), t)
            if name.parts[0] == "buttons": t = button_face(name.name, t, T)
        f.write_text(t, encoding="utf-8")
    t = re.sub(r"([\w-]*)(\s*:[^;{}\n]*)", lambda m: m[1] + HEX.sub(lambda k: recolour(k[0], T, "text" if m[1] in ("color", "selection-color", "qproperty-trackPlayedColor") else "back"), m[2]), raw_style)
    t = button_backs(t, T).replace("skins:Candilix/theme/", f"skins:Candilix/{T.slug}/") + fill_in(extra, T)
    (D / f"style_{T.slug}.qss").write_text(t)
    y = scheme.replace("<Name>Candilix</Name>", f"<Name>{T.name}</Name>").replace("skins:Candilix/theme/", f"skins:Candilix/{T.slug}/").replace("style_theme.qss", f"style_{T.slug}.qss")
    y = re.sub(r'(<SetVariable name="(?:Btn|Knob|Slider|Style)Scheme">)theme', r"\g<1>" + T.slug, y).replace("background-color: #0f0f0f", f"background-color: {T.window}")
    for k, c in scheme_values(T).items():
        y, n = re.subn(r'(<SetVariable name="%s">)[^<]*' % k, r"\g<1>" + c, y)
        if not n: y = y.replace("    </Scheme>", f'      <SetVariable name="{k}">{c}</SetVariable>\n    </Scheme>', 1)
    schemes += y
    q = pathlib.Path("tools/candilix/skin_previews") / f"{T.name}.png"
    if q.exists(): shutil.copy(q, D / f"skin_preview_{T.name.replace(' ', '')}.png")
p.write_text(x[:a] + schemes + x[b:])
