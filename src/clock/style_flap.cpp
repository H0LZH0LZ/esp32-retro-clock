// Klappen (Split-Flap): dunkle Tafeln mit Mittelspalt. Ändert sich eine Ziffer, fällt die obere
// Hälfte nach vorn, die untere Hälfte der neuen Ziffer klappt auf und federt kurz nach. Wie am
// Bahnhof blättern die Ziffern durch die Zwischenwerte. Wochentag, Tag und Monat sind eigene Klappen.
#include <stdio.h>
#include "fonts.h"
#include "style.h"

namespace rc {
namespace {

struct Colors { Rgb topA, topB, botA, botB, ink; };
// Aus einer Farbe: oben heller, unter dem Spalt am dunkelsten. Ohne eigene Schriftfarbe: schwarz auf hellen Klappen, sonst weiß
Colors shades(Rgb c, bool automatic, Rgb ink) {
  float l = luma(c), up = 0;
  if (l < 54) { up = 54 - l; l = 54; }                          // sonst verschwinden die Klappen im Hintergrund
  const float k = clampf((l - 54) / 176, 0, 1);
  auto dim = [&](float dark, float light) {
    const float f = dark + (light - dark) * k;
    return Rgb{uint8_t(clampf((c.r + up) * f + .5f, 0, 255)), uint8_t(clampf((c.g + up) * f + .5f, 0, 255)), uint8_t(clampf((c.b + up) * f + .5f, 0, 255))};
  };
  const Rgb face = dim(.85f, .95f);
  if (automatic) ink = l > 125 ? Rgb{26, 25, 24} : Rgb{244, 244, 240};
  else ink = readable(ink, face, 75);
  return {dim(1, 1), dim(.704f, .93f), dim(.58f, .87f), dim(.82f, .95f), ink};
}
const Rgb BACK_TOP = {17, 17, 20}, BACK_BOTTOM = {8, 8, 10};

constexpr float FALL_MS = 380, BOUNCE_MS = 260, STAGGER_MS = 45, QUICK_MS = 95, PI_F = 3.14159265f;
constexpr int   PLATE = 33;                    // Höhe der Klappen mit Wochentag und Datum
constexpr int   OVERHANG = 3;                 // so weit ragt die Klappe beim Fallen seitlich hinaus

struct Flap {
  int8_t   from = BLANK, to = BLANK;
  bool     moving = false, quick = false;   // quick: nur ein Zwischenwert, fällt schnell und federt nicht
  uint32_t start = 0;
};

enum Role : uint8_t { NONE, HALF, DAY, DOM, MONTH, LABEL };   // AM/PM, Wochentag, Tag, Monat, Timer

struct Plate {                              // Klappe mit Text
  Role     role = NONE;
  int      x = 0, w = 0;
  char     from[14] = "", to[14] = "";
  bool     moving = false;
  uint32_t start = 0;
};

struct Tile {                               // was gerade gezeichnet wird: Ziffer oder Text
  int x, w, top, h;
  int8_t digit;
  const uint8_t* mask;                      // Deckung des Textes (0..15), W Punkte je Zeile; nullptr = Ziffer
};

class FlapStyle : public Style {
public:
  bool draw(Canvas& c, const Scene& s, uint32_t now, bool full) override {
    Role roles[4];
    const int parts = arrange(s, roles);
    bool same = count_ && sameGeometry(s, last_) && parts == plates_;
    for (int i = 0; same && i < parts; i++) same = plate_[i].role == roles[i];
    if (!same) {                                // andere Aufteilung: alle Klappen beginnen leer
      count_ = s.count;
      line_ = s.line;
      for (Flap& f : flap_) f = Flap();
      place(c, s, roles, parts);
      full = true;
    }
    if (full || !sameColors(s, last_)) { color_ = shades(s.primary, s.autoSecond, s.secondary); full = true; }
    full |= s.sep != last_.sep || (!line_ && s.ampm != last_.ampm);
    last_ = s;
    if (full) background(c, s);
    const Layout l = layout();
    bool changed = full;
    int order = 0;
    for (int i = count_ - 1; i >= 0; i--) {
      Flap& f = flap_[i];
      if (f.moving && int32_t(now - f.start) >= int32_t(f.quick ? QUICK_MS : FALL_MS + BOUNCE_MS)) {
        f.moving = false;
        f.from = f.to;
        cell(c, l.x[i], f, 0);
        changed = true;
      }
      if (!f.moving && f.to != s.digit[i]) {
        f.from = f.to;
        f.to = next(f.from, s.digit[i], s.flip);
        const bool again = f.quick;                       // blättert schon: ohne Pause weiter
        f.quick = f.to != s.digit[i];
        f.moving = true;
        f.start = now + (again ? 0 : uint32_t(order++ * STAGGER_MS));   // rechts zuerst, wie von einer Welle bewegt
      }
      if (f.moving || full) {
        const int32_t t = int32_t(now - f.start);
        cell(c, l.x[i], f, f.moving && t > 0 ? (f.quick ? 180 * float(t) / QUICK_MS : angle(float(t))) : 0);
        changed = true;
      }
    }
    for (int i = plates_ - 1; i >= 0; i--) changed |= turn(c, s, plate_[i], now, full, i);
    return changed;
  }

private:
  // Nächste Klappe auf dem Weg zum Ziel: leer, 0, 1 ... 9, 0 ...
  static int8_t next(int8_t from, int8_t target, bool flip) {
    if (!flip || target < 0 || target == DASH || from == DASH) return target;
    return from == BLANK ? 0 : int8_t((from + 1) % 10);
  }

  // Welche Textklappen es gibt, von links nach rechts
  static int arrange(const Scene& s, Role* r) {
    if (!s.line) return 0;
    int n = 0;
    if (s.label[0]) { r[n++] = LABEL; return n; }
    if (s.ampm >= 0) r[n++] = HALF;
    if (s.showDay) r[n++] = DAY;
    if (s.showDate) { r[n++] = s.monthFirst ? MONTH : DOM; r[n++] = s.monthFirst ? DOM : MONTH; }
    return n;
  }
  static const char* textOf(const Scene& s, Role r, char* buffer, size_t size) {
    switch (r) {
      case HALF:  return s.ampm ? "PM" : "AM";
      case DAY:   return s.weekday >= 0 ? DAYS[s.english][s.weekday] : "";
      case MONTH: return s.month >= 0 ? MONTHS[s.english][s.month] : "";
      case DOM:
        if (s.day < 0) return "";
        snprintf(buffer, size, s.english ? "%d" : "%d.", s.day);
        return buffer;
      case LABEL: return s.caption;
      default:    return "";
    }
  }
  // Feste Breiten nach dem längsten Text, der Rest wird gleichmäßig verteilt
  void place(const Canvas& c, const Scene& s, const Role* r, int n) {
    const Layout l = layout();
    const int left = l.x[0], total = l.x[count_ - 1] + l.cellW - left;
    int need[4] = {}, sum = (n - 1) * 5;
    for (int i = 0; i < n; i++) {
      int w = c.textWidth(r[i] == HALF ? FONT_S : FONT_M, r[i] == DOM ? "28." : r[i] == HALF ? "PM" : r[i] == LABEL ? s.caption : "");
      if (r[i] == DAY) for (const char* t : DAYS[s.english]) { const int k = c.textWidth(FONT_M, t); if (k > w) w = k; }
      if (r[i] == MONTH) for (const char* t : MONTHS[s.english]) { const int k = c.textWidth(FONT_M, t); if (k > w) w = k; }
      sum += need[i] = w;
    }
    plates_ = n;
    int x = left;
    for (int i = 0; i < n; i++) {
      plate_[i] = Plate();
      plate_[i].role = r[i];
      plate_[i].x = x;
      plate_[i].w = i == n - 1 ? left + total - x : need[i] + (total - sum) / n;
      x += plate_[i].w + 5;
    }
  }

  bool turn(Canvas& c, const Scene& s, Plate& p, uint32_t now, bool full, int order) {
    char buffer[8];
    const char* want = textOf(s, p.role, buffer, sizeof(buffer));
    bool changed = full;
    if (p.moving && int32_t(now - p.start) >= int32_t(FALL_MS + BOUNCE_MS)) {
      p.moving = false;
      memcpy(p.from, p.to, sizeof(p.from));
      changed = true;
    }
    if (!p.moving && strcmp(p.to, want)) {
      snprintf(p.to, sizeof(p.to), "%.13s", want);
      p.moving = true;
      p.start = now + uint32_t((plates_ - 1 - order) * STAGGER_MS * 2);
    }
    if (!p.moving && !changed) return false;
    const int32_t t = int32_t(now - p.start);
    rasterize(p, p.from, mask_[0]);
    rasterize(p, p.to, mask_[1]);
    Tile a = {p.x, p.w, gap(), PLATE, BLANK, mask_[0]}, b = a;
    b.mask = mask_[1];
    tile(c, a, b, p.moving, p.moving && t > 0 ? angle(float(t)) : 0);
    return true;
  }

  static void rasterize(const Plate& p, const char* text, uint8_t* mask) {
    memset(mask, 0, W * PLATE);
    const Font& f = p.role == HALF ? FONT_S : FONT_M;
    int w = 0;
    for (const char* q = text; *q;) if (const Glyph* g = f.find(nextUtf8(q))) w += g->advance;
    int x = (p.w - w) / 2;
    for (const char* q = text; *q;) {
      const Glyph* g = f.find(nextUtf8(q));
      if (!g) continue;
      for (int j = 0; j < g->h; j++)
        for (int i = 0; i < g->w; i++) {
          const int px = x + g->x + i, py = PLATE / 2 - f.height / 2 + g->y + j;
          if (px >= 0 && px < W && py >= 0 && py < PLATE && f.alpha(*g, i, j)) mask[py * W + px] = uint8_t(f.alpha(*g, i, j));
        }
      x += g->advance;
    }
  }

  Layout layout() const { return count_ == 4 ? Layout(4, 68, 5, 20) : Layout(6, 45, 4, 14); }
  int top() const { return line_ ? H - gap() - height() : (H - height()) / 2; }
  int height() const { return count_ == 6 ? 92 : line_ ? 110 : 134; }
  int gap() const { return (H - PLATE - height()) / 3; }       // Rand oben, zwischen Schild und Klappen, unten
  const Font& font() const { return count_ == 6 ? FLAP_S : line_ ? FLAP_M : FLAP_L; }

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
    const Rgb mark = {214, 212, 204};
    const float mid = top() + height() / 2.f, d = count_ == 4 ? height() / 134.f : .62f;
    for (int i = 0; i < count_ / 2 - 1; i++) {
      const float x = l.sepX[i];
      if (s.sep == ':') { c.disc(x, mid - 24 * d, 5.5f * d, mark); c.disc(x, mid + 24 * d, 5.5f * d, mark); }
      else if (s.sep == '.') c.disc(x, mid + 52 * d, 5.5f * d, mark);
      else if (s.sep == '/') c.line(x - 3, mid + 20, x + 3, mid - 20, 2.4f, mark);
      else c.line(x - 3, mid, x + 3, mid, 2.6f, mark);
    }
    const char* half = s.ampm < 0 ? "" : s.ampm ? "PM" : "AM";
    if (!line_) c.text(FONT_S, l.x[0] + 2, top() - 19, half, {190, 190, 196});
  }

  // Deckung der Ziffer an einem Punkt der Tafel, zwischen den Rasterpunkten gemittelt
  float ink(const Tile& t, float x, float y) const {
    if (t.mask) {
      const int ix = clampi(int(floorf(x - .5f)), 0, W - 2), iy = clampi(int(floorf(y - .5f)), 0, PLATE - 2);
      const float fx = clampf(x - .5f - ix, 0, 1), fy = clampf(y - .5f - iy, 0, 1);
      const uint8_t* m = t.mask + iy * W + ix;
      return ((m[0] * (1 - fx) + m[1] * fx) * (1 - fy) + (m[W] * (1 - fx) + m[W + 1] * fx) * fy) / 15;
    }
    const int8_t digit = t.digit;
    if (digit == BLANK) return 0;
    if (digit == DASH) {
      const float w = layout().cellW, dx = fabsf(x - w / 2) - w * .2f, dy = fabsf(y - height() * .5f) - (count_ == 4 ? 9 : 6);
      return clampf(.5f - (dx > dy ? dx : dy), 0, 1);
    }
    const Font& f = font();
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
  void half(Canvas& c, const Tile& t, bool upper, float k, float stand, float light) {
    const Colors& col = color_;
    const int h2 = t.h / 2, w = t.w, x0 = t.x, mid = t.top + h2;
    const int slit = t.mask ? 0 : 1;          // Spalt: bei Ziffern zwei Punkte, bei Text nur einer
    const float len = (h2 - slit) * k;
    const Rgb a = upper ? col.topA : col.botA, b = upper ? col.topB : col.botB;
    const int n = int(ceilf(len));
    for (int r = 0; r < n; r++) {             // r = Abstand vom Scharnier in Bildzeilen
      const int y = upper ? mid - 1 - slit - r : mid + 1 + r;
      if (y < 0 || y >= H) continue;
      const float cover = clampf(len - r, 0, 1);
      const float rs = clampf((r + .5f) / k, 0, h2 - slit - .01f);          // Abstand auf der Tafel
      const float sy = upper ? h2 - slit - rs : h2 + 1 + rs;           // Zeile auf der ganzen Tafel
      const float wide = 1 + (w > 70 ? 2.f * OVERHANG / w : .085f) * stand * rs / h2, sw = w * wide;
      const float left = x0 + (w - sw) / 2, edge = h2 - slit - rs;
      Rgb face = mix(a, b, upper ? sy / h2 : (sy - h2) / h2);
      if (stand > .05f && len - r < 1.6f) face = mix(face, {255, 255, 255}, .22f);   // Kante der Klappe
      else if (upper && k > .99f && edge < 1) face = mix(face, {255, 255, 255}, .16f);
      uint16_t* row = c.px + y * W;
      if (stand == 0 && edge >= 6 && t.digit != DASH) { flat(row, t, y, int(sy), face, col.ink, light); continue; }
      const int xa = clampi(int(floorf(left)), 0, W - 1), xb = clampi(int(ceilf(left + sw)), 0, W);
      for (int x = xa; x < xb; x++) {
        const float px = (x + .5f - left) / wide;                   // Lage auf der Tafel
        float in = clampf((px < w - px ? px : w - px) * wide + .5f, 0, 1) * cover;
        const float cx = px < 6 ? 6 - px : px > w - 6 ? px - w + 6 : 0, cy = edge < 6 ? 6 - edge : 0;
        if (cx > 0 && cy > 0) in *= clampf(6.5f - sqrtf(cx * cx + cy * cy), 0, 1);
        if (in <= 0) continue;
        const float i = ink(t, px, sy);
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
  void flat(uint16_t* row, const Tile& t, int y, int sy, Rgb face, Rgb inkColor, float light) const {
    Rgb step[16];
    for (int i = 0; i < 16; i++) {
      const Rgb m = mix(face, inkColor, i / 15.f);
      step[i] = {uint8_t(m.r * light), uint8_t(m.g * light), uint8_t(m.b * light)};
    }
    const int w = t.w, x0 = t.x;
    if (t.mask) {
      const uint8_t* m = t.mask + clampi(sy, 0, PLATE - 1) * W;
      for (int i = 0; i < w; i++) { const Rgb& p = step[m[i]]; row[x0 + i] = packDither(x0 + i, y, p.r, p.g, p.b); }
      return;
    }
    const Font& f = font();
    const Glyph* g = t.digit >= 0 ? &f.glyphs[t.digit] : nullptr;
    const int gx = g ? (w - g->w) / 2 : 0, gy = g ? sy - (height() - g->h) / 2 : 0;
    for (int i = 0; i < w; i++) {
      const Rgb& p = step[g ? f.alpha(*g, i - gx, gy) : 0];
      row[x0 + i] = packDither(x0 + i, y, p.r, p.g, p.b);
    }
  }

  void cell(Canvas& c, int x0, const Flap& f, float deg) {
    Tile a = {x0, layout().cellW, top(), height(), f.from, nullptr}, b = a;
    b.digit = f.to;
    tile(c, a, b, f.moving, deg);
  }

  // a = bisher, b = neu; deg = Öffnungswinkel
  void tile(Canvas& c, const Tile& a, const Tile& b, bool moving, float deg) {
    const int x0 = a.x, w = a.w, h = a.h, y0 = a.top, mid = y0 + h / 2;
    const int xa = x0 - OVERHANG < 0 ? 0 : x0 - OVERHANG, xb = x0 + w + OVERHANG > W ? W : x0 + w + OVERHANG;
    // Hintergrund nur so breit, wie die Klappe ragt, damit Trennzeichen und Nachbarn stehen bleiben
    for (int y = y0 - 2; y < y0 + h + 2; y++) {
      const Rgb b = backAt(y);
      for (int x = xa; x < xb; x++) if (x < x0 || x >= x0 + w || deg == 0 || y == mid || (!a.mask && y == mid - 1) || y < y0 + 7 || y >= y0 + h - 7) {
        c.px[y * W + x] = packDither(x, y, b.r, b.g, b.b);
      }
    }
    const float stand = sinf(deg * PI_F / 180), turn = fabsf(cosf(deg * PI_F / 180));
    // Neue Ziffer oben, noch im Schatten der fallenden Klappe
    if (deg > 0) {
      half(c, b, true, 1, 0, deg < 90 ? .45f + .55f * deg / 90 : 1);
      if (deg < 90) {
        half(c, a, false, 1, 0, 1 - .25f * stand);
        if (turn > .02f) half(c, a, true, turn, stand, 1 - .5f * stand);
      } else {
        half(c, a, false, 1, 0, 1 - .55f * (1 - stand * .55f));
        if (turn > .02f) half(c, b, false, turn, stand, 1 + .18f * stand);
      }
    } else {
      const Tile& still = moving ? a : b;               // a: wartet noch auf ihren Einsatz
      half(c, still, true, 1, 0, 1);
      half(c, still, false, 1, 0, 1);
    }
    // Scharniere links und rechts im Mittelspalt
    const float hw = h > PLATE ? 4 : 2, hh = h > PLATE ? 14 : 7;
    for (int side = 0; side < 2; side++)
      c.roundRect(side ? x0 + w - hw : x0, mid - hh / 2, hw, hh, 1, {112, 112, 118}, {60, 60, 66});
  }

  Colors color_ = {};
  int   count_ = 0;
  bool  line_ = false;
  Scene last_;
  Flap  flap_[6];
  int   plates_ = 0;
  Plate plate_[4];
  uint8_t mask_[2][W * PLATE] = {};       // Text vorher und nachher
};

}  // namespace

Style* makeFlap() { return new FlapStyle(); }

}  // namespace rc
