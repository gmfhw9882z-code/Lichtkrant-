// ThemaAnim.h - levende achtergronden van het rustscherm (versie 5.64). Alles beweegt achter de tekst langs, net als het weer
// (per punt, niet per vak: zie Scherm128.h).
//
// Een beeld hangt alleen af van de tijd (ms): er wordt niets onthouden en dit kost geen werkgeheugen. Alles rekent met gehele
// getallen, zodat het voorbeeld in de telefoon-app (thAnim in index.html) precies hetzelfde tekent. Alleen de skyline kijkt
// ook naar de tijd van de dag en de zon (TaHemel).
//
// themaAnimTeken(soort, ms, zet) roept zet(x, y, r, g, b) aan voor elk punt. Er zijn twee soorten thema's:
//   - velden (themaAnimVeld): elk beeld schrijft zelf ook zwart, dus niets wissen;
//   - losse figuurtjes: eerst het vorige beeld in zwart tekenen, dan het nieuwe.
#pragma once
#include <stdint.h>

// de instelling "ag" is 0 (weer) of een van deze nummers min 8, dus niet van volgorde veranderen
enum { TA_AQUARIUM = 9, TA_RUIMTE, TA_MATRIX, TA_KAMPVUUR, TA_HERFST, TA_NOORDERLICHT, TA_ZWAAILICHT, TA_VUURVLIEG, TA_LAVALAMP, TA_SKYLINE, TA_STRAND };
#define TA_EERSTE TA_AQUARIUM
#define TA_LAATSTE TA_STRAND
#define TA_AANTAL (TA_LAATSTE - TA_EERSTE + 1)
#define TA_TUSSEN_MS 60  // zo vaak een nieuw beeld

inline bool themaAnimIs(uint8_t s) { return s >= TA_EERSTE && s <= TA_LAATSTE; }
inline bool themaAnimVeld(uint8_t s) { return s == TA_MATRIX || s == TA_KAMPVUUR || s == TA_NOORDERLICHT || (s >= TA_ZWAAILICHT && s != TA_VUURVLIEG); }
// minuten na middernacht; op/onder < 0 = onbekend (dan 7 en 19 uur)
// maan: waar de maan in haar ronde is (0 nieuw, 128 vol); aan: wat er in de stad en op het strand leeft (TA_LEVEN...);
// muziek: kleur van de albumhoes als er muziek speelt (0 = niet)
struct TaHemel { int min, op, onder; bool carnaval, zwart; uint8_t maan, maand, aan; uint32_t muziek; uint8_t wolken; };  // carnaval: in februari (5.71); zwart: geen lucht achter de gebouwen (5.72)
enum { TA_LEVEN = 1, TA_MAAN = 2, TA_SEIZOEN = 4, TA_YUKI = 8, TA_MUZIEK = 16 };  // versie 5.79
#define TA_AAN_ALLES 31

inline uint32_t taHusel(uint32_t n) { return (n * 2654435761u) >> 16; }  // vast "willekeurig" getal 0..65535
inline int taGolf(uint32_t p) {  // golf van -64..64 met periode 256
  int q = p & 255, x = q & 127, v = x * (128 - x) / 64;
  return q < 128 ? v : -v;
}
inline int taRuis(uint32_t x, uint32_t t) {  // vloeiend 0..255: tussen twee vaste getallen in de tijd
  uint32_t n = t >> 8;
  int f = t & 255, a = taHusel(x * 131 + n) & 255, b = taHusel(x * 131 + n + 1) & 255;
  return a + (b - a) * f / 256;
}

template <class F>
void taSprite(const char *const *rij, int h, int x, int y, bool spiegel, int r, int g, int b, F &zet) {
  int w = 0;
  while (rij[0][w]) w++;
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++) {
      char c = rij[j][spiegel ? w - 1 - i : i];
      if (c == '.') continue;
      int px = x + i, py = y + j;
      if (px < 0 || px > 127 || py < 0 || py > 63) continue;
      if (c == 'W') zet(px, py, 255, 255, 255);
      else if (c == 'K') zet(px, py, 20, 20, 30);
      else if (c == 'D') zet(px, py, r / 2, g / 2, b / 2);
      else if (c == 'Y') zet(px, py, 255, 220, 40);
      else zet(px, py, r, g, b);
    }
}

template <class F>
inline void taPunt(int x, int y, int r, int g, int b, F &zet) {
  if (x >= 0 && x < 128 && y >= 0 && y < 64) zet(x, y, r, g, b);
}

// ---------- aquarium: vissen zwemmen langs, wier wuift, belletjes stijgen op
template <class F>
void taAquarium(uint32_t ms, F &zet) {
  static const char *const VIS[5] = {"...XXX...X", "..XXXXX.XX", ".KXXXXXXXX", "..XXXXX.XX", "...XXX...X"};
  static const char *const VISJE[3] = {".XX..X", "KXXXXX", ".XX..X"};
  static const uint8_t KL[5][3] = {{255, 120, 0}, {255, 210, 0}, {255, 60, 140}, {60, 220, 255}, {150, 255, 60}};
  for (int x = 0; x < 128; x++) {  // zand
    int h = taHusel(x + 7) % 5;
    zet(x, 63, 120 + h * 8, 95 + h * 6, 40);
  }
  static const uint8_t WIER[6][2] = {{2, 20}, {7, 13}, {13, 9}, {114, 10}, {120, 17}, {125, 24}};
  for (int w = 0; w < 6; w++)
    for (int j = 0; j < WIER[w][1]; j++) {
      int x = WIER[w][0] + taGolf(ms / 14 + j * 11 + w * 50) * j / 600;
      taPunt(x, 62 - j, 20, 110 + j * 5, 50, zet);
    }
  for (int i = 0; i < 5; i++) {
    int klein = i & 1, breed = klein ? 6 : 10;
    bool naarRechts = i == 1 || i == 4;
    static const uint8_t BAAN[5] = {4, 24, 36, 47, 15};
    uint32_t lang = 128 + breed + 30, p = (ms / (70 + i * 23) + i * 67) % lang;
    int x = naarRechts ? (int)p - breed : 128 - (int)p;
    int y = BAAN[i] + taGolf(ms / 17 + i * 90) / 24;
    taSprite(klein ? VISJE : VIS, klein ? 3 : 5, x, y, naarRechts, KL[i][0], KL[i][1], KL[i][2], zet);
  }
  for (int i = 0; i < 9; i++) {  // belletjes
    uint32_t p = (ms / (60 + taHusel(i) % 50) + taHusel(i + 20)) % 80;
    int x = (i < 5 ? 3 + i * 4 : 108 + (i - 5) * 5) + taGolf(ms / 6 + i * 40) / 40;
    int y = 66 - (int)p;
    taPunt(x, y, 150, 210, 255, zet);
    if (i % 3 == 0) { taPunt(x + 1, y, 70, 110, 160, zet); taPunt(x, y - 1, 70, 110, 160, zet); }
  }
}

// ---------- ruimte: twinkelende sterren, een planeet met ring, een vliegende schotel en een vallende ster
template <class F>
void taRuimte(uint32_t ms, F &zet) {
  for (int i = 0; i < 40; i++) {
    int x = taHusel(i * 3 + 1) % 128, y = taHusel(i * 3 + 2) % 64;
    int f = 40 + (taGolf(ms / (6 + i % 7) + i * 37) + 64) * 200 / 128;
    zet(x, y, f, f, i % 4 == 0 ? f / 2 : 255 * f / 240);
  }
  static const char *const PLANEET[11] = {".....XXXX......", "...XXXXXXXX....", "..XXXXXXXXXX...", "..XXXXXXXXXXYY.", ".DDXXXXXXYYYYY.", "YYDDDXYYYYDXX..",
                                          "YYYYYYYXDDDXX..", ".YYDDXXXXXXXX..", "..XXXXXXXXXX...", "...XXXXXXXX....", ".....XXXX......"};
  taSprite(PLANEET, 11, 2, 8, false, 230, 110, 60, zet);
  static const char *const SCHOTEL[7] = {".....WWW.....", "....WXXXW....", "...XXXXXXX...", ".DDDDDDDDDDD.", "DDYDDYDDYDDYD", ".DDDDDDDDDDD.", "...D.....D..."};
  int y = 12 + taGolf(ms / 16) / 8, x = 112 + taGolf(ms / 31) / 32;
  taSprite(SCHOTEL, 7, x, y, false, 90, 220, 120, zet);
  if ((ms / 250) & 1) taPunt(x + 6, y + 7, 255, 220, 40, zet);
  uint32_t p = ms % 9000;
  if (p < 1200) {
    int n = (ms / 9000) % 3, sx = 20 + n * 30 + (int)p / 14, sy = n * 4 + (int)p / 40;
    for (int i = 0; i < 6; i++) taPunt(sx - i * 2, sy - i * 2 / 3, 255 - i * 40, 255 - i * 40, 255 - i * 30, zet);
  }
}

// ---------- matrix: groene tekens regenen naar beneden (veld)
template <class F>
void taMatrix(uint32_t ms, F &zet) {
  for (int k = 0; k < 32; k++) {
    int lang = 8 + taHusel(k + 40) % 14, rond = 64 + lang + taHusel(k + 80) % 40;
    int kop = (ms / (35 + taHusel(k) % 60) + taHusel(k + 9)) % rond;
    for (int y = 0; y < 64; y++) {
      int d = kop - y, g = 0, r = 0, b = 0;
      if (d == 0) { r = 180; g = 255; b = 180; }
      else if (d > 0 && d < lang) {
        g = 200 - d * 190 / lang;
        if (taHusel(k * 67 + y + ms / 300 * 13) % 4 == 0) g /= 3;  // de tekens flikkeren
        b = g / 6;
      }
      for (int i = 0; i < 3; i++) {
        bool aan = d >= 0 && d < lang && (taHusel(k * 193 + y * 7 + i) & 1 || i == 1);
        zet(k * 4 + i, y, aan ? r : 0, aan ? g : 0, aan ? b : 0);
      }
    }
  }
}

// ---------- kampvuur: vlammen links en rechts, gloeiende as over de hele breedte en vonkjes (veld)
template <class F>
void taKampvuur(uint32_t ms, F &zet) {
  for (int x = 0; x < 128; x++) {
    int rand_ = x < 64 ? x : 127 - x;  // afstand tot de zijkant
    int hoog = rand_ < 22 ? 26 - rand_ : 3;
    int h = hoog * (100 + taRuis(x, ms * 2) * 2 / 3 + taRuis(x / 3 + 200, ms)) / 340;
    for (int y = 34; y < 64; y++) {
      int d = 63 - y, r = 0, g = 0, b = 0;
      if (d <= h) {
        int f = d * 255 / (h + 1);  // 0 onderin, 255 in de punt
        r = f < 170 ? 255 : 255 - (f - 170) * 2;
        g = f < 60 ? 190 : f < 200 ? 190 - (f - 60) : 30;
        b = f < 40 ? 50 : 0;
      }
      zet(x, y, r, g, b);
    }
  }
  for (int i = 0; i < 14; i++) {  // vonkjes
    uint32_t p = (ms / (40 + taHusel(i) % 40) + taHusel(i + 5)) % 60;
    int x = (i & 1 ? 2 : 108) + taHusel(i + 11) % 18 + taGolf(ms / 5 + i * 70) / 30;
    int y = 52 - (int)p;
    if (y >= 34 && p < 26) zet(x < 0 ? 0 : x > 127 ? 127 : x, y, 255, 200 - p * 6, 0);
  }
}

// ---------- herfst: bladeren dwarrelen naar beneden
template <class F>
void taHerfst(uint32_t ms, F &zet) {
  static const char *const PLAT[3] = {".XXX.", "XXXXD", "..D.."};
  static const char *const SCHUIN[4] = {"..XX", ".XXX", "XXX.", "D..."};
  static const char *const SMAL[4] = {".X.", "XXX", "XXX", ".D."};
  static const uint8_t KL[5][3] = {{255, 140, 0}, {220, 50, 20}, {255, 200, 0}, {160, 90, 30}, {230, 90, 10}};
  for (int i = 0; i < 13; i++) {
    int snel = 90 + taHusel(i) % 110;
    uint32_t p = (ms / snel + taHusel(i + 30)) % 80;
    int x = (i * 39 + 5) % 124 + taGolf(ms / 11 + i * 61) / 9;
    int y = (int)p - 6;
    int draai = (ms / 320 + i) % 4;
    const uint8_t *k = KL[i % 5];
    if (draai == 0 || draai == 2) taSprite(PLAT, 3, x, y, draai == 2, k[0], k[1], k[2], zet);
    else if (draai == 1) taSprite(SCHUIN, 4, x, y, false, k[0], k[1], k[2], zet);
    else taSprite(SMAL, 4, x, y, false, k[0], k[1], k[2], zet);
  }
  for (int x = 0; x < 128; x++) {  // bladeren op de grond
    const uint8_t *k = KL[taHusel(x / 2 + 3) % 5];
    zet(x, 63, k[0] / 2, k[1] / 2, k[2] / 2);
    if (taHusel(x + 90) % 3 == 0) zet(x, 62, k[0] / 2, k[1] / 2, k[2] / 2);
  }
}

// ---------- noorderlicht: golvende gordijnen van groen en paars boven in, met sterren eronder (veld)
template <class F>
void taNoorderlicht(uint32_t ms, F &zet) {
  for (int x = 0; x < 128; x++) {
    int rand_ = x < 64 ? x : 127 - x;
    int top = 1 + (taGolf(x * 3 + ms / 40) + 64) / 24 + (taGolf(x * 7 - ms / 23 + 4000000) + 64) / 48;
    int lang = 7 + (taGolf(x * 5 + ms / 31 + 90) + 64) / 16 + (rand_ < 22 ? (22 - rand_) : 0);
    int sterk = 85 + taRuis(x / 2, ms / 3) * 2 / 3;
    int paars = (taGolf(x * 2 - ms / 60 + 4000000) + 64) * 2;  // 0..256
    for (int y = 0; y < 44; y++) {
      int d = y - top, r = 0, g = 0, b = 0;
      if (d >= 0 && d < lang) {
        int f = (lang - d) * sterk / lang;
        int m = d * 256 / lang + paars / 3;  // naar beneden toe paarser
        if (m > 256) m = 256;
        r = f * (20 + m * 140 / 256) / 255;
        g = f * (255 - m * 215 / 256) / 255;
        b = f * (110 + m * 145 / 256) / 255;
      }
      zet(x, y, r, g, b);
    }
  }
  for (int i = 0; i < 18; i++) {  // sterren onder het gordijn
    int f = 30 + (taGolf(ms / (7 + i % 5) + i * 51) + 64) * 180 / 128;
    zet(taHusel(i * 5 + 3) % 128, 44 + taHusel(i * 5 + 4) % 20, f, f, f);
  }
}

// ---------- zwaailicht: links en rechts een blauw zwaailicht dat om en om dubbel flitst (veld)
template <class F>
void taZwaailicht(uint32_t ms, F &zet) {
  static const char *const LAMP[9] = {"...XXXXX...", "..XXWXXXX..", ".XXWXXXXXX.", ".XXWXXXXXX.", ".XXXXXXXXX.", ".XXXXXXXXX.", "SSSSSSSSSSS", "SSSSSSSSSSS", ".SS.....SS."};
  for (int kant = 0; kant < 2; kant++) {
    uint32_t p = (ms + kant * 450) % 900;
    bool flits = p < 110 || (p >= 190 && p < 300);
    int na = p >= 300 && p < 520 ? (520 - (int)p) * 100 / 220 : 0;  // nagloeien
    int cx = kant ? 117 : 10;
    for (int y = 0; y < 44; y++)
      for (int i = 0; i < 21; i++) {
        int x = kant ? 107 + i : i, dx = x - cx, dy = y - 12, r = 0, g = 0, b = 0;
        int c = dx + 5, rij = dy + 4;
        if (c >= 0 && c < 11 && rij >= 0 && rij < 9 && LAMP[rij][c] != '.') {
          char t = LAMP[rij][c];
          if (t == 'S') { r = g = 90; b = 100; }
          else if (flits) { r = t == 'W' ? 255 : 90; g = t == 'W' ? 255 : 170; b = 255; }
          else { r = 0; g = 20 + na / 3; b = 90 + na; if (t == 'W') { r = 60; g = 90; b = 160; } }
        } else if (flits && dy < 3) {  // stralen: opzij en schuin omhoog en omlaag
          int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, d = ax > ay ? ax : ay;
          if (d > 7 && d < 17 && (ay <= 0 || ax <= 0 || (ax - ay <= 1 && ay - ax <= 1))) {
            b = 255 - (d - 8) * 24;
            g = b / 3;
          }
        }
        zet(x, y, r, g, b);
      }
  }
  for (int x = 0; x < 128; x++) {  // de weg schuift onder de wagen door
    bool streep = (x + ms / 45) % 14 < 7;
    zet(x, 63, streep ? 170 : 25, streep ? 170 : 25, streep ? 170 : 30);
  }
}

// ---------- vuurvliegjes: zwevende lichtjes boven het gras
template <class F>
void taVuurvlieg(uint32_t ms, F &zet) {
  for (int x = 0; x < 128; x++) {
    int rand_ = x < 64 ? x : 127 - x;
    int h = 1 + taHusel(x + 300) % 3 + (rand_ < 18 ? taHusel(x + 500) % 6 : 0);
    int wuif = taGolf(ms / 18 + x * 9) / 48;
    for (int j = 0; j < h; j++) taPunt(x + (j > 1 ? wuif : 0), 63 - j, 10, 60 + j * 14, 20, zet);
  }
  for (int i = 0; i < 18; i++) {
    int bx = i < 14 ? (i & 1 ? 2 + (i / 2) * 3 : 107 + (i / 2) * 3) : 24 + (i - 14) * 26;
    int by = i < 14 ? 6 + taHusel(i + 60) % 46 : 48 + taHusel(i + 61) % 10;
    int x = bx + taGolf(ms / (19 + i % 6) + taHusel(i)) / 9;
    int y = by + taGolf(ms / (27 + i % 5) + taHusel(i + 1)) / 8;
    int f = taGolf(ms / (8 + i % 4) + i * 77);  // gloeit op en dooft weer
    if (f < -20) continue;
    int s = 60 + (f + 20) * 195 / 84;
    taPunt(x, y, s * 9 / 10, s, s / 6, zet);
    if (f > 25) {
      taPunt(x - 1, y, s / 3, s / 3, 0, zet); taPunt(x + 1, y, s / 3, s / 3, 0, zet);
      taPunt(x, y - 1, s / 3, s / 3, 0, zet); taPunt(x, y + 1, s / 3, s / 3, 0, zet);
    }
  }
}

// ---------- lavalamp: vijf klodders die langzaam stijgen, zakken en samensmelten (veld, gedempt zodat de tekst leesbaar blijft)
template <class F, class Wil>
void taLavalamp(uint32_t ms, F &zet, Wil &wil) {
  int bx[5], by[5], rr[5];
  for (int i = 0; i < 5; i++) {
    static const uint8_t PLEK[5] = {8, 34, 66, 96, 119}, STRAAL[5] = {11, 9, 8, 10, 12};
    bx[i] = PLEK[i] + taGolf(ms / (190 + i * 23) + i * 90) / 8;
    by[i] = 32 + taGolf(ms / (140 + i * 31) + i * 57) * 34 / 64;
    rr[i] = STRAAL[i] * STRAAL[i] * 256;
  }
  for (int y = 0; y < 64; y++)
    for (int x = 0; x < 128; x++) {
      if (!wil(x, y)) continue;
      int som = 0;
      for (int i = 0; i < 5; i++) {
        int dx = x - bx[i], dy = y - by[i];
        som += rr[i] / (dx * dx + dy * dy + 1);
      }
      int r = 14, g = 0, b = 26;  // de vloeistof
      if (som >= 300) {
        int k = som > 700 ? 400 : som - 300;  // naar het midden toe geler
        r = 150; g = 20 + k / 6; b = 0;
      } else if (som >= 230) {
        int f = som - 230;
        r = 14 + f * 136 / 70; g = f * 20 / 70; b = 26 - f * 26 / 70;
      }
      zet(x, y, r, g, b);
    }
}

// ---------- skyline van Den Bosch met de Sint-Jan; de lucht kleurt mee met de echte zon (veld)
// De lampjes gaan rond zonsondergang een voor een aan en 's nachts weer uit (5.67). n = vast getal per raam.
inline bool taLampAan(uint32_t n, int m, int op, int onder, bool kerk) {
  uint32_t h = taHusel(n * 7 + 3);
  int t = (m + 720) % 1440;  // minuten sinds 12 uur 's middags
  int aan = onder - 720 - 25 + (int)(h % 100);
  int uit = kerk ? 720 + (int)((h >> 7) % 30) : 630 + (int)((h >> 7) % 180);  // huizen 22:30 - 01:30, de kerk tot middernacht
  if (h % 11 == 0) uit = op + 720;                                              // een paar blijven de hele nacht aan
  if (t >= aan && t < uit) return true;
  return h % 3 == 0 && t >= 1110 + (int)((h >> 4) % 60) && t < op + 720 + 10 + (int)((h >> 9) % 30);  // vroeg weer op
}
inline int taMeng(int a, int b, int f) { return a + (b - a) * f / 256; }  // f 0..256
// carnaval (Oeteldonk: rood, wit en geel): slingers met vlaggetjes en vallende confetti over de skyline
inline void taCarnaval(uint32_t ms, int x, int y, int &r, int &g, int &b) {
  static const uint8_t KL[3][3] = {{230, 20, 20}, {235, 235, 235}, {255, 205, 0}};
  int in = x % 43, koord = 1 + in * (42 - in) / 80;  // drie slingers die doorhangen
  int nr = x / 5, dx = x % 5, k = -1;
  if (y == koord) r = g = b = 90;
  else if (y > koord && y <= koord + 4 && dx >= (y - koord - 1) / 2 && dx <= 3 - (y - koord - 1) / 2) k = nr % 3;
  int val = (y + 640 - (int)(ms / (90 + taHusel(x) % 90) % 640) + taHusel(x * 7)) % 40;  // confetti
  if (!val && taHusel(x * 13) % 3 == 0) k = taHusel(x * 29) % 3;
  if (k >= 0) { r = KL[k][0]; g = KL[k][1]; b = KL[k][2]; }
}
// De gebouwen van links naar rechts (5.72): de Sint-Jan (bakstenen toren, kerk met steunberen, roosvenster en lantaarntoren),
// De Moriaan met kantelen en hoektorentje, het stadhuis op de Markt, de Drakenfontein bij het station (het beeld van de draak
// staat los in TA_DRAAK) en de koepel van de Sint-Cathrien, met gevels ertussen en de Binnendieze ervoor.
// Elk stuk: x0, y0, x1, y1, vorm (R rechthoek, P puntdak, K koepel), stof (B baksteen, Z zandsteen, D leien, G goud, K koper,
// H pleister, W raam van een huis, V kerkraam, C wijzerplaat, O donkere opening). Wat later staat, ligt erbovenop.
// Dezelfde lijst staat als TA_STAD in de telefoon-app.
struct TaStuk { uint8_t x0, y0, x1, y1; char vorm, stof; };
static const TaStuk TA_STAD[] = {
  // Sint-Jan: toren
  {3,26,11,60,'R','B'}, {2,25,12,25,'R','Z'}, {5,21,9,24,'R','B'}, {4,16,10,20,'P','D'}, {6,13,8,15,'R','D'}, {7,8,7,12,'R','G'},
  {5,29,5,33,'R','O'}, {9,29,9,33,'R','O'}, {6,28,8,30,'R','C'}, {6,38,8,45,'R','V'}, {6,50,8,55,'R','V'},
  // schip met steunberen en pinakels
  {12,46,35,60,'R','Z'}, {14,40,35,45,'R','Z'}, {14,37,35,39,'R','D'}, {13,33,13,39,'R','Z'}, {16,34,16,39,'R','Z'}, {19,33,19,39,'R','Z'}, {34,36,34,45,'R','Z'}, {38,37,38,44,'R','Z'},
  {15,41,15,44,'R','V'}, {19,41,19,44,'R','V'}, {33,41,33,44,'R','V'}, {14,50,15,56,'R','V'}, {19,50,20,56,'R','V'}, {33,50,33,56,'R','V'},
  // dwarsschip met gevel en roosvenster, daarachter de lantaarntoren
  {29,26,33,36,'R','Z'}, {29,21,33,25,'K','D'}, {31,17,31,20,'R','G'}, {30,28,30,31,'R','V'}, {32,28,32,31,'R','V'},
  {22,38,31,60,'R','Z'}, {21,30,32,38,'P','Z'}, {22,31,22,37,'R','Z'}, {31,31,31,37,'R','Z'}, {25,38,28,41,'R','V'}, {24,39,29,40,'R','V'}, {25,52,28,60,'R','O'}, {25,50,28,51,'P','O'},
  // koor
  {36,48,40,60,'R','Z'}, {35,42,41,47,'P','D'}, {38,51,38,56,'R','V'},
  // De Moriaan
  {43,48,53,60,'R','B'}, {43,46,44,47,'R','B'}, {46,46,47,47,'R','B'}, {49,46,50,47,'R','B'}, {51,41,54,60,'R','B'}, {50,34,55,40,'P','D'},
  {45,51,46,54,'R','W'}, {49,51,49,54,'R','W'}, {47,57,48,60,'R','O'}, {52,44,53,45,'R','W'}, {52,51,53,53,'R','W'},
  // trapgevel
  {56,50,60,60,'R','H'}, {57,48,59,49,'R','H'}, {58,46,58,47,'R','H'}, {58,52,58,53,'R','W'}, {57,56,57,57,'R','W'}, {59,56,59,57,'R','W'},
  // stadhuis met fronton, koepeltje van het carillon en bordes
  {62,47,82,60,'R','Z'}, {62,46,82,46,'R','D'}, {67,40,77,46,'P','Z'}, {70,34,74,40,'R','Z'}, {70,29,74,33,'K','K'}, {72,25,72,28,'R','G'},
  {72,36,72,37,'R','C'}, {64,49,64,51,'R','W'}, {67,49,67,51,'R','W'}, {70,49,70,51,'R','W'}, {74,49,74,51,'R','W'}, {77,49,77,51,'R','W'},
  {80,49,80,51,'R','W'}, {64,54,64,56,'R','W'}, {67,54,67,56,'R','W'}, {77,54,77,56,'R','W'}, {80,54,80,56,'R','W'}, {71,54,73,60,'R','O'},
  {69,59,75,60,'R','H'},
  // huis met puntdak
  {83,49,87,60,'R','B'}, {82,43,88,48,'P','D'}, {85,46,85,47,'R','W'}, {84,52,84,54,'R','W'}, {86,52,86,54,'R','W'}, {85,57,85,60,'R','O'},
  // Drakenfontein: bak en zuil
  {90,58,100,60,'R','Z'}, {94,47,96,57,'R','Z'}, {93,46,97,46,'R','Z'}, {93,56,97,57,'R','Z'},
  // Sint-Cathrien
  {102,49,113,60,'R','B'}, {104,44,111,48,'R','Z'}, {103,35,112,43,'K','K'}, {106,31,108,34,'R','Z'}, {107,28,107,30,'R','G'},
  {105,45,105,47,'R','V'}, {110,45,110,47,'R','V'}, {105,52,106,56,'R','V'}, {109,52,110,56,'R','V'},
  // gevels aan de Markt
  {115,50,120,60,'R','B'}, {116,48,119,49,'R','B'}, {117,46,118,47,'R','B'}, {117,52,118,53,'R','W'}, {116,56,116,57,'R','W'}, {119,56,119,57,'R','W'},
  {121,47,127,60,'R','H'}, {121,40,127,46,'P','D'}, {124,44,124,45,'R','W'}, {123,50,123,52,'R','W'}, {125,50,125,52,'R','W'}, {123,55,123,57,'R','W'},
  {125,55,125,57,'R','W'}};
static const char *const TA_DRAAK[8] = {".G.......", "GG....G..", ".GG..GG..", "..GGGGG..", "...GGGG.G", "..GGGGGG.", "..G..G...", ".GG.GG..."};

inline int taStuk(int x, int y) {  // welk stuk staat hier (-1 = lucht)
  for (int i = (int)(sizeof(TA_STAD) / sizeof(TA_STAD[0])) - 1; i >= 0; i--) {
    const TaStuk &s = TA_STAD[i];
    if (x < s.x0 || x > s.x1 || y < s.y0 || y > s.y1) continue;
    int dx = 2 * x - s.x0 - s.x1, w = s.x1 - s.x0;
    if (dx < 0) dx = -dx;
    if (s.vorm == 'P' && dx > w * (y - s.y0) / (s.y1 - s.y0)) continue;
    if (s.vorm == 'K') {
      int dy = s.y1 - y, hh = s.y1 - s.y0 + 1, ww = w + 1;
      if (dx * dx * hh * hh + dy * dy * ww * ww > ww * ww * hh * hh) continue;
    }
    return i;
  }
  return -1;
}


// ---------- wat er in de stad en op het strand bij komt (5.79): bootjes, vogels, bomen die met het seizoen meegaan en Yuki.
// Alles hangt alleen van de tijd af. Elk ding is een klein plaatje; de letters zijn vaste kleuren (taLetter), X en x krijgen
// de kleur van het seizoen. Dezelfde plaatjes staan in de telefoon-app.
struct TaDing { int16_t x, y; uint8_t w, h; const char *const *rij; bool spiegel; char t1, t2; };
#define TA_DINGEN 32
static const char *const TA_ROEIBOOT[4] = {"....c....", "...rr....", "BBBBBBBBB", ".BBBBBBB."};
static const char *const TA_ZWAAN[4] = {"...Wo", "...W.", "WWWW.", ".WWW."};
static const char *const TA_DUIF_OP[2] = {"g.g", ".W."};
static const char *const TA_DUIF_NEER[2] = {".W.", "g.g"};
static const char *const TA_DUIF_ZIT[2] = {".gW", "gg."};
static const char *const TA_ZEIL[9] = {"....W....", "....WW...", "...rWW...", "..rrWWW..", ".rrrWWWW.", "....B....", "BBBBBBBBB", ".BBBBBBB.", "..BBBBB.."};
static const char *const TA_BOOM[11] = {"..XXx..", ".XxXXX.", "XXXXXxX", "XxXXXXX", ".XXxXX.", "..XbX..", "...b...", "...b...", "...b...", "...b...", "..bbb.."};
static const char *const TA_BOOMKAAL[11] = {"b..b..b", ".b.b.b.", "..bbb..", "...b.b.", "b..bb..", ".bbb...", "...b...", "...b...", "...b...", "...b...", "..bbb.."};
static const char *const TA_PARASOL[9] = {"....r....", "..rrWrr..", ".rWrWrWr.", "rrWrWrWrr", "....B....", "....B....", "....B....", "....B.yyy", "....B.yyy"};
static const char *const TA_BLAD[1] = {"Xx"};
static const char *const TA_BLOESEM[1] = {"X"};
static const char *const TA_Y_LOOP1[9] = {".........nn...", "........nbbn..", "..n....nbbccn.", ".ncn...nbcKcKn", "ncnnnnnnrccccn", ".nccccccrcccn.", ".nccccccccnn..", ".nccnnnccn....", ".nCnCnnCnCn..."};
static const char *const TA_Y_LOOP2[9] = {".........nn...", "........nbbn..", ".nn....nbbccn.", "nccn...nbcKcKn", ".ncnnnnnrccccn", ".nccccccrcccn.", ".nccccccccnn..", "..nccnnccn....", "..nCn.nCn....."};
static const char *const TA_Y_ZIT[9] = {"......nn......", ".....nbbnn....", "....nbbcccn...", "....nbcKccKn..", ".....ncccccn..", ".....nrrrnn...", "..n.nccccn....", ".ncncccccn....", "..nccccnCCn..."};
static const char *const TA_Y_SNUF[9] = {"..............", "..n...........", ".ncn..........", "ncn...........", "nccnnnnnnn....", "nccccccrbbnn..", ".nccccccrbbcn.", ".nccnnnccccKcn", ".nCnCnnCnCcKKn"};

inline void taLetter(char c, int &r, int &g, int &b) {
  static const char L[] = "WgKcCbporyGHBLn";
  static const uint8_t K[15][3] = {{235, 235, 240}, {140, 140, 165}, {20, 14, 14}, {240, 218, 175}, {190, 145, 100}, {125, 82, 45},
                                   {255, 120, 165}, {235, 105, 10}, {220, 45, 30}, {255, 200, 0}, {35, 130, 45}, {95, 185, 60},
                                   {140, 80, 30}, {255, 220, 110}, {40, 26, 22}};
  int i = 0;
  while (L[i] && L[i] != c) i++;
  if (!L[i]) i = 0;
  r = K[i][0]; g = K[i][1]; b = K[i][2];
}
inline void taZet(TaDing *d, int &n, int x, int y, int w, int h, const char *const *rij, bool spiegel = false, char t1 = 'G', char t2 = 'H') {
  if (n < TA_DINGEN) d[n++] = {(int16_t)x, (int16_t)y, (uint8_t)w, (uint8_t)h, rij, spiegel, t1, t2};
}
// Yuki loopt om de 50 seconden langs: snuffelen, zitten kijken en drinken. y = bovenkant van haar plaatje
inline void taYuki(uint32_t ms, int y, TaDing *d, int &n) {
  struct Pas { uint16_t ms; int16_t van, naar; uint8_t wat; };  // wat: 0 lopen, 1 zitten, 2 neus omlaag
  static const Pas P[7] = {{5000, -12, 12, 0}, {4000, 12, 12, 2}, {5000, 12, 52, 0}, {8000, 52, 52, 1}, {4000, 52, 78, 0}, {5000, 78, 78, 2}, {5000, 78, 130, 0}};
  uint32_t t = ms % 50000;
  for (int i = 0; i < 7; i++) {
    if (t < P[i].ms) {
      int x = P[i].van + (P[i].naar - P[i].van) * (int)t / P[i].ms;
      const char *const *r = P[i].wat == 1 ? TA_Y_ZIT : P[i].wat == 2 ? ((t / 600) & 1 && i == 1 ? TA_Y_LOOP1 : TA_Y_SNUF) : (t / 200) & 1 ? TA_Y_LOOP2 : TA_Y_LOOP1;
      taZet(d, n, x - 1, y - 1, 14, 9, r);
      return;
    }
    t -= P[i].ms;
  }
}
// Alles wat er op tijdstip ms bij staat, van achter naar voor. Geeft het aantal.
inline int taDingen(uint8_t soort, uint32_t ms, const TaHemel &h, TaDing *d) {
  int n = 0;
  bool strand = soort == TA_STRAND;
  int seizoen = h.maand >= 3 && h.maand <= 5 ? 1 : h.maand >= 6 && h.maand <= 8 ? 2 : h.maand >= 9 && h.maand <= 11 ? 3 : 0;  // 0 winter
  if (h.aan & TA_SEIZOEN) {
    if (strand) {
      if (seizoen == 2) taZet(d, n, 62, 50, 9, 9, TA_PARASOL);
    } else {
      static const uint8_t BOOM[3] = {38, 84, 112};
      char t1 = seizoen == 1 ? 'p' : seizoen == 2 ? 'G' : 'o', t2 = seizoen == 1 ? 'W' : seizoen == 2 ? 'H' : 'y';
      for (int i = 0; i < 3; i++) taZet(d, n, BOOM[i], 50, 7, 11, seizoen ? TA_BOOM : TA_BOOMKAAL, i == 1, t1, t2);
    }
  }
  if (h.aan & TA_LEVEN) {
    if (strand) {
      taZet(d, n, (int)((ms / 700) % 180) - 20, 35, 9, 9, TA_ZEIL);
      for (int i = 0; i < 4; i++) {  // meeuwen
        int x = (int)((ms / (90 + i * 25) + i * 53) % 170) - 20, y = 6 + i * 7 + taGolf(ms / 9 + i * 70) / 16;
        taZet(d, n, x, y, 3, 2, ((ms / 300 + i) & 1) ? TA_DUIF_OP : TA_DUIF_NEER);
      }
    } else {
      taZet(d, n, (int)((ms / 1500) % 170) - 20, 60, 5, 4, TA_ZWAAN);
      taZet(d, n, 150 - (int)((ms / 900) % 200), 59, 9, 4, TA_ROEIBOOT);
      uint32_t t = ms % 30000;  // duiven bij de Sint-Jan: zitten, opvliegen, rondje, weer landen
      int u = t < 18000 ? 0 : t < 22000 ? (int)t - 18000 : t < 26000 ? 4000 : 30000 - (int)t;
      for (int i = 0; i < 7; i++) {
        int sx = 12 + i * 4, ex = sx + (i - 3) * 13 + 24, ey = 5 + (i * 7) % 19;
        int x = sx + (ex - sx) * u / 4000, y = 58 + (ey - 58) * u / 4000;
        if (u) y += taGolf(ms / 5 + i * 40) / 24;
        else y -= (ms / 700 + i * 3) % 5 == 0;  // pikken
        taZet(d, n, x, y, 3, 2, !u ? TA_DUIF_ZIT : ((ms / 180 + i) & 1) ? TA_DUIF_OP : TA_DUIF_NEER, i & 1);
      }
    }
  }
  if ((h.aan & TA_SEIZOEN) && !strand && (seizoen == 1 || seizoen == 3))  // bloesem of vallend blad
    for (int i = 0; i < 12; i++) {
      uint32_t k = taHusel(i + 40);
      int x = (i * 41 + 7) % 126 + taGolf(ms / 11 + i * 61) / 9, y = (int)((ms / (110 + k % 90) + k) % 68) - 4;
      if (seizoen == 1) taZet(d, n, x, y, 1, 1, TA_BLOESEM, false, 'p', 'W');
      else taZet(d, n, x, y, 2, 1, TA_BLAD, false, i & 1 ? 'o' : 'y', 'r');
    }
  if (h.aan & TA_YUKI) taYuki(ms, strand ? 54 : 53, d, n);
  return n;
}
// Staat er op (x, y) een ding? Dan komt zijn kleur in r, g, b. licht: 0 nacht .. 256 dag
inline void taDingPunt(const TaDing *d, int n, int x, int y, int licht, int &r, int &g, int &b) {
  for (int i = n - 1; i >= 0; i--) {
    int u = x - d[i].x, v = y - d[i].y;
    if (u < 0 || v < 0 || u >= d[i].w || v >= d[i].h) continue;
    char c = d[i].rij[v][d[i].spiegel ? d[i].w - 1 - u : u];
    if (c == '.') continue;
    if (c == 'X') c = d[i].t1;
    else if (c == 'x') c = d[i].t2;
    taLetter(c, r, g, b);
    int f = c == 'L' ? 256 : 150 + licht * 106 / 256;  // 's nachts wat donkerder
    r = r * f / 256; g = g * f / 256; b = b * f / 256;
    return;
  }
}
// De kleur van de albumhoes, zo fel als het kan
inline void taFel(uint32_t k, int &r, int &g, int &b) {
  r = (k >> 16) & 255; g = (k >> 8) & 255; b = k & 255;
  int m = r > g ? r : g;
  if (b > m) m = b;
  if (!m) m = 1;
  r = r * 255 / m; g = g * 255 / m; b = b * 255 / m;
}
inline int taWortel(int n) {
  int w = 0;
  while ((w + 1) * (w + 1) <= n) w++;
  return w;
}

// ---------- de lucht boven de skyline en het strand: kleur van de zon, sterren, zon en maan
struct TaLucht { int op, onder, m, licht, schemer, br, bg, bb, hr, hg, hb, zx, zy; bool zonAan; };
inline TaLucht taLuchtNu(const TaHemel &h) {
  TaLucht l;
  l.op = h.op >= 0 ? h.op : 420; l.onder = h.onder >= 0 ? h.onder : 1140; l.m = h.min < 0 ? 720 : h.min;
  int op = l.op, onder = l.onder, m = l.m;
  int dag = m - op < onder - m ? m - op : onder - m;  // minuten na zonsopkomst of voor zonsondergang; negatief = nacht
  int licht = (dag + 40) * 256 / 90;                  // 0 nacht .. 256 volle dag
  licht = licht < 0 ? 0 : licht > 256 ? 256 : licht;
  int schemer = 256 - (dag < 0 ? -dag : dag) * 256 / 55;
  schemer = schemer < 0 ? 0 : schemer;
  l.licht = licht; l.schemer = schemer;
  // boven en bij de horizon; bij "zwarte lucht" niets
  l.br = 0; l.bg = taMeng(0, 24, licht); l.bb = taMeng(14, 80, licht);
  l.hr = taMeng(taMeng(6, 45, licht), 170, schemer); l.hg = taMeng(taMeng(4, 85, licht), 60, schemer); l.hb = taMeng(taMeng(28, 120, licht), 30, schemer);
  if (h.zwart) l.br = l.bg = l.bb = l.hr = l.hg = l.hb = 0;
  // zon of maan
  l.zonAan = m >= op && m < onder;
  if (l.zonAan) {
    int f = (m - op) * 256 / (onder - op > 0 ? onder - op : 1);
    l.zx = 4 + f * 119 / 256;
    l.zy = 34 - 30 * 4 * f * (256 - f) / 65536;
  } else { l.zx = 110; l.zy = 8; }
  return l;
}
// Wolken boven de skyline en het strand (5.80): 0 = geen wolk op dit punt, 1 wolk, 2 de onderkant
static const char *const TA_WOLK[2][6] = {
    {"........WWWWW.........", ".....WWWWWWWWW..WWW...", "...WWWWWWWWWWWWWWWWW..", ".WWWWWWWWWWWWWWWWWWWW.", "WWWWWWWWWWWWWWWWWWWWWW", ".WWWWWWWWWWWWWWWWWWW.."},
    {"....WWW.......", "..WWWWWWW.....", ".WWWWWWWWWWW..", "WWWWWWWWWWWWWW", ".WWWWWWWWWWWW.", ".............."}};
inline int taWolkPunt(uint32_t ms, int n, int x, int y) {
  for (int i = 0; i < n; i++) {
    int v = y - (2 + (i * 13) % 30);
    if (v < 0 || v > 5) continue;
    int u = x - ((int)((ms / (800 + i * 230) + i * 57) % 160) - 24), breed = i & 1 ? 14 : 22;
    if (u < 0 || u >= breed || TA_WOLK[i & 1][v][u] != 'W') continue;
    return v == ((i & 1) ? 4 : 5) ? 2 : 1;
  }
  return 0;
}
// r, g, b = de lucht op dit punt. horizon: op deze rij is de horizonkleur bereikt
inline void taHemelPunt(uint32_t ms, const TaHemel &h, const TaLucht &l, int x, int y, int horizon, int &r, int &g, int &b) {
  int f = y * 256 / horizon;
  if (f > 256) f = 256;
  f = f * f / 256;
  r = taMeng(l.br, l.hr, f); g = taMeng(l.bg, l.hg, f); b = taMeng(l.bb, l.hb, f);
  if (l.licht < 200 && y < 40 && taHusel(x * 71 + y * 131) % (h.zwart ? 131 : 97) == 0) {  // sterren (5.80: rustig)
    uint32_t k = taHusel(x * 17 + y * 5);  // elke ster zijn eigen vaste sterkte; een op de vijf ademt heel langzaam mee
    int s = (256 - l.licht) * (110 + (int)(k % 96) + (k % 5 ? 0 : taGolf(ms / 32 + k) / 4)) / 256;
    r = s > r ? s : r; g = s > g ? s : g; b = s > b ? s : b;
  }
  int dx = x - l.zx, dy = y - l.zy, d2 = dx * dx + dy * dy;
  if (l.zonAan && d2 <= 18) { r = 255; g = taMeng(200, 110, l.schemer); b = 0; }
  else if (l.zonAan && d2 <= 34) { r = taMeng(r, 255, 70); g = taMeng(g, 180, 70); }
  else if (!l.zonAan && (h.aan & TA_MAAN)) {  // de maan zoals ze vannacht echt is: rechts verlicht als ze groeit
    if (d2 <= 27) {
      int w = taWortel((27 - dy * dy) * 4096), c = taGolf(h.maan + 64);  // w en c: 64 = 1
      int kant = h.maan < 128 ? dx : -dx;
      if (h.maan >= 3 && h.maan <= 253 && kant * 4096 >= w * c) { r = 225; g = 225; b = 190; }
      else { r = 26; g = 26; b = 38; }  // de donkere kant is nog net te zien
    }
  } else if (!l.zonAan && d2 <= 20 && (dx + 3) * (dx + 3) + (dy + 1) * (dy + 1) > 17) { r = 210; g = 210; b = 170; }  // maansikkel
  int w = taWolkPunt(ms, h.wolken, x, y);  // wolken horen bij de lucht: alles wat daarna komt staat ervoor
  if (w) {
    r = taMeng(taMeng(48, 190, l.licht), 210, l.schemer / 2); g = taMeng(taMeng(50, 198, l.licht), 120, l.schemer / 2); b = taMeng(taMeng(72, 218, l.licht), 110, l.schemer / 2);
    if (w == 2) { r = r * 3 / 4; g = g * 3 / 4; b = b * 3 / 4; }  // de onderkant in de schaduw
  }
}

// ---------- de skyline zelf
template <class F, class Wil>
void taSkyline(uint32_t ms, const TaHemel &h, F &zet, Wil &wil) {
  const TaLucht l = taLuchtNu(h);
  int licht = l.licht, m = l.m, op = l.op, onder = l.onder;
  TaDing ding[TA_DINGEN];
  int nDing = taDingen(TA_SKYLINE, ms, h, ding);
  bool muziek = h.muziek && (h.aan & TA_MUZIEK);
  int mr = 0, mg = 0, mb = 0;
  if (muziek) taFel(h.muziek, mr, mg, mb);
  bool zomer = (h.aan & TA_SEIZOEN) && h.maand >= 6 && h.maand <= 8 && licht > 128;  // zon op het water
  // nacht- en dagkleur per stof
  static const uint8_t STOF[6][6] = {{52, 16, 18, 135, 52, 32}, {120, 84, 34, 190, 165, 120}, {22, 20, 46, 70, 70, 88},
                                     {170, 115, 0, 255, 200, 30}, {18, 80, 62, 70, 170, 135}, {58, 46, 58, 195, 185, 165}};
  int boot = (int)((ms / 600) % 180) - 26;  // een rondvaartboot op de Dieze
  for (int y = 0; y < 64; y++) {
    for (int x = 0; x < 128; x++) {
      if (!wil(x, y)) continue;
      int r, g, b;
      taHemelPunt(ms, h, l, x, y, 56, r, g, b);
      int yy = y > 60 ? 121 - y : y, xx = x;  // in het water de spiegeling
      if (y > 60) {
        xx = x + taGolf(ms / 8 + y * 67) / 48;
        xx = xx < 0 ? 0 : xx > 127 ? 127 : xx;
      }
      int nr = taStuk(xx, yy);
      int sr = -1, sg = 0, sb = 0;  // kleur van het gebouw
      if (nr >= 0) {
        char c = TA_STAD[nr].stof;
        if (c == 'W' || c == 'V') {
          bool kerk = c == 'V';
          uint32_t n = 900 + nr * 7 + (kerk ? 0 : yy / 4);
          if (muziek) {  // speelt er muziek, dan kleuren alle ramen mee met de hoes
            int s = 190 + (taGolf(ms / 8 + n * 41) + 64) / 2;
            sr = mr * s / 256; sg = mg * s / 256; sb = mb * s / 256;
          } else if ((kerk || taHusel(n + 91) % 5 < 3) && taLampAan(n, m, op, onder, kerk)) { sr = 255; sg = 196; sb = kerk ? 90 : 50; }
          else { sr = taMeng(8, 45, licht); sg = taMeng(8, 60, licht); sb = taMeng(20, 90, licht); }
        } else if (c == 'C') { sr = 255; sg = 255; sb = 215; }
        else if (c == 'O') { sr = taMeng(6, 30, licht); sg = taMeng(2, 16, licht); sb = taMeng(8, 12, licht); }
        else {
          const uint8_t *k = STOF[c == 'B' ? 0 : c == 'Z' ? 1 : c == 'D' ? 2 : c == 'G' ? 3 : c == 'K' ? 4 : 5];
          sr = taMeng(k[0], k[3], licht); sg = taMeng(k[1], k[4], licht); sb = taMeng(k[2], k[5], licht);
          if ((c == 'B' || c == 'Z') && (yy % 4 == 0)) { sr = sr * 4 / 5; sg = sg * 4 / 5; sb = sb * 4 / 5; }  // lagen stenen
        }
      }
      if (xx >= 91 && xx < 100 && yy >= 38 && yy < 46 && TA_DRAAK[yy - 38][xx - 91] == 'G') {  // de gouden draak
        sr = taMeng(215, 255, licht); sg = taMeng(150, 200, licht); sb = taMeng(0, 30, licht);
      }
      if (y > 60) {  // water: donker blauw met wat van het gebouw erin, in rimpels
        int wr = 0, wg = taMeng(8, 55, licht), wb = taMeng(30, 105, licht);
        if (sr >= 0 && taGolf(ms / 5 + y * 90 + x * 3) > -30) { wr = sr / 3; wg = (wg + sg) / 3; wb = (wb + sb) / 3; }
        r = wr; g = wg; b = wb;
        if (zomer && taHusel(x * 31 + y * 57 + ms / 700 * 13) % 19 == 0) { r = 255; g = 235; b = 140; }
        int bx = x - boot;
        if (bx >= 0 && bx < 14 && (y == 62 ? true : y == 61 ? bx > 1 && bx < 12 : bx > 0 && bx < 13)) {
          r = y == 61 ? 150 : 95; g = y == 61 ? 95 : 55; b = 30;
          if (y == 61 && (bx == 4 || bx == 9)) { r = 255; g = 220; b = 110; }
        }
      } else {
        if (sr >= 0) { r = sr; g = sg; b = sb; }
        // water uit de fontein
        if (y >= 50 && y <= 57 && (x == 90 || x == 100 || x == 91 || x == 99) && ((y - 50 - (int)(ms / 500)) & 3) < 2 &&
            (x == 90 || x == 100 ? y >= 53 : y >= 50 && y <= 52)) { r = 120; g = 190; b = 255; }
      }
      taDingPunt(ding, nDing, x, y, licht, r, g, b);
      if (h.carnaval) taCarnaval(ms, x, y, r, g, b);
      zet(x, y, r, g, b);
    }
  }
}


// ---------- strand (5.79): de zee met dezelfde zon, maan en sterren, een vuurtoren en strandhuisjes
template <class F, class Wil>
void taStrand(uint32_t ms, const TaHemel &h, F &zet, Wil &wil) {
  const TaLucht l = taLuchtNu(h);
  int licht = l.licht;
  TaDing ding[TA_DINGEN];
  int nDing = taDingen(TA_STRAND, ms, h, ding);
  bool muziek = h.muziek && (h.aan & TA_MUZIEK);
  int mr = 255, mg = 210, mb = 80;  // kleur van de lampen
  if (muziek) taFel(h.muziek, mr, mg, mb);
  int straal = (int)((ms / 260) % 24) - 12;  // de lichtbundel zwaait op en neer
  static const uint8_t HUIS[3][3] = {{200, 40, 40}, {40, 90, 200}, {230, 180, 20}};
  for (int y = 0; y < 64; y++)
    for (int x = 0; x < 128; x++) {
      if (!wil(x, y)) continue;
      int r, g, b;
      taHemelPunt(ms, h, l, x, y, 42, r, g, b);
      int dim = 90 + licht * 166 / 256;
      if (y >= 42 && y < 54) {  // zee
        r = 0; g = taMeng(14, 90, licht) - (y - 42); b = taMeng(40, 150, licht) - (y - 42) * 3;
        if (y % 3 == 0 && (x + y * 23 + (int)(ms / (220 + (y % 4) * 60))) % 19 < 4) { r += 30 + licht / 8; g += 40 + licht / 6; b += 40 + licht / 8; }
        int dx = x - l.zx;  // glinstering onder de zon of de maan
        if (dx >= -4 && dx <= 4 && taHusel(x * 17 + y * 91 + ms / 400 * 7) % 4 == 0) {
          r = l.zonAan ? 255 : 150; g = l.zonAan ? 190 : 150; b = l.zonAan ? 60 : 140;
        }
      } else if (y >= 54) {  // zand
        int k = taHusel(x * 5 + y * 77) % 20;
        r = (200 + k) * dim / 256; g = (165 + k) * dim / 256; b = 95 * dim / 256;
        if (y == 54 && taGolf(ms / 6 + x * 11) > 10) { r = g = b = 120 + licht / 2; }  // schuim
      }
      if (x >= 7 && x <= 13 && y >= 24 && y <= 55) {  // vuurtoren
        int rand_ = y < 38 ? 8 : 7;
        if (x >= rand_ && x <= 20 - rand_) {
          bool rood = ((y - 24) / 6) & 1;
          r = (rood ? 210 : 230) * dim / 256; g = (rood ? 30 : 230) * dim / 256; b = (rood ? 30 : 230) * dim / 256;
        }
      }
      if (x >= 7 && x <= 13 && y >= 19 && y <= 23) {  // de lamp
        if (y == 19 || x == 7 || x == 13) { r = g = 60 + licht / 4; b = 70 + licht / 4; }
        else if (licht < 160 || muziek) { r = mr; g = mg; b = mb; }
        else { r = 120; g = 170; b = 200; }
      }
      if (licht < 120 && x > 13 && x < 70) {  // de bundel
        int dy = y - 21 - straal * (x - 13) / 24, breed = (x - 13) / 14 + 1;
        if (dy >= -breed && dy <= breed) {
          int s = (70 - x) * 2;
          r += mr * s / 256; g += mg * s / 256; b += mb * s / 256;
        }
      }
      if (x >= 96) {  // strandhuisjes
        int i = (x - 96) / 11, in = (x - 96) % 11;
        if (i < 3 && in < 9) {
          int dak = 44 + (in < 4 ? 4 - in : in - 4);
          if (y >= dak && y < dak + 2 && y < 49) { r = g = b = 80 + licht / 2; }
          else if (y >= dak + 2 && y <= 58) {
            r = HUIS[i][0] * dim / 256; g = HUIS[i][1] * dim / 256; b = HUIS[i][2] * dim / 256;
            if (in >= 3 && in <= 5 && y >= 50 && y <= 52) {
              if (muziek || (licht < 160 && i != 1)) { r = mr; g = mg; b = mb; }
              else { r = 20; g = 40; b = 70; }
            }
          }
        }
      }
      if (r > 255) r = 255;
      if (g > 255) g = 255;
      if (b > 255) b = 255;
      taDingPunt(ding, nDing, x, y, licht, r, g, b);
      if (h.carnaval) taCarnaval(ms, x, y, r, g, b);
      zet(x, y, r, g, b);
    }
}
// Alle beelden tekenen via dit ene type. Zo staat elk beeld maar één keer in het programma; met een eigen type per aanroep
// stond elk beeld er vier keer in (ruim 30 kB).
struct TaUit {
  void *c;
  void (*punt)(void *, int, int, int, int, int);
  bool (*nodig)(void *, int, int);
  void operator()(int x, int y, int r, int g, int b) const { punt(c, x, y, r, g, b); }
  bool operator()(int x, int y) const { return nodig(c, x, y); }
};
struct TaAlles { bool operator()(int, int) const { return true; } };

// wil(x, y): alleen die punten zijn nodig (bij de zware beelden scheelt dat rekenwerk)
template <class F, class Wil>
void themaAnimTeken(uint8_t soort, uint32_t ms, const TaHemel &hemel, F &&zet, Wil &&wil) {
  struct C { F &zet; Wil &wil; } c = {zet, wil};
  TaUit u = {&c, [](void *p, int x, int y, int r, int g, int b) { ((C *)p)->zet(x, y, r, g, b); },
             [](void *p, int x, int y) -> bool { return ((C *)p)->wil(x, y); }};
  switch (soort) {
    case TA_AQUARIUM: taAquarium(ms, u); break;
    case TA_RUIMTE: taRuimte(ms, u); break;
    case TA_MATRIX: taMatrix(ms, u); break;
    case TA_KAMPVUUR: taKampvuur(ms, u); break;
    case TA_HERFST: taHerfst(ms, u); break;
    case TA_NOORDERLICHT: taNoorderlicht(ms, u); break;
    case TA_ZWAAILICHT: taZwaailicht(ms, u); break;
    case TA_VUURVLIEG: taVuurvlieg(ms, u); break;
    case TA_LAVALAMP: taLavalamp(ms, u, u); break;
    case TA_SKYLINE: taSkyline(ms, hemel, u, u); break;
    case TA_STRAND: taStrand(ms, hemel, u, u); break;
  }
}
template <class F>
void themaAnimTeken(uint8_t soort, uint32_t ms, const TaHemel &hemel, F &&zet) { themaAnimTeken(soort, ms, hemel, zet, TaAlles()); }

// Bijhouden wanneer er een nieuw beeld moet komen. vrij(x, y): staat daar geen tekst.
class ThemaAnim {
 public:
  uint8_t soort = 0;  // 0 = geen levende achtergrond
  TaHemel hemel = {-1, -1, -1, false, false, 0, 1, 0, 0};
  void kies(uint8_t s) { soort = themaAnimIs(s) ? s : 0; }
  // Een volgend beeld als het daar tijd voor is
  template <class G, class V>
  bool stap(G *g, V vrij, uint32_t nu) {  // true = er staat een nieuw beeld
    if (!soort) return false;
    bool stad = soort == TA_SKYLINE || soort == TA_STRAND;
    uint32_t tussen = stad ? (hemel.carnaval ? 120 : 500) : soort == TA_LAVALAMP ? 120 : TA_TUSSEN_MS;  // hele scherm: rustiger
    if (nu - vorige_ < tussen) return stad && beweeg(g, vrij, nu);
    if (!themaAnimVeld(soort))
      themaAnimTeken(soort, vorige_, hemel, [&](int x, int y, int, int, int) { if (vrij(x, y)) g->drawPixel(x, y, 0); });
    themaAnimTeken(soort, nu, hemel, [&](int x, int y, int r, int gr, int b) { if (vrij(x, y)) g->drawPixel(x, y, g->color565(r, gr, b)); });
    vorige_ = vol_ = nu;
    return true;
  }
  // Tussen twee hele beelden door alleen de vakjes van de dingen die bewegen opnieuw tekenen (5.79): dat kost bijna niets
  template <class G, class V>
  bool beweeg(G *g, V vrij, uint32_t nu) {
    if (nu - vorige_ < 150 || nu - vol_ > 420) return false;
    static TaDing oud[TA_DINGEN], nieuw[TA_DINGEN];  // niet op de stapel
    int nOud = taDingen(soort, vorige_, hemel, oud), nNieuw = taDingen(soort, nu, hemel, nieuw);
    auto in = [](const TaDing *d, int n, int x, int y) {
      for (int i = 0; i < n; i++)
        if (x >= d[i].x && y >= d[i].y && x < d[i].x + d[i].w && y < d[i].y + d[i].h) return true;
      return false;
    };
    bool iets = false;
    auto wil = [&](int x, int y) { return (in(oud, nOud, x, y) || in(nieuw, nNieuw, x, y)) && vrij(x, y); };
    themaAnimTeken(soort, nu, hemel, [&](int x, int y, int r, int gr, int b) { g->drawPixel(x, y, g->color565(r, gr, b)); iets = true; }, wil);
    vorige_ = nu;
    return iets;
  }
  // Na het tekenen van de voorgrond: op de vuile punten het beeld van nu terugzetten. opnieuw: het hele scherm is vernieuwd.
  // houd(x, y): daar ligt iets overheen (regen, sneeuw) dat moet blijven staan
  template <class G>
  bool herstel(G *g, uint32_t nu, bool opnieuw, bool (*houd)(int, int) = nullptr) {  // true = er is iets teruggezet
    if (!soort) return false;
    if (opnieuw) vorige_ = vol_ = nu;
    if (!g->heeftVuil()) return false;
    g->achtergrond(true, opnieuw);
    auto wil = [&](int x, int y) { return g->isVuil(x, y) && !g->tekstPunt(x, y) && !(houd && houd(x, y)); };
    themaAnimTeken(soort, vorige_, hemel, [&](int x, int y, int r, int gr, int b) {
      if (!wil(x, y)) return;
      g->drawPixel(x, y, g->color565(r, gr, b));
      g->gedaan(x, y);
    }, wil);
    g->vuilKlaar(houd);
    g->achtergrond(false);
    return true;
  }

 private:
  uint32_t vorige_ = 0, vol_ = 0;
};
