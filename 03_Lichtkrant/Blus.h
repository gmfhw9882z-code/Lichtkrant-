// Blus.h - blusanimatie bij een brandmelding (versie 5.67): 30 seconden lang blust de brandweer wat er volgens de melding brandt.
// Gewone C++ zonder scherm en zonder werkgeheugen: een beeld hangt alleen af van wat er brandt en de tijd (extra-test/test.cpp).
#pragma once
#include <stdint.h>
#include <string.h>
#include "ThemaAnim.h"  // taRuis, taHusel

#define BLUS_MS 30000UL
#define BLUS_H 28  // het vak onder de tekst: 128 bij 28

enum { BL_GEEN, BL_AUTO, BL_VRACHT, BL_SCOOTER, BL_WONING, BL_SCHOORSTEEN, BL_FLAT, BL_GEBOUW, BL_SCHUUR, BL_CONTAINER, BL_AFVAL, BL_NATUUR, BL_BUITEN, BL_TREIN, BL_BOOT, BL_ONBEKEND, BL_AANTAL };

inline uint8_t blusWoord(const char *w, bool begin) {
  static const struct { const char *w; uint8_t s; } T[] = {
    {"AUTO", BL_AUTO}, {"PERSONENAUTO", BL_AUTO}, {"WEG", BL_AUTO}, {"VOERTUIG", BL_AUTO}, {"BUS", BL_AUTO}, {"CAMPER", BL_AUTO}, {"CARAVAN", BL_AUTO},
    {"WONING", BL_WONING}, {"KEUKEN", BL_WONING}, {"WOONBOERDERIJ", BL_WONING}, {"BOERDERIJ", BL_SCHUUR},
    {"FLAT", BL_FLAT}, {"PORTIEK", BL_FLAT},
    {"GEBOUW", BL_GEBOUW}, {"WINKEL", BL_GEBOUW}, {"INDUSTRIE", BL_GEBOUW}, {"BIJEENKOMST", BL_GEBOUW}, {"KANTOOR", BL_GEBOUW}, {"SCHOOL", BL_GEBOUW},
    {"ONDERWIJS", BL_GEBOUW}, {"GEZONDHEID", BL_GEBOUW}, {"LOGIES", BL_GEBOUW}, {"HOTEL", BL_GEBOUW}, {"BEDRIJF", BL_GEBOUW}, {"PARKEERGARAGE", BL_GEBOUW}, {"AGRARISCH", BL_SCHUUR},
    {"BIJGEBOUW", BL_SCHUUR}, {"SCHUUR", BL_SCHUUR}, {"LOODS", BL_SCHUUR}, {"GARAGE", BL_SCHUUR},
    {"CONTAINER", BL_CONTAINER}, {"AFVAL", BL_AFVAL}, {"PRULLENBAK", BL_AFVAL}, {"VUILNIS", BL_AFVAL}, {"PAPIERBAK", BL_AFVAL},
    {"NATUUR", BL_NATUUR}, {"BOS", BL_NATUUR}, {"BERM", BL_NATUUR}, {"HEIDE", BL_NATUUR}, {"RIET", BL_NATUUR}, {"GRAS", BL_NATUUR},
    {"TREIN", BL_TREIN}, {"SPOORVERVOER", BL_TREIN}, {"SCHIP", BL_BOOT}, {"BOOT", BL_BOOT}, {"VAARTUIG", BL_BOOT}, {"WATERVERVOER", BL_BOOT},
    {"BUITEN", BL_BUITEN}};
  for (auto &t : T)
    if (begin ? !strncmp(w, t.w, strlen(t.w)) : !strcmp(w, t.w)) return t.s;
  return BL_GEEN;
}

// Wat brandt er? oms = de omschrijving op het scherm ("BRAND WONING", "BRAND WEG (VRACHTAUTO)"). groot: een flinke brand.
// Alleen als de melding echt "brand" zegt: een brandalarm (OMS) of brandgerucht blust niets.
inline uint8_t blusSoort(const char *oms, bool *groot = nullptr) {
  char buf[180];
  size_t n = 0;
  for (; oms[n] && n < sizeof(buf) - 1; n++) buf[n] = strchr("()/,.:;+-", oms[n]) ? ' ' : (oms[n] >= 'a' && oms[n] <= 'z' ? oms[n] - 32 : oms[n]);
  buf[n] = 0;
  const char *w[40];
  int k = 0;
  for (char *p = buf; *p && k < 40;) {
    while (*p == ' ') *p++ = 0;
    if (!*p) break;
    w[k++] = p;
    while (*p && *p != ' ') p++;
  }
  bool brand = false, gr = false;
  uint8_t na = BL_GEEN, samen = BL_GEEN, los = BL_GEEN, soortje = BL_GEEN;
  for (int i = 0; i < k; i++) {
    size_t l = strlen(w[i]);
    if (!strcmp(w[i], "OEFENING") || !strcmp(w[i], "NACONTROLE") || !strcmp(w[i], "INTREKKEN")) return BL_GEEN;
    if (!strcmp(w[i], "BR") || !strcmp(w[i], "BRAND")) {
      brand = true;
      if (!na && i + 1 < k) na = blusWoord(w[i + 1], true);
    } else if (l > 5 && !strcmp(w[i] + l - 5, "BRAND")) {  // AUTOBRAND, BUITENBRAND
      brand = true;
      if (!samen) samen = blusWoord(w[i], true);
    }
    if (!strcmp(w[i], "GROTE") || !strcmp(w[i], "GRIP")) gr = true;
    if (!soortje) {
      if (!strncmp(w[i], "SCHOORSTEEN", 11)) soortje = BL_SCHOORSTEEN;
      else if (!strncmp(w[i], "VRACHT", 6)) soortje = BL_VRACHT;
      else if (!strncmp(w[i], "BROMFIETS", 9) || !strncmp(w[i], "SCOOTER", 7) || !strncmp(w[i], "MOTORFIETS", 10)) soortje = BL_SCOOTER;
    }
    if (!los) los = blusWoord(w[i], false);
  }
  if (groot) *groot = gr;
  if (!brand) return BL_GEEN;
  return soortje ? soortje : na ? na : samen ? samen : los ? los : BL_ONBEKEND;
}

// ---------- tekeningen: onderaan op de grond, rechts in het vak
struct BlusVlam { uint8_t x, y, b, h; };  // voet van de vlam (in de tekening), breedte en hoogte
struct BlusDing { const char *const *rij; uint8_t hoog; BlusVlam v[3]; };

inline const BlusDing &blusDing(uint8_t soort) {
  static const char *const AUTO_[] = {"..........RRRRRRRRRRRRR...........", ".........RCCCCCRCCCCCCRR..........", "........RCCCCCCRCCCCCCCRR.........",
    "...RRRRRRRRRRRRRRRRRRRRRRRRRRR....", "..RRRRRRRRRRRRRWRRRRRRRRRRRRRRRR..", ".YRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRR.", ".RRRKKKKRRRRRRRRRRRRRRRRKKKKRRRRr.",
    "..RKKGGKKRRRRRRRRRRRRRRKKGGKKRRR..", "....KGGK................KGGK......", ".....KK..................KK......."};
  static const char *const VRACHT[] = {".........SSSSSSSSSSSSSSSSSSSSSSSSSSSSSSS", ".........SWWWWWWWWWWWWWWWWWWWWWWWWWWWWWS", ".BBBBBB..SWWWWWWWWWWWWWWWWWWWWWWWWWWWWWS",
    ".BCCCCB..SWWWWWWWWWWWWWWWWWWWWWWWWWWWWWS", "BCCCCCB..SWWWWWWWWWWWWWWWWWWWWWWWWWWWWWS", "BCCCCCB..SWWWWWWWWWWWWWWWWWWWWWWWWWWWWWS", "BBBBBBB..SWWWWWWWWWWWWWWWWWWWWWWWWWWWWWS",
    "BBBBBBB..SWWWWWWWWWWWWWWWWWWWWWWWWWWWWWS", "YBBBBBBDDSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSS", "DDKKKKDDDDDDDDDDDDDDDDDDDDKKKKDKKKKDDD..", "..KGGK....................KGGK.KGGK.....",
    "...KK......................KK...KK......"};
  static const char *const SCOOTER[] = {"................DD..", "...............D.S..", "..DDDDDD.......S....", ".RRRRRRRR.....RR....", "RRRRRRRRRR...RRR....",
    "RRRRRRRRRRDDDRRRRR..", ".KKKRRRRRRRRRRRKKK..", "KKGKK.........KKGKK.", "KGGGK.........KGGGK.", ".KKK...........KKK.."};
  static const char *const WONING[] = {"...............OO...........NN....", ".............OOOOOO.........NN....", "...........OOOOOOOOOO.......NN....",
    ".........OOOOOOOOOOOOOO.....NN....", ".......OOOOOOOOOOOOOOOOOO...NN....", ".....OOOOOOOOOOOOOOOOOOOOOOONN....", "...OOOOOOOOOOOOOOOOOOOOOOOOOOOO...",
    ".OOOOOOOOOOOOOOOOOOOOOOOOOOOOOOOO.", "....NNNNNNNNNNNNNNNNNNNNNNNNNN....", "....NCCCCCNNNNNNNNNNNNNCCCCCNN....", "....NCCWCCNNNNDDDDDNNNNCCWCCNN....",
    "....NWWWWWNNNNDnnnDNNNNWWWWWNN....", "....NCCWCCNNNNDnnnDNNNNCCWCCNN....", "....NCCCCCNNNNDnYnDNNNNCCCCCNN....", "....NNNNNNNNNNDnnnDNNNNNNNNNNN....",
    "....NNNNNNNNNNDnnnDNNNNNNNNNNN...."};
  static const char *const FLAT[] = {"SSSSSSSSSSSSSSSSSSSSSSSSSSSSSS", "GGGGGGGGGGGGGGGGGGGGGGGGGGGGGG", "GCCCGGCCCGGCCCGGCCCGGCCCGGCCCG", "GCCCGGCCCGGCCCGGCCCGGCCCGGCCCG",
    "GGGGGGGGGGGGGGGGGGGGGGGGGGGGGG", "SSSSSSSSSSSSSSSSSSSSSSSSSSSSSS", "GCCCGGCCCGGCCCGGCCCGGCCCGGCCCG", "GCCCGGCCCGGCCCGGCCCGGCCCGGCCCG", "GGGGGGGGGGGGGGGGGGGGGGGGGGGGGG",
    "SSSSSSSSSSSSSSSSSSSSSSSSSSSSSS", "GCCCGGCCCGGCCCGGCCCGGCCCGGCCCG", "GCCCGGCCCGGCCCGGCCCGGCCCGGCCCG", "GGGGGGGGGGGGGGGGGGGGGGGGGGGGGG", "SSSSSSSSSSSSSSSSSSSSSSSSSSSSSS",
    "GCCCGGCCCGGCCDDDDCCGGCCCGGCCCG", "GCCCGGCCCGGCCDnnDCCGGCCCGGCCCG", "GGGGGGGGGGGGGDnnDGGGGGGGGGGGGG", "GGGGGGGGGGGGGDnnDGGGGGGGGGGGGG"};
  static const char *const GEBOUW[] = {"SSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSS", "nNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNn", "nNCCCNNCCCNNCCCNNCCCNNCCCNNCCCNNCCCNNCCCNNNn",
    "nNCCCNNCCCNNCCCNNCCCNNCCCNNCCCNNCCCNNCCCNNNn", "nNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNn", "nNCCCNNCCCNNCCCNNCCCNNCCCNNCCCNNCCCNNCCCNNNn", "nNCCCNNCCCNNCCCNNCCCNNCCCNNCCCNNCCCNNCCCNNNn",
    "nNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNn", "nSYSYSYSYSYSYSYSYSYSYSYSYSYSYSYSYSYSYSYSYSSn", "nNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNn", "nNCCCCCCCCNNNNNDDDDDDDDNNNNNCCCCCCCCCCNNNNNn",
    "nNCCCCCCCCNNNNNDCCDDCCDNNNNNCCCCCCCCCCNNNNNn", "nNCCCCCCCCNNNNNDCCDDCCDNNNNNCCCCCCCCCCNNNNNn", "nNNNNNNNNNNNNNNDCCDDCCDNNNNNNNNNNNNNNNNNNNNn"};
  static const char *const SCHUUR[] = {"...........DDDDDDDDD............", "........DDDDDDDDDDDDDDD.........", ".....DDDDDDDDDDDDDDDDDDDDD......", "..DDDDDDDDDDDDDDDDDDDDDDDDDDD...",
    "DDDDDDDDDDDDDDDDDDDDDDDDDDDDDDD.", "..NnNnNnNnNnNnNnNnNnNnNnNnNnN...", "..NnNnNnDDDDDDDDDDDDNnNnCCCnN...", "..NnNnNnDNNDNNDDNNDDNnNnCCCnN...", "..NnNnNnDNDNNNDDNNNDNnNnNnNnN...",
    "..NnNnNnDDNNNNDDNNDDNnNnNnNnN...", "..NnNnNnDNDNNNDDNDNDNnNnNnNnN...", "..NnNnNnDNNDNNDDDNNDNnNnNnNnN..."};
  static const char *const CONTAINER[] = {"DDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDD", "gggggggggggggggggggggggggggggggg", ".gvggggvggggvggggvggggvggggvggg.", ".gvggggvggggvggggvggggvggggvggg.",
    ".gvggggvggggWWWWWWWggggvggggvgg.", ".gvggggvggggWWWWWWWggggvggggvgg.", ".gvggggvggggvggggvggggvggggvggg.", ".gvggggvggggvggggvggggvggggvggg.", "..gggggggggggggggggggggggggggg..", "...KK......................KK..."};
  static const char *const AFVAL[] = {"..........DD....................", ".........DDDD......gg...........", "....GG..DDDDDD....gggg..........", "...GGGG.DDDDDDD..gggggg...DD....",
    "..GGGGGGDDDDDDDD.gggggggNDDDD...", ".GGGGGGGGDDDDDDNNNggggNNNDDDDD..", ".GGGGGGGGDDDDDNNNNNggNNNNDDDDDD.", "..GGGGGG..DDD.NNNNN..NNNN.DDDD.."};
  static const char *const NATUUR[] = {".....gg................ggg..................", "....gggg.......g......ggggg.........gg......", "...gggggg.....ggg....ggggggg.......gggg.....",
    "..ggvggggg...ggggg...gggvggg......gggggg....", ".gggggvggg...gggvg..gggggggvg....gggvgggg...", "ggvggggggg..ggggggg.gvggggggg....ggggggvg...", ".ggggvgg....gvggggg..ggggvgg....ggvgggggg...",
    "...gggg....ggggvgggg...ggg.......gggvggg....", "....NN......gggggg.....NN..........gg.......", "....NN........NN.......NN..........NN.......", "....NN...v....NN...vv..NN...v..vv..NN..v....",
    "v.v.NN.vvvv.v.NN.vvvvv.NN.vvvv.vvv.NN.vvvv.v"};
  static const char *const BUITEN[] = {"...........n..........", ".....NN...nn...NN.....", "......NNNNNNNNNN......", "...NNNNNNnnnnNNNNNN...", "..NNnnnNNNNNNNNnnnNN..", "GG..NNNNNNNNNNNNNN..GG"};
  static const char *const TREIN[] = {"..BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB..", ".YYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY.", "YCCCYYCCCCCYYCCCCCYYDDYYCCCCCYYCCCCCYYYYYYYY",
    "CCCCYYCCCCCYYCCCCCYYDDYYCCCCCYYCCCCCYYYYYYYY", "YYYYYYYYYYYYYYYYYYYYDDYYYYYYYYYYYYYYYYYYYYYY", "BBBBBBBBBBBBBBBBBBBBDDBBBBBBBBBBBBBBBBBBBBBB", "YYYYYYYYYYYYYYYYYYYYDDYYYYYYYYYYYYYYYYYYYYYY",
    ".DDKKKKDDDDKKKKDDDDDDDDDDDDDKKKKDDDDKKKKDDD.", "...KGGK....KGGK.............KGGK....KGGK....", "GGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGG"};
  static const char *const BOOT[] = {"..................SS................", "..................SS................", ".............WWWWWWWWWWW............", ".............WCCWCCWCCWW............",
    "..........WWWWWWWWWWWWWWWWW.........", "RRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRR", ".RRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRR.", "..WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW..", "...DDDDDDDDDDDDDDDDDDDDDDDDDDDDDD...",
    "BB.BBBDDDDDDDDDDDDDDDDDDDDDDDDBBB.BB", "BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB"};
  static const BlusDing D[BL_AANTAL] = {
    {AUTO_, 10, {{2, 4, 9, 9}, {12, 2, 11, 13}, {0, 0, 0, 0}}},          // geen (niet gebruikt)
    {AUTO_, 10, {{2, 4, 9, 9}, {12, 2, 11, 13}, {0, 0, 0, 0}}},          // auto: motorkap en dak
    {VRACHT, 12, {{1, 2, 6, 7}, {13, 0, 10, 12}, {28, 0, 10, 14}}},      // vrachtwagen
    {SCOOTER, 10, {{1, 4, 9, 10}, {9, 6, 6, 7}, {0, 0, 0, 0}}},          // bromfiets
    {WONING, 16, {{8, 5, 9, 9}, {19, 6, 8, 8}, {5, 12, 5, 6}}},          // woning: dak en raam
    {WONING, 16, {{28, 0, 2, 11}, {27, 1, 4, 8}, {0, 0, 0, 0}}},         // schoorsteen
    {FLAT, 18, {{6, 3, 3, 8}, {16, 7, 8, 9}, {21, 11, 3, 7}}},           // flat: uit de ramen
    {GEBOUW, 14, {{8, 0, 10, 12}, {26, 0, 9, 11}, {12, 6, 9, 7}}},       // gebouw
    {SCHUUR, 12, {{4, 3, 8, 9}, {15, 1, 10, 11}, {0, 0, 0, 0}}},         // schuur
    {CONTAINER, 10, {{3, 0, 13, 13}, {17, 0, 11, 10}, {0, 0, 0, 0}}},    // container
    {AFVAL, 8, {{3, 3, 10, 11}, {16, 4, 9, 9}, {0, 0, 0, 0}}},           // afval
    {NATUUR, 12, {{1, 7, 9, 11}, {13, 8, 9, 12}, {31, 7, 10, 11}}},      // bos en berm
    {BUITEN, 6, {{5, 2, 12, 14}, {0, 0, 0, 0}, {0, 0, 0, 0}}},           // buiten: een vuur op straat
    {TREIN, 10, {{5, 0, 10, 12}, {27, 0, 9, 10}, {0, 0, 0, 0}}},         // trein
    {BOOT, 11, {{2, 5, 10, 10}, {13, 2, 11, 10}, {0, 0, 0, 0}}},         // boot
    {BUITEN, 6, {{5, 2, 12, 14}, {0, 0, 0, 0}, {0, 0, 0, 0}}}};          // onbekend
  return D[soort < BL_AANTAL ? soort : BL_ONBEKEND];
}

inline uint32_t blusLetter(char c) {
  switch (c) {
    case 'R': return 0xC81E1E; case 'r': return 0xFF5028; case 'B': return 0x285ADC; case 'W': return 0xE1E1E6; case 'G': return 0x82828C;
    case 'S': return 0xAAAAB9; case 'D': return 0x464650; case 'K': return 0x30303A; case 'Y': return 0xFFC828; case 'N': return 0x96501E;
    case 'n': return 0x5A2D14; case 'O': return 0xAA3C1E; case 'g': return 0x1E9632; case 'v': return 0x0F5A1E; case 'C': return 0x5AAAE6;
  }
  return 0;
}

// Hoe hard brandt het nog? 256 = volop (de wagen komt aanrijden), daarna spuiten tot het uit is.
#define BLUS_AAN_MS 3500   // de spuit gaat aan
#define BLUS_UIT_MS 25000  // alles uit
inline int blusVuur(uint32_t t) { return t < 5000 ? 256 : t >= BLUS_UIT_MS ? 0 : (int)((BLUS_UIT_MS - t) * 256 / (BLUS_UIT_MS - 5000)); }

// Tekent het hele vak (elk punt precies een keer, dus niets wissen en geen geflikker).
// wagen(kolom, rij, ms, &rgb): het punt van de tankautospuit (34 x 17); zet(x, y, rgb): x 0..127, y 0..BLUS_H-1.
template <class W, class Z>
void blusTeken(uint8_t soort, bool groot, uint32_t t, W &&wagen, Z &&zet) {
  const BlusDing &d = blusDing(soort);
  int breed = strlen(d.rij[0]), ox = 124 - breed, oy = BLUS_H - 1 - d.hoog;
  int wx = t < 3000 ? -34 + (int)(t * 36 / 3000) : 2;  // de wagen rijdt voor
  int vuur = blusVuur(t);
  // de straal: van het dak van de wagen met een boog naar de vlammen, heen en weer van vlam naar vlam
  int aantal = d.v[2].b ? 3 : d.v[1].b ? 2 : 1;
  bool spuit = t >= BLUS_AAN_MS && t < BLUS_UIT_MS;
  int sx = wx + 33, sy = BLUS_H - 17 + 2, dx = 0, dy = 0;
  {
    uint32_t p = t % (aantal * 2600u);
    int i = p / 2600, j = (i + 1) % aantal, f = (int)(p % 2600) - 2000;
    f = f > 0 ? f * 256 / 600 : 0;
    int ax = ox + d.v[i].x + d.v[i].b / 2, ay = oy + d.v[i].y - 2, bx = ox + d.v[j].x + d.v[j].b / 2, by = oy + d.v[j].y - 2;
    dx = ax + (bx - ax) * f / 256 + taGolf(t / 2) / 24;
    dy = ay + (by - ay) * f / 256;
  }
  for (int x = 0; x < 128; x++) {
    // hoe hoog de vlam in deze kolom is, en waar zijn voet zit
    int voet = -1, hoog = 0;
    for (int i = 0; i < 3; i++) {
      const BlusVlam &v = d.v[i];
      if (!v.b) continue;
      int in = x - ox - v.x, b = v.b;
      if (in < -1 || in > b || !vuur) continue;
      int rand_ = in < b - 1 - in ? in : b - 1 - in, vorm = 150 + (rand_ + 1) * 220 / b;  // midden hoger dan de randen
      int h = v.h * (groot ? 5 : 4) / 4 * vorm / 256 * (130 + taRuis(x * 3 + i * 50, t * 2)) / 385 * (64 + vuur) / 320;
      if (h > hoog) { hoog = h; voet = oy + v.y; }
    }
    // straal in deze kolom
    int wy = -99;
    if (spuit && x >= sx && x <= dx && dx > sx) {
      int f = (x - sx) * 256 / (dx - sx);
      wy = sy + (dy - sy) * f / 256 - 7 * 4 * f * (256 - f) / 65536;
    }
    for (int y = 0; y < BLUS_H; y++) {
      uint32_t k = 0;
      if (y == BLUS_H - 1) k = 0x37373C;  // de grond
      if (x >= ox && x < ox + breed && y >= oy && y < oy + d.hoog) {
        uint32_t c = blusLetter(d.rij[y - oy][x - ox]);
        if (c) k = t >= BLUS_UIT_MS ? (c >> 1) & 0x7F7F7F : c;  // na de brand: beroet
      }
      if (voet >= 0 && y <= voet && y > voet - hoog) {
        int f = (voet - y) * 256 / hoog;  // 0 onderin, 256 in de punt
        k = f < 80 ? 0xFFD232 : f < 150 ? 0xFF960A : f < 215 ? 0xFF5000 : 0xC81E00;
      }
      if (wy > -99 && (y == wy || y == wy + 1)) k = (x + y - (int)(t / 30)) % 5 ? 0x3C96FF : 0xC8E6FF;
      // spetters rond de plek waar het water neerkomt
      if (spuit && x >= dx - 3 && x <= dx + 3 && y >= dy - 3 && y <= dy + 3 && taHusel(x * 37 + y * 91 + t / 80 * 13) % 6 == 0) k = 0xA0D2FF;
      zet(x, y, k);
    }
  }
  // rook, en na het blussen witte stoom: wolkjes die opstijgen
  if (t > 1000 && t < BLUS_MS - 800)
    for (int i = 0; i < aantal; i++)
      for (int n = 0; n < 3; n++) {
        uint32_t p = (t / 110 + n * 8 + i * 5) % 24;
        int x = ox + d.v[i].x + d.v[i].b / 2 + (int)p / 3 + taGolf(p * 17 + n * 60) / 40;
        int y = oy + d.v[i].y - (vuur ? d.v[i].h * (64 + vuur) / 400 : 0) - (int)p / 2;
        uint32_t kl = t >= BLUS_UIT_MS - 3000 ? 0xAAAAB4 : 0x55555A;
        if (t >= BLUS_UIT_MS + 3000 && n) continue;
        for (int a = 0; a < 2; a++)
          for (int b = 0; b < 2; b++)
            if (x + a >= 0 && x + a < 128 && y + b >= 0 && y + b < BLUS_H - 1) zet(x + a, y + b, kl);
      }
  for (int r = 0; r < 17; r++)  // de wagen voor alles langs
    for (int c = 0; c < 34; c++) {
      uint32_t k;
      int x = wx + c;
      if (x >= 0 && x < 128 && wagen(c, r, t < 3000 ? t : 0u, &k)) zet(x, BLUS_H - 17 + r, k);
    }
}
