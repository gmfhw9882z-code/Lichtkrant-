// Bekijken hoe Spotify op het scherm staat, zonder lichtkrant:
//   g++ -std=c++17 -I03_Lichtkrant -I<map met glcdfont.c van Adafruit GFX> extra-test/muziekbeeld.cpp -o beeld && ./beeld uit [hoes.rgb]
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
  uint16_t color565(uint8_t r, uint8_t g, uint8_t b) { return (r & 0xF8) << 8 | (g & 0xFC) << 3 | b >> 3; }
  void drawPixel(int16_t x, int16_t y, uint16_t k) { getekend++; if (x < 0 || y < 0 || x > 127 || y > 63) { buiten++; return; } p[y][x] = k; }
  void leeg() { memset(p, 0, sizeof(p)); }
};
static uint8_t kolom(char c, uint8_t k) { return font[(uint8_t)c * 5 + k]; }
static std::string uit;
static void bewaar(const Scherm &s, const char *naam) {
  FILE *f = fopen((uit + "/" + naam + ".565").c_str(), "wb");
  if (f) { fwrite(s.p, 1, sizeof(s.p), f); fclose(f); }
}
static uint32_t hoes[2048];
static uint8_t hr = 30, hg = 215, hb = 96;
static bool laadHoes(const char *pad) {  // 64x64 RGB
  FILE *f = fopen(pad, "rb");
  uint8_t b[64 * 64 * 3];
  if (!f || fread(b, 1, sizeof(b), f) != sizeof(b)) return false;
  fclose(f);
  static HoesKleur hk;
  for (int i = 0; i < 4096; i++) woordZet16(hoes, i, hk.kleur(b[i * 3], b[i * 3 + 1], b[i * 3 + 2], i % 64, i / 64));
  mbOpvallend(hoes, hr, hg, hb);
  return true;
}

int main(int n, char **a) {
  uit = n > 1 ? a[1] : ".";
  bool ok = n > 2 && laadHoes(a[2]);
  const char *titel = n > 3 ? a[3] : "ZOUTELANDE", *artiest = n > 4 ? a[4] : "BLOF, GEIKE ARNAERT";
  static uint32_t vorig[512];
  int fout = 0;
  for (int stijl = MB_PLAAT; stijl <= MB_HOES; stijl++) {
    MuziekBeeld<Scherm> b;
    Scherm s;
    b.plaat.maat(vorig);
    MbStand m = {titel, artiest, "22:31", 61000, 201000, ok ? hoes : nullptr, hr, hg, hb};
    b.begin(&s, kolom, stijl, m, 5000, true);
    long eerste = s.getekend, meest = 0;
    int beelden = stijl == MB_PLAAT ? 45 : 200;
    for (int i = 0; i < beelden; i++) {
      char naam[40];
      snprintf(naam, sizeof(naam), "%s%03d", stijl == MB_PLAAT ? "plaat" : "hoes", i);
      bewaar(s, naam);
      s.getekend = 0;
      m.plek += 40;
      b.stap(&s, kolom, m, 5040 + i * 40);
      if (s.getekend > meest) meest = s.getekend;
      if (stijl == MB_PLAAT) {  // stukje bij beetje bijgewerkt moet hetzelfde zijn als in een keer getekend
        static uint32_t v2[512];
        Scherm t; MuziekBeeld<Scherm> c; c.plaat.maat(v2);
        c.begin(&t, kolom, stijl, m, 5040 + i * 40, true);
        for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) if (t.p[y][x] != s.p[y][x]) fout++;
      }
    }
    printf("stijl %d: eerste beeld %ld puntjes, daarna hooguit %ld per beeld, buiten het scherm %d\n", stijl, eerste, meest, s.buiten);
    fout += s.buiten;
  }
  printf("fouten: %d\n", fout);
  return fout != 0;
}
