// Die Uhr ohne Hardware: bekommt Uhrzeit, Einstellungen und Tastendrücke und zeichnet das Bild.
// Firmware, PC-Tests und Browser-Demo benutzen genau diese Klasse.
#pragma once
#include "settings.h"
#include "style.h"

namespace rc {

struct Time {
  int16_t year = 2026;
  int8_t  month = 1, day = 1, weekday = 3;    // weekday: 0 = Montag
  int8_t  hour = 0, minute = 0, second = 0;
  int16_t ms = 0;
  bool    valid = false;                      // false: noch keine Uhrzeit bekannt
};

enum class Key : uint8_t { Boot, Key };

struct InfoLine { char label[24]; char value[64]; };   // WLAN-Passwörter haben bis zu 63 Zeichen

class Clock {
public:
  static constexpr int INFO_LINES = 5;

  ~Clock() { delete style_; }

  Settings set;                               // Änderungen greifen beim nächsten render()
  void setTime(const Time& t);
  const Time& time() const { return time_; }

  // Ist das Display nachts aus, weckt der erste Druck es nur für einige Sekunden. Klingelt Wecker oder
  // Timer, schaltet BOOT ihn aus, KEY verschiebt den Wecker um 9 Minuten.
  // BOOT kurz: nächster Stil, lang: WLAN-Info. KEY kurz: Datum für einige Sekunden groß
  // (läuft der Timer: Wechsel zwischen Timer und Uhrzeit),
  // lang: Helligkeit. Rückgabe: geänderte Einstellung (Param) oder -1. Die WLAN-Info (BOOT lang) öffnet sich hier,
  // das Setup-WLAN dazu muss die Firmware öffnen.
  int press(Key key, bool longPress, uint32_t now);

  void setInfo(const char* title, const InfoLine* lines, int count);
  void showInfo(uint32_t now, uint32_t ms);
  void hideInfo() { infoOn_ = false; }
  bool infoOn() const { return infoOn_; }

  bool render(uint16_t* frame, uint32_t now); // true, wenn sich das Bild geändert hat
  bool night() const;                         // Nachtabsenkung gerade aktiv
  float backlight() const;                    // Beleuchtung in % für die aktuelle Uhrzeit, 0 = aus

  enum class Ring : uint8_t { None, Alarm, Timer };
  Ring ringing() const { return ring_; }
  void stopRing();                            // auch: Schlummern beenden
  bool snoozing() const { return snooze_; }
  void startTimer(uint32_t now, int minutes);
  void stopTimer();
  int  timerLeft(uint32_t now) const;         // Sekunden, -1 = läuft nicht
  int  takeChanged();                         // von selbst geänderte Einstellung (zum Speichern) oder -1

  Scene scene() const;                        // für die Tests offen
  bool  dateShown() const { return dateOn_; } // KEY kurz: Datum groß

private:
  int  nextStyle() const;                    // nächster eingeschalteter Stil
  void toast(const char* text, int bar, uint32_t now);
  void startRing(Ring what, uint32_t now);
  void drawRing(Canvas& c);
  void drawToast(Canvas& c);
  void drawInfo(Canvas& c);

  Time     time_;
  uint32_t now_ = 0;                          // Zeitpunkt des letzten render()
  uint32_t wakeUntil_ = 0;
  bool     awake_ = false;
  Ring     ring_ = Ring::None;
  uint32_t ringSince_ = 0, snoozeAt_ = 0, timerEnd_ = 0;
  bool     alarmDue_ = false, snooze_ = false, timerOn_ = false, timerView_ = false;
  int8_t   ringPhase_ = -1;
  int      autoChanged_ = -1;
  Style*   style_ = nullptr;
  int      shown_ = -1;                       // Stil, der gerade gezeichnet wird
  bool     full_ = true;                      // Überlagerung verschwunden: alles neu
  char     toast_[40] = "";
  int      toastBar_ = -1;                    // Balken in %, -1 = keiner
  uint32_t toastUntil_ = 0;
  bool     toastOn_ = false, toastNew_ = false;
  bool     dateOn_ = false;
  uint32_t dateUntil_ = 0;
  bool     infoOn_ = false, infoNew_ = false;
  uint32_t infoUntil_ = 0;
  char     title_[40] = "";
  InfoLine info_[INFO_LINES] = {};
  int      infoCount_ = 0;
};


}  // namespace rc
