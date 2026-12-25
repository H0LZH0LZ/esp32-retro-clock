// Gemeinsamer Zustand. Zeichnen und Tasten laufen auf Kern 1, WLAN und Weboberfläche auf Kern 0.
// Alles hier nur mit gehaltener Sperre anfassen (app::Lock), und die nur kurz halten.
#pragma once
#include <Arduino.h>
#include "clock/clock.h"

namespace app {

enum class TimeSource : uint8_t { None, Phone, Internet };

struct Lock {
  Lock();
  ~Lock();
};

rc::Clock& clock();
uint16_t*  frame();                       // zuletzt gezeichnetes Bild, 320x170 RGB565
uint32_t   frameNumber();                 // zählt bei jeder Änderung hoch
void       set(int param, int value);     // ändern und zum Speichern vormerken
void       changed(int param);            // nur vormerken
float      fps();

// Aus dem Netzwerk-Kern, ohne Sperre aufzurufen:
void       saveSoon(uint32_t now);        // schreibt vorgemerkte Einstellungen nach kurzer Ruhe
String     host();
String     ntp();
bool       setHost(const String& name);   // false = ungültig
bool       setNtp(const String& server);
void       setClock(double unixMs);       // Uhrzeit vom Handy
TimeSource timeSource();
uint32_t   lastSync();                    // Unix-Zeit der letzten Abfrage, 0 = noch keine
void       factoryReset();                // alles löschen und neu starten

}  // namespace app
