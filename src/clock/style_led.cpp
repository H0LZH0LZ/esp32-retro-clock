// LED mit 7 Segmenten: rot wie ein Radiowecker, dunkle Segmente schwach sichtbar
#include "fonts.h"
#include "segment.h"

namespace rc {
namespace {

const Stop COLOR[5] = {{0, {0, 0, 0}}, {60, {56, 2, 2}}, {140, {160, 10, 6}}, {215, {244, 30, 18}}, {255, {255, 74, 48}}};

class LedStyle : public SegmentStyle {
protected:
  Layout layout(const Scene& s) const override { return s.count == 4 ? Layout(4, 64, 6, 26) : Layout(6, 43, 4, 14); }
  uint32_t fadeMs() const override { return 40; }
  const Stop* stops(int& n) const override { n = 5; return COLOR; }

  void prepare(const Scene& s) override {
    big_ = s.count == 4;
    w_ = big_ ? 52 : 35; h_ = big_ ? (s.line ? 104 : 118) : 72; t_ = big_ ? 11 : 7.5f;
    cy_ = s.line ? (big_ ? 102 : 100) : H / 2.f;
    slope_ = .07f; sep_ = s.sep;
    glow_.set(84, 3.5f, 40, 12);
  }

  float light(int, float d, float x, float y) const override {
    (void)x; (void)y;
    return glow_.at(d) * (d < -.5f ? .86f + .14f * clampf(-d / 3, 0, 1) : 1);    // zur Mitte hin etwas heller
  }

  void buildBase(Canvas& c, const Scene& s, const Layout& l) override {
    for (int y = 0; y < H; y++)                          // dunkelrote Filterscheibe
      for (int x = 0; x < W; x++) {
        const float shine = clampf(1 - fabsf(x + y * 1.4f - 120) / 80, 0, 1) * 4;
        c.px[y * W + x] = packDither(x, y, int(13 + shine), int(3 + shine * .5f), int(4 + shine * .5f));
      }
    unlit(c, s, l, {46, 9, 9}, .9f);
  }

  void labels(const Scene& s) override {
    Canvas c(nullptr);
    if (s.caption[0]) addText(FONT_M, (W - c.textWidth(FONT_M, s.caption)) / 2, 6, s.caption, 215);
    if (s.ampm >= 0) addText(FONT_S, 6, s.line ? 9 : 4, s.ampm ? "PM" : "AM", 215);
  }
};

}  // namespace

Style* makeLed() { return new LedStyle(); }

}  // namespace rc
