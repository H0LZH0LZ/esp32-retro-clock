// Stromzähler: Zählwerk aus Walzen, bei denen die Nachbarziffern hervorlugen, darunter die Läuferscheibe
// (eine Umdrehung je Minute, rote Marke unter dem Strich = volle Minute) und ein Typenschild mit dem Datum.
// Das Zifferblatt wird nur bei Änderungen gezeichnet und aufgehoben, bewegt werden Walzen und Scheibe.
#include <stdlib.h>
#include "fonts.h"
#include "style.h"

namespace rc {
namespace {

const Rgb INK = {20, 20, 22}, RED = {214, 38, 26}, WHITE = {244, 242, 236}, DRUM = {17, 17, 19}, HOLE = {5, 5, 6};
constexpr float PI_F = 3.14159265f, STEP = PI_F / 5;         // zehn Ziffern je Walze
constexpr int   DISC_R = 92, DISC_ROWS = 6, MAX_ROWS = 86;

struct Wheel {
  int8_t   value = 0, mod = 10;                              // Ziffern auf der Walze: 0 bis mod-1
  int8_t   steps = 0;                                        // dreht gerade so viele Ziffern weiter, negativ = zurück
  bool     dash = false, hideZero = false;                   // Uhrzeit unbekannt; führende Null leer lassen
  uint32_t start = 0, time = 0;
};

class MeterStyle : public Style {
public:
  MeterStyle() { base_ = static_cast<uint16_t*>(malloc(size_t(W) * H * 2)); }
  ~MeterStyle() override { free(base_); }
  bool ok() const override { return base_; }

  bool draw(Canvas& c, const Scene& s, uint32_t now, bool full) override {
    if (!ok()) return false;
    const bool fresh = !count_ || !sameGeometry(s, last_);
    if (fresh || !sameBase(s, last_) || s.ampm != last_.ampm || strcmp(s.date, last_.date) || strcmp(s.label, last_.label)) {
      measure(s);
      face(s);
      full = true;
    }
    last_ = s;
    if (full) memcpy(c.px, base_, size_t(W) * H * 2);
    bool changed = full;
    for (int i = 0; i < count_; i++) {
      Wheel& w = wheel_[i];
      const bool dash = s.digit[i] == DASH, hide = s.digit[i] == BLANK || (w.hideZero && s.digit[i] > 0);
      const int8_t value = s.digit[i] < 0 || dash ? 0 : s.digit[i], mod = modulo(s, i);
      bool redraw = full;
      if (fresh || dash != w.dash || mod != w.mod) {          // andere Walze: steht sofort richtig
        w = Wheel();
        w.value = value; w.mod = mod; w.dash = dash;
        redraw = true;
      }
      if (hide != w.hideZero) { w.hideZero = hide; redraw = true; }
      if (w.steps && now - w.start >= w.time) { w.value = turned(w, w.steps); w.steps = 0; redraw = true; }
      if (!w.steps && w.value != value) {                     // auf dem kürzeren Weg, der Timer dreht also zurück
        const int forward = (value - w.value + w.mod) % w.mod;
        w.steps = int8_t(forward * 2 > w.mod ? forward - w.mod : forward);
        w.start = now;
        w.time = (i > 3 ? 380 : 620) + (abs(w.steps) - 1) * 130;
      }
      if (!w.steps && !redraw) continue;
      float t = w.steps ? clampf(float(now - w.start) / w.time, 0, 1) : 0;
      t = t * t * (3 - 2 * t);
      roll(c, i, w, w.value + w.steps * t);
      changed = true;
    }
    if (full || s.spin != spin_) { spin_ = s.spin; rotor(c); changed = true; }
    return changed;
  }

private:
  static int8_t turned(const Wheel& w, int by) { return int8_t(((w.value + by) % w.mod + w.mod) % w.mod); }

  static int8_t modulo(const Scene& s, int i) {
    if (i % 2 || s.sep != ':') return 10;
    if (i || s.label[0]) return i || s.count == 4 ? 6 : 10;
    return s.ampm < 0 ? 3 : 2;                                // Zehner der Stunden
  }

  void measure(const Scene& s) {
    count_ = s.count;
    const bool six = count_ == 6, big = !six && !s.line;
    cell_ = six ? 34 : 50;
    rows_ = big ? 86 : 72;
    font_ = big ? &METER_L : &METER_M;
    const int gap = six ? 7 : 9, pad = six ? 8 : 11, col = six ? 13 : 20;
    const int total = count_ * cell_ + count_ / 2 * gap + (count_ / 2 - 1) * col + 2 * pad;
    left_ = (W - total) / 2;
    width_ = total;
    top_ = s.line ? 7 : big ? 12 : 20;
    disc_ = s.line ? 119 : big ? 144 : 137;
    int x = left_ + pad;
    for (int i = 0; i < count_; i++) {
      x_[i] = x;
      x += cell_ + (i % 2 ? col : gap);
      if (i % 2 && i + 1 < count_) sep_[i / 2] = x - col / 2;
    }
    // Wölbung: Zu jeder Zeile gehören ein Winkel auf der Walze und eine Helligkeit
    const float r = rows_ / 2.f / sinf(26 * PI_F / 180);
    pitch_ = r * STEP;
    for (int j = 0; j < rows_; j++) {
      const float a = asinf((j + .5f - rows_ / 2.f) / r), l = cosf((a + .087f) * 3.1f), g = (a + .122f) / .07f;
      arc_[j] = a * r;
      light_[j] = powf(clampf(l, 0, 1), .75f) * .92f + .08f;
      gloss_[j] = 13 * expf(-g * g);
    }
  }

  // ---- unbewegtes Zifferblatt ----
  void face(const Scene& s) {
    Canvas c(base_);
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        const float u = (x - W / 2) / float(W), v = (y - H * .45f) / float(H);
        const int g = int(226 - 52 * (u * u + v * v));
        c.px[y * W + x] = packDither(x, y, g - 5, g, g - 7);
      }
    const int h = rows_ + 14;
    c.roundRect(left_, top_, width_, h, 4, INK, INK);
    const bool red = count_ == 6 && s.sep == ':';             // Sekunden: rotes Feld wie bei der Nachkommastelle
    if (red) {
      const int x = sep_[1];
      c.roundRect(x, top_, left_ + width_ - x, h, 4, RED, RED);
      c.fill(x, top_, 6, h, RED);
    }
    for (int i = 0; i < count_; i++) {
      const Rgb rim = red && i > 3 ? Rgb{120, 18, 12} : Rgb{78, 78, 82};
      c.roundRect(x_[i] - 1.6f, top_ + 5.4f, cell_ + 3.2f, rows_ + 3.2f, 5, rim, rim);
      c.roundRect(x_[i] - .6f, top_ + 6.4f, cell_ + 1.2f, rows_ + 1.2f, 4, HOLE, HOLE);
    }
    for (int i = 0; i < count_ / 2 - 1; i++) separator(c, s.sep, sep_[i]);
    // Ausschnitt für die Scheibe mit Ablesestrich, links und rechts Pfeile für die Drehrichtung
    for (int x = W / 2 - 98; x < W / 2 + 98; x++) column(c, x, lensTop(x), lensBottom(x));
    c.fill(W / 2 - 1, int(lensTop(W / 2)) - 5, 2, 6, INK);
    c.fill(26, disc_, 28, 2, INK);
    c.fill(266, disc_, 30, 2, INK);
    for (int x = 0; x < 16; x++) {
      const float k = 4.5f * (1 - (x + .5f) / 16), mid = disc_ + 1;
      column(c, 294 + x, mid - k, mid + k);
      const float tail = x < 12 ? 4.5f : 4.5f * (16 - x - .5f) / 4, notch = x < 4 ? 4.5f * (4 - x - .5f) / 4 : 0;
      column(c, 12 + x, mid - tail, mid - notch);
      column(c, 12 + x, mid + notch, mid + tail);
    }
    if (s.line) plate(c, s);
  }

  float lensTop(int x) const {
    const float t = fabsf(x + .5f - W / 2) / 98;
    return disc_ - 17 * (1 - powf(t, 2.4f));
  }
  float lensBottom(int x) const {
    const float t = fabsf(x + .5f - W / 2) / 98;
    return disc_ + 4 + 8 * (1 - powf(t, 6));
  }

  static void column(Canvas& c, int x, float a, float b) {   // senkrechter Strich mit weichen Enden
    for (int y = int(a); y <= int(b); y++) {
      const float k = clampf(b - y, 0, 1) - clampf(a - y, 0, 1);
      if (k > 0) c.blend(x, y, INK, k);
    }
  }

  void separator(Canvas& c, char sep, int x) const {
    const float r = count_ == 6 ? 2.6f : 3.6f, y = top_ + 7, mid = y + rows_ / 2.f;
    if (sep == ':') { c.disc(x, y + rows_ * .32f, r, WHITE); c.disc(x, y + rows_ * .68f, r, WHITE); }
    else if (sep == '.') c.disc(x, mid + font_->glyphs[0].h / 2.f - r, r, WHITE);
    else if (sep == '-') c.line(x - 3, mid, x + 3, mid, 3, WHITE);
    else c.line(x - 3, mid + 16, x + 3, mid - 16, 2.4f, WHITE);
  }

  static void screw(Canvas& c, float x, float y) {
    c.disc(x, y, 5, {120, 120, 122});
    c.disc(x, y, 4.2f, {196, 196, 198});
    c.disc(x, y, 1.7f, {40, 40, 42});
  }

  static void plate(Canvas& c, const Scene& s) {
    const int y = 138, h = 24;
    c.roundRect(34, y, 252, h, 2, {150, 150, 152}, {150, 150, 152});
    c.roundRect(35.3f, y + 1.3f, 249.4f, h - 2.6f, 1.5f, INK, INK);
    screw(c, 47, y + 12);
    screw(c, W - 47, y + 12);
    struct Field { const char* text; int w; Rgb back, ink; } f[3];
    int n = 0, total = 0;
    if (s.label[0]) f[n++] = {s.label, 98, {236, 236, 232}, INK};
    else {
      if (s.showDay) f[n++] = {s.weekday >= 0 ? SHORT_DAYS[s.english][s.weekday] : "", 40, {188, 188, 186}, INK};
      if (s.showDate) f[n++] = {s.date, 94, {236, 236, 232}, INK};
      const char* note = s.ampm >= 0 ? (s.ampm ? "PM" : "AM") : s.sep != ':' ? "" : s.english ? "60 s/rev" : "60 s/U";
      if (note[0]) f[n++] = {note, c.textWidth(FONT_S, note), INK, s.ampm >= 0 ? WHITE : Rgb{190, 190, 188}};
    }
    for (int i = 0; i < n; i++) total += f[i].w + (i ? 9 : 0);
    int x = (W - total) / 2;
    for (int i = 0; i < n; i++) {
      if (f[i].back.r != INK.r) c.roundRect(x, y + 4, f[i].w, 16, 1, f[i].back, f[i].back);
      c.text(FONT_S, x + (f[i].w - c.textWidth(FONT_S, f[i].text)) / 2, y + 12 - CAP_S / 2 - CAP_S_TOP, f[i].text, f[i].ink);
      x += f[i].w + 9;
    }
  }

  // ---- Walzen ----
  // Deckung der Ziffer, y vom Mittelpunkt aus, zwischen zwei Zeilen gemittelt
  static float ink(const Font& f, const Glyph& g, int x, float y) {
    y += g.h / 2.f - .5f;
    const float base = floorf(y);
    const int j = int(base);
    return (f.alpha(g, x, j) + (f.alpha(g, x, j + 1) - f.alpha(g, x, j)) * (y - base)) / 15.f;
  }

  void roll(Canvas& c, int index, const Wheel& w, float pos) const {
    const bool scale = count_ == 6 && index == 5 && last_.sep == ':';   // Teilstriche neben den Sekunden
    const int x0 = x_[index], y0 = top_ + 7;
    for (int j = 0; j < rows_; j++) {
      const float v = pos + arc_[j] / pitch_, item = floorf(v + .5f), y = (v - item) * pitch_;
      const int digit = ((int(item) % w.mod) + w.mod) % w.mod;
      const Glyph* g = w.dash || (w.hideZero && !digit) ? nullptr : &font_->glyphs[digit];
      const int gx = g ? (cell_ - g->w) / 2 - (scale ? 2 : 0) : 0;
      int tick = 0;
      if (scale) {
        const float m = v * 10, near = floorf(m + .5f);
        if (fabsf(m - near) * pitch_ < 5) tick = int(near) % 5 ? 3 : 5;
      }
      const int edge = j < rows_ - 1 - j ? j : rows_ - 1 - j;
      for (int i = 0; i < cell_; i++) {
        float a = g ? ink(*font_, *g, i - gx, y) : w.dash && fabsf(y) < 3 && i > 11 && i < cell_ - 12 ? 1 : 0;
        if (i >= cell_ - 1 - tick && i < cell_ - 1) a = .9f;
        const int side = i < cell_ - 1 - i ? i : cell_ - 1 - i;
        float l = light_[j] * (side == 0 ? .7f : side == 1 ? .95f : 1);
        if (edge + side < 3) l *= edge + side < 2 ? 0 : .5f;  // runde Ecken des Fensters
        const float o = gloss_[j] * (l > 0);
        const Rgb p = mix(DRUM, WHITE, a);
        c.px[(y0 + j) * W + x0 + i] = packDither(x0 + i, y0 + j, int(p.r * l + o), int(p.g * l + o), int(p.b * l + o));
      }
    }
  }

  // ---- Läuferscheibe, von der Kante gesehen ----
  static float ridge(float p) { const float f = floorf(p), r = p - f; return f * .7f + (r > .3f ? r - .3f : 0); }

  void rotor(Canvas& c) const {
    const float turn = spin_ / 1200.f;                        // Umdrehungen seit der vollen Minute
    for (int x = W / 2 - DISC_R; x < W / 2 + DISC_R; x++) {
      const float k = (x + .5f - W / 2) / DISC_R, a = asinf(k) / (2 * PI_F), cosa = sqrtf(1 - k * k);
      const float span = 1 / (2 * PI_F * DISC_R * cosa);      // so viel Umfang liegt in dieser Spalte
      const float p = (a - turn) * 180, d = span * 180;
      const float groove = (ridge(p + d / 2) - ridge(p - d / 2)) / d;
      float off = a - turn;
      off = fabsf(off - floorf(off + .5f));
      const float red = clampf((.032f - off) / span + .5f, 0, 1), l = (.45f + .55f * cosa) * (.5f + .55f * groove);
      const Rgb q = mix({232, 214, 160}, {214, 40, 28}, red);
      for (int j = 0; j < DISC_ROWS; j++) {
        const int y = disc_ - 2 + j;
        if (y < lensTop(x) + 1 || y + 1 > lensBottom(x)) continue;
        c.px[y * W + x] = packDither(x, y, int(clampf(q.r * l, 0, 255)), int(clampf(q.g * l, 0, 255)), int(clampf(q.b * l, 0, 255)));
      }
    }
  }

  uint16_t*   base_ = nullptr;
  const Font* font_ = nullptr;
  int   count_ = 0, cell_ = 0, rows_ = 0, left_ = 0, width_ = 0, top_ = 0, disc_ = 0, spin_ = 0;
  int   x_[6] = {}, sep_[2] = {};
  float pitch_ = 1, arc_[MAX_ROWS] = {}, light_[MAX_ROWS] = {}, gloss_[MAX_ROWS] = {};
  Scene last_;
  Wheel wheel_[6];
};

}  // namespace

Style* makeMeter() { return new MeterStyle(); }

}  // namespace rc
