// Schreibt Einzelbilder aus dem echten Zeichencode als PPM nach stdout, eins hinter dem anderen.
//   preview <Stil> <Sekunden> <Zeile: 1 Wochentag + 2 Datum> <Sprache> <h24> <Stunde> <Minute> <Sekunde> <ab ms> <Schritt ms> <Bilder>
#include <stdio.h>
#include <stdlib.h>
#include "../src/clock/clock.h"

int main(int argc, char** argv) {
  if (argc < 12) return 1;
  int a[12];
  for (int i = 1; i < 12; i++) a[i] = atoi(argv[i]);
  static rc::Clock clock;
  static uint16_t frame[rc::W * rc::H];
  clock.set.set(rc::P_STYLE, a[1] % 10);
  clock.set.set(rc::P_SEG16, a[1] == 13);           // Stil 13: LED mit 16 Segmenten
  clock.set.set(rc::P_DISCS, a[1] == 15);           // Stil 15: Punktmatrix als Flip-Dot
  clock.set.set(rc::P_SECONDS, a[2]);
  clock.set.set(rc::P_WEEKDAY, a[3] & 1);
  clock.set.set(rc::P_DATE, a[3] >> 1);
  clock.set.set(rc::P_LANG, a[4]);
  clock.set.set(rc::P_H24, a[5]);
  const int start = (a[6] * 3600 + a[7] * 60 + a[8]) * 1000;
  int next = a[9];
  // Vorlauf von 2 s, damit das Einblenden des Stils vorbei ist
  for (int ms = -2000, done = 0; done < a[11]; ms += 10) {
    const int t = start + ms;
    rc::Time n;
    n.year = 2026; n.month = 12; n.day = 25; n.weekday = 4; n.valid = true;
    n.hour = int8_t(t / 3600000 % 24); n.minute = int8_t(t / 60000 % 60); n.second = int8_t(t / 1000 % 60); n.ms = int16_t(t % 1000);
    clock.setTime(n);
    clock.render(frame, uint32_t(ms + 100000));
    if (ms < next) continue;
    next += a[10];
    done++;
    printf("P6 %d %d 255\n", rc::W, rc::H);
    for (uint16_t p : frame) { const rc::Rgb c = rc::unpack(p); fwrite(&c, 1, 3, stdout); }
  }
}
