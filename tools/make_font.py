#!/usr/bin/env python3
"""Erzeugt src/clock/fonts.h aus den Schriften Barlow (tools/fonts/) und
Raleway (web/font.woff2, dieselbe Datei wie auf den Webseiten), beide SIL OFL.

  pip install pillow
  python3 tools/make_font.py

Nur nötig, wenn sich Größen oder Zeichenvorrat ändern; das Ergebnis liegt im Repository.
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
TEXT = [chr(c) for c in range(32, 127)] + list("°·ÄÖÜßäöüéèàçñ–—‘’“”„…")
SETS = [  # Name, Schriftdatei, Größe, Zeichen
    ("FONT_S", "BarlowSemiCondensed-Medium", 17, TEXT),
    ("FONT_M", "BarlowSemiCondensed-Medium", 25, TEXT),
    ("FONT_W", "BarlowSemiCondensed-Medium", 20, list("ABCDEFGHIJKLMNOPQRSTUVWXYZÄÖÜ")),   # Wortuhr
    ("FONT_P", "BarlowSemiCondensed-Medium", 10, list("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")),   # Platine
    ("TEXT_S", "Raleway", 16, TEXT),                       # normale Texte: WLAN-Info, Wecker, Timer, Schilder
    ("TEXT_M", "Raleway", 22, TEXT),
    ("FLAP_L", "BarlowCondensed-SemiBold", 138, list("0123456789")),
    ("METER_L", "BarlowSemiCondensed-Medium", 74, list("0123456789")),
    ("METER_M", "BarlowSemiCondensed-Medium", 62, list("0123456789")),
    ("FLAP_M", "BarlowCondensed-SemiBold", 114, list("0123456789")),
    ("FLAP_S", "BarlowCondensed-SemiBold", 92, list("0123456789")),
]


def build(name, file, size, chars):
    how = {}
    if file == "Raleway":
        font = ImageFont.truetype(str(ROOT / "web/font.woff2"), size, layout_engine=ImageFont.Layout.RAQM)
        font.set_variation_by_axes([600])
        how = {"features": ["lnum", "tnum"]}         # Ziffern gleich hoch und gleich breit
    else:
        font = ImageFont.truetype(str(ROOT / "tools/fonts" / f"{file}.ttf"), size)
    ascent, descent = font.getmetrics()
    glyphs, bits = [], bytearray()
    for ch in sorted(set(chars)):
        x0, y0, x1, y1 = font.getbbox(ch, **how)
        w, h = max(0, x1 - x0), max(0, y1 - y0)
        img = Image.new("L", (w or 1, h or 1))
        ImageDraw.Draw(img).text((-x0, -y0), ch, 255, font=font, **how)
        ink = img.getbbox() or (0, 0, 0, 0)          # leeren Rand nicht mitspeichern
        img = img.crop(ink)
        x0, y0, w, h = x0 + ink[0], y0 + ink[1], ink[2] - ink[0], ink[3] - ink[1]
        px = img.load()
        glyphs.append((ord(ch), w, h, x0, y0, round(font.getlength(ch, **how)), len(bits)))
        for y in range(h):
            for x in range(0, w, 2):
                a = (px[x, y] + 8) // 17
                b = (px[x + 1, y] + 8) // 17 if x + 1 < w else 0
                bits.append(a << 4 | b)
    rows = "\n".join("  " + ",".join(map(str, bits[i:i + 40])) + "," for i in range(0, len(bits), 40))
    table = "\n".join("  {%d,%d,%d,%d,%d,%d,%d}," % g for g in glyphs)
    print(f"{name}: {len(glyphs)} Zeichen, {len(bits)} Bytes")
    return (f"static const uint8_t {name}_BITS[] = {{\n{rows}\n}};\nstatic const Glyph {name}_GLYPHS[] = {{\n{table}\n}};\n"
            f"static const Font {name} = {{{name}_GLYPHS, {len(glyphs)}, {ascent + descent}, {ascent}, {name}_BITS}};\n")


out = ("// ERZEUGT von tools/make_font.py, nicht von Hand ändern.\n"
       "// Schrift: Barlow, Copyright 2017 The Barlow Project Authors, SIL Open Font License 1.1 (tools/fonts/OFL.txt)\n"
       "// TEXT_*: Raleway, Copyright 2010 The Raleway Project Authors, SIL Open Font License 1.1 (docs/schnellstart/fonts/OFL.txt)\n"
       '#pragma once\n#include "canvas.h"\n\nnamespace rc {\n\n' + "\n".join(build(*s) for s in SETS) + "\n}  // namespace rc\n")
(ROOT / "src/clock/fonts.h").write_text(out, encoding="utf-8")
