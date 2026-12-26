// Nixie: dunkelorange glühende Drähte hinter einem feinen Gitter, die übrigen Ziffern schwach
// sichtbar dahinter. Alles ist gerechnet, es gibt keine Bilddateien.
#include "fonts.h"
#include "line.h"

namespace rc {
namespace {

const Stop COLOR[5] = {{0, {0, 0, 0}}, {70, {62, 11, 0}}, {150, {184, 48, 0}}, {215, {246, 90, 8}}, {255, {255, 158, 58}}};   // dunkles Orange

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

// Buchstaben der Wochentage und AM/PM, Trennzeichen
void letterPath(char c, Path& p) {
  if (c >= '0' && c <= '9') { digitPath(c - '0', p); return; }
  switch (c) {
    case 'A': p.line(0, 1, .5f, 0); p.line(.5f, 0, 1, 1); p.line(.18f, .64f, .82f, .64f); break;
    case 'D': p.line(0, 0, 0, 1); p.line(0, 0, .45f, 0); p.line(0, 1, .45f, 1); p.arc(.45f, .5f, .55f, .5f, -90, 90); break;
    case 'E': p.line(0, 0, 0, 1); p.line(0, 0, 1, 0); p.line(0, .5f, .8f, .5f); p.line(0, 1, 1, 1); break;
    case 'F': p.line(0, 0, 0, 1); p.line(0, 0, 1, 0); p.line(0, .5f, .8f, .5f); break;
    case 'H': p.line(0, 0, 0, 1); p.line(1, 0, 1, 1); p.line(0, .5f, 1, .5f); break;
    case 'I': p.line(.5f, 0, .5f, 1); break;
    case 'M': p.line(0, 1, 0, 0); p.line(0, 0, .5f, .6f); p.line(.5f, .6f, 1, 0); p.line(1, 0, 1, 1); break;
    case 'N': p.line(0, 1, 0, 0); p.line(0, 0, 1, 1); p.line(1, 1, 1, 0); break;
    case 'O': digitPath(0, p); break;
    case 'R': p.line(.5f, .52f, 1, 1);      // sonst wie P
    // fall through
    case 'P': p.line(0, 1, 0, 0); p.line(0, 0, .6f, 0); p.arc(.6f, .26f, .4f, .26f, -90, 90); p.line(.6f, .52f, 0, .52f); break;
    case 'S': p.arc(.5f, .26f, .46f, .26f, 325, 90); p.arc(.5f, .76f, .5f, .24f, -90, 145); break;
    case 'T': p.line(0, 0, 1, 0); p.line(.5f, 0, .5f, 1); break;
    case 'U': p.line(0, 0, 0, .65f); p.arc(.5f, .65f, .5f, .35f, 180, 0); p.line(1, .65f, 1, 0); break;
    case 'W': p.line(0, 0, .25f, 1); p.line(.25f, 1, .5f, .35f); p.line(.5f, .35f, .75f, 1); p.line(.75f, 1, 1, 0); break;
    case '.': p.line(.5f, 1, .5f, 1); break;
    case '/': p.line(.22f, 1, .78f, 0); break;
    case '-': p.line(.2f, .5f, .8f, .5f); break;
  }
}

class WireLine : public TextLine {
protected:
  int advance(char c) const override { return int(scale() * (c == '.' ? 9 : c == ' ' ? 11 : c == '/' ? 15 : c == 'I' ? 13 : c == '1' ? 15 : 21) + .5f); }
  void begin(char c) override {
    path_.n = 0;
    letterPath(c, path_);
    const float h = look_.height - look_.stroke, w = h * .54f;
    for (int i = 0; i < path_.n; i++) {
      Seg& g = path_.seg[i];
      g = {(g.x0 - .5f) * w, (g.y0 - .5f) * h, (g.x1 - .5f) * w, (g.y1 - .5f) * h};
    }
  }
  float distance(char c, float x, float y) const override {
    float d = 1e3f;
    for (int i = 0; i < path_.n; i++) { const Seg& g = path_.seg[i]; const float e = segmentDistance(x, y, g.x0, g.y0, g.x1, g.y1); if (e < d) d = e; }
    return d - look_.stroke * (c == '.' ? .85f : .5f);
  }

private:
  Path path_;
};

class NixieStyle : public LightStyle {
protected:
  Layout layout(const Scene& s) const override { return s.count == 4 ? Layout(4, 70, 3, 22) : Layout(6, 44, 2, 16); }
  uint32_t fadeMs() const override { return 420; }
  uint32_t flickerMs() const override { return 60; }

  // Neon brennt nie ganz ruhig: jede Ziffer schwankt langsam um wenige Prozent
  int flicker(int cell, uint32_t now) const override {
    const float t = now * .001f, p = cell * 1.7f;
    return int(248 + 5 * sinf(t * 2.1f + p) + 4 * sinf(t * 7.3f + p * 2.3f));
  }

  const Stop* stops(int& n) const override { n = 5; return COLOR; }

  void prepare(const Scene& s) override {
    big_ = s.count == 4;
    dw_ = big_ ? 52 : 32; dh_ = big_ ? (s.line ? 104 : 118) : 72;
    stroke_ = big_ ? 2.1f : 1.5f;
    const float high = dh_ + 2 * stroke_, gap = evenGap(high + TEXT, 2);
    cy_ = s.line ? H - gap - high / 2 : H / 2.f;
    textY_ = int(gap + TEXT / 2.f + .5f) - TextLine::ROWS / 2;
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
      const float o = lampGap(), r = big_ ? 3.4f : 2.6f;
      const float a = hypotf(x, y - (cy_ - o)) - r, b = hypotf(x, y - (cy_ + o)) - r;
      return sep_ == ':' && a < b ? a : b;
    }
    float d = 1e6f;
    const Path& p = path_[m];
    for (int i = 0; i < p.n; i++) { const float e = segmentDistance(x, y, p.seg[i].x0, p.seg[i].y0, p.seg[i].x1, p.seg[i].y1); if (e < d) d = e; }
    return d - stroke_;
  }

  float light(int m, float d, float x, float y) const override {
    if (m == DASH) return 0;                // ohne Uhrzeit bleibt alles dunkel
    if (m == SEP) return lamp_.at(d);
    return glow_.at(d) * (.8f + .2f * mesh(x, y));
  }

  void buildBase(Canvas& c, const Scene& s, const Layout& l) override {
    for (int y = 0; y < H; y++) {
      const Rgb b = mix({9, 8, 10}, {18, 13, 12}, float(y) / H);
      for (int x = 0; x < W; x++) {
        const float u = (x - W / 2.f) / (W / 2.f), v = 1 - .5f * u * u;
        c.px[y * W + x] = packDither(x, y, int(b.r * v), int(b.g * v), int(b.b * v));
      }
    }
    for (int i = 0; i < l.count; i++) wires(c, l.x[i] + l.cellW / 2);
    for (int i = 0; i < l.count / 2 - 1; i++) {          // Fassungen der Glimmlampen
      const float x = l.sepX[i], o = lampGap(), r = big_ ? 5.5f : 4.2f;
      for (int k = s.sep == ':' ? -1 : 1; k < 2; k += 2) { c.disc(x, cy_ + k * o, r, {52, 40, 34}, .8f); c.disc(x, cy_ + k * o, r - 1.4f, {22, 15, 13}); }
    }
  }

  // Wochentag, Datum und AM/PM als kleine glühende Drähte
  void labels(const Scene& s) override {
    char t[24];
    const char* half = s.ampm < 0 ? "" : s.ampm ? "PM" : "AM";
    const LineLook look = {TEXT, 1.9f, 0, 226, 74, 3};
    for (int full = 1; full >= 0; full--) {       // zu breit: Jahr nur zweistellig
      lineText(t, sizeof(t), s, full);
      const size_t n = strlen(t);
      snprintf(t + n, sizeof(t) - n, "%s%s", n && half[0] ? " " : "", half);
      line_.set(t, look, false, 0);
      if (line_.width(t) <= W - 24) break;
    }
    for (int i = 0; i < W * TextLine::ROWS; i++) if (line_.lit(i) && textY_ + i / W >= 0) addLight(i % W, textY_ + i / W, line_.lit(i));
  }

private:

  float lampGap() const { return dh_ * .2f; }

  // Die dunklen Drähte der übrigen Ziffern und das Gitter davor
  void wires(Canvas& c, int cx) {
    for (int y = int(cy_ - dh_ / 2 - 6); y < cy_ + dh_ / 2 + 6; y++)
      for (int x = int(cx - dw_ / 2 - 5); x < cx + dw_ / 2 + 5; x++) {
        float wire = 0;
        for (int k = 0; k < 10; k++) wire += clampf((mask(k)[y * maskW() + x - cx + maskW() / 2] - 176) / 28.f, 0, 1);
        c.blend(x, y, {112, 76, 62}, clampf(wire * .45f, 0, 1) * .24f + (1 - mesh(x + .5f - cx, y + .5f)) * .06f);
      }
  }

  bool  big_ = true;
  float dw_ = 0, dh_ = 0, cy_ = 0, stroke_ = 1;
  char  sep_ = ':';
  static constexpr int TEXT = 24;                // Höhe von Wochentag und Datum
  int      textY_ = 0;
  WireLine line_;
  Path  path_[10];
  Glow  glow_, lamp_;
};

}  // namespace

Style* makeNixie() { return new NixieStyle(); }

}  // namespace rc
