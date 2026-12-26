#include "light.h"
#include <stdlib.h>
#include <string.h>

namespace rc {

void Path::arc(float cx, float cy, float rx, float ry, float from, float to, int steps) {
  const float k = 3.14159265f / 180;
  float x = cx + rx * cosf(from * k), y = cy + ry * sinf(from * k);
  for (int i = 1; i <= steps; i++) {
    const float a = (from + (to - from) * i / steps) * k, nx = cx + rx * cosf(a), ny = cy + ry * sinf(a);
    line(x, y, nx, ny);
    x = nx; y = ny;
  }
}

LightStyle::~LightStyle() { release(); }

void LightStyle::release() {
  free(base_); free(light_);
  base_ = nullptr; light_ = nullptr;
  for (uint8_t*& m : mask_) { free(m); m = nullptr; }
}

bool LightStyle::build(const Scene& s, const Layout& l) {
  const int w = l.cellW + 2 * MARGIN;
  if (!mask_[0] || !sameGeometry(s, last_)) {
    release();
    maskW_ = w;
    base_  = static_cast<uint16_t*>(malloc(size_t(W) * H * 2));
    light_ = static_cast<uint8_t*>(malloc(size_t(W) * H));
    if (!base_ || !light_) return false;
    for (uint8_t*& m : mask_) if (!(m = static_cast<uint8_t*>(malloc(size_t(w) * H)))) return false;
    prepare(s);
    for (int i = 0; i < SEP; i++) buildMask(i);
  }
  prepare(s);                      // das Trennzeichen hängt von Ansicht und Datumsformat ab
  buildMask(SEP);
  Canvas b(base_);
  buildBase(b, s, l);
  return true;
}

void LightStyle::buildMask(int m) {
  constexpr int B = 4;                      // Raster in Punkten
  const int w = maskW_;
  const float half = w / 2.f;
  uint8_t* out = mask_[m];
  for (int by = 0; by < H; by += B)
    for (int bx = 0; bx < w; bx += B) {
      const float x0 = bx - half, y0 = float(by);
      const float a = distance(m, x0, y0), b = distance(m, x0 + B, y0), c = distance(m, x0, y0 + B), d = distance(m, x0 + B, y0 + B);
      const bool near = a < 7 || b < 7 || c < 7 || d < 7;
      for (int y = by; y < by + B && y < H; y++)
        for (int x = bx; x < bx + B && x < w; x++) {
          const float fx = (x - bx + .5f) / B, fy = (y - by + .5f) / B, px = x + .5f - half, py = y + .5f;
          const float e = near ? distance(m, px, py) : (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy;
          const float v = light(m, e, px, py);
          out[y * w + x] = uint8_t(v < 2.5f ? 0 : v > 255 ? 255 : v);
        }
    }
}

void LightStyle::add(const uint8_t* m, int x, int gain) {
  if (gain <= 0) return;
  const int xa = x < 0 ? 0 : x, xb = x + maskW_ > W ? W : x + maskW_;
  for (int y = 0; y < H; y++) {
    const uint8_t* src = m + y * maskW_ + (xa - x);
    uint8_t* dst = light_ + y * W + xa;
    for (int i = xa; i < xb; i++, src++, dst++) {
      if (!*src) continue;
      const int v = *dst + (*src * gain >> 8);
      *dst = uint8_t(v > 255 ? 255 : v);
    }
  }
}

void LightStyle::addText(const Font& f, int x, int y, const char* text, int bright, bool glow) {
  while (*text) {
    const Glyph* g = f.find(nextUtf8(text));
    if (!g) continue;
    for (int j = -4; j < g->h + 4; j++)
      for (int i = -4; i < g->w + 4; i++) {
        const int px = x + g->x + i, py = y + g->y + j;
        if (px < 0 || py < 0 || px >= W || py >= H) continue;
        int halo = 0;                       // grob verwischt: genügt für kleine Schrift
        if (glow) for (int b = -3; b <= 3; b += 2) for (int a = -3; a <= 3; a += 2) halo += f.alpha(*g, i + a, j + b);
        const int v = light_[py * W + px] + (f.alpha(*g, i, j) * (glow ? 14 : 17) + halo * 5 / 8) * bright / 255;
        light_[py * W + px] = uint8_t(v > 255 ? 255 : v);
      }
    x += g->advance;
  }
}

bool LightStyle::draw(Canvas& c, const Scene& s, uint32_t now, bool full) {
  if (failed_) return false;
  const Layout l = layout(s);
  if (!base_ || !sameBase(s, last_)) {
    const bool fresh = !base_ || !sameGeometry(s, last_);
    if (!build(s, l)) { release(); failed_ = true; return false; }
    if (fresh) for (Cell& k : cell_) k = Cell();
    full = true;
  }
  bool dirty = full || s.sepOn != last_.sepOn || s.weekday != last_.weekday || strcmp(s.date, last_.date) || s.ampm != last_.ampm;
  for (int i = 0; i < s.count; i++) {
    Cell& k = cell_[i];
    if (k.to != s.digit[i]) {
      k.from = k.to;
      k.to = s.digit[i];
      k.start = now;
      k.fading = true;
    }
    dirty |= k.fading;
  }
  if (flickerMs() && now - lastFlicker_ >= flickerMs()) dirty = true;
  last_ = s;
  if (!dirty) return false;
  lastFlicker_ = now;

  memset(light_, 0, size_t(W) * H);
  for (int i = 0; i < s.count; i++) {
    Cell& k = cell_[i];
    const int gain = flicker(i, now), x = l.x[i] - MARGIN;
    float t = k.fading ? clampf(float(now - k.start) / (s.run ? 60 : fadeMs()), 0, 1) : 1;
    if (t >= 1) k.fading = false;
    t = t * t * (3 - 2 * t);
    // Die neue Ziffer zündet, während die alte noch nachglimmt
    if (k.from != BLANK && t < 1) add(mask_[k.from], x, int(gain * (1 - t)));
    if (k.to != BLANK) add(mask_[k.to], x, int(gain * t));
  }
  if (s.sepOn) for (int i = 0; i < s.count / 2 - 1; i++) add(mask_[SEP], l.sepX[i] - maskW_ / 2, flicker(6 + i, now));
  labels(s);

  Rgb ramp[256];
  int n = 0;
  const Stop* st = stops(n);
  for (int i = 0, k = 0; i < 256; i++) {
    while (k + 2 < n && i > st[k + 1].at) k++;
    ramp[i] = mix(st[k].c, st[k + 1].c, clampf(float(i - st[k].at) / (st[k + 1].at - st[k].at), 0, 1));
  }
  Rgb ink = {0, 0, 0};
  const bool absorb = dark(ink), cover = covers();
  const uint8_t* q = light_;
  const uint16_t* b = base_;
  uint16_t* d = c.px;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++, q++, b++, d++) {
      if (!*q) { *d = *b; continue; }
      const Rgb u = unpack(*b), &r = ramp[*q];
      if (absorb) {
        const int k = *q;
        *d = packDither(x, y, u.r + (ink.r - u.r) * k / 255, u.g + (ink.g - u.g) * k / 255, u.b + (ink.b - u.b) * k / 255);
        continue;
      }
      if (cover) {                          // helle Segmentfläche verschwindet unter dem Licht
        const int k = *q >= 200 ? 0 : 200 - *q;
        *d = packDither(x, y, u.r * k / 200 + r.r, u.g * k / 200 + r.g, u.b * k / 200 + r.b);
        continue;
      }
      *d = packDither(x, y, u.r + r.r, u.g + r.g, u.b + r.b);
    }
  return true;
}

}  // namespace rc
