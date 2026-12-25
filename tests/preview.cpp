// Schreibt Einzelbilder aus dem echten Zeichencode als PPM nach stdout, eins hinter dem anderen.
//   preview <Stil> <Sekunden> <Zeile: 1 Wochentag + 2 Datum> <Röhren> <Sprache> <h24> <Stunde> <Minute> <Sekunde> <ab ms> <Schritt ms> <Bilder>
#include <stdio.h>
#include <stdlib.h>
#include "../src/clock/clock.h"

int main(int argc, char** argv) {
  if (argc < 13) return 1;
  int a[13];
  for (int i = 1; i < 13; i++) a[i] = atoi(argv[i]);
  static rc::Clock clock;
  static uint16_t frame[rc::W * rc::H];
  clock.set.set(rc::P_STYLE, a[1]);
  clock.set.set(rc::P_SECONDS, a[2]);
  clock.set.set(rc::P_WEEKDAY, a[3] & 1);
  clock.set.set(rc::P_DATE, a[3] >> 1);
  clock.set.set(rc::P_TUBE, a[4]);
  clock.set.set(rc::P_LANG, a[5]);
  clock.set.set(rc::P_H24, a[6]);
  const int start = (a[7] * 3600 + a[8] * 60 + a[9]) * 1000;
  int next = a[10];
  // Vorlauf von 2 s, damit das Einblenden des Stils vorbei ist
  for (int ms = -2000, done = 0; done < a[12]; ms += 10) {
    const int t = start + ms;
    rc::Time n;
    n.year = 2026; n.month = 12; n.day = 25; n.weekday = 4; n.valid = true;
    n.hour = int8_t(t / 3600000 % 24); n.minute = int8_t(t / 60000 % 60); n.second = int8_t(t / 1000 % 60); n.ms = int16_t(t % 1000);
    clock.setTime(n);
    clock.render(frame, uint32_t(ms + 100000));
    if (ms < next) continue;
    next += a[11];
    done++;
    printf("P6 %d %d 255\n", rc::W, rc::H);
    for (uint16_t p : frame) { const rc::Rgb c = rc::unpack(p); fwrite(&c, 1, 3, stdout); }
  }
}
