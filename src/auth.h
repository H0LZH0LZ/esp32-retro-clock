// Passwort der Einstellungsseite. Gespeichert wird nur ein gesalzener Hash. Nach der Anmeldung schickt
// die Seite bei jeder Anfrage einen Schlüssel mit (Kopfzeile X-Token); er gilt, bis das Passwort sich
// ändert, auch über einen Neustart hinweg. Alles nur aus dem Netzwerk-Kern aufrufen.
#pragma once
#include <Arduino.h>

namespace auth {
void   begin();
bool   enabled();
bool   set(const String& password);          // leer = ohne Passwort; false = ungültig (4 bis 63 Zeichen)
enum class Result : uint8_t { Ok, Wrong, Wait };
Result login(const String& password);        // Wait: nach 5 Fehlversuchen 30 s Pause
String token();                              // nur nach erfolgreicher Anmeldung herausgeben
bool   valid(const String& token);
void   erase();
}
