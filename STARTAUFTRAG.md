# Startauftrag: Retro-Uhr (`esp32-retro-clock`)

Baue mit mir eine Uhr für das **LILYGO T-Display-S3**, deren Anzeige sich zwischen verschiedenen Retro-Techniken umschalten lässt: Klappen, Nixie, VFD und weitere. Es ist ein neues, eigenständiges Projekt.

**Repository:** `H0LZH0LZ/esp32-retro-clock` (öffentlich)

## Schon entschieden
- Reine Uhr: Uhrzeit und Datum. Keine Abfahrten, keine freien Texte. Die MVV-Abfahrtstafel ist ein eigenes Projekt und hat hiermit nichts zu tun.
- Der Stil ist im Betrieb umschaltbar, die Klappen sind einer davon.
- Komplett eigener Code. Bis auf die Uhrzeit per NTP braucht die Uhr keine Online-Daten.

## Stile

| Version | Stil | Aussehen | Besonderheit |
|---|---|---|---|
| 1 | **Klappen** (Split-Flap) | dunkle Tafeln mit hellen Ziffern und Mittelspalt, wie am Bahnhof | Die obere Hälfte fällt, die untere klappt auf, mit Schatten und leichtem Nachfedern. Nur geänderte Ziffern klappen. |
| 1 | **Nixie** | orange glühende Ziffern in Glasröhren mit Gitter | sanftes Überblenden, nicht aktive Ziffern schwach sichtbar, Glimmen und Spiegelung im Glas |
| 1 | **VFD** | blaugrüne Segmente wie im alten Videorekorder | Leuchthof, feines Gitter, angedeutete Heizdrähte |
| 2 | **LED, 7 Segmente** | rot wie ein Radiowecker | dunkle Segmente schwach sichtbar |
| 2 | **LCD** | dunkle Segmente auf graugrünem Grund | Schattenwurf wie bei einer alten Digitaluhr |
| 2 | **Punktmatrix** | Leuchtpunkte in Bernstein oder Grün | Ziffern rollen durch |
| später | Flip-Dot, Binäruhr, Wortuhr | | nur Ideen |

Jeder Stil ist ein eigenes Modul mit gleicher Schnittstelle, damit neue leicht dazukommen.

## Bedienung (Vorschlag)

| Taste | kurz | lang |
|---|---|---|
| BOOT | nächster Stil | WLAN-Info anzeigen, Setup-WLAN öffnen |
| KEY | Ansicht: Uhrzeit, Uhrzeit mit Sekunden, Datum | Helligkeit |

## Einstellungen im Browser
- Stil, automatischer Stilwechsel (aus, stündlich, täglich), Farbe je Stil, soweit sinnvoll
- 12/24 Stunden, führende Null, Sekunden, blinkender Doppelpunkt, Datumsformat je Sprache
- Helligkeit und Nachtabsenkung mit Uhrzeiten
- Zeitzone (Standard Deutschland mit automatischer Sommerzeit), NTP-Server, Uhrzeit vom Handy übernehmen, falls kein Internet da ist
- Display um 180° drehen, Name im Netz: `retro-clock.local`

## Vorbilder
- [TDisplayS3-FlipClock](https://github.com/southsko/TDisplayS3-FlipClock): Klappuhr für genau dieses Board. **Keine Lizenz gefunden, deshalb keinen Code übernehmen**, nur die Idee. Schwächen dort: WLAN steht im Quelltext, feste US-Zeitzone, nur ein Stil.
- [fakeNixie](https://github.com/owendrew/fakeNixie): Nixie-Ziffern auf ST7789-Displays, GPL-3.0. Auch hier nur ansehen, damit unser Code MIT bleiben kann.
- Grafiken selbst erzeugen (Skript in `tools/`), keine fremden Bilder.

## Demo
Alle Stile live umschaltbar, mit der aktuellen Uhrzeit des Besuchers. Dazu ein Knopf, der die Zeit kurz vor einen Stundenwechsel stellt, damit man das Umklappen und Überblenden sofort sieht.

## Reihenfolge
1. Vorhandene Projekte ansehen, Grundgerüst und `CLAUDE.md` anlegen.
2. Klappen-Stil mit Vorschau am PC, dann im Browser. Mir zeigen.
3. Nixie und VFD. Mir zeigen.
4. Firmware: Display, Tasten, NTP, WLAN, Weboberfläche.
5. Projektseite, Demo, READMEs, automatischer Bau.
6. Ich teste am Board, danach folgen die Stile der Version 2.

**Fertig ist Version 1**, wenn die drei Stile in der Demo laufen, die Firmware baut und sich über die Projektseite installieren lässt und alles in beiden Sprachen vorliegt.

**Beginne jetzt mit Schritt 1 und 2.**
