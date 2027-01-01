#!/usr/bin/env python3
"""ARCADE ana ekranina '8 Bit Sampler' sistemini ekler ya da cikarir. Home Assistant paneline dokunmaz.
Kullanim: menu.py ekle|cikar [es_systems.cfg]"""
import os, re, shutil, sys
mode = sys.argv[1]
p = sys.argv[2] if len(sys.argv) > 2 else "/etc/emulationstation/es_systems.cfg"
ENTRY = """\t<system>
\t\t<name>sampler8</name>
\t\t<fullname>8 Bit Sampler</fullname>
\t\t<path>/roms/sampler8/</path>
\t\t<extension>.sh .SH</extension>
\t\t<command>sudo chmod 666 /dev/tty1; %ROM%</command>
\t\t<platform>ignore</platform>
\t\t<theme>sampler8</theme>
\t</system>
"""
old = s = open(p, encoding="utf-8", newline="").read()
s = s.replace(ENTRY, "")
if mode == "ekle":
    m = re.search(r"<name>homeassistant</name>.*?</system>[^\n]*\n", s, re.S)   # varsa hemen arkasina
    i = m.end() if m else s.rindex("\n", 0, s.index("<system>")) + 1
    s = s[:i] + ENTRY + s[i:]
if s.count("<system>") != s.count("</system>"):
    sys.exit("es_systems.cfg beklenen bicimde degil, degistirilmedi")
if s != old:
    yedek = "/home/ark/sampler8/es_systems.cfg.orig"
    if mode == "ekle" and os.path.isdir(os.path.dirname(yedek)) and not os.path.exists(yedek):
        shutil.copy2(p, yedek)
    with open(p, "w", encoding="utf-8", newline="") as f:
        f.write(s)
print("menu:", mode, "tamam")
