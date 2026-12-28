// Yuki.h - het huisdier op het scherm (versie 5.65): Yuki, de hond. Ze komt vanzelf langs en reageert zelf; verzorgen hoeft niet (5.72).
// De plaatjes staan in YukiPlaatjes.h (in het flashgeheugen). Elk puntje van haar helft wordt in een keer geschreven (hond of
// achtergrond), dus ook zonder buffer flikkert er niets. Aan werkgeheugen: 128 bytes voor de regen en 512 voor de letters ernaast.
// Hoort bij 03_Lichtkrant.ino en wordt daar na Extras2.h ingevoegd.
#pragma once
#include "YukiPlaatjes.h"

#define YUKI_Y 0            // ze is (bijna) zo hoog als het scherm; de onderste rij is de vloer
#define YUKI_THUIS 2        // waar ze gaat zitten
#define YUKI_BEZOEK_MS 20000UL
#define YUKI_POST_MS 3800UL  // zo lang doet ze over het brengen van een bericht
#define YUKI_POST_X 34
uint8_t animSoortNu(uint8_t &sterkte, bool &nacht);  // voor de regen op haar scherm (verderop)
enum YukiDoe : uint8_t { YD_BEZOEK, YD_ALARM, YD_DANS, YD_BRIEF };
enum YukiStrook : uint8_t { YS_NIETS, YS_NOTEN, YS_UITROEP };

// Wat je zelf kunt instellen (5.75). Volgorde: plek, klok, weer, muziek ernaast, hoofddeksel, paraplukleur, vloer, drukte, dansen, meldingen.
enum { YI_KANT, YI_KLOK, YI_WEER, YI_MUZ, YI_HOED, YI_PLU, YI_VLOER, YI_DRUK, YI_DANS, YI_MELD, YI_AANTAL };
static const char *const YI_KEY[YI_AANTAL] = {"kant", "kl", "wr", "mz", "hd", "pk", "vl", "dr", "dn", "ml"};
static const uint8_t YI_MAX[YI_AANTAL] = {1, 1, 1, 2, 4, 3, 2, 2, 1, 1};
static const uint8_t YI_STD[YI_AANTAL] = {0, 1, 1, 1, 0, 0, 0, 1, 1, 1};

struct YukiStaat {
  bool geladen = false;
  uint8_t stand = 1;            // 0 uit, 1 af en toe, 2 vaak, 3 altijd (in plaats van de klok)
  YukiDoe doe = YD_BEZOEK;
  uint32_t doeStart = 0, doeTot = 0;  // loopt er iets (millis)
  uint32_t vorigBezoek = 0;
  uint8_t alarm = 0;                  // dienst van de melding waar ze op reageert
  uint8_t post = 1;                   // eigen berichten eerst door haar laten brengen
  uint8_t o[YI_AANTAL] = {0, 1, 1, 1, 0, 0, 0, 1, 1, 1};
} yk;
int yukiOx() { return yk.o[YI_KANT] ? 64 : 0; }  // linkerkant van haar helft

void yukiLaad() {
  if (yk.geladen) return;
  yk.geladen = true;
  Preferences p;
  if (!p.begin("yuki", true)) return;
  yk.stand = p.getUChar("st", 1);
  yk.post = p.getUChar("po", 1);
  for (int i = 0; i < YI_AANTAL; i++) yk.o[i] = min(p.getUChar(YI_KEY[i], YI_STD[i]), YI_MAX[i]);
  p.end();
}
void yukiBewaar() {
  Preferences p;
  if (!p.begin("yuki", false)) { opslagCheck(0); return; }
  opslagCheck(p.putUChar("st", yk.stand));
  opslagCheck(p.putUChar("po", yk.post));
  for (int i = 0; i < YI_AANTAL; i++) opslagCheck(p.putUChar(YI_KEY[i], yk.o[i]));
  p.end();
}
// Muziek naast haar (mini-plaat of hoes): dan gaat haar scherm voor het muziekscherm.
bool yukiBijMuziek() {
  yukiLaad();
  return yk.stand && yk.o[YI_MUZ] && muziekToon() && !rijAan() && !nachtRoodNu();
}
bool yukiWilHoes() { return yk.stand && yk.o[YI_MUZ] == 2; }  // het ophalen bewaart dan ook het plaatje
bool yukiActie(uint32_t nu) {
  if (yk.doeTot && (int32_t)(yk.doeTot - nu) <= 0) yk.doeTot = 0;  // voorbij is voorbij, ook na weken (millis loopt rond)
  if (yk.doe == YD_BRIEF && !bericht.actief) yk.doeTot = 0;  // bericht gestopt: dan ook niets te brengen
  return yk.doeTot;
}
void yukiStart(YukiDoe doe, uint32_t nu, uint32_t ms) {
  yk.doe = doe;
  yk.doeStart = nu;
  yk.doeTot = nu + ms;
  if (!yk.doeTot) yk.doeTot = 1;
  schermOpnieuw = true;
}
// Vanuit startBericht: staat ze aan, dan komt ze het bericht eerst brengen. Het bericht blijft daarna even lang staan.
void yukiPost() {
  yukiLaad();
  if (!yk.stand || !yk.post || heeftHuidig) return;
  yukiStart(YD_BRIEF, millis(), YUKI_POST_MS);
  if (bericht.duurMs) bericht.duurMs += YUKI_POST_MS;
}
bool yukiPostBezig(uint32_t nu) { return yukiActie(nu) && yk.doe == YD_BRIEF; }

// Alleen aangeroepen als er verder niets op het scherm hoeft: is het tijd voor Yuki?
bool yukiRust(uint32_t nu) {
  yukiLaad();
  if (!yk.stand || geenVerbindingScherm()) return false;
  if (yk.stand == 3) return true;
  if (yukiActie(nu)) return true;
  if (nu - yk.vorigBezoek < (yk.stand == 2 ? 120000UL : 300000UL)) return false;
  yk.vorigBezoek = nu;
  yukiStart(YD_BEZOEK, nu, YUKI_BEZOEK_MS);
  return true;
}

// Elke ronde vanuit loop() (5.66): na een melding spitst ze haar oren, en begint er muziek dan danst ze even.
// Staat ze uit, of is het nacht, dan niets.
void yukiStap(uint32_t nu) {
  static bool melding = false, muziekAanwas = false;
  static uint8_t dienst = 0;
  static uint32_t gedanst = 0;
  yukiLaad();
  bool mag = yk.stand && !isNacht() && !yukiActie(nu);
  if (yk.doe == YD_BEZOEK) mag = yk.stand && !isNacht();  // een gewoon bezoek mag onderbroken worden
  if (heeftHuidig) {
    melding = true;
    dienst = huidig.dienst;
  } else if (melding) {
    melding = false;
    if (mag && yk.o[YI_MELD]) { yk.alarm = dienst; yukiStart(YD_ALARM, nu, 8000); }
  }
  bool muz = muziekSpeelt();
  if (muz && !muziekAanwas && mag && yk.o[YI_DANS] && !heeftHuidig && (!gedanst || nu - gedanst > 600000UL)) {  // hooguit om de 10 minuten
    gedanst = nu | 1;
    yukiStart(YD_DANS, nu, 10000);
  }
  muziekAanwas = muz;
}

// ===================================================================== tekenen
uint16_t yukiKleur(uint8_t r, uint8_t g, uint8_t b, bool rood) {
  if (rood) return rgb((uint8_t)((r * 3 + g * 6 + b) / 14), 0, 0);  // nachtrood: alleen rood, en zachter
  return rgb(r, g, b);
}
// ---------- regen en paraplu (5.72)
// Elke kolom van het scherm heeft hooguit één druppel; hier staat waar die nu is (-99 = geen). 128 bytes, meer kost de regen niet.
int8_t yukiDrup[128];
#define YUKI_SCHERM_R 30  // halve breedte van de paraplu
int yukiSchermX() { return yukiOx() + YUKI_THUIS + YUKI_KRUIN[YB_IDLE][0]; }  // midden boven haar kop
int yukiSchermBoven(int dx) {  // eerste rij van het doek in deze kolom (13 = de onderrand)
  float u = (float)dx / YUKI_SCHERM_R;
  return 13 - (int)(12.0f * sqrtf(1.0f - u * u));
}
void yukiRegenStap(uint32_t nu, uint8_t sterkte) {  // sterkte 0 = droog
  for (int x = 0; x < 128; x++) {
    uint32_t h = (uint32_t)(x + 7) * 2654435761u;
    if ((h >> 8) % 8 >= (sterkte ? 1u + sterkte : 0u)) { yukiDrup[x] = -99; continue; }  // 1/4, 3/8 of de helft van de kolommen
    uint32_t stap = 22 + (h >> 16) % 14;  // ms per rij
    yukiDrup[x] = (int8_t)((int)((nu / stap + (h >> 20)) % 84) - 8);
  }
}
// Kleur van de regen op dit punt, of zwart. Onder de paraplu komt niets: daar houdt het doek de druppels tegen.
uint16_t yukiNatPunt(int x, int y, bool paraplu, bool rood) {
  int top = 64;
  if (paraplu && abs(x - yukiSchermX()) <= YUKI_SCHERM_R) {
    top = yukiSchermBoven(x - yukiSchermX());
    for (int n = x - 1; n <= x + 1; n += 2)  // spetters waar ernaast een druppel op het doek slaat
      if (y == top - 1 && yukiDrup[n] >= top - 1 && yukiDrup[n] < top + 5) return yukiKleur(150, 190, 255, rood);
  }
  int d = y - yukiDrup[x];
  if (yukiDrup[x] != -99 && d <= 0 && d > -3 && y < top) return d ? yukiKleur(0, 40, 110, rood) : yukiKleur(60, 120, 255, rood);
  if (y == 62 && top == 64)  // spat op de vloer
    for (int n = x - 1; n <= x + 1; n += 2)
      if (n >= 0 && n < 128 && yukiDrup[n] >= 62 && yukiDrup[n] < 68) return yukiKleur(60, 110, 200, rood);
  return ZWART;
}
// De paraplu: een bol doek met banen en een schulprand, met de stok achter haar tot op de grond
uint16_t yukiParapluPunt(int x, int y, bool rood) {
  int cx = yukiSchermX(), dx = x - cx;
  if (abs(dx) <= YUKI_SCHERM_R && y <= 13 && y >= yukiSchermBoven(dx)) {
    int schulp = (dx + YUKI_SCHERM_R + 100 * 8) % 8;  // zes boogjes langs de onderrand
    if ((y == 13 && schulp >= 2 && schulp <= 6) || (y == 12 && schulp >= 3 && schulp <= 5)) return ZWART;
    int half = max(1, (int)(YUKI_SCHERM_R * sqrtf(1.0f - (13 - y) * (13 - y) / 144.0f)));
    int baan = (dx * 6 / (half + 1) + 6) / 2;  // de banen lopen samen in de punt
    static const uint8_t PLU[4][2][3] = {{{230, 50, 60}, {40, 90, 230}}, {{255, 200, 0}, {240, 110, 20}},
                                          {{255, 80, 160}, {150, 50, 220}}, {{40, 180, 80}, {230, 230, 230}}};
    const uint8_t *c = PLU[yk.o[YI_PLU]][baan & 1];
    return yukiKleur(c[0], c[1], c[2], rood);
  }
  if (dx == 0 && (y == 0 || (y > 11 && y < 63))) return yukiKleur(170, 170, 170, rood);  // punt en stok
  return ZWART;
}

// De vloer: een streep, gras of niets
uint16_t yukiVloer(int x, int y, bool rood) {
  if (yk.o[YI_VLOER] == 0 && y == 63) return yukiKleur(60, 40, 25, rood);
  if (yk.o[YI_VLOER] == 1) {
    if (y == 63) return yukiKleur(30, 110, 30, rood);
    if (y == 62 && (x * 7) % 5 < 2) return yukiKleur(50, 150, 40, rood);
    if (y == 61 && (x * 11) % 13 == 0) return yukiKleur(50, 150, 40, rood);
  }
  return ZWART;
}
// Muzieknoten of een uitroepteken, in de hoeken naast haar kop (5.75: geen aparte strook meer, ze is zo hoog als het scherm)
uint8_t yukiTeken = 0;  // YukiStrook
int yukiTekenStap = 0;
uint16_t yukiTekenPunt(int lx, int y, bool rood) {
  if (yukiTeken == YS_NOTEN)
    for (int i = 0; i < 2; i++) {
      int x = lx - (i ? 54 : 2), r = y - (9 - (yukiTekenStap + i * 5) % 9);
      if ((x >= 0 && x <= 1 && r >= 4 && r <= 5) || (x == 2 && r >= 0 && r <= 4) || (x >= 3 && x <= 4 && r == 1)) return yukiKleur(30, 215, 96, rood);
    }
  if (yukiTeken == YS_UITROEP && lx >= 3 && lx <= 5 && ((y >= 2 && y <= 10) || (y >= 13 && y <= 14))) return yukiKleur(255, 220, 0, rood);
  return ZWART;
}
// Wat er achter haar staat: de vloer, de paraplu en de regen
uint16_t yukiAchter(int x, int y, bool paraplu, bool rood) {
  uint16_t k = yukiVloer(x, y, rood);
  if (k != ZWART) return k;
  k = yukiTekenPunt(x - yukiOx(), y, rood);
  if (k != ZWART) return k;
  if (paraplu) {
    k = yukiParapluPunt(x, y, rood);
    if (k != ZWART) return k;
  }
  return yukiNatPunt(x, y, paraplu, rood);
}
// Hoofddeksels (5.75). Elke letter is een kleur; onderaan staat de rij die op haar kruin komt.
struct YukiHoed { uint8_t w, h; int8_t dx, onder; const char *p; };
static const YukiHoed YUKI_HOEDEN[4] = {
    {7, 3, 5, 3, "rr...rr" "rrryrrr" "rr...rr"},                                                // strik bij haar oor
    {9, 5, 0, 1, "y...y...y" "y..yyy..y" "yy.yyy.yy" "yyyyyyyyy" "yryybyyry"},                  // kroon
    {11, 7, 0, 2, "........www" "......rrwww" "....rrrrr.." "...rrrrrr.." "..rrrrrrr.." "wwwwwwwwwww" "wwwwwwwwwww"},  // kerstmuts
    {13, 5, 1, 2, "...bbbbbb...." "..bbbbbbbb..." ".bbbbwwbbbb.." ".bbbbbbbbbb.." ".bbbbbbbbbbbb"},           // pet
};
char yukiHoedPunt(int i, int r, int kx, int ky) {
  if (!yk.o[YI_HOED]) return '.';
  const YukiHoed &h = YUKI_HOEDEN[yk.o[YI_HOED] - 1];
  int x = i - (kx + h.dx - h.w / 2), y = r - (ky + h.onder - h.h + 1);
  return x >= 0 && y >= 0 && x < h.w && y < h.h ? h.p[y * h.w + x] : '.';
}
// Een beeld regel voor regel uitpakken
struct YukiLezer {
  const YukiBeeld *b;
  const uint8_t *d;
  int over;
  uint8_t c, rij[YB_W];
  void begin(int beeld) { b = &YUKI_BEELD[beeld]; d = YUKI_DATA + b->start; over = 0; c = 0; }
  void regel(int r) {  // van boven naar beneden aanroepen
    memset(rij, 0, sizeof(rij));
    if (r < b->y || r >= b->y + b->h) return;
    for (int i = 0; i < b->w; i++) {
      if (!over) { over = (*d >> 4) + 1; c = *d & 15; d++; }
      over--;
      rij[b->x + i] = c;
    }
  }
};
// vorig >= 0: een tussenbeeld, half het vorige en half het nieuwe (5.75), zodat de overgang minder schokt
void yukiVak(int beeld, int px, bool paraplu, bool tong, bool rood, int breed = 64, bool brief = false, int vorig = -1) {
  bool hoed = isJarig();
  int ox = breed > 64 ? 0 : yukiOx();  // bij het bezorgen is het hele scherm van haar
  int kx = YUKI_KRUIN[beeld][0], ky = YUKI_KRUIN[beeld][1];
  bool opzij = beeld >= YB_RUNNING_RIGHT && beeld < YB_RUNNING_LEFT;
  int bx = kx + (opzij ? 14 : 0), by = ky + (opzij ? 15 : 18);  // waar haar bek zit
  uint16_t pal[16];
  for (int i = 0; i < 15; i++) pal[i + 1] = yukiKleur(YUKI_PAL[i][0], YUKI_PAL[i][1], YUKI_PAL[i][2], rood);
  static YukiLezer nieuw, oud;
  nieuw.begin(beeld);
  if (vorig >= 0) oud.begin(vorig);
  for (int y = 0; y < 63 + 1; y++) {
    int r = y - YUKI_Y;
    nieuw.regel(r);
    if (vorig >= 0) oud.regel(r);
    for (int x = 0; x < breed; x++) {
      int i = x - px;
      bool in = i >= 0 && i < YB_W;
      uint16_t k = in && nieuw.rij[i] ? pal[nieuw.rij[i]] : yukiAchter(ox + x, y, paraplu, rood);
      if (vorig >= 0 && in && oud.rij[i] != nieuw.rij[i]) {
        uint16_t a = oud.rij[i] ? pal[oud.rij[i]] : yukiAchter(ox + x, y, paraplu, rood);
        k = (uint16_t)(((a & 0xF7DE) >> 1) + ((k & 0xF7DE) >> 1));
      }
      if (tong && i >= 27 && i <= 29 && r >= 31 && r <= 34) k = yukiKleur(255, 60, 110, rood);  // hijgen
      if (hoed && r <= ky && r >= ky - 9) {  // feesthoedje: een puntmuts met strepen en een pluim
        int h = ky - r, half = (8 - h) / 2;
        if (h == 9) { if (i == kx) k = yukiKleur(255, 255, 255, rood); }
        else if (abs(i - kx) <= half) k = h % 3 == 1 ? yukiKleur(255, 210, 0, rood) : yukiKleur(220, 40, 200, rood);
      } else if (!hoed) {
        char c = yukiHoedPunt(i, r, kx, ky);
        if (c == 'r') k = yukiKleur(225, 30, 40, rood);
        else if (c == 'y') k = yukiKleur(255, 200, 0, rood);
        else if (c == 'w') k = yukiKleur(235, 235, 235, rood);
        else if (c == 'b') k = yukiKleur(40, 90, 220, rood);
      }
      if (brief && abs(i - bx) <= 4 && r >= by && r < by + 6) {  // de brief in haar bek
        bool rand = abs(i - bx) == 4 || r == by || r == by + 5 || abs(i - bx) == 4 - (r - by) * 2;
        k = abs(i - bx) <= 1 && (r == by + 2 || r == by + 3) ? yukiKleur(230, 30, 40, rood) : rand ? yukiKleur(130, 140, 160, rood) : yukiKleur(255, 255, 255, rood);
      }
      scherm->drawPixel(ox + x, y, k);
    }
  }
}
// stil zitten: de tijden uit animaties.json, en daarna even rust in plaats van meteen opnieuw
int yukiStil(uint32_t t) {
  static const uint16_t MS[6] = {280, 110, 110, 140, 140, 320};
  t %= 3100;
  for (int i = 0; i < 6; i++) {
    if (t < MS[i]) return YB_IDLE + i;
    t -= MS[i];
  }
  return YB_IDLE;
}
// welk beeld van een reeks hoort bij tijd t; de tijden per beeld komen uit animaties.json
int yukiBeeld(int begin, int n, uint16_t stap, uint16_t laatste, uint32_t t) {
  uint32_t i = t % ((uint32_t)stap * (n - 1) + laatste) / stap;
  return begin + (i < (uint32_t)n ? i : n - 1);
}
// De andere helft: klok, weer en een mini-plaat of albumhoes. De letters staan als masker van 1 bit per punt klaar (512 bytes),
// zodat de regen ertussendoor kan vallen zonder zwarte vlakken om de tekst.
GFXcanvas1 &yukiDoek() {
  static GFXcanvas1 doek(64, 64);
  return doek;
}
struct YukiInfo {
  int16_t weerY = 18, icoX = 0;
  int8_t ico = -1;      // weerplaatje, -1 = geen weer
  uint8_t muz = 0;      // 0 = niets, 1 = plaat, 2 = hoes
  float cs = 1, sn = 0;  // stand van de plaat
} yi;
#define YUKI_MZ_X 15  // de mini-plaat of hoes: 34x34
#define YUKI_MZ_Y 27
uint16_t yukiMuziekPunt(int x, int y, bool rood) {  // x, y binnen het vak van 34x34
  bool bekend = hoesWil && hoesIs == hoesWil;
  if (yi.muz == 2 && bekend && hoesEcht && hoesBeeld) {
    if (x < 1 || y < 1 || x > 32 || y > 32) return ZWART;
    uint16_t k = woordLees16(hoesBeeld, (size_t)(y - 1) * 2 * 64 + (x - 1) * 2);
    return k;
  }
  float dx = x - 16.5f, dy = y - 16.5f, r2 = dx * dx + dy * dy;
  if (r2 > 17.0f * 17.0f) return ZWART;
  if (r2 < 2.0f) return ZWART;  // het gat
  if (r2 < 49.0f) {             // het etiket, in de kleur van de hoes
    float stip = (dx - 4 * yi.cs) * (dx - 4 * yi.cs) + (dy - 4 * yi.sn) * (dy - 4 * yi.sn);
    if (stip < 2.0f) return yukiKleur(255, 255, 255, rood);
    return bekend ? yukiKleur(hoesR, hoesG, hoesB, rood) : yukiKleur(30, 215, 96, rood);
  }
  float dwars = dx * yi.sn - dy * yi.cs;
  if (dwars * dwars < r2 * 0.05f) return yukiKleur(110, 110, 125, rood);  // de glans draait mee
  if ((r2 > 120 && r2 < 140) || (r2 > 210 && r2 < 235)) return yukiKleur(65, 65, 75, rood);  // groeven
  return yukiKleur(35, 35, 42, rood);
}
void yukiRechts(bool rood) {
  GFXcanvas1 &d = yukiDoek();
  uint16_t klok = rood ? rgb(150, 0, 0) : rgb(themaNu.t1[0], themaNu.t1[1], themaNu.t1[2]);
  uint16_t weerK = yukiKleur(230, 230, 230, rood);
  int ix = 64 - yukiOx();
  for (int y = 0; y < 64; y++)
    for (int x = 0; x < 64; x++) {
      uint16_t k = yukiVloer(ix + x, y, rood);
      if (k == ZWART && d.getPixel(x, y)) k = y < 16 ? klok : weerK;
      if (k == ZWART && yi.ico >= 0 && x >= yi.icoX && x < yi.icoX + 9 && y >= yi.weerY && y < yi.weerY + 7) {
        char c = WEER_ICO[yi.ico][y - yi.weerY][x - yi.icoX];
        if (c != '.') k = c == 'Z' ? yukiKleur(255, 200, 0, rood) : c == 'M' ? yukiKleur(230, 230, 180, rood) : c == 'D' ? yukiKleur(60, 140, 255, rood)
                          : c == 'S' ? yukiKleur(255, 255, 255, rood) : yukiKleur(150, 150, 160, rood);
      }
      if (k == ZWART && yi.muz && x >= YUKI_MZ_X && x < YUKI_MZ_X + 34 && y >= YUKI_MZ_Y && y < YUKI_MZ_Y + 34) k = yukiMuziekPunt(x - YUKI_MZ_X, y - YUKI_MZ_Y, rood);
      if (k == ZWART) k = yukiNatPunt(ix + x, y, false, rood);
      scherm->drawPixel(ix + x, y, k);
    }
}

// Alleen tussen houdingen die bijna gelijk zijn (stil zitten, rondkijken): bij rennen of springen geeft mengen een vage vlek.
bool yukiZacht(int a, int b) {
  if (a < 0) return false;
  bool stil = a < YB_RUNNING_RIGHT && b < YB_RUNNING_RIGHT;
  return stil || (a >= YB_LOOK_DIRECTIONS && b >= YB_LOOK_DIRECTIONS);
}

void tekenYuki(uint32_t nu, bool alles) {
  static int vorigBeeld = -1, vorigX = 0, vorigeMinuut = -1, vorigeExtra = -1, vorigVak = -1;
  static int overVan = -1;       // loopt er een tussenbeeld: van dit beeld
  static uint32_t overSinds = 0;
  static uint32_t vorigeKop = 0;
  yukiLaad();
  bool rood = nachtRoodNu(), nacht = isNacht();
  uint8_t sterkte = 0;
  bool animNacht;
  uint8_t anim_ = animSoortNu(sterkte, animNacht);  // volgt de instelling "achtergrond volgt het weer"
  bool bui = anim_ == WA_REGEN || anim_ == WA_ONWEER;
  static uint32_t vorigeDrup = 0;
  bool druppelt = bui && nu / 60 != vorigeDrup;  // zo'n 16 beelden per seconde
  if (druppelt) vorigeDrup = nu / 60;
  yukiRegenStap(nu, bui ? sterkte : 0);
  bool actie = yukiActie(nu) && yk.doe != YD_BEZOEK;
  uint32_t t = nu - yk.doeStart;
  if (actie && yk.doe == YD_BRIEF) {  // een bericht: ze rent het beeld in met een brief in haar bek
    int beeld, x = YUKI_POST_X;
    if (t < 2200) { x = -60 + (int)t * (60 + YUKI_POST_X) / 2200; beeld = yukiBeeld(YB_RUNNING_RIGHT, 8, 120, 220, t); }
    else beeld = yukiStil(t);
    if (alles) {
      scherm->fillScreen(ZWART);
      vorigBeeld = -1;
    }
    yukiTeken = YS_NIETS;
    if (beeld != vorigBeeld || x != vorigX || druppelt) {
      vorigBeeld = beeld;
      vorigX = x;
      yukiVak(beeld, x, false, false, rood, 128, true);
    }
    if (alles) scherm->beeldKlaar();
    else scherm->tellen(false);
    return;
  }
  int beeld, x = YUKI_THUIS;
  uint8_t strook = YS_NIETS;
  int stap = 0;
  bool paraplu = false, tong = false;
  bool wVers = weer.geldig && verstreken(nu, weer.wanneer) < 2UL * 3600 * 1000;
  int soort = wVers ? weerSoort(weer.code, false) : 0;
  bool regen = bui || soort == 4 || soort == 6, warm = wVers && weer.temp >= 25;

  if (actie && yk.doe == YD_ALARM) {  // er was een melding: oren omhoog, kijken waar het was
    static const uint8_t KIJK[16] = {0, 1, 2, 3, 4, 3, 2, 1, 0, 15, 14, 13, 12, 13, 14, 15};  // omhoog, naar rechts en naar links, in stapjes
    beeld = YB_LOOK_DIRECTIONS + KIJK[(t / 240) % 16];
    strook = YS_UITROEP;
  } else if ((actie && yk.doe == YD_DANS) || (!actie && !nacht && !regen && yk.o[YI_DANS] && muziekSpeelt() && (yk.stand == 3 || t >= 1200))) {  // muziek: dansen
    uint32_t deel = (nu / 1400) % 4;
    beeld = deel & 1 ? yukiBeeld(deel == 1 ? YB_RUNNING_LEFT : YB_RUNNING_RIGHT, 8, 90, 90, nu) : yukiBeeld(YB_JUMPING, 5, 120, 160, nu);
    strook = YS_NOTEN;
    stap = nu / 200;
  } else {  // gewoon: op bezoek, of de hele tijd
    bool bezoek = yk.stand != 3;
    uint32_t tt = bezoek ? t : nu;
    if (nacht) {
      beeld = YB_FAILED + 4;  // kop omlaag, ogen dicht
    } else if (bezoek && t < 1200) {
      x = -60 + (int)t * (60 + YUKI_THUIS) / 1200;
      beeld = yukiBeeld(YB_RUNNING_RIGHT, 8, 120, 220, t);
    } else if (bezoek && yk.doe == YD_BEZOEK && t + 1200 > YUKI_BEZOEK_MS) {
      uint32_t weg = t + 1200 - YUKI_BEZOEK_MS;
      x = YUKI_THUIS - (int)(weg < 1200 ? weg : 1200) * 62 / 1200;
      beeld = yukiBeeld(YB_RUNNING_LEFT, 8, 120, 220, t);
    } else if (warm) {  // hijgen: tong uit de bek
      beeld = yukiBeeld(YB_IDLE, 2, 400, 400, tt);
      tong = (tt / 250) & 1;
    } else if (regen) beeld = yukiStil(tt);
    else {  // om de zoveel tijd iets anders: zitten, rondkijken, zwaaien, snuffelen
      uint32_t duur = yk.o[YI_DRUK] == 0 ? 12000 : yk.o[YI_DRUK] == 1 ? 4000 : 2400;
      uint32_t beurt = tt / duur, deel = tt % duur;
      int wat = beurt % 5;
      if (yk.o[YI_DRUK] == 0 && wat == 3) wat = 0;      // rustig: niet zwaaien
      if (yk.o[YI_DRUK] == 2 && !(wat & 1)) wat = 5;    // druk: ook springen
      switch (wat) {
        case 1: beeld = YB_LOOK_DIRECTIONS + (deel / 250) % 16; break;  // een rondje kijken
        case 3: beeld = deel < 1400 ? yukiBeeld(YB_WAVING, 4, 140, 280, deel) : yukiStil(deel); break;
        case 4: beeld = yukiBeeld(YB_REVIEW, 6, 150, 280, deel); break;
        case 5: beeld = yukiBeeld(YB_JUMPING, 5, 140, 280, deel); break;
        default: beeld = yukiStil(deel);
      }
    }
      if (regen && x == YUKI_THUIS) paraplu = true;  // ook als ze slaapt
    if (regen && !nacht && yk.o[YI_DANS] && muziekSpeelt()) {  // in de regen blijft ze onder de paraplu, met de noten erbij
      strook = YS_NOTEN;
      stap = nu / 200;
    }
  }

  TijdNu tn = tijdNu();
  int minuut = tn.ok ? tn.uur * 60 + tn.min : -1;
  // de andere helft
  bool metKlok = yk.o[YI_KLOK], metWeer = yk.o[YI_WEER] && wVers;
  yi.muz = muziekToon() && !rood ? yk.o[YI_MUZ] : 0;
  static uint32_t vorigeDraai = 0;
  static float hoek = 0;
  bool draait = false;
  if (yi.muz && muziekSpeelt() && !(yi.muz == 2 && hoesEcht && hoesIs == hoesWil) && nu - vorigeDraai >= 90) {
    hoek += 0.35f;
    if (hoek > 6.2832f) hoek -= 6.2832f;
    yi.cs = cosf(hoek);
    yi.sn = sinf(hoek);
    vorigeDraai = nu;
    draait = true;
  }
  int temp = metWeer ? (int)lroundf(weer.temp) : 0, ico = metWeer ? weerSoort(weer.code, zonIsOnder(tn)) : -1;
  uint32_t kop = 2166136261u;
  for (uint32_t d : {(uint32_t)rood, (uint32_t)metKlok, (uint32_t)temp, (uint32_t)ico, (uint32_t)yi.muz, hoesIs, (uint32_t)hoesEcht, (uint32_t)yukiOx()}) kop = (kop ^ d) * 16777619u;
  int extra = strook * 100000 + (strook == YS_NOTEN ? stap % 100000 : 0) + rood * 1000000;
  int vak = paraplu + 2 * tong + 4 * rood;
  yukiTeken = strook;
  yukiTekenStap = stap;
  static bool vorigeBui = false;
  if (bui != vorigeBui) alles = true;
  vorigeBui = bui;
  if (alles) {
    scherm->fillScreen(ZWART);
    vorigBeeld = -1;
    vorigeMinuut = -2;
    vorigeKop = 0;
    vorigeExtra = -1;
    overVan = -1;
  }
  bool rechts = druppelt || draait || alles;
  if (minuut != vorigeMinuut || kop != vorigeKop) {
    vorigeMinuut = minuut;
    vorigeKop = kop;
    rechts = true;
    GFXcanvas1 &d = yukiDoek();
    d.fillScreen(0);
    d.setTextColor(1);
    d.setTextWrap(false);
    if (metKlok) {
      char k[8] = "--:--";
      if (tn.ok) snprintf(k, sizeof(k), "%02d:%02d", tn.uur, tn.min);
      d.setTextSize(2);
      d.setCursor(3, 1);
      d.print(k);
    }
    yi.ico = ico;
    yi.weerY = yi.muz ? 18 : 32;
    if (metWeer) {
      char k[8];
      snprintf(k, sizeof(k), "%d", temp);
      int n = strlen(k), b = 9 + 4 + n * 6 + 4 + 5;
      yi.icoX = (64 - b) / 2;
      int tx = yi.icoX + 13;
      d.setTextSize(1);
      d.setCursor(tx, yi.weerY);
      d.print(k);
      d.drawRect(tx + n * 6, yi.weerY, 3, 3, 1);  // gradenteken
      d.setCursor(tx + n * 6 + 4, yi.weerY);
      d.print("C");
    }
  }
  if (rechts) yukiRechts(rood);
  bool anders = beeld != vorigBeeld, klaar = overVan >= 0 && nu - overSinds >= 60;
  if (anders || x != vorigX || vak != vorigVak || extra != vorigeExtra || klaar || druppelt) {
    if (anders) { overVan = yukiZacht(vorigBeeld, beeld) ? vorigBeeld : -1; overSinds = nu; }  // eerst 60 ms een tussenbeeld
    else if (klaar) overVan = -1;
    vorigVak = vak;
    vorigBeeld = beeld;
    vorigX = x;
    vorigeExtra = extra;
    yukiVak(beeld, x, paraplu, tong, rood, 64, false, overVan);
  }
  if (alles) scherm->beeldKlaar();  // wat hierna bijgetekend wordt telt niet mee voor de stroombegrenzing
  else scherm->tellen(false);
}

// ===================================================================== app
// POST /api/yuki  doe=stand&v=0..3 (hoe vaak ze komt), doe=post&v=0..1 (berichten brengen) of doe=stel&k=<instelling>&v=<waarde>
void apiYuki() {
  String doe = server.arg("doe");
  xSemaphoreTake(slot, portMAX_DELAY);
  yukiLaad();
  bool goed = true;
  if (doe == "stand") {
    yk.stand = argGetal("v", 0, 3, yk.stand);
    yk.doeTot = 0;
    yk.vorigBezoek = millis();
    schermOpnieuw = true;
  } else if (doe == "post") yk.post = argGetal("v", 0, 1, yk.post);
  else if (doe == "stel") {
    String k = server.arg("k");
    goed = false;
    for (int i = 0; i < YI_AANTAL; i++)
      if (k == YI_KEY[i]) { yk.o[i] = argGetal("v", 0, YI_MAX[i], yk.o[i]); goed = true; }
    schermOpnieuw = true;
  } else goed = false;
  if (goed) yukiBewaar();
  xSemaphoreGive(slot);
  if (!goed) { stuurFout("onbekend"); return; }
  stuurJson("{\"ok\":1}");
}
void yukiStatus(String &o) {
  yukiLaad();
  o += ",\"yuki\":{";
  jsGetal(o, "st", yk.stand, false);
  jsGetal(o, "po", yk.post, true);
  for (int i = 0; i < YI_AANTAL; i++) jsGetal(o, YI_KEY[i], yk.o[i], true);
  o += '}';
}
const Route ROUTES4[] = {
  {"/api/yuki", HTTP_POST, apiYuki, nullptr},
};
void yukiRoutes() { zetRoutes(server, ROUTES4); }
