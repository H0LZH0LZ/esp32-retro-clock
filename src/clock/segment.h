// Segmentziffern mit 7 oder 16 Segmenten, gemeinsame Basis für VFD, LED und LCD.
// Form wie bei echten Anzeigen: Die äußeren Segmente sind in den Ecken auf Gehrung geschnitten
// und nur durch schmale Fugen getrennt, das mittlere ist ein flaches Sechseck.
#pragma once
#include "light.h"

namespace rc {

// Ein Segment je Bit; die waagerechten sind bei 16 Segmenten geteilt (1 links, 2 rechts)
enum SegmentBit : uint16_t {
  SA1 = 1, SA2 = 2, SB = 4, SC = 8, SD1 = 16, SD2 = 32, SE = 64, SF = 128, SG1 = 256, SG2 = 512,
  SH = 1024, SI = 2048, SJ = 4096, SK = 8192, SL = 16384, SM = 32768,      // schräg oben links, senkrecht oben, ...
  SA = SA1 | SA2, SD = SD1 | SD2, SG = SG1 | SG2
};
constexpr uint16_t SEVEN = SA | SB | SC | SD | SE | SF | SG, SIXTEEN = 0xFFFF;

// 0..9 und Strich
constexpr uint16_t DIGITS7[11] = {SA | SB | SC | SD | SE | SF, SB | SC, SA | SB | SG | SE | SD, SA | SB | SG | SC | SD, SF | SG | SB | SC,
                                  SA | SF | SG | SC | SD, SA | SF | SE | SD | SC | SG, SA | SB | SC, SEVEN, SA | SB | SC | SD | SF | SG, SG};
// Mit 16 Segmenten bekommt die 1 einen Aufstrich, die 3 nur den halben Mittelstrich
constexpr uint16_t DIGITS16[11] = {DIGITS7[0], SJ | SB | SC, DIGITS7[2], SA | SB | SG2 | SC | SD, DIGITS7[4],
                                   DIGITS7[5], DIGITS7[6], DIGITS7[7], SEVEN, DIGITS7[9], SG};

// Maße einer Ziffer; Koordinaten ab ihrer Mitte
struct SegmentShape {
  float w, h, t, gap;                       // Breite, Höhe, Strichstärke, Fuge

  // Abstand zum Rand der Segmente in bits, innen negativ. split: waagerechte in der Mitte geteilt
  float distance(uint16_t bits, float x, float y, bool split) const {
    float best = 1e6f;
    for (int i = 0; i < 16; i++) {
      if (!(bits >> i & 1)) continue;
      const float d = one(i, x, y, split);
      if (d < best) best = d;
    }
    return best;
  }

private:
  static float hi(float a, float b) { return a > b ? a : b; }

  float one(int i, float x, float y, bool split) const {
    // Jedes Segment liegt in einem Viertel; gespiegelt genügt eine Beschreibung je Art
    static const int8_t RIGHT[16] = {-1, 1, 1, 1, -1, 1, -1, -1, -1, 1, -1, 1, 1, -1, 1, 1};
    static const int8_t DOWN[16]  = {-1, -1, -1, 1, 1, 1, 1, -1, 1, 1, -1, -1, -1, 1, 1, 1};
    constexpr float K = .70711f;
    const float X = x * RIGHT[i], Y = y * DOWN[i], u = w / 2 - X, v = h / 2 - Y, g = gap / 2;   // u, v ab Außenkante
    const float corner = (t * .45f - u - v) * K;                                                // Außenecke leicht gebrochen
    switch (i) {
      case 0: case 1: case 4: case 5:       // oben und unten
        return hi(hi(hi(-v, v - t), hi((v - u) * K + g, corner)), split ? g - X : -X - t);
      case 2: case 3: case 6: case 7:       // außen senkrecht
        return hi(hi(hi(-u, u - t), hi((u - v) * K + g, corner)), hi(g - Y, (u - t / 2 - Y) * K + g));
      case 8: case 9: {                     // Mitte
        const float a = fabsf(Y);
        return hi(hi(a - t / 2, (a - u + t / 2) * K + g), split ? (a - X) * K + g : -X - t);
      }
      case 11: case 14:                     // innen senkrecht
        return hi(hi(fabsf(X) - t * .46f, t + gap - v), hi((fabsf(X) - Y) * K + g, t / 2 + g - Y));
      default: {                            // Schrägen zwischen Mitte und Ecke
        const float x0 = t * .46f + gap, y0 = t / 2 + gap, x1 = w / 2 - t - gap, y1 = h / 2 - t - gap;
        const float th = t * .42f, dx = x1 - x0 - th, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy);
        const float across = fabsf((X - x0 - th / 2) * dy - (Y - y0) * dx) / l;
        return hi(hi(across - th * .62f, hi(x0 - X, X - x1)), hi(y0 - Y, Y - y1));
      }
    }
  }
};

class SegmentStyle : public LightStyle {
protected:
  float slant(float x, float y) const { return x + (y - cy_) * slope_; }

  float separator(float x, float y) const {
    const float o = shape_.h * .2f, r = big_ ? 5.2f : 3.8f;
    auto dot = [&](float cy) {
      return round_ ? sqrtf(x * x + (y - cy) * (y - cy)) - r : roundRectDistance(x, y, -r, cy - r, 2 * r, 2 * r, 1.5f);
    };
    if (sep_ == ':') { const float a = dot(cy_ - o), b = dot(cy_ + o); return a < b ? a : b; }
    if (sep_ == '.') return dot(cy_ + shape_.h / 2 - r);
    if (sep_ == '/') return segmentDistance(x, y, -3, cy_ + shape_.h * .32f, 3, cy_ - shape_.h * .32f) - 2.3f;
    return roundRectDistance(x, y, -5, cy_ - 2.5f, 10, 5, 1);
  }

  float distance(int m, float px, float y) const override {
    const float x = slant(px, y);
    if (m == SEP) return separator(x, y);
    return shape_.distance((sixteen_ ? DIGITS16 : DIGITS7)[m], x, y - cy_, sixteen_);
  }

  // Alle Segmente, wie sie ausgeschaltet zu sehen sind
  void unlit(Canvas& c, const Scene& s, const Layout& l, Rgb color, float a) const {
    const int hh = int(shape_.h / 2 + 2), hw = int(shape_.w / 2 + 10);
    for (int i = 0; i < l.count; i++) {
      const float cx = l.x[i] + l.cellW / 2.f;
      for (int y = int(cy_) - hh; y < cy_ + hh; y++)
        for (int x = int(cx) - hw; x < cx + hw; x++) {
          const float d = shape_.distance(sixteen_ ? SIXTEEN : SEVEN, slant(x + .5f - cx, y + .5f), y + .5f - cy_, sixteen_);
          c.blend(x, y, color, a * clampf(.5f - d, 0, 1));
        }
    }
    if (s.sep != ':') return;
    for (int i = 0; i < l.count / 2 - 1; i++)
      for (int y = int(cy_) - hh; y < cy_ + hh; y++)
        for (int x = l.sepX[i] - 14; x < l.sepX[i] + 14; x++) c.blend(x, y, color, a * clampf(.5f - distance(SEP, x + .5f - l.sepX[i], y + .5f), 0, 1));
  }

  bool  big_ = true, sixteen_ = false, round_ = false;   // round_: runde statt eckige Punkte
  float cy_ = 0, slope_ = .1f;                           // Mitte, Neigung
  char  sep_ = ':';
  SegmentShape shape_ = {};
  Glow  glow_;
};

}  // namespace rc
