#!/usr/bin/env python3
"""Rename user-visible text from Mixxx to Candilix DJ in sources and translations.

Credits, trademark notices and links to the Mixxx project's own manual, wiki
and forums keep the name Mixxx. Run from the repository root; safe to re-run.
"""
import re, sys, glob, pathlib
NAME = "Candilix DJ"
KEEP = re.compile(r"\bMixxx\b(?=(?:&nbsp;|\s)*(?:Wiki|wiki|Forums|Controller Forums|Controller Engine|DJ Hardware Guide|User Manual|user manual|Manual|Team|e\.V|is a registered|%1\.%2|versions before|from v1\.9|has a new and improved|now supports displaying))|(?<=of )Mixxx e\.V")
def brand(s):
    held = []
    def hold(m): held.append(m.group(0)); return "\0%d\0" % (len(held) - 1)
    s = KEEP.sub(hold, s)
    s = re.sub(r"\bMixxx\b", NAME, s)
    s = re.sub(r"(?<!\[)\bAuto DJ\b(?!\])", "Automix", s)
    return re.sub("\0(\\d+)\0", lambda m: held[int(m.group(1))], s)
SKIPFILE = ("upgrade.cpp", "sandbox.cpp", "engineprime", "encoderffmpeg", "main.cpp", "weffectparameternamebase", "versionstore", "defs_urls", "dlgabout.cpp", "/test/", "/dao/", "/candilix/", "autodjprocessor", "/qml/", "dlgtrackmetadataexport_never")
SKIPLINE = re.compile(r"qDebug|qWarning|qInfo|qCritical|kLogger|setAuthor|Timer|kRoot|QML_|^\s*//|mixxxdj/|org\.mixxx")
LIT = re.compile(r'"(?:[^"\\\n]|\\.)*"')
n = 0
for f in glob.glob("src/**/*", recursive=True):
    if not f.endswith((".cpp", ".h", ".ui")) or any(k in f for k in SKIPFILE): continue
    p = pathlib.Path(f); t = p.read_text(encoding="utf-8", newline="")
    if f.endswith(".ui"):
        new = re.sub(r"(<string[^>]*>)(.*?)(</string>)", lambda m: m[1] + brand(m[2]) + m[3], t, flags=re.S)
    else:
        new = "\n".join(l if SKIPLINE.search(l) or "#include" in l else LIT.sub(lambda m: brand(m[0]), l) for l in t.split("\n"))
    if new != t: p.write_text(new, encoding="utf-8", newline=""); n += 1
print("source files changed:", n)
MSG = re.compile(r"<message.*?</message>", re.S)
SRC = re.compile(r"<source>(.*?)</source>", re.S)
n = 0
for f in glob.glob("res/translations/*.ts"):
    p = pathlib.Path(f); t = p.read_text(encoding="utf-8", newline="")
    def msg(m):
        b = m[0]; s = SRC.search(b)
        if not s or brand(s[1]) == s[1]: return b
        return re.sub(r"(<(source|translation|numerusform)[^>]*>)(.*?)(</\2>)", lambda k: k[1] + (brand(k[3]) if k[2] == "source" else re.sub(r"\bAuto[- ]DJ\b", "Automix", re.sub(r"\bMixxx\b", NAME, k[3]))) + k[4], b, flags=re.S)
    new = MSG.sub(msg, t)
    if new != t: p.write_text(new, encoding="utf-8", newline=""); n += 1
print("translation files changed:", n)
