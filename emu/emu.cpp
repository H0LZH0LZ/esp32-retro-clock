// Browser-Demo: bindet den unveränderten Zeichencode der Firmware (src/clock) an JavaScript an.
// Gebaut von tools/build_web.sh, benutzt über web/clock-view.js.
#include "../src/clock/info.h"
#include "../src/timezones.h"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

static rc::Clock uhr;
static uint16_t  frame[rc::W * rc::H];
static uint32_t  rgba[rc::W * rc::H];

EXPORT(params) int params_() { return rc::PARAM_COUNT; }
EXPORT(key) const char* key_(int i) { return rc::PARAMS[i].key; }
EXPORT(limit) int limit_(int i, int what) {   // 0 kleinster, 1 größter, 2 Standardwert
  return what == 0 ? rc::PARAMS[i].min : what == 1 ? rc::PARAMS[i].max : rc::PARAMS[i].def;
}
EXPORT(get) int get_(int i) { return uhr.set[i]; }
EXPORT(set) void set_(int i, int v) { uhr.set.set(i, v); }
EXPORT(zones) int zones_() { return rc::TZ_COUNT; }
EXPORT(zone) const char* zone_(int i) { return TIMEZONES[i].name; }
EXPORT(backlight) float backlight_() { return uhr.backlight(); }
EXPORT(timer) void timer_(int minutes, double now) { if (minutes > 0) uhr.startTimer(uint32_t(now), minutes); else uhr.stopTimer(); }
EXPORT(timerLeft) int timerLeft_(double now) { return uhr.timerLeft(uint32_t(now)); }
EXPORT(ring) int ring_() { return int(uhr.ringing()); }
EXPORT(ringoff) void ringoff_() { uhr.stopRing(); }
EXPORT(snooze) int snooze_() { return uhr.snoozing(); }

EXPORT(time) void time_(int year, int month, int day, int weekday, int hour, int minute, int second, int ms) {
  rc::Time t;
  t.year = int16_t(year); t.month = int8_t(month); t.day = int8_t(day); t.weekday = int8_t(weekday);
  t.hour = int8_t(hour); t.minute = int8_t(minute); t.second = int8_t(second); t.ms = int16_t(ms); t.valid = true;
  uhr.setTime(t);
}

EXPORT(press) int press_(int key, int longPress, double now) {
  if (key == 0 && longPress) {
    rc::NetInfo n;
    n.online = n.ap = true;
    n.ssid = "FRITZ!Box Demo"; n.ip = "192.168.178.42"; n.host = "retro-clock"; n.apName = "Retro-Clock"; n.apIp = "192.168.4.1";
    rc::setNetInfo(uhr, n);
  }
  return uhr.press(key ? rc::Key::Key : rc::Key::Boot, longPress != 0, uint32_t(now));
}

EXPORT(frame) const uint32_t* frame_(double now) {   // 0, wenn sich nichts geändert hat
  if (!uhr.render(frame, uint32_t(now))) return nullptr;
  for (int i = 0; i < rc::W * rc::H; i++) {
    const rc::Rgb c = rc::unpack(frame[i]);
    rgba[i] = 0xFF000000u | uint32_t(c.b) << 16 | uint32_t(c.g) << 8 | c.r;
  }
  return rgba;
}
