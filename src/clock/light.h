// Basis für leuchtende Stile (Nixie, VFD, LED, LCD): Jede Ziffer ist eine Lichtmaske mit
// Leuchthof, einmal beim Einschalten des Stils aus Strecken berechnet. Pro Bild werden die
// Masken nur noch addiert und über eine Farbtabelle auf den Untergrund gelegt.
#pragma once
#include "style.h"

namespace rc {

struct Seg { float x0, y0, x1, y1; };
struct Path {                              // Strichzug aus Strecken, Bögen werden zerlegt
  static constexpr int MAX = 64;
  Seg seg[MAX];
  int n = 0;
  void line(float x0, float y0, float x1, float y1) { if (n < MAX) seg[n++] = {x0, y0, x1, y1}; }
  void arc(float cx, float cy, float rx, float ry, float from, float to, int steps = 12);   // Grad, im Uhrzeigersinn
};

struct Stop { uint8_t at; Rgb c; };        // Stützstelle der Farbtabelle

class LightStyle : public Style {
public:
  ~LightStyle() override;
  bool draw(Canvas& c, const Scene& s, uint32_t now, bool full) override;
  bool ok() const override { return !failed_; }

protected:
  static constexpr int MASKS = 12;         // 0..9, DASH, SEP
  static constexpr int SEP = 11;
  static constexpr int MARGIN = 16;        // Leuchthof seitlich der Ziffer

  virtual Layout layout(const Scene& s) const = 0;
  virtual void   buildBase(Canvas& c, const Scene& s, const Layout& l) = 0;   // alles, was nicht leuchtet
  // Abstand eines Punktes zum Rand der leuchtenden Form, innen negativ; x ab Mitte der Ziffer.
  // Fern der Form wird er nur grob gerastert abgefragt und gemittelt, das spart viel Rechenzeit.
  virtual float  distance(int mask, float x, float y) const = 0;
  // Daraus das Licht 0..255
  virtual float  light(int mask, float d, float x, float y) const = 0;
  virtual void   prepare(const Scene& s) = 0;                                  // Maße, Strichzüge anlegen
  virtual const Stop* stops(int& n) const = 0;
  virtual uint32_t fadeMs() const = 0;
  virtual int    flicker(int cell, uint32_t now) const { (void)cell; (void)now; return 256; }
  virtual uint32_t flickerMs() const { return 0; }                             // 0 = brennt ruhig
  virtual void   labels(const Scene& s) { (void)s; }                           // weitere Lichter, mit addText

  virtual bool   covers() const { return false; }                              // Licht überdeckt den Untergrund, statt sich zu addieren
  virtual bool   dark(Rgb& ink) const { (void)ink; return false; }             // LCD: Maske deckt mit dieser Farbe ab, statt zu leuchten

  // Leuchtender Text in das Licht des aktuellen Bildes
  void addText(const Font& f, int x, int y, const char* text, int bright, bool halo = true);

  void addLight(int x, int y, int v) {
    uint8_t& p = light_[y * W + x];
    p = uint8_t(p + v > 255 ? 255 : p + v);
  }

  const uint8_t* mask(int i) const { return mask_[i]; }
  int  maskW() const { return maskW_; }

private:
  struct Cell { int8_t from = BLANK, to = BLANK; uint32_t start = 0; bool fading = false; };
  void release();
  bool build(const Scene& s, const Layout& l);
  void buildMask(int i);
  void add(const uint8_t* m, int x, int gain);

  uint16_t* base_ = nullptr;
  uint8_t*  light_ = nullptr;
  uint8_t*  mask_[MASKS] = {};
  int       maskW_ = 0;
  bool      failed_ = false;
  Cell      cell_[6];
  Scene     last_;
  uint32_t  lastFlicker_ = 0;
};

// Helligkeit eines Leuchtstrichs: innen voll, außen weicher Hof. d = Abstand zum Rand des Strichs
struct Glow {
  float table[257];                        // Viertelpunkte bis Abstand 64
  void set(float near, float nearLen, float far, float farLen) {
    for (int i = 0; i < 257; i++) table[i] = near * expf(-i * .25f / nearLen) + far * expf(-i * .25f / farLen);
  }
  float at(float d) const {
    if (d <= -.5f) return 255;
    const float p = clampf(d * 4, 0, 255.9f);
    const int i = int(p);
    const float g = table[i] + (table[i + 1] - table[i]) * (p - i);
    return d < .5f ? g + (255 - g) * (.5f - d) : g;
  }
};


}  // namespace rc
