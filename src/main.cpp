// Retro-Uhr für das LILYGO T-Display-S3 (ESP32-S3, 1,9"-Display 320x170).
//
//   clock/      die Uhr ohne Hardware: Zeichencode, Stile, Einstellungen (auch für Tests und Demo)
//   app.h       gemeinsamer Zustand beider Kerne      net.cpp   WLAN
//   main.cpp    Display, Tasten, Uhrzeit, Speichern   web.cpp   Einstellungsseite
//
// BOOT kurz: nächster Stil     · lang: WLAN-Info anzeigen, Setup-WLAN öffnen
// Wecker oder Timer klingelt: BOOT schaltet aus, KEY verschiebt den Wecker um 9 Minuten
// KEY  kurz: Datum groß        · lang: Helligkeit
#include <Preferences.h>
#include <esp_sntp.h>
#include <sys/time.h>
#include <atomic>
#include "app.h"
#include "auth.h"
#include "button.h"
#include "config.h"
#include "lgfx_config.h"
#include "log.h"
#include "names.h"
#include "net.h"
#include "timezones.h"
#include "web.h"

static LGFX              lcd;
static rc::Clock         uhr;
static Button            bootButton(board::BTN_BOOT), keyButton(board::BTN_KEY);
static SemaphoreHandle_t mutex;
static uint16_t*         picture = nullptr;
static uint32_t          pictureNumber = 1;
static uint64_t          unsaved = 0;                     // ein Bit je Param
static uint32_t          changedAt = 0;
static_assert(rc::PARAM_COUNT <= 64, "unsaved reicht nicht");
static float             rate = 0;
static String            ntpServer;             // nur vom Netzwerk-Kern benutzt
static char              ntpBuffer[64];                   // SNTP merkt sich nur den Zeiger
static std::atomic<uint8_t>  source{0};
static std::atomic<uint32_t> syncedAt{0};

namespace app {
Lock::Lock()  { xSemaphoreTake(mutex, portMAX_DELAY); }
Lock::~Lock() { xSemaphoreGive(mutex); }

rc::Clock& clock()       { return uhr; }
uint16_t*  frame()       { return picture; }
uint32_t   frameNumber() { return pictureNumber; }
float      fps()         { return rate; }

void changed(int param) {
  unsaved |= uint64_t(1) << param;
  changedAt = millis();
}
void set(int param, int value) {
  const int old = uhr.set[param];
  uhr.set.set(param, value);
  if (uhr.set[param] != old) changed(param);
}

// Erst speichern, wenn 1,5 s Ruhe ist: beim Schieben eines Reglers kommen viele Werte
void saveSoon(uint32_t now) {
  uint64_t mask;
  rc::Settings copy;
  {
    Lock lock;
    if (!unsaved || now - changedAt < 1500) return;
    mask = unsaved;
    unsaved = 0;
    copy = uhr.set;
  }
  Preferences p;
  p.begin("rc-set");
  for (int i = 0; i < rc::PARAM_COUNT; i++) if (mask >> i & 1) p.putShort(rc::PARAMS[i].key, copy[i]);
  p.end();
}

String host() { return names::base(); }
String ntp()  { return ntpServer; }

static void putString(const char* key, const String& value) {
  Preferences p;
  p.begin("rc-set");
  p.putString(key, value);
  p.end();
}

static bool validName(const String& s, size_t max) {
  if (!s.length() || s.length() > max || s[0] == '-' || s[s.length() - 1] == '-') return false;
  for (size_t i = 0; i < s.length(); i++) {
    const char c = s[i];
    if (!isalnum(uint8_t(c)) && c != '-' && c != '.' && c != ':') return false;
  }
  return true;
}

static void startNtp() {
  strlcpy(ntpBuffer, ntpServer.c_str(), sizeof(ntpBuffer));
#if ESP_IDF_VERSION_MAJOR >= 5   // Arduino-Core 3.x (Arduino IDE)
  esp_sntp_stop();
  esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
  esp_sntp_setservername(0, ntpBuffer);
  esp_sntp_setservername(1, NTP_FALLBACK);
  esp_sntp_init();
#else                            // Arduino-Core 2.x (PlatformIO)
  sntp_stop();
  sntp_setoperatingmode(SNTP_OPMODE_POLL);
  sntp_setservername(0, ntpBuffer);
  sntp_setservername(1, NTP_FALLBACK);
  sntp_init();
#endif
}

bool setHost(const String& name) {
  if (!names::set(name)) return false;
  logbook::add("Name im Netz: %s.local", names::base().c_str());
  return true;
}

bool setNtp(const String& server) {
  if (!validName(server, sizeof(ntpBuffer) - 1)) return false;
  ntpServer = server;
  putString("ntp", server);
  startNtp();
  return true;
}

void setClock(double unixMs) {
  const timeval tv = {time_t(unixMs / 1000), suseconds_t(fmod(unixMs, 1000) * 1000)};
  settimeofday(&tv, nullptr);
  source = uint8_t(TimeSource::Phone);
  logbook::add("Uhrzeit vom Browser übernommen");
}

TimeSource timeSource() { return TimeSource(source.load()); }
uint32_t   lastSync()   { return syncedAt; }

void factoryReset() {
  for (const char* space : {"rc-set", "rc-wifi"}) {
    Preferences p;
    p.begin(space);
    p.clear();
    p.end();
  }
  names::erase();
  auth::erase();
  ESP.restart();
}
}  // namespace app

static void onNtp(timeval* tv) {
  source = uint8_t(app::TimeSource::Internet);
  if (!syncedAt) logbook::add("Uhrzeit aus dem Internet erhalten");
  syncedAt = uint32_t(tv->tv_sec);
}

// WLAN und Weboberfläche auf Kern 0: Auch eine langsame Abfrage bremst die Animation nicht
static void networkTask(void*) {
  net::begin(HOST_DEFAULT);
  sntp_set_time_sync_notification_cb(onNtp);
  app::startNtp();
  auth::begin();
  web::begin();
  for (;;) {
    const uint32_t now = millis();
    net::loop(now);
    web::loop();
    app::saveSoon(now);
    delay(2);
  }
}

static void readTime() {
  static int zone = -1;
  if (zone != uhr.set[rc::P_TZ]) {
    zone = uhr.set[rc::P_TZ];
    setenv("TZ", TIMEZONES[zone].posix, 1);
    tzset();
  }
  timeval tv;
  gettimeofday(&tv, nullptr);
  tm local;
  rc::Time t;
  if (tv.tv_sec > 1700000000 && localtime_r(&tv.tv_sec, &local)) {
    t.valid = true;
    t.year = local.tm_year + 1900; t.month = local.tm_mon + 1; t.day = local.tm_mday;
    t.weekday = (local.tm_wday + 6) % 7;
    t.hour = local.tm_hour; t.minute = local.tm_min; t.second = local.tm_sec > 59 ? 59 : local.tm_sec;
  }
  t.ms = tv.tv_usec / 1000;               // auch ohne Uhrzeit, damit der Doppelpunkt blinkt
  uhr.setTime(t);
}

static void press(rc::Key key, ButtonEvent e, uint32_t now) {
  if (e == ButtonEvent::None) return;
  const bool isLong = e == ButtonEvent::Long;
  if (key == rc::Key::Boot && isLong) net::requestAp();
  app::Lock lock;
  const int param = uhr.press(key, isLong, now);
  if (param >= 0) app::changed(param);
}

void setup() {
  Serial.begin(115200);
  pinMode(board::LCD_POWER, OUTPUT);      // Display-Versorgung einschalten
  digitalWrite(board::LCD_POWER, HIGH);
  mutex = xSemaphoreCreateMutex();
  logbook::begin();

  Preferences p;
  p.begin("rc-set");
  for (int i = 0; i < rc::PARAM_COUNT; i++) uhr.set.set(i, p.getShort(rc::PARAMS[i].key, rc::PARAMS[i].def));
  ntpServer = p.getString("ntp", NTP_DEFAULT);
  p.end();

  lcd.init();
  lcd.setRotation(uhr.set[rc::P_ROT] ? 3 : 1);
  lcd.fillScreen(TFT_BLACK);
  lcd.setBrightness(0);                   // wird in loop() sanft hochgefahren

  // 106 KB im internen RAM, vor dem WLAN reserviert; zur Not im PSRAM
  const size_t size = size_t(rc::W) * rc::H * 2;
  picture = static_cast<uint16_t*>(heap_caps_calloc(1, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  if (!picture) picture = static_cast<uint16_t*>(ps_calloc(1, size));
  logbook::add("Retro-Uhr " FIRMWARE_VERSION ", PSRAM %u KB frei", unsigned(ESP.getFreePsram() / 1024));
  if (!picture) logbook::add("FEHLER: kein Speicher für das Bild");

  bootButton.begin();
  keyButton.begin();
  xTaskCreatePinnedToCore(networkTask, "network", 12288, nullptr, 1, nullptr, 0);
}

void loop() {
  const uint32_t now = millis();
  press(rc::Key::Boot, bootButton.poll(now), now);
  press(rc::Key::Key, keyButton.poll(now), now);

  static uint32_t lastFrame = 0;
  if (!picture || now - lastFrame < FRAME_MS) { delay(1); return; }
  lastFrame = now;

  static int rotation = -1;
  int  target;
  bool draw;
  const char* ringLog = nullptr;
  {
    app::Lock lock;
    readTime();
    draw = uhr.render(picture, now);
    if (draw) pictureNumber++;
    const float level = uhr.backlight();
    target = int(2.55f * level + .5f);
    if (level > 0 && !target) target = 1;
    const int param = uhr.takeChanged();
    if (param >= 0) app::changed(param);
    static rc::Clock::Ring rang = rc::Clock::Ring::None;
    if (uhr.ringing() != rang) {
      rang = uhr.ringing();
      ringLog = rang == rc::Clock::Ring::Alarm ? "Wecker klingelt" : rang == rc::Clock::Ring::Timer ? "Timer abgelaufen" : nullptr;
    }
    if (rotation != uhr.set[rc::P_ROT]) {
      rotation = uhr.set[rc::P_ROT];
      lcd.setRotation(rotation ? 3 : 1);
      draw = true;
    }
  }
  if (ringLog) logbook::add("%s", ringLog);
  if (draw) lcd.pushImage(0, 0, rc::W, rc::H, reinterpret_cast<const lgfx::rgb565_t*>(picture));

  static int light = 0;                   // Helligkeit gleitend nachführen
  if (light != target) {
    const int step = max(1, abs(target - light) / 8);
    light += light < target ? step : -step;
    lcd.setBrightness(light);
  }

  static uint32_t frames = 0, since = 0;
  frames += draw;
  if (now - since >= 5000) {
    app::Lock lock;
    rate = frames * 1000.0f / (now - since);
    frames = 0;
    since = now;
  }
}
