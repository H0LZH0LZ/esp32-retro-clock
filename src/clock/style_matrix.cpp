// Punktmatrix: 64x34 Leuchtpunkte in frei wählbarer Farbe. Ändert sich eine Ziffer, rollt die neue
// von unten herein. Als Flip-Dot sind es Scheiben, die einzeln umklappen. Gezeichnet werden nur Punkte, die ihren Zustand geändert haben.
#include <stdio.h>
#include <string.h>
#include "style.h"

namespace rc {
namespace {

constexpr int COLS = 64, ROWS = 34, PITCH = 5, ROLL_MS = 520, TURN_MS = 150;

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

class MatrixStyle : public Style {
public:
  bool draw(Canvas& c, const Scene& s, uint32_t now, bool full) override {
    if (!count_ || !sameGeometry(s, last_) || (s.ampm < 0) != (last_.ampm < 0)) for (Cell& k : cell_) k = Cell();
    if (!count_ || s.dots.r != last_.dots.r || s.dots.g != last_.dots.g || s.dots.b != last_.dots.b || s.discs != last_.discs) { colors(s.dots); full = true; }
    count_ = s.count;
    last_ = s;
    for (auto& row : next_) for (bool& p : row) p = false;

    // AM/PM steht immer in der oberen Zeile: hinter dem Datum oder allein in der Mitte
    const bool big = count_ == 4, line = s.line || s.ampm >= 0;
    dw_ = big ? 12 : 7;
    dh_ = line ? (big ? 21 : 19) : big ? 26 : 20;
    const int gap = 2, sep = big ? 8 : 6;             // überall 2 Punkte Abstand, auch zum Doppelpunkt
    const int total = count_ * dw_ + count_ / 2 * gap + (count_ / 2 - 1) * sep;
    // Zeilen gleichmäßig verteilt
    const int textY = 2, top = line ? (big ? 11 : 12) : (ROWS - dh_) / 2;
    int x = (COLS - total) / 2;
    for (int i = 0; i < count_; i++) {
      Cell& k = cell_[i];
      if (k.to != s.digit[i]) { k.from = k.to; k.to = s.digit[i]; k.start = now; k.rolling = true; }
      const int way = dh_ + 2;
      int shift = k.rolling && !s.discs ? int((now - k.start) * uint32_t(way) / ROLL_MS) : way;
      if (shift >= way) { shift = way; k.rolling = false; }
      for (int r = 0; r < dh_; r++)
        for (int q = 0; q < dw_; q++)
          if (dot(k.from, q, r + shift) || dot(k.to, q, r + shift - way)) set(x + q, top + r);
      x += dw_;
      if (i % 2 == 0) x += gap;
      else if (i + 1 < count_) { if (s.sepOn || s.discs) separator(s.sep, x, sep, top); x += sep; }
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

    if (s.discs) return flip(c, now, full);
    bool changed = full;
    for (int r = 0; r < ROWS; r++)
      for (int q = 0; q < COLS; q++)
        if (full || next_[r][q] != now_[r][q]) { lamp(c, q, r, next_[r][q]); now_[r][q] = next_[r][q]; changed = true; }
    return changed;
  }

private:
  struct Cell { int8_t from = BLANK, to = BLANK; uint32_t start = 0; bool rolling = false; };

  void set(int x, int y) { if (x >= 0 && y >= 0 && x < COLS && y < ROWS) next_[y][x] = true; }

  // Große Ziffern: 5x7-Muster mit gerundeten Ecken auf dw_ x dh_ Punkte gebracht
  bool dot(int8_t digit, int x, int y) const {
    if (digit == BLANK || x < 0 || y < 0 || x >= dw_ || y >= dh_) return false;
    const int t = dw_ > 9 ? 3 : 2, r = dw_ - 1 - x, b = dh_ - 1 - y, m = (dh_ - t) / 2;
    const bool mid = y >= m && y < m + t;
    if (digit == DASH) return mid && x > 1 && r > 1;
    if (digit == 1) return (x >= dw_ / 2 - 1 && x < dw_ / 2 - 1 + t) || (b < t && x >= dw_ / 2 - 1 - t && x < dw_ / 2 - 1 + 2 * t) ||
                           (y >= t - 1 && y < 2 * t && x >= dw_ / 2 - 1 - t && x < dw_ / 2 - 1 && x + y >= dw_ / 2 + t - 2);
    const uint8_t seg[10] = {0x3F, 0, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
    const uint8_t g = seg[digit];
    const bool upper = y < m + t, lower = y >= m;
    const bool on = (g & 1 && y < t) || (g & 8 && b < t) || (g & 64 && mid) || (g & 2 && r < t && upper) || (g & 4 && r < t && lower) ||
                    (g & 32 && x < t && upper) || (g & 16 && x < t && lower);
    // Ecken nur dort abrunden, wo zwei Striche zusammenstoßen
    if ((g & 33) == 33 && x + y < t - 1) return false;
    if ((g & 3) == 3 && r + y < t - 1 && digit != 7) return false;
    if ((g & 12) == 12 && r + b < t - 1) return false;
    if ((g & 24) == 24 && x + b < t - 1 && digit != 2) return false;
    return on;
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

  // Flip-Dot: Jede Scheibe dreht sich um die Schräge. Eine Welle läuft von links nach rechts, leicht unregelmäßig.
  bool flip(Canvas& c, uint32_t now, bool full) {
    bool changed = full;
    for (int r = 0; r < ROWS; r++)
      for (int q = 0; q < COLS; q++) {
        if (next_[r][q] != now_[r][q]) {
          now_[r][q] = next_[r][q];
          turn_[r][q] = now + uint32_t(q * 5 + r * 2 + (q * 7 + r * 13) % 5 * 14);
          turning_[r][q] = true;
          if (full) turning_[r][q] = false;
        }
        if (!turning_[r][q] && !full) continue;
        int stage = 4;
        if (turning_[r][q]) {
          const int32_t t = int32_t(now - turn_[r][q]);
          stage = t < 0 ? 0 : t >= TURN_MS ? 4 : int(t * 5 / TURN_MS);
          if (stage == 4) turning_[r][q] = false;
        }
        disc(c, q, r, now_[r][q] == (stage >= 2), stage);
        changed = true;
      }
    return changed;
  }

  // stage 0 und 4 liegend, 1 und 3 halb gedreht, 2 von der Kante
  void disc(Canvas& c, int q, int r, bool on, int stage) {
    static const uint8_t SHAPE[3][PITCH][PITCH] = {
      {{25, 90, 100, 90, 25}, {90, 100, 100, 100, 90}, {100, 100, 100, 100, 100}, {90, 100, 100, 100, 90}, {25, 90, 100, 90, 25}},
      {{20, 60, 20, 0, 0}, {60, 100, 90, 30, 0}, {20, 90, 100, 90, 20}, {0, 30, 90, 100, 60}, {0, 0, 20, 60, 20}},
      {{30, 10, 0, 0, 0}, {10, 80, 10, 0, 0}, {0, 10, 100, 10, 0}, {0, 0, 10, 80, 10}, {0, 0, 0, 10, 30}}};
    const auto& shape = SHAPE[stage == 2 ? 2 : stage % 4 ? 1 : 0];
    for (int j = 0; j < PITCH; j++)
      for (int i = 0; i < PITCH; i++) {
        const float gloss = 1.06f - (i + j) * .035f;          // Licht von links oben
        const Rgb face = on ? color_ : Rgb{40, 40, 43};
        const Rgb p = mix({9, 9, 10}, {uint8_t(clampf(face.r * gloss, 0, 255)), uint8_t(clampf(face.g * gloss, 0, 255)), uint8_t(clampf(face.b * gloss, 0, 255))}, shape[j][i] / 100.f);
        c.px[(r * PITCH + j) * W + q * PITCH + i] = pack(p.r, p.g, p.b);
      }
  }

  // Farbstufen eines Punktes vom Rand zur Mitte; ausgeschaltet schimmert die Farbe nur schwach durch
  void colors(Rgb c) {
    color_ = c;
    static const float LIT[6] = {.13f, .36f, 0, .92f, 1, 1}, DIM[6] = {.01f, .02f, 0, .07f, .09f, .11f};
    for (int i = 0; i < 6; i++) {
      on_[i]  = mix({0, 0, 0}, c, LIT[i]);
      off_[i] = mix({6, 6, 6}, c, DIM[i]);
    }
    on_[5] = mix(c, {255, 255, 255}, .3f);                // heller Kern
  }

  void lamp(Canvas& c, int q, int r, bool on) {
    static const uint8_t SHAPE[PITCH][PITCH] = {{0, 1, 1, 1, 0}, {1, 3, 4, 3, 1}, {1, 4, 5, 4, 1}, {1, 3, 4, 3, 1}, {0, 1, 1, 1, 0}};
    for (int j = 0; j < PITCH; j++)
      for (int i = 0; i < PITCH; i++) {
        const Rgb& p = (on ? on_ : off_)[SHAPE[j][i]];
        c.px[(r * PITCH + j) * W + q * PITCH + i] = pack(p.r, p.g, p.b);
      }
  }

  int   count_ = 0, dw_ = 12, dh_ = 22;
  Scene last_;
  Rgb   on_[6], off_[6], color_;
  uint32_t turn_[ROWS][COLS] = {};
  bool  turning_[ROWS][COLS] = {};
  Cell  cell_[6];
  bool  now_[ROWS][COLS] = {}, next_[ROWS][COLS] = {};
};

}  // namespace

Style* makeMatrix() { return new MatrixStyle(); }

}  // namespace rc
