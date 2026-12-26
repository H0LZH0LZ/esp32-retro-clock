#!/usr/bin/env python3
"""Erzeugt die Bilder in docs/img/ aus dem echten Zeichencode (src/clock).

  pip install pillow
  python3 tools/make_gif.py

Bilder mit der Endung -en zeigen Wochentag, Datum und Uhrzeit (12 Stunden, PM) englisch, für README.en.md und
Quick-start.pdf. Danach tools/make_board_images.py (READMEs) und tools/make_schnellstart.js (PDFs) laufen lassen.
"""
import os
import subprocess
import tempfile
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs/img"
W, H = 320, 170
HEAD = len(b"P6 320 170 255\n")
STYLES = {"klappen": 0, "nixie": 1, "vfd": 2, "led": 3, "lcd": 4, "punktmatrix": 5, "flipdot": 15, "wortuhr": 6}   # Nummern wie in tests/preview.cpp


def frames(exe, *args):
    """Stil, Sekunden, Zeile, Sprache, h24, Stunde, Minute, Sekunde, ab ms, Schritt ms, Bilder"""
    data = subprocess.run([exe, *map(str, args)], capture_output=True, check=True).stdout
    size = HEAD + W * H * 3
    return [Image.frombytes("RGB", (W, H), data[i + HEAD:i + size]) for i in range(0, len(data), size)]


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        exe = f"{tmp}/preview"
        sources = sorted(map(str, (ROOT / "src/clock").glob("*.cpp")))
        subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-O2", "-o", exe, str(ROOT / "tests/preview.cpp"), *sources], check=True)
        films = {"": [], "-en": []}
        for name, i in STYLES.items():
            for suffix, seconds, line in (("", 0, 3), ("-sekunden", 1, 3), ("-pur", 0, 0)):
                img = frames(exe, i, seconds, line, 0, 1, 20, 48, 37, 200, 10, 1)[0]
                img.resize((W * 2, H * 2), Image.NEAREST).save(OUT / f"{name}{suffix}.png", optimize=True)
            img = frames(exe, i, 0, 3, 1, 0, 20, 48, 37, 200, 10, 1)[0]
            img.resize((W * 2, H * 2), Image.NEAREST).save(OUT / f"{name}-en.png", optimize=True)
            films[""] += frames(exe, i, 0, 3, 0, 1, 19, 59, 58, 1000, 50, 44)      # Wechsel auf 20:00
            films["-en"] += frames(exe, i, 0, 3, 1, 0, 19, 59, 58, 1000, 50, 44)
        # Eine Farbtabelle je Bild und keine zusätzliche Rasterung, das hält die Datei klein
        for suffix, film in films.items():
            film = [f.quantize(128, dither=Image.Dither.NONE) for f in film]
            film[0].save(OUT / f"retro-clock{suffix}.gif", save_all=True, append_images=film[1:], duration=50, loop=0, optimize=False)
    for p in sorted(OUT.iterdir()):
        print(f"{p.name}: {p.stat().st_size // 1024} KB")


if __name__ == "__main__":
    main()
