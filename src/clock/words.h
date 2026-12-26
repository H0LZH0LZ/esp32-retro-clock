// Wortuhr: Buchstabenfeld und welche Wörter zu einer Uhrzeit leuchten (deutsch und englisch)
#pragma once
#include <stdint.h>

namespace rc {
namespace words {

constexpr int COLS = 16, ROWS = 8;

struct Word { uint8_t row, col, len; };                      // Lage im Feld, in Zeichen

// Je Zeile 16 Zeichen (Umlaute zählen als eines)
extern const char* const GRID[2][ROWS];

// Wörter in Lesereihenfolge, höchstens 8; hour 0..23, minute 0..59 (auf 5 Minuten abgerundet).
// weekday 0 = Montag oder -1, half 0 = AM, 1 = PM (nur englisch) oder -1
int select(int hour, int minute, bool english, int weekday, int half, Word* out);

}  // namespace words
}  // namespace rc
