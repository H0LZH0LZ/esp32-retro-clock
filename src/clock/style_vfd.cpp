// VFD (Vakuum-Fluoreszenz-Anzeige) wie im Videorekorder: leicht schräge Leuchtsegmente mit Hof,
// davor feines Steuergitter und die dünnen Heizdrähte. Dazu die Wochentage als feste Symbole.
#include "fonts.h"
#include "light.h"

namespace rc {
namespace {

const Stop COLOR[4][5] = {
  {{0, {0, 0, 0}}, {60, {0, 40, 36}}, {140, {6, 128, 112}}, {215, {40, 226, 196}}, {255, {172, 255, 236}}},     // blaugrün
  {{0, {0, 0, 0}}, {60, {2, 44, 10}}, {140, {16, 140, 34}}, {215, {76, 238, 84}}, {255, {200, 255, 190}}},      // grün
  {{0, {0, 0, 0}}, {60, {4, 20, 56}}, {140, {20, 76, 180}}, {215, {70, 150, 255}}, {255, {190, 222, 255}}},     // blau
  {{0, {0, 0, 0}}, {60, {48, 24, 0}}, {140, {150, 80, 4}}, {215, {248, 158, 26}}, {255, {255, 224, 140}}},      // bernstein
};
const Rgb UNLIT[4] = {{14, 30, 29}, {14, 30, 16}, {13, 20, 34}, {32, 23, 10}};

//                        a b c d e f g
const uint8_t SEGMENTS[11] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F, 0x40};
const char* const DAYS[2][7] = {{"MO", "DI", "MI", "DO", "FR", "SA", "SO"}, {"MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"}};

class VfdStyle : public LightStyle {
protected:
  Layout layout(int n) const override { return n == 4 ? Layout(4, 58, 10, 26) : Layout(6, 41, 5, 17); }
  uint32_t fadeMs() const override { return 90; }

  const Stop* stops(const Scene& s, int& n) const override { n = 5; return COLOR[s.color & 3]; }

  void prepare(int count, const Scene& s) override {
    big_ = count == 4;
    w_ = big_ ? 45 : 31; h_ = big_ ? 92 : 64; t_ = big_ ? 9.5f : 7;
    cy_ = big_ ? 98 : 96; sep_ = s.sep;
    glow_.set(92, 3.2f, 44, 11);
  }

  float slant(float x, float y) const { return x + (y - cy_) * .1f; }

  // Abstand zum Rand eines Segments (Sechseck), innen negativ
  float segment(int i, float x, float y) const {
    const float hw = (w_ - t_) / 2, hh = (h_ - t_) / 2, gap = big_ ? 1.3f : 1.f;
    static const int8_t POS[7][3] = {{0, -2, 1}, {1, -1, 0}, {1, 1, 0}, {0, 2, 1}, {-1, 1, 0}, {-1, -1, 0}, {0, 0, 1}};   // x, y, waagerecht
    float u = x - POS[i][0] * hw, v = y - cy_ - POS[i][1] * hh / 2;
    float len = POS[i][2] ? hw : hh / 2;
    if (!POS[i][2]) { const float k = u; u = v; v = k; }
    u = fabsf(u); v = fabsf(v);
    const float side = v - t_ / 2, tip = (u + v - len + gap) * .7071f;
    return side > tip ? side : tip;
  }

  static float wires(float y) { const float d = fabsf(y - floorf(y / 34) * 34 - 17); return clampf(1.1f - d, 0, 1); }   // Heizdrähte
  static float grid(float x, float y) {                                                                    // Steuergitter
    const float a = fabsf((x + y) / 4 - floorf((x + y) / 4) - .5f), b = fabsf((x - y) / 4 - floorf((x - y) / 4) - .5f);
    return (a > .38f ? 1.f : 0.f) + (b > .38f ? 1.f : 0.f);
  }

  float separator(float x, float y) const {
    const float o = h_ * .2f, r = big_ ? 5.f : 3.8f;
    auto box = [&](float cy) { return roundRectDistance(x, y, -r, cy - r, 2 * r, 2 * r, 1.5f); };
    if (sep_ == ':') { const float a = box(cy_ - o), b = box(cy_ + o); return a < b ? a : b; }
    if (sep_ == '.') return box(cy_ + h_ / 2 - r);
    if (sep_ == '/') return segmentDistance(x, y, -3, cy_ + h_ * .32f, 3, cy_ - h_ * .32f) - 2.3f;
    return roundRectDistance(x, y, -5, cy_ - 2.5f, 10, 5, 1);
  }

  float distance(int m, float px, float y) const override {
    const float x = slant(px, y);
    if (m == SEP) return separator(x, y);
    float d = 1e6f;
    for (int i = 0; i < 7; i++) if (SEGMENTS[m] >> i & 1) { const float e = segment(i, x, y); if (e < d) d = e; }
    return d;
  }

  float light(int, float d, float x, float y) const override {
    return glow_.at(d) * (d < 0 ? 1 - .08f * grid(x, y) : 1) * (1 - .3f * wires(y));
  }

  void buildBase(Canvas& c, const Scene& s, const Layout& l) override {
    const Rgb unlit = UNLIT[s.color & 3];
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        const float shine = clampf(1 - fabsf(x + y * 1.3f - 150) / 95, 0, 1) * 5;      // Glasscheibe
        c.px[y * W + x] = packDither(x, y, int(5 + shine), int(8 + shine), int(9 + shine));
      }
    for (int i = 0; i < l.count; i++) {
      const float cx = l.x[i] + l.cellW / 2.f;
      const int xa = int(cx - w_ / 2 - 11), xb = int(cx + w_ / 2 + 11);
      for (int y = int(cy_ - h_ / 2 - 7); y < cy_ + h_ / 2 + 7; y++)
        for (int x = xa; x < xb; x++) {
          const float rx = slant(x + .5f - cx, y + .5f);
          if (fabsf(rx) > w_ / 2 + 4) continue;
          c.blend(x, y, {44, 54, 56}, .10f * grid(x + .5f - cx, y + .5f));
          float d = 1e6f;
          for (int k = 0; k < 7; k++) { const float e = segment(k, rx, y + .5f); if (e < d) d = e; }
          c.blend(x, y, unlit, clampf(.5f - d, 0, 1) * .9f);
        }
    }
    if (s.sep == ':')
      for (int i = 0; i < l.count / 2 - 1; i++)
        for (int y = 0; y < H; y++) for (int x = l.sepX[i] - 14; x < l.sepX[i] + 14; x++)
          c.blend(x, y, unlit, clampf(.5f - separator(slant(x + .5f - l.sepX[i], y + .5f), y + .5f), 0, 1) * .9f);
    for (int y = 0; y < H; y++) if (wires(y + .5f) > 0) c.fill(0, y, W, 1, {92, 62, 50}, .42f * wires(y + .5f));
    for (int i = 0; i < 7; i++) c.text(FONT_S, dayX(c, s, i), DAY_Y, DAYS[s.english][i], unlit);
    if (s.ampm >= 0) for (int i = 0; i < 2; i++) c.text(FONT_S, 4, ampmY(i), i ? "PM" : "AM", unlit);
  }

  void labels(const Scene& s) override {
    Canvas c(nullptr);
    if (s.weekday >= 0) addText(FONT_S, dayX(c, s, s.weekday), DAY_Y, DAYS[s.english][s.weekday], 255);
    if (s.ampm >= 0) addText(FONT_S, 4, ampmY(s.ampm), s.ampm ? "PM" : "AM", 255);
  }

private:
  static constexpr int DAY_Y = 12;
  int ampmY(int i) const { return big_ ? (i ? 72 : 52) : (i ? 142 : 40); }
  static int dayX(const Canvas& c, const Scene& s, int i) {
    const int step = 41, x = (W - 7 * step) / 2 + i * step;
    return x + (step - c.textWidth(FONT_S, DAYS[s.english][i])) / 2;
  }

  bool  big_ = true;
  float w_ = 0, h_ = 0, t_ = 0, cy_ = 0;
  char  sep_ = ':';
  Glow  glow_;
};

}  // namespace

Style* makeVfd() { return new VfdStyle(); }

}  // namespace rc
