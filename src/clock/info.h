// WLAN-Info auf dem Display (BOOT lang), gleicher Text für Firmware und Demo
#pragma once
#include "clock.h"

namespace rc {
struct NetInfo {
  bool        online = false, ap = false;
  const char *ssid = "", *ip = "", *host = "";          // Heimnetz
  const char *apName = "", *apPass = "", *apIp = "";    // Setup-WLAN
};
void setNetInfo(Clock& clock, const NetInfo& n);
}  // namespace rc
