// Gemeinsame Schnittstelle aller Anzeigestile. Ein neuer Stil braucht nur eine Klasse, die
// draw() umsetzt, und einen Eintrag in makeStyle() und STYLE_ORDER (clock.cpp).
#pragma once
#include <string.h>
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
  bool    showDay = false;     // Wochentag gewünscht (auch wenn er noch unbekannt ist)
  bool    seg16 = false;       // LED: 16 statt 7 Segmente
  Rgb     primary = {0, 0, 0}, secondary = {0, 0, 0};   // Klappen, Punktmatrix, Platine
  bool    autoSecond = true;   // Sekundärfarbe sucht der Stil selbst aus
  bool    showDate = false;    // Datum gewünscht
  bool    line = false;        // Platz für die Zeile mit Wochentag und Datum
  bool    english = false;
  char    caption[40] = "";    // Wochentag und Datum ausgeschrieben, z. B. "Freitag, 25. Dezember"
  char    date[12] = "";       // Datum in Ziffern, leer = nicht anzeigen
  char    shortDate[10] = "";  // ... mit zweistelligem Jahr
  char    label[8] = "";       // statt Wochentag und Datum: "TIMER"
  int8_t  month = -1, day = -1;    // 0 = Januar; -1 = nicht anzeigen
  bool    monthFirst = false;  // December 25 statt 25 December
  bool    flip = true;         // Klappen blättern durch die Zwischenwerte
  int8_t  hour = -1, minute = 0;   // für die Wortuhr, -1 = unbekannt
  int16_t tick = -1;           // Platine: 40 Schritte je Sekunde, 0 bis 2399; -1 = Uhrzeit unbekannt
  int16_t spin = 0;            // Stromzähler: Stellung der Scheibe, 1200 = eine Umdrehung je Minute
  bool    run = false;         // Ziffernlauf: schnell überblenden
};

// Gleiche Größe und Lage der Ziffern?
inline bool sameGeometry(const Scene& a, const Scene& b) {
  return a.count == b.count && a.line == b.line && a.seg16 == b.seg16 &&
         a.showDay == b.showDay && a.showDate == b.showDate;
}

// Gilt der gebaute Untergrund noch, oder hat sich etwas Unbewegtes geändert?
inline bool sameBase(const Scene& a, const Scene& b) {
  if (!sameGeometry(a, b) || a.sep != b.sep || a.english != b.english || (a.ampm < 0) != (b.ampm < 0)) return false;
  return !strcmp(a.caption, b.caption);
}

// Ausgeschrieben, [0] deutsch, [1] englisch
extern const char* const DAYS[2][7];
extern const char* const MONTHS[2][12];
// Wochentage kurz, 0 = Montag, [0] deutsch, [1] englisch
extern const char* const SHORT_DAYS[2][7];

inline bool sameColors(const Scene& a, const Scene& b) {
  auto same = [](Rgb p, Rgb q) { return p.r == q.r && p.g == q.g && p.b == q.b; };
  return same(a.primary, b.primary) && same(a.secondary, b.secondary) && a.autoSecond == b.autoSecond;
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

// Gleiche Abstände oben, zwischen den Zeilen und unten: Höhe aller Zeilen zusammen, Anzahl
inline float evenGap(float heights, int rows) { return (H - heights) / (rows + 1); }
// Großbuchstaben in FONT_M und FONT_S: Abstand von der Textoberkante und Höhe
constexpr int CAP_M_TOP = 7, CAP_M = 18, CAP_S_TOP = 5, CAP_S = 12;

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
Style* makeLed();
Style* makeLcd();
Style* makeMatrix();
Style* makeWords();
Style* makeMeter();
Style* makePcb();

}  // namespace rc
