// Prüft Anzeige, Tasten und Zeichencode am PC. Aufruf: bash tests/run.sh
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include "../src/clock/clock.h"
#include "../src/clock/words.h"
#include "../src/timezones.h"

using namespace rc;
static int failed = 0, checks = 0;
#define CHECK(x) do { checks++; if (!(x)) { failed++; printf("FEHLER Zeile %d: %s\n", __LINE__, #x); } } while (0)

static Time at(int h, int m, int s, int ms = 0) {
  Time t;
  t.year = 2026; t.month = 12; t.day = 5; t.weekday = 5; t.valid = true;
  t.hour = int8_t(h); t.minute = int8_t(m); t.second = int8_t(s); t.ms = int16_t(ms);
  return t;
}
static std::string digits(const Clock& c) {
  const Scene s = c.scene();
  std::string o;
  for (int i = 0; i < s.count; i++) {
    if (i && i % 2 == 0) o += s.sep;
    o += s.digit[i] == BLANK ? '_' : s.digit[i] == DASH ? '~' : char('0' + s.digit[i]);
  }
  return o;
}

static void testContent() {
  Clock c;
  CHECK(digits(c) == "~~:~~");
  CHECK(c.scene().weekday == -1);
  c.setTime(at(0, 7, 9));
  CHECK(digits(c) == "00:07");
  c.set.set(P_ZERO, 0);
  CHECK(digits(c) == "_0:07");
  c.set.set(P_H24, 0);
  CHECK(digits(c) == "12:07" && c.scene().ampm == 0);
  c.setTime(at(12, 0, 0)); CHECK(digits(c) == "12:00" && c.scene().ampm == 1);
  c.setTime(at(13, 5, 0)); CHECK(digits(c) == "_1:05" && c.scene().ampm == 1);
  c.set.set(P_ZERO, 1);    CHECK(digits(c) == "01:05");
  c.set.set(P_H24, 1);     CHECK(digits(c) == "13:05" && c.scene().ampm == -1);

  c.set.set(P_SECONDS, 1);
  c.setTime(at(23, 59, 58));
  CHECK(digits(c) == "23:59:58");
  CHECK(!strcmp(c.scene().caption, "Samstag, 5. Dezember") && !strcmp(c.scene().date, "05.12.2026") && !strcmp(c.scene().shortDate, "05.12.26"));
  c.set.set(P_WEEKDAY, 0); CHECK(!strcmp(c.scene().caption, "5. Dezember") && c.scene().line && !c.scene().showDay);
  c.set.set(P_DATE, 0);    CHECK(!c.scene().caption[0] && !c.scene().line && !c.scene().date[0]);
  c.set.set(P_WEEKDAY, 1); CHECK(!strcmp(c.scene().caption, "Samstag") && c.scene().line && !c.scene().date[0]);
  c.set.set(P_DATE, 1);
  c.set.set(P_LANG, 1);    CHECK(!strcmp(c.scene().caption, "Saturday, 5 December"));
  c.set.set(P_DATEFMT, DATE_MDY); CHECK(!strcmp(c.scene().caption, "Saturday, December 5") && !strcmp(c.scene().date, "12/05/2026"));
  c.set.set(P_DATEFMT, DATE_ISO); CHECK(!strcmp(c.scene().date, "2026-12-05") && !strcmp(c.scene().shortDate, "26-12-05"));

  // KEY kurz: Datum groß, geht nach einigen Sekunden von selbst zurück
  std::vector<uint16_t> f(W * H);
  c.set.set(P_DATEFMT, DATE_MDY);
  CHECK(c.press(Key::Key, false, 1000) == -1);
  CHECK(digits(c) == "12/05/26" && !strcmp(c.scene().caption, "Saturday"));
  c.set.set(P_DATEFMT, DATE_AUTO);      CHECK(digits(c) == "05/12/26");
  c.set.set(P_LANG, 0);                 CHECK(digits(c) == "05.12.26");
  c.set.set(P_DATEFMT, DATE_ISO);       CHECK(digits(c) == "26-12-05");
  c.set.set(P_DATEFMT, DATE_DMY_SLASH); CHECK(digits(c) == "05/12/26");
  c.set.set(P_ZERO, 0);                 CHECK(digits(c) == "05/12/26");   // gilt nur für die Stunde
  c.render(f.data(), 6900); CHECK(c.dateShown());
  c.render(f.data(), 7000); CHECK(!c.dateShown() && digits(c) == "23:59:58");

  c.set.set(P_SECONDS, 0);
  c.setTime(at(8, 0, 0, 200)); CHECK(c.scene().sepOn);
  c.setTime(at(8, 0, 0, 700)); CHECK(!c.scene().sepOn);
  c.set.set(P_BLINK, 0);       CHECK(c.scene().sepOn);
}

static void testNight() {
  Clock c;
  c.set.set(P_NIGHT, 1);                       // 22:00 bis 06:00
  c.set.set(P_NFADE, 0);
  CHECK(!c.night());                           // Uhrzeit unbekannt
  c.setTime(at(21, 59, 59)); CHECK(!c.night() && c.backlight() == 80);
  c.setTime(at(22, 0, 0));   CHECK(c.night() && c.backlight() == 10);
  c.setTime(at(3, 0, 0));    CHECK(c.night());
  c.setTime(at(6, 0, 0));    CHECK(!c.night());
  c.set.set(P_NFROM, 13 * 60); c.set.set(P_NTO, 14 * 60);
  c.setTime(at(13, 30, 0));  CHECK(c.night());
  CHECK(c.press(Key::Key, true, 0) == P_NBRIGHT && c.set[P_NBRIGHT] == 25 && c.set[P_BRIGHT] == 80);
  c.setTime(at(14, 0, 0));   CHECK(!c.night());
  c.set.set(P_NTO, 13 * 60);
  c.setTime(at(13, 0, 0));   CHECK(!c.night());   // von = bis: aus
}

// Sanfter Übergang: 22:00 bis 06:00 mit 30 Minuten, von 80 % auf 0 %
static void testFade() {
  Clock c;
  std::vector<uint16_t> f(W * H);
  c.set.set(P_NIGHT, 1); c.set.set(P_NBRIGHT, 0);
  c.setTime(at(21, 59, 59)); CHECK(c.backlight() == 80);
  c.setTime(at(22, 15, 0));  CHECK(fabsf(c.backlight() - 40) < .1f);
  c.setTime(at(22, 30, 0));  CHECK(c.backlight() == 0);
  c.setTime(at(3, 0, 0));    CHECK(c.backlight() == 0);
  c.setTime(at(6, 15, 0));   CHECK(fabsf(c.backlight() - 40) < .1f);
  c.setTime(at(6, 30, 0));   CHECK(c.backlight() == 80);
  float before = 80;                                     // nie ein Sprung, auch nicht über Mitternacht
  for (int m = 21 * 60; m < 33 * 60; m++) {
    c.setTime(at(m / 60 % 24, m % 60, 0));
    CHECK(fabsf(c.backlight() - before) < 3);
    before = c.backlight();
  }
  c.set.set(P_NTO, 22 * 60 + 15);                        // Nacht kürzer als der Übergang
  c.setTime(at(22, 14, 59)); CHECK(fabsf(c.backlight() - 40) < .1f);
  c.setTime(at(22, 15, 1));  CHECK(fabsf(c.backlight() - 40) < .1f);
  // Display aus: der erste Druck weckt nur
  c.set.set(P_NTO, 360);
  c.setTime(at(3, 0, 0));
  c.render(f.data(), 1000);
  CHECK(c.press(Key::Boot, false, 1000) == -1 && c.set[P_STYLE] == 0 && c.backlight() == 30);
  CHECK(c.press(Key::Boot, false, 2000) == P_STYLE);
  c.render(f.data(), 13000); CHECK(c.backlight() == 0);
}

static void testAlarm() {
  Clock c;
  std::vector<uint16_t> f(W * H), g;
  uint32_t now = 1000;
  auto tick = [&](const Time& t, uint32_t ms) { c.setTime(t); now += ms; c.render(f.data(), now); };
  c.set.set(P_ALTIME, 7 * 60 + 30);
  tick(at(7, 29, 59), 1000); tick(at(7, 30, 0), 1000); CHECK(c.ringing() == Clock::Ring::None);   // aus
  c.set.set(P_ALARM, 1);
  tick(at(7, 29, 59), 1000); tick(at(7, 30, 0), 1000); CHECK(c.ringing() == Clock::Ring::Alarm && c.backlight() == 100);
  g = f; tick(at(7, 30, 0), 500); CHECK(f != g);         // blinkt
  c.press(Key::Key, false, now);  CHECK(c.ringing() == Clock::Ring::None && c.snoozing());
  tick(at(7, 38, 0), 8 * 60000); CHECK(c.ringing() == Clock::Ring::None);
  tick(at(7, 39, 0), 61000);     CHECK(c.ringing() == Clock::Ring::Alarm);
  c.press(Key::Boot, false, now); CHECK(c.ringing() == Clock::Ring::None && !c.snoozing() && c.set[P_STYLE] == 0);
  tick(at(7, 48, 0), 10 * 60000); CHECK(c.ringing() == Clock::Ring::None);
  c.set.set(P_ALDAYS, 31);                               // Montag bis Freitag, der Testtag ist ein Samstag
  tick(at(7, 29, 59), 1000); tick(at(7, 30, 0), 1000); CHECK(c.ringing() == Clock::Ring::None);
  c.set.set(P_ALDAYS, 0);                                // einmalig
  tick(at(7, 29, 59), 1000); tick(at(7, 30, 0), 1000); CHECK(c.ringing() == Clock::Ring::Alarm);
  CHECK(c.takeChanged() == P_ALARM && !c.set[P_ALARM] && c.takeChanged() == -1);
  tick(at(7, 36, 0), 5 * 60000 + 1);  CHECK(c.ringing() == Clock::Ring::None);   // hört von selbst auf

  // Timer: Anzeige läuft rückwärts, auch ohne bekannte Uhrzeit
  Clock t;
  now = 0xFFFFF000u;                                     // millis() läuft dabei über
  t.render(f.data(), now);
  t.startTimer(now, 90);
  CHECK(t.timerLeft(now) == 5400 && digits(t) == "_1:30:00");
  t.render(f.data(), now += 1800001); CHECK(digits(t) == "60:00" || digits(t) == "_1:00:00");
  t.render(f.data(), now += 60000);   CHECK(digits(t) == "59:00" && !strcmp(t.scene().label, "TIMER"));
  t.press(Key::Key, false, now);      CHECK(digits(t) == "~~:~~");
  t.press(Key::Key, false, now);      CHECK(digits(t) == "59:00");
  t.render(f.data(), now += 3540000); CHECK(t.ringing() == Clock::Ring::Timer && t.timerLeft(now) == -1);
  t.press(Key::Key, false, now);      CHECK(t.ringing() == Clock::Ring::None && !t.snoozing());
  t.startTimer(now, 1); t.stopTimer(); t.render(f.data(), now += 70000); CHECK(t.ringing() == Clock::Ring::None);
}

// Wortuhr: der Satz, wie er im Buchstabenfeld steht
static std::string sentence(int h, int m, bool en, int half = -1) {
  words::Word w[8];
  const int n = words::select(h, m, en, half, w);
  std::string o;
  for (int i = 0; i < n; i++) {
    const char* p = words::GRID[en][w[i].row];
    for (int k = 0; k < w[i].col; k++) nextUtf8(p);
    const char* from = p;
    for (int k = 0; k < w[i].len; k++) nextUtf8(p);
    o += (i ? " " : "") + std::string(from, p);
  }
  return o;
}

static void testWords() {
  for (int en = 0; en < 2; en++) for (const char* row : words::GRID[en]) {
    int n = 0;
    while (*row) { nextUtf8(row); n++; }
    CHECK(n == words::COLS);
  }
  CHECK(sentence(20, 0, false) == "ES IST ACHT UHR");
  CHECK(sentence(13, 2, false) == "ES IST EIN UHR");
  CHECK(sentence(1, 5, false) == "ES IST FÜNF NACH EINS");
  CHECK(sentence(12, 30, false) == "ES IST HALB EINS");
  CHECK(sentence(20, 26, false) == "ES IST FÜNF VOR HALB NEUN");
  CHECK(sentence(20, 37, false) == "ES IST FÜNF NACH HALB NEUN");
  CHECK(sentence(23, 45, false) == "ES IST VIERTEL VOR ZWÖLF");
  CHECK(sentence(0, 20, false) == "ES IST ZWANZIG NACH ZWÖLF");
  CHECK(sentence(9, 50, false) == "ES IST ZEHN VOR ZEHN");
  CHECK(sentence(20, 0, true) == "IT IS EIGHT OCLOCK");
  CHECK(sentence(20, 35, true, 1) == "IT IS TWENTY FIVE TO NINE PM");
  CHECK(sentence(0, 30, true, 0) == "IT IS HALF PAST TWELVE AM");
  CHECK(sentence(11, 55, true) == "IT IS FIVE TO TWELVE");
  // Jede Stunde in beiden Sprachen
  static const char* const DE[12] = {"ZWÖLF", "EINS", "ZWEI", "DREI", "VIER", "FÜNF", "SECHS", "SIEBEN", "ACHT", "NEUN", "ZEHN", "ELF"};
  static const char* const EN[12] = {"TWELVE", "ONE", "TWO", "THREE", "FOUR", "FIVE", "SIX", "SEVEN", "EIGHT", "NINE", "TEN", "ELEVEN"};
  for (int h = 0; h < 24; h++) {
    CHECK(sentence(h, 10, false) == std::string("ES IST ZEHN NACH ") + DE[h % 12]);
    CHECK(sentence(h, 15, true) == std::string("IT IS QUARTER PAST ") + EN[h % 12]);
  }
}

// Stromzähler: Zählwerk und Scheibe mittig, die Scheibe dreht sich, die Walzen kommen richtig an
static void testMeter() {
  for (int mode = 0; mode < 8; mode++) {
    Clock c, d;
    std::vector<uint16_t> f(W * H), g(W * H);
    for (Clock* k : {&c, &d}) { k->set.set(P_STYLE, STYLE_METER); k->set.set(P_SECONDS, mode & 1); k->set.set(P_WEEKDAY, mode >> 1 & 1); k->set.set(P_DATE, mode >> 1 & 1); k->set.set(P_H24, mode >> 2); }
    c.setTime(at(9, 59, 59));
    for (int k = 0; k < 40; k++) c.render(f.data(), 1000 + k * 50);
    g = f;
    c.setTime(at(10, 0, 0));
    for (int k = 0; k < 60; k++) c.render(f.data(), 5000 + k * 50);
    CHECK(f != g);
    d.setTime(at(10, 0, 0));
    d.render(g.data(), 1000);
    CHECK(f == g);                                         // gedreht genau wie frisch gezeichnet
    d.setTime(at(10, 0, 5));
    CHECK(d.render(g.data(), 1020));
    int x0 = W, x1 = 0, y0 = H, y1 = 0;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (unpack(f[y * W + x]).g < 60) {
      if (x < x0) x0 = x;
      if (x > x1) x1 = x;
      if (y < y0) y0 = y;
      if (y > y1) y1 = y;
    }
    if (abs(x0 - (W - 1 - x1)) > 1 || abs(y0 - (H - 1 - y1)) > 2) printf("Stromzähler, Fall %d: %d %d %d %d\n", mode, x0, x1, y0, y1);
    CHECK(abs(x0 - (W - 1 - x1)) <= 1);
    CHECK(abs(y0 - (H - 1 - y1)) <= 2);
  }
}

// Platine: in jeder Farbe lesbar, Teilbilder ergeben dasselbe wie ein frisches Bild, der Impuls läuft
static void testPcb() {
  auto light = [](uint16_t p) { const Rgb c = unpack(p); return .3f * c.r + .59f * c.g + .11f * c.b; };
  static const uint8_t COLORS[9][3] = {{0, 90, 220}, {220, 0, 160}, {0, 150, 60}, {210, 30, 30}, {40, 40, 40}, {255, 255, 0}, {255, 255, 255}, {0, 0, 0}, {0, 255, 255}};
  for (const auto& k : COLORS) {
    Clock c;
    std::vector<uint16_t> f(W * H);
    c.set.set(P_STYLE, STYLE_PCB); c.set.set(P_PCB_R, k[0]); c.set.set(P_PCB_G, k[1]); c.set.set(P_PCB_B, k[2]);
    c.setTime(at(12, 34, 0)); c.render(f.data(), 1000);
    const float ink = light(f[31 * W + 13]);                 // Punkt an Bein 1, gleiche Farbe wie die Schrift
    CHECK(fabsf(light(f[60 * W + 9]) - ink) > 130 && fabsf(light(f[118 * W + 95]) - ink) > 120);
    CHECK(fabsf(light(f[118 * W + 95]) - light(f[60 * W + 9])) > 8);
  }
  for (int seconds = 0; seconds < 2; seconds++) {
    Clock c, d;
    std::vector<uint16_t> f(W * H), g(W * H), h;
    for (Clock* k : {&c, &d}) { k->set.set(P_STYLE, STYLE_PCB); k->set.set(P_SECONDS, seconds); }
    int moved = 0;
    for (int s = 55; s < 125; s++) for (int ms = 0; ms < 1000; ms += 100) {
      Time t = at(s < 120 ? 19 : 20, (58 + s / 60) % 60, s % 60); t.ms = int16_t(ms);
      h = f;
      c.setTime(t); c.render(f.data(), 1000 + s * 1000 + ms);
      moved += f != h;
    }
    CHECK(moved > 500);
    d.setTime([] { Time t = at(20, 0, 4); t.ms = 900; return t; }()); d.render(g.data(), 1000);
    CHECK(f == g);
  }
}

// Klappen: jede Farbe hebt sich vom Hintergrund ab, die Schrift von der Klappe
static void testFlapColor() {
  auto light = [](uint16_t p) { const Rgb c = unpack(p); return .3f * c.r + .59f * c.g + .11f * c.b; };
  static const uint8_t COLORS[9][3] = {{54, 54, 58}, {238, 230, 208}, {246, 246, 246}, {176, 34, 30}, {34, 74, 142}, {30, 100, 66}, {0, 0, 0}, {255, 255, 0}, {128, 128, 128}};
  for (const auto& k : COLORS) {
    Clock c;
    std::vector<uint16_t> f(W * H);
    c.set.set(P_WEEKDAY, 0); c.set.set(P_DATE, 0);
    c.setTime(at(11, 11, 11));
    for (int i = 0; i < 80; i++) c.render(f.data(), 1000 + i * 50);
    c.set.set(P_FLAP_R, k[0]); c.set.set(P_FLAP_G, k[1]); c.set.set(P_FLAP_B, k[2]);
    c.render(f.data(), 9000);                                // Farbwechsel wirkt sofort
    float lo = 255, hi = 0;
    for (int y = 40; y < 60; y++) for (int x = 24; x < 84; x++) { const float l = light(f[y * W + x]); if (l < lo) lo = l; if (l > hi) hi = l; }
    CHECK(hi - lo > 80);
    CHECK(light(f[50 * W + 26]) > 28);
  }
}

// Primär- und Sekundärfarbe: bei jeder Kombination bleibt die Uhrzeit lesbar
static void testColors() {
  static const uint8_t C[9][3] = {{20, 20, 22}, {246, 246, 246}, {238, 230, 208}, {255, 166, 26}, {210, 30, 30}, {0, 150, 60}, {0, 90, 220}, {220, 0, 160}, {128, 128, 128}};
  static const int STYLES[3][2] = {{STYLE_FLAP, P_FLAP_R}, {STYLE_MATRIX, P_DOT_R}, {STYLE_PCB, P_PCB_R}};
  std::vector<uint16_t> f(W * H), g(W * H);
  for (const auto& st : STYLES) {
    Clock c;
    uint32_t now = 1000;
    c.set.set(P_STYLE, st[0]); c.set.set(P_WEEKDAY, 0); c.set.set(P_DATE, 0); c.set.set(P_BLINK, 0);
    c.setTime(at(18, 18, 18));
    for (int i = 0; i < 80; i++) c.render(f.data(), now += 50);
    for (int a = 0; a < 9; a++) for (int b = -1; b < 9; b++) {
      for (int k = 0; k < 3; k++) { c.set.set(st[1] + k, C[a][k]); c.set.set(st[1] + 3 + k, b < 0 ? -1 : C[b][k]); }
      c.setTime(at(18, 18, 18)); c.render(f.data(), now += 50);
      float lo = 255, hi = 0;                                // hellster und dunkelster Punkt in der Mitte der ersten 8
      for (int y = 45; y < 125; y++) for (int x = 95; x < 150; x++) { if (st[0] == STYLE_PCB && (y > 86 || x < 58)) continue; const float l = luma(unpack(f[y * W + x])); if (l < lo) lo = l; if (l > hi) hi = l; }
      if (hi - lo < 55) printf("Stil %d, Farben %d und %d: Unterschied nur %.0f\n", st[0], a, b, hi - lo);
      CHECK(hi - lo >= 55);
    }
  }
}

// Ziffernlauf: läuft wirklich und endet genau auf der richtigen Uhrzeit
static void testRun() {
  Clock c;
  c.set.set(P_STYLE, STYLE_NIXIE);
  c.setTime(at(20, 0, 0, 500));  CHECK(digits(c) == "20:00" && !c.scene().run);
  c.setTime(at(20, 0, 1, 100));  CHECK(digits(c) != "20:00" && c.scene().run);
  c.setTime(at(20, 0, 3, 900));  CHECK(digits(c) == "20:00");
  c.setTime(at(20, 1, 1, 100));  CHECK(digits(c) == "20:01");
  c.set.set(P_NIXRUN, 0);
  c.setTime(at(20, 0, 1, 100));  CHECK(digits(c) == "20:00");
}

// WLAN-Info: Überlange Werte brechen um oder werden gekürzt, der rechte Rand bleibt frei
static void testInfo() {
  for (int count = 1; count <= Clock::INFO_LINES; count++) {
    Clock c;
    std::vector<uint16_t> f(W * H);
    InfoLine l[Clock::INFO_LINES] = {};
    for (int i = 0; i < count; i++) { snprintf(l[i].label, sizeof(l[i].label), "Home network"); for (int k = 0; k < 62; k++) l[i].value[k] = 'W'; }
    snprintf(l[0].value, sizeof(l[0].value), "ÄÖÜÄÖÜÄÖÜÄÖÜÄÖÜÄÖÜÄÖÜÄÖÜÄÖÜÄÖ");
    c.setInfo("Test", l, count);
    c.showInfo(0, 1000);
    c.render(f.data(), 10);
    bool text = false, edge = false;
    for (int y = 48; y < H; y++) for (int x = 0; x < W; x++) if (luma(unpack(f[y * W + x])) > 60) { text = true; edge |= x >= W - 7; }
    CHECK(text && !edge);
  }
}

static void testAuto() {
  Clock c;
  c.set.set(P_STYLES, (1 << STYLE_COUNT) - 1);
  c.setTime(at(11, 59, 59));
  c.setTime(at(12, 0, 0));  CHECK(c.set[P_STYLE] == 0);
  c.set.set(P_AUTO, AUTO_HOURLY);
  c.setTime(at(12, 59, 59)); c.setTime(at(13, 0, 0)); CHECK(c.set[P_STYLE] == STYLE_NIXIE);
  c.setTime(at(13, 0, 1));   CHECK(c.set[P_STYLE] == STYLE_NIXIE);
  c.setTime(at(17, 30, 0));  CHECK(c.set[P_STYLE] == STYLE_NIXIE);   // Uhr gestellt: kein Wechsel
  c.set.set(P_AUTO, AUTO_DAILY);
  c.setTime(at(17, 59, 59)); c.setTime(at(18, 0, 0)); CHECK(c.set[P_STYLE] == STYLE_NIXIE);
  c.setTime(at(23, 59, 59)); c.setTime(at(0, 0, 0));  CHECK(c.set[P_STYLE] == STYLE_VFD);
  c.setTime(at(23, 59, 59)); c.setTime(at(0, 0, 0));  CHECK(c.set[P_STYLE] == STYLE_LED);
  c.set.set(P_STYLES, 1 << STYLE_FLAP | 1 << STYLE_LCD);     // nur ausgewählte Stile
  c.set.set(P_STYLE, STYLE_FLAP);
  c.setTime(at(23, 59, 59)); c.setTime(at(0, 0, 0));  CHECK(c.set[P_STYLE] == STYLE_LCD);
  c.setTime(at(23, 59, 59)); c.setTime(at(0, 0, 0));  CHECK(c.set[P_STYLE] == STYLE_FLAP);
  c.set.set(P_STYLES, 1 << STYLE_FLAP);
  c.setTime(at(23, 59, 59)); c.setTime(at(0, 0, 0));  CHECK(c.set[P_STYLE] == STYLE_FLAP);
  c.set.set(P_STYLES, (1 << STYLE_COUNT) - 1);
  c.set.set(P_STYLE, STYLE_PCB);
  c.setTime(at(23, 59, 59)); c.setTime(at(0, 0, 0));  CHECK(c.set[P_STYLE] == STYLE_FLAP);
}

static void testKeys() {
  int seen = 0;                                            // BOOT zeigt jeden Stil einmal, Klappen zuerst
  Clock order;
  CHECK(order.set[P_STYLE] == STYLE_FLAP);
  // Ab Werk nur Klappen, Nixie und LCD
  order.press(Key::Boot, false, 0); CHECK(order.set[P_STYLE] == STYLE_NIXIE);
  order.press(Key::Boot, false, 0); CHECK(order.set[P_STYLE] == STYLE_LCD);
  order.press(Key::Boot, false, 0); CHECK(order.set[P_STYLE] == STYLE_FLAP);
  order.set.set(P_STYLES, 1 << STYLE_FLAP);                 // nur einer: bleibt
  order.press(Key::Boot, false, 0); CHECK(order.set[P_STYLE] == STYLE_FLAP);
  order.set.set(P_STYLE, STYLE_PCB);                       // abgeschalteter Stil: weiter zum nächsten eingeschalteten
  order.press(Key::Boot, false, 0); CHECK(order.set[P_STYLE] == STYLE_FLAP);
  order.set.set(P_STYLES, (1 << STYLE_COUNT) - 1);
  for (int i = 0; i < STYLE_COUNT; i++) { seen |= 1 << order.set[P_STYLE]; order.press(Key::Boot, false, 0); }
  CHECK(seen == (1 << STYLE_COUNT) - 1 && order.set[P_STYLE] == STYLE_FLAP);
  {                                                        // BOOT: kein Schild, sofort nur der neue Stil
    Clock a, b;
    std::vector<uint16_t> f(W * H), g(W * H);
    a.set.set(P_STYLES, (1 << STYLE_COUNT) - 1); a.set.set(P_STYLE, STYLE_VFD); b.set.set(P_STYLE, STYLE_LED);
    a.setTime(at(12, 34, 0)); b.setTime(at(12, 34, 0));
    a.render(f.data(), 1000); a.press(Key::Key, true, 1010); a.render(f.data(), 1020);
    b.press(Key::Key, true, 1010); b.render(g.data(), 5000);   // gleiche Helligkeit, Schild schon weg
    a.press(Key::Boot, false, 1030);
    for (int k = 0; k < 40; k++) { a.render(f.data(), 1040 + k * 20); b.render(g.data(), 5000 + k * 20); }
    CHECK(f == g);
  }
  Clock c;
  CHECK(c.press(Key::Boot, false, 0) == P_STYLE && c.set[P_STYLE] == STYLE_NIXIE);
  CHECK(c.press(Key::Key, false, 0) == -1 && c.dateShown());
  c.press(Key::Key, false, 0); CHECK(!c.dateShown());
  CHECK(c.press(Key::Key, true, 0) == P_BRIGHT && c.set[P_BRIGHT] == 100);
  c.press(Key::Key, true, 0); CHECK(c.set[P_BRIGHT] == 5);
  CHECK(c.press(Key::Boot, true, 0) == -1 && c.infoOn());
  CHECK(c.press(Key::Boot, false, 0) == -1 && !c.infoOn() && c.set[P_STYLE] == STYLE_NIXIE);
  Settings s;
  s.set(P_BRIGHT, 9999); CHECK(s[P_BRIGHT] == 100);
  s.set(P_BRIGHT, -5);   CHECK(s[P_BRIGHT] == 5);
}

// Alle Stile in allen Aufteilungen zeichnen; AddressSanitizer meldet Zugriffe neben das Bild
static void testDraw() {
  std::vector<uint16_t> f(W * H), g(W * H);
  for (int style = 0; style < STYLE_COUNT; style++) {
    Clock c;
    c.set.set(P_STYLE, style);
    uint32_t now = 0xFFFFF000u;                              // millis() läuft dabei über
    c.render(f.data(), now);
    for (int i = 0; i < 32; i++) {
      c.set.set(P_SECONDS, i & 1); c.set.set(P_WEEKDAY, i >> 1 & 1); c.set.set(P_DATE, i >> 2 & 1); c.set.set(P_SEG16, i >> 3 & 1);
      if (i % 5 == 4) c.press(Key::Key, false, now);
      c.set.set(P_LANG, i >> 4 & 1); c.set.set(P_H24, i % 3 > 0); c.set.set(P_DATEFMT, i % 5);
      for (int k = 0; k < 12; k++) { now += 80; c.setTime(at(9 + k, 59 - k, k, k * 80)); c.render(f.data(), now); }
    }
    // Ruhe: die Klappen stehen still, dann ist auch nichts zu zeichnen
    c.set.set(P_SECONDS, 0); c.set.set(P_BLINK, 0); c.setTime(at(12, 34, 0));
    for (int k = 0; k < 200; k++) { now += 50; c.render(f.data(), now); }
    if (style != STYLE_NIXIE) CHECK(!c.render(f.data(), now + 20));
    // Nach einer Einblendung muss das Bild wieder genau wie vorher sein
    if (style != STYLE_NIXIE) {
      g = f;
      c.press(Key::Key, true, now); c.render(f.data(), now + 20); CHECK(f != g);
      c.render(f.data(), now + 3000); CHECK(f == g);
      c.press(Key::Boot, true, now); c.render(f.data(), now + 3020); CHECK(f != g);
      c.press(Key::Boot, false, now); c.render(f.data(), now + 3040); CHECK(f == g);
    }
  }
}

// Punktmatrix: eine neue Farbe wirkt sofort und färbt das ganze Bild
static void testDotColor() {
  Clock c;
  std::vector<uint16_t> f(W * H);
  c.set.set(P_STYLE, STYLE_MATRIX);
  c.setTime(at(12, 34, 0));
  for (int k = 0; k < 20; k++) c.render(f.data(), 1000 + k * 50);
  c.set.set(P_DOT_R, 0); c.set.set(P_DOT_G, 0); c.set.set(P_DOT_B, 255);
  CHECK(c.render(f.data(), 2100));
  int blue = 0, other = 0;
  for (uint16_t p : f) { const Rgb x = unpack(p); blue += x.b > 200; other += x.r > 100; }
  CHECK(blue > 500 && other == 0);
}

// Nur geänderte Ziffern klappen: die ersten drei Tafeln bleiben Punkt für Punkt gleich
static void testOnlyChanged() {
  Clock c;
  std::vector<uint16_t> f(W * H), g;
  uint32_t now = 1000;
  c.setTime(at(12, 34, 59));
  for (int k = 0; k < 60; k++) c.render(f.data(), now += 50);
  g = f;
  c.setTime(at(12, 35, 0));
  bool left = true, right = false;
  for (int k = 0; k < 60; k++) {
    c.render(f.data(), now += 20);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (f[y * W + x] != g[y * W + x]) (x < 240 ? left : right) = x >= 240;
  }
  CHECK(left);
  CHECK(right);
}

// Ziffern stehen mittig: Ränder links und rechts gleich, ohne Datumszeile auch oben und unten
static void testCentered() {
  for (int style = 0; style < STYLE_WORDS; style++)            // Wortuhr und Stromzähler prüft testMeter()/testWords()
    for (int mode = 0; mode < 8; mode++) {
      Clock c;
      std::vector<uint16_t> f(W * H);
      const bool line = mode & 2;
      c.set.set(P_STYLE, style); c.set.set(P_SECONDS, mode & 1); c.set.set(P_WEEKDAY, line); c.set.set(P_DATE, line);
      c.set.set(P_SEG16, mode >> 2); c.set.set(P_BLINK, 0);
      c.setTime(at(8, 8, 8));
      for (int k = 0; k < 40; k++) c.render(f.data(), 1000 + k * 50);
      int x0 = W, x1 = 0, y0 = H, y1 = 0;
      for (int y = 8; y < H - 8; y++)          // LCD: der Rand der Anzeige ist dunkler. Die Datumszeile ist schmaler als die Ziffern
        for (int x = 5; x < W - 5; x++) {
          const Rgb p = unpack(f[y * W + x]);
          const int v = p.r > p.g ? (p.r > p.b ? p.r : p.b) : (p.g > p.b ? p.g : p.b);
          if (style == STYLE_LCD ? v >= 70 : v <= 150) continue;
          if (x < x0) x0 = x;
          if (x > x1) x1 = x;
          if (y < y0) y0 = y;
          if (y > y1) y1 = y;
        }
      const int dx = x0 - (W - 1 - x1), dy = y0 - (H - 1 - y1);
      if (abs(dx) > 2 || (!line && abs(dy) > 1)) printf("Stil %d, Fall %d: %d Punkte seitlich, %d senkrecht versetzt\n", style, mode, dx, dy);
      CHECK(abs(dx) <= 2);
      CHECK(line || abs(dy) <= 1);
    }
}

int main() {
  testContent(); testNight(); testFade(); testAlarm(); testRun(); testWords(); testMeter(); testPcb(); testFlapColor(); testColors(); testInfo(); testAuto(); testKeys(); testDraw(); testOnlyChanged(); testDotColor(); testCentered();
  for (int i = 0; i < TZ_COUNT; i++) CHECK(TIMEZONES[i].name && TIMEZONES[i].posix && strlen(TIMEZONES[i].posix) < 48);
  printf("%d Prüfungen, %d Fehler\n", checks, failed);
  return failed ? 1 : 0;
}
