// Klappen (Split-Flap): dunkle Tafeln mit Mittelspalt. Ändert sich eine Ziffer, fällt die obere
// Hälfte nach vorn, die untere Hälfte der neuen Ziffer klappt auf und federt kurz nach.
#include "fonts.h"
#include "style.h"

namespace rc {
namespace {

struct Colors { Rgb topA, topB, botA, botB, ink; };
const Colors COLOR[4] = {
  {{54, 54, 58}, {38, 38, 41}, {31, 31, 34}, {44, 44, 48}, {244, 242, 234}},       // schwarz
  {{250, 248, 240}, {228, 226, 218}, {214, 212, 204}, {238, 236, 228}, {24, 24, 28}},   // weiß
  {{30, 66, 140}, {20, 48, 110}, {16, 40, 94}, {24, 56, 122}, {250, 250, 250}},    // blau
  {{54, 54, 58}, {38, 38, 41}, {31, 31, 34}, {44, 44, 48}, {255, 208, 40}},        // gelbe Ziffern
};
const Rgb BACK_TOP = {17, 17, 20}, BACK_BOTTOM = {8, 8, 10};

constexpr float FALL_MS = 380, BOUNCE_MS = 260, STAGGER_MS = 45, PI_F = 3.14159265f;
constexpr int   OVERHANG = 3;                 // so weit ragt die Klappe beim Fallen seitlich hinaus

struct Flap {
  int8_t   from = BLANK, to = BLANK;
  bool     moving = false;
  uint32_t start = 0;
};

class FlapStyle : public Style {
public:
  bool draw(Canvas& c, const Scene& s, uint32_t now, bool full) override {
    if (s.count != count_) {                  // andere Ansicht: alle Klappen beginnen leer
      count_ = s.count;
      for (Flap& f : flap_) f = Flap();
    }
    full |= !sameBase(s, last_) || s.ampm != last_.ampm;
    last_ = s;
    if (full) background(c, s);
    const Layout l = layout();
    bool changed = full;
    int order = 0;
    for (int i = count_ - 1; i >= 0; i--) {
      Flap& f = flap_[i];
      if (f.moving && int32_t(now - f.start) >= int32_t(FALL_MS + BOUNCE_MS)) {
        f.moving = false;
        f.from = f.to;
        cell(c, s, l.x[i], f, 0);
        changed = true;
      }
      if (!f.moving && f.to != s.digit[i]) {
        f.from = f.to;
        f.to = s.digit[i];
        f.moving = true;
        f.start = now + uint32_t(order++ * STAGGER_MS);   // rechts zuerst, wie von einer Welle bewegt
      }
      if (f.moving || full) {
        const int32_t t = int32_t(now - f.start);
        cell(c, s, l.x[i], f, f.moving && t > 0 ? angle(float(t)) : 0);
        changed = true;
      }
    }
    return changed;
  }

private:
  Layout layout() const { return count_ == 4 ? Layout(4, 68, 5, 24) : Layout(6, 45, 4, 14); }
  int top() const { return count_ == 4 ? 18 : 60; }
  int height() const { return count_ == 4 ? 134 : 92; }

  // Öffnungswinkel 0..180°: beschleunigt fallend, danach zweimal kurz angehoben
  static float angle(float t) {
    if (t < FALL_MS) { const float x = t / FALL_MS; return 180 * x * (0.25f + 0.75f * x); }
    const float x = (t - FALL_MS) / BOUNCE_MS;
    return 180 - 16 * fabsf(sinf(x * 2 * PI_F)) * (1 - x) * (1 - x);
  }

  static Rgb backAt(int y) { return mix(BACK_TOP, BACK_BOTTOM, float(y) / H); }

  void background(Canvas& c, const Scene& s) {
    for (int y = 0; y < H; y++) {
      const Rgb b = backAt(y);
      for (int x = 0; x < W; x++) c.px[y * W + x] = packDither(x, y, b.r, b.g, b.b);
    }
    const Layout l = layout();
    const Colors& k = COLOR[s.color & 3];
    const Rgb mark = s.color == 3 ? k.ink : Rgb{214, 212, 204};
    const float mid = top() + height() / 2.f, d = count_ == 4 ? 1.f : .62f;
    for (int i = 0; i < count_ / 2 - 1; i++) {
      const float x = l.sepX[i];
      if (s.sep == ':') { c.disc(x, mid - 24 * d, 5.5f * d, mark); c.disc(x, mid + 24 * d, 5.5f * d, mark); }
      else if (s.sep == '.') c.disc(x, mid + 52 * d, 5.5f * d, mark);
      else if (s.sep == '/') c.line(x - 3, mid + 20, x + 3, mid - 20, 2.4f, mark);
      else c.line(x - 3, mid, x + 3, mid, 2.6f, mark);
    }
    if (s.ampm >= 0 && count_ == 4) c.text(FONT_S, l.x[0] + 2, -1, s.ampm ? "PM" : "AM", {190, 190, 196});
    if (count_ == 6 && s.caption[0]) {        // Schild über den Klappen
      const int w = l.x[5] + l.cellW - l.x[0];
      c.roundRect(l.x[0], 14, w, 36, 5, k.topA, k.botA);
      c.text(FONT_M, (W - c.textWidth(FONT_M, s.caption)) / 2, 32 - FONT_M.height / 2, s.caption, k.ink);
      if (s.ampm >= 0) c.text(FONT_S, l.x[0] + 10, 32 - FONT_S.height / 2, s.ampm ? "PM" : "AM", k.ink, .8f);
    }
  }

  // Deckung der Ziffer an einem Punkt der Tafel, zwischen den Rasterpunkten gemittelt
  float ink(int8_t digit, float x, float y) const {
    const bool big = count_ == 4;
    if (digit == BLANK) return 0;
    if (digit == DASH) {
      const float w = layout().cellW, dx = fabsf(x - w / 2) - w * .2f, dy = fabsf(y - height() * .5f) - (big ? 9 : 6);
      return clampf(.5f - (dx > dy ? dx : dy), 0, 1);
    }
    const Font& f = big ? FLAP_L : FLAP_S;
    const Glyph& g = f.glyphs[digit];
    const float gx = x - (layout().cellW - g.w) / 2 - .5f, gy = y - (height() - g.h) / 2 - .5f;
    if (gx < -1 || gy < -1 || gx > g.w || gy > g.h) return 0;
    const int ix = int(floorf(gx)), iy = int(floorf(gy));
    const float fx = gx - ix, fy = gy - iy;
    const float a = f.alpha(g, ix, iy) * (1 - fx) + f.alpha(g, ix + 1, iy) * fx;
    const float b = fy > 0 ? f.alpha(g, ix, iy + 1) * (1 - fx) + f.alpha(g, ix + 1, iy + 1) * fx : a;
    return (a * (1 - fy) + b * fy) / 15;
  }

  // Eine Tafelhälfte, um das Scharnier auf den Anteil k gestaucht. stand 0..1: wie weit sie dem
  // Betrachter entgegensteht (dann wirkt sie etwas breiter)
  void half(Canvas& c, const Scene& s, int x0, int8_t digit, bool upper, float k, float stand, float light) {
    const Colors& col = COLOR[s.color & 3];
    const int h2 = height() / 2, w = layout().cellW, mid = top() + h2;
    const float len = (h2 - 1) * k;           // 1 Punkt Spalt je Hälfte
    const Rgb a = upper ? col.topA : col.botA, b = upper ? col.topB : col.botB;
    const int n = int(ceilf(len));
    for (int r = 0; r < n; r++) {             // r = Abstand vom Scharnier in Bildzeilen
      const int y = upper ? mid - 2 - r : mid + 1 + r;
      if (y < 0 || y >= H) continue;
      const float cover = clampf(len - r, 0, 1);
      const float rs = clampf((r + .5f) / k, 0, h2 - 1.f);          // Abstand auf der Tafel
      const float sy = upper ? h2 - 1 - rs : h2 + 1 + rs;           // Zeile auf der ganzen Tafel
      const float wide = 1 + .085f * stand * rs / h2, sw = w * wide;
      const float left = x0 + (w - sw) / 2, edge = h2 - 1 - rs;
      Rgb face = mix(a, b, upper ? sy / h2 : (sy - h2) / h2);
      if (stand > .05f && len - r < 1.6f) face = mix(face, {255, 255, 255}, .22f);   // Kante der Klappe
      else if (upper && k > .99f && edge < 1) face = mix(face, {255, 255, 255}, .16f);
      uint16_t* row = c.px + y * W;
      if (stand == 0 && edge >= 6 && digit != DASH) { flat(row, x0, y, int(sy), digit, face, col.ink, light); continue; }
      const int xa = clampi(int(floorf(left)), 0, W - 1), xb = clampi(int(ceilf(left + sw)), 0, W);
      for (int x = xa; x < xb; x++) {
        const float px = (x + .5f - left) / wide;                   // Lage auf der Tafel
        float in = clampf((px < w - px ? px : w - px) * wide + .5f, 0, 1) * cover;
        const float cx = px < 6 ? 6 - px : px > w - 6 ? px - w + 6 : 0, cy = edge < 6 ? 6 - edge : 0;
        if (cx > 0 && cy > 0) in *= clampf(6.5f - sqrtf(cx * cx + cy * cy), 0, 1);
        if (in <= 0) continue;
        const float i = ink(digit, px, sy);
        float cr = face.r + (col.ink.r - face.r) * i, cg = face.g + (col.ink.g - face.g) * i, cb = face.b + (col.ink.b - face.b) * i;
        cr *= light; cg *= light; cb *= light;
        if (in < 1) {
          const Rgb o = unpack(row[x]);
          cr = o.r + (cr - o.r) * in; cg = o.g + (cg - o.g) * in; cb = o.b + (cb - o.b) * in;
        }
        row[x] = packDither(x, y, clampi(int(cr), 0, 255), clampi(int(cg), 0, 255), clampi(int(cb), 0, 255));
      }
    }
  }

  // Ruhende Zeile ohne Verzerrung: die 16 Farbstufen vorab, dann nur noch nachschlagen
  void flat(uint16_t* row, int x0, int y, int sy, int8_t digit, Rgb face, Rgb inkColor, float light) const {
    Rgb step[16];
    for (int i = 0; i < 16; i++) {
      const Rgb m = mix(face, inkColor, i / 15.f);
      step[i] = {uint8_t(m.r * light), uint8_t(m.g * light), uint8_t(m.b * light)};
    }
    const Font& f = count_ == 4 ? FLAP_L : FLAP_S;
    const Glyph* g = digit >= 0 ? &f.glyphs[digit] : nullptr;
    const int w = layout().cellW, gx = g ? (w - g->w) / 2 : 0, gy = g ? sy - (height() - g->h) / 2 : 0;
    for (int i = 0; i < w; i++) {
      const Rgb& p = step[g ? f.alpha(*g, i - gx, gy) : 0];
      row[x0 + i] = packDither(x0 + i, y, p.r, p.g, p.b);
    }
  }

  void cell(Canvas& c, const Scene& s, int x0, const Flap& f, float deg) {
    const int w = layout().cellW, mid = top() + height() / 2;
    const int xa = x0 - OVERHANG < 0 ? 0 : x0 - OVERHANG, xb = x0 + w + OVERHANG > W ? W : x0 + w + OVERHANG;
    // Hintergrund nur so breit, wie die Klappe ragt, damit Trennzeichen und Nachbarn stehen bleiben
    for (int y = top() - 2; y < top() + height() + 2; y++) {
      const Rgb b = backAt(y);
      for (int x = xa; x < xb; x++) if (x < x0 || x >= x0 + w || deg == 0 || y == mid || y == mid - 1 || y < top() + 7 || y >= top() + height() - 7) {
        c.px[y * W + x] = packDither(x, y, b.r, b.g, b.b);
      }
    }
    const float stand = sinf(deg * PI_F / 180), turn = fabsf(cosf(deg * PI_F / 180));
    // Neue Ziffer oben, noch im Schatten der fallenden Klappe
    const int8_t rest = f.moving ? f.to : f.from;
    if (deg > 0) {
      half(c, s, x0, f.to, true, 1, 0, deg < 90 ? .45f + .55f * deg / 90 : 1);
      if (deg < 90) {
        half(c, s, x0, f.from, false, 1, 0, 1 - .25f * stand);
        if (turn > .02f) half(c, s, x0, f.from, true, turn, stand, 1 - .5f * stand);
      } else {
        half(c, s, x0, f.from, false, 1, 0, 1 - .55f * (1 - stand * .55f));
        if (turn > .02f) half(c, s, x0, f.to, false, turn, stand, 1 + .18f * stand);
      }
    } else {
      const int8_t still = f.moving ? f.from : rest;   // wartet noch auf ihren Einsatz
      half(c, s, x0, still, true, 1, 0, 1);
      half(c, s, x0, still, false, 1, 0, 1);
    }
    // Scharniere links und rechts im Mittelspalt
    for (int side = 0; side < 2; side++)
      c.roundRect(side ? x0 + w - 4.f : x0, mid - 7.f, 4, 14, 1, {112, 112, 118}, {60, 60, 66});
  }

  int   count_ = 0;
  Scene last_;
  Flap flap_[6];
};

}  // namespace

Style* makeFlap() { return new FlapStyle(); }

}  // namespace rc
