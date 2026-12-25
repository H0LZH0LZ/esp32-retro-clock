// Nixie: glühende Ziffern in Glasröhren. Alles ist gerechnet, es gibt keine Bilddateien.
#include "fonts.h"
#include "light.h"

namespace rc {
namespace {

const Stop COLOR[4][5] = {
  {{0, {0, 0, 0}}, {70, {74, 17, 2}}, {150, {205, 66, 6}}, {215, {255, 122, 28}}, {255, {255, 196, 104}}},       // orange
  {{0, {0, 0, 0}}, {70, {70, 36, 2}}, {150, {200, 112, 6}}, {215, {255, 172, 34}}, {255, {255, 226, 130}}},      // bernstein
  {{0, {0, 0, 0}}, {70, {6, 24, 78}}, {150, {26, 84, 210}}, {215, {84, 156, 255}}, {255, {196, 226, 255}}},      // blau
  {{0, {0, 0, 0}}, {70, {4, 58, 20}}, {150, {16, 170, 62}}, {215, {74, 240, 116}}, {255, {190, 255, 206}}},      // grün
};

// Ziffern als Strichzüge im Einheitsfeld, wie die Drähte in einer echten Röhre
void digitPath(int d, Path& p) {
  switch (d) {
    case 0: p.arc(.5f, .3f, .5f, .3f, 180, 360); p.line(1, .3f, 1, .7f); p.arc(.5f, .7f, .5f, .3f, 0, 180); p.line(0, .7f, 0, .3f); break;
    case 1: p.line(.5f, 0, .5f, 1); break;
    case 2: p.arc(.5f, .28f, .48f, .28f, 185, 398, 16); p.line(.878f, .452f, 0, 1); p.line(0, 1, 1, 1); break;
    case 3: p.arc(.48f, .25f, .44f, .25f, 195, 450, 16); p.arc(.48f, .74f, .5f, .26f, 270, 520, 16); break;
    case 4: p.line(.76f, 1, .76f, 0); p.line(.76f, 0, 0, .7f); p.line(0, .7f, 1, .7f); break;
    case 5: p.line(.92f, 0, .16f, 0); p.line(.16f, 0, .1f, .47f); p.arc(.48f, .68f, .5f, .32f, 221, 508, 18); break;
    case 6: p.arc(.5f, .69f, .5f, .31f, 0, 360, 22); p.arc(.95f, .69f, .95f, .69f, 180, 259, 10); break;
    case 7: p.line(0, 0, 1, 0); p.line(1, 0, .62f, .46f); p.line(.62f, .46f, .4f, 1); break;
    case 8: p.arc(.5f, .24f, .42f, .24f, 0, 360, 20); p.arc(.5f, .74f, .5f, .26f, 0, 360, 22); break;
    case 9: p.arc(.5f, .31f, .5f, .31f, 0, 360, 22); p.arc(.05f, .31f, .95f, .69f, 0, 79, 10); break;
  }
}

class NixieStyle : public LightStyle {
protected:
  Layout layout(int n) const override { return n == 4 ? Layout(4, 70, 3, 22) : Layout(6, 47, 1, 14); }
  uint32_t fadeMs() const override { return 420; }
  uint32_t flickerMs() const override { return 60; }

  // Neon brennt nie ganz ruhig: jede Röhre schwankt langsam um wenige Prozent
  int flicker(int cell, uint32_t now) const override {
    const float t = now * .001f, p = cell * 1.7f;
    return int(248 + 5 * sinf(t * 2.1f + p) + 4 * sinf(t * 7.3f + p * 2.3f));
  }

  const Stop* stops(const Scene& s, int& n) const override { n = 5; return COLOR[s.color & 3]; }

  void prepare(int count, const Scene& s) override {
    big_ = count == 4;
    dw_ = big_ ? 38 : 26; dh_ = big_ ? 76 : 54;
    cy_ = big_ ? 84 : 88; glassW_ = big_ ? 68 : 46;
    top_ = big_ ? 10 : 30; stroke_ = big_ ? 1.65f : 1.25f;
    sep_ = s.sep;
    glow_.set(110, big_ ? 3.4f : 2.6f, 62, big_ ? 13.f : 9.f);
    lamp_.set(90, 3, 30, 8);
    for (int d = 0; d < 10; d++) {
      path_[d].n = 0;
      digitPath(d, path_[d]);
      for (int i = 0; i < path_[d].n; i++) {
        Seg& g = path_[d].seg[i];
        g = {(g.x0 - .5f) * dw_, cy_ + (g.y0 - .5f) * dh_, (g.x1 - .5f) * dw_, cy_ + (g.y1 - .5f) * dh_};
      }
    }
  }

  // Wabengitter vor den Ziffern: 0 auf dem Draht, 1 dazwischen
  static float mesh(float x, float y) {
    const float u = x / 5.2f, v = y / 6;
    const float row = floorf(v), fx = u + (int(row) & 1 ? .5f : 0) - floorf(u + (int(row) & 1 ? .5f : 0)) - .5f, fy = v - row - .5f;
    const float d = fabsf(fx) * .9f + fabsf(fy) * .62f;
    return clampf((.52f - d) * 6, 0, 1);
  }

  float distance(int m, float x, float y) const override {
    if (m == DASH) return 1e3f;
    if (m == SEP) {                         // kleine Glimmlampen als Doppelpunkt
      const float o = big_ ? 19 : 14, r = big_ ? 3.4f : 2.6f;
      const float a = hypotf(x, y - (cy_ - o)) - r, b = hypotf(x, y - (cy_ + o)) - r;
      return sep_ == ':' && a < b ? a : b;
    }
    float d = 1e6f;
    const Path& p = path_[m];
    for (int i = 0; i < p.n; i++) { const float e = segmentDistance(x, y, p.seg[i].x0, p.seg[i].y0, p.seg[i].x1, p.seg[i].y1); if (e < d) d = e; }
    return d - stroke_;
  }

  float light(int m, float d, float x, float y) const override {
    if (m == DASH) return 0;                // ohne Uhrzeit bleiben die Röhren dunkel
    if (m == SEP) return lamp_.at(d);
    float v = glow_.at(d) * (.8f + .2f * mesh(x, y));
    const float half = glassW_ / 2.f;
    if (fabsf(x) > half) v *= .35f * expf(-(fabsf(x) - half) / 5);          // nur wenig Licht verlässt das Glas
    // Spiegelung an der Glaswand und auf der Tischplatte
    const float wall = half - 3.5f - fabsf(x);
    if (y > top_ + 16 && y < FLOOR - 6) v += 34 * expf(-wall * wall / 2.2f) * expf(-fabsf(y - cy_) / (dh_ * .45f));
    if (y > FLOOR) v += 46 * expf(-(x * x) / (half * half * .55f)) * expf(-(y - FLOOR) / 9);
    return v;
  }

  void buildBase(Canvas& c, const Scene& s, const Layout& l) override {
    for (int y = 0; y < H; y++) {
      const bool table = y >= FLOOR;
      const Rgb b = table ? mix({40, 25, 17}, {13, 8, 6}, float(y - FLOOR) / (H - FLOOR)) : mix({9, 8, 10}, {20, 15, 14}, float(y) / FLOOR);
      for (int x = 0; x < W; x++) {
        const float v = 1 - .5f * powf(fabsf(x - W / 2.f) / (W / 2.f), 2);
        const float grain = table ? 2.5f * sinf(x * .06f + 3 * sinf(y * .9f)) : 0;
        c.px[y * W + x] = packDither(x, y, clampi(int(b.r * v + grain), 0, 255), clampi(int(b.g * v + grain * .6f), 0, 255), int(b.b * v));
      }
    }
    for (int i = 0; i < l.count; i++) tube(c, l.x[i] + l.cellW / 2.f);
    for (int i = 0; i < l.count / 2 - 1; i++) {          // Träger der Glimmlampen
      const float x = l.sepX[i], o = big_ ? 19 : 14, r = big_ ? 5.5f : 4.2f;
      c.line(x, cy_ - o, x, FLOOR + 2, 1.6f, {70, 58, 44});
      c.disc(x, cy_ + o, r, {52, 40, 34}, .8f); c.disc(x, cy_ + o, r - 1.4f, {22, 15, 13});
      if (s.sep == ':') { c.disc(x, cy_ - o, r, {52, 40, 34}, .8f); c.disc(x, cy_ - o, r - 1.4f, {22, 15, 13}); }
    }
    if (s.ampm >= 0) c.text(FONT_S, big_ ? 6 : 4, 0, s.ampm ? "PM" : "AM", {190, 150, 96});
    if (s.caption[0]) c.text(FONT_S, (W - c.textWidth(FONT_S, s.caption)) / 2, 5, s.caption, {190, 150, 96});
  }

private:
  static constexpr int FLOOR = 150;

  void tube(Canvas& c, float cx) {
    const float half = glassW_ / 2.f, x0 = cx - half, h = FLOOR - 4 - top_, radius = half * .8f;
    const int xa = int(x0) - 2, xb = int(x0 + glassW_) + 3;
    c.disc(cx, top_ - .5f, 2.4f, {46, 44, 50});           // abgeschmolzene Spitze
    for (int y = int(top_) - 1; y < FLOOR + 3; y++)
      for (int x = xa; x < xb; x++) {
        const float px = x + .5f, py = y + .5f;
        const float d = roundRectDistance(px, py, x0, top_, glassW_, h + radius, radius);
        if (d > .5f || y >= FLOOR - 3) continue;
        const float in = clampf(.5f - d, 0, 1), u = (px - cx) / half;
        // Rückwand, Glasrand und zwei Lichtstreifen
        float r = 15, g = 13, b = 15;
        const float rim = expf(d / 2.2f);
        r += 62 * rim; g += 62 * rim; b += 74 * rim;
        const float low = clampf((FLOOR - 8 - py) / 30, 0, 1), up = clampf((py - top_ - radius * .45f) / 14, 0, 1);
        const float s1 = expf(-powf((u + .68f) / .075f, 2)) * low * up, s2 = expf(-powf((u - .8f) / .04f, 2)) * low * up;
        r += 40 * s1 + 22 * s2; g += 42 * s1 + 23 * s2; b += 50 * s1 + 28 * s2;
        // Nicht aktive Ziffern: schwach sichtbare Drähte, davor das Gitter
        const float rx = px - cx;
        if (fabsf(rx) < dw_ * .5f + 6 && fabsf(py - cy_) < dh_ * .5f + 8) {
          float wire = 0;
          const int mx = x - int(cx - maskW() / 2.f);
          for (int k = 0; k < 10; k++) wire += clampf((mask(k)[y * maskW() + mx] - 176) / 28.f, 0, 1);
          wire = clampf(wire * .45f, 0, 1);
          const float net = 1 - mesh(rx, py);
          r += 34 * wire + 13 * net; g += 23 * wire + 12 * net; b += 19 * wire + 12 * net;
        }
        c.blend(x, y, {uint8_t(clampf(r, 0, 255)), uint8_t(clampf(g, 0, 255)), uint8_t(clampf(b, 0, 255))}, in);
      }
    // Sockel mit Messingring
    c.roundRect(x0 + 2, FLOOR - 12, glassW_ - 4, 13, 3, {58, 48, 44}, {20, 16, 15});
    c.roundRect(x0, FLOOR - 4, glassW_, 6, 2, {196, 146, 78}, {92, 60, 28});
    c.fill(int(x0) + 3, FLOOR - 3, int(glassW_) - 6, 1, {240, 204, 140}, .55f);
  }

  bool  big_ = true;
  float dw_ = 0, dh_ = 0, cy_ = 0, glassW_ = 0, top_ = 0, stroke_ = 1;
  char  sep_ = ':';
  Path  path_[10];
  Glow  glow_, lamp_;
};

}  // namespace

Style* makeNixie() { return new NixieStyle(); }

}  // namespace rc
