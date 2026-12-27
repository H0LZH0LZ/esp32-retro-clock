// Punktmatrix: 64x34 Leuchtpunkte in frei wählbarer Farbe. Ändert sich eine Ziffer, rollt die neue
// von unten herein. Gezeichnet werden nur Punkte, die ihren Zustand geändert haben.
#include <stdio.h>
#include <string.h>
#include "style.h"

namespace rc {
namespace {

constexpr int COLS = 64, ROWS = 34, PITCH = 5, ROLL_MS = 520;

struct Letter { char c; uint8_t w, row[7]; };
const Letter LETTERS[] = {                                            // eigene Schrift, 5x7 Punkte
  {'0', 5, {14, 17, 17, 17, 17, 17, 14}}, {'1', 5, {4, 12, 4, 4, 4, 4, 14}},   {'2', 5, {14, 17, 1, 2, 4, 8, 31}},
  {'3', 5, {14, 17, 1, 6, 1, 17, 14}},    {'4', 5, {2, 6, 10, 18, 31, 2, 2}},  {'5', 5, {31, 16, 30, 1, 1, 17, 14}},
  {'6', 5, {6, 8, 16, 30, 17, 17, 14}},   {'7', 5, {31, 1, 2, 4, 8, 8, 8}},    {'8', 5, {14, 17, 17, 14, 17, 17, 14}},
  {'9', 5, {14, 17, 17, 15, 1, 2, 12}},   {'A', 5, {14, 17, 17, 31, 17, 17, 17}}, {'D', 5, {30, 17, 17, 17, 17, 17, 30}},
  {'E', 5, {31, 16, 16, 30, 16, 16, 31}}, {'F', 5, {31, 16, 16, 30, 16, 16, 16}}, {'H', 5, {17, 17, 17, 31, 17, 17, 17}},
  {'I', 5, {14, 4, 4, 4, 4, 4, 14}},      {'M', 5, {17, 27, 21, 21, 17, 17, 17}}, {'N', 5, {17, 25, 21, 19, 17, 17, 17}},
  {'O', 5, {14, 17, 17, 17, 17, 17, 14}}, {'P', 5, {30, 17, 17, 30, 16, 16, 16}}, {'R', 5, {30, 17, 17, 30, 20, 18, 17}},
  {'S', 5, {15, 16, 16, 14, 1, 1, 30}},   {'T', 5, {31, 4, 4, 4, 4, 4, 4}},    {'U', 5, {17, 17, 17, 17, 17, 17, 14}},
  {'W', 5, {17, 17, 17, 21, 21, 27, 17}}, {'.', 1, {0, 0, 0, 0, 0, 0, 1}},     {'/', 2, {1, 1, 1, 2, 2, 2, 2}},
  {'-', 3, {0, 0, 0, 7, 0, 0, 0}},        {' ', 1, {0, 0, 0, 0, 0, 0, 0}},
};
const Letter* find(char c) {
  for (const Letter& l : LETTERS) if (l.c == c) return &l;
  return nullptr;
}

// Große Ziffern: runde, schlanke Form als Punktmuster. Jede Zeile mit der Zahl ihrer Wiederholungen,
// für die niedrige und die hohe Fassung (21 und 26 Zeilen, mit Sekunden 19 und 20).
struct Run { const char* dots; uint8_t low, high; };
const Run BIG[] = {
  /* 0 */ {"...#####...", 1, 1}, {"..#######..", 1, 1}, {".###...###.", 1, 1}, {"##.......##", 15, 20}, {".###...###.", 1, 1},
          {"..#######..", 1, 1}, {"...#####...", 1, 1}, {nullptr, 0, 0},
  /* 1 */ {".....##....", 1, 1}, {"....###....", 1, 1}, {"...####....", 1, 1}, {"..##.##....", 1, 1}, {".##..##....", 1, 1},
          {".....##....", 14, 19}, {"..########.", 2, 2}, {nullptr, 0, 0},
  /* 2 */ {"...#####...", 1, 1}, {"..#######..", 1, 1}, {".###...###.", 1, 1}, {".##.....##.", 1, 1}, {"##.......##", 3, 4},
          {".........##", 3, 4}, {"........##.", 1, 2}, {".......##..", 1, 1}, {"......##...", 1, 1}, {".....##....", 1, 2},
          {"....##.....", 1, 1}, {"...##......", 1, 1}, {"..##.......", 1, 2}, {".##........", 1, 1}, {"##.........", 1, 1},
          {"###########", 2, 2}, {nullptr, 0, 0},
  /* 3 */ {"...#####...", 1, 1}, {"..#######..", 1, 1}, {".###...###.", 1, 1}, {".##.....##.", 1, 1}, {"##.......##", 2, 3},
          {".........##", 2, 3}, {"........##.", 1, 1}, {"....#####..", 2, 2}, {"........##.", 1, 1}, {".........##", 3, 5},
          {"##.......##", 2, 3}, {".##.....##.", 1, 1}, {".###...###.", 1, 1}, {"..#######..", 1, 1}, {"...#####...", 1, 1}, {nullptr, 0, 0},
  /* 4 */ {".......##..", 2, 2}, {"......###..", 2, 3}, {".....####..", 2, 3}, {"....##.##..", 2, 2}, {"...##..##..", 2, 3},
          {"..##...##..", 2, 3}, {".##....##..", 2, 3}, {"###########", 2, 2}, {".......##..", 5, 5}, {nullptr, 0, 0},
  /* 5 */ {"##########.", 2, 2}, {"##.........", 6, 7}, {"##.#####...", 1, 1}, {"#########..", 1, 1}, {"###....###.", 1, 1},
          {"........##.", 1, 1}, {".........##", 4, 7}, {"##.......##", 1, 2}, {".##.....##.", 1, 1}, {".###...###.", 1, 1},
          {"..#######..", 1, 1}, {"...#####...", 1, 1}, {nullptr, 0, 0},
  /* 6 */ {"......####.", 1, 1}, {"....######.", 1, 1}, {"...###.....", 1, 1}, {"..##.......", 1, 1}, {".##........", 2, 3},
          {"##.........", 2, 4}, {"##.#####...", 1, 1}, {"#########..", 1, 1}, {"###....###.", 1, 1}, {"##.......##", 6, 8},
          {".##.....##.", 1, 1}, {".###...###.", 1, 1}, {"..#######..", 1, 1}, {"...#####...", 1, 1}, {nullptr, 0, 0},
  /* 7 */ {"###########", 2, 2}, {".........##", 2, 3}, {"........##.", 2, 3}, {".......##..", 2, 3}, {"......##...", 2, 3},
          {".....##....", 3, 4}, {"....##.....", 8, 8}, {nullptr, 0, 0},
  /* 8 */ {"...#####...", 1, 1}, {"..#######..", 1, 1}, {".###...###.", 1, 1}, {".##.....##.", 5, 7}, {".###...###.", 1, 1},
          {"..#######..", 2, 2}, {".###...###.", 1, 1}, {".##.....##.", 1, 1}, {"##.......##", 4, 7}, {".##.....##.", 1, 1},
          {".###...###.", 1, 1}, {"..#######..", 1, 1}, {"...#####...", 1, 1}, {nullptr, 0, 0},
  /* 9 */ {"...#####...", 1, 1}, {"..#######..", 1, 1}, {".###...###.", 1, 1}, {".##.....##.", 1, 1}, {"##.......##", 6, 8},
          {".###....###", 1, 1}, {"..#########", 1, 1}, {"...#####.##", 1, 1}, {".........##", 2, 4}, {"........##.", 2, 3},
          {".......##..", 1, 1}, {".....###...", 1, 1}, {".######....", 1, 1}, {".####......", 1, 1}, {nullptr, 0, 0},
};
const Run SMALL[] = {
  /* 0 */ {"..###..", 1, 1}, {".#####.", 1, 1}, {"##...##", 15, 16}, {".#####.", 1, 1}, {"..###..", 1, 1}, {nullptr, 0, 0},
  /* 1 */ {"...##..", 1, 1}, {"..###..", 1, 1}, {".####..", 1, 1}, {"...##..", 14, 15}, {".######", 2, 2}, {nullptr, 0, 0},
  /* 2 */ {"..###..", 1, 1}, {".#####.", 1, 1}, {"##...##", 3, 3}, {".....##", 3, 4}, {"....##.", 2, 2}, {"...##..", 2, 2},
          {"..##...", 2, 2}, {".##....", 2, 2}, {"##.....", 1, 1}, {"#######", 2, 2}, {nullptr, 0, 0},
  /* 3 */ {"..###..", 1, 1}, {".#####.", 1, 1}, {"##...##", 2, 2}, {".....##", 3, 3}, {"....##.", 1, 1}, {"..###..", 2, 2},
          {"....##.", 1, 1}, {".....##", 4, 5}, {"##...##", 2, 2}, {".#####.", 1, 1}, {"..###..", 1, 1}, {nullptr, 0, 0},
  /* 4 */ {"....##.", 1, 1}, {"...###.", 2, 2}, {"..####.", 2, 2}, {".##.##.", 5, 6}, {"##..##.", 3, 3}, {"#######", 2, 2},
          {"....##.", 4, 4}, {nullptr, 0, 0},
  /* 5 */ {"#######", 2, 2}, {"##.....", 5, 5}, {"#####..", 1, 1}, {"######.", 1, 1}, {"....##.", 1, 1}, {".....##", 5, 6},
          {"##...##", 2, 2}, {".#####.", 1, 1}, {"..###..", 1, 1}, {nullptr, 0, 0},
  /* 6 */ {"...###.", 1, 1}, {"..####.", 1, 1}, {".##....", 2, 2}, {"##.....", 3, 3}, {"#####..", 1, 1}, {"######.", 1, 1},
          {"##...##", 8, 9}, {".#####.", 1, 1}, {"..###..", 1, 1}, {nullptr, 0, 0},
  /* 7 */ {"#######", 2, 2}, {".....##", 2, 2}, {"....##.", 4, 4}, {"...##..", 4, 4}, {"..##...", 7, 8}, {nullptr, 0, 0},
  /* 8 */ {"..###..", 1, 1}, {".#####.", 1, 1}, {"##...##", 6, 6}, {".#####.", 2, 2}, {"##...##", 7, 8}, {".#####.", 1, 1},
          {"..###..", 1, 1}, {nullptr, 0, 0},
  /* 9 */ {"..###..", 1, 1}, {".#####.", 1, 1}, {"##...##", 8, 9}, {".######", 1, 1}, {"..#####", 1, 1}, {".....##", 3, 3},
          {"....##.", 2, 2}, {".####..", 1, 1}, {".###...", 1, 1}, {nullptr, 0, 0},
};

class MatrixStyle : public Style {
public:
  bool draw(Canvas& c, const Scene& s, uint32_t now, bool full) override {
    if (!count_ || !sameGeometry(s, last_) || (s.ampm < 0) != (last_.ampm < 0)) for (Cell& k : cell_) k = Cell();
    if (!count_ || !sameColors(s, last_)) { colors(s.primary, s.autoSecond, s.secondary); full = true; }
    count_ = s.count;
    last_ = s;
    for (auto& row : next_) for (bool& p : row) p = false;

    // AM/PM steht immer in der oberen Zeile: hinter dem Datum oder allein in der Mitte
    const bool big = count_ == 4, line = s.line || s.ampm >= 0;
    dw_ = big ? 11 : 7;
    dh_ = line ? (big ? 21 : 19) : big ? 26 : 20;
    if (dh_ != built_) build();
    const int gap = 2, sep = big ? 8 : 6;             // überall 2 Punkte Abstand, auch zum Doppelpunkt
    const int total = count_ * dw_ + count_ / 2 * gap + (count_ / 2 - 1) * sep;
    // Zeilen gleichmäßig verteilt
    const int textY = 2, top = line ? (big ? 11 : 12) : (ROWS - dh_) / 2;
    int x = (COLS - total) / 2;
    for (int i = 0; i < count_; i++) {
      Cell& k = cell_[i];
      if (k.to != s.digit[i]) { k.from = k.to; k.to = s.digit[i]; k.start = now; k.rolling = true; }
      const int way = dh_ + 2;
      int shift = k.rolling ? int((now - k.start) * uint32_t(way) / ROLL_MS) : way;
      if (shift >= way) { shift = way; k.rolling = false; }
      for (int r = 0; r < dh_; r++)
        for (int q = 0; q < dw_; q++)
          if (dot(k.from, q, r + shift) || dot(k.to, q, r + shift - way)) set(x + q, top + r);
      x += dw_;
      if (i % 2 == 0) x += gap;
      else if (i + 1 < count_) { if (s.sepOn) separator(s.sep, x, sep, top); x += sep; }
    }
    if (line) {
      const char* day = s.label[0] ? s.label : s.showDay && s.weekday >= 0 ? SHORT_DAYS[s.english][s.weekday] : "";
      char date[10];
      snprintf(date, sizeof(date), "%s", s.shortDate);
      if (s.ampm >= 0 && day[0] && date[0]) {              // Wochentag, Datum und AM/PM: dann ist für das Jahr kein Platz
        if (date[2] == '-') memmove(date, date + 3, 6);    // 26-12-25 -> 12-25
        else date[date[2] == '.' ? 6 : 5] = 0;             // 25.12.26 -> 25.12.
      }
      char t[24];
      const char* half = s.ampm < 0 ? "" : s.ampm ? "PM" : "AM";
      snprintf(t, sizeof(t), "%s%s%s%s%s", day, day[0] && date[0] ? " " : "", date, half[0] && (day[0] || date[0]) ? " " : "", half);
      const int w = width(t);
      text(t, (COLS - w) / 2, textY);
    }

    bool changed = full;
    for (int r = 0; r < ROWS; r++)
      for (int q = 0; q < COLS; q++)
        if (full || next_[r][q] != now_[r][q]) { lamp(c, q, r, next_[r][q]); now_[r][q] = next_[r][q]; changed = true; }
    return changed;
  }

private:
  struct Cell { int8_t from = BLANK, to = BLANK; uint32_t start = 0; bool rolling = false; };

  void set(int x, int y) { if (x >= 0 && y >= 0 && x < COLS && y < ROWS) next_[y][x] = true; }

  void build() {
    const Run* p = dw_ > 9 ? BIG : SMALL;
    const bool high = dh_ == 26 || dh_ == 20;
    for (auto& digit : shape_) {
      int y = 0;
      for (; p->dots; p++) {
        uint16_t bits = 0;
        for (int x = 0; p->dots[x]; x++) if (p->dots[x] == '#') bits |= uint16_t(1 << x);
        for (int n = high ? p->high : p->low; n > 0 && y < 26; n--) digit[y++] = bits;
      }
      p++;
    }
    built_ = dh_;
  }

  bool dot(int8_t digit, int x, int y) const {
    if (digit == BLANK || x < 0 || y < 0 || x >= dw_ || y >= dh_) return false;
    if (digit == DASH) return (y == dh_ / 2 || y == dh_ / 2 - 1) && x > 1 && x < dw_ - 2;
    return shape_[digit][y] >> x & 1;
  }

  void separator(char c, int x, int w, int top) {
    const int t = dw_ > 9 ? 4 : 2, x0 = x + (w - t) / 2, q = dh_ / 4 - (t == 4);
    auto block = [&](int y) {                             // bei 4x4 ohne Ecken, also rund
      for (int j = 0; j < t; j++) for (int i = 0; i < t; i++) if (t < 4 || (i % 3 || j % 3)) set(x0 + i, y + j);
    };
    if (c == ':') { block(top + q); block(top + dh_ - q - t); }
    else if (c == '.') block(top + dh_ - t);
    else if (c == '-') for (int i = 0; i < 4; i++) for (int j = 0; j < 2; j++) set(x + 1 + i, top + dh_ / 2 - 1 + j);
    else for (int j = 0; j < dh_; j++) set(x + 1 + (dh_ - 1 - j) * 4 / dh_, top + j);
  }

  static int width(const char* t) {
    int w = 0;
    for (; *t; t++) if (const Letter* l = find(*t)) w += l->w + 1;
    return w ? w - 1 : 0;
  }
  void text(const char* t, int x, int y) {
    for (; *t; t++) {
      const Letter* l = find(*t);
      if (!l) continue;
      for (int r = 0; r < 7; r++) for (int q = 0; q < l->w; q++) if (l->row[r] >> (l->w - 1 - q) & 1) set(x + q, y + r);
      x += l->w + 1;
    }
  }

  // Farbstufen eines Punktes vom Rand zur Mitte. Ohne eigenen Hintergrund schimmert die Farbe
  // ausgeschalteter Punkte schwach durch; dunkle Punkte stehen dann auf hellem Grund, wie bei einem LCD.
  void colors(Rgb c, bool automatic, Rgb back) {
    static const float LIT[6] = {.13f, .36f, 0, .92f, 1, 1}, DIM[6] = {.01f, .02f, 0, .07f, .09f, .11f}, REST[6] = {.6f, .7f, 0, .9f, 1, 1};
    const int top = c.r > c.g ? (c.r > c.b ? c.r : c.b) : (c.g > c.b ? c.g : c.b);
    const bool dark = top < 100 || (!automatic && luma(back) > luma(c) + 30);   // dunkle Punkte auf hellem Grund leuchten nicht
    if (!dark) c = {uint8_t(c.r * 255 / top), uint8_t(c.g * 255 / top), uint8_t(c.b * 255 / top)};   // leuchtet mit voller Kraft
    const bool tinted = automatic && !dark;
    if (automatic) back = {206, 206, 200};
    else back = readable(back, c, 60);
    for (int i = 0; i < 6; i++) {
      off_[i] = tinted ? mix({6, 6, 6}, c, DIM[i]) : mix({0, 0, 0}, back, dark ? .85f + .15f * REST[i] : REST[i]);
      on_[i]  = mix(tinted ? Rgb{0, 0, 0} : off_[i], c, LIT[i]);
    }
    on_[5] = dark ? c : mix(c, {255, 255, 255}, .3f);     // heller Kern
  }

  void lamp(Canvas& c, int q, int r, bool on) {
    static const uint8_t SHAPE[PITCH][PITCH] = {{0, 1, 1, 1, 0}, {1, 3, 4, 3, 1}, {1, 4, 5, 4, 1}, {1, 3, 4, 3, 1}, {0, 1, 1, 1, 0}};
    for (int j = 0; j < PITCH; j++)
      for (int i = 0; i < PITCH; i++) {
        const Rgb& p = (on ? on_ : off_)[SHAPE[j][i]];
        c.px[(r * PITCH + j) * W + q * PITCH + i] = pack(p.r, p.g, p.b);
      }
  }

  int   count_ = 0, dw_ = 11, dh_ = 21, built_ = 0;
  uint16_t shape_[10][26] = {};
  Scene last_;
  Rgb   on_[6], off_[6];
  Cell  cell_[6];
  bool  now_[ROWS][COLS] = {}, next_[ROWS][COLS] = {};
};

}  // namespace

Style* makeMatrix() { return new MatrixStyle(); }

}  // namespace rc
