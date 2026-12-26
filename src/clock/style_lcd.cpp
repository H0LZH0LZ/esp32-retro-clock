// LCD: dunkle Segmente auf graugrünem Grund. Die Segmente schweben über dem Reflektor und
// werfen deshalb einen weichen Schatten nach rechts unten, wie bei einer alten Digitaluhr.
#include "fonts.h"
#include "line.h"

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
    const float gap = evenGap(shape_.h + TEXT, 2);
    cy_ = s.line ? H - gap - shape_.h / 2 : H / 2.f;
    textY_ = int(gap + .5f) - (TextLine::ROWS - TEXT) / 2;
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
    updateText(s);
    for (int i = 0; i < W * TextLine::ROWS; i++) if (line_.all(i)) c.blend(i % W, textY_ + i / W, {110, 122, 98}, line_.all(i) / 255.f * .22f);
  }

  void labels(const Scene& s) override {
    updateText(s);
    for (int i = 0; i < W * TextLine::ROWS; i++) if (line_.lit(i)) {        // Schatten, darauf das Zeichen
      const int x = i % W, y = textY_ + i / W;
      if (x + 2 < W && y + 2 < H) addLight(x + 2, y + 2, line_.lit(i) * 44 / 238);
      addLight(x, y, line_.lit(i));
    }
    if (s.ampm < 0) return;
    const Canvas c(nullptr);
    const int w = c.textWidth(FONT_S, "PM"), y = s.line ? textY_ + TextLine::ROWS / 2 - CAP_S_TOP - CAP_S / 2 : int(cy_ - shape_.h / 2 - CAP_S) / 2 - CAP_S_TOP;
    label(s.line ? (W - line_.width(text_) - AMPM) / 2 : (W - w) / 2, y, s.ampm ? "PM" : "AM");
  }

private:
  static constexpr int TEXT = 25, AMPM = 34;       // Höhe des Datums, Platz für AM/PM davor
  int         textY_ = 0;
  char        text_[24] = "";
  SegmentLine line_;

  void updateText(const Scene& s) {
    const int shift = s.ampm < 0 ? 0 : AMPM / 2;
    const LineLook look = {TEXT, 2.8f, .08f, 238, 0, 1};
    lineText(text_, sizeof(text_), s, true);
    line_.set(text_, look, false, shift);
    if (line_.width(text_) + 2 * shift <= W - 24) return;
    lineText(text_, sizeof(text_), s, false);       // zu breit: Jahr nur zweistellig
    line_.set(text_, look, false, shift);
  }

  void label(int x, int y, const char* text) {
    addText(FONT_S, x + 2, y + 2, text, 46, false);
    addText(FONT_S, x, y, text, 232, false);
  }
};

}  // namespace

Style* makeLcd() { return new LcdStyle(); }

}  // namespace rc
