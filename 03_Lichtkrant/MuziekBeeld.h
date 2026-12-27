// MuziekBeeld.h - hoe Spotify op het scherm staat (versie 5.57): een draaiende plaat, de albumhoes, of een blok onder de klok.
// Alleen tekenwerk, geen Arduino: te bekijken en te testen op de computer (extra-test/muziekbeeld.cpp maakt er plaatjes van).
// Alles wat beweegt, tekent alleen de puntjes die veranderen: dat kost geen tweede beeld in het werkgeheugen en het knippert niet.
#pragma once
#include <initializer_list>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "Geheugen.h"

typedef uint8_t (*LetterKolom)(char c, uint8_t kolom);  // kolom 0-4 van een letter van 5x7; onderste bit = bovenste rij

#define MB_X 67   // het rechter deel (naast de plaat of de hoes): 61 puntjes breed, 10 letters
#define MB_B 61
#define MB_LETTERS 10

// ---------- één regel tekst: past hij, dan staat hij stil; anders wacht hij even en loopt dan langs
template <class S> class LoopRegel {
 public:
  // Het vak moet leeg (zwart) zijn. opnieuw = andere tekst: weer vooraan beginnen.
  void zet(const char *t, int16_t x, int16_t b, int16_t y, uint16_t kleur, uint32_t nu, bool opnieuw) {
    t_ = t; x_ = x; b_ = b > MAX_B ? MAX_B : b; y_ = y; k_ = kleur;
    if (opnieuw) start_ = nu;
    memset(kol_, 0, sizeof(kol_));
    plek_ = -1;
  }
  void wissel(const char *t) { t_ = t; plek_ = -1; }  // andere tekst op dezelfde plek, zonder eerst te wissen
  void uit() { t_ = nullptr; }
  void stap(S *s, LetterKolom f, uint32_t nu) {
    if (!t_) return;
    int n = (int)strlen(t_), w = n * 6 - 1, rond = w + GAT;
    int plek = 0;
    if (w > b_) {
      uint32_t t = (nu - start_) % (WACHT + (uint32_t)rond * MS);
      if (t > WACHT) plek = (int)((t - WACHT) / MS);
    }
    if (plek == plek_) return;
    plek_ = plek;
    for (int x = 0; x < b_; x++) {
      int p = x + plek;
      if (w > b_ && p >= rond) p -= rond;
      uint8_t k = p < w && p % 6 < 5 ? f(t_[p / 6], p % 6) & 0x7F : 0, v = k ^ kol_[x];
      if (!v) continue;
      for (int r = 0; r < 7; r++) if (v >> r & 1) s->drawPixel(x_ + x, y_ + r, (k >> r & 1) ? k_ : 0);
      kol_[x] = k;
    }
  }

 private:
  static const int MAX_B = 124, GAT = 24;
  static const uint32_t WACHT = 2000, MS = 40;
  const char *t_ = nullptr;
  int16_t x_ = 0, b_ = 0, y_ = 0;
  int plek_ = -1;
  uint16_t k_ = 0;
  uint32_t start_ = 0;
  uint8_t kol_[MAX_B];
};

// ---------- woorden verdelen over regels van hooguit 10 letters. Geeft het aantal regels, of 0 als het niet past.
struct MbRegels { uint8_t begin[6], lengte[6]; };
inline int mbBreek(const char *s, int lang, int max, MbRegels &r) {
  int n = 0, i = 0;
  if (lang > 250) return 0;
  while (i < lang) {
    while (i < lang && s[i] == ' ') i++;
    if (i >= lang) break;
    int b = i;
    while (i < lang && s[i] != ' ') i++;
    int l = i - b;
    if (l > MB_LETTERS) return 0;
    if (n && i - r.begin[n - 1] <= MB_LETTERS) { r.lengte[n - 1] = i - r.begin[n - 1]; continue; }
    if (n == max) return 0;
    r.begin[n] = b;
    r.lengte[n++] = l;
  }
  return n;
}
// "Nummer - Remastered 2011" en "Nummer (feat. Iemand)": het stuk dat eraf mag als de titel niet past. 0 = niets.
inline int mbKortTot(const char *s) {
  int beste = 0;
  for (const char *k : {" - ", " (", " ["}) {
    const char *p = strstr(s, k);
    if (p && p > s && (!beste || p - s < beste)) beste = (int)(p - s);
  }
  return beste;
}

template <class S> void mbLetters(S *s, LetterKolom f, int16_t x, int16_t y, const char *t, int n, uint16_t kleur) {
  for (int i = 0; i < n; i++)
    for (int c = 0; c < 5; c++) {
      uint8_t k = f(t[i], c);
      for (int r = 0; r < 7; r++) if (k >> r & 1) s->drawPixel(x + i * 6 + c, y + r, kleur);
    }
}
// Het teken van Spotify, 13x13: groene schijf met drie bogen. In het echt hangen die bogen scheef; op zo weinig puntjes leek dat een foutje,
// dus hier staan ze recht (op Yents verzoek). De bogen blijven los van elkaar en van de rand, en de rand loopt zacht uit: 1 en 2 zijn
// puntjes die maar voor een deel in de cirkel vallen en dus zwakker branden. Zo oogt hij rond in plaats van hoekig.
template <class S> void mbLogo(S *s, int16_t x, int16_t y, uint16_t kleur) {
  static const char RIJ[13][14] = {
    "   1233321   ",
    "  233333332  ",
    " 23333333332 ",
    "133       331",
    "23 3333333 32",
    "3333333333333",
    "3333     3333",
    "333 33333 333",
    "2333333333332",
    "13333   33331",
    " 233 333 332 ",
    "  233333332  ",
    "   1233321   ",
  };
  int r = kleur >> 11, g = kleur >> 5 & 63, b = kleur & 31;
  uint16_t k[3] = {(uint16_t)((r / 2) << 11 | (g / 2) << 5 | b / 2), (uint16_t)((r * 4 / 5) << 11 | (g * 4 / 5) << 5 | b * 4 / 5), kleur};
  for (int j = 0; j < 13; j++) for (int i = 0; i < 13; i++) if (RIJ[j][i] != ' ') s->drawPixel(x + i, y + j, k[RIJ[j][i] - '1']);
}
// Kleine cijfers van 3x5 voor de tijden bij de balk
template <class S> int16_t mbTijd(S *s, int16_t x, int16_t y, uint32_t sec, uint16_t kleur, bool rechts) {  // rechts: x = de laatste kolom
  static const uint16_t CIJFER[10] = {0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF};
  char t[12];
  if (sec >= 3600) snprintf(t, sizeof(t), "%u:%02u:%02u", (unsigned)(sec / 3600 % 100), (unsigned)(sec / 60 % 60), (unsigned)(sec % 60));
  else snprintf(t, sizeof(t), "%u:%02u", (unsigned)(sec / 60), (unsigned)(sec % 60));
  int b = -1;
  for (char *p = t; *p; p++) b += *p == ':' ? 2 : 4;
  if (rechts) x -= b - 1;
  for (char *p = t; *p; p++) {
    if (*p == ':') { s->drawPixel(x, y + 1, kleur); s->drawPixel(x, y + 3, kleur); x += 2; continue; }
    uint16_t c = CIJFER[*p - '0'];
    for (int i = 0; i < 15; i++) if (c >> (14 - i) & 1) s->drawPixel(x + i % 3, y + i / 3, kleur);
    x += 4;
  }
  return b;
}
// Voortgangsbalk; vorig = hoeveel er al vol was (-1 = alles tekenen)
template <class S> void mbBalk(S *s, int16_t x, int16_t y, int16_t b, int16_t h, uint32_t plek, uint32_t duur, uint16_t vol, uint16_t leeg, int16_t &vorig) {
  int16_t w = !duur ? 0 : plek >= duur ? b : (int16_t)((uint64_t)plek * b / duur);
  if (w == vorig) return;
  for (int16_t i = 0; i < b; i++)
    if (vorig < 0 || (i < w) != (i < vorig)) for (int16_t r = 0; r < h; r++) s->drawPixel(x + i, y + r, i < w ? vol : leeg);
  vorig = w;
}

// ---------- albumhoes van 64x64
// De panelen maken met 5 bits maar 32 standen per kleur, en in het donker liggen die ver uit elkaar: een donkere hoes werd daar vlekkerig
// van. Daarom wisselen buurpuntjes af tussen twee standen (dithering); van een afstand mengt dat tot de goede kleur.
class HoesKleur {
 public:
  HoesKleur() {
    int vorige = -1;
    for (int i = 0; i < 32; i++) stand_[i] = 0;
    for (int v = 0; v < 256; v++) licht_[v] = (uint8_t)(helder(v) * 8.0f + 0.5f);
    for (int i = 0; i < 32; i++) {  // welke waarde (0-31) hoort bij welke stand van het paneel
      int n = (int)(helder(i * 8) + 0.5f);
      for (int k = vorige + 1; k <= n && k < 32; k++) stand_[k] = k == n ? i : (vorige >= 0 ? stand_[vorige] : 0);
      if (n > vorige) vorige = n;
    }
    for (int k = vorige + 1; k < 32; k++) stand_[k] = 31;
  }
  uint16_t kleur(uint8_t r, uint8_t g, uint8_t b, int x, int y) const {
    static const uint8_t BAYER[16] = {0, 4, 1, 5, 6, 2, 7, 3, 1, 5, 0, 4, 7, 3, 6, 2};
    uint8_t d = BAYER[(y & 3) * 4 + (x & 3)];
    int hi = r > g ? (r > b ? r : b) : (g > b ? g : b), lo = r < g ? (r < b ? r : b) : (g < b ? g : b);
    if (hi - lo <= 12) r = b = g;  // (bijna) grijs: geen losse gekleurde puntjes
    return (uint16_t)een(r, d) << 11 | (uint16_t)een(g, d) << 6 | een(b, d);
  }

 private:
  uint8_t licht_[256], stand_[32];
  static float helder(int v) {  // zo rekent de schermbibliotheek een kleur om naar licht (CIE 1931)
    float l = v / 255.0f * 100.0f;
    if (l <= 8) return l / 902.3f * 31;
    float t = (l + 16) / 116;
    return t * t * t * 31;
  }
  uint8_t een(uint8_t v, uint8_t d) const {
    if (licht_[v] < 4) return 0;  // bijna zwart blijft zwart
    int n = (licht_[v] + d) / 8;
    return stand_[n > 31 ? 31 : n];
  }
};
template <class S> void mbHoes(S *s, const uint32_t *hoes) {  // hoes = 64x64 kleuren in het woordgeheugen; nullptr = er is geen hoes
  if (hoes) {
    for (int y = 0; y < 64; y++)
      for (int x = 0; x < 64; x += 2) {
        uint32_t w = *(const volatile uint32_t *)(hoes + (y * 64 + x) / 2);
        if (w & 0xFFFF) s->drawPixel(x, y, w & 0xFFFF);
        if (w >> 16) s->drawPixel(x + 1, y, w >> 16);
      }
    return;
  }
  uint16_t rand = s->color565(88, 88, 88), noot = s->color565(30, 215, 96);
  for (int i = 0; i < 64; i++) for (int q = 0; q < 4; q++) {
    int x = q < 2 ? i : (q == 2 ? 0 : 63), y = q < 2 ? (q ? 63 : 0) : i;
    s->drawPixel(x, y, rand);
  }
  for (int x = 24; x < 44; x++) for (int y = 14 - (x - 24) / 5; y < 20 - (x - 24) / 5; y++) s->drawPixel(x, y + 2, noot);  // balk van de noot
  for (int y = 16; y < 48; y++) for (int x = 0; x < 3; x++) { if (y < 46) s->drawPixel(24 + x, y, noot); if (y < 42) s->drawPixel(41 + x, y - 2, noot); }
  for (int y = -4; y <= 4; y++) for (int x = -5; x <= 5; x++)
    if (x * x * 16 + y * y * 25 <= 360) { s->drawPixel(21 + x, 46 + y, noot); s->drawPixel(38 + x, 40 + y, noot); }
}
// De kleur die het meest opvalt op de hoes: voor het etiket van de plaat en de naam van de artiest
inline void mbOpvallend(const uint32_t *hoes, uint8_t &r, uint8_t &g, uint8_t &b) {
  uint64_t sr = 0, sg = 0, sb = 0, n = 0;
  for (int i = 0; i < 64 * 64; i++) {
    uint16_t k = woordLees16(hoes, i);
    int kr = k >> 11, kg = k >> 6 & 31, kb = k & 31;
    int hi = kr > kg ? (kr > kb ? kr : kb) : (kg > kb ? kg : kb), lo = kr < kg ? (kr < kb ? kr : kb) : (kg < kb ? kg : kb);
    uint32_t w = (uint32_t)(hi - lo) * (hi - lo);  // felle kleuren tellen het zwaarst
    if (hi < 6) continue;
    sr += (uint64_t)w * kr; sg += (uint64_t)w * kg; sb += (uint64_t)w * kb; n += w;
  }
  if (n < 4096ull * 12) { r = g = b = 200; return; }  // zwart-wit
  float fr = (float)sr / n, fg = (float)sg / n, fb = (float)sb / n, m = fr > fg ? (fr > fb ? fr : fb) : (fg > fb ? fg : fb);
  auto op = [&](float v) { float x = v / m * 255; return (uint8_t)(x < 40 ? 40 : x); };
  r = op(fr); g = op(fg); b = op(fb);
}

// ---------- draaiende plaat (64x64, links op het scherm)
class Plaat {
 public:
  void maat(uint32_t *vorig) { v_ = vorig; }  // 2 kB in het woordgeheugen: wat er nu staat, 4 bits per puntje; nullptr = de plaat staat stil
  template <class S> void kleuren(S *s, uint8_t r, uint8_t g, uint8_t b) {  // kleur van het etiket
    static const uint8_t VAST[][3] = {{0, 0, 0}, {72, 72, 76}, {0, 0, 0}, {104, 104, 112}, {152, 152, 164}, {120, 120, 128}};
    for (int i = 0; i < 6; i++) p_[i] = s->color565(VAST[i][0], VAST[i][1], VAST[i][2]);
    p_[ETIKET] = s->color565(r, g, b);
    p_[ETIKET2] = s->color565(r / 2 + 20, g / 2 + 20, b / 2 + 20);
    p_[INKT] = s->color565(0, 0, 0);
    p_[GAT] = s->color565(255, 255, 255);
    p_[ARM] = s->color565(208, 208, 216);
    p_[KOP] = s->color565(255, 255, 255);
    p_[VOET] = s->color565(136, 136, 144);
  }
  // hoek: 0-65535 = een rondje; ver: hoe ver het nummer is (0 = begin, 1000 = eind)
  template <class S> void teken(S *s, uint16_t hoek, int ver, bool alles) {
    if (!alles && !v_) return;
    if (alles || ver != ver_) { ver_ = ver; arm(ver); }
    float a = hoek * (float)(2 * M_PI / 65536);
    int32_t c = (int32_t)(cosf(a) * 1024), n = (int32_t)(sinf(a) * 1024);
    for (int y = 0; y < 64; y++) {
      int32_t dy = 2 * y - 63;
      int32_t u = -63 * c + dy * n, w = 63 * n + dy * c;  // het puntje in de gedraaide plaat, in stappen van 1/2048
      for (int blok = 0; blok < 8; blok++) {
        volatile uint32_t *vw = v_ ? (volatile uint32_t *)v_ + y * 8 + blok : nullptr;
        uint32_t oud = vw && !alles ? *vw : 0, nieuw = 0;
        for (int i = 0; i < 8; i++, u += 2 * c, w -= 2 * n) {
          int x = blok * 8 + i;
          uint8_t k = x >= ax0_[y] && x <= ax1_[y] ? ak_[y] : punt(2 * x - 63, dy, u, w);
          nieuw |= (uint32_t)k << (i * 4);
          if (alles ? p_[k] != 0 : k != (oud >> (i * 4) & 15)) s->drawPixel(x, y, p_[k]);
        }
        if (vw && nieuw != oud) *vw = nieuw;
      }
    }
  }
  static uint16_t hoekOp(uint32_t ms) { return (uint16_t)((uint64_t)ms * 65536 / 1800); }  // 33 1/3 toeren: een rondje in 1,8 seconde

 private:
  enum { NIETS, VINYL, GROEF, GLANS, GLANS2, RAND, ETIKET, ETIKET2, INKT, GAT, ARM, KOP, VOET };
  uint32_t *v_ = nullptr;
  uint16_t p_[16] = {};
  int ver_ = -1;
  uint8_t ax0_[64], ax1_[64], ak_[64];  // per rij: waar de arm loopt

  static uint8_t punt(int32_t dx, int32_t dy, int32_t u, int32_t w) {  // dx, dy in halve puntjes vanaf het midden
    int32_t r2 = dx * dx + dy * dy;
    if (r2 > 63 * 63) return NIETS;
    if (r2 > 61 * 61) return RAND;
    if (r2 >= 22 * 22) {
      int32_t lu = u < 0 ? -u : u, lw = w < 0 ? -w : w;
      bool stil = (r2 >= 30 * 30 && r2 < 32 * 32) || (r2 >= 45 * 45 && r2 < 47 * 47);  // de stille stukjes tussen de nummers
      if (stil) return lw * 5 < lu ? VINYL : GROEF;
      if (lw * 9 < lu) return GLANS2;
      if (lw * 3 < lu) return GLANS;
      return VINYL;
    }
    if (r2 < 3 * 3) return GAT;
    if (r2 >= 20 * 20) return INKT;
    // etiket: twee helften, met streepjes als tekst erop
    int32_t pu = u >> 10, pw = w >> 10;  // terug naar halve puntjes
    if (pw > 0) return ETIKET;
    if (pw <= -7 && pw > -10 && pu > -11 && pu < 11) return INKT;
    return ETIKET2;
  }
  void lijn(float x0, float y0, float x1, float y1, float half, uint8_t k) {
    int a = (int)ceilf(y0), b = (int)floorf(y1);
    for (int y = a < 0 ? 0 : a; y <= b && y < 64; y++) {
      float x = x0 + (x1 - x0) * (y - y0) / (y1 - y0);
      int l = (int)floorf(x - half + 0.5f), r = (int)floorf(x + half + 0.5f) - 1;
      ax0_[y] = l < 0 ? 0 : l;
      ax1_[y] = r > 63 ? 63 : r;
      ak_[y] = k;
    }
  }
  // De arm draait om een vast punt rechtsboven; de naald zakt met het nummer van de rand naar het etiket.
  void arm(int ver) {
    for (int y = 0; y < 64; y++) { ax0_[y] = 255; ax1_[y] = 0; ak_[y] = 0; }
    const float X = 59.5f, Y = 4, L = 36, MX = 31.5f, MY = 31.5f;
    float D = sqrtf((X - MX) * (X - MX) + (Y - MY) * (Y - MY)), r = 28.0f - 15.0f * (ver < 0 ? 0 : ver > 1000 ? 1000 : ver) / 1000;
    float bij = acosf((D * D + L * L - r * r) / (2 * D * L)), naar = atan2f(X - MX, MY - Y) - bij;  // hoek met recht naar beneden
    float nx = X - sinf(naar) * L, ny = Y + cosf(naar) * L;
    lijn(X, Y, nx, ny, 1.0f, ARM);
    float hx = nx - sinf(naar + 0.35f) * 5, hy = ny + cosf(naar + 0.35f) * 5;
    lijn(nx, ny, hx, hy, 1.5f, KOP);
    lijn(X, 1, X, 7, 2.5f, VOET);
    ax0_[0] = 58; ax1_[0] = 60; ak_[0] = VOET;
    ax0_[8] = 58; ax1_[8] = 60; ak_[8] = VOET;
  }
};

// ---------- het hele beeld
enum { MB_KLOK, MB_PLAAT, MB_HOES };  // zo staat de keuze ook in de instellingen (mst)
struct MbStand {
  const char *titel, *artiest, *klok;  // al in hoofdletters
  uint32_t plek, duur;                 // in milliseconden
  const uint32_t *hoes;                // nullptr = geen
  uint8_t r, g, b;                     // de opvallende kleur van de hoes
};
template <class S> class MuziekBeeld {
 public:
  Plaat plaat;
  // Het scherm (of het blok) is net zwart gemaakt: alles tekenen. nieuw = een ander nummer, dus lopende tekst weer vooraan.
  void begin(S *s, LetterKolom f, int stijl, const MbStand &m, uint32_t nu, bool nieuw) {
    stijl_ = stijl;
    balk_ = -1;
    sec_ = 0xFFFFFFFF;
    if (stijl == MB_HOES) mbHoes(s, m.hoes);
    else {
      plaat.kleuren(s, m.r, m.g, m.b);
      plaat.teken(s, Plaat::hoekOp(nu), ver(m), true);
    }
    mbLogo(s, MB_X, 0, s->color565(30, 215, 96));
    klok_.zet(m.klok, 99, 29, 3, s->color565(150, 150, 150), nu, true);
    int rij = stijl == MB_HOES ? 8 : 9, y1 = stijl == MB_HOES ? 54 : 63;
    MbRegels rt, ra;
    int la = strlen(m.artiest), lt = strlen(m.titel);
    // samen hooguit 5 regels. Past de titel niet in 2 regels, dan mag "- Remastered 2011" of "(feat. Iemand)" eraf.
    int nt = mbBreek(m.titel, lt, 2, rt);
    if (!nt) nt = mbBreek(m.titel, mbKortTot(m.titel), 4, rt);
    if (!nt) nt = mbBreek(m.titel, lt, 4, rt);
    int hoogT = nt ? nt : 1, na = mbBreek(m.artiest, la, 5 - hoogT < 3 ? 5 - hoogT : 3, ra), hoogA = na ? na : la ? 1 : 0;
    int ruim = !hoogA ? 0 : hoogT + hoogA > 4 && stijl == MB_HOES ? 1 : 4, hoog = (hoogT + hoogA) * rij - (rij - 7) + ruim;
    int y = 14 + (y1 - 14 - hoog) / 2;  // boven rij 14 staan het teken en de klok
    uint16_t kt = s->color565(255, 255, 255), ka = s->color565(licht(m.r), licht(m.g), licht(m.b));
    if (nt) { titel_.uit(); for (int i = 0; i < nt; i++) mbLetters(s, f, MB_X, y + i * rij, m.titel + rt.begin[i], rt.lengte[i], kt); }
    else titel_.zet(m.titel, MB_X, MB_B, y, kt, nu, nieuw);
    y += hoogT * rij + ruim;
    if (na || !la) { artiest_.uit(); for (int i = 0; i < na; i++) mbLetters(s, f, MB_X, y + i * rij, m.artiest + ra.begin[i], ra.lengte[i], ka); }
    else artiest_.zet(m.artiest, MB_X, MB_B, y, ka, nu, nieuw);
    stap(s, f, m, nu);
  }
  void klok(const char *t) { klok_.wissel(t); }  // de minuut is om
  void stap(S *s, LetterKolom f, const MbStand &m, uint32_t nu) {  // elke ronde
    klok_.stap(s, f, nu);
    titel_.stap(s, f, nu);
    artiest_.stap(s, f, nu);
    if (stijl_ == MB_PLAAT) { plaat.teken(s, Plaat::hoekOp(nu), ver(m), false); return; }
    if (!m.duur) return;
    uint32_t plek = m.plek < m.duur ? m.plek : m.duur;
    mbBalk(s, MB_X, 55, MB_B, 2, plek, m.duur, s->color565(30, 215, 96), s->color565(72, 72, 72), balk_);
    if (plek / 1000 != sec_) {
      sec_ = plek / 1000;
      for (int x = MB_X; x < 128; x++) for (int y = 59; y < 64; y++) s->drawPixel(x, y, 0);
      uint16_t k = s->color565(176, 176, 176);
      mbTijd(s, MB_X, 59, sec_, k, false);
      mbTijd(s, 127, 59, m.duur / 1000, k, true);
    }
  }
  // Het blok onder de klok: teken, titel, artiest en balk; samen 23 rijen vanaf y. inPlaats = iets dringends op de regel van de artiest.
  struct Kleuren { uint16_t logo, titel, artiest, vol, leeg; };
  void beginBlok(S *s, LetterKolom f, const MbStand &m, int16_t y, const Kleuren &k, const char *inPlaats, uint16_t kInPlaats, uint32_t nu, bool nieuw) {
    stijl_ = MB_KLOK;
    balk_ = -1;
    y_ = y;
    k_ = k;
    mbLogo(s, 2, y + 2, k.logo);
    titel_.zet(m.titel, 18, 110, y, k.titel, nu, nieuw);
    if (inPlaats) artiest_.zet(inPlaats, 18, 110, y + 10, kInPlaats, nu, true);
    else artiest_.zet(m.artiest, 18, 110, y + 10, k.artiest, nu, nieuw || anders_);
    anders_ = inPlaats != nullptr;
    stapBlok(s, f, m, nu);
  }
  void stapBlok(S *s, LetterKolom f, const MbStand &m, uint32_t nu) {
    titel_.stap(s, f, nu);
    artiest_.stap(s, f, nu);
    if (m.duur) mbBalk(s, 2, y_ + 20, 124, 2, m.plek, m.duur, k_.vol, k_.leeg, balk_);
  }

 private:
  static uint8_t licht(uint8_t v) { return v + (255 - v) * 2 / 5; }
  static int ver(const MbStand &m) { return m.duur ? (int)((uint64_t)(m.plek < m.duur ? m.plek : m.duur) * 1000 / m.duur) : 0; }
  LoopRegel<S> titel_, artiest_, klok_;
  Kleuren k_ = {};
  int stijl_ = MB_KLOK;
  int16_t y_ = 0, balk_ = -1;
  uint32_t sec_ = 0;
  bool anders_ = false;
};
