// Rote LED-Anzeige mit 7 oder 16 Segmenten, nach Fotos echter Module: schwarzer Grund,
// ausgeschaltete Segmente milchig grau, eingeschaltete gleichmäßig rot. Das Datum steht in
// kleinen Ziffern darüber, ohne Wochentag (Buchstaben kann eine 7-Segment-Anzeige nicht). AM und PM
// sind wie beim Radiowecker zwei beschriftete Lämpchen.
#include <stdio.h>
#include <string.h>
#include "fonts.h"
#include "segment.h"

namespace rc {
namespace {

const Stop COLOR[6] = {{0, {0, 0, 0}}, {60, {52, 0, 3}}, {140, {140, 2, 7}}, {200, {226, 6, 12}}, {228, {255, 18, 20}}, {255, {255, 62, 48}}};
const Rgb  UNLIT = {74, 74, 80};

class LedStyle : public SegmentStyle {
protected:
  Layout layout(const Scene& s) const override { return s.count == 4 ? Layout(4, 72, 0, 24) : Layout(6, 46, 0, 15); }
  uint32_t fadeMs() const override { return 40; }
  bool covers() const override { return true; }
  const Stop* stops(int& n) const override { n = 6; return COLOR; }

  void prepare(const Scene& s) override {
    big_ = s.count == 4; sixteen_ = s.seg16; round_ = true;
    if (big_) shape_ = {s.line ? 48.f : 52.f, s.line ? 102.f : 114.f, sixteen_ ? 7.8f : s.line ? 10.4f : 11.4f, 1.7f, .9f};
    else      shape_ = {31, 68, sixteen_ ? 5.f : 6.8f, 1.3f, .9f};
    const float gap = evenGap(shape_.h + TEXT_CAP, 2);
    cy_ = s.line ? H - gap - shape_.h / 2 : H / 2.f;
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
      for (int x = 0; x < W; x++) c.px[y * W + x] = packDither(x, y, 7, 7, 9);
    unlit(c, s, l, UNLIT, 1);
    const float r = big_ ? 3.9f : 2.5f;                  // Dezimalpunkt unten rechts, hier immer aus
    for (int i = 0; i < l.count; i++) c.disc(l.x[i] + l.cellW - r - (big_ ? 3.2f : 2.2f), cy_ + shape_.h / 2 - r, r, UNLIT, .85f);
    if (s.ampm >= 0) for (int k = 0; k < 2; k++) {
      c.disc(ampmX(c, s, k), ampmY(s, k), LAMP, UNLIT, .8f);
      c.text(FONT_S, int(ampmX(c, s, k)) + 6, int(ampmY(s, k)) - CAP_S_TOP - CAP_S / 2, k ? "PM" : "AM", UNLIT);
    }
    updateText(s);
    if (text_[0]) for (int i = 0; i < W * TEXT_H; i++) if (off_[i]) c.blend(i % W, textY_ + i / W, UNLIT, off_[i] / 255.f * .42f);   // gedämpft, sonst ist die kleine Schrift schwer zu lesen
  }

  void labels(const Scene& s) override {
    updateText(s);
    if (text_[0]) for (int i = 0; i < W * TEXT_H; i++) if (line_[i]) addLight(i % W, textY_ + i / W, line_[i]);
    if (s.ampm < 0) return;
    const Canvas c(nullptr);
    const float x = ampmX(c, s, s.ampm), y = ampmY(s, s.ampm);
    for (int j = -8; j <= 8; j++)
      for (int i = -8; i <= 8; i++) {
        const int px = int(x) + i, py = int(y) + j;
        if (px >= 0 && py >= 0 && px < W && py < H) addLight(px, py, int(light(SEP, hypotf(px + .5f - x, py + .5f - y) - LAMP, 0, 0)));
      }
    addText(FONT_S, int(x) + 6, int(y) - CAP_S_TOP - CAP_S / 2, s.ampm ? "PM" : "AM", 190);
  }

private:
  static constexpr int TEXT_H = 38, TEXT_CAP = 26;   // Zeile samt Leuchthof, Zeichenhöhe
  static constexpr float SLOPE = .14f, LAMP = 2.9f;             // Neigung, Radius der Lämpchen
  int textY_ = 0;

  static constexpr int AMPM_W = 30, AMPM_GAP = 14;               // Lämpchen samt Beschriftung, Abstand zum Datum
  static int textWidth(const char* t) {
    int w = 0;
    for (; *t; t++) w += advance(*t);
    return w;
  }
  // Mit Datum untereinander links daneben, beides zusammen mittig; sonst nebeneinander über der Uhrzeit
  static float ampmX(const Canvas& c, const Scene& s, int k) {
    if (s.line) return (W - textWidth(s.date) - AMPM_W - AMPM_GAP) / 2.f + LAMP;
    const int w = 6 + c.textWidth(FONT_S, "PM"), gap = 18;
    return W / 2.f + (k ? gap / 2.f + LAMP : -gap / 2.f - w);
  }
  float ampmY(const Scene& s, int k) const { return s.line ? textY_ + TEXT_H / 2.f + (k ? 8 : -8) : (cy_ - shape_.h / 2) / 2; }

  uint16_t bits(char ch) const { return ch >= '0' && ch <= '9' ? (sixteen_ ? DIGITS16 : DIGITS7)[ch - '0'] : ch == '-' ? SG : 0; }
  static int advance(char ch) { return ch == '.' ? 8 : ch == '/' ? 19 : 22; }

  // Die Zeile ändert sich nur einmal am Tag, deshalb als fertige Maske aufheben
  void updateText(const Scene& s) {
    const int shift = s.ampm < 0 ? 0 : (AMPM_W + AMPM_GAP) / 2;
    if (!strcmp(s.date, text_) && textSixteen_ == sixteen_ && shift_ == shift) return;
    shift_ = shift;
    snprintf(text_, sizeof(text_), "%s", s.date);
    textSixteen_ = sixteen_;
    buildText();
  }

  void buildText() {
    const SegmentShape small = {14.5f, 26, 3, .9f, .8f};
    memset(line_, 0, sizeof(line_));
    memset(off_, 0, sizeof(off_));
    float cx = (W - textWidth(text_)) / 2.f + shift_;
    for (const char* p = text_; *p; cx += advance(*p++)) {
      const float mid = cx + advance(*p) / 2.f;
      const uint16_t b = bits(*p);
      if (!b && *p != '.' && *p != '/') continue;
      for (int y = 0; y < TEXT_H; y++)
        for (int x = int(mid) - 18; x < mid + 18; x++) {
          if (x < 0 || x >= W) continue;
          const float dy = y + .5f - TEXT_H / 2.f, dx = x + .5f - mid + dy * SLOPE;
          const float d = *p == '.' ? hypotf(dx, dy - 11.2f) - 1.9f : *p == '/' ? segmentDistance(dx, dy, -4, 11, 4, -11) - 1.2f : small.distance(b, dx, dy, sixteen_);
          if (b) {
            const int o = int(255 * clampf(.5f - small.distance(sixteen_ ? SIXTEEN : SEVEN, dx, dy, sixteen_), 0, 1));
            if (o > off_[y * W + x]) off_[y * W + x] = uint8_t(o);
          }
          const int v = line_[y * W + x] + int(d < .5f ? 226 * clampf(.5f - d, 0, 1) + 40 * clampf(.5f + d, 0, 1) : 40 * expf(-d / 2));
          line_[y * W + x] = uint8_t(v > 230 ? 230 : v < 3 ? 0 : v);
        }
    }
  }

  char    text_[12] = "";
  bool    textSixteen_ = false;
  int     shift_ = 0;                                  // Datum rückt für AM/PM nach rechts
  uint8_t line_[W * TEXT_H] = {}, off_[W * TEXT_H] = {};   // leuchtende und alle Segmente der Zeile
};

}  // namespace

Style* makeLed() { return new LedStyle(); }

}  // namespace rc
