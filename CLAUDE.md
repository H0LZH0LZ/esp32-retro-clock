# CLAUDE.md – esp32-retro-clock

Uhr für das LILYGO T-Display-S3 mit umschaltbarem Retro-Stil: Klappen, Nixie, VFD und weitere.

**Stand (2026-12-30):** Version 0.6 (nach alter Zählung 1.6) mit sanfter Nachtabsenkung, Stilauswahl, blätternden Klappen, Nixie-Ziffernlauf, Wecker, Timer, Seitenpasswort, Wortuhr, Stromzähler, Platine und einschaltbaren Stilen. Tests, Demo und Seiten am PC
geprüft, **noch nicht am Board getestet**. Der Auftrag steht in [`STARTAUFTRAG.md`](STARTAUFTRAG.md), spätere
Entscheidungen unten gehen vor. Diesen Stand nach jedem Schritt aktualisieren.

## Dieses Projekt

### Entscheidungen nach dem Startauftrag
- Je Stil **eine feste Farbe**, keine Farbauswahl (Ausnahmen Klappen, Punktmatrix und Platine): Klappen ab Werk schwarz mit weißen Ziffern, Schrift automatisch passend (`shades()`), Nixie dunkelorange, VFD blaugrün,
  LED rot, LCD graugrün, Punktmatrix frei wählbar, Standard Bernstein.
- Akzentfarbe von Projektseite, Demo, Einstellungsseite, Schnellstart (immer schwarz) und der Kachel auf der Übersichtsseite: schwarz im hellen, weiß im dunklen Modus.
- Nixie **ohne Glasröhren**.
- LED umschaltbar zwischen 7 (Standard, Wunsch vom 2026-12-26) und 16 Segmenten. Vorbild sind Fotos echter Module (vom Nutzer): ausgeschaltete Segmente grau, eingeschaltete gleichmäßig rot, Dezimalpunkt. Nur die Anzeige auf Schwarz, keine Gehäusekanten; die Datumszeile sieht genauso aus (Grau dort gedämpft), **ohne Wochentag**. AM/PM als zwei beschriftete Lämpchen, mit dem Datum zusammen mittig.
- **Datum in der Technik der Uhrzeit** (Wunsch vom 2026-12-26), gemeinsame Zeile in `src/clock/line.h`, immer oben, bei Nixie, VFD und LCD mit dem Wochentag in einer Zeile (Ausnahme Stromzähler: Typenschild unten): VFD und LCD kleine Segmentziffern, Nixie glühende Drähte samt AM/PM.
- Punktmatrix: große Ziffern rund und schlank (Muster „C“, vom Nutzer gewählt), als Punktmuster in `style_matrix.cpp`. AM/PM immer in der oberen Zeile, hinter dem Datum oder allein mittig, dafür entfällt dort das Jahr, wenn auch der Wochentag gezeigt wird.
- Englische Anleitung und README zeigen Bilder mit englischem Datum und 12-Stunden-Zeit (`*-en.png`, aus `tools/make_gif.py`).
- Sekunden, Wochentag und Datum einzeln über die Einstellungsseite. KEY kurz zeigt das Datum 6 s groß.
- Alles steht mittig: gleiche Ränder links und rechts, gleiche Abstände zwischen den Ziffern und zum Doppelpunkt, Zeilen
  senkrecht gleichmäßig verteilt (`evenGap()` in `style.h`, geprüft von `testCentered()`).
- Geprüfte Änderungen ohne Nachfrage direkt auf `main` pushen (vom Nutzer am 2026-12-26 erlaubt), danach prüfen, ob die Seite online ist.
- Klappen blättern durch die Zwischenwerte, auch Wochentag, Tag, Monat und AM/PM sind Klappen (`Plate` in `style_flap.cpp`).
- Wecker und Timer stecken in `Clock` (ohne Hardware, getestet): Das Display blinkt einmal je Sekunde umgekehrt, höchstens 5 Minuten.
- Passwort der Einstellungsseite: `src/auth.*`, Schlüssel in `X-Token`; über das Setup-WLAN immer ohne, damit man sich nicht aussperrt.
- `-fno-gcse` in `platformio.ini` nicht entfernen, sonst bricht GCC 8.4 beim Zeichencode ab.
- Wortuhr (`style_words.cpp`, Wörter in `words.h`, getestet mit `testWords()`): deutsch und englisch, in 5-Minuten-Schritten, **nur die Uhrzeit, ohne Wochentag und ohne Punkte in den Ecken** (Wunsch vom 2026-12-26), Datum nur mit KEY als Schild, Timer in Ziffern.
- Stromzähler (`style_meter.cpp`) nach Fotos echter Zähler (vom Nutzer): weiße Ziffern auf schwarzen Walzen, Sekunden im roten Feld, Läuferscheibe dreht einmal je Minute, Datum und AM/PM auf dem Typenschild. Keine Markennamen.
- **Reihenfolge der Stile** überall gleich: Klappen (immer zuerst), Nixie, VFD, LED, LCD, Punktmatrix, am Ende Wortuhr, Stromzähler und Platine, weil sie nicht so realistisch sind (Wunsch des Nutzers). Sie steht in `STYLE_ORDER` (`clock.cpp`), die Nummern (`StyleId`) sind auf Boards gespeichert und werden nie umsortiert.
- Beim Stilwechsel **kein Name** auf dem Display (Wunsch vom 2026-12-26).
- **Stile per Haken ein- und ausschaltbar** (`P_STYLES`, Wunsch vom 2026-12-27): gilt für BOOT und den automatischen Wechsel, ab Werk Klappen, Nixie und LCD. „Anzeige wie“ ist eine Dropdown-Liste und enthält nur die eingeschalteten. **Primär- und Sekundärfarbe** (Wunsch vom 2026-12-27) statt eigener Namen je Stil, Dropdown mit denselben acht Farben und „Eigene Farbe“ (`PALETTE`, `COLORS` in `web/index.html`), Sekundärfarbe ab Werk „Automatisch“ (Rot = -1). `readable()` hält die Uhrzeit lesbar, `testColors()` prüft alle Kombinationen.
- Platine (`style_pcb.cpp`): Aussehen nach PCBClock von VolosR, aber selbst gezeichnet, nichts daraus übernehmen (keine Lizenz angegeben). Der Grund bleibt dunkel, nur eine weiße oder cremefarbene Platine ist hell und bekommt dunkle Beschriftung.
- Höchstens 64 Einstellungen (`unsaved` in `main.cpp` ist eine 64-Bit-Maske).
- **Schrift auf dem Display** (Wunsch vom 2026-12-30): normale Texte (WLAN-Info, Wecker, Timer, Helligkeit, Datumsschild) in Raleway (`TEXT_S`, `TEXT_M`), die Uhren selbst behalten Barlow bzw. ihre gezeichneten Ziffern.
- Keine Zeigeruhr, die gibt es in der Oszi-Uhr.
- **Kein Flip-Dot** (war kurz in 1.3.0, sah der Punktmatrix zu ähnlich) und keine Binäruhr (Entscheidungen vom 2026-12-26).

### Aufbau
| Pfad | Inhalt |
|---|---|
| `src/clock/` | Uhr ohne Hardware: `clock.*` (Inhalt, Tasten, Einblendungen), `style_*.cpp` (je Stil eine Datei), `light.*` (Lichtmasken für Nixie, VFD, LED, LCD), `segment.h` (7/16 Segmente), `settings.h` (alle Einstellungen mit Grenzen) |
| `src/main.cpp`, `app.h` | Kern 1: Display, Tasten, Uhrzeit. Gemeinsamer Zustand nur mit `app::Lock` |
| `src/net.*`, `src/web.*`, `src/auth.*` | Kern 0: WLAN und Einstellungsseite, Schnittstelle in `web.h` beschrieben |
| `web/index.html` | Einstellungsseite, zugleich Demo (mit `mock-api.js` und `clock-view.js`); `src/webpage.h` wird beim Bauen daraus erzeugt |
| `web/project.html` | Projektseite |
| `tools/build_web.sh` | baut alles nach `site/`, mit `NO_FIRMWARE=1` nur die Seiten |

- **Neuer Stil:** Datei `style_x.cpp`, `makeX()` in `style.h`, `StyleId` in `settings.h`, `STYLE_ORDER` und `makeStyle()` in
  `clock.cpp`, Auswahl in `web/index.html`, `figure` in der Bühne von `web/project.html` (wischbar, Punkte entstehen von selbst), Name in `tools/make_gif.py`.
- **Compiler (GCC 8.4):** bricht bei Funktionen mit sehr vielen Gleitkommawerten mit „insn does not satisfy its
  constraints“ ab, deshalb `-fno-gcse`. Hilft das nicht, die Funktion aufteilen oder vereinfachen. Nach Änderungen am Zeichencode immer `pio run`.

## Gemeinsamer Standard (gilt für alle meine ESP-Projekte)

### Hardware: LILYGO T-Display-S3
- ESP32-S3R8, 16 MB Flash, 8 MB PSRAM, 1,9"-LCD ST7789 mit 320×170 Pixeln am 8-Bit-Parallelbus. **Nicht** die AMOLED-, Pro- oder Long-Version.
- Pins:

| Funktion | GPIO |
|---|---|
| Daten D0 bis D7 | 39, 40, 41, 42, 45, 46, 47, 48 |
| WR / RD / DC / CS / RST | 8 / 9 / 7 / 6 / 5 |
| Hintergrundlicht | 38 |
| Display-Strom | 15, muss vor dem Start des Displays HIGH sein |
| Tasten | BOOT = 0, KEY = 14 |
| Akku-Messung | 4 |
| Touch (nur Touch-Version) | SDA 18, SCL 17, INT 16, RST 21 |

- Panel: Breite 170, Offset 35, Farben invertiert, Bustakt 20 MHz. Touch höchstens als Zugabe, alles muss mit den zwei Tasten gehen.

### Meine vorhandenen Projekte als Vorbild
Alle sind öffentlich. Bitte zuerst ansehen und bewährten Code aus den MIT-Projekten übernehmen, statt ihn neu zu erfinden:

| Repository | Was dort abzuschauen ist |
|---|---|
| `H0LZH0LZ/esp32-DigitalRain-Matrix` (MIT) | Schlankster Aufbau: Zeichencode ohne Hardware-Abhängigkeit, derselbe Code als WebAssembly (`emu/`, `tools/build_web.sh`), WLAN mit bis zu 8 Netzen (`FormulaRain/net.*`), Weboberfläche (`web/`, `FormulaRain/web.*`), Demo mit nachgebildeter Schnittstelle (`web/mock-api.js`), LovyanGFX-Konfiguration (`FormulaRain/board.h`, `lgfx_config.h`). Noch nicht am Board getestet. |
| `H0LZH0LZ/esp32-mini-cpu` (MIT) | GitHub Actions für Bau und Veröffentlichung (`.github/workflows/web-flasher.yml`), ESP Web Tools auf Deutsch (`tools/ewt-de/`, `web/ewt/`), Projektseite, Regeln in `CLAUDE.md` |
| `H0LZH0LZ/esp32-textdisplay` | Uhrzeit, Segmentschrift, Demo |
| `H0LZH0LZ/esp32-air-traffic-monitor` (**CC BY-NC-SA 4.0**) | Läuft auf dem Board. Vorbild für Aussehen, Bedienung, Weboberfläche und Projektseite, Protokoll, HTTPS mit Zertifikatsprüfung. **Nur ansehen, keinen Code kopieren:** Er baut auf FlightScnr auf und steht unter dessen Lizenz, die sich nicht mit MIT verträgt. |

Das neue Projekt bleibt trotzdem **eigenständig**: Übernommener Code wird hineinkopiert, es gibt keine Abhängigkeit von einem anderen Repository.

### Firmware
- PlatformIO mit Arduino, feste Versionen. Bewährt sind `espressif32@6.9.0` mit Board `lilygo-t-display-s3` und LovyanGFX 1.3.1.
- Zeichencode vom Rest trennen: Er schreibt in einen RGB565-Bildspeicher (320×170) und kennt weder WLAN noch Arduino. So laufen Board, PC-Tests und Browser-Demo mit demselben Code.
- Netzwerk und Zeichnen dürfen sich nicht blockieren, die Animation muss auch während einer Abfrage flüssig bleiben.
- Schriften mit Umlauten und geglätteten Kanten, nur mit freier Lizenz (z. B. SIL OFL).
- Einstellungen dauerhaft speichern (NVS). Keine Zugangsdaten im Quelltext.
- HTTPS-Zertifikate prüfen, nicht mit `setInsecure()` umgehen.

### Weboberfläche am Gerät
- Ohne bekanntes WLAN öffnet das Gerät ein Setup-WLAN mit Einrichtungsseite unter `http://192.168.4.1`. Bis zu 8 Netze speichern, das stärkste nehmen, Suche nach Netzen in Reichweite, optionales Passwort fürs Setup-WLAN.
- Im Heimnetz erreichbar unter einem Namen mit `.local`.
- Live-Bild des Displays, Status, Einstellungen (wirken sofort und werden gespeichert), Protokoll, Zurücksetzen.
- Zugangsdaten werden nie wieder angezeigt. Für Handys optimiert, Tippflächen mindestens 44 px.

### Projektseite (GitHub Pages)
- Adresse `https://h0lzh0lz.github.io/<repository>/`, gleicher Aufbau und gleiches Aussehen wie meine anderen Projektseiten (Code aus `esp32-mini-cpu`): Kopfleiste, Seitenmenü mit Sprache und Darstellung, aufklappbare Abschnitte, Kacheln, hell/dunkel/automatisch, Schrift Raleway.
- Abschnitte: Projekt, Links & Dokumente, Überblick, Hardware, Installation, Bedienung, Technik, Fehlersuche, Herkunft und Lizenzen.
- **Links & Dokumente** in fester Reihenfolge: Demo, GitHub, Schnellstart (PDF), „Installieren“ (Im Browser, Arduino IDE, PlatformIO), „Vorbilder und Quellen“. Die Demo steht nur dort als Kachel, kein eigener Knopf.
- **Schnellstart:** zweiseitige PDFs `docs/Schnellstart.pdf` und `docs/Quick-start.pdf`, Quelle `docs/schnellstart/`, Schrift Raleway. Ändern sich Bedienung oder Einstellungen: Texte dort anpassen und `node tools/make_schnellstart.js` laufen lassen.
- **Querformat ist Standard** (Wunsch des Nutzers): Grundeinstellung, Demo, Bilder und Anleitungen zeigen das Display quer, USB-Buchse rechts, KEY oben, BOOT unten.
- **Board in Demo und README:** Die Demo bekommt es über `web/board.css` (nur dort, nicht in der Firmware). README-Bilder liegen mit Board in `docs/readme/`: Bild in `docs/img/` ändern, dann `python3 tools/make_board_images.py`.
- **Menü der Einstellungsseite in allen Projekten gleich** (Wunsch des Nutzers, nur die Oszi-Uhr darf abweichen): Sprache, Darstellung, dann „Abschnitte“ mit dem Eigenen des Projekts, danach WLAN, Status, Protokoll, Zurücksetzen, zuletzt „Hilfe“ mit dem Link zur Projektseite.
- **WLAN in allen Projekten gleich:** bis zu 8 Netze, das stärkste zuerst; ist keins erreichbar, öffnet sich das Setup-WLAN von selbst (Passwort einstellbar, das Display zeigt es). Kein Neustart nach Änderungen.
- **Mehrere Boards im selben Netz nummerieren sich** (Wunsch des Nutzers). `names.h/.cpp` ist in allen Projekten dieselbe Datei: `<Name>-1.local`, `-2.local` …, auf `<Name>.local` hört das erste. Änderungen daran in alle Projekte übernehmen; der Test liegt in `esp32-DigitalRain-Matrix/tests/names/`.
- **Board zeichnen:** T-Display-S3 wie auf den Produktfotos: Platine schwarz, blau ist nur der Streifen am Display. Die Zeichnung steckt als SVG in `docs/schnellstart/*.html` und als CSS-Hintergrund der Anzeige auf der Projektseite, von dort kopieren.
- **Tasten am gezeichneten Board** (Wunsch des Nutzers): Auf Projektseite und Demo bedient man BOOT und KEY direkt am gemalten Board, darunter stehen nur zwei Textzeilen und keine Knöpfe. Das macht `tasten.js`, in allen Projekten dieselbe Datei; Änderungen in alle übernehmen. Auf dem Gerät selbst bleiben die Knöpfe, dort ist kein Board gezeichnet.
- **Schnellstart ohne Installationswege:** Schritt 1 verweist nur auf die Links der Projektseite.
- **Links**, die von der Seite wegführen, öffnen einen neuen Tab, Sprünge innerhalb der Seite nicht.
- **Drei Lademöglichkeiten** immer anbieten, in README und Projektseite: im Browser, Arduino IDE, PlatformIO.
- Das ZIP für die Arduino IDE baut `tools/make_arduino.py`. Der Code muss mit Arduino-Core 3.3.x **und** mit dem Core von PlatformIO laufen; GitHub Actions prüft beides.
- **Installation im Browser** mit ESP Web Tools. Bootloader, Partitionen, boot_app0 und Firmware getrennt schreiben (0x0, 0x8000, 0xE000, 0x10000), damit gespeicherte Einstellungen bei einem Update erhalten bleiben.

### Demo-Seite
- Unter `/demo/`: die echte Einstellungsseite des Geräts mit simuliertem Display und den Tasten BOOT und KEY, ohne Board nutzbar.
- Das Display läuft als WebAssembly aus dem unveränderten Zeichencode der Firmware (Zig: `pip install ziglang`, Ziel `wasm32-wasi`).

### Zwei Sprachen
- Deutsch und Englisch für Projektseite, Demo, Weboberfläche, Display-Texte und README (`README.md` und `README.en.md`, gegenseitig verlinkt).
- Umschaltbar im Menü, `?lang=de` und `?lang=en` in der Adresse erzwingen die Sprache. Jede inhaltliche Änderung in beiden Sprachen.
- Code-Kommentare und Commit-Texte auf Deutsch.

### Automatischer Bau und Tests
- GitHub Actions baut bei jedem Push auf `main` Firmware, Demo und Projektseite und veröffentlicht sie.
- Tests am PC ohne Hardware. Vorschaubilder und ein GIF für die README aus dem echten Zeichencode erzeugen.
- Die Webseiten in Chromium prüfen: Handy und Desktop, hell und dunkel, beide Sprachen, keine JavaScript-Fehler.

### Zusammenarbeit
- Antworte auf Deutsch und eher knapp.
- Kleine Schritte: nach jedem lauffähigen Stand committen und mir ein Bild oder die Demo zeigen.
- Ich teste selbst am Board. Schreibe **nie** „am Gerät getestet“, bevor ich es bestätigt habe.
- Dieser Standard kommt in die `CLAUDE.md` des Repositorys, damit er auch in späteren Sitzungen gilt.
- Lizenz MIT, sofern übernommener Code nichts anderes verlangt. Abschnitt „Herkunft und Lizenzen“ mit allen Vorbildern, Bibliotheken, Schriften und Datenquellen.
- Kleine Entscheidungen triffst du selbst und nennst sie kurz. Frage nur, wenn es ohne mich nicht weitergeht.


## Version (gilt für alle ESP-Projekte)
- **Vorne:** `0` = noch nie am Board getestet. Nach dem Test `1` = eigenes Projekt oder `2` = baut auf einem fremden Projekt auf. Umstellen nur, wenn der Nutzer den Test bestätigt hat, die beiden anderen Stellen bleiben dabei. Die Zahl fällt nie zurück, auch wenn später Ungetestetes dazukommt. **Dieses Projekt: `0`, nach dem Test `1`** (eigenes Projekt).
- **Mitte:** größere Änderung, also etwas Neues, das man bemerkt (neuer Stil, neue Ansicht, neue Einstellung). Dafür in der Grundversion `FIRMWARE_VERSION` in `src/config.h` die mittlere Stelle um eins erhöhen und die letzte auf `0` setzen. Mehrere Neuerungen, die zusammen hochgeladen werden, zählen einmal.
- **Hinten:** kleinere Änderung (Fehler, Aussehen, Texte). `tools/version.py` zählt sie mit jedem Commit an Code oder Webseite selbst hoch. **Nicht von Hand erhöhen.**
- Im Zweifel ist es eine kleinere Änderung.
- **Nummer sichtbar** (Wunsch des Nutzers): Jede Firmware zeigt ihre Nummer an, auf der Webseite des Geräts unter „Status“ und auf dem Display in der WLAN-Info oder beim Einschalten. Immer `FIRMWARE_VERSION` benutzen, nie eine Zahl von Hand eintragen.
- Commits des automatischen Baus enthalten „neu gebaut“ und zählen nicht. Diese Worte sonst in keiner Commit-Nachricht verwenden.
