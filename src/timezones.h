// Zeitzonen zur Auswahl: Name nach IANA und Regel samt Sommerzeit im POSIX-Format.
// Gespeichert wird die Nummer, deshalb neue nur hinten anfügen (und TZ_COUNT erhöhen).
#pragma once
#include "clock/settings.h"

struct Timezone { const char* name; const char* posix; };

static const Timezone TIMEZONES[] = {
  {"Europe/Berlin", "CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Europe/London", "GMT0BST,M3.5.0/1,M10.5.0"},
  {"Europe/Lisbon", "WET0WEST,M3.5.0/1,M10.5.0"},
  {"Europe/Athens", "EET-2EEST,M3.5.0/3,M10.5.0/4"},
  {"Europe/Helsinki", "EET-2EEST,M3.5.0/3,M10.5.0/4"},
  {"Europe/Istanbul", "<+03>-3"},
  {"Europe/Moscow", "MSK-3"},
  {"Atlantic/Reykjavik", "GMT0"},
  {"America/St_Johns", "NST3:30NDT,M3.2.0,M11.1.0"},
  {"America/New_York", "EST5EDT,M3.2.0,M11.1.0"},
  {"America/Chicago", "CST6CDT,M3.2.0,M11.1.0"},
  {"America/Denver", "MST7MDT,M3.2.0,M11.1.0"},
  {"America/Phoenix", "MST7"},
  {"America/Los_Angeles", "PST8PDT,M3.2.0,M11.1.0"},
  {"America/Anchorage", "AKST9AKDT,M3.2.0,M11.1.0"},
  {"Pacific/Honolulu", "HST10"},
  {"America/Sao_Paulo", "<-03>3"},
  {"Asia/Dubai", "<+04>-4"},
  {"Asia/Kolkata", "IST-5:30"},
  {"Asia/Singapore", "<+08>-8"},
  {"Asia/Tokyo", "JST-9"},
  {"Australia/Sydney", "AEST-10AEDT,M10.1.0,M4.1.0/3"},
  {"Pacific/Auckland", "NZST-12NZDT,M9.5.0,M4.1.0/3"},
  {"UTC", "UTC0"},
};
static_assert(sizeof(TIMEZONES) / sizeof(TIMEZONES[0]) == rc::TZ_COUNT, "TZ_COUNT in settings.h anpassen");
