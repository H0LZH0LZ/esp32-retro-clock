// Einstellungsseite des Geräts (web/index.html) und ihre Schnittstelle.
//
//   GET  /api/config        {"p":{"style":[Wert,min,max,Standard],…},"host":"…","ntp":"…","zones":["Europe/Berlin",…]}
//   POST /api/config        geänderte Felder, z. B. style=1&bright=50, auch host und ntp;
//                           Antwort wie GET, dazu "bad":"host" bei ungültigem Namen
//   POST /api/defaults      Einstellungen auf Standard, WLAN bleibt
//   POST /api/reset         alles löschen (auch WLAN) und neu starten
//   POST /api/restart       neu starten
//   POST /api/press         key: boot oder key, long: 0 oder 1 – wie die Tasten am Board
//   GET  /api/screen        since: Nummer; Bild als RGB565 (320x170, niederwertiges Byte zuerst), Nummer in
//                           X-Frame; 204, wenn es sich seitdem nicht geändert hat
//   POST /api/timer         start: Minuten, ohne start = anhalten
//   POST /api/ringoff       Wecker oder Timer ausschalten, auch das Schlummern
//   POST /api/time          t: Uhrzeit des Browsers in ms, force=1 auch bei bekannter Uhrzeit
//   GET  /api/status        WLAN, Uhrzeit, Bildrate, Speicher
//   GET  /api/log           Protokoll als Text
//   GET  /api/scan          Netzsuche starten bzw. mit ?poll Ergebnis abholen
//   POST /api/wifi          ssid, pw: Netz speichern und verbinden
//   POST /api/wifi/delete   ssid
//   POST /api/appass        pw: Passwort des Setup-WLANs, leer = offen
//
//   POST /api/password      pw: Passwort dieser Seite, leer = keins; Antwort mit neuem "token"
//   POST /api/login         pw; {"r":"ok","token":"…"}, "wrong" oder "wait"
//
// Ist ein Passwort gesetzt, brauchen alle Adressen außer /api/login die Kopfzeile X-Token, sonst 401.
// Ausnahme: Anfragen über das Setup-WLAN.
// Gespeicherte Passwörter gibt keine dieser Adressen heraus.
#pragma once

namespace web {
void begin();
void loop();
}
