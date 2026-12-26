// LCD: dunkle Segmente auf graugrünem Grund. Die Segmente schweben über dem Reflektor und
// werfen deshalb einen weichen Schatten nach rechts unten, wie bei einer alten Digitaluhr.
#include "fonts.h"
#include "segment.h"

namespace rc {
namespace {

const Stop NONE[2] = {{0, {0, 0, 0}}, {255, {0, 0, 0}}};
constexpr float SHADOW_X = 3, SHADOW_Y = 3.5f;

class LcdStyle : public SegmentStyle {
protected:
  Layout layout(const Scene& s) const override { return s.count == 4 ? Layout(4, 64, 6, 30) : Layout(6, 43, 3, 19); }
  uint32_t fadeMs() const override { return 220; }                   // Flüssigkristalle sind träge
  const Stop* stops(int& n) const override { n = 2; return NONE; }
  bool dark(Rgb& ink) const override { ink = {22, 28, 24}; return true; }

  void prepare(const Scene& s) override {
    big_ = s.count == 4;
    if (big_) shape_ = {52, s.line ? 100.f : 118.f, 9.2f, 1.6f, .45f}; else shape_ = {34, 70, 6.2f, 1.3f, .45f};
    const float gap = evenGap(shape_.h + CAP_M, 2);
    cy_ = s.line ? H - gap - shape_.h / 2 : H / 2.f;
    captionY_ = int(gap + .5f) - CAP_M_TOP;
    slope_ = .08f; sep_ = s.sep;
  }

  float light(int m, float d, float x, float y) const override {
    if (d <= -.5f) return 238;
    if (d > 8) return 0;
    const float shade = 58 * clampf(.5f - distance(m, x - SHADOW_X, y - SHADOW_Y) / 2.4f, 0, 1);
    const float edge = clampf(.5f - d, 0, 1);
    return 238 * edge + shade * (1 - edge);
  }

  void buildBase(Canvas& c, const Scene& s, const Layout& l) override {
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        const float e = roundRectDistance(x + .5f, y + .5f, 0, 0, W, H, 8);                // zum Rand hin dunkler
        const float v = (1 - .10f * y / H) * (1 - .30f * expf(e / 5)) + .05f * clampf(1 - fabsf(x + y * 1.2f - 190) / 90, 0, 1);
        c.px[y * W + x] = packDither(x, y, int(160 * v), int(174 * v), int(142 * v));
      }
    unlit(c, s, l, {110, 122, 98}, .22f);
    if (s.line) c.fill(14, int(captionY_ + CAP_M_TOP + CAP_M + (cy_ - shape_.h / 2 - captionY_ - CAP_M_TOP - CAP_M) / 2 + 2), W - 28, 1, {40, 48, 40}, .55f);
  }

  void labels(const Scene& s) override {
    Canvas c(nullptr);
    label(FONT_M, (W - c.textWidth(FONT_M, s.caption)) / 2, captionY_, s.caption);
    if (s.ampm >= 0) label(FONT_S, 14, s.line ? captionY_ + CAP_M_TOP + CAP_M - CAP_S - CAP_S_TOP : 3, s.ampm ? "PM" : "AM");
  }

private:
  int captionY_ = 6;

  void label(const Font& f, int x, int y, const char* text) {
    addText(f, x + 2, y + 2, text, 46, false);
    addText(f, x, y, text, 232, false);
  }
};

}  // namespace

Style* makeLcd() { return new LcdStyle(); }

}  // namespace rc
