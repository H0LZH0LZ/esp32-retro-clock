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
  const char *day = s.label[0] ? s.label : s.showDay && s.weekday >= 0 ? SHORT_DAYS[s.english][s.weekday] : "", *date = full ? s.date : s.shortDate;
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

// Ziffern mit 7 (oder 16) Segmenten. Buchstaben sind freier gezeichnet als im Original: Querstriche
// durchgehend und Schrägen in voller Strichstärke, sonst wären sie in dieser Größe schlecht lesbar.
class SegmentLine : public TextLine {
protected:
  int advance(char c) const override { return int(scale() * (c == '.' ? 8 : c == ' ' ? 13 : c == '/' ? 19 : 22) + .5f); }

  void begin(char c) override {
    // Schrägen von der Mitte aus: 1 nach oben links, 2 oben rechts, 4 unten rechts, 8 unten links.
    // 16: durchgehender Strich in der Mitte, 32: Bogen des D
    static const struct { char c; uint16_t bits; uint8_t slants; } LETTERS[] = {
      {'A', SA | SB | SC | SE | SF | SG, 0}, {'D', 0, 32}, {'E', SA | SD | SE | SF | SG, 0},
      {'F', SA | SE | SF | SG, 0}, {'H', SB | SC | SE | SF | SG, 0}, {'I', SA | SD, 16}, {'M', SB | SC | SE | SF, 1 | 2},
      {'N', SB | SC | SE | SF, 1 | 4}, {'O', SA | SB | SC | SD | SE | SF, 0}, {'R', SA | SB | SE | SF | SG, 4},
      {'S', SA | SC | SD | SF | SG, 0}, {'T', SA, 16}, {'U', SB | SC | SD | SE | SF, 0}, {'W', SB | SC | SE | SF, 4 | 8},
      {'-', SG, 0},
    };
    const float k = scale();
    shape_ = {14.5f * k, look_.height, look_.stroke, .9f * k, .8f};
    digit_ = c >= '0' && c <= '9';
    split_ = sixteen_ && digit_;
    slants_ = 0;
    bits_ = digit_ ? (sixteen_ ? DIGITS16 : DIGITS7)[c - '0'] : 0;
    for (const auto& l : LETTERS) if (l.c == c) { bits_ = l.bits; slants_ = l.slants; }
  }

  float distance(char c, float x, float y) const override {
    const float k = scale();
    if (c == '.') return hypotf(x, y - 11.2f * k) - 1.9f * k;
    if (c == '/') return segmentDistance(x, y, -4 * k, 11 * k, 4 * k, -11 * k) - 1.2f * k;
    float d = shape_.distance(bits_, x, y, split_);
    if (slants_ >= 16) { const float e = extra(x, y) - look_.stroke * .5f; return e < d ? e : d; }
    for (int i = 0; i < 4; i++) {
      if (!(slants_ >> i & 1)) continue;
      const float sx = i == 0 || i == 3 ? -1 : 1, sy = i < 2 ? -1 : 1;
      const float e = segmentDistance(x, y, 0, sy * look_.stroke * .3f, sx * (shape_.w / 2 - look_.stroke * .55f), sy * (shape_.h / 2 - look_.stroke * .6f)) - look_.stroke * .5f;
      if (e < d) d = e;
    }
    return d;
  }
  // Bei Buchstaben ohne die inneren Segmente, sonst sind sie unlesbar
  float outline(char, float x, float y) const override {
    return bits_ || slants_ ? shape_.distance(sixteen_ && digit_ ? SIXTEEN : SEVEN, x, y, split_) : 1e3f;
  }

private:
  float extra(float x, float y) const {      // Abstand zur Strichmitte
    const float a = (shape_.w - look_.stroke) / 2, b = (shape_.h - look_.stroke) / 2;
    if (slants_ & 16) return segmentDistance(x, y, 0, -b, 0, b);
    const float px[7] = {-a, a * .3f, a, a, a * .3f, -a, -a}, py[7] = {-b, -b, -b * .55f, b * .55f, b, b, -b};
    float d = 1e3f;
    for (int i = 0; i < 6; i++) { const float e = segmentDistance(x, y, px[i], py[i], px[i + 1], py[i + 1]); if (e < d) d = e; }
    return d;
  }

  SegmentShape shape_ = {};
  uint16_t     bits_ = 0;
  uint8_t      slants_ = 0;
  bool         digit_ = false, split_ = false;
};

}  // namespace rc
