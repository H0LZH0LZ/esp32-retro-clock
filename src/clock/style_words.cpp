// Wortuhr: Die Uhrzeit steht als Satz in einem Feld aus Buchstaben, die passenden Wörter leuchten.
#include <stdlib.h>
#include "fonts.h"
#include "style.h"
#include "words.h"

namespace rc {
namespace words {

const char* const GRID[2][ROWS] = {
  {"ESKISTAFÜNFZEHNB", "VIERTELOZWANZIGU", "NACHRVORTHALBMIK", "EINSZWEIDREIVIER",
   "FÜNFSECHSSIEBENL", "ACHTNEUNZEHNELFA", "ZWÖLFAUHRWOCHEKT", "MODIMIDOFRSASOXP"},
  {"ITKISATENQUARTER", "TWENTYFIVEOHALFB", "PASTXTOLONETWOKM", "THREEFOURFIVESIX",
   "SEVENEIGHTNINERA", "TENELEVENTWELVEO", "OCLOCKUAMDPMSWEK", "MOTUWETHFRSASUZN"}};

int select(int hour, int minute, bool english, int weekday, int half, Word* out) {
  int n = 0;
  auto add = [&](Word w) { out[n++] = w; };
  const int step = minute / 5;
  if (english) {
    static const Word HOURS[12] = {{5, 9, 6}, {2, 8, 3}, {2, 11, 3}, {3, 0, 5}, {3, 5, 4}, {3, 9, 4}, {3, 13, 3},
                                   {4, 0, 5}, {4, 5, 5}, {4, 10, 4}, {5, 0, 3}, {5, 3, 6}};
    const Word FIVE = {1, 6, 4}, TEN = {0, 6, 3}, QUARTER = {0, 9, 7}, TWENTY = {1, 0, 6}, HALF = {1, 11, 4};
    add({0, 0, 2}); add({0, 3, 2});                          // IT IS
    const int part = step <= 6 ? step : 12 - step;
    if (part == 1) add(FIVE);
    if (part == 2) add(TEN);
    if (part == 3) add(QUARTER);
    if (part == 4 || part == 5) add(TWENTY);
    if (part == 5) add(FIVE);
    if (part == 6) add(HALF);
    if (step) add(step <= 6 ? Word{2, 0, 4} : Word{2, 5, 2}); // PAST, TO
    add(HOURS[(hour + (step > 6)) % 12]);
    if (!step) add({6, 0, 6});                               // OCLOCK
    if (half >= 0) add(half ? Word{6, 10, 2} : Word{6, 7, 2});
  } else {
    static const Word HOURS[12] = {{6, 0, 5}, {3, 0, 4}, {3, 4, 4}, {3, 8, 4}, {3, 12, 4}, {4, 0, 4}, {4, 4, 5},
                                   {4, 9, 6}, {5, 0, 4}, {5, 4, 4}, {5, 8, 4}, {5, 12, 3}};
    const Word FIVE = {0, 7, 4}, TEN = {0, 11, 4}, QUARTER = {1, 0, 7}, TWENTY = {1, 8, 7}, TO = {2, 5, 3}, PAST = {2, 0, 4}, HALF = {2, 9, 4};
    add({0, 0, 2}); add({0, 3, 3});                          // ES IST
    switch (step) {
      case 1: add(FIVE); add(PAST); break;
      case 2: add(TEN); add(PAST); break;
      case 3: add(QUARTER); add(PAST); break;
      case 4: add(TWENTY); add(PAST); break;
      case 5: add(FIVE); add(TO); add(HALF); break;
      case 6: add(HALF); break;
      case 7: add(FIVE); add(PAST); add(HALF); break;
      case 8: add(TWENTY); add(TO); break;
      case 9: add(QUARTER); add(TO); break;
      case 10: add(TEN); add(TO); break;
      case 11: add(FIVE); add(TO); break;
    }
    const int h = (hour + (step >= 5)) % 12;
    if (!step && h == 1) add({3, 0, 3});                     // EIN UHR, nicht EINS UHR
    else add(HOURS[h]);
    if (!step) add({6, 6, 3});                               // UHR
  }
  if (weekday >= 0) add({7, uint8_t(weekday * 2), 2});
  return n;
}

}  // namespace words

namespace {

constexpr int CELL_W = 19, CELL_H = 20, LEFT = (W - words::COLS * CELL_W) / 2, TOP = (H - words::ROWS * CELL_H) / 2;
constexpr uint32_t FADE_MS = 700;
const Rgb LIT = {255, 234, 196}, DARK = {46, 46, 51}, BACK = {11, 11, 13};
constexpr int LIGHTS = words::COLS * words::ROWS;

class WordStyle : public Style {
public:
  WordStyle() {
    dim_ = static_cast<uint8_t*>(malloc(size_t(W) * H));
    light_ = static_cast<uint8_t*>(malloc(size_t(W) * H));
  }
  ~WordStyle() override { free(dim_); free(light_); }
  bool ok() const override { return dim_ && light_; }

  bool draw(Canvas& c, const Scene& s, uint32_t now, bool full) override {
    if (!ok()) return false;
    if (s.label[0]) return countdown(c, s, full);            // der Timer zählt in Ziffern
    if (timer_ || lang_ != s.english) { timer_ = false; lang_ = s.english; full = true; }
    bool want[LIGHTS] = {};
    if (s.hour >= 0) {
      words::Word w[8];
      const int n = words::select(s.hour, s.minute, s.english, s.showDay ? s.weekday : -1, s.ampm, w);
      for (int i = 0; i < n; i++) for (int k = 0; k < w[i].len; k++) want[w[i].row * words::COLS + w[i].col + k] = true;
    }
    if (memcmp(want, to_, sizeof(want))) {
      for (int i = 0; i < LIGHTS; i++) from_[i] = level_[i];
      memcpy(to_, want, sizeof(want));
      start_ = now;
      fading_ = true;
    }
    if (!fading_ && !full) return false;
    float t = fading_ ? clampf(float(now - start_) / FADE_MS, 0, 1) : 1;
    if (t >= 1) fading_ = false;
    t = t * t * (3 - 2 * t);
    for (int i = 0; i < LIGHTS; i++) level_[i] = uint8_t(from_[i] + ((to_[i] ? 255 : 0) - from_[i]) * t);

    memset(dim_, 0, size_t(W) * H);
    memset(light_, 0, size_t(W) * H);
    for (int r = 0; r < words::ROWS; r++) {
      const char* p = words::GRID[s.english][r];
      for (int q = 0; q < words::COLS; q++) letter(nextUtf8(p), LEFT + q * CELL_W, TOP + r * CELL_H, level_[r * words::COLS + q]);
    }
    compose(c);
    return true;
  }

private:
  static void raise(uint8_t& p, int v) { const int n = p + v; p = uint8_t(n > 255 ? 255 : n); }

  void letter(uint32_t code, int x0, int y0, int level) {
    const Glyph* g = FONT_S.find(code);
    if (!g) return;
    const int x = x0 + (CELL_W - g->w) / 2, y = y0 + (CELL_H - FONT_S.height) / 2 + g->y, m = level ? 4 : 0;
    for (int j = -m; j < g->h + m; j++)
      for (int i = -m; i < g->w + m; i++) {
        const int px = x + i, py = y + j;
        if (px < 0 || py < 0 || px >= W || py >= H) continue;
        const int a = FONT_S.alpha(*g, i, j);
        raise(dim_[py * W + px], a * 17);
        if (!level) continue;
        int halo = 0;
        for (int b = -3; b <= 3; b += 2) for (int d = -3; d <= 3; d += 2) halo += FONT_S.alpha(*g, i + d, j + b);
        raise(light_[py * W + px], (a * 17 + halo * 2 / 5) * level / 255);
      }
  }

  void compose(Canvas& c) {
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        const int i = y * W + x, a = dim_[i], l = light_[i];
        int r = BACK.r + (DARK.r - BACK.r) * a / 255, g = BACK.g + (DARK.g - BACK.g) * a / 255, b = BACK.b + (DARK.b - BACK.b) * a / 255;
        if (l) { r += (LIT.r - r) * l / 255; g += (LIT.g - g) * l / 255; b += (LIT.b - b) * l / 255; }
        c.px[i] = packDither(x, y, r, g, b);
      }
  }

  bool countdown(Canvas& c, const Scene& s, bool full) {
    if (timer_ && !full && !memcmp(s.digit, digit_, sizeof(digit_)) && s.count == count_) return false;
    timer_ = true;
    count_ = s.count;
    memcpy(digit_, s.digit, sizeof(digit_));
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) c.px[y * W + x] = packDither(x, y, BACK.r, BACK.g, BACK.b);
    const Font& f = count_ == 4 ? FLAP_M : FLAP_S;
    const Layout l = count_ == 4 ? Layout(4, 58, 4, 26) : Layout(6, 42, 2, 16);
    const float mid = 98;
    for (int i = 0; i < count_; i++) {
      if (s.digit[i] < 0 || s.digit[i] > 9) continue;
      const Glyph& g = f.glyphs[s.digit[i]];
      for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) c.blend(l.x[i] + (l.cellW - g.w) / 2 + x, int(mid) - g.h / 2 + y, LIT, f.alpha(g, x, y) / 15.f);
    }
    for (int i = 0; i < count_ / 2 - 1; i++) { c.disc(l.sepX[i], mid - 15, 4, LIT); c.disc(l.sepX[i], mid + 15, 4, LIT); }
    c.text(FONT_M, (W - c.textWidth(FONT_M, s.label)) / 2, 14, s.label, {150, 140, 122});
    return true;
  }

  uint8_t *dim_ = nullptr, *light_ = nullptr;                // alle Buchstaben; was gerade leuchtet
  bool     to_[LIGHTS] = {}, fading_ = false, lang_ = false, timer_ = false;
  uint8_t  from_[LIGHTS] = {}, level_[LIGHTS] = {};
  uint32_t start_ = 0;
  int8_t   digit_[6] = {};
  int      count_ = 0;
};

}  // namespace

Style* makeWords() { return new WordStyle(); }

}  // namespace rc
