#include "clock.h"
#include <stdio.h>
#include <string.h>
#include "fonts.h"

namespace rc {
namespace {

const char* const STYLE_NAMES[STYLE_COUNT][2] = {{"Klappen", "Split-flap"}, {"Nixie", "Nixie"}, {"VFD", "VFD"},
                                                 {"LED", "LED"}, {"LCD", "LCD"}, {"Punktmatrix", "Dot matrix"}};
const char* const DAYS[2][7] = {
  {"Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag", "Sonntag"},
  {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"}};
const char* const MONTHS[2][12] = {
  {"Januar", "Februar", "März", "April", "Mai", "Juni", "Juli", "August", "September", "Oktober", "November", "Dezember"},
  {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"}};

constexpr uint32_t TOAST_MS = 1400, DATE_MS = 6000;
constexpr int BRIGHT_STEPS[] = {5, 10, 25, 50, 75, 100};

Style* makeStyle(int id) {
  switch (id) {
    case STYLE_NIXIE: return makeNixie();
    case STYLE_VFD:   return makeVfd();
    case STYLE_LED:   return makeLed();
    case STYLE_LCD:   return makeLcd();
    case STYLE_MATRIX: return makeMatrix();
    default:          return makeFlap();
  }
}

void copy(char* to, size_t size, const char* from) { snprintf(to, size, "%s", from); }

}  // namespace

const char* const SHORT_DAYS[2][7] = {{"MO", "DI", "MI", "DO", "FR", "SA", "SO"}, {"MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"}};

const char* styleName(int style, bool english) { return STYLE_NAMES[clampi(style, 0, STYLE_COUNT - 1)][english]; }

void Clock::setTime(const Time& t) {
  // Automatischer Stilwechsel genau beim Wechsel von Stunde oder Tag. Größere Sprünge (Uhr gestellt,
  // andere Zeitzone) zählen nicht als Wechsel.
  if (time_.valid && t.valid && t.hour != time_.hour && t.minute == 0 && time_.minute == 59) {
    const int a = set[P_AUTO];
    if (a == AUTO_HOURLY || (a == AUTO_DAILY && t.hour == 0)) set.set(P_STYLE, (set[P_STYLE] + 1) % STYLE_COUNT);
  }
  time_ = t;
}

Scene Clock::scene() const {
  Scene s;
  const bool en = set[P_LANG] == 1;
  int fmt = set[P_DATEFMT];
  if (fmt == DATE_AUTO) fmt = en ? DATE_DMY_SLASH : DATE_DMY_DOT;
  const char dateSep = fmt == DATE_DMY_DOT ? '.' : fmt == DATE_ISO ? '-' : '/';
  s.english = en;
  s.seg16 = set[P_SEG16] && set[P_STYLE] == STYLE_LED;
  s.dots = {uint8_t(set[P_DOT_R]), uint8_t(set[P_DOT_G]), uint8_t(set[P_DOT_B])};
  s.count = set[P_SECONDS] || dateOn_ ? 6 : 4;
  s.weekday = time_.valid ? time_.weekday : -1;
  s.showDay = (set[P_WEEKDAY] || dateOn_) && set[P_STYLE] != STYLE_LED;   // LED zeigt nur Ziffern
  s.showDate = set[P_DATE] && !dateOn_;
  s.line = s.showDay || s.showDate;

  if (set[P_STYLE] == STYLE_NIXIE && !set[P_H24] && !dateOn_) s.line = true;   // AM/PM glüht in derselben Zeile

  int v[3];
  if (dateOn_) {                                         // Datum groß, darüber der Wochentag
    v[0] = time_.day; v[1] = time_.month; v[2] = time_.year % 100;
    if (fmt == DATE_MDY) { v[0] = time_.month; v[1] = time_.day; }
    if (fmt == DATE_ISO) { v[0] = time_.year % 100; v[2] = time_.day; }
    s.sep = dateSep;
    if (time_.valid) copy(s.caption, sizeof(s.caption), DAYS[en][time_.weekday]);
  } else {
    v[0] = time_.hour; v[1] = time_.minute; v[2] = time_.second;
    if (!set[P_H24]) {
      s.ampm = v[0] >= 12;
      v[0] = v[0] % 12 ? v[0] % 12 : 12;
    }
    s.sepOn = !set[P_BLINK] || time_.ms < 500;
    if (time_.valid) {
      const char *mon = MONTHS[en][time_.month - 1];
      char date[24] = "";
      if (set[P_DATE]) {
        if (!en) snprintf(date, sizeof(date), "%d. %s", time_.day, mon);
        else if (fmt == DATE_MDY) snprintf(date, sizeof(date), "%s %d", mon, time_.day);
        else snprintf(date, sizeof(date), "%d %s", time_.day, mon);
        const int y = time_.year, m = time_.month, d = time_.day;
        if (fmt == DATE_ISO) snprintf(s.date, sizeof(s.date), "%04u-%02u-%02u", y % 10000u, m % 100u, d % 100u);
        else snprintf(s.date, sizeof(s.date), "%02u%c%02u%c%04u", (fmt == DATE_MDY ? m : d) % 100u, dateSep, (fmt == DATE_MDY ? d : m) % 100u, dateSep, y % 10000u);
        // Jahrhundert weglassen: "25.12.2026" -> "25.12.26", "2026-12-25" -> "26-12-25"
        if (fmt == DATE_ISO) copy(s.shortDate, sizeof(s.shortDate), s.date + 2);
        else snprintf(s.shortDate, sizeof(s.shortDate), "%.6s%.2s", s.date, s.date + 8);
      }
      snprintf(s.caption, sizeof(s.caption), "%s%s%s", set[P_WEEKDAY] ? DAYS[en][time_.weekday] : "", set[P_WEEKDAY] && set[P_DATE] ? ", " : "", date);
    }
  }
  for (int i = 0; i < s.count; i++) {
    const int n = v[i / 2];
    s.digit[i] = time_.valid ? int8_t(i % 2 ? n % 10 : n / 10) : DASH;
  }
  if (!dateOn_ && !set[P_ZERO] && s.digit[0] == 0) s.digit[0] = BLANK;
  return s;
}

bool Clock::night() const {
  const int a = set[P_NFROM], b = set[P_NTO], m = time_.hour * 60 + time_.minute;
  if (!set[P_NIGHT] || !time_.valid || a == b) return false;
  return a < b ? m >= a && m < b : m >= a || m < b;      // über Mitternacht hinweg
}

int Clock::backlight() const { return set[night() ? P_NBRIGHT : P_BRIGHT]; }

int Clock::press(Key key, bool longPress, uint32_t now) {
  const bool en = set[P_LANG] == 1;
  if (key == Key::Boot) {
    if (longPress) { showInfo(now, 30000); return -1; }
    if (infoOn_) { hideInfo(); return -1; }              // erst die Info schließen
    set.set(P_STYLE, (set[P_STYLE] + 1) % STYLE_COUNT);
    toast(styleName(set[P_STYLE], en), -1, now);
    return P_STYLE;
  }
  if (!longPress) {
    if (infoOn_) { hideInfo(); return -1; }
    dateOn_ = !dateOn_;
    dateUntil_ = now + DATE_MS;
    return -1;
  }
  // Helligkeit: nächste Stufe, ganz oben wieder von vorn; nachts die der Nachtabsenkung
  const int p = night() ? P_NBRIGHT : P_BRIGHT;
  int next = BRIGHT_STEPS[0];
  for (int b : BRIGHT_STEPS) if (b > set[p]) { next = b; break; }
  set.set(p, next);
  char t[40];
  snprintf(t, sizeof(t), "%s %d %%", p == P_NBRIGHT ? (en ? "Night brightness" : "Helligkeit nachts") : (en ? "Brightness" : "Helligkeit"), next);
  toast(t, next, now);
  return p;
}

void Clock::toast(const char* text, int bar, uint32_t now) {
  copy(toast_, sizeof(toast_), text);
  toastBar_ = bar;
  toastUntil_ = now + TOAST_MS;
  toastOn_ = toastNew_ = true;
}

void Clock::setInfo(const char* title, const InfoLine* lines, int count) {
  count = clampi(count, 0, INFO_LINES);
  if (count == infoCount_ && !strcmp(title, title_) && !memcmp(lines, info_, sizeof(InfoLine) * count)) return;
  copy(title_, sizeof(title_), title);
  for (int i = 0; i < count; i++) info_[i] = lines[i];
  infoCount_ = count;
  infoNew_ = true;
}

void Clock::showInfo(uint32_t now, uint32_t ms) {
  infoOn_ = infoNew_ = true;
  infoUntil_ = now + ms;
}

void Clock::drawToast(Canvas& c) {
  const int w = c.textWidth(FONT_M, toast_), bw = (w > 120 || toastBar_ < 0 ? w : 120) + 36, h = toastBar_ < 0 ? 40 : 54;
  const int x = (W - bw) / 2, y = (H - h) / 2;
  c.roundRect(x - 1, y - 1, bw + 2, h + 2, 9, {90, 90, 96}, {70, 70, 76});
  c.roundRect(x, y, bw, h, 8, {24, 24, 28}, {16, 16, 19});
  c.text(FONT_M, (W - w) / 2, y + 20 - FONT_M.height / 2, toast_, {255, 255, 255});
  if (toastBar_ < 0) return;
  c.roundRect(x + 18, y + 38, bw - 36, 6, 3, {60, 60, 66}, {60, 60, 66});
  const float f = (bw - 36) * toastBar_ / 100.f;
  c.roundRect(x + 18, y + 38, f < 6 ? 6 : f, 6, 3, {255, 176, 64}, {255, 176, 64});
}

void Clock::drawInfo(Canvas& c) {
  c.fill(0, 0, W, H, {10, 10, 12});
  c.text(FONT_M, 16, 8, title_, {255, 255, 255});
  c.fill(16, 40, W - 32, 1, {70, 70, 76});
  int y = 48;
  for (int i = 0; i < infoCount_; i++, y += 23) {
    c.text(FONT_S, 16, y, info_[i].label, {170, 170, 178});
    c.text(FONT_S, 118, y, info_[i].value, {255, 176, 64});
  }
}

bool Clock::render(uint16_t* frame, uint32_t now) {
  Canvas c(frame);
  if (infoOn_ && int32_t(now - infoUntil_) >= 0) infoOn_ = false;
  if (infoOn_) {
    full_ = true;
    if (!infoNew_) return false;
    infoNew_ = false;
    drawInfo(c);
    return true;
  }
  if (dateOn_ && int32_t(now - dateUntil_) >= 0) dateOn_ = false;
  if (toastOn_ && int32_t(now - toastUntil_) >= 0) { toastOn_ = false; full_ = true; }
  if (shown_ != set[P_STYLE]) {
    delete style_;                                       // zuerst freigeben, die Masken brauchen Platz
    shown_ = set[P_STYLE];
    style_ = makeStyle(shown_);
    full_ = true;
  }
  const Scene s = scene();
  bool changed = style_->draw(c, s, now, full_ || toastNew_);
  if (!style_->ok()) {                                   // zu wenig Speicher: Klappen gehen immer
    delete style_;
    style_ = makeFlap();
    changed = style_->draw(c, s, now, true);
  }
  full_ = toastNew_ = false;
  if (toastOn_ && changed) {
    style_->draw(c, s, now, true);                       // Teilbilder können unter dem Schild liegen
    drawToast(c);
  }
  return changed;
}

}  // namespace rc
