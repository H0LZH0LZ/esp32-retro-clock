// Rote LED-Anzeige mit 7 oder 16 Segmenten, nach Fotos echter Module: schwarzer Grund,
// ausgeschaltete Segmente milchig grau, eingeschaltete gleichmäßig rot. Das Datum steht in
// kleinen Ziffern darüber, ohne Wochentag (Buchstaben kann eine 7-Segment-Anzeige nicht). AM und PM
// sind wie beim Radiowecker zwei beschriftete Lämpchen.
#include "fonts.h"
#include "line.h"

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
    textY_ = int(gap + .5f) - (TextLine::ROWS - TEXT_CAP) / 2;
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
    updateText(s);                                       // zuerst: AM/PM richtet sich nach der Breite des Datums
    if (s.ampm >= 0) for (int k = 0; k < 2; k++) {
      c.disc(ampmX(c, s, k), ampmY(s, k), LAMP, UNLIT, .8f);
      c.text(FONT_S, int(ampmX(c, s, k)) + 6, int(ampmY(s, k)) - CAP_S_TOP - CAP_S / 2, k ? "PM" : "AM", UNLIT);
    }
    for (int i = 0; i < W * TextLine::ROWS; i++) if (line_.all(i)) c.blend(i % W, textY_ + i / W, UNLIT, line_.all(i) / 255.f * .42f);   // gedämpft, sonst ist die kleine Schrift schwer zu lesen
  }

  void labels(const Scene& s) override {
    updateText(s);
    for (int i = 0; i < W * TextLine::ROWS; i++) if (line_.lit(i)) addLight(i % W, textY_ + i / W, line_.lit(i));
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
  static constexpr int TEXT_CAP = 26;                          // Höhe des Datums
  static constexpr float SLOPE = .14f, LAMP = 2.9f;             // Neigung, Radius der Lämpchen
  int textY_ = 0;

  static constexpr int AMPM_W = 30, AMPM_GAP = 14;               // Lämpchen samt Beschriftung, Abstand zum Datum
  // Mit Datum untereinander links daneben, beides zusammen mittig; sonst nebeneinander über der Uhrzeit
  float ampmX(const Canvas& c, const Scene& s, int k) const {
    if (s.line) return (W - line_.width(s.date) - AMPM_W - AMPM_GAP) / 2.f + LAMP;
    const int w = 6 + c.textWidth(FONT_S, "PM"), gap = 18;
    return W / 2.f + (k ? gap / 2.f + LAMP : -gap / 2.f - w);
  }
  float ampmY(const Scene& s, int k) const { return s.line ? textY_ + TextLine::ROWS / 2.f + (k ? 8 : -8) : (cy_ - shape_.h / 2) / 2; }

  void updateText(const Scene& s) {
    line_.set(s.date, {TEXT_CAP, 3, SLOPE, 230, 40, 2}, sixteen_, s.ampm < 0 ? 0 : (AMPM_W + AMPM_GAP) / 2);
  }

  SegmentLine line_;
};

}  // namespace

Style* makeLed() { return new LedStyle(); }

}  // namespace rc
