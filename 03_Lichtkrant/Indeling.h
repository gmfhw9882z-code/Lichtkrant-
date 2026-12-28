// Indeling.h - waar de vier onderdelen van het klokscherm staan (versie 5.75). Zelfde rekensom als indeling() in de telefoon-app.
// De volgorde is een woord van vier letters: K klok, D datum, W weer, R onderste regel.
#pragma once
#include <stdint.h>
#include <string.h>

#define INDELING_GEWOON "KDWR"
enum { UIT_LINKS = 0, UIT_MIDDEN = 1, UIT_RECHTS = 2 };

struct Plek { int16_t yK, yD, yW, yR; };

inline bool indelingGeldig(const char *v) {
  if (strlen(v) != 4) return false;
  return strchr(v, 'K') && strchr(v, 'D') && strchr(v, 'W') && strchr(v, 'R');
}
// g: grote cijfers. weerRij: het weer heeft een eigen rij (niet naast de klok en niet uit). laag: er is weer of Spotify, de klok
// staat dan hoger (zo stond het altijd al). datum: de datum staat aan.
inline Plek indeling(const char *v, bool g, bool datum, bool weerRij, bool laag) {
  Plek p = {(int16_t)(laag ? (g ? 1 : 3) : (g ? 4 : 8)), (int16_t)(laag ? (g ? 31 : 27) : (g ? 38 : 36)), (int16_t)(g ? 42 : 39),
            (int16_t)(weerRij ? (g ? 54 : 52) : 50)};
  if (!strcmp(v, INDELING_GEWOON) || !indelingGeldig(v)) return p;
  int hoog[4], n = 0, som = 0;
  for (int i = 0; i < 4; i++) {
    hoog[i] = v[i] == 'K' ? (g ? 28 : 21) : (v[i] == 'D' && !datum) || (v[i] == 'W' && !weerRij) ? 0 : 7;
    if (hoog[i]) { n++; som += hoog[i]; }
  }
  int tussen = (64 - som) / (n + 1), y = tussen + (64 - som - tussen * (n + 1)) / 2;
  for (int i = 0; i < 4; i++) {
    if (!hoog[i]) continue;
    if (v[i] == 'K') p.yK = y; else if (v[i] == 'D') p.yD = y; else if (v[i] == 'W') p.yW = y; else p.yR = y;
    y += hoog[i] + tussen;
  }
  return p;
}
// x van een stuk van breedte w
inline int16_t uitlijnX(int w, int uit) { return uit == UIT_LINKS ? 1 : uit == UIT_RECHTS ? 127 - w : (128 - w) / 2; }
