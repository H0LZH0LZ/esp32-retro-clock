#include "auth.h"
#include <Preferences.h>
#include <esp_random.h>
#include <mbedtls/md.h>
#include "log.h"

namespace auth {
namespace {
constexpr int      ROUNDS = 2000, TRIES = 5;
constexpr uint32_t WAIT_MS = 30000;
struct Data { uint8_t salt[16], hash[32], token[16]; };
Data     data;
bool     active = false;
int      wrong = 0;
uint32_t waitSince = 0;

void hashOf(const String& password, const uint8_t* salt, uint8_t* out) {
  const mbedtls_md_info_t* md = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  uint8_t buffer[32 + 16 + 64];
  const size_t n = password.length() > 63 ? 63 : password.length();
  memset(buffer, 0, 32);
  memcpy(buffer + 32, salt, 16);
  memcpy(buffer + 48, password.c_str(), n);
  for (int i = 0; i < ROUNDS; i++) mbedtls_md(md, buffer, 48 + n, buffer);
  memcpy(out, buffer, 32);
  memset(buffer, 0, sizeof(buffer));
}

// Dauert immer gleich lang, egal an welcher Stelle der Unterschied liegt
bool same(const uint8_t* a, const uint8_t* b, size_t n) {
  uint8_t d = 0;
  for (size_t i = 0; i < n; i++) d |= a[i] ^ b[i];
  return d == 0;
}
}  // namespace

void begin() {
  Preferences p;
  p.begin("rc-auth");
  active = p.getBytesLength("data") == sizeof(data) && p.getBytes("data", &data, sizeof(data)) == sizeof(data);
  p.end();
}

bool enabled() { return active; }

void erase() {
  Preferences p;
  p.begin("rc-auth");
  p.clear();
  p.end();
  active = false;
}

bool set(const String& password) {
  if (!password.length()) {
    erase();
    logbook::add("Passwort der Einstellungsseite entfernt");
    return true;
  }
  if (password.length() < 4 || password.length() > 63) return false;
  esp_fill_random(data.salt, sizeof(data.salt));
  esp_fill_random(data.token, sizeof(data.token));      // alle anderen Geräte müssen sich neu anmelden
  hashOf(password, data.salt, data.hash);
  Preferences p;
  p.begin("rc-auth");
  p.putBytes("data", &data, sizeof(data));
  p.end();
  active = true;
  wrong = 0;
  logbook::add("Passwort der Einstellungsseite gesetzt");
  return true;
}

Result login(const String& password) {
  if (!active) return Result::Ok;
  if (wrong >= TRIES) {
    if (millis() - waitSince < WAIT_MS) return Result::Wait;
    wrong = 0;
  }
  uint8_t h[32];
  hashOf(password, data.salt, h);
  if (same(h, data.hash, sizeof(h))) { wrong = 0; return Result::Ok; }
  if (++wrong >= TRIES) {
    waitSince = millis();
    logbook::add("Einstellungsseite: %d falsche Passwörter", TRIES);
  }
  return Result::Wrong;
}

String token() {
  char t[2 * sizeof(data.token) + 1] = "";
  if (active) for (size_t i = 0; i < sizeof(data.token); i++) snprintf(t + 2 * i, 3, "%02x", data.token[i]);
  return t;
}

bool valid(const String& given) {
  const String t = token();
  return !active || (given.length() == t.length() && same(reinterpret_cast<const uint8_t*>(given.c_str()), reinterpret_cast<const uint8_t*>(t.c_str()), t.length()));
}
}  // namespace auth
