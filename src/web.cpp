#include "web.h"
#include <WebServer.h>
#include <WiFi.h>
#include "app.h"
#include "auth.h"
#include "config.h"
#include "log.h"
#include "names.h"
#include "net.h"
#include "timezones.h"
#include "webpage.h"

namespace web {
namespace {
WebServer server(80);
uint16_t* shot = nullptr;                    // Kopie des Bildes, damit das Senden niemanden aufhält
bool      reconnectPending = false, restartPending = false, resetPending = false;
uint32_t  pendingAt = 0;
constexpr size_t SHOT_SIZE = size_t(rc::W) * rc::H * 2;

String quote(const String& s) {
  String o = "\"";
  for (size_t i = 0; i < s.length(); i++) {
    const char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (uint8_t(c) < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
    else o += c;
  }
  return o + '"';
}

void json(const String& s) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", s);
}
void result(const char* code) { json(String("{\"r\":\"") + code + "\"}"); }   // Text dazu hat die Seite

// Über das Setup-WLAN geht es immer ohne Passwort: Wer es mit der Taste öffnet, steht vor der Uhr.
// So kommt man auch mit vergessenem Passwort wieder hinein.
bool allowed() {
  if (!auth::enabled() || (net::apOn() && server.client().localIP() == WiFi.softAPIP())) return true;
  return auth::valid(server.header("X-Token"));
}

void onGet(const char* path, void (*handler)()) {
  server.on(path, HTTP_GET, [handler] {
    if (!allowed()) { server.send(401, "application/json", "{\"r\":\"login\"}"); return; }
    handler();
  });
}

// Ändernde Anfragen nur von der eigenen Seite annehmen, nicht von fremden Webseiten im selben Browser
void onPost(const char* path, void (*handler)(), bool open = false) {
  server.on(path, HTTP_POST, [handler, open] {
    const String origin = server.header("Origin");
    if (origin.length() && origin != "http://" + server.hostHeader()) { server.send(403, "text/plain", "origin"); return; }
    if (!open && !allowed()) { server.send(401, "application/json", "{\"r\":\"login\"}"); return; }
    handler();
  });
}

void sendConfig(const char* bad = "") {
  rc::Settings s;
  { app::Lock lock; s = app::clock().set; }
  String j = "{\"p\":{";
  j.reserve(1500);
  for (int i = 0; i < rc::PARAM_COUNT; i++) {
    const rc::ParamInfo& p = rc::PARAMS[i];
    if (i) j += ',';
    j += String('"') + p.key + "\":[" + s[i] + ',' + p.min + ',' + p.max + ',' + p.def + ']';
  }
  j += "},\"host\":" + quote(app::host()) + ",\"ntp\":" + quote(app::ntp()) + ",\"bad\":\"" + bad + "\",\"zones\":[";
  for (int i = 0; i < rc::TZ_COUNT; i++) j += String(i ? ",\"" : "\"") + TIMEZONES[i].name + '"';
  json(j + "]}");
}

void postConfig() {
  {
    app::Lock lock;
    for (int i = 0; i < rc::PARAM_COUNT; i++)
      if (server.hasArg(rc::PARAMS[i].key)) app::set(i, int(constrain(server.arg(rc::PARAMS[i].key).toInt(), -1L, 32767L)));
  }
  const char* bad = "";
  if (server.hasArg("host") && !app::setHost(server.arg("host"))) bad = "host";
  if (server.hasArg("ntp") && !app::setNtp(server.arg("ntp"))) bad = "ntp";
  sendConfig(bad);
}

void postDefaults() {
  {
    app::Lock lock;
    for (int i = 0; i < rc::PARAM_COUNT; i++) if (i != rc::P_LANG) app::set(i, rc::PARAMS[i].def);
  }
  logbook::add("Einstellungen auf Standard zurückgesetzt");
  sendConfig();
}

void postPress() {
  const bool boot = server.arg("key") == "boot", isLong = server.arg("long") == "1";
  if (boot && isLong) net::requestAp();
  {
    app::Lock lock;
    const int param = app::clock().press(boot ? rc::Key::Boot : rc::Key::Key, isLong, millis());
    if (param >= 0) app::changed(param);
  }
  sendConfig();
}

void sendScreen() {
  uint32_t number;
  {
    app::Lock lock;
    number = app::frameNumber();
    if (!shot || !app::frame() || strtoul(server.arg("since").c_str(), nullptr, 10) == number) number = 0;
    else memcpy(shot, app::frame(), SHOT_SIZE);
  }
  server.sendHeader("Cache-Control", "no-store");
  if (!number) { server.send(204, "text/plain", ""); return; }
  server.sendHeader("X-Frame", String(number));
  server.send_P(200, "application/octet-stream", reinterpret_cast<const char*>(shot), SHOT_SIZE);
}

void postTime() {
  const double ms = server.arg("t").toDouble();
  const bool known = time(nullptr) > 1700000000;         // sonst hat die Uhrzeit aus dem Internet Vorrang
  if (ms < 1.7e12 || ms > 4.1e12) { result("invalid"); return; }
  if (!known || server.arg("force") == "1") app::setClock(ms);
  result("ok");
}

void postTimer() {
  app::Lock lock;
  const int minutes = server.arg("start").toInt();
  if (minutes > 0) app::clock().startTimer(millis(), minutes);
  else app::clock().stopTimer();
}

void sendToken() { json("{\"r\":\"ok\",\"token\":\"" + auth::token() + "\"}"); }

void postLogin() {
  switch (auth::login(server.arg("pw"))) {
    case auth::Result::Ok:    sendToken(); break;
    case auth::Result::Wrong: result("wrong"); break;
    case auth::Result::Wait:  result("wait"); break;
  }
}

void postPassword() {
  if (auth::set(server.arg("pw"))) sendToken();
  else result("short");
}

void sendStatus() {
  const bool on = net::online();
  char clock[40] = "";
  float fps;
  bool  night, snooze;
  int   timer, ring;
  {
    app::Lock lock;
    const rc::Time& t = app::clock().time();
    if (t.valid) snprintf(clock, sizeof(clock), "%04d-%02d-%02d %02d:%02d:%02d", t.year, t.month, t.day, t.hour, t.minute, t.second);
    fps = app::fps();
    night = app::clock().night();
    snooze = app::clock().snoozing();
    ring = int(app::clock().ringing());
    timer = app::clock().timerLeft(millis());
  }
  const uint32_t sync = app::lastSync();
  String j = "{" + names::json() + ",\"online\":" + (on ? 1 : 0) + ",\"ssid\":" + quote(on ? WiFi.SSID() : String()) +
             ",\"ip\":\"" + (on ? WiFi.localIP().toString() : String()) + "\",\"rssi\":" + (on ? WiFi.RSSI() : 0) +
             ",\"ap\":" + (net::apOn() ? 1 : 0) + ",\"appass\":" + (net::apPass().length() ? 1 : 0) +
             ",\"fps\":" + String(fps, 1) + ",\"heap\":" + ESP.getFreeHeap() / 1024 + ",\"psram\":" + ESP.getFreePsram() / 1024 +
             ",\"up\":" + millis() / 1000 + ",\"night\":" + (night ? 1 : 0) + ",\"ring\":" + ring + ",\"snooze\":" + (snooze ? 1 : 0) + ",\"timer\":" + timer +
             ",\"pw\":" + (auth::enabled() ? 1 : 0) + ",\"src\":" + int(app::timeSource()) +
             ",\"sync\":" + (sync ? int(time(nullptr) - sync) : -1) +
             ",\"v\":\"" FIRMWARE_VERSION "\",\"time\":\"" + clock + "\",\"nets\":[";
  for (int i = 0; i < net::count(); i++) j += (i ? "," : "") + quote(net::ssid(i));
  json(j + "]}");
}

// Erster Aufruf startet die Suche, weitere (mit ?poll) holen das Ergebnis ab
void sendScan() {
  if (!server.hasArg("poll")) net::startScan();
  if (net::scanning()) { json("{\"running\":1}"); return; }
  String j = "{\"running\":0,\"networks\":[";
  for (int i = 0; i < net::foundCount(); i++) {
    const net::Found& f = net::found(i);
    j += String(i ? "," : "") + "{\"ssid\":" + quote(f.ssid) + ",\"rssi\":" + f.rssi + ",\"open\":" + (f.open ? 1 : 0) + "}";
  }
  json(j + "]}");
}

void soon(bool& what) { what = true; pendingAt = millis() + 500; }   // erst antworten

void postWifi() {
  String ssid = server.arg("ssid");
  ssid.trim();
  if (!net::validNet(ssid, server.arg("pw"))) { result("invalid"); return; }
  if (!net::add(ssid, server.arg("pw"))) { result("full"); return; }
  result("ok");
  soon(reconnectPending);
}

void postWifiDelete() {
  const String ssid = server.arg("ssid");
  const bool current = net::online() && WiFi.SSID() == ssid;
  if (!net::remove(ssid)) { result("notfound"); return; }
  result("ok");
  if (current) soon(reconnectPending);
}
}  // namespace

void begin() {
  shot = static_cast<uint16_t*>(ps_malloc(SHOT_SIZE));
  static const char* const HEADERS[] = {"Origin", "X-Token"};
  server.collectHeaders(const_cast<const char**>(HEADERS), 2);
  server.on("/", HTTP_GET, [] {
    server.sendHeader("Content-Encoding", "gzip");
    server.sendHeader("Cache-Control", "no-cache");
    server.send_P(200, "text/html; charset=utf-8", reinterpret_cast<const char*>(PAGE_GZ), PAGE_GZ_LEN);
  });
  server.on("/font.woff2", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "max-age=31536000");
    server.send_P(200, "font/woff2", reinterpret_cast<const char*>(FONT_WOFF2), FONT_WOFF2_LEN);
  });
  onGet("/api/config", [] { sendConfig(); });
  onGet("/api/screen", sendScreen);
  onGet("/api/status", sendStatus);
  onGet("/api/scan", sendScan);
  onGet("/api/log", [] {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/plain; charset=utf-8", logbook::text());
  });
  onPost("/api/config", postConfig);
  onPost("/api/defaults", postDefaults);
  onPost("/api/press", postPress);
  onPost("/api/time", postTime);
  onPost("/api/wifi", postWifi);
  onPost("/api/wifi/delete", postWifiDelete);
  onPost("/api/appass", [] { result(net::setApPass(server.arg("pw")) ? "ok" : "invalid"); });
  onPost("/api/timer", [] { postTimer(); result("ok"); });
  onPost("/api/ringoff", [] { { app::Lock lock; app::clock().stopRing(); } result("ok"); });
  onPost("/api/password", postPassword);
  onPost("/api/login", postLogin, true);
  onPost("/api/restart", [] { result("ok"); soon(restartPending); });
  onPost("/api/reset", [] { result("ok"); soon(resetPending); });
  server.onNotFound([] {
    if (!net::apOn()) { server.send(404, "text/plain", "404"); return; }
    // Setup-WLAN: das Handy fragt fremde Adressen ab und öffnet dann von selbst diese Seite
    server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
    server.send(302, "text/plain", "");
  });
  server.begin();
}

void loop() {
  server.handleClient();
  if (int32_t(millis() - pendingAt) < 0) return;
  if (resetPending) app::factoryReset();
  if (restartPending) ESP.restart();
  if (reconnectPending) {
    reconnectPending = false;
    net::reconnect();
  }
}
}  // namespace web
