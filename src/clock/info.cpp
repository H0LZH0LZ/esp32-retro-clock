#include "info.h"
#include <stdio.h>
#include "../config.h"

namespace rc {

void setNetInfo(Clock& clock, const NetInfo& n) {
  const bool en = clock.set[P_LANG] == 1;
  InfoLine l[Clock::INFO_LINES] = {};
  int k = 0;
  auto add = [&](const char* de, const char* enText, const char* value, const char* tail = "") {
    if (k == Clock::INFO_LINES) return;
    snprintf(l[k].label, sizeof(l[k].label), "%s", en ? enText : de);
    snprintf(l[k].value, sizeof(l[k].value), "%s%s", value, tail);
    k++;
  };
  if (n.online) {
    add("Heimnetz", "Home network", n.ssid);
    if (!n.ap) add("Adresse", "Address", n.host, ".local");
    add(n.ap ? "Adresse" : "IP", n.ap ? "Address" : "IP", n.ip);
  }
  if (n.ap) {
    add("Setup-WLAN", "Setup Wi-Fi", n.apName);
    add("Passwort", "Password", n.apPass[0] ? n.apPass : en ? "none" : "keins");
    add("Seite", "Page", "http://", n.apIp);
  }
  if (!k) add("WLAN", "Wi-Fi", en ? "connecting …" : "verbinde …");
  clock.setInfo(en ? "Retro clock " FIRMWARE_VERSION : "Retro-Uhr " FIRMWARE_VERSION, l, k);
}

}  // namespace rc
