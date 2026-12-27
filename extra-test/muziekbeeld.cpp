// Bekijken hoe Spotify op het scherm staat, zonder lichtkrant:
//   g++ -std=c++17 -I03_Lichtkrant -I<map met glcdfont.c van Adafruit GFX> extra-test/muziekbeeld.cpp -o beeld && ./beeld uit hoes1.rgb hoes2.rgb [licht 0-100] [1 = plaat, 2 = hoes]
// Schrijft beelden als ruwe RGB (128x64) naar de map "uit"; de kleuren zijn wat het paneel met 5 bits echt kan laten zien.
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#define PROGMEM
#include "MuziekBeeld.h"
#include "glcdfont.c"

struct Scherm {
  uint16_t p[64][128] = {};
  long getekend = 0;
  int buiten = 0;
  // stroommeting van Scherm128 (5.59)
  uint32_t som = 0, vul = 0;
  void telBegin() { som = 0; }
  uint32_t telEind() { return som; }
  void zetVul(uint32_t v) { vul = v; }
  uint16_t color565(uint8_t r, uint8_t g, uint8_t b) { return (r & 0xF8) << 8 | (g & 0xFC) << 3 | b >> 3; }
  void drawPixel(int16_t x, int16_t y, uint16_t k) { som += (k >> 11) + (k >> 6 & 31) + (k & 31); getekend++; if (x < 0 || y < 0 || x > 127 || y > 63) { buiten++; return; } p[y][x] = k; }
  void leeg() { memset(p, 0, sizeof(p)); }
};
static uint8_t kolom(char c, uint8_t k) { return font[(uint8_t)c * 5 + k]; }
static std::string uit;
static void bewaar(const Scherm &s, const char *naam) {
  FILE *f = fopen((uit + "/" + naam + ".565").c_str(), "wb");
  if (f) { fwrite(s.p, 1, sizeof(s.p), f); fclose(f); }
}
static uint32_t hoes[2][2048];
struct Kl { uint8_t r = 30, g = 215, b = 96; } hk[2];
static bool laadHoes(const char *pad, int n, int top) {  // 64x64 RGB; top = zoveel licht mag hij hooguit geven (0-100)
  FILE *f = fopen(pad, "rb");
  static uint8_t b[64 * 64 * 3];
  if (!f || fread(b, 1, sizeof(b), f) != sizeof(b)) return false;
  fclose(f);
  static HoesKleur k;
  HoesMaat m;
  for (int i = 0; i < 4096; i++) m.punt(b[i * 3], b[i * 3 + 1], b[i * 3 + 2]);
  k.dim(m.deel(top));
  for (int i = 0; i < 4096; i++) woordZet16(hoes[n], i, k.kleur(b[i * 3], b[i * 3 + 1], b[i * 3 + 2], i % 64, i / 64));
  m.opvallend(hk[n].r, hk[n].g, hk[n].b);
  printf("%s: licht %d van 100, mag %d van 256 houden, kleur %d %d %d\n", pad, m.licht(), m.deel(top), hk[n].r, hk[n].g, hk[n].b);
  return true;
}

// Een heel stukje muziek: plaat komt binnen, pauze, verder, het eind met "hierna", en dan schuift de volgende (een hoes) naar binnen.
int main(int n, char **a) {
  uit = n > 1 ? a[1] : ".";
  int top = n > 4 ? atoi(a[4]) : 50;
  bool ok = n > 3 && laadHoes(a[2], 0, top) && laadHoes(a[3], 1, top);
  static uint32_t vorig[512];
  static Scherm s;
  MuziekBeeld<Scherm> b;
  b.plaat.maat(vorig);
  const char *T[3] = {"BOHEMIAN RHAPSODY", "HOLIDAY IN SPAIN", "SOMEONE LIKE YOU"}, *A[3] = {"QUEEN", "BLOF, COUNTING CROWS", "ADELE"}, *R[3] = {"", "HOLIDAY IN SPAIN - BLOF, COUNTING CROWS", "SOMEONE LIKE YOU - ADELE"};
  int beeld = 0, lied = 0, stijl = n > 5 ? atoi(a[5]) : MB_PLAAT;
  uint32_t nu = 5000, plek = 60000;
  long meest = 0;
  MbStand m = {T[0], A[0], "22:31", plek, 201000, ok ? hoes[0] : nullptr, hk[0].r, hk[0].g, hk[0].b};
  m.metVolg = true; m.volgT = T[1]; m.volgA = A[1]; m.volgR = R[1]; m.volgVersie = 1;
  m.past = false; m.komt = true;
  b.begin(&s, kolom, stijl, m, nu, true);
  int ms = 0;
  auto loop = [&](int duur, bool speelt = true) {
    for (int e = ms + duur; ms < e; ms += 40, nu += 40) {
      char naam[40];
      snprintf(naam, sizeof(naam), "b%04d", beeld++);
      bewaar(s, naam);
      s.getekend = 0;
      if (speelt) m.plek += 40;
      b.stap(&s, kolom, m, nu);
      if (s.getekend > meest) meest = s.getekend;
    }
  };
  loop(500); m.past = true; m.komt = false; loop(3000);                           // de hoes is er
  m.pauze = true; loop(2000, false); m.pauze = false; loop(2000);                // pauze en verder
  m.plek = 201000 - 11000; loop(5000);                                            // het eind komt eraan
  for (lied = 1; lied < 3; lied++) {
    int nieuw = lied == 1 ? 3 - stijl : stijl;
    m.titel = T[lied]; m.artiest = A[lied]; m.plek = 0; m.past = false; m.komt = true; m.volgVersie++;
    m.volgT = m.volgA = m.volgR = lied == 1 ? "" : "";
    b.wissel(&s, kolom, nieuw, m, nu);
    loop(700); if (lied == 1) { m.volgT = T[2]; m.volgA = A[2]; m.volgR = R[2]; m.volgVersie++; }
    if (ok) { m.hoes = hoes[lied & 1]; m.r = hk[lied & 1].r; m.g = hk[lied & 1].g; m.b = hk[lied & 1].b; }
    m.past = true; m.komt = false; loop(3000);
  }
  printf("%d beelden, hooguit %ld puntjes per beeld, buiten het scherm %d, licht %u\n", beeld, meest, s.buiten, (unsigned)s.vul);
  return s.buiten != 0;
}
