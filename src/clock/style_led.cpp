// Rote LED-Anzeige mit 7 oder 16 Segmenten: Ziffernmodule mit schwarzer Front, milchige Segmente,
// in denen der Leuchtkern etwas heller durchscheint. Wochentag und Datum in kleinen 16-Segment-Zeichen.
#include <stdio.h>
#include <string.h>
#include "fonts.h"
#include "segment.h"

namespace rc {
namespace {

const Stop COLOR[6] = {{0, {0, 0, 0}}, {60, {50, 0, 1}}, {140, {140, 4, 4}}, {200, {220, 12, 9}}, {228, {252, 32, 20}}, {255, {255, 96, 66}}};

struct Letter { char c; uint16_t bits; };
const Letter LETTERS[] = {
  {'A', SA | SB | SC | SE | SF | SG}, {'D', SA | SB | SC | SD | SI | SL}, {'E', SA | SD | SE | SF | SG}, {'F', SA | SE | SF | SG1},
  {'H', SB | SC | SE | SF | SG}, {'I', SA | SD | SI | SL}, {'M', SB | SC | SE | SF | SH | SJ}, {'N', SB | SC | SE | SF | SH | SM},
  {'O', SA | SB | SC | SD | SE | SF}, {'P', SA | SB | SE | SF | SG}, {'R', SA | SB | SE | SF | SG | SM}, {'S', SA | SC | SD | SF | SG},
  {'T', SA | SI | SL}, {'U', SB | SC | SD | SE | SF}, {'W', SB | SC | SE | SF | SK | SM}, {'-', SG},
};

class LedStyle : public SegmentStyle {
protected:
  Layout layout(const Scene& s) const override { return s.count == 4 ? Layout(4, 68, 4, 28) : Layout(6, 45, 2, 19); }
  uint32_t fadeMs() const override { return 40; }
  const Stop* stops(int& n) const override { n = 6; return COLOR; }

  void prepare(const Scene& s) override {
    big_ = s.count == 4; sixteen_ = s.seg16; round_ = true;
    if (big_) shape_ = {53, s.line ? 100.f : 116.f, sixteen_ ? 8.2f : 12.5f, sixteen_ ? 1.7f : 1.9f};
    else      shape_ = {34, 66, sixteen_ ? 5.f : 7.8f, 1.3f};
    const float module = shape_.h + 2 * FRAME, gap = evenGap(module + TEXT_CAP, 2);
    cy_ = s.line ? H - gap - module / 2 : H / 2.f;
    textY_ = int(gap + .5f) - (TEXT_H - TEXT_CAP) / 2;
    slope_ = .09f; sep_ = s.sep;
    if (sixteen_) glow_.set(70, 2.6f, 34, 11);
    else glow_.set(92, 2.2f, 30, 10);                    // etwas Licht dringt in die Fugen
  }

  // Hinter jedem der 7 Segmente sitzt ein einzelner Leuchtpunkt: in der Mitte am hellsten, zu den
  // Enden hin schwächer. Rückgabe 0 (Ende) bis 1 (Mitte) für das Segment, in dem der Punkt liegt.
  float spot(int m, float x, float y) const {
    static const uint16_t PART[7] = {SA, SB, SC, SD, SE, SF, SG};
    static const int8_t PX[7] = {0, 1, 1, 0, -1, -1, 0}, PY[7] = {-2, -1, 1, 2, 1, -1, 0};
    for (int i = 0; i < 7; i++) {
      if (!(DIGITS7[m] & PART[i]) || shape_.distance(PART[i], x, y, false) > .5f) continue;
      const float s = PX[i] ? (y - PY[i] * shape_.h / 4) / (shape_.h / 4) : x / (shape_.w / 2);
      return clampf(1 - s * s * 1.1f, 0, 1);
    }
    return 0;
  }

  float light(int m, float d, float x, float y) const override {
    if (!sixteen_ && m != SEP && d < .5f) {
      const float edge = clampf(.5f - d, 0, 1), soft = clampf(-d / 2.5f, 0, 1);       // Kante, leicht dunklerer Rand
      return glow_.at(1) * (1 - edge) + (192 + 18 * soft + 27 * spot(m, slant(x, y), y - cy_)) * edge;
    }
    if (d > -.5f) return glow_.at(d) * (d < .5f ? .82f : 1);
    return 208 + 47 * clampf((-d - .5f) / (shape_.t * .42f), 0, 1);             // Leuchtkern in der Mitte des Segments
  }

  void buildBase(Canvas& c, const Scene& s, const Layout& l) override {
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) c.px[y * W + x] = packDither(x, y, 10, 4, 5);
    const float hh = shape_.h / 2 + FRAME;
    for (int i = 0; i < l.count; i++) {                  // Front der Module, oben mit feiner Lichtkante
      c.roundRect(l.x[i], cy_ - hh, l.cellW, 2 * hh, 3, {34, 25, 27}, {17, 10, 12});
      c.roundRect(l.x[i] + 1.f, cy_ - hh + 1, l.cellW - 2, 2 * hh - 2, 2.5f, {21, 13, 15}, {15, 8, 10});
    }
    unlit(c, s, l, {62, 27, 28}, .85f);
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
  static constexpr int TEXT_H = 38, TEXT_CAP = 25, FRAME = 9;   // Zeile samt Leuchthof, Zeichenhöhe, Rand der Module
  int textY_ = 0;

  uint16_t bits(char ch) const {
    if (ch >= '0' && ch <= '9') return (sixteen_ ? DIGITS16 : DIGITS7)[ch - '0'];
    for (const Letter& l : LETTERS) if (l.c == ch) return l.bits;
    return 0;
  }
  static int advance(char ch) { return ch == '.' ? 8 : ch == ' ' ? 13 : ch == '/' ? 19 : 22; }

  // Die Zeile ändert sich nur einmal am Tag, deshalb als fertige Maske aufheben
  void buildText() {
    const SegmentShape small = {15, 25, 2.5f, .8f};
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
          const float dy = y + .5f - TEXT_H / 2.f, dx = x + .5f - mid + dy * .09f;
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
