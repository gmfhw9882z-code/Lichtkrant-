// ThemaAnim.h - levende achtergronden van het rustscherm (versie 5.64). Alles beweegt achter de tekst langs, net als het weer.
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
enum { TA_AQUARIUM = 9, TA_RUIMTE, TA_MATRIX, TA_KAMPVUUR, TA_HERFST, TA_NOORDERLICHT, TA_ZWAAILICHT, TA_VUURVLIEG, TA_LAVALAMP, TA_SKYLINE };
#define TA_EERSTE TA_AQUARIUM
#define TA_LAATSTE TA_SKYLINE
#define TA_AANTAL (TA_LAATSTE - TA_EERSTE + 1)
#define TA_TUSSEN_MS 60  // zo vaak een nieuw beeld

inline bool themaAnimIs(uint8_t s) { return s >= TA_EERSTE && s <= TA_LAATSTE; }
inline bool themaAnimVeld(uint8_t s) { return s == TA_MATRIX || s == TA_KAMPVUUR || s == TA_NOORDERLICHT || (s >= TA_ZWAAILICHT && s != TA_VUURVLIEG); }
// minuten na middernacht; op/onder < 0 = onbekend (dan 7 en 19 uur)
struct TaHemel { int min, op, onder; bool carnaval; };  // carnaval: in februari (5.67)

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
template <class F>
void taLavalamp(uint32_t ms, F &zet) {
  int bx[5], by[5], rr[5];
  for (int i = 0; i < 5; i++) {
    static const uint8_t PLEK[5] = {8, 34, 66, 96, 119}, STRAAL[5] = {11, 9, 8, 10, 12};
    bx[i] = PLEK[i] + taGolf(ms / (190 + i * 23) + i * 90) / 8;
    by[i] = 32 + taGolf(ms / (140 + i * 31) + i * 57) * 34 / 64;
    rr[i] = STRAAL[i] * STRAAL[i] * 256;
  }
  for (int y = 0; y < 64; y++)
    for (int x = 0; x < 128; x++) {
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
template <class F>
void taSkyline(uint32_t ms, const TaHemel &h, F &zet) {
  int op = h.op >= 0 ? h.op : 420, onder = h.onder >= 0 ? h.onder : 1140, m = h.min < 0 ? 720 : h.min;
  int dag = m - op < onder - m ? m - op : onder - m;  // minuten na zonsopkomst of voor zonsondergang; negatief = nacht
  int licht = (dag + 40) * 256 / 90;                  // 0 nacht .. 256 volle dag
  licht = licht < 0 ? 0 : licht > 256 ? 256 : licht;
  int schemer = 256 - (dag < 0 ? -dag : dag) * 256 / 55;
  schemer = schemer < 0 ? 0 : schemer;
  // boven en bij de horizon
  int br = 0, bg = taMeng(0, 24, licht), bb = taMeng(14, 80, licht);
  int hr = taMeng(taMeng(6, 45, licht), 170, schemer), hg = taMeng(taMeng(4, 85, licht), 60, schemer), hb = taMeng(taMeng(28, 120, licht), 30, schemer);
  // zon of maan
  int zx, zy, zonAan = m >= op && m < onder;
  if (zonAan) {
    int f = (m - op) * 256 / (onder - op > 0 ? onder - op : 1);
    zx = 4 + f * 119 / 256;
    zy = 34 - 30 * 4 * f * (256 - f) / 65536;
  } else { zx = 110; zy = 8; }
  // huizen: breedte 9, elk een eigen hoogte en gevel
  static const uint8_t KOP[3][4] = {{0, 2, 4, 4}, {0, 1, 2, 3}, {0, 3, 3, 3}};  // trapgevel, puntgevel, klokgevel: rijen erbij vanaf de rand
  for (int y = 0; y < 64; y++) {
    int f = y * 256 / 56;
    if (f > 256) f = 256;
    f = f * f / 256;
    for (int x = 0; x < 128; x++) {
      int r = taMeng(br, hr, f), g = taMeng(bg, hg, f), b = taMeng(bb, hb, f);
      if (licht < 200 && y < 46 && taHusel(x * 71 + y * 131) % 97 == 0) {  // sterren
        int s = (256 - licht) * (90 + (taGolf(ms / 9 + x * 13 + y * 7) + 64)) / 256;
        r = s > r ? s : r; g = s > g ? s : g; b = s > b ? s : b;
      }
      int dx = x - zx, dy = y - zy, d2 = dx * dx + dy * dy;
      if (zonAan && d2 <= 18) { r = 255; g = taMeng(200, 110, schemer); b = 0; }
      else if (zonAan && d2 <= 34) { r = taMeng(r, 255, 70); g = taMeng(g, 180, 70); }
      else if (!zonAan && d2 <= 20 && (dx + 3) * (dx + 3) + (dy + 1) * (dy + 1) > 17) { r = 210; g = 210; b = 170; }  // maansikkel
      // huizenrij
      int nr = x / 9, in = x % 9, rand_ = in < 4 ? in : 8 - in;
      int dak = 55 - taHusel(nr + 11) % 5 - KOP[taHusel(nr + 40) % 3][rand_ > 3 ? 3 : rand_];
      bool huis = y >= dak;
      // de Sint-Jan links: toren met spits, schip met steunberen en de koepel boven de viering
      bool toren = (x >= 3 && x <= 11 && y >= 30) || (x >= 4 && x <= 10 && y >= 27) || (y >= 14 && y < 27 && x >= 7 - (y - 14) / 4 && x <= 7 + (y - 14) / 4) || (x == 7 && y >= 11 && y < 14);
      bool schip = (x >= 12 && x <= 38 && y >= 44 - (x % 5 == 2 ? 3 : 0)) || (x >= 14 && x <= 36 && y >= 40 && (x + y) % 2 == 0 && y < 44 && x % 5 < 3) ||
                   (x >= 22 && x <= 30 && y >= 36 + (x < 26 ? 26 - x : x - 26) && y < 44) || (x == 26 && y >= 32 && y < 36);
      if (huis || toren || schip) {
        r = taMeng(34, 75, licht); g = taMeng(10, 28, licht); b = taMeng(16, 20, licht);  // baksteen
        if (toren || schip) { r = taMeng(105, 165, licht); g = taMeng(72, 135, licht); b = taMeng(30, 95, licht); }  // zandsteen, 's nachts aangelicht
        bool raam = false;
        if (toren) raam = x >= 6 && x <= 8 && ((y >= 33 && y <= 37) || (y >= 44 && y <= 49));
        else if (schip) raam = x % 5 == 4 && y >= 48 && y <= 54;
        else raam = (in == 2 || in == 6) && y > dak + 2 && (y - dak) % 4 >= 2 && y < 62;
        if (raam) {  // licht aan?
          bool kerk = toren || schip;
          uint32_t nr_ = toren ? 900 + y / 8 : schip ? 950 + x : nr * 17 + in + (y - dak) / 4 * 5;
          if ((kerk || taHusel(nr_ + 91) % 5 < 3) && taLampAan(nr_, m, op, onder, kerk)) { r = 255; g = 200; b = 60; }
        }
        if (toren && x >= 5 && x <= 9 && y >= 29 && y <= 31 && (x != 7 || y != 30)) { r = 255; g = 255; b = 220; }  // wijzerplaat
      }
      if (h.carnaval) taCarnaval(ms, x, y, r, g, b);
      zet(x, y, r, g, b);
    }
  }
}

template <class F>
void themaAnimTeken(uint8_t soort, uint32_t ms, const TaHemel &hemel, F &&zet) {
  switch (soort) {
    case TA_AQUARIUM: taAquarium(ms, zet); break;
    case TA_RUIMTE: taRuimte(ms, zet); break;
    case TA_MATRIX: taMatrix(ms, zet); break;
    case TA_KAMPVUUR: taKampvuur(ms, zet); break;
    case TA_HERFST: taHerfst(ms, zet); break;
    case TA_NOORDERLICHT: taNoorderlicht(ms, zet); break;
    case TA_ZWAAILICHT: taZwaailicht(ms, zet); break;
    case TA_VUURVLIEG: taVuurvlieg(ms, zet); break;
    case TA_LAVALAMP: taLavalamp(ms, zet); break;
    case TA_SKYLINE: taSkyline(ms, hemel, zet); break;
  }
}

// Bijhouden wanneer er een nieuw beeld moet komen. vrij(x, y): staat daar geen tekst.
class ThemaAnim {
 public:
  uint8_t soort = 0;  // 0 = geen levende achtergrond
  TaHemel hemel = {-1, -1, -1, false};
  void kies(uint8_t s) { soort = themaAnimIs(s) ? s : 0; }
  // opnieuw: het scherm is net leeggemaakt (niets te wissen); nuMeteen: niet op de volgende beurt wachten
  template <class G, class V>
  void stap(G *g, V vrij, uint32_t nu, bool opnieuw, bool nuMeteen = false) {
    if (!soort) return;
    uint32_t tussen = soort == TA_SKYLINE ? (hemel.carnaval ? 120 : 500) : soort == TA_LAVALAMP ? 120 : TA_TUSSEN_MS;  // hele scherm: rustiger
    if (!opnieuw && !nuMeteen && nu - vorige_ < tussen) return;
    if (!opnieuw && !themaAnimVeld(soort))
      themaAnimTeken(soort, vorige_, hemel, [&](int x, int y, int, int, int) { if (vrij(x, y)) g->drawPixel(x, y, 0); });
    themaAnimTeken(soort, nu, hemel, [&](int x, int y, int r, int gr, int b) { if (vrij(x, y)) g->drawPixel(x, y, g->color565(r, gr, b)); });
    vorige_ = nu;
  }

 private:
  uint32_t vorige_ = 0;
};
