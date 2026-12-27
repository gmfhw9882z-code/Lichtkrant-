// Jarigen.h - meer verjaardagen (versie 5.62) en de dagen tot een datum. Alleen rekenwerk: te testen op de computer.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAX_JARIG 20
struct Jarige { uint8_t d, m; uint16_t j; char n[24]; };  // j = geboortejaar, 0 = onbekend

inline bool schrikkelJaar(int j) { return (j % 4 == 0 && j % 100 != 0) || j % 400 == 0; }
// Dagnummer (dagen sinds 1970), voor verschillen tussen datums
inline long dagNummer(int j, int m, int d) {
  j -= m <= 2;
  long era = j / 400, yoe = j - era * 400;
  long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}
inline int cijfers(const char *&s, int max) {
  int v = 0, n = 0;
  while (n < max && *s >= '0' && *s <= '9') { v = v * 10 + (*s++ - '0'); n++; }
  return n ? v : -1;
}
// "DD-MM NAAM" of "DD-MM-JJJJ NAAM"
inline bool leesJarige(const char *s, Jarige &x) {
  while (*s == ' ') s++;
  int d = cijfers(s, 2);
  if (d < 0 || *s != '-') return false;
  s++;
  int m = cijfers(s, 2), j = 0;
  if (*s == '-') { s++; j = cijfers(s, 4); if (j < 1900 || j > 2100) j = 0; }
  static const uint8_t LANG[12] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (m < 1 || m > 12 || d < 1 || d > LANG[m - 1]) return false;
  while (*s == ' ') s++;
  x.d = d; x.m = m; x.j = j;
  size_t n = 0;
  while (s[n] && s[n] != '\n' && s[n] != '\r' && n < sizeof(x.n) - 1) n++;
  while (n && ((uint8_t)s[n] & 0xC0) == 0x80) n--;
  memcpy(x.n, s, n);
  while (n && x.n[n - 1] == ' ') n--;
  x.n[n] = 0;
  return true;
}
// Is x vandaag jarig? 29 februari telt in gewone jaren op de 28e.
inline bool jarigOp(const Jarige &x, int dag, int maand, int jaar) {
  if (x.d == dag && x.m == maand) return true;
  return x.d == 29 && x.m == 2 && maand == 2 && dag == 28 && !schrikkelJaar(jaar);
}
// Dagen tot de eerstvolgende keer dd-mm (0 = vandaag)
inline int dagenTotDatum(int d, int m, int dag, int maand, int jaar) {
  long nu = dagNummer(jaar, maand, dag);
  for (int j = jaar; j < jaar + 2; j++) {
    int dd = (d == 29 && m == 2 && !schrikkelJaar(j)) ? 28 : d;
    long v = dagNummer(j, m, dd) - nu;
    if (v >= 0) return (int)v;
  }
  return 0;
}
// Een eigen regel: {25-12} wordt het aantal dagen tot die datum
inline void vulDagen(const char *s, char *uit, size_t n, int dag, int maand, int jaar) {
  size_t o = 0;
  while (*s && o + 1 < n) {
    if (*s == '{') {
      const char *p = s + 1;
      int d = cijfers(p, 2);
      if (d >= 1 && d <= 31 && *p == '-') {
        p++;
        int m = cijfers(p, 2);
        if (m >= 1 && m <= 12 && *p == '}') {
          int k = snprintf(uit + o, n - o, "%d", jaar ? dagenTotDatum(d, m, dag, maand, jaar) : 0);
          o += k < (int)(n - o) ? k : n - 1 - o;
          s = p + 1;
          continue;
        }
      }
    }
    uit[o++] = *s++;
  }
  uit[o] = 0;
}
