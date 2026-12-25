// Siebensegment-Ziffern, gemeinsame Basis für VFD, LED und LCD
#pragma once
#include "light.h"

namespace rc {

//                               a b c d e f g
constexpr uint8_t SEGMENTS[11] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F, 0x40};   // 10: Strich

class SegmentStyle : public LightStyle {
protected:
  float slant(float x, float y) const { return x + (y - cy_) * slope_; }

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

  // Nicht leuchtende Segmente auf den Untergrund
  void unlit(Canvas& c, const Scene& s, const Layout& l, Rgb color, float a) const {
    for (int i = 0; i < l.count; i++) {
      const float cx = l.x[i] + l.cellW / 2.f;
      for (int y = int(cy_ - h_ / 2 - 1); y < cy_ + h_ / 2 + 1; y++)
        for (int x = int(cx - w_ / 2 - 8); x < cx + w_ / 2 + 8; x++) c.blend(x, y, color, a * clampf(.5f - distance(8, x + .5f - cx, y + .5f), 0, 1));
    }
    if (s.sep != ':') return;
    for (int i = 0; i < l.count / 2 - 1; i++)
      for (int y = int(cy_ - h_ / 2); y < cy_ + h_ / 2; y++)
        for (int x = l.sepX[i] - 14; x < l.sepX[i] + 14; x++) c.blend(x, y, color, a * clampf(.5f - distance(SEP, x + .5f - l.sepX[i], y + .5f), 0, 1));
  }

  bool  big_ = true;
  float w_ = 0, h_ = 0, t_ = 0, cy_ = 0, slope_ = .1f;      // Breite, Höhe, Strichstärke, Mitte, Neigung
  char  sep_ = ':';
  Glow  glow_;
};

}  // namespace rc
