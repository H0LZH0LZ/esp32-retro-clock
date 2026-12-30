# Retro-Uhr

🇩🇪 **Deutsch** · 🇬🇧 [English](README.en.md)

Uhr für das **LILYGO T-Display-S3**, deren Anzeige sich zwischen neun Stilen umschalten lässt.

<img src="docs/readme/retro-clock.gif" width="400" alt="Alle Stile beim Wechsel auf 20:00">

**[Projektseite mit Installation im Browser](https://h0lzh0lz.github.io/esp32-retro-clock/?lang=de)** · **[Demo](https://h0lzh0lz.github.io/esp32-retro-clock/demo/?lang=de)**

> **Stand:** Firmware gebaut, Zeichencode und Webseiten am PC geprüft, aber noch nicht am Board getestet.

## Funktionen

- Uhrzeit mit oder ohne Sekunden, 12 oder 24 Stunden, Wochentag und Datum einzeln schaltbar
- Stil per Taste, im Browser oder von selbst (stündlich, täglich), per Haken wählst du, welche mitmachen, LED mit 7 oder 16 Segmenten, Klappen, Punktmatrix und Platine in beliebiger Farbe
- stellt sich über das Internet, samt Sommerzeit; ohne Internet übernimmt sie die Uhrzeit vom Handy
- Helligkeit mit sanftem Übergang in die Nacht, auf Wunsch ganz aus
- Wecker und Timer mit blinkendem Display
- Einstellungsseite mit Live-Bild, Status und Protokoll, deutsch und englisch, auf Wunsch mit Passwort

<!-- Feste Spaltenbreite: In einer Markdown-Tabelle werden die Bilder am Handy verschieden groß -->
<table>
<tr>
<td align="center" width="50%"><b>Klappen</b><br><img src="docs/readme/klappen.png" width="400" alt="Klappen"></td>
<td align="center" width="50%"><b>Nixie</b><br><img src="docs/readme/nixie.png" width="400" alt="Nixie"></td>
</tr>
<tr>
<td align="center" width="50%"><b>VFD</b><br><img src="docs/readme/vfd.png" width="400" alt="VFD"></td>
<td align="center" width="50%"><b>LED</b><br><img src="docs/readme/led.png" width="400" alt="LED"></td>
</tr>
<tr>
<td align="center" width="50%"><b>LCD</b><br><img src="docs/readme/lcd.png" width="400" alt="LCD"></td>
<td align="center" width="50%"><b>Punktmatrix</b><br><img src="docs/readme/punktmatrix.png" width="400" alt="Punktmatrix"></td>
</tr>
<tr>
<td align="center" width="50%"><b>Wortuhr</b><br><img src="docs/readme/wortuhr.png" width="400" alt="Wortuhr"></td>
<td align="center" width="50%"><b>Stromzähler</b><br><img src="docs/readme/stromzaehler.png" width="400" alt="Stromzähler"></td>
</tr>
<tr>
<td align="center" colspan="2"><b>Platine</b><br><img src="docs/readme/platine.png" width="400" alt="Platine"></td>
</tr>
</table>

## Installation

**Schnellstart:** zwei Seiten zum Ausdrucken, [Deutsch](docs/Schnellstart.pdf) und [Englisch](docs/Quick-start.pdf)

- **Im Browser (am einfachsten):** [Projektseite](https://h0lzh0lz.github.io/esp32-retro-clock/?lang=de#installation) in Chrome oder Edge am PC öffnen, Board anschließen, „Firmware installieren“. Bei einem Update das Löschen nicht ankreuzen, dann bleiben die Einstellungen erhalten.
- **Arduino IDE:** [RetroClock.zip](https://h0lzh0lz.github.io/esp32-retro-clock/arduino/RetroClock.zip) entpacken, `RetroClock/RetroClock.ino` öffnen. Im Boardverwalter „esp32 by Espressif“ installieren (geprüft mit 3.3.12), im Bibliotheksverwalter *LovyanGFX* 1.3.1. Board *LilyGo T-Display-S3*, *USB CDC On Boot*: *Enabled*, hochladen.
- **PlatformIO:** Repository klonen, dann `pio run -t upload`.

Board nicht erkannt? `BOOT` halten, `RST` drücken, `BOOT` loslassen und neu versuchen.

### Einrichten

Handy mit dem WLAN `Retro-Clock` verbinden, `http://192.168.4.1` öffnen, eigenes Netz wählen. Danach liegt die Seite unter `http://retro-clock.local`.

## Bedienung

| Taste | kurz | lang (0,7 s) |
|---|---|---|
| BOOT | nächster eingeschalteter Stil | WLAN-Info anzeigen, Setup-WLAN öffnen |
| KEY | Datum einige Sekunden groß | Helligkeit |

Klingelt der Wecker, blinkt das Display hell, denn das Board hat keinen Lautsprecher. `BOOT` schaltet aus, `KEY` verschiebt um 9 Minuten, nach 5 Minuten hört es von selbst auf. Läuft der Timer, wechselt `KEY` kurz zwischen Timer und Uhrzeit. Ist das Display nachts ganz aus, schaltet der erste Tastendruck es nur für 10 Sekunden ein.

### Einstellungen im Browser

Im Heimnetz unter `http://retro-clock.local`, im Setup-WLAN unter `http://192.168.4.1`. Ohne Board kannst du alles in der [Demo](https://h0lzh0lz.github.io/esp32-retro-clock/demo/?lang=de) ausprobieren. Mehrere Boards im selben Netz nummerieren sich selbst: Das erste heißt `retro-clock-1.local`, das zweite `retro-clock-2.local`. Auf `retro-clock.local` hört das erste.

| Einstellung | Bedeutung | Standard |
|---|---|---|
| Stil | Klappen, Nixie, VFD, LED, LCD, Punktmatrix, Wortuhr, Stromzähler oder Platine | Klappen |
| Eingeschaltete Stile | Haken je Stil, nur diese zeigen BOOT und der automatische Wechsel | Klappen, Nixie, LCD |
| Segmente je Ziffer | nur LED: 7 oder 16 | 7 |
| Primärfarbe | Klappen: die Klappen; Punktmatrix: die Leuchtpunkte; Platine: die Platine. Acht Farben oder eine eigene | Schwarz, Bernstein, Blau |
| Sekundärfarbe | Klappen: Ziffern und Schrift; Punktmatrix: Hintergrund; Platine: Leuchten | automatisch |
| Durch die Zwischenwerte blättern | nur Klappen: von 5 über 6, 7, 8, 9 auf 0, wie am Bahnhof | ein |
| Ziffern durchlaufen | nur Nixie: einmal kurz nach der vollen Stunde | ein |
| Stil von selbst wechseln | aus, stündlich oder täglich | aus |
| Sekunden | ein oder aus, nicht bei der Wortuhr | aus |
| Wochentag | ein oder aus, nicht bei LED und Wortuhr | ein |
| Datum | ein oder aus, nicht bei der Wortuhr | ein |
| Stunden | 24 oder 12 Stunden | 24 |
| Führende Null | 08:15 statt 8:15 | ein |
| Doppelpunkt blinkt | nicht bei Klappen und Stromzähler, dort ist er aufgemalt | ein |
| Datumsformat | nach Sprache oder fest: 25.12.26, 25/12/26, 12/25/26, 26-12-25 | nach Sprache |
| Sprache auf dem Display | Deutsch oder Englisch | Deutsch |
| Display um 180° drehen | für die USB-Buchse auf der anderen Seite | aus |
| Helligkeit | 5 bis 100 % | 80 % |
| Nachts abdunkeln | mit Beginn, Ende und eigener Helligkeit (0 bis 100 %, 0 = Display aus) | aus; 22 bis 6 Uhr, 10 % |
| Sanfter Übergang | so lange gleitet die Helligkeit am Anfang und am Ende der Nacht (0 bis 120 Minuten) | 30 Minuten |
| Wecker | Weckzeit und Wochentage; ohne Tag klingelt er einmal | aus; 7:00 Uhr |
| Timer | 1 bis 599 Minuten, das Display zählt rückwärts | 10 Minuten |
| Zeitzone | 24 Zonen, Sommerzeit stellt sich von selbst um | Europe/Berlin |
| Zeitserver (NTP) | eigener Server möglich, z. B. der Router | de.pool.ntp.org |
| Name im Netz | Adresse der Seite, dahinter gehört immer `.local` | retro-clock |
| Passwort der Seite | mindestens 4 Zeichen, leer = keins | keins |

Alles wirkt sofort und bleibt gespeichert. Dazu zeigt die Seite ein Live-Bild des Displays, den Status und ein Protokoll. „Einstellungen auf Standard“ lässt WLAN, Name im Netz und Zeitserver stehen, „Alles löschen“ nicht.

**WLAN:** Bis zu 8 Netze lassen sich speichern, das Board nimmt das stärkste. Der ESP32 kann nur 2,4 GHz. Für das Setup-WLAN kannst du ein Passwort festlegen (8 bis 63 Zeichen). Vergessen? `BOOT` lang drücken, das Display zeigt es an.

**Sicherheit:** Auf Wunsch schützt du die Einstellungsseite mit einem Passwort, ab Werk kann sie jeder im selben WLAN öffnen. Vergessen? `BOOT` lang drücken und mit dem Setup-WLAN verbinden, dort geht es ohne; gib deshalb auch dem Setup-WLAN ein Passwort. Im WLAN wird das Passwort unverschlüsselt übertragen, nimm also kein wichtiges. Gespeicherte WLAN-Passwörter zeigt die Seite nie an.

## Hardware

Gebraucht wird nur das [LILYGO T-Display-S3](https://github.com/Xinyuan-LilyGO/T-Display-S3) und ein USB-C-Datenkabel, zu verdrahten ist nichts. **Nicht geeignet** sind die Versionen AMOLED, Pro und Long, sie haben andere Displays. Die Touch-Version sollte gehen, der Touchscreen wird aber nicht benutzt.

| | |
|---|---|
| Chip | ESP32-S3R8, 16 MB Flash, 8 MB PSRAM |
| Display | 1,9″-LCD, ST7789, 320 × 170 Pixel, 8-Bit-Parallelbus |
| Daten D0 bis D7 | GPIO 39, 40, 41, 42, 45, 46, 47, 48 |
| WR / RD / DC / CS / RST | GPIO 8 / 9 / 7 / 6 / 5 |
| Hintergrundlicht / Display-Strom | GPIO 38 / 15 |
| Tasten BOOT / KEY | GPIO 0 / 14 |

## Technik

Der Zeichencode in `src/clock` kennt weder Arduino noch WLAN. Er schreibt in einen Bildspeicher mit 320 × 170 Punkten. Dieselben Dateien laufen auf dem Board, in den Tests am PC und als WebAssembly auf der Projektseite.

Bilddateien gibt es keine: Nixie-Drähte und Segmente werden beim Einschalten eines Stils aus Strichen berechnet, samt Leuchthof. Pro Bild wird das Licht nur noch addiert und eingefärbt.

Display und Tasten laufen auf dem einen Prozessorkern, WLAN und Einstellungsseite auf dem anderen. So bleibt die Animation auch während einer Abfrage flüssig.

Ein neuer Stil ist eine eigene Datei mit einer Klasse, siehe `src/clock/style.h`.

## Fehlersuche

| Problem | Abhilfe |
|---|---|
| Kein Port zur Auswahl | `BOOT` halten, `RST` antippen, `BOOT` loslassen und erneut versuchen. Sonst ein anderes USB-Kabel nehmen, manche laden nur. |
| Display bleibt nach der Installation dunkel | `RST` drücken oder das Board kurz abstecken. |
| Statt der Uhrzeit nur Striche oder nichts | Die Uhr kennt die Zeit noch nicht: WLAN einrichten oder auf der Einstellungsseite **Uhrzeit von diesem Gerät übernehmen**. Nixie bleibt so lange dunkel. |
| Uhrzeit geht um Stunden falsch | Zeitzone auf der Einstellungsseite prüfen. |
| Bildstörungen | In `src/board.h` `LCD_FREQ` auf 16000000 senken. |
| Ohne Internet geht die Uhr nach einem Stromausfall nicht mehr richtig | Das Board hat keine Pufferbatterie für die Uhrzeit. Entweder WLAN einrichten oder die Uhrzeit erneut vom Handy übernehmen. |
| `retro-clock.local` öffnet sich nicht | `BOOT` lang drücken und die angezeigte IP-Adresse im Browser eingeben. Manche Router und Gastnetze lassen `.local`-Namen nicht durch. |
| Das Heimnetz erscheint nicht in der Liste | Der ESP32 kann nur 2,4 GHz. Am Router prüfen, ob dieses Band eingeschaltet ist. |

## Selbst bauen

```
pip install platformio==6.1.18 ziglang==0.15.2 pillow
pio run -t upload            # Firmware bauen und aufspielen
bash tests/run.sh            # Tests am PC
bash tools/build_web.sh      # Projektseite, Demo und Firmware nach site/
python3 tools/make_gif.py    # Bilder für diese README
```

Der Zeichencode in `src/clock` läuft ohne Hardware. Ein neuer Stil ist eine Datei mit einer Klasse, siehe [`style.h`](src/clock/style.h).

### Aufbau

| Pfad | Inhalt |
|---|---|
| `src/clock/` | Zeichencode ohne Hardware: `clock` Ablauf, `style_*` je ein Stil, `canvas` und `light` Zeichenfläche und Leuchthof, `settings.h` Einstellungen |
| `src/` | Firmware: `main` Start und Aufgaben, `net` WLAN, `web` Schnittstelle, `button` Tasten, `board.h` Pins, `timezones.h` Zeitzonen |
| `web/` | Einstellungsseite, Projektseite, ESP Web Tools, simuliertes Gerät für die Demo |
| `emu/` | bindet den Zeichencode als WebAssembly an die Seiten an |
| `tests/`, `tools/` | Tests am PC, Bau der Seiten, Schriften und Bilder |

### Version

Die erste Stelle zeigt den Stand: `0` noch nicht am Board getestet, `1` getestet, `2` getestet und auf einem fremden Projekt aufgebaut. Die mittlere zählt größere Änderungen, die letzte kleinere. Diese zählt von selbst: Jeder Commit mit einer Änderung an Code oder Webseite erhöht sie um eins, reine Text- und Doku-Änderungen nicht. Für eine größere Änderung setzt man die Grundversion `FIRMWARE_VERSION` in `src/config.h` von Hand, zum Beispiel auf `1.3.0`. `python3 tools/version.py` zeigt die aktuelle Nummer. Auf dem Gerät steht sie unter „Status“ auf der Einstellungsseite und in der WLAN-Info auf dem Display (`BOOT` lang).

## Herkunft und Lizenzen

Eigener Code: [MIT](LICENSE).

| Baustein | Wofür | Lizenz |
|---|---|---|
| [esp32-DigitalRain-Matrix](https://github.com/H0LZH0LZ/esp32-DigitalRain-Matrix) | WLAN, Einstellungsseite, Projektseite, Display-Einrichtung übernommen | MIT |
| [esp32-mini-cpu](https://github.com/H0LZH0LZ/esp32-mini-cpu) | deutsche Fassung der Browser-Installation | MIT |
| [LovyanGFX](https://github.com/lovyan03/LovyanGFX) | Ansteuerung des Displays | FreeBSD |
| [Arduino-ESP32](https://github.com/espressif/arduino-esp32) | Grundlage der Firmware | LGPL 2.1 |
| [ESP Web Tools](https://github.com/esphome/esp-web-tools) | Installation im Browser, übersetzt | Apache 2.0 |
| [Barlow](https://github.com/jpt/barlow) | Schrift der Uhren auf dem Display | SIL OFL 1.1 |
| Raleway | Schrift der Webseiten und der Texte auf dem Display (WLAN-Info, Wecker, Timer) | SIL OFL 1.1 |
| [pool.ntp.org](https://www.ntppool.org/) | Uhrzeit | – |

Nur als Idee, ohne Code zu übernehmen: [TDisplayS3-FlipClock](https://github.com/southsko/TDisplayS3-FlipClock), [fakeNixie](https://github.com/owendrew/fakeNixie) (GPL 3.0), [PCBClock](https://github.com/VolosR/PCBDesignClock) von VolosR (Aussehen der Platine).
