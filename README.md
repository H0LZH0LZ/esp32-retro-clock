# Retro-Uhr

🇩🇪 **Deutsch** · 🇬🇧 [English](README.en.md)

Uhr für das **LILYGO T-Display-S3**, deren Anzeige sich zwischen sechs alten Techniken umschalten lässt.

![Alle Stile beim Wechsel auf 20:00](docs/img/retro-clock.gif)

**[Projektseite mit Installation im Browser](https://h0lzh0lz.github.io/esp32-retro-clock/?lang=de)** · **[Demo](https://h0lzh0lz.github.io/esp32-retro-clock/demo/?lang=de)**

> **Stand:** Firmware gebaut, Zeichencode und Webseiten am PC geprüft, aber noch nicht am Board getestet.

## Funktionen

- Uhrzeit mit oder ohne Sekunden, 12 oder 24 Stunden, Wochentag und Datum einzeln schaltbar
- Stil per Taste, im Browser oder von selbst (stündlich, täglich), LED mit 16 oder 7 Segmenten, Punktmatrix in beliebiger Farbe
- stellt sich über das Internet, samt Sommerzeit; ohne Internet übernimmt sie die Uhrzeit vom Handy
- Helligkeit und Nachtabsenkung
- Einstellungsseite mit Live-Bild, Status und Protokoll, deutsch und englisch

| Klappen | Nixie | VFD |
|---|---|---|
| ![Klappen](docs/img/klappen.png) | ![Nixie](docs/img/nixie.png) | ![VFD](docs/img/vfd.png) |
| **LED** | **LCD** | **Punktmatrix** |
| ![LED](docs/img/led.png) | ![LCD](docs/img/lcd.png) | ![Punktmatrix](docs/img/punktmatrix.png) |

## Installation

1. [Projektseite](https://h0lzh0lz.github.io/esp32-retro-clock/?lang=de#installation) in Chrome oder Edge am PC öffnen, Board anschließen, „Firmware installieren“.
2. **WLAN einrichten:** Handy mit dem WLAN `Retro-Clock` verbinden, `http://192.168.4.1` öffnen, eigenes Netz wählen. Danach liegt die Seite unter `http://retro-clock.local`.

## Bedienung

| Taste | kurz | lang (0,7 s) |
|---|---|---|
| BOOT | nächster Stil | WLAN-Info anzeigen, Setup-WLAN öffnen |
| KEY | Datum einige Sekunden groß | Helligkeit |

## Selbst bauen

```
pip install platformio==6.1.18 ziglang==0.15.2 pillow
pio run -t upload            # Firmware bauen und aufspielen
bash tests/run.sh            # Tests am PC
bash tools/build_web.sh      # Projektseite, Demo und Firmware nach site/
python3 tools/make_gif.py    # Bilder für diese README
```

Der Zeichencode in `src/clock` läuft ohne Hardware. Ein neuer Stil ist eine Datei mit einer Klasse, siehe [`style.h`](src/clock/style.h).

## Herkunft und Lizenzen

Eigener Code: [MIT](LICENSE).

| Baustein | Wofür | Lizenz |
|---|---|---|
| [esp32-DigitalRain-Matrix](https://github.com/H0LZH0LZ/esp32-DigitalRain-Matrix) | WLAN, Einstellungsseite, Projektseite, Display-Einrichtung übernommen | MIT |
| [esp32-mini-cpu](https://github.com/H0LZH0LZ/esp32-mini-cpu) | deutsche Fassung der Browser-Installation | MIT |
| [LovyanGFX](https://github.com/lovyan03/LovyanGFX) | Ansteuerung des Displays | FreeBSD |
| [Arduino-ESP32](https://github.com/espressif/arduino-esp32) | Grundlage der Firmware | LGPL 2.1 |
| [ESP Web Tools](https://github.com/esphome/esp-web-tools) | Installation im Browser, übersetzt | Apache 2.0 |
| [Barlow](https://github.com/jpt/barlow) | Schrift auf dem Display | SIL OFL 1.1 |
| Raleway | Schrift der Webseiten | SIL OFL 1.1 |
| [pool.ntp.org](https://www.ntppool.org/) | Uhrzeit | – |

Nur als Idee, ohne Code zu übernehmen: [TDisplayS3-FlipClock](https://github.com/southsko/TDisplayS3-FlipClock), [fakeNixie](https://github.com/owendrew/fakeNixie) (GPL 3.0).
