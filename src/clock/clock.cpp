#include "clock.h"
#include <stdio.h>
#include <string.h>
#include "fonts.h"

namespace rc {
namespace {

// Reihenfolge für BOOT, automatischen Wechsel und alle Seiten: erst die echten Uhren, dann die Fantasien.
// Die Nummern (StyleId) sind auf den Boards gespeichert und bleiben deshalb, wie sie sind.
const uint8_t STYLE_ORDER[] = {STYLE_FLAP, STYLE_NIXIE, STYLE_VFD, STYLE_LED, STYLE_LCD, STYLE_MATRIX, STYLE_WORDS, STYLE_METER, STYLE_PCB};
static_assert(sizeof(STYLE_ORDER) == STYLE_COUNT, "Jeder Stil einmal");
constexpr uint32_t TOAST_MS = 1400, DATE_MS = 6000, WAKE_MS = 10000;
constexpr uint32_t RING_MS = 5 * 60000, SNOOZE_MS = 9 * 60000;
constexpr int BRIGHT_STEPS[] = {5, 10, 25, 50, 75, 100};

Style* makeStyle(int id) {
  switch (id) {
    case STYLE_NIXIE: return makeNixie();
    case STYLE_VFD:   return makeVfd();
    case STYLE_LED:   return makeLed();
    case STYLE_LCD:   return makeLcd();
    case STYLE_MATRIX: return makeMatrix();
    case STYLE_WORDS: return makeWords();
    case STYLE_METER: return makeMeter();
    case STYLE_PCB: return makePcb();
    default:          return makeFlap();
  }
}

void copy(char* to, size_t size, const char* from) { snprintf(to, size, "%s", from); }

}  // namespace

const char* const DAYS[2][7] = {
  {"Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag", "Sonntag"},
  {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"}};
const char* const MONTHS[2][12] = {
  {"Januar", "Februar", "März", "April", "Mai", "Juni", "Juli", "August", "September", "Oktober", "November", "Dezember"},
  {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"}};
const char* const SHORT_DAYS[2][7] = {{"MO", "DI", "MI", "DO", "FR", "SA", "SO"}, {"MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"}};

int Clock::nextStyle() const {
  int at = 0;
  for (int i = 0; i < STYLE_COUNT; i++) if (STYLE_ORDER[i] == set[P_STYLE]) at = i;
  for (int i = 1; i <= STYLE_COUNT; i++) {
    const int id = STYLE_ORDER[(at + i) % STYLE_COUNT];
    if (set[P_STYLES] >> id & 1) return id;
  }
  return set[P_STYLE];
}

void Clock::setTime(const Time& t) {
  // Automatischer Stilwechsel genau beim Wechsel von Stunde oder Tag. Größere Sprünge (Uhr gestellt,
  // andere Zeitzone) zählen nicht als Wechsel.
  if (time_.valid && t.valid && t.hour != time_.hour && t.minute == 0 && time_.minute == 59) {
    const int a = set[P_AUTO];
    if (a == AUTO_HOURLY || (a == AUTO_DAILY && t.hour == 0)) {
      set.set(P_STYLE, nextStyle());
    }
  }
  const int minute = t.hour * 60 + t.minute;
  if (time_.valid && t.valid && minute != time_.hour * 60 + time_.minute && set[P_ALARM] && minute == set[P_ALTIME] &&
      (!set[P_ALDAYS] || (set[P_ALDAYS] >> t.weekday & 1))) alarmDue_ = true;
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
  const int color = set[P_STYLE] == STYLE_FLAP ? P_FLAP_R : set[P_STYLE] == STYLE_MATRIX ? P_DOT_R : set[P_STYLE] == STYLE_PCB ? P_PCB_R : -1;
  if (color >= 0) {                                      // je sechs Werte: Primär- und Sekundärfarbe
    s.primary = {uint8_t(set[color]), uint8_t(set[color + 1]), uint8_t(set[color + 2])};
    s.autoSecond = set[color + 3] < 0;
    if (!s.autoSecond) s.secondary = {uint8_t(set[color + 3]), uint8_t(set[color + 4]), uint8_t(set[color + 5])};
  }
  if (time_.valid) { s.hour = time_.hour; s.minute = time_.minute; s.spin = int16_t(time_.second * 20 + time_.ms / 50); s.tick = int16_t(time_.second * 40 + time_.ms / 25); }
  s.count = set[P_SECONDS] || dateOn_ ? 6 : 4;
  s.weekday = time_.valid ? time_.weekday : -1;
  s.showDay = (set[P_WEEKDAY] || dateOn_) && set[P_STYLE] != STYLE_LED;   // LED zeigt nur Ziffern
  s.showDate = set[P_DATE] && !dateOn_;
  s.line = s.showDay || s.showDate;

  if ((set[P_STYLE] == STYLE_NIXIE || set[P_STYLE] == STYLE_METER) && !set[P_H24] && !dateOn_) s.line = true;   // AM/PM steht in derselben Zeile

  s.flip = set[P_FLIP];
  const int left = timerView_ ? timerLeft(now_) : -1;
  if (left >= 0) {                                       // Timer statt Uhrzeit: 09:59 oder 1:29:59
    s.count = left >= 3600 ? 6 : 4;
    s.weekday = -1;
    s.showDay = s.showDate = false;
    s.line = set[P_STYLE] != STYLE_LED;                    // zeigt nur Ziffern
    copy(s.label, sizeof(s.label), "TIMER");
    copy(s.caption, sizeof(s.caption), "Timer");
    const int part[3] = {left / 3600, left / 60 % 60, left % 60};
    for (int i = 0; i < s.count; i++) {
      const int n = part[i / 2 + (s.count == 4)];
      s.digit[i] = int8_t(i % 2 ? n % 10 : n / 10);
    }
    if (s.count == 6 && !s.digit[0]) s.digit[0] = BLANK;
    return s;
  }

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
    s.monthFirst = fmt == DATE_MDY;
    if (time_.valid && set[P_DATE]) { s.month = int8_t(time_.month - 1); s.day = time_.day; }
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
  // Ziffernlauf kurz nach der vollen Stunde, die Stellen bleiben von links nach rechts stehen
  if (set[P_STYLE] == STYLE_NIXIE && set[P_NIXRUN] && time_.valid && !dateOn_ && time_.minute == 0 && time_.second >= 1 && time_.second <= 3) {
    const int t = (time_.second - 1) * 1000 + time_.ms;
    s.run = true;
    for (int i = 0; i < s.count; i++) {
      const int rest = 1500 + i * 1300 / (s.count - 1) - t;
      if (rest > 0 && s.digit[i] >= 0) s.digit[i] = int8_t((s.digit[i] + (rest + 89) / 90) % 10);
    }
  }
  return s;
}

bool Clock::night() const {
  const int a = set[P_NFROM], b = set[P_NTO], m = time_.hour * 60 + time_.minute;
  if (!set[P_NIGHT] || !time_.valid || a == b) return false;
  return a < b ? m >= a && m < b : m >= a || m < b;      // über Mitternacht hinweg
}

float Clock::backlight() const {
  if (ring_ != Ring::None) return 100;
  const float day = set[P_BRIGHT], dark = set[P_NBRIGHT];
  const int a = set[P_NFROM], b = set[P_NTO];
  float level = day;
  if (set[P_NIGHT] && time_.valid && a != b) {
    // Gleitet ab Beginn hinunter und ab Ende wieder hinauf, jeweils in P_NFADE Minuten
    const float fade = set[P_NFADE] * 60.f, len = ((b - a + 1440) % 1440) * 60.f;
    const float since = ((time_.hour * 60 + time_.minute - a + 1440) % 1440) * 60.f + time_.second + time_.ms / 1000.f;
    float k;
    if (since < len) k = fade > 0 ? clampf(since / fade, 0, 1) : 1;
    else k = fade > 0 ? clampf(clampf(len / fade, 0, 1) - (since - len) / fade, 0, 1) : 0;
    level = day + (dark - day) * k;
  }
  return awake_ && level < 30 ? 30 : level;
}

void Clock::startRing(Ring what, uint32_t now) {
  ring_ = what;
  ringSince_ = now;
  ringPhase_ = -1;
  infoOn_ = toastOn_ = dateOn_ = false;
}

void Clock::stopRing() {
  if (ring_ != Ring::None) full_ = true;
  ring_ = Ring::None;
  snooze_ = false;
}

void Clock::startTimer(uint32_t now, int minutes) {
  timerEnd_ = now + uint32_t(clampi(minutes, 1, 599)) * 60000;
  timerOn_ = timerView_ = true;
  if (ring_ == Ring::Timer) stopRing();
}

void Clock::stopTimer() { timerOn_ = timerView_ = false; }

int Clock::timerLeft(uint32_t now) const {
  if (!timerOn_) return -1;
  const int32_t left = int32_t(timerEnd_ - now);
  return left > 0 ? (left + 999) / 1000 : 0;
}

int Clock::takeChanged() {
  const int p = autoChanged_;
  autoChanged_ = -1;
  return p;
}

int Clock::press(Key key, bool longPress, uint32_t now) {
  const bool en = set[P_LANG] == 1;
  if (ring_ != Ring::None) {
    const bool later = ring_ == Ring::Alarm && key == Key::Key;
    stopRing();
    if (later) {
      snooze_ = true;
      snoozeAt_ = now + SNOOZE_MS;
      toast(en ? "9 minutes more" : "Noch 9 Minuten", -1, now);
    }
    return -1;
  }
  const bool dark = backlight() < .5f;
  awake_ = true;
  wakeUntil_ = now + WAKE_MS;
  if (dark && !(key == Key::Boot && longPress)) return -1;   // nur aufwecken
  if (key == Key::Boot) {
    if (longPress) { showInfo(now, 30000); return -1; }
    if (infoOn_) { hideInfo(); return -1; }              // erst die Info schließen
    set.set(P_STYLE, nextStyle());
    toastOn_ = false;                                    // kein Name, der neue Stil spricht für sich
    return P_STYLE;
  }
  if (!longPress) {
    if (infoOn_) { hideInfo(); return -1; }
    if (timerOn_) { timerView_ = !timerView_; return -1; }
    if (set[P_STYLE] == STYLE_WORDS) {                   // hat keine Ziffern: Datum als Schild
      char t[40];
      if (!time_.valid) return -1;
      snprintf(t, sizeof(t), en ? "%s, %d %s" : "%s, %d. %s", DAYS[en][time_.weekday], time_.day, MONTHS[en][time_.month - 1]);
      toast(t, -1, now);
      toastUntil_ = now + DATE_MS;
      return -1;
    }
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
  const int w = c.textWidth(TEXT_M, toast_), bw = (w > 120 || toastBar_ < 0 ? w : 120) + (w > 270 ? 20 : 36), h = toastBar_ < 0 ? 40 : 54;
  const int x = (W - bw) / 2, y = (H - h) / 2;
  c.roundRect(x - 1, y - 1, bw + 2, h + 2, 9, {90, 90, 96}, {70, 70, 76});
  c.roundRect(x, y, bw, h, 8, {24, 24, 28}, {16, 16, 19});
  c.text(TEXT_M, (W - w) / 2, y + 20 - TEXT_M.height / 2, toast_, {255, 255, 255});
  if (toastBar_ < 0) return;
  c.roundRect(x + 18, y + 38, bw - 36, 6, 3, {60, 60, 66}, {60, 60, 66});
  const float f = (bw - 36) * toastBar_ / 100.f;
  c.roundRect(x + 18, y + 38, f < 6 ? 6 : f, 6, 3, {255, 176, 64}, {255, 176, 64});
}

void Clock::drawRing(Canvas& c) {
  const bool en = set[P_LANG] == 1, alarm = ring_ == Ring::Alarm;
  char title[24];
  if (alarm) snprintf(title, sizeof(title), "%s %02d:%02d", en ? "Alarm" : "Wecker", set[P_ALTIME] / 60, set[P_ALTIME] % 60);
  else copy(title, sizeof(title), en ? "Time is up" : "Zeit ist um");
  const char* hint = alarm ? (en ? "BOOT: off · KEY: 9 min more" : "BOOT: aus · KEY: 9 min später") : (en ? "BOOT or KEY: off" : "BOOT oder KEY: aus");
  const int bw = 264, bh = 70, x = (W - bw) / 2, y = (H - bh) / 2;
  c.roundRect(x - 2, y - 2, bw + 4, bh + 4, 10, {255, 255, 255}, {255, 255, 255});
  c.roundRect(x, y, bw, bh, 8, {20, 20, 24}, {12, 12, 15});
  c.text(TEXT_M, (W - c.textWidth(TEXT_M, title)) / 2, y + 7, title, {255, 255, 255});
  c.text(TEXT_S, (W - c.textWidth(TEXT_S, hint)) / 2, y + 41, hint, {255, 176, 64});
}

void Clock::drawInfo(Canvas& c) {
  c.fill(0, 0, W, H, {10, 10, 12});
  c.text(TEXT_M, 16, 8, title_, {255, 255, 255});
  c.fill(16, 40, W - 32, 1, {70, 70, 76});
  int x = 0, y = 48;                                     // Werte rechts neben der breitesten Bezeichnung
  for (int i = 0; i < infoCount_; i++) { const int w = c.textWidth(TEXT_S, info_[i].label); if (w > x) x = w; }
  x += 28;
  int spare = INFO_LINES - infoCount_;                   // freie Zeilen für lange Werte, etwa das Passwort
  for (int i = 0; i < infoCount_; i++) {
    c.text(TEXT_S, 16, y, info_[i].label, {170, 170, 178});
    for (const char* rest = info_[i].value; rest; y += 23) {
      char part[sizeof(info_[i].value) + 4];
      copy(part, sizeof(part), rest);
      size_t n = strlen(part);
      const bool wrap = spare > 0;
      while (n && c.textWidth(TEXT_S, part) > W - 8 - x) {
        while (n && (part[--n] & 0xC0) == 0x80) {}        // Umlaute nicht zerschneiden
        copy(part + n, sizeof(part) - n, wrap ? "" : "…");
      }
      c.text(TEXT_S, x, y, part, {255, 176, 64});
      rest = wrap && rest[n] ? rest + n : nullptr;
      if (rest) spare--;
    }
  }
}

bool Clock::render(uint16_t* frame, uint32_t now) {
  Canvas c(frame);
  now_ = now;
  if (awake_ && int32_t(now - wakeUntil_) >= 0) awake_ = false;
  if (alarmDue_) {
    alarmDue_ = false;
    startRing(Ring::Alarm, now);
    if (!set[P_ALDAYS]) { set.set(P_ALARM, 0); autoChanged_ = P_ALARM; }      // einmaliger Wecker
  }
  if (snooze_ && int32_t(now - snoozeAt_) >= 0) { snooze_ = false; startRing(Ring::Alarm, now); }
  if (timerOn_ && int32_t(now - timerEnd_) >= 0) { stopTimer(); startRing(Ring::Timer, now); }
  if (ring_ != Ring::None && now - ringSince_ >= RING_MS) stopRing();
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
  if (ring_ != Ring::None) {                             // blinkt einmal je Sekunde: normal und umgekehrt
    const int8_t phase = int8_t((now - ringSince_) / 500 & 1);
    if (phase == ringPhase_) return false;
    ringPhase_ = phase;
    style_->draw(c, s, now, true);
    drawRing(c);
    if (phase) for (int i = 0; i < W * H; i++) frame[i] = uint16_t(~frame[i]);
    full_ = true;
    return true;
  }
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
