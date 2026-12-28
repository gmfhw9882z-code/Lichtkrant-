// WeerAnim.h - achtergrond van het rustscherm die het echte weer volgt (versie 5.2, 13 dec).
// Regen valt, sneeuw dwarrelt, wolken drijven langs, bij onweer flitst er af en toe een bliksem,
// bij mist schuiven grijze slierten, overdag bij helder weer glinstert het, 's nachts twinkelen sterren
// (met af en toe een vallende ster). Alles valt achter de tekst langs: vrij(x, y) zegt of een pixel leeg is.
// Zelfde soorten en aantallen als het voorbeeld in de telefoon-app.
#pragma once
#include <stdint.h>
#include <math.h>
#include <string.h>

#ifndef WA_RND
#define WA_RND() esp_random()
#endif

enum { WA_GEEN, WA_SNEEUW, WA_REGEN, WA_ONWEER, WA_ZON, WA_STERREN, WA_WOLKEN, WA_MIST, WA_AANTAL };
static const char *const WA_NAAM[WA_AANTAL] = {"geen", "sneeuw", "regen", "onweer", "zon", "sterren", "wolken", "mist"};

// Weercode van Open-Meteo (WMO) -> soort animatie en sterkte (1 licht, 2 gewoon, 3 veel)
inline void weerAnimVan(int code, bool nacht, uint8_t &soort, uint8_t &sterkte) {
  sterkte = 2;
  if (code <= 1) { soort = nacht ? WA_STERREN : WA_ZON; return; }
  if (code == 2) { soort = nacht ? WA_STERREN : WA_WOLKEN; sterkte = 1; return; }
  if (code == 3) { soort = WA_WOLKEN; sterkte = 3; return; }
  if (code == 45 || code == 48) { soort = WA_MIST; return; }
  if (code >= 51 && code <= 57) { soort = WA_REGEN; sterkte = 1; return; }  // motregen
  if (code == 61 || code == 66 || code == 80) { soort = WA_REGEN; sterkte = 2; return; }
  if (code == 63 || code == 65 || code == 67 || code == 81 || code == 82) { soort = WA_REGEN; sterkte = 3; return; }
  if (code == 71 || code == 77 || code == 85) { soort = WA_SNEEUW; sterkte = 1; return; }
  if (code == 73) { soort = WA_SNEEUW; sterkte = 2; return; }
  if (code == 75 || code == 86) { soort = WA_SNEEUW; sterkte = 3; return; }
  if (code >= 95) { soort = WA_ONWEER; sterkte = code == 95 ? 2 : 3; return; }
  soort = WA_WOLKEN;
}

// wolkjes (W = wolk)
static const char *const WA_WOLK[2][5] = {
    {"....WWW......", "..WWWWWWW.WW.", ".WWWWWWWWWWWW", "WWWWWWWWWWWWW", ".WWWWWWWWWWW."},
    {"...WWW...", ".WWWWWWW.", "WWWWWWWWW", ".WWWWWWW.", "........."}};

class WeerAnim {
 public:
  typedef bool (*VrijFn)(int16_t, int16_t);
  uint8_t soort = WA_GEEN, sterkte = 2;
  bool nacht = false;

  // Andere soort of sterkte: alles opnieuw verdelen (het scherm wordt daarna toch helemaal opnieuw getekend)
  void kies(uint8_t s, uint8_t st, bool n) {
    if (s == soort && st == sterkte && n == nacht && klaar) return;
    soort = s; sterkte = st; nacht = n; klaar = false;
  }

  // Elke ronde van loop(): opnieuw = het scherm is net leeggemaakt en de tekst staat er opnieuw op
  template <class G>
  void stap(G *g, VrijFn vrij, uint32_t nu, bool opnieuw) {
    if (soort == WA_GEEN) return;
    if (!klaar) { begin(nu, vrij); opnieuw = true; }
    if (opnieuw) vergeet();
    uint16_t tussen = (soort == WA_REGEN || soort == WA_ONWEER) ? 30 : 50;
    if (!opnieuw && nu - vorige < tussen) return;
    float dt = (nu - vorige) / 1000.0f;
    if (dt > 0.2f) dt = 0.2f;
    vorige = nu;
    switch (soort) {
      case WA_SNEEUW: sneeuw(g, vrij, nu, dt); break;
      case WA_REGEN: regen(g, vrij, dt); break;
      case WA_ONWEER: regen(g, vrij, dt); bliksem(g, vrij, nu); break;
      case WA_ZON: break;  // zon: geen glinsters meer (Yent 17 dec)
      case WA_STERREN: glinster(g, vrij, nu, true); vallendeSter(g, vrij, nu, dt); break;
      case WA_WOLKEN: wolken(g, vrij, dt, opnieuw); break;
      case WA_MIST: mist(g, vrij, nu, opnieuw); break;
    }
  }

  // Ligt er op dit punt nu regen, sneeuw, een wolk of mist? Een levende achtergrond tekent daar niet overheen (5.80): vroeger
  // tekende hij het weer elke halve seconde weg en er daarna weer op, en dat zag je als knipperen.
  bool bezet(int x, int y) const {
    if (soort == WA_GEEN || !klaar) return false;
    if (soort == WA_SNEEUW) {
      for (int i = 0; i < aantal(); i++) if (d[i].px == x && d[i].py == y) return true;
    } else if (soort == WA_REGEN || soort == WA_ONWEER) {
      for (int i = 0; i < aantal(); i++) if (d[i].px == x && (d[i].py == y || d[i].py - 1 == y)) return true;
      if (bliksemN && (bliksemFase == 1 || bliksemFase == 3))
        for (int i = 0; i < bliksemN; i++) if (bx[i] == x && by[i] == y) return true;
    } else if (soort == WA_WOLKEN) {
      for (int i = 0; i < aantal(); i++) if (w[i].px > -1000 && inWolk(w[i], x, y)) return true;
    } else if (soort == WA_MIST && mistX >= 0 && y >= 6 && (y - 6) % 12 == 0 && y <= 54) {
      int b = (y - 6) / 12;
      int p = (b % 2) ? (x + mistX) % 160 : (x - mistX + 160) % 160;
      return mistPatroon[b][p / 8] & (1 << (p % 8));
    }
    return false;
  }
  // Het scherm is opnieuw getekend: er ligt nog niets
  void vergeet() { for (int i = 0; i < MAXD; i++) d[i].px = -100; for (int i = 0; i < 4; i++) w[i].px = -1000; mistX = -1; schietN = 0; bliksemN = 0; }

  // aantal deeltjes per soort en sterkte (ook voor de app)
  int aantal() const {
    static const uint8_t N[WA_AANTAL][3] = {{0, 0, 0}, {10, 18, 28}, {12, 20, 30}, {16, 24, 32}, {0, 0, 0}, {10, 14, 16}, {2, 3, 4}, {4, 5, 6}};
    return N[soort][sterkte < 1 ? 0 : sterkte > 3 ? 2 : sterkte - 1];
  }

 private:
  static const int MAXD = 32;
  struct Deeltje { float x, y, v, f; int16_t px, py; uint32_t t0, duur; uint8_t niveau; };
  struct Wolk { float x; int16_t y, px; uint8_t vorm; float v; };
  Deeltje d[MAXD];
  Wolk w[4];
  bool klaar = false;
  uint32_t vorige = 0;
  // bliksem
  uint32_t bliksemVolgende = 0, bliksemStart = 0;
  int16_t bx[40], by[40];
  uint8_t bliksemN = 0, bliksemFase = 0;
  // vallende ster
  uint32_t schietVolgende = 0;
  float sx = 0, sy = 0;
  int16_t schietPx[5], schietPy[5];
  uint8_t schietN = 0;
  bool schietAan = false;
  // mist
  int16_t mistX = -1;
  uint8_t mistPatroon[5][20];  // 160 bits per sliert

  static float rnd01() { return (WA_RND() % 10000) / 10000.0f; }

  void plekVrij(Deeltje &q, VrijFn vrij, int16_t yMax) {
    for (int t = 0; t < 20; t++) {
      q.x = WA_RND() % 128; q.y = WA_RND() % yMax;
      if (vrij((int16_t)q.x, (int16_t)q.y)) return;
    }
  }

  void begin(uint32_t nu, VrijFn vrij) {
    klaar = true;
    vorige = nu;
    int n = aantal();
    for (int i = 0; i < MAXD; i++) {
      Deeltje &q = d[i];
      q.px = q.py = -100;
      q.niveau = 255;
      q.x = WA_RND() % 128;
      q.y = WA_RND() % 64;
      q.f = rnd01() * 6.28f;
      if (soort == WA_SNEEUW) q.v = 4.0f + rnd01() * 5.0f;
      else q.v = 38.0f + rnd01() * 22.0f;  // regen: pixels per seconde
      q.t0 = nu - (WA_RND() % 2000);
      q.duur = 1400 + WA_RND() % 1600;
      if (soort == WA_ZON || soort == WA_STERREN) plekVrij(q, vrij, soort == WA_STERREN ? 60 : 62);
      if (soort == WA_STERREN) q.duur = 2200 + WA_RND() % 3000;
      (void)n;
    }
    for (int i = 0; i < 4; i++) {
      w[i].vorm = i % 2;
      w[i].y = 2 + i * 15 + WA_RND() % 6;
      w[i].x = (float)(WA_RND() % 150) - 15;
      w[i].v = 2.0f + rnd01() * 3.0f;
      w[i].px = -1000;
    }
    for (int b = 0; b < 5; b++) {  // mistslierten: stukjes van 4-12 met gaten van 3-8
      memset(mistPatroon[b], 0, 20);
      int x = WA_RND() % 6;
      while (x < 160) {
        int l = 4 + WA_RND() % 9;
        for (int k = 0; k < l && x + k < 160; k++) mistPatroon[b][(x + k) / 8] |= 1 << ((x + k) % 8);
        x += l + 3 + WA_RND() % 6;
      }
    }
    bliksemVolgende = nu + 2000 + WA_RND() % 4000;
    schietVolgende = nu + 8000 + WA_RND() % 20000;
    bliksemN = 0; schietN = 0; schietAan = false; mistX = -1;
  }

  template <class G>
  void pix(G *g, VrijFn vrij, int16_t x, int16_t y, uint16_t k) {
    if (x < 0 || y < 0 || x > 127 || y > 63) return;
    if (vrij(x, y)) g->drawPixel(x, y, k);
  }

  template <class G>
  void sneeuw(G *g, VrijFn vrij, uint32_t nu, float dt) {
    uint16_t wit = g->color565(210, 210, 230);
    int n = aantal();
    for (int i = 0; i < n; i++) {
      Deeltje &v = d[i];
      v.y += v.v * dt;
      v.x += sinf((nu / 700.0f) + i) * 2.0f * dt;  // een beetje heen en weer
      if (v.y >= 61) { v.y = 0; v.x = WA_RND() % 128; }
      if (v.x < 0) v.x += 128;
      if (v.x >= 128) v.x -= 128;
      int16_t x = (int16_t)v.x, y = (int16_t)v.y;
      if (x == v.px && y == v.py) continue;
      if (v.px >= 0) pix(g, vrij, v.px, v.py, 0);
      pix(g, vrij, x, y, wit);
      v.px = x; v.py = y;
    }
  }

  template <class G>
  void regen(G *g, VrijFn vrij, float dt) {
    uint16_t kop = g->color565(90, 160, 255), staart = g->color565(30, 70, 170);
    int n = aantal();
    for (int i = 0; i < n; i++) {
      Deeltje &v = d[i];
      v.y += v.v * dt;
      if (v.y >= 66) { v.y = -(float)(WA_RND() % 10); v.x = WA_RND() % 128; v.v = 38.0f + rnd01() * 22.0f; }
      int16_t x = (int16_t)v.x, y = (int16_t)floorf(v.y);
      if (x == v.px && y == v.py) continue;
      if (v.px > -100) { pix(g, vrij, v.px, v.py, 0); pix(g, vrij, v.px, v.py - 1, 0); }
      pix(g, vrij, x, y - 1, staart);
      pix(g, vrij, x, y, kop);
      v.px = x; v.py = y;
    }
  }

  // Bliksem: een zigzag van boven naar beneden, twee keer kort aan (zoals echt), dan weg.
  template <class G>
  void bliksem(G *g, VrijFn vrij, uint32_t nu) {
    if (!bliksemN && (int32_t)(nu - bliksemVolgende) >= 0) {
      // links of rechts van de klok, daar is het scherm meestal leeg
      int16_t x = (WA_RND() % 2) ? 3 + WA_RND() % 12 : 113 + WA_RND() % 12, y = 0;
      int16_t eind = 20 + WA_RND() % 16;
      bliksemN = 0;
      while (y <= eind && bliksemN < 40) {
        bx[bliksemN] = x; by[bliksemN] = y; bliksemN++;
        y++;
        if (y % 3 == 0) x += (WA_RND() % 2) ? 1 : -1;
        if (y % 7 == 0 && bliksemN < 39) { x += (WA_RND() % 2) ? 2 : -2; }
      }
      bliksemStart = nu;
      bliksemFase = 0;
    }
    if (!bliksemN) return;
    uint32_t t = nu - bliksemStart;
    uint8_t fase = t < 90 ? 1 : t < 170 ? 2 : t < 260 ? 3 : 4;  // aan, uit, aan, klaar
    if (fase == bliksemFase) return;
    bliksemFase = fase;
    uint16_t k = (fase == 1 || fase == 3) ? g->color565(255, 255, 190) : 0;
    for (int i = 0; i < bliksemN; i++) pix(g, vrij, bx[i], by[i], k);
    if (fase == 4) { bliksemN = 0; bliksemVolgende = nu + 3000 + WA_RND() % 7000; }
  }

  // Glinsters (zon) of twinkelende sterren: elk puntje gloeit langzaam op en weer uit.
  template <class G>
  void glinster(G *g, VrijFn vrij, uint32_t nu, bool sterren) {
    int n = aantal();
    for (int i = 0; i < n; i++) {
      Deeltje &q = d[i];
      uint32_t t = nu - q.t0;
      if (t >= q.duur) {  // klaar: uit en ergens anders opnieuw
        teken1(g, vrij, q, 0, sterren);
        if (!sterren) plekVrij(q, vrij, 62);
        q.t0 = nu; q.duur = (sterren ? 2200 + WA_RND() % 3000 : 1400 + WA_RND() % 1600);
        q.niveau = 255;
        t = 0;
      }
      float f = sinf(3.14159f * t / q.duur);  // 0 -> 1 -> 0
      uint8_t niveau = sterren ? (uint8_t)(1 + f * 4.0f) : (uint8_t)(f * 5.0f);  // sterren nooit helemaal uit
      if (niveau > 5) niveau = 5;
      if (niveau == q.niveau && q.px > -100) continue;
      if (!sterren && q.px > -100 && niveau < q.niveau) teken1(g, vrij, q, 0, sterren);  // eerst weg (kruisje wordt kleiner); een ster niet, die zou even uit flitsen
      q.niveau = niveau;
      teken1(g, vrij, q, niveau, sterren);
      q.px = (int16_t)q.x; q.py = (int16_t)q.y;
    }
  }
  template <class G>
  void teken1(G *g, VrijFn vrij, Deeltje &q, uint8_t niveau, bool sterren) {
    int16_t x = (int16_t)q.x, y = (int16_t)q.y;
    if (!niveau) {
      pix(g, vrij, x, y, 0);
      pix(g, vrij, x - 1, y, 0); pix(g, vrij, x + 1, y, 0); pix(g, vrij, x, y - 1, 0); pix(g, vrij, x, y + 1, 0);
      return;
    }
    uint8_t s = 40 + niveau * 43;  // 83..255
    uint16_t k = sterren ? g->color565(s * 220 / 255, s * 220 / 255, s) : g->color565(s, s * 190 / 255, s * 40 / 255);
    pix(g, vrij, x, y, k);
    if (niveau >= 5 && !sterren) {  // op het felst een klein kruisje
      uint16_t h = g->color565(150, 110, 20);
      pix(g, vrij, x - 1, y, h); pix(g, vrij, x + 1, y, h); pix(g, vrij, x, y - 1, h); pix(g, vrij, x, y + 1, h);
    }
  }

  // Vallende ster: elke 15 tot 40 seconden schiet er een schuin naar beneden over het scherm.
  template <class G>
  void vallendeSter(G *g, VrijFn vrij, uint32_t nu, float dt) {
    if (!schietAan) {
      if ((int32_t)(nu - schietVolgende) < 0) return;
      schietAan = true;
      sx = 8 + WA_RND() % 70; sy = WA_RND() % 8;
      schietN = 0;
    }
    for (int i = 0; i < schietN; i++) pix(g, vrij, schietPx[i], schietPy[i], 0);
    schietN = 0;
    sx += 70.0f * dt; sy += 28.0f * dt;
    if (sx > 130 || sy > 40) { schietAan = false; schietVolgende = nu + 15000 + WA_RND() % 25000; return; }
    for (int i = 0; i < 5; i++) {
      int16_t x = (int16_t)(sx - i * 2.5f), y = (int16_t)(sy - i * 1.0f);
      uint8_t s = 255 - i * 45;
      pix(g, vrij, x, y, g->color565(s, s, s));
      schietPx[schietN] = x; schietPy[schietN] = y; schietN++;
    }
  }

  static bool inWolk(const Wolk &q, int x, int y) {
    int r = y - q.y, c = x - q.px;
    if (r < 0 || r > 4 || c < 0 || c >= (int)strlen(WA_WOLK[q.vorm][r])) return false;
    return WA_WOLK[q.vorm][r][c] == 'W';
  }
  template <class G>
  void wolkTeken(G *g, VrijFn vrij, const Wolk &q, int16_t x, uint16_t k) {
    for (int r = 0; r < 5; r++)
      for (int c = 0; WA_WOLK[q.vorm][r][c]; c++)
        if (WA_WOLK[q.vorm][r][c] == 'W') pix(g, vrij, x + c, q.y + r, k);
  }
  template <class G>
  void wolken(G *g, VrijFn vrij, float dt, bool opnieuw) {
    int n = aantal();
    bool bewogen = opnieuw;
    for (int i = 0; i < n; i++) {
      w[i].x += w[i].v * dt;
      if (w[i].x > 128) { w[i].x = -14; w[i].y = 2 + (WA_RND() % 50); }
      if ((int16_t)floorf(w[i].x) != w[i].px) bewogen = true;
    }
    if (!bewogen) return;
    uint16_t k = nacht ? g->color565(80, 80, 100) : g->color565(150, 150, 170);
    // alleen wissen wat straks geen wolk meer is, anders knippert hij bij elke stap (5.80)
    Wolk oud[4];
    for (int i = 0; i < n; i++) { oud[i] = w[i]; w[i].px = (int16_t)floorf(w[i].x); }
    for (int i = 0; i < n; i++) {
      if (oud[i].px <= -1000) continue;
      for (int r = 0; r < 5; r++)
        for (int c = 0; WA_WOLK[oud[i].vorm][r][c]; c++) {
          if (WA_WOLK[oud[i].vorm][r][c] != 'W') continue;
          int16_t x = oud[i].px + c, y = oud[i].y + r;
          bool blijft = false;
          for (int j = 0; j < n && !blijft; j++) blijft = inWolk(w[j], x, y);
          if (!blijft) pix(g, vrij, x, y, 0);
        }
    }
    for (int i = 0; i < n; i++) wolkTeken(g, vrij, w[i], w[i].px, k);
  }

  // Mist: vijf grijze slierten die heel langzaam om en om naar links en rechts schuiven.
  template <class G>
  void mist(G *g, VrijFn vrij, uint32_t nu, bool opnieuw) {
    int16_t x = (int16_t)((nu / 400) % 160);
    if (x == mistX && !opnieuw) return;
    mistX = x;
    uint16_t k = g->color565(95, 95, 110);
    for (int b = 0; b < 5; b++) {
      int16_t y = 6 + b * 12;
      for (int16_t c = 0; c < 128; c++) {
        int16_t p = (b % 2) ? (c + x) % 160 : (c - x + 160) % 160;
        bool aan = mistPatroon[b][p / 8] & (1 << (p % 8));
        pix(g, vrij, c, y, aan ? k : 0);
      }
    }
  }
};
