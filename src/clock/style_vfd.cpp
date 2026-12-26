// VFD (Vakuum-Fluoreszenz-Anzeige) wie im Videorekorder: leicht schräge Leuchtsegmente mit Hof,
// davor feines Steuergitter und die dünnen Heizdrähte. Darüber Wochentag und Datum in einer Zeile.
#include "fonts.h"
#include "line.h"

namespace rc {
namespace {

const Stop COLOR[5] = {{0, {0, 0, 0}}, {60, {0, 40, 36}}, {140, {6, 128, 112}}, {215, {40, 226, 196}}, {255, {172, 255, 236}}};   // blaugrün
const Rgb  UNLIT = {14, 30, 29};


class VfdStyle : public SegmentStyle {
protected:
  Layout layout(const Scene& s) const override { return s.count == 4 ? Layout(4, 58, 7, 32) : Layout(6, 41, 4, 22); }
  uint32_t fadeMs() const override { return 90; }

  const Stop* stops(int& n) const override { n = 5; return COLOR; }

  void prepare(const Scene& s) override {
    big_ = s.count == 4;
    if (big_) shape_ = {47, 94, 8.6f, 2, .45f}; else shape_ = {32, 66, 6.2f, 1.6f, .45f};
    const float gap = evenGap(shape_.h + s.line * TEXT, s.line + 1);
    const float top = gap + s.line * (TEXT + gap), end = top + shape_.h;
    cy_ = top + shape_.h / 2;
    lineY_ = int(gap + TEXT / 2.f + .5f) - TextLine::ROWS / 2;
    // AM/PM bei sechs Ziffern: vor dem Datum, sonst unter der Uhrzeit
    halfY_ = (s.line ? lineY_ + (TextLine::ROWS - CAP_S) / 2 : int(end + (H - end - CAP_S) / 2)) - CAP_S_TOP;
    sep_ = s.sep;
    glow_.set(92, 3.2f, 44, 11);
  }

  static float wires(float y) { const float d = fabsf(y - floorf(y / 34) * 34 - 17); return clampf(1.1f - d, 0, 1); }   // Heizdrähte
  static float grid(float x, float y) {                                                                    // Steuergitter
    const float a = fabsf((x + y) / 4 - floorf((x + y) / 4) - .5f), b = fabsf((x - y) / 4 - floorf((x - y) / 4) - .5f);
    return (a > .38f ? 1.f : 0.f) + (b > .38f ? 1.f : 0.f);
  }

  float light(int, float d, float x, float y) const override {
    return glow_.at(d) * (d < 0 ? 1 - .08f * grid(x, y) : 1) * (1 - .3f * wires(y));
  }

  void buildBase(Canvas& c, const Scene& s, const Layout& l) override {
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        const float shine = clampf(1 - fabsf(x + y * 1.3f - 150) / 95, 0, 1) * 5;      // Glasscheibe
        c.px[y * W + x] = packDither(x, y, int(5 + shine), int(8 + shine), int(9 + shine));
      }
    for (int i = 0; i < l.count; i++) {
      const float cx = l.x[i] + l.cellW / 2.f;
      for (int y = int(cy_ - shape_.h / 2 - 7); y < cy_ + shape_.h / 2 + 7; y++)
        for (int x = int(cx - shape_.w / 2 - 11); x < cx + shape_.w / 2 + 11; x++)
          if (fabsf(slant(x + .5f - cx, y + .5f)) <= shape_.w / 2 + 4) c.blend(x, y, {44, 54, 56}, .10f * grid(x + .5f - cx, y + .5f));
    }
    unlit(c, s, l, UNLIT, .9f);
    for (int y = 0; y < H; y++) if (wires(y + .5f) > 0) c.fill(0, y, W, 1, {92, 62, 50}, .42f * wires(y + .5f));
    updateText(s);
    for (int i = 0; i < W * TextLine::ROWS; i++) if (line_.all(i)) c.blend(i % W, lineY_ + i / W, UNLIT, line_.all(i) / 255.f * .9f);
    if (s.ampm >= 0) for (int i = 0; i < 2; i++) c.text(FONT_S, ampmX(i), ampmY(i), i ? "PM" : "AM", UNLIT);
  }

  void labels(const Scene& s) override {
    updateText(s);
    for (int i = 0; i < W * TextLine::ROWS; i++) if (line_.lit(i) && lineY_ + i / W >= 0) addLight(i % W, lineY_ + i / W, line_.lit(i));
    if (s.ampm >= 0) addText(FONT_S, ampmX(s.ampm), ampmY(s.ampm), s.ampm ? "PM" : "AM", 255);
  }

private:
  static constexpr int TEXT = 22, AMPM = 60;              // Höhe des Datums, Platz für AM/PM davor
  SegmentLine line_;
  char text_[24] = "";
  void updateText(const Scene& s) {
    lineText(text_, sizeof(text_), s, true);
    line_.set(text_, {TEXT, 2.5f, .1f, 240, 62, 3}, false, s.ampm >= 0 && !big_ ? AMPM / 2 : 0);
  }

  int lineY_ = 0, halfY_ = 0;                             // Oberkanten; halfY_: AM/PM bei sechs Ziffern
  int ampmY(int i) const { return big_ ? int(cy_) + (i ? -25 : -45) : halfY_; }
  // Vier Ziffern: links neben der Uhrzeit. Sechs: vor dem Datum, beides zusammen mittig, oder allein mittig
  int ampmX(int i) const {
    if (big_) return 3;
    return (text_[0] ? (W - line_.width(text_) - AMPM) / 2 : W / 2 - 23) + i * 26;
  }
};

}  // namespace

Style* makeVfd() { return new VfdStyle(); }

}  // namespace rc
