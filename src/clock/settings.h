// Einstellungen der Uhr. Diese Tabelle gilt für Firmware, Einstellungsseite und Demo;
// Grenzen und Standardwerte stehen nur hier. Neue Einträge hinten anfügen ist nicht nötig,
// gespeichert wird unter dem Schlüssel.
#pragma once
#include <stdint.h>

namespace rc {

enum Param : uint8_t {
  P_STYLE, P_AUTO, P_VIEW, P_COL_FLAP, P_COL_NIXIE, P_COL_VFD,
  P_H24, P_ZERO, P_BLINK, P_DATEFMT, P_LANG,
  P_BRIGHT, P_NIGHT, P_NFROM, P_NTO, P_NBRIGHT, P_ROT, P_TZ, PARAM_COUNT
};

enum StyleId : uint8_t { STYLE_FLAP, STYLE_NIXIE, STYLE_VFD, STYLE_COUNT };
enum View    : uint8_t { VIEW_TIME, VIEW_SECONDS, VIEW_DATE, VIEW_COUNT };
enum Auto    : uint8_t { AUTO_OFF, AUTO_HOURLY, AUTO_DAILY };
enum DateFmt : uint8_t { DATE_AUTO, DATE_DMY_DOT, DATE_DMY_SLASH, DATE_MDY, DATE_ISO };

constexpr int TZ_COUNT = 24;   // Tabelle: src/timezones.h (prüft die Anzahl selbst)
constexpr int COLORS   = 4;    // Farben je Stil

struct ParamInfo { const char* key; int16_t min, max, def; };   // key: höchstens 15 Zeichen (NVS)

static const ParamInfo PARAMS[PARAM_COUNT] = {
  {"style",    0, STYLE_COUNT - 1, STYLE_FLAP},
  {"auto",     0, 2, AUTO_OFF},        // automatischer Stilwechsel
  {"view",     0, VIEW_COUNT - 1, VIEW_TIME},
  {"colflap",  0, COLORS - 1, 0},      // schwarz, weiß, blau, gelbe Ziffern
  {"colnixie", 0, COLORS - 1, 0},      // orange, bernstein, blau, grün
  {"colvfd",   0, COLORS - 1, 0},      // blaugrün, grün, blau, bernstein
  {"h24",      0, 1, 1},
  {"zero",     0, 1, 1},               // führende Null bei der Stunde
  {"blink",    0, 1, 1},               // Doppelpunkt blinkt (nicht bei den Klappen)
  {"datefmt",  0, 4, DATE_AUTO},
  {"lang",     0, 1, 0},               // 0 Deutsch, 1 Englisch
  {"bright",   5, 100, 80},            // Display-Beleuchtung, %
  {"night",    0, 1, 0},               // Nachtabsenkung
  {"nfrom",    0, 1439, 22 * 60},      // ... von, Minuten seit Mitternacht
  {"nto",      0, 1439, 6 * 60},       // ... bis
  {"nbright",  1, 100, 10},            // ... Helligkeit, %
  {"rot",      0, 1, 0},               // 1 = um 180° gedreht
  {"tz",       0, TZ_COUNT - 1, 0},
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
