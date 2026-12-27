// Emoji.h - pixel-emoji (7x7) voor eigen berichten (versie 5.2, 13 dec).
// Op de telefoon typ of kies je een echte emoji; de lichtkrant zet die om naar een eigen teken (0x80 + nummer)
// en tekent er een gekleurd plaatje van. Een emoji is 8 pixels breed (7 + 1 ruimte), een letter 6 (5 + 1).
// De tabel hieronder komt uit emoji_bron.py (zelfde plaatjes als in de telefoon-app).
#pragma once
#include <stdint.h>
#include <string.h>

// ---- gemaakt door emoji_bron.py, niet met de hand aanpassen ----
#define EMOJI_AANTAL 35
// kleuren: letter, r, g, b
const char EMOJI_LETTERS[] = "RrOYNGgBbWSPV";
const uint8_t EMOJI_RGB[][3] = {{230, 25, 35}, {150, 0, 15}, {255, 120, 0}, {255, 200, 0}, {150, 75, 20}, {40, 200, 50}, {0, 120, 30}, {40, 100, 255}, {110, 190, 255}, {235, 235, 235}, {140, 140, 155}, {255, 100, 180}, {170, 70, 255}};
const char *const EMOJI_SPR[EMOJI_AANTAL][7] = {
    {".RR.RR.", "RRRRRRR", "RRRRRRR", "RRRRRRR", ".RRRRR.", "..RRR..", "...R..."},  // hart
    {".YYYYY.", "YYYYYYY", "YY.Y.YY", "YYYYYYY", "Y.YYY.Y", "YY...YY", ".YYYYY."},  // lach
    {".YYYYY.", "YYYYYYY", "Y..Y..Y", "bYYYYYb", "b.....b", "YY...YY", ".YYYYY."},  // lachtranen
    {".YYYYY.", "RYRYRYR", "RRRYRRR", "YRYYYRY", "Y.YYY.Y", "YY...YY", ".YYYYY."},  // verliefd
    {".YYYYY.", "YYYYYYY", "BBBBBBB", "YBBYBBY", "Y.YYY.Y", "YY...YY", ".YYYYY."},  // cool
    {".YYYYY.", "YYYYYYY", "YY.Y.YY", "YbYYYYY", "Yb...YY", "Y.YYY.Y", ".YYYYY."},  // verdrietig
    {".RRRRR.", "R.RRR.R", "RR.R.RR", "RRRRRRR", "RR...RR", "R.RRR.R", ".RRRRR."},  // boos
    {".YYYYY.", "YYYYYYY", "Y.YYY.Y", "YYYYYYY", "YY...YY", "YY...YY", ".YYYYY."},  // verbaasd
    {".YYYYY.", "YYYYYYY", "YY.Y..Y", "YYYYYYY", "Y.YYY.Y", "YY...YY", ".YYYYY."},  // knipoog
    {"..Y....", "..YY...", ".YYY...", "BYYYYYY", "BYYYYY.", "BYYYYYY", "BYYYYY."},  // duim
    {".P..V.Y", "...Y...", "Y.G..B.", "..OO..P", ".OOO...", "OOO.G..", "OO....."},  // feest
    {".Y.Y.Y.", ".W.W.W.", "PPPPPPP", "WPWPWPW", "NNNNNNN", "NNNNNNN", "SSSSSSS"},  // taart
    {".R...R.", "..R.R..", "BBBRBBB", "BBBRBBB", "RRRRRRR", "BBBRBBB", "BBBRBBB"},  // cadeau
    {"...Y...", "..GGG..", ".GRGGG.", "..GGG..", ".GGGBG.", "GGYGGGG", "...N..."},  // kerstboom
    {"...Y...", "...Y...", "YYYYYYY", ".YYYYY.", "..YYY..", ".YY.YY.", ".Y...Y."},  // ster
    {"Y..Y..Y", ".Y...Y.", "..OOO..", "YYOOOYY", "..OOO..", ".Y...Y.", "Y..Y..Y"},  // zon
    {"..SSS..", ".SSSSS.", "SSSSSSS", ".SSSSS.", ".B..B..", "B..B..B", "..B..B."},  // regen
    {"...b...", ".b.b.b.", "..bbb..", "bbbWbbb", "..bbb..", ".b.b.b.", "...b..."},  // sneeuwvlok
    {"....YY.", "...YY..", "..YY...", ".YYYYY.", "...YY..", "..YY...", ".YY...."},  // bliksem
    {"...R...", "..RR...", "..ROR.R", ".RROORR", "RROYYOR", "ROYYYOR", ".ROYOR."},  // vuur
    {".B.R...", "YYYYYY.", "YYRYYbY", "YRRRYbY", "YYRYYYY", "YYYYYYY", ".S...S."},  // ambulance
    {"SSSSSB.", "RRRRRR.", "RRRRRbb", "RRRRRbR", "WWWWWWW", "RRRRRRR", ".S...S."},  // brandweer
    {"..BR...", ".WWWWW.", ".WbWbW.", "WWWWWWW", "BBBBRRR", "WWWWWWW", ".S...S."},  // politie
    {"SSSSSSS", "...S...", "..YYYY.", "Y.YYbbY", "YYYYYYY", "..YYYY.", ".SSSSS."},  // helikopter
    {"...Y...", "..YYY..", ".YYYYY.", ".YYYYY.", ".YYYYY.", "YYYYYYY", "...O..."},  // bel
    {"..SSS..", ".SSSSS.", "..WOW..", "..WWW..", ".WWWWW.", "WWWWWWW", ".WWWWW."},  // sneeuwpop
    {"NNNNNNN", "YRYYYRY", ".YYYRY.", ".YRYYY.", "..YRY..", "...Y...", "......."},  // pizza
    {".WW.WW.", "WWWWWWW", "WW...WW", ".W...W.", "WWW.WWW", "WWWWWWW", ".WW.WW."},  // voetbal
    {"NN...NN", "NWWWWWN", "NW.W.WN", ".WWWWW.", ".WW.WW.", "..WPW..", "...P..."},  // hond
    {"..VVVVV", "..V...V", "..V...V", "..V...V", "VVV.VVV", "VVV.VVV", "......."},  // muziek
    {"..YYY..", ".YY....", "YY.....", "YY.....", "YY.....", ".YY....", "..YYY.."},  // maan
    {"..RRR..", ".ROOOR.", "ROYYYOR", "OYG.GYO", "YGB.BGY", "GB...BG", "B.....B"},  // regenboog
    {"...N...", "..NNN..", ".NNNNN.", ".NWNWN.", "NNNNNNN", "NNNNNNN", "NNNNNNN"},  // drol
    {"....GG.", "...GVV.", "..VVVV.", ".VVVVV.", "VVVVV..", "VVVV...", ".VV...."},  // aubergine
    {".......", "PP.....", "PPPPPPR", "PPPPPPR", "PP.....", ".......", "......."},  // piemel
};
// unicode -> nummer (de eerste per emoji is de 'echte', die gaat ook terug naar de telefoon)
const uint32_t EMOJI_ECHT[EMOJI_AANTAL] = {0x2764, 0x1F600, 0x1F602, 0x1F60D, 0x1F60E, 0x1F622, 0x1F621, 0x1F62E, 0x1F609, 0x1F44D, 0x1F389, 0x1F382, 0x1F381, 0x1F384, 0x2B50, 0x2600, 0x1F327, 0x2744, 0x26A1, 0x1F525, 0x1F691, 0x1F692, 0x1F693, 0x1F681, 0x1F514, 0x26C4, 0x1F355, 0x26BD, 0x1F436, 0x1F3B5, 0x1F319, 0x1F308, 0x1F4A9, 0x1F346, 0x2970};
const uint32_t EMOJI_CP[] = {0x2600, 0x2603, 0x2614, 0x2639, 0x263A, 0x26A1, 0x26BD, 0x26C4, 0x26C8, 0x2728, 0x2744, 0x2763, 0x2764, 0x2970, 0x2B50, 0x1F308, 0x1F319, 0x1F31B, 0x1F31C, 0x1F31E, 0x1F31F, 0x1F326, 0x1F327, 0x1F328, 0x1F329, 0x1F346, 0x1F355, 0x1F370, 0x1F381, 0x1F382, 0x1F384, 0x1F389, 0x1F38A, 0x1F3B5, 0x1F3B6, 0x1F415, 0x1F436, 0x1F44D, 0x1F493, 0x1F495, 0x1F496, 0x1F497, 0x1F498, 0x1F499, 0x1F49A, 0x1F49B, 0x1F49C, 0x1F49D, 0x1F49E, 0x1F4A9, 0x1F514, 0x1F525, 0x1F600, 0x1F601, 0x1F602, 0x1F603, 0x1F604, 0x1F609, 0x1F60A, 0x1F60D, 0x1F60E, 0x1F618, 0x1F61C, 0x1F61E, 0x1F620, 0x1F621, 0x1F622, 0x1F625, 0x1F62D, 0x1F62E, 0x1F62F, 0x1F631, 0x1F632, 0x1F641, 0x1F642, 0x1F681, 0x1F691, 0x1F692, 0x1F693, 0x1F694, 0x1F6A8, 0x1F923, 0x1F92C, 0x1F970, 0x1F973, 0x1F9C1, 0x1F9E1};
const uint8_t EMOJI_NR[] = {15, 25, 16, 5, 1, 18, 27, 25, 18, 14, 17, 0, 0, 34, 14, 31, 30, 30, 30, 15, 14, 16, 16, 17, 18, 33, 26, 11, 12, 11, 13, 10, 10, 29, 29, 28, 28, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 32, 24, 19, 1, 1, 2, 1, 1, 8, 1, 3, 4, 3, 8, 5, 6, 6, 5, 5, 5, 7, 7, 7, 7, 5, 1, 23, 20, 21, 22, 22, 22, 2, 6, 3, 10, 11, 0};
// ---- einde gemaakte tabel ----


// nummer van een emoji (0..EMOJI_AANTAL-1), of 255 als we hem niet kennen
inline uint8_t emojiVanCp(uint32_t cp) {
  int lo = 0, hi = (int)(sizeof(EMOJI_CP) / sizeof(EMOJI_CP[0])) - 1;
  while (lo <= hi) {
    int m = (lo + hi) / 2;
    if (EMOJI_CP[m] == cp) return EMOJI_NR[m];
    if (EMOJI_CP[m] < cp) lo = m + 1; else hi = m - 1;
  }
  return 255;
}
inline bool isEmoji(unsigned char c) { return c >= 0x80 && c < 0x80 + EMOJI_AANTAL; }
// breedte van een teken op grootte 1, met de ruimte erachter
inline uint8_t tekenStap(unsigned char c) { return isEmoji(c) ? 8 : 6; }
// breedte van een stuk tekst met emoji (zonder de laatste ruimte)
inline int16_t berichtBreedte(const char *s, uint8_t sz, int n = -1) {
  int w = 0, i = 0;
  for (; s[i] && (n < 0 || i < n); i++) w += tekenStap((unsigned char)s[i]);
  return i ? (w - 1) * sz : 0;
}

// Tekens die op de lichtkrant niet bestaan maar er wel op lijken (U+00C0..U+00FF)
static const char LATIJN1[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
static const char LATIJN2[] = "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";  // U+0100..U+017F

// Tekst van de telefoon (UTF-8) omzetten naar wat de lichtkrant kan tekenen: gewone letters, Enter,
// teken 3 (hartje in tekstkleur), en emoji als 0x80 + nummer. Accenten gaan eraf. Onbekende emoji en
// onzichtbare tekens (huidskleur, U+FE0F) vallen weg; andere onbekende tekens worden een '?'.
inline void utf8NaarIntern(const char *bron, size_t lengte, char *doel, size_t n) {
  size_t j = 0, i = 0;
  const unsigned char *b = (const unsigned char *)bron;
  while (i < lengte && j < n - 1) {
    unsigned char c = b[i];
    if (c < 0x80) {
      i++;
      if (c == '\r') continue;
      if (c == '\n' || c == 3 || c >= 32) doel[j++] = (c == 127) ? '?' : c;
      else doel[j++] = '?';
      continue;
    }
    int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : -1;
    if (extra < 0) { i++; continue; }  // los vervolgbyte
    if (i + extra >= lengte) break;    // afgekapt einde
    uint32_t cp = c & (extra == 3 ? 0x07 : extra == 2 ? 0x0F : 0x1F);
    bool goed = true;
    for (int k = 1; k <= extra; k++) {
      if ((b[i + k] & 0xC0) != 0x80) { goed = false; break; }
      cp = (cp << 6) | (b[i + k] & 0x3F);
    }
    if (!goed) { i++; continue; }
    i += 1 + extra;
    uint8_t e = emojiVanCp(cp);
    if (cp == 0x3B5 && i + 2 < lengte && b[i] == 0xE2 && b[i + 1] == 0xA5 && b[i + 2] == 0xB0) continue;  // epsilon voor de pijl: samen een emoji
    if (e != 255) doel[j++] = (char)(0x80 + e);
    else if (cp == 0x2665 || cp == 0x2661) doel[j++] = 3;  // hartje in de kleur van de tekst
    else if (cp >= 0xC0 && cp <= 0xFF) doel[j++] = LATIJN1[cp - 0xC0];
    else if (cp == 0x2018 || cp == 0x2019) doel[j++] = '\'';
    else if (cp == 0x201C || cp == 0x201D) doel[j++] = '"';
    else if (cp >= 0x2010 && cp <= 0x2015) doel[j++] = '-';
    else if (cp >= 0x100 && cp <= 0x17F) doel[j++] = LATIJN2[cp - 0x100];  // zoals in Erdogan, Dvorak en Lodz (5.61)
    else if (cp == 0x2026 || cp == 0x20AC) for (const char *q = cp == 0x2026 ? "..." : "EUR "; *q && j < n - 1;) doel[j++] = *q++;
    else if (cp == 0xFE0F || cp == 0xFE0E || cp == 0x200D || (cp >= 0x1F3FB && cp <= 0x1F3FF) || cp == 0x20E3) continue;
    else if (cp >= 0x1F000 || (cp >= 0x2190 && cp <= 0x2BFF) || (cp >= 0xE0000)) continue;  // andere emoji
    else if (cp == 0xA0) doel[j++] = ' ';
    else doel[j++] = '?';
  }
  doel[j] = 0;
}

// Terug naar UTF-8 (voor de telefoon-app: "nu op het scherm")
inline void internNaarUtf8(const char *s, char *doel, size_t n) {
  size_t j = 0;
  for (; *s && j < n - 1; s++) {
    unsigned char c = *s;
    if (!isEmoji(c)) { doel[j++] = c; continue; }
    uint32_t cp = EMOJI_ECHT[c - 0x80];
    if (cp >= 0x10000) {
      if (j + 4 >= n) break;
      doel[j++] = 0xF0 | (cp >> 18); doel[j++] = 0x80 | ((cp >> 12) & 63); doel[j++] = 0x80 | ((cp >> 6) & 63); doel[j++] = 0x80 | (cp & 63);
    } else {
      if (j + 3 >= n) break;
      doel[j++] = 0xE0 | (cp >> 12); doel[j++] = 0x80 | ((cp >> 6) & 63); doel[j++] = 0x80 | (cp & 63);
    }
  }
  doel[j] = 0;
}

// Een emoji tekenen op (x, y), elke pixel sz x sz groot. G = het scherm (Scherm128).
template <class G>
void tekenEmoji(G *g, unsigned char c, int16_t x, int16_t y, uint8_t sz) {
  if (!isEmoji(c)) return;
  const char *const *spr = EMOJI_SPR[c - 0x80];
  for (int r = 0; r < 7; r++)
    for (int k = 0; k < 7; k++) {
      char ch = spr[r][k];
      if (ch == '.') continue;
      const char *p = strchr(EMOJI_LETTERS, ch);
      if (!p) continue;
      const uint8_t *rgb = EMOJI_RGB[p - EMOJI_LETTERS];
      uint16_t kl = g->color565(rgb[0], rgb[1], rgb[2]);
      if (sz == 1) g->drawPixel(x + k, y + r, kl);
      else g->fillRect(x + k * sz, y + r * sz, sz, sz, kl);
    }
}
