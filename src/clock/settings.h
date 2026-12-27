// Einstellungen der Uhr. Diese Tabelle gilt für Firmware, Einstellungsseite und Demo;
// Grenzen und Standardwerte stehen nur hier. Gespeichert wird unter dem
// Schlüssel, die Reihenfolge darf sich also ändern.
#pragma once
#include <stdint.h>

namespace rc {

enum Param : uint8_t {
  P_STYLE, P_AUTO, P_SECONDS, P_WEEKDAY, P_DATE, P_SEG16, P_DOT_R, P_DOT_G, P_DOT_B, P_DOT2_R, P_DOT2_G, P_DOT2_B,
  P_H24, P_ZERO, P_BLINK, P_DATEFMT, P_LANG,
  P_BRIGHT, P_NIGHT, P_NFROM, P_NTO, P_NBRIGHT, P_ROT, P_TZ,
  P_STYLES, P_FLIP, P_NIXRUN, P_NFADE, P_ALARM, P_ALTIME, P_ALDAYS, P_TIMER,
  P_PCB_R, P_PCB_G, P_PCB_B, P_PCB2_R, P_PCB2_G, P_PCB2_B, P_FLAP_R, P_FLAP_G, P_FLAP_B, P_FLAP2_R, P_FLAP2_G, P_FLAP2_B, PARAM_COUNT   // höchstens 64 (app::changed)
};

enum StyleId : uint8_t { STYLE_FLAP, STYLE_NIXIE, STYLE_VFD, STYLE_LED, STYLE_LCD, STYLE_MATRIX, STYLE_WORDS, STYLE_METER, STYLE_PCB, STYLE_COUNT };
enum Auto    : uint8_t { AUTO_OFF, AUTO_HOURLY, AUTO_DAILY };
enum DateFmt : uint8_t { DATE_AUTO, DATE_DMY_DOT, DATE_DMY_SLASH, DATE_MDY, DATE_ISO };

constexpr int TZ_COUNT = 24;   // Tabelle: src/timezones.h (prüft die Anzahl selbst)

struct ParamInfo { const char* key; int16_t min, max, def; };   // key: höchstens 15 Zeichen (NVS)

static const ParamInfo PARAMS[PARAM_COUNT] = {
  {"style",    0, STYLE_COUNT - 1, STYLE_FLAP},
  {"auto",     0, 2, AUTO_OFF},        // automatischer Stilwechsel
  {"seconds",  0, 1, 0},
  {"weekday",  0, 1, 1},
  {"date",     0, 1, 1},
  {"seg16",    0, 1, 0},               // LED: 1 = 16 Segmente, 0 = 7
  {"dotr",     0, 255, 255},           // Punktmatrix, Primärfarbe: Leuchtpunkte, Standard Bernstein
  {"dotg",     0, 255, 166},
  {"dotb",     0, 255, 26},
  {"dot2r",   -1, 255, -1},           // ... Sekundärfarbe: Hintergrund; Rot = -1: automatisch
  {"dot2g",    0, 255, 0},
  {"dot2b",    0, 255, 0},
  {"h24",      0, 1, 1},
  {"zero",     0, 1, 1},               // führende Null bei der Stunde
  {"blink",    0, 1, 1},               // Doppelpunkt blinkt (nicht bei den Klappen)
  {"datefmt",  0, 4, DATE_AUTO},
  {"lang",     0, 1, 0},               // 0 Deutsch, 1 Englisch
  {"bright",   5, 100, 80},            // Display-Beleuchtung, %
  {"night",    0, 1, 0},               // Nachtabsenkung
  {"nfrom",    0, 1439, 22 * 60},      // ... von, Minuten seit Mitternacht
  {"nto",      0, 1439, 6 * 60},       // ... bis
  {"nbright",  0, 100, 10},            // ... Helligkeit, %; 0 = Display aus
  {"rot",      0, 1, 0},               // 1 = um 180° gedreht
  {"tz",       0, TZ_COUNT - 1, 0},
  // Eingeschaltete Stile für BOOT und den automatischen Wechsel, ein Bit je StyleId
  {"styles",   1, (1 << STYLE_COUNT) - 1, 1 << STYLE_FLAP | 1 << STYLE_NIXIE | 1 << STYLE_LCD},
  {"flip",     0, 1, 1},               // Klappen blättern durch die Zwischenwerte
  {"nixrun",   0, 1, 1},               // Nixie: zur vollen Stunde laufen alle Ziffern durch
  {"nfade",    0, 120, 30},            // Übergang der Nachtabsenkung, Minuten
  {"alarm",    0, 1, 0},               // Wecker
  {"altime",   0, 1439, 7 * 60},       // ... Uhrzeit, Minuten seit Mitternacht
  {"aldays",   0, 127, 127},           // ... Wochentage, Bit 0 = Montag; 0 = nur einmal
  {"timer",    1, 599, 10},            // Timer, Minuten
  {"pcbr",     0, 255, 0},             // Platine, Primärfarbe: Platine, Standard Blau
  {"pcbg",     0, 255, 90},
  {"pcbb",     0, 255, 220},
  {"pcb2r",   -1, 255, -1},           // ... Sekundärfarbe: Leuchten; Rot = -1: automatisch
  {"pcb2g",    0, 255, 0},
  {"pcb2b",    0, 255, 0},
  {"flapr",    0, 255, 20},            // Klappen, Primärfarbe: Klappen, Standard Schwarz
  {"flapg",    0, 255, 20},
  {"flapb",    0, 255, 22},
  {"flap2r",   -1, 255, -1},           // ... Sekundärfarbe: Schrift; Rot = -1: automatisch
  {"flap2g",    0, 255, 0},
  {"flap2b",    0, 255, 0},
};

struct Settings {
  int16_t v[PARAM_COUNT];
  Settings() { reset(); }
  void reset() { for (int i = 0; i < PARAM_COUNT; i++) v[i] = PARAMS[i].def; }
  void set(int i, long x) {
    v[i] = int16_t(x < PARAMS[i].min ? PARAMS[i].min : x > PARAMS[i].max ? PARAMS[i].max : x);
  }
  int operator[](int i) const { return v[i]; }
};

}  // namespace rc
