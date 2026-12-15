// Laatste.h - het overzichtsscherm "laatste meldingen" (versie 5.22, 15 dec).
// 20 seconden per minuut tussen twee keer de klok. Tekent alleen met gewone GFX-aanroepen en gebruikt geen
// eigen geheugen buiten een paar bytes op de stapel; daardoor ook op een computer te testen (nood-test/).
#pragma once
#include <stdint.h>
#include <string.h>
#include "Emoji.h"

struct OvRij {
  uint8_t dienst;       // 0 ambu, 1 brandweer, 2 politie, 3 Lifeliner, 4 overig
  const char *prio;     // "A1", "B2", "P1" ...
  const char *tijd;     // "14:32"
  const char *plaats;   // zoals in het logboek
};

// Plaats netjes in max. n tekens: hoofdletters, 's-Hertogenbosch = DEN BOSCH, anders afgekapt met een punt.
inline void ovPlaats(const char *van, char *naar, int n) {
  char t[34];
  int l = 0;
  for (; van[l] && l < 33; l++) {
    char c = van[l];
    t[l] = (c >= 'a' && c <= 'z') ? c - 32 : c;
  }
  t[l] = 0;
  if (!strcmp(t, "'S-HERTOGENBOSCH") || !strcmp(t, "S-HERTOGENBOSCH") || !strcmp(t, "'S HERTOGENBOSCH")) strcpy(t, "DEN BOSCH"), l = 9;
  if (l <= n) { strcpy(naar, t); return; }
  int k = n - 1;
  while (k > 3 && (t[k - 1] == ' ' || t[k - 1] == '-')) k--;
  memcpy(naar, t, k);
  naar[k] = '.';
  naar[k + 1] = 0;
}

template <class G>
uint16_t ovDim(G *g, uint8_t r, uint8_t gr, uint8_t b, uint8_t f) {  // f/255 van de kleur
  return g->color565((uint16_t)r * f / 255, (uint16_t)gr * f / 255, (uint16_t)b * f / 255);
}

template <class G>
void ovTekst(G *g, const char *s, int16_t x, int16_t y, uint16_t k) {
  g->setTextSize(1);
  g->setTextColor(k);
  g->setCursor(x, y);
  g->print(s);
}

// rood = nachtstand: alles gedimd rood, zonder kleurige plaatjes.
template <class G>
void tekenOverzicht(G *g, const OvRij *rij, int n, bool rood) {
  static const uint8_t DK[5][3] = {{255, 200, 0}, {255, 70, 50}, {70, 150, 255}, {255, 125, 0}, {0, 200, 200}};
  static const uint8_t FADE[5] = {255, 235, 215, 195, 175};  // oudere meldingen iets zachter
  static const char LET[5] = {'A', 'B', 'P', 'L', 'M'};
  g->fillScreen(0);
  uint16_t kop = rood ? g->color565(110, 0, 0) : g->color565(255, 170, 60);
  const char *titel = "LAATSTE MELDINGEN";
  ovTekst(g, titel, (128 - (int)strlen(titel) * 6 + 1) / 2, 1, kop);
  // streep onder de kop: de vier diensten als vier stukken
  for (int d = 0; d < 4; d++)
    g->fillRect(2 + d * 31, 10, d == 3 ? 28 : 30, 1, rood ? kop : g->color565(DK[d][0], DK[d][1], DK[d][2]));
  if (n == 0) { ovTekst(g, "GEEN MELDINGEN", 25, 34, rood ? g->color565(110, 0, 0) : g->color565(150, 150, 150)); return; }
  for (int i = 0; i < n && i < 5; i++) {
    const OvRij &r = rij[i];
    uint8_t d = r.dienst < 5 ? r.dienst : 4;
    int16_t top = 12 + i * 10;
    if (i % 2 == 0) g->fillRect(0, top, 128, 10, rood ? g->color565(22, 0, 0) : g->color565(20, 20, 28));  // om en om een lichte rij
    uint8_t f = FADE[i];
    uint16_t kD = rood ? ovDim(g, 160, 0, 0, f) : ovDim(g, DK[d][0], DK[d][1], DK[d][2], f);
    uint16_t kT = rood ? ovDim(g, 110, 0, 0, f) : ovDim(g, 190, 190, 190, f);
    // icoon (7x7) of in de nacht de beginletter
    if (rood) {
      char l[2] = {LET[d], 0};
      ovTekst(g, l, 3, top + 1, kD);
    } else
      tekenEmoji(g, (unsigned char)(0x80 + 20 + d), 2, top + 1, 1);
    ovTekst(g, r.tijd, 13, top + 1, kT);
    // prio rechts uitgelijnd; 1 (spoed) als rood vlak, de rest als grijs vlak
    int pl = strlen(r.prio);
    int16_t pw = pl ? pl * 6 + 1 : 0;
    if (pl) {
      bool spoed = r.prio[pl - 1] == '1' || r.prio[pl - 1] == '0';
      int16_t px = 126 - pw;
      g->fillRect(px, top + 1, pw, 9, rood ? g->color565(spoed ? 90 : 25, 0, 0) : (spoed ? g->color565(200, 20, 30) : g->color565(48, 48, 58)));
      ovTekst(g, r.prio, px + 1, top + 2, rood ? ovDim(g, 200, 0, 0, 255) : (spoed ? g->color565(255, 255, 255) : g->color565(190, 190, 190)));
    }
    int maxT = ((pl ? 126 - pw - 3 : 126) - 46 + 1) / 6;  // tekens die tussen tijd en prio passen
    char p[24];
    ovPlaats(r.plaats, p, maxT < 22 ? maxT : 22);
    ovTekst(g, p, 46, top + 1, kD);
  }
}
