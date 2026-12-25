// Gemeinsame Schnittstelle aller Anzeigestile. Ein neuer Stil braucht nur eine Klasse, die
// draw() umsetzt, und einen Eintrag in makeStyle() (clock.cpp) sowie in STYLE_NAMES.
#pragma once
#include "canvas.h"

namespace rc {

constexpr int8_t BLANK = -1, DASH = 10;   // DASH: Uhrzeit noch unbekannt

struct Scene {                 // was gerade anzuzeigen ist, ohne jede Gestaltung
  uint8_t count = 4;           // 4 Ziffern (Uhrzeit) oder 6 (mit Sekunden, Datum)
  int8_t  digit[6] = {};
  char    sep = ':';           // : . / -
  bool    sepOn = true;        // blinkender Doppelpunkt
  int8_t  ampm = -1;           // -1 = 24 Stunden, 0 AM, 1 PM
  int8_t  weekday = -1;        // 0 = Montag, -1 unbekannt
  uint8_t color = 0;
  bool    english = false;
  char    caption[40] = "";    // Wochentag oder ausgeschriebenes Datum, leer bei der Uhrzeit
};

// Gilt der gebaute Untergrund noch, oder hat sich etwas Unbewegtes geändert?
inline bool sameBase(const Scene& a, const Scene& b) {
  if (a.count != b.count || a.sep != b.sep || a.color != b.color || a.english != b.english || (a.ampm < 0) != (b.ampm < 0)) return false;
  for (int i = 0; i < int(sizeof(a.caption)); i++) {
    if (a.caption[i] != b.caption[i]) return false;
    if (!a.caption[i]) break;
  }
  return true;
}

struct Layout {                // Lage der Ziffern, paarweise mit Trennzeichen dazwischen
  int count, cellW;
  int x[6], sepX[2];           // linke Kante der Ziffern, Mitte der Trennzeichen
  Layout(int n, int w, int gap, int sepW) : count(n), cellW(w) {
    const int pairs = n / 2, total = n * w + pairs * gap + (pairs - 1) * sepW;
    int at = (W - total) / 2;
    for (int i = 0; i < n; i++) {
      x[i] = at;
      at += w;
      if (i % 2 == 0) at += gap;
      else if (i + 1 < n) { sepX[i / 2] = at + sepW / 2; at += sepW; }
    }
  }
};

class Style {
public:
  virtual ~Style() {}
  // Zeichnet den aktuellen Stand. full: alles neu, sonst genügt, was sich geändert hat.
  // Rückgabe: true, wenn sich das Bild geändert hat.
  virtual bool draw(Canvas& c, const Scene& s, uint32_t now, bool full) = 0;
  virtual bool ok() const { return true; }   // false: zu wenig Speicher
};

Style* makeFlap();
Style* makeNixie();
Style* makeVfd();

}  // namespace rc
