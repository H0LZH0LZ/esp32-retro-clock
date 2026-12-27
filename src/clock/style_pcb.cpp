// Platine: Uhrzeit, Wochentag, Datum und Sekunden sitzen in den Bauteilen einer Leiterplatte. Jede Sekunde
// läuft ein Impuls über andere Leiterbahnen zur CPU. Eigene Zeichnung, Idee: PCBClock von VolosR.
// Die Platine wird nur bei Änderungen gezeichnet und aufgehoben. Bewegt werden Ziffern und Lichtpunkte.
#include <stdio.h>
#include <stdlib.h>
#include "fonts.h"
#include "segment.h"
#include "style.h"

namespace rc {
namespace {

const Rgb GOLD = {218, 168, 38}, DRILL = {12, 12, 14};
constexpr float SLOPE = .09f;                                  // Neigung der Ziffern

// Leiterbahnen: Anzahl der Punkte, dann x, y. Die ersten sechs laufen zur CPU und leuchten.
constexpr int LIVE = 6;
const int16_t TRACES[] = {
  7, 24, 97, 24, 108, 30, 114, 30, 150, 42, 162, 196, 162, 206, 152,
  7, 38, 97, 38, 108, 48, 118, 48, 146, 58, 156, 190, 156, 200, 146,
  7, 52, 97, 52, 108, 66, 122, 66, 140, 76, 150, 184, 150, 194, 140,
  5, 172, 97, 172, 104, 178, 110, 216, 110, 224, 118,
  2, 210, 131, 232, 131,
  2, 210, 125, 232, 125,
  6, 24, 29, 24, 18, 34, 8, 296, 8, 303, 15, 303, 17,
  5, 38, 29, 38, 20, 46, 12, 282, 12, 289, 19,
  5, 52, 29, 52, 23, 59, 16, 270, 16, 275, 21,
  5, 158, 29, 158, 24, 162, 20, 214, 20, 219, 20,
  5, 186, 97, 198, 85, 206, 85, 219, 72, 219, 66,
  2, 233, 66, 233, 78,
  3, 261, 66, 261, 72, 255, 78,
  5, 275, 66, 275, 76, 292, 93, 292, 112, 286, 118,
  3, 289, 66, 289, 72, 300, 83,
  4, 303, 66, 303, 76, 308, 81, 308, 86,
  2, 262, 92, 262, 100,
  4, 302, 104, 302, 118, 290, 131, 286, 131,
  4, 310, 104, 310, 130, 296, 144, 286, 144,
  3, 100, 97, 100, 106, 92, 114,
  2, 286, 152, 300, 152,
  0};
const int16_t ENDS[LIVE][2] = {{230, 152}, {230, 146}, {230, 140}, {232, 118}, {0, 0}, {0, 0}};   // letztes Stück bis zur CPU

enum Lamp : uint8_t { RESISTOR = LIVE, QUARTZ = LIVE + 3, LAMPS };

struct Dot { uint16_t at, base; uint8_t lamp, way, cover; };   // Bildpunkt, der leuchten kann; way: Weg entlang der Bahn
struct Cell { int x, y, w, h; float t; };                      // Ziffer: Lage, Größe, Strichstärke

Rgb plain(Rgb c) { return {uint8_t(c.r & ~7), uint8_t(c.g & ~3), uint8_t(c.b & ~7)}; }   // ohne Rasterung darstellbar

// Gleicher Farbton, eigene Sättigung und Helligkeit. limit: höchstens so hell, damit Weiß lesbar bleibt
Rgb tone(Rgb c, float saturation, float value, float gray, float limit) {
  const float hi = c.r > c.g ? (c.r > c.b ? c.r : c.b) : (c.g > c.b ? c.g : c.b);
  const float lo = c.r < c.g ? (c.r < c.b ? c.r : c.b) : (c.g < c.b ? c.g : c.b);
  const float k = hi > 0 ? clampf((hi - lo) / hi / .3f, 0, 1) : 0;                    // 0 = grau
  const float span = hi > lo ? hi - lo : 1, top = 255 * (gray + (value - gray) * k), s = saturation * k;
  const float r = top * (1 - s * (hi - c.r) / span), g = top * (1 - s * (hi - c.g) / span), b = top * (1 - s * (hi - c.b) / span);
  const float light = .3f * r + .59f * g + .11f * b, f = light > limit ? limit / light : 1;
  return plain({uint8_t(r * f), uint8_t(g * f), uint8_t(b * f)});
}

class PcbStyle : public Style {
public:
  PcbStyle() {
    base_ = static_cast<uint16_t*>(malloc(size_t(W) * H * 2));
    dot_ = static_cast<Dot*>(malloc(sizeof(Dot) * DOTS));
  }
  ~PcbStyle() override { free(base_); free(dot_); }
  bool ok() const override { return base_ && dot_; }

  bool draw(Canvas& c, const Scene& s, uint32_t, bool full) override {
    if (!ok()) return false;
    if (!ready_ || !sameBase(s, last_) || s.ampm != last_.ampm || strcmp(s.label, last_.label) || s.monthFirst != last_.monthFirst || !sameColors(s, last_)) {
      ready_ = true;
      place(s);
      face(s);
      full = true;
    }
    if (full) memcpy(c.px, base_, size_t(W) * H * 2);
    bool changed = full;
    for (int i = 0; i < s.count; i++) {
      if (!full && s.digit[i] == last_.digit[i]) continue;
      digit(c, cell_[i], s.digit[i]);
      changed = true;
    }
    if (full || s.sepOn != last_.sepOn) { separators(c, s); changed = true; }
    if (full || s.tick != last_.tick) { lights(c, s.tick); changed = true; }
    last_ = s;
    return changed;
  }

private:
  static constexpr int DOTS = 6000;

  // ---- Ziffern ----
  void place(const Scene& s) {
    if (s.sep != ':') {                                        // Datum: sechs kleinere Ziffern in U1
      for (int i = 0; i < 6; i++) cell_[i] = {13 + i * 26 + i / 2 * 10, 44, 22, 38, 4.8f};
      return;
    }
    static const uint8_t X[4] = {17, 57, 111, 151};
    for (int i = 0; i < 4; i++) cell_[i] = {X[i], 37, 34, 52, 6.6f};
    for (int i = 0; i < 2; i++) cell_[4 + i] = {241 + i * 19, 119, 15, 28, 3.4f};      // Sekunden in der CPU
  }

  void restore(Canvas& c, int x, int y, int w, int h) const {
    for (int j = y; j < y + h; j++) memcpy(c.px + j * W + x, base_ + j * W + x, size_t(w) * 2);
  }

  void digit(Canvas& c, const Cell& k, int8_t value) const {
    const int wide = k.w + int(k.h * SLOPE) + 1;
    restore(c, k.x, k.y, wide, k.h);
    if (value < 0) return;
    const SegmentShape shape = {float(k.w), float(k.h), k.t, k.t * .2f, .35f};
    for (int j = 0; j < k.h; j++)
      for (int i = 0; i < wide; i++) {
        const float y = j + .5f - k.h / 2.f, x = i + .5f - k.w / 2.f - (k.h / 2.f - y) * SLOPE;
        c.blend(k.x + i, k.y + j, ink_, clampf(.5f - shape.distance(DIGITS7[value], x, y, false), 0, 1));
      }
  }

  void separators(Canvas& c, const Scene& s) const {
    if (s.sep == ':') {
      restore(c, 97, 48, 13, 30);
      if (!s.sepOn) return;
      c.roundRect(101, 50, 6, 6, 0, ink_, ink_);
      c.roundRect(99, 70, 6, 6, 0, ink_, ink_);
      return;
    }
    for (int i = 1; i < 3; i++) {
      const float x = cell_[i * 2].x - 5;
      if (s.sep == '.') c.disc(x, 79, 2.3f, ink_);
      else if (s.sep == '-') c.line(x - 2, 63, x + 3, 63, 3, ink_);
      else c.line(x - 2, 81, x + 3, 45, 2, ink_);
    }
  }

  // ---- Licht ----
  void lights(Canvas& c, int tick) const {
    const int second = tick / 40, a = (second * 5 + second / 7) % LIVE, b = (a + 2 + second % 3) % LIVE;
    const float t = tick % 40 / 40.f, head = t * 1.5f, glow = clampf(1.3f - t * 1.7f, 0, 1);
    float level[LAMPS] = {};
    if (tick >= 0) {
      if (a < 3) level[RESISTOR + a] = glow;
      if (b < 3) level[RESISTOR + b] = glow;
      if (second % 5 == 0) level[QUARTZ] = glow;
    }
    for (int i = 0; i < dots_; i++) {
      const Dot& d = dot_[i];
      float k = 0;
      if (d.lamp >= LIVE) k = level[d.lamp];
      else if (tick >= 0 && (d.lamp == a || d.lamp == b)) {
        const float behind = head - d.way / 255.f;
        if (behind >= 0) k = clampf(1 - behind * 2, 0, 1);
      }
      if (k <= 0) { c.px[d.at] = d.base; continue; }
      const Rgb m = mix(unpack(d.base), lit_, k * d.cover / 255.f);
      c.px[d.at] = pack(m.r, m.g, m.b);
    }
  }

  void addDot(int x, int y, int lamp, float way, float cover) {
    if (dots_ >= DOTS || cover <= .02f || x < 0 || y < 0 || x >= W || y >= H) return;
    const int at = y * W + x;
    dot_[dots_++] = {uint16_t(at), base_[at], uint8_t(lamp), uint8_t(clampf(way, 0, 1) * 255), uint8_t(clampf(cover, 0, 1) * 255)};
  }

  // Alle Bildpunkte entlang einer Bahn, jeder nur einmal
  void collect(int lamp, const float (*p)[2], int n) {
    float total = 0, x0 = W, x1 = 0, y0 = H, y1 = 0;
    for (int i = 0; i < n; i++) {
      if (i) total += hypotf(p[i][0] - p[i - 1][0], p[i][1] - p[i - 1][1]);
      if (p[i][0] < x0) x0 = p[i][0];
      if (p[i][0] > x1) x1 = p[i][0];
      if (p[i][1] < y0) y0 = p[i][1];
      if (p[i][1] > y1) y1 = p[i][1];
    }
    for (int y = int(y0) - 2; y <= y1 + 2; y++)
      for (int x = int(x0) - 2; x <= x1 + 2; x++) {
        float best = 9, way = 0, before = 0;
        for (int i = 1; i < n; i++) {
          const float ax = p[i - 1][0], ay = p[i - 1][1], dx = p[i][0] - ax, dy = p[i][1] - ay, l = hypotf(dx, dy);
          const float u = clampf(((x + .5f - ax) * dx + (y + .5f - ay) * dy) / (l * l), 0, 1);
          const float d = hypotf(x + .5f - ax - u * dx, y + .5f - ay - u * dy);
          if (d < best) { best = d; way = before + u * l; }
          before += l;
        }
        addDot(x, y, lamp, way / total, 1.7f - best);
      }
  }

  // ---- Platine ----
  void box(Canvas& c, float x, float y, float w, float h, float radius, Rgb inside, float edge = 1.2f) const {
    c.roundRect(x, y, w, h, radius, ink_, ink_);
    c.roundRect(x + edge, y + edge, w - 2 * edge, h - 2 * edge, radius > edge ? radius - edge : 0, inside, inside);
  }
  static void ring(Canvas& c, float x, float y, float r = 2.9f) { c.disc(x, y, r, GOLD); c.disc(x, y, r * .42f, DRILL); }
  static void pad(Canvas& c, float x, float y, float w, float h) { c.roundRect(x - w / 2, y - h / 2, w, h, .8f, GOLD, GOLD); }
  static void label(Canvas& c, const Font& f, float x, float y, const char* t, Rgb ink) {   // Mitte der Großbuchstaben
    const Glyph* g = f.find('H');
    c.text(f, int(x - c.textWidth(f, t) / 2.f + .5f), int(y - g->y - g->h / 2.f + .5f), t, ink);
  }

  void face(const Scene& s) {
    Canvas c(base_);
    const Rgb p1 = s.primary;
    const int hi = p1.r > p1.g ? (p1.r > p1.b ? p1.r : p1.b) : (p1.g > p1.b ? p1.g : p1.b), lo = p1.r < p1.g ? (p1.r < p1.b ? p1.r : p1.b) : (p1.g < p1.b ? p1.g : p1.b);
    Rgb back, trace, panel;
    if (luma(p1) > 150 && (hi - lo) * 10 < hi * 3) {           // weiße Platine: Beschriftung und Leuchten dunkel
      back = plain(mix({0, 0, 0}, p1, .94f)); trace = plain(mix({0, 0, 0}, p1, .74f)); panel = plain(mix({0, 0, 0}, p1, .8f));
      ink_ = {24, 24, 26};
      lit_ = {0, 110, 235};
    } else {
      back = tone(p1, .95f, .34f, .08f, 52); trace = tone(p1, .9f, .6f, .25f, 92); panel = tone(p1, .92f, .68f, .28f, 88);
      ink_ = {246, 248, 250};
      lit_ = tone(p1, .55f, 1, .92f, 255);
    }
    if (!s.autoSecond) lit_ = readable(s.secondary, back, 60);
    c.fill(0, 0, W, H, back);
    dots_ = 0;
    const int16_t* p = TRACES;
    for (int i = 0; *p; i++) {
      float q[9][2];
      int n = *p++;
      for (int k = 0; k < n; k++, p += 2) { q[k][0] = p[0]; q[k][1] = p[1]; }
      if (i < LIVE && ENDS[i][0]) { q[n][0] = ENDS[i][0]; q[n][1] = ENDS[i][1]; n++; }
      for (int k = 1; k < n; k++) c.line(q[k - 1][0], q[k - 1][1], q[k][0], q[k][1], 1.5f, trace);
      if (i < LIVE) collect(i, q, n);
    }
    // U1: Uhrzeit
    box(c, 6, 24, 192, 78, 0, back, 1.8f);
    c.disc(13, 31, 2, ink_);
    static const uint8_t PINS[8] = {24, 38, 52, 144, 158, 172, 186, 100};
    for (int i = 0; i < 8; i++) { if (i < 7) ring(c, PINS[i], 30); ring(c, PINS[i], 96); }
    label(c, FONT_P, 100, 31, "U1", ink_);
    // U2: Wochentag
    box(c, 212, 23, 98, 38, 0, back);
    c.disc(212.5f, 42, 4, ink_);
    c.disc(212.5f, 42, 2.8f, back);
    c.fill(206, 36, 6, 12, back);
    for (int i = 0; i < 7; i++) { ring(c, 219 + i * 14, 20); ring(c, 219 + i * 14, 64); }
    pad(c, 219, 64, 5.8f, 5.8f);
    c.disc(219, 64, 1.2f, DRILL);
    char text[24] = "U2";
    if (s.showDay && s.weekday >= 0) {
      snprintf(text, sizeof(text), "%s", DAYS[s.english][s.weekday]);
      for (char* q = text; *q; q++) if (*q >= 'a' && *q <= 'z') *q = char(*q - 32);
    }
    label(c, s.showDay && s.weekday >= 0 ? FONT_S : FONT_P, 262.5f, 42, text, ink_);
    // Quarz, U3
    box(c, 222, 75, 56, 17, 8.5f, back);
    for (int y = 77; y < 90; y++) for (int x = 223; x < 277; x++)
      addDot(x, y, QUARTZ, 0, .5f - roundRectDistance(x + .5f, y + .5f, 223.2f, 76.2f, 53.6f, 14.6f, 7.3f));
    ring(c, 236, 83.5f, 3.6f);
    ring(c, 264, 83.5f, 3.6f);
    for (int i = 0; i < 3; i++) { pad(c, 298 + i * 6, 84, 3, 5); pad(c, 298 + i * 6, 105, 3, 5); }
    box(c, 294, 87, 20, 15, 0, back, 1);
    c.disc(297.5f, 98.5f, 1, ink_);
    // Datenfeld: Datum
    c.fill(92, 115, 118, 25, panel);
    label(c, FONT_P, 151, 108.5f, "DATA", trace);
    if (s.label[0]) snprintf(text, sizeof(text), "%.20s", s.caption);
    else if (s.sep != ':') snprintf(text, sizeof(text), "%s", s.english ? "Date" : "Datum");
    else if (s.day < 0 || s.month < 0) text[0] = 0;
    else if (!s.english) snprintf(text, sizeof(text), "%d. %s", s.day, MONTHS[0][s.month]);
    else if (s.monthFirst) snprintf(text, sizeof(text), "%s %d", MONTHS[1][s.month], s.day);
    else snprintf(text, sizeof(text), "%d %s", s.day, MONTHS[1][s.month]);
    label(c, FONT_S, 151, 127.5f, text, ink_);
    // CPU: Sekunden
    for (int i = 0; i < 8; i++) { pad(c, 233, 108 + i * 6.3f, 8, 3); pad(c, 285, 108 + i * 6.3f, 8, 3); }
    box(c, 237, 101, 44, 58, 0, back);
    c.disc(242, 154, 2, ink_);
    label(c, FONT_P, 259, 110, "CPU", ink_);
    // Widerstände und Kondensatoren
    for (int i = 0; i < 3; i++) {
      const int x = 30 + i * 18;
      box(c, x - 5, 119, 10, 22, 0, back, 1);
      for (int v = 120; v < 140; v++) for (int u = x - 4; u < x + 4; u++) addDot(u, v, RESISTOR + i, 0, 1);
      ring(c, x, 114.5f);
      ring(c, x, 145.5f);
    }
    c.disc(81, 113, 7, ink_);
    c.disc(81, 113, 6, back);
    pad(c, 78.5f, 113, 3.4f, 4.5f);
    pad(c, 83.5f, 113, 3.4f, 4.5f);
    label(c, FONT_P, 81, 126, "C1", ink_);
    box(c, 5, 112, 8, 16, 0, back, .8f);
    pad(c, 9, 116, 5.6f, 5);
    pad(c, 9, 124, 5.6f, 5);
    // Zwei Leuchtdioden: AM und PM
    for (int i = 0; i < 2; i++) {
      const int x = 8 + i * 13;
      c.disc(x, 145, 3.2f, ink_);
      if (s.ampm >= 0) {
        if (i != s.ampm) c.disc(x, 145, 2.3f, back);
        label(c, FONT_P, x, 155, i ? "PM" : "AM", i == s.ampm ? ink_ : trace);
      }
    }
    ring(c, 8, 10, 4);
    ring(c, 312, 162, 4);
    ring(c, 301, 152, 2.4f);
    // Was inzwischen ein Bauteil verdeckt, leuchtet nicht
    int n = 0;
    for (int i = 0; i < dots_; i++) if (base_[dot_[i].at] == dot_[i].base) dot_[n++] = dot_[i];
    dots_ = n;
  }

  uint16_t* base_ = nullptr;
  Dot*      dot_ = nullptr;
  int       dots_ = 0;
  bool      ready_ = false;
  Rgb       lit_ = {}, ink_ = {};             // Leuchten; Beschriftung und Ziffern
  Cell      cell_[6];
  Scene     last_;
};

}  // namespace

Style* makePcb() { return new PcbStyle(); }

}  // namespace rc
