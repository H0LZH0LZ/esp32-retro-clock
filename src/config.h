// Feste Vorgaben. Was man im Betrieb ändern kann, steht in clock/settings.h.
#pragma once
#include <stdint.h>

#define FIRMWARE_VERSION "1.1.0"

static constexpr const char* AP_NAME      = "Retro-Clock";        // Setup-WLAN
static constexpr const char* HOST_DEFAULT = "retro-clock";        // http://retro-clock.local
static constexpr const char* NTP_DEFAULT  = "de.pool.ntp.org";
static constexpr const char* NTP_FALLBACK = "pool.ntp.org";

static constexpr uint32_t FRAME_MS      = 20;                     // höchstens 50 Bilder/s
static constexpr uint32_t FIRST_INFO_MS = 600000;                 // WLAN-Info beim ersten Start

// Tasten, Zeiten in ms
static constexpr uint32_t BTN_DEBOUNCE_MS = 30;
static constexpr uint32_t BTN_LONG_MS     = 700;
