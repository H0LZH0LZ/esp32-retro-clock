// Kleine Zeile mit Wochentag und Datum in der Technik des jeweiligen Stils: Segmentzeichen für LED,
// VFD und LCD, glühende Drähte für Nixie. Sie ändert sich nur einmal am Tag und liegt deshalb als
// fertige Maske bereit.
#pragma once
#include <stdio.h>
#include "segment.h"

namespace rc {

struct LineLook {
  float height, stroke, slope;               // Zeichenhöhe, Strichstärke, Neigung
  int   peak;                                // Helligkeit 0..255
  float halo, haloLen;                       // Leuchthof: Stärke, Reichweite
};

// "FR 25.12.26"; full: Jahr mit vier Stellen
inline void lineText(char* out, size_t size, const Scene& s, bool full) {
  const char *day = s.showDay && s.weekday >= 0 ? SHORT_DAYS[s.english][s.weekday] : "", *date = full ? s.date : s.shortDate;
  snprintf(out, size, "%s%s%s", day, day[0] && date[0] ? " " : "", date);
}

class TextLine {
public:
  static constexpr int ROWS = 38;            // Höhe der Maske, das Zeichen steht in der Mitte

  virtual ~TextLine() {}
  uint8_t lit(int i) const { return lit_[i]; }   // leuchtet
  uint8_t all(int i) const { return all_[i]; }   // alle Segmente, auch die ausgeschalteten

  int width(const char* t) const {
    int w = 0;
    for (; *t; t++) w += advance(*t);
    return w;
  }

  // shift: Versatz aus der Mitte. Rechnet nur, wenn sich etwas geändert hat.
  void set(const char* text, const LineLook& look, bool sixteen, int shift) {
    if (!strcmp(text, text_) && look.height == look_.height && sixteen == sixteen_ && shift == shift_) return;
    snprintf(text_, sizeof(text_), "%s", text);
    look_ = look; sixteen_ = sixteen; shift_ = shift;
    memset(lit_, 0, sizeof(lit_));
    memset(all_, 0, sizeof(all_));
    float cx = (W - width(text_)) / 2.f + shift;
    for (const char* p = text_; *p; cx += advance(*p++)) if (*p != ' ') draw(*p, cx + advance(*p) / 2.f);
  }

protected:
  virtual int   advance(char c) const = 0;
  virtual void  begin(char c) { (void)c; }                              // Zeichen vorbereiten
  virtual float distance(char c, float x, float y) const = 0;           // Abstand zum Rand des leuchtenden Zeichens
  virtual float outline(char c, float x, float y) const { (void)c; (void)x; (void)y; return 1e3f; }   // ... aller Segmente
  float scale() const { return look_.height / 26; }

  LineLook look_ = {};
  bool     sixteen_ = false;

private:
  void draw(char c, float mid) {
    begin(c);
    for (int y = 0; y < ROWS; y++)
      for (int x = int(mid) - 18; x < mid + 18; x++) {
        if (x < 0 || x >= W) continue;
        const float dy = y + .5f - ROWS / 2.f, dx = x + .5f - mid + dy * look_.slope;
        uint8_t &a = lit_[y * W + x], &b = all_[y * W + x];
        const int o = int(255 * clampf(.5f - outline(c, dx, dy), 0, 1));
        if (o > b) b = uint8_t(o);
        a = add(a, distance(c, dx, dy));
      }
  }
  uint8_t add(int v, float d) const {
    const float cover = clampf(.5f - d, 0, 1);
    v += int(look_.peak * cover + look_.halo * expf(-(d > 0 ? d : 0) / look_.haloLen) * (1 - cover));
    return uint8_t(v > look_.peak ? look_.peak : v < 3 ? 0 : v);
  }

  char    text_[24] = "";
  int     shift_ = 0;
  uint8_t lit_[W * ROWS] = {}, all_[W * ROWS] = {};
};

// Ziffern mit 7 (oder 16) Segmenten, Buchstaben immer mit 16
class SegmentLine : public TextLine {
protected:
  int advance(char c) const override { return int(scale() * (c == '.' ? 8 : c == ' ' ? 13 : c == '/' ? 19 : 22) + .5f); }

  void begin(char c) override {
    static const struct { char c; uint16_t bits; } LETTERS[] = {
      {'A', SA | SB | SC | SE | SF | SG}, {'D', SA | SB | SC | SD | SI | SL}, {'E', SA | SD | SE | SF | SG}, {'F', SA | SE | SF | SG},
      {'H', SB | SC | SE | SF | SG}, {'I', SA | SD | SI | SL}, {'M', SB | SC | SE | SF | SH | SJ}, {'N', SB | SC | SE | SF | SH | SM},
      {'O', SA | SB | SC | SD | SE | SF}, {'R', SA | SB | SE | SF | SG | SM}, {'S', SA | SC | SD | SF | SG},
      {'T', SA | SI | SL}, {'U', SB | SC | SD | SE | SF}, {'W', SB | SC | SE | SF | SK | SM}, {'-', SG},
    };
    const float k = scale();
    shape_ = {14.5f * k, look_.height, look_.stroke, .9f * k, .8f};
    digit_ = c >= '0' && c <= '9';
    split_ = sixteen_ || !digit_;
    bits_ = digit_ ? (sixteen_ ? DIGITS16 : DIGITS7)[c - '0'] : 0;
    for (const auto& l : LETTERS) if (l.c == c) bits_ = l.bits;
  }

  float distance(char c, float x, float y) const override {
    const float k = scale();
    if (c == '.') return hypotf(x, y - 11.2f * k) - 1.9f * k;
    if (c == '/') return segmentDistance(x, y, -4 * k, 11 * k, 4 * k, -11 * k) - 1.2f * k;
    return shape_.distance(bits_, x, y, split_);
  }
  // Bei Buchstaben ohne die inneren Segmente, sonst sind sie unlesbar
  float outline(char, float x, float y) const override {
    return bits_ ? shape_.distance(sixteen_ && digit_ ? SIXTEEN : SEVEN, x, y, split_) : 1e3f;
  }

private:
  SegmentShape shape_ = {};
  uint16_t     bits_ = 0;
  bool         digit_ = false, split_ = false;
};

}  // namespace rc
