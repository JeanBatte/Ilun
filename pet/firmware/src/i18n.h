#include "i18n_table.h"

char myName[13] = "Ilun";
uint8_t lang = 0;

const char *tx(const char *s) {
  static char pool[4][80];
  static uint8_t turn = 0;
  int lo = 0, hi = sizeof(PHRASES) / sizeof(PHRASES[0]) - 1;
  const char *out = nullptr;
  while (lo <= hi && !out) {
    int mid = (lo + hi) / 2, c = strcmp(s, PHRASES[mid].fr);
    if (!c) out = lang ? PHRASES[mid].en : s; else if (c < 0) hi = mid - 1; else lo = mid + 1;
  }
  if (!out) return s;
  const char *at = strstr(out, "Ilun");
  if (!at || !strcmp(myName, "Ilun")) return out;
  if (strstr(out, "veut dire") || strstr(out, "means")) return tx("On forme une belle équipe.");
  char *b = pool[turn++ & 3];
  snprintf(b, sizeof(pool[0]), "%.*s%s%s", (int)(at - out), out, myName, at + 4);
  return b;
}
