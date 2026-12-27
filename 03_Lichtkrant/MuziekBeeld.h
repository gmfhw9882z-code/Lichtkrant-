// MuziekBeeld.h - hoe Spotify op het scherm staat (versie 5.57, uitgebreid in 5.59): een draaiende plaat, de albumhoes, of een blok onder de klok.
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
  // opnieuw = andere tekst: weer vooraan beginnen. leeg = het vak is net zwart gemaakt; anders staat dezelfde regel er al (andere kleur).
  void zet(const char *t, int16_t x, int16_t b, int16_t y, uint16_t kleur, uint32_t nu, bool opnieuw, bool leeg = true) {
    t_ = t; x_ = x; b_ = b > MAX_B ? MAX_B : b; y_ = y; k_ = kleur;
    if (opnieuw) start_ = nu;
    if (leeg) memset(kol_, 0, sizeof(kol_));
    alles_ = true;
    plek_ = -1;
  }
  void wissel(const char *t) { t_ = t; plek_ = -1; }  // andere tekst op dezelfde plek, zonder eerst te wissen
  void uit() { t_ = nullptr; }
  void kleur(uint16_t k) { if (k != k_) { k_ = k; alles_ = true; plek_ = -1; } }  // zelfde tekst, andere kleur (5.61)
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
      uint8_t k = p < w && p % 6 < 5 ? f(t_[p / 6], p % 6) & 0x7F : 0, v = alles_ ? k | kol_[x] : k ^ kol_[x];
      if (!v) continue;
      for (int r = 0; r < 7; r++) if (v >> r & 1) s->drawPixel(x_ + x, y_ + r, (k >> r & 1) ? k_ : 0);
      kol_[x] = k;
    }
    alles_ = false;
  }

 private:
  static const int MAX_B = 124, GAT = 24;
  static const uint32_t WACHT = 2000, MS = 40;
  const char *t_ = nullptr;
  int16_t x_ = 0, b_ = 0, y_ = 0;
  int plek_ = -1;
  bool alles_ = false;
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
// Op pauze staan er twee streepjes in de schijf in plaats van de bogen (5.59).
template <class S> void mbLogo(S *s, int16_t x, int16_t y, uint16_t kleur, bool pauze = false) {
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
  for (int j = 0; j < 13; j++) for (int i = 0; i < 13; i++) {
    char c = RIJ[j][i];
    if (pauze && i > 1 && i < 11 && j > 2 && j < 11) c = j < 10 && (i == 4 || i == 5 || i == 7 || i == 8) ? ' ' : '3';
    s->drawPixel(x + i, y + j, c == ' ' ? 0 : k[c - '1']);
  }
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
inline float mbLicht(int v) {  // zo rekent de schermbibliotheek een kleur om naar licht (CIE 1931), 0-31
  float l = v / 255.0f * 100.0f;
  if (l <= 8) return l / 902.3f * 31;
  float t = (l + 16) / 116;
  return t * t * t * 31;
}
class HoesKleur {
 public:
  HoesKleur() {
    int vorige = -1;
    for (int i = 0; i < 32; i++) stand_[i] = 0;
    dim(256);
    for (int i = 0; i < 32; i++) {  // welke waarde (0-31) hoort bij welke stand van het paneel
      int n = (int)(mbLicht(i * 8) + 0.5f);
      for (int k = vorige + 1; k <= n && k < 32; k++) stand_[k] = k == n ? i : (vorige >= 0 ? stand_[vorige] : 0);
      if (n > vorige) vorige = n;
    }
    for (int k = vorige + 1; k < 32; k++) stand_[k] = 31;
  }
  void dim(int deel) {  // 256 = gewoon, 128 = half zoveel licht (5.59). Dat gaat vóór het mengen van de puntjes, dus het beeld blijft heel
    for (int v = 0; v < 256; v++) licht_[v] = (uint8_t)(mbLicht(v) * 8.0f * deel / 256 + 0.5f);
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
  uint8_t een(uint8_t v, uint8_t d) const {
    if (licht_[v] < 4) return 0;  // bijna zwart blijft zwart
    int n = (licht_[v] + d) / 8;
    return stand_[n > 31 ? 31 : n];
  }
};
// Eerst de hele hoes meten, dan pas tekenen (5.59): hoeveel licht geeft hij, en welke kleur valt het meest op? Die kleur is voor het
// etiket van de plaat, de naam van de artiest en de balk.
class HoesMaat {
 public:
  void punt(uint8_t r, uint8_t g, uint8_t b) {
    licht_ += (uint32_t)(mbLicht(r) * 77 + mbLicht(g) * 150 + mbLicht(b) * 29);  // 0-7936
    aantal_++;
    int kr = r >> 3, kg = g >> 3, kb = b >> 3;
    int hi = kr > kg ? (kr > kb ? kr : kb) : (kg > kb ? kg : kb), lo = kr < kg ? (kr < kb ? kr : kb) : (kg < kb ? kg : kb);
    uint32_t w = (uint32_t)(hi - lo) * (hi - lo);  // felle kleuren tellen het zwaarst
    if (hi < 6 || (hi - lo) <= 1) return;
    sr_ += (uint64_t)w * kr; sg_ += (uint64_t)w * kg; sb_ += (uint64_t)w * kb; n_ += w;
  }
  int licht() const { return aantal_ ? (int)(licht_ / aantal_ * 100 / 7936) : 0; }  // 0 = zwart, 100 = helemaal wit
  // Zoveel licht mag hij houden (256 = alles). top = hoogste gemiddelde: overdag 50, 's avonds 20
  int deel(int top) const { int l = licht(); return l <= top || top < 1 ? 256 : 256 * top / l; }
  void opvallend(uint8_t &r, uint8_t &g, uint8_t &b) const {
    if (n_ < (uint64_t)aantal_ * 12 || !n_) { r = g = b = 200; return; }  // zwart-wit
    float fr = (float)sr_ / n_, fg = (float)sg_ / n_, fb = (float)sb_ / n_, m = fr > fg ? (fr > fb ? fr : fb) : (fg > fb ? fg : fb);
    auto op = [&](float v) { float x = v / m * 255; return (uint8_t)(x < 40 ? 40 : x); };
    r = op(fr); g = op(fg); b = op(fb);
  }

 private:
  uint64_t sr_ = 0, sg_ = 0, sb_ = 0, n_ = 0, licht_ = 0;
  uint32_t aantal_ = 0;
};
// Eén puntje van het plaatje dat er staat als er geen hoes is: een muzieknoot in een rand
template <class S> uint16_t mbNoot(S *s, int x, int y) {
  if (!x || !y || x == 63 || y == 63) return s->color565(88, 88, 88);
  bool aan = (x >= 24 && x < 44 && y >= 16 - (x - 24) / 5 && y < 22 - (x - 24) / 5)                                   // balk van de noot
          || (x >= 24 && x < 27 && y >= 16 && y < 46) || (x >= 41 && x < 44 && y >= 14 && y < 40);                     // stokken
  for (int i = 0; i < 2 && !aan; i++) {
    int dx = x - (i ? 38 : 21), dy = y - (i ? 40 : 46);
    aan = dy >= -4 && dy <= 4 && dx >= -5 && dx <= 5 && dx * dx * 16 + dy * dy * 25 <= 360;
  }
  return aan ? s->color565(30, 215, 96) : 0;
}
// De hoes (64x64 kleuren in het woordgeheugen; nullptr = er is geen). af = zoveel kolommen is hij naar links weggeschoven (0-64).
// leeg = het vak is al zwart: zwarte puntjes overslaan
template <class S> void mbHoes(S *s, const uint32_t *hoes, int af = 0, bool leeg = true) {
  for (int y = 0; y < 64; y++)
    for (int x = 0; x < 64; x++) {
      int bx = x + af;
      uint16_t k = bx > 63 ? 0 : hoes ? woordLees16(hoes, y * 64 + bx) : mbNoot(s, bx, y);
      if (k || !leeg) s->drawPixel(x, y, k);
    }
}

// ---------- draaiende plaat (64x64, links op het scherm)
class Plaat {
 public:
  void maat(uint32_t *vorig) { v_ = vorig; }  // 2 kB in het woordgeheugen: wat er nu staat, 4 bits per puntje; nullptr = de plaat staat stil
  bool draait() const { return v_ != nullptr; }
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
  // hoek: 0-65535 = een rondje; ver: hoe ver het nummer is (0 = begin, 1000 = eind); op: 0 = de arm hangt naast de plaat, 1000 = de naald
  // staat op het nummer; af: zoveel kolommen is de plaat naar links weggeschoven (0-64, de arm blijft staan)
  template <class S> void teken(S *s, uint16_t hoek, int ver, bool alles, int op = 1000, int af = 0) {
    if (ver != ver_ || op != op_) { ver_ = ver; op_ = op; arm(ver, op); }
    float a = hoek * (float)(2 * M_PI / 65536);
    int32_t c = (int32_t)(cosf(a) * 1024), n = (int32_t)(sinf(a) * 1024), x0 = 2 * af - 63;
    for (int y = 0; y < 64; y++) {
      int32_t dy = 2 * y - 63;
      int32_t u = x0 * c + dy * n, w = -x0 * n + dy * c;  // het puntje in de gedraaide plaat, in stappen van 1/2048
      for (int blok = 0; blok < 8; blok++) {
        volatile uint32_t *vw = v_ ? (volatile uint32_t *)v_ + y * 8 + blok : nullptr;
        uint32_t oud = vw && !alles ? *vw : 0, nieuw = 0;
        for (int i = 0; i < 8; i++, u += 2 * c, w -= 2 * n) {
          int x = blok * 8 + i;
          uint8_t k = x >= ax0_[y] && x <= ax1_[y] ? ak_[y] : punt(2 * x + x0, dy, u, w);
          nieuw |= (uint32_t)k << (i * 4);
          if (alles ? p_[k] != 0 : !vw || k != (oud >> (i * 4) & 15)) s->drawPixel(x, y, p_[k]);
        }
        if (vw && nieuw != oud) *vw = nieuw;
        else if (vw && alles) *vw = nieuw;
      }
    }
  }
  static uint16_t hoekOp(uint32_t ms) { return (uint16_t)((uint64_t)ms * 65536 / 1800); }  // 33 1/3 toeren: een rondje in 1,8 seconde

 private:
  enum { NIETS, VINYL, GROEF, GLANS, GLANS2, RAND, ETIKET, ETIKET2, INKT, GAT, ARM, KOP, VOET };
  uint32_t *v_ = nullptr;
  uint16_t p_[16] = {};
  int ver_ = -1, op_ = -1;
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
      ax0_[y] = l < 0 ? 0 : l > 63 ? 63 : l;
      ax1_[y] = r > 63 ? 63 : r < 0 ? 0 : r;
      ak_[y] = k;
    }
  }
  // De arm draait om een vast punt rechtsboven; de naald zakt met het nummer van de buitenrand helemaal tot aan het etiket.
  void arm(int ver, int op) {
    for (int y = 0; y < 64; y++) { ax0_[y] = 255; ax1_[y] = 0; ak_[y] = 0; }
    const float X = 59.5f, Y = 4, L = 36, MX = 31.5f, MY = 31.5f, NAAST = -0.06f;  // NAAST: de hoek waarin hij net naast de plaat hangt
    float D = sqrtf((X - MX) * (X - MX) + (Y - MY) * (Y - MY)), r = 29.5f - 17.0f * (ver < 0 ? 0 : ver > 1000 ? 1000 : ver) / 1000;
    float bij = acosf((D * D + L * L - r * r) / (2 * D * L)), naar = atan2f(X - MX, MY - Y) - bij;  // hoek met recht naar beneden
    naar = NAAST + (naar - NAAST) * (op < 0 ? 0 : op > 1000 ? 1000 : op) / 1000;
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
enum { MB_KLOK, MB_PLAAT, MB_HOES, MB_OM };  // zo staat de keuze ook in de instellingen (mst); MB_OM = om en om plaat en hoes (5.59)
struct MbStand {
  const char *titel, *artiest, *klok;  // al in hoofdletters
  uint32_t plek, duur;                 // in milliseconden
  const uint32_t *hoes;                // wat er in het geheugen voor de hoes staat (nullptr = niets)
  uint8_t r, g, b;                     // de opvallende kleur van de hoes
  bool past = true;                    // die hoes en die kleur horen bij dit nummer
  bool komt = false;                   // de hoes van dit nummer is nog onderweg
  bool pauze = false;
  bool metVolg = false;                // houd een regel vrij voor het volgende nummer (dan verspringt er niets als dat binnenkomt)
  const char *volgT = "", *volgA = "", *volgR = "";  // het volgende nummer: titel, artiest en samen op één regel
  uint16_t volgVersie = 0;
  bool klokMee = false;                // de kleine klok in de kleur van de hoes (5.61)
};
#define MB_HIERNA_MS 10000  // zo lang voor het eind staat het volgende nummer groot in beeld

template <class S> class MuziekBeeld {
 public:
  Plaat plaat;
  // Het scherm is net zwart gemaakt: alles tekenen. nieuw = een ander nummer, dus lopende tekst weer vooraan.
  void begin(S *s, LetterKolom f, int stijl, const MbStand &m, uint32_t nu, bool nieuw) {
    stijl_ = doel_ = stijl;
    vorig_ = nu;
    snel_ = m.pauze ? 0 : 1;
    arm_ = m.pauze || m.komt ? 0 : 1000;
    ver_ = ver(m);
    somL_ = 0;
    tik_ = NIETS;
    if (m.komt) { fase_ = WACHT; t_ = nu; }  // de hoes is onderweg: de titel staat er al, plaat of hoes schuift zo naar binnen
    else { fase_ = STAAT; echt_ = heeft(m); links(s, m, 0, true, true); }
    rechts(s, f, m, nu, nieuw, true);
    stap(s, f, m, nu);
  }
  // Een ander nummer (5.59): de tekst wisselt meteen, de oude plaat of hoes schuift weg en daarna komt de nieuwe binnen
  void wissel(S *s, LetterKolom f, int stijl, const MbStand &m, uint32_t nu) {
    doel_ = stijl;
    if (fase_ == STAAT || fase_ == IN) fase_ = UIT;
    if (fase_ != UIT || nu - t_ > SCHUIF_MS) t_ = nu;
    for (int y = 0; y < 64; y++) for (int x = MB_X; x < 128; x++) s->drawPixel(x, y, 0);
    rechts(s, f, m, nu, true, true);
    stap(s, f, m, nu);
  }
  bool weg() const { return fase_ == UIT; }  // de oude hoes schuift nu weg: zolang moet hij in het geheugen blijven
  void klok(const char *t) { if (!hierna_) klok_.wissel(t); }  // de minuut is om
  void stap(S *s, LetterKolom f, const MbStand &m, uint32_t nu) {  // elke ronde
    int dt = (int)(nu - vorig_);
    vorig_ = nu;
    if (dt < 0 || dt > 250) dt = 250;
    beweeg(s, f, m, nu, dt);
    bool hierna = straks(m);
    if (hierna != hierna_ || pauze_ != m.pauze) {  // de laatste seconden: het volgende nummer staat groot in beeld
      if (hierna != hierna_) for (int y = 0; y < 64; y++) for (int x = MB_X; x < 128; x++) s->drawPixel(x, y, 0);
      rechts(s, f, m, nu, hierna != hierna_, hierna != hierna_);
    }
    klok_.stap(s, f, nu);
    titel_.stap(s, f, nu);
    artiest_.stap(s, f, nu);
    if (m.metVolg && volg_ != m.volgVersie) volgend(s, m, nu, true);
    volgende_.stap(s, f, nu);
    if (doel_ != MB_HOES || !m.duur) return;
    uint32_t plek = m.plek < m.duur ? m.plek : m.duur;
    int yb = m.metVolg ? 47 : 55;
    mbBalk(s, MB_X, yb, MB_B, 2, plek, m.duur, kBalk_, s->color565(72, 72, 72), balk_);
    if (plek / 1000 != sec_) {
      sec_ = plek / 1000;
      for (int x = MB_X; x < 128; x++) for (int y = yb + 3; y < yb + 9; y++) s->drawPixel(x, y, 0);
      uint16_t k = s->color565(176, 176, 176);
      mbTijd(s, MB_X, yb + 4, sec_, k, false);
      mbTijd(s, 127, yb + 4, m.duur / 1000, k, true);
    }
  }
  // Het blok onder de klok: teken, titel, artiest en balk; samen 23 rijen vanaf y. inPlaats = iets anders op de regel van de artiest.
  struct Kleuren { uint16_t logo, titel, artiest, vol, leeg; };
  void beginBlok(S *s, LetterKolom f, const MbStand &m, int16_t y, const Kleuren &k, const char *inPlaats, uint16_t kInPlaats, uint32_t nu, bool nieuw) {
    fase_ = STAAT;
    balk_ = -1;
    y_ = y;
    k_ = k;
    mbLogo(s, 2, y + 2, k.logo, m.pauze);
    titel_.zet(m.titel, 18, 110, y, k.titel, nu, nieuw);
    if (inPlaats) artiest_.zet(inPlaats, 18, 110, y + 10, kInPlaats, nu, true);
    else artiest_.zet(m.artiest, 18, 110, y + 10, k.artiest, nu, nieuw || anders_);
    anders_ = inPlaats != nullptr;
    stapBlok(s, f, m, nu);
  }
  void artiestKleur(uint16_t k) { if (!anders_) artiest_.kleur(k); }  // de klok verkleurt en de artiest gaat mee (5.61)
  void balkKleur(uint16_t k) { if (k != k_.vol) { k_.vol = k; balk_ = -1; } }  // de kleur van de hoes is er
  void stapBlok(S *s, LetterKolom f, const MbStand &m, uint32_t nu) {
    titel_.stap(s, f, nu);
    artiest_.stap(s, f, nu);
    if (m.duur) mbBalk(s, 2, y_ + 20, 124, 2, m.plek, m.duur, k_.vol, k_.leeg, balk_);
  }
  // Komt het eind eraan en weten we wat er daarna komt?
  static bool straks(const MbStand &m) { return m.metVolg && !m.pauze && m.volgT[0] && m.duur > 3 * MB_HIERNA_MS && m.plek < m.duur && m.duur - m.plek <= MB_HIERNA_MS; }

 private:
  enum Fase : uint8_t { STAAT, UIT, WACHT, IN };
  static const uint32_t NIETS = 0xFFFFFFFF;
  static const uint32_t SCHUIF_MS = 380, WACHT_MS = 5000;
  static uint8_t licht(uint8_t v) { return v + (255 - v) * 2 / 5; }
  static int ver(const MbStand &m) { return m.duur ? (int)((uint64_t)(m.plek < m.duur ? m.plek : m.duur) * 1000 / m.duur) : 0; }
  static bool heeft(const MbStand &m) { return m.past && m.hoes; }

  // Links: plaat of hoes, af = zoveel kolommen weggeschoven
  void links(S *s, const MbStand &m, int af, bool alles, bool meet) {
    if (meet) s->telBegin();
    if (stijl_ == MB_HOES) {
      if (alles || af != af_) mbHoes(s, echt_ ? m.hoes : nullptr, af, false);
    } else {
      if (alles) plaat.kleuren(s, echt_ ? m.r : 30, echt_ ? m.g : 215, echt_ ? m.b : 96);
      // op pauze verandert er niets: dan ook niets uitrekenen. Zonder geheugen voor de draaiende plaat alleen tekenen als de arm of de plaat schuift
      uint32_t tik = ((uint32_t)af << 20 ^ (uint32_t)arm_ << 8 ^ (uint32_t)(ver_ / 8)) * 31 + (plaat.draait() ? hoek_ >> 4 : 0);
      if (alles || tik != tik_) { plaat.teken(s, (uint16_t)hoek_, ver_, alles, arm_, af); tik_ = tik; }
    }
    af_ = af;
    if (meet) { somL_ = s->telEind(); s->zetVul(somL_ + somR_); }
  }
  void beweeg(S *s, LetterKolom f, const MbStand &m, uint32_t nu, int dt) {
    // de plaat komt rustig op gang en loopt op pauze uit; de arm gaat er op pauze en bij het wisselen af
    float wil = m.pauze ? 0 : 1, stapje = dt / 700.0f;
    snel_ = snel_ < wil ? (snel_ + stapje > wil ? wil : snel_ + stapje) : (snel_ - stapje < wil ? wil : snel_ - stapje);
    hoek_ = (hoek_ + (uint32_t)(dt * snel_ * 65536 / 1800)) & 0xFFFF;
    int armWil = fase_ == STAAT && !m.pauze ? 1000 : 0, ds = dt * 2;
    arm_ = arm_ < armWil ? (arm_ + ds > armWil ? armWil : arm_ + ds) : (arm_ - ds < armWil ? armWil : arm_ - ds);
    int v = ver(m);
    if (arm_ == 0) ver_ = v; else ver_ = v > ver_ ? (ver_ + ds > v ? v : ver_ + ds) : (ver_ - ds < v ? v : ver_ - ds);  // teruggespoeld: de arm schuift mee
    float p = (nu - t_) / (float)SCHUIF_MS;
    switch (fase_) {
      case STAAT:
        if (doel_ == stijl_ && echt_ != heeft(m) && !m.komt) { echt_ = heeft(m); links(s, m, 0, true, true); kleur(s, f, m, nu); }  // de hoes kwam toch nog
        else links(s, m, 0, false, false);
        break;
      case UIT:
        if (stijl_ == MB_PLAAT && arm_ > 200) { t_ = nu; p = 0; }  // eerst de arm eraf
        if (p < 1) { links(s, m, (int)(64 * p * p), false, false); break; }
        links(s, m, 64, false, false);
        if (stijl_ == MB_PLAAT && doel_ == MB_HOES) for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) s->drawPixel(x, y, 0);  // de arm ook weg
        somL_ = 0;
        fase_ = WACHT;
        t_ = nu;
        break;
      case WACHT:
        if (m.komt && nu - t_ < WACHT_MS) { if (stijl_ == MB_PLAAT && doel_ == MB_PLAAT && tik_ != NIETS) links(s, m, 64, false, false); break; }
        stijl_ = doel_;
        echt_ = heeft(m);
        kleur(s, f, m, nu);
        links(s, m, 64, true, false);
        fase_ = IN;
        t_ = nu;
        break;
      case IN: {
        if (echt_ != heeft(m)) { echt_ = heeft(m); if (stijl_ == MB_PLAAT) links(s, m, af_, true, false); kleur(s, f, m, nu); }
        if (p >= 1) { links(s, m, 0, true, true); fase_ = STAAT; break; }  // helemaal tekenen, om te meten hoeveel licht hij geeft
        links(s, m, (int)(64 * (1 - p) * (1 - p)), false, false);
        break;
      }
    }
  }
  // Rechts: teken, klok, titel, artiest en het volgende nummer. leeg = dat deel is net zwart gemaakt
  void rechts(S *s, LetterKolom f, const MbStand &m, uint32_t nu, bool nieuw, bool leeg) {
    s->telBegin();
    pauze_ = m.pauze;
    hierna_ = straks(m);
    balk_ = -1;
    sec_ = 0xFFFFFFFF;
    mbLogo(s, MB_X, 0, s->color565(30, 215, 96), m.pauze);
    if (hierna_) klok_.zet("HIERNA", 92, 36, 3, s->color565(255, 255, 255), nu, true, leeg);
    else klok_.zet(m.klok, 99, 29, 3, klokKleur(s, m), nu, true, leeg);
    klok_.stap(s, f, nu);
    kleur(s, f, m, nu, nieuw, leeg);
    if (leeg) volgend(s, m, nu, false);
    uint32_t som = s->telEind();
    if (leeg) somR_ = som + 12000;  // de balk, de tijden en de lopende regels erbij geschat
    s->zetVul(somL_ + somR_);
  }
  static uint16_t klokKleur(S *s, const MbStand &m) { return m.klokMee && m.past ? s->color565(m.r, m.g, m.b) : s->color565(150, 150, 150); }  // 5.61
  // Titel en artiest, en de kleur van de balk. Staat dezelfde tekst er al, dan verandert alleen de kleur.
  void kleur(S *s, LetterKolom f, const MbStand &m, uint32_t nu, bool nieuw = false, bool leeg = false) {
    uint8_t r = m.past ? m.r : m.komt ? 200 : 30, g = m.past ? m.g : m.komt ? 200 : 215, b = m.past ? m.b : m.komt ? 200 : 96;
    uint16_t vol = m.pauze ? s->color565(136, 136, 136) : s->color565(r, g, b);
    if (vol != kBalk_) { kBalk_ = vol; balk_ = -1; }
    if (!hierna_) klok_.kleur(klokKleur(s, m));
    if (hierna_) r = g = b = 200;  // van het volgende nummer kennen we de kleur nog niet
    const char *t = hierna_ ? m.volgT : m.titel, *a = hierna_ ? m.volgA : m.artiest;
    // hoes: balk en tijden onderaan; metVolg: daaronder nog een regel met het volgende nummer
    int rij = doel_ == MB_HOES ? 8 : 9, ruimte = doel_ == MB_HOES ? (m.metVolg ? 31 : 40) : (m.metVolg ? 41 : 49), max = (ruimte + 1) / rij;
    if (max > 5) max = 5;
    MbRegels rt, ra;
    int la = strlen(a), lt = strlen(t), maxT = max - 1 < 4 ? max - 1 : 4;
    // Past de titel niet in 2 regels, dan mag "- Remastered 2011" of "(feat. Iemand)" eraf.
    int nt = mbBreek(t, lt, 2, rt);
    if (!nt) nt = mbBreek(t, mbKortTot(t), maxT, rt);
    if (!nt) nt = mbBreek(t, lt, maxT, rt);
    int hoogT = nt ? nt : 1, na = mbBreek(a, la, max - hoogT < 3 ? max - hoogT : 3, ra), hoogA = na ? na : la ? 1 : 0;
    int hoog = (hoogT + hoogA) * rij - (rij - 7), ruim = !hoogA ? 0 : ruimte - hoog < 4 ? ruimte - hoog : 4;
    int y = 14 + (ruimte - hoog - ruim) / 2;  // boven rij 14 staan het teken en de klok
    uint16_t kt = s->color565(255, 255, 255), ka = s->color565(licht(r), licht(g), licht(b));
    if (nt) { titel_.uit(); if (leeg) for (int i = 0; i < nt; i++) mbLetters(s, f, MB_X, y + i * rij, t + rt.begin[i], rt.lengte[i], kt); }
    else if (leeg) titel_.zet(t, MB_X, MB_B, y, kt, nu, nieuw);
    y += hoogT * rij + ruim;
    if (na || !la) { artiest_.uit(); for (int i = 0; i < na; i++) mbLetters(s, f, MB_X, y + i * rij, a + ra.begin[i], ra.lengte[i], ka); }
    else artiest_.zet(a, MB_X, MB_B, y, ka, nu, nieuw, leeg);
  }
  // Onderste regel: het teken "volgende" en het nummer dat hierna komt. In de laatste seconden staat dat al groot in beeld.
  void volgend(S *s, const MbStand &m, uint32_t nu, bool wis) {
    volg_ = m.volgVersie;
    if (wis) for (int y = 57; y < 64; y++) for (int x = MB_X; x < 128; x++) s->drawPixel(x, y, 0);
    if (!m.metVolg || !m.volgR[0] || hierna_) { volgende_.uit(); return; }
    uint16_t k = s->color565(120, 120, 120);
    for (int i = 0; i < 7; i++) {
      int b = i < 4 ? i : 6 - i;
      for (int x = 0; x <= b; x++) s->drawPixel(MB_X + x, 57 + i, k);
      s->drawPixel(MB_X + 5, 57 + i, k);
    }
    volgende_.zet(m.volgR, MB_X + 8, MB_B - 8, 57, s->color565(176, 176, 176), nu, true);
  }
  LoopRegel<S> titel_, artiest_, klok_, volgende_;
  Kleuren k_ = {};
  uint8_t stijl_ = MB_PLAAT, doel_ = MB_PLAAT;  // wat er links staat, en wat er hoort te staan
  Fase fase_ = STAAT;
  bool echt_ = false, pauze_ = false, hierna_ = false, anders_ = false;  // echt_ = er staat een echte hoes (of zijn kleur)
  uint32_t t_ = 0, vorig_ = 0, tik_ = NIETS, somL_ = 0, somR_ = 0, sec_ = 0;
  uint32_t hoek_ = 0;
  float snel_ = 1;
  int arm_ = 1000, ver_ = 0, af_ = 0;
  uint16_t kBalk_ = 0, volg_ = 0;
  int16_t y_ = 0, balk_ = -1;
};

// ---------- de wachtrij op het hele scherm (5.59): drie nummers per bladzijde. Staat alleen in het geheugen zolang hij te zien is.
#define MB_RIJ 3
template <class S> class WachtrijBeeld {
 public:
  char t[MB_RIJ][64], a[MB_RIJ][48];  // in hoofdletters
  // Het scherm is net zwart gemaakt. eerste = nummer van de bovenste regel (vanaf 1)
  void begin(S *s, LetterKolom f, int aantal, int eerste, const char *klok, uint16_t kKop, uint16_t kCijfer, uint16_t kTitel, uint16_t kRest, uint32_t nu) {
    n_ = aantal > MB_RIJ ? MB_RIJ : aantal;
    mbLogo(s, 0, 0, kKop);
    mbLetters(s, f, 18, 3, "WACHTRIJ", 8, kTitel);
    mbLetters(s, f, 99, 3, klok, (int)strlen(klok) > 5 ? 5 : (int)strlen(klok), kRest);
    for (int i = 0; i < n_; i++) {
      char c = (char)('0' + (eerste + i) % 10);
      mbLetters(s, f, 0, 15 + i * 17, &c, 1, kCijfer);
      rt_[i].zet(t[i], 9, 119, 15 + i * 17, kTitel, nu, true);
      ra_[i].zet(a[i], 9, 119, 23 + i * 17, kRest, nu, true);
    }
    stap(s, f, nu);
  }
  void stap(S *s, LetterKolom f, uint32_t nu) { for (int i = 0; i < n_; i++) { rt_[i].stap(s, f, nu); ra_[i].stap(s, f, nu); } }

 private:
  int n_ = 0;
  LoopRegel<S> rt_[MB_RIJ], ra_[MB_RIJ];
};
