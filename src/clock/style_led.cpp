// Rote LED-Anzeige mit 7 oder 16 Segmenten, nach Fotos echter Module: mattschwarze Fronten stoßen
// aneinander, ausgeschaltete Segmente sind milchig grau, eingeschaltete leuchten gleichmäßig rot.
// Wochentag und Datum stehen in kleinen Segmentzeichen darüber.
#include <stdio.h>
#include <string.h>
#include "fonts.h"
#include "segment.h"

namespace rc {
namespace {

const Stop COLOR[6] = {{0, {0, 0, 0}}, {60, {52, 0, 3}}, {140, {140, 2, 7}}, {200, {226, 6, 12}}, {228, {255, 18, 20}}, {255, {255, 62, 48}}};
const Rgb  UNLIT = {74, 74, 80};

struct Letter { char c; uint16_t bits; };
const Letter LETTERS[] = {
  {'A', SA | SB | SC | SE | SF | SG}, {'D', SA | SB | SC | SD | SI | SL}, {'E', SA | SD | SE | SF | SG}, {'F', SA | SE | SF | SG1},
  {'H', SB | SC | SE | SF | SG}, {'I', SA | SD | SI | SL}, {'M', SB | SC | SE | SF | SH | SJ}, {'N', SB | SC | SE | SF | SH | SM},
  {'O', SA | SB | SC | SD | SE | SF}, {'P', SA | SB | SE | SF | SG}, {'R', SA | SB | SE | SF | SG | SM}, {'S', SA | SC | SD | SF | SG},
  {'T', SA | SI | SL}, {'U', SB | SC | SD | SE | SF}, {'W', SB | SC | SE | SF | SK | SM}, {'-', SG},
};

class LedStyle : public SegmentStyle {
protected:
  Layout layout(const Scene& s) const override { return s.count == 4 ? Layout(4, 72, 0, 24) : Layout(6, 46, 0, 15); }
  uint32_t fadeMs() const override { return 40; }
  bool covers() const override { return true; }
  const Stop* stops(int& n) const override { n = 6; return COLOR; }

  void prepare(const Scene& s) override {
    big_ = s.count == 4; sixteen_ = s.seg16; round_ = true;
    if (big_) shape_ = {s.line ? 45.f : 50.f, s.line ? 94.f : 108.f, sixteen_ ? 7.6f : s.line ? 9.6f : 10.8f, 1.7f, .9f};
    else      shape_ = {30, 64, sixteen_ ? 5.f : 6.6f, 1.3f, .9f};
    const float module = shape_.h + 2 * FRAME, gap = evenGap(module + TEXT_CAP, 2);
    cy_ = s.line ? H - gap - module / 2 : H / 2.f;
    textY_ = int(gap + .5f) - (TEXT_H - TEXT_CAP) / 2;
    slope_ = SLOPE; sep_ = s.sep;
    glow_.set(58, 2.2f, 24, 9);
  }

  float light(int, float d, float, float) const override {
    if (d > -.5f) return glow_.at(d) * (d < .5f ? .87f : 1);
    return 221 + 9 * clampf((-d - .5f) / 2, 0, 1);       // Diffusor: gleichmäßig hell bis an die Kante
  }

  void buildBase(Canvas& c, const Scene& s, const Layout& l) override {
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) c.px[y * W + x] = packDither(x, y, 13, 13, 14);
    const float hh = shape_.h / 2 + FRAME, top = cy_ - hh;
    for (int i = 0; i < l.count; i++) module(c, l.x[i], l.cellW, top, 2 * hh);
    for (int i = 0; i < l.count / 2 - 1; i++) {          // eigenes schmales Modul für den Doppelpunkt
      const int w = l.x[2] - l.x[1] - l.cellW;
      module(c, l.sepX[i] - w / 2, w, top, 2 * hh);
    }
    unlit(c, s, l, UNLIT, 1);
    const float r = big_ ? 3.9f : 2.5f;                  // Dezimalpunkt unten rechts, hier immer aus
    for (int i = 0; i < l.count; i++) c.disc(l.x[i] + l.cellW - r - (big_ ? 3.2f : 2.2f), cy_ + shape_.h / 2 - r, r, UNLIT, .85f);
  }

  void labels(const Scene& s) override {
    char t[24];
    const char* day = s.showDay && s.weekday >= 0 ? SHORT_DAYS[s.english][s.weekday] : "";
    snprintf(t, sizeof(t), "%s%s%s", day, day[0] && s.shortDate[0] ? " " : "", s.shortDate);
    if (strcmp(t, text_)) { memcpy(text_, t, sizeof(t)); buildText(); }
    if (t[0]) for (int i = 0; i < W * TEXT_H; i++) if (line_[i]) addLight(i % W, textY_ + i / W, line_[i]);
    if (s.ampm >= 0) addText(FONT_S, 5, s.line ? textY_ + TEXT_H / 2 - CAP_S_TOP - CAP_S / 2 : 1, s.ampm ? "PM" : "AM", 205);
  }

private:
  static constexpr int TEXT_H = 38, TEXT_CAP = 25, FRAME = 12;   // Zeile samt Leuchthof, Zeichenhöhe, Rand der Module
  static constexpr float SLOPE = .14f;
  int textY_ = 0;

  // Front mit feiner Lichtkante oben, Fuge zum Nachbarn und der grauen Gehäusekante darunter
  static void module(Canvas& c, int x, int w, float y, float h) {
    const int top = int(y + .5f), bottom = int(y + h + .5f);
    c.fill(x, top, w, bottom - top - 4, {6, 6, 8});
    c.fill(x, top, w, 1, {42, 42, 46});
    c.fill(x, top, 1, bottom - top, {30, 30, 33});
    c.fill(x + 1, bottom - 4, w - 1, 1, {118, 119, 118});
    c.fill(x + 1, bottom - 3, w - 1, 3, {84, 85, 84});
  }

  uint16_t bits(char ch) const {
    if (ch >= '0' && ch <= '9') return (sixteen_ ? DIGITS16 : DIGITS7)[ch - '0'];
    for (const Letter& l : LETTERS) if (l.c == ch) return l.bits;
    return 0;
  }
  static int advance(char ch) { return ch == '.' ? 8 : ch == ' ' ? 13 : ch == '/' ? 19 : 22; }

  // Die Zeile ändert sich nur einmal am Tag, deshalb als fertige Maske aufheben
  void buildText() {
    const SegmentShape small = {14, 25, 2.5f, .8f, .8f};
    memset(line_, 0, sizeof(line_));
    int w = 0;
    for (const char* p = text_; *p; p++) w += advance(*p);
    float cx = (W - w) / 2.f;
    for (const char* p = text_; *p; cx += advance(*p++)) {
      const float mid = cx + advance(*p) / 2.f;
      const uint16_t b = bits(*p);
      if (!b && *p != '.' && *p != '/') continue;
      for (int y = 0; y < TEXT_H; y++)
        for (int x = int(mid) - 18; x < mid + 18; x++) {
          if (x < 0 || x >= W) continue;
          const float dy = y + .5f - TEXT_H / 2.f, dx = x + .5f - mid + dy * SLOPE;
          const float d = *p == '.' ? hypotf(dx, dy - 11) - 1.9f : *p == '/' ? segmentDistance(dx, dy, -4, 11, 4, -11) - 1.2f : small.distance(b, dx, dy, sixteen_ || *p > '9');
          const int v = line_[y * W + x] + int(d < .5f ? 225 * clampf(.5f - d, 0, 1) + 60 * clampf(.5f + d, 0, 1) : 60 * expf(-d / 2.4f));
          line_[y * W + x] = uint8_t(v > 238 ? 238 : v < 3 ? 0 : v);
        }
    }
  }

  char    text_[24] = "";
  uint8_t line_[W * TEXT_H] = {};
};

}  // namespace

Style* makeLed() { return new LedStyle(); }

}  // namespace rc
