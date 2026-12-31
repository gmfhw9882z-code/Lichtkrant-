// Yuki.h - het huisdier op het scherm: Yuki, de hond. Sinds 5.77 heeft ze geen eigen scherm meer: af en toe loopt ze over het
// bestaande beeld (klok, skyline, Spotify, bericht) heen, doet haar ding en loopt weer door. Verzorgen hoeft niet.
// Ze staat in de laag boven het beeld (de kopie in Scherm128.h, net als de effecten): eronder loopt alles gewoon door.
// De plaatjes staan in YukiPlaatjes.h (in het flashgeheugen).
// Hoort bij 03_Lichtkrant.ino en wordt daar na Extras2.h ingevoegd.
#pragma once
#include "YukiPlaatjes.h"

// Wat je zelf kunt instellen: hoofddeksel, paraplukleur, dansen bij muziek, opkijken na een melding.
enum { YI_HOED, YI_PLU, YI_DANS, YI_MELD, YI_AANTAL };
static const char *const YI_KEY[YI_AANTAL] = {"hd", "pk", "dn", "ml"};
static const uint8_t YI_MAX[YI_AANTAL] = {4, 3, 1, 1};
static const uint8_t YI_STD[YI_AANTAL] = {0, 0, 1, 1};

// de loopjes, en daarna de stappen waaruit ze bestaan
enum YukiLoop : uint8_t { YL_GEEN, YL_LANGS, YL_KIJK, YL_SPRING, YL_SNUF, YL_DANS, YL_MELDING, YL_POST, YL_AANTAL };
enum YukiWat : uint8_t { YW_REN, YW_ZIT, YW_ZWAAI, YW_SPRING, YW_SNUF, YW_RONDKIJK, YW_ALARM };
struct YukiPas { uint8_t wat; uint16_t ms; int16_t van, naar; };  // van en naar: de linkerkant van haar plaatje, van links naar rechts

#define YUKI_MIDDEN 34
static const YukiPas YUKI_PASSEN[] = {
    /* langs    */ {YW_REN, 4600, -YB_W, 128},
    /* aankijken*/ {YW_REN, 1800, -YB_W, 34}, {YW_ZIT, 1600, 34, 34}, {YW_ZWAAI, 1400, 34, 34}, {YW_ZIT, 700, 34, 34}, {YW_REN, 1800, 34, 128},
    /* springen */ {YW_REN, 1500, -YB_W, 20}, {YW_SPRING, 2100, 20, 20}, {YW_REN, 2200, 20, 128},
    /* snuffelen*/ {YW_REN, 1500, -YB_W, 12}, {YW_SNUF, 1900, 12, 12}, {YW_RONDKIJK, 2600, 12, 12}, {YW_REN, 1500, 12, -YB_W},
    /* dansen   */ {YW_REN, 1500, -YB_W, 34}, {YW_SPRING, 4200, 34, 34}, {YW_REN, 1800, 34, 128},
    /* melding  */ {YW_REN, 1300, -YB_W, 34}, {YW_ALARM, 3400, 34, 34}, {YW_REN, 1600, 34, 128},
    /* post     */ {YW_REN, 1500, -YB_W, 34}, {YW_ZIT, 800, 34, 34}, {YW_REN, 1600, 34, 128},
};
static const uint8_t YUKI_BEGIN[YL_AANTAL] = {0, 0, 1, 6, 9, 13, 16, 19}, YUKI_TEL[YL_AANTAL] = {0, 1, 5, 3, 4, 3, 3, 3};

struct YukiStaat {
  bool geladen = false;
  uint8_t stand = 1;  // 0 uit, 1 af en toe, 2 vaak, 3 heel vaak
  uint8_t post = 1;   // bij een eigen bericht langskomen met een brief
  uint8_t o[YI_AANTAL] = {0, 0, 1, 1};
  uint8_t loop = YL_GEEN, wacht = YL_GEEN, vorigLoopje = YL_GEEN;
  bool spiegel = false, bui = false, direct = false;  // direct: gevraagd vanuit de app
  uint8_t sterkte = 0, alarm = 0;
  uint32_t start = 0, vorig = 0, wachtSinds = 0;
} yk;

void yukiLaad() {
  if (yk.geladen) return;
  yk.geladen = true;
  Preferences p;
  if (!p.begin("yuki", true)) return;
  yk.stand = min(p.getUChar("st", 1), (uint8_t)3);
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
// Zet een loopje klaar; het begint zodra het beeld het toelaat.
void yukiVraag(uint8_t loop) {
  yk.wacht = loop;
  yk.wachtSinds = millis();
}
void yukiPost() {  // vanuit startBericht
  yukiLaad();
  if (!yk.stand || !yk.post || heeftHuidig || nachtRoodNu()) return;
  yukiVraag(YL_POST);
  if (bericht.duurMs) bericht.duurMs += 3900;  // zo lang loopt ze ervoor: het bericht blijft even lang te lezen
}

// ===================================================================== tekenen
uint16_t yukiKleur(uint8_t r, uint8_t g, uint8_t b, bool rood) {
  if (rood) return rgb((uint8_t)((r * 3 + g * 6 + b) / 14), 0, 0);  // nachtrood: alleen rood, en zachter
  return rgb(r, g, b);
}
// ---------- regen en paraplu
// Elke kolom van het scherm heeft hooguit één druppel; hier staat waar die nu is (-99 = geen). 128 bytes.
int8_t yukiDrup[128];
#define YUKI_SCHERM_R 30  // halve breedte van de paraplu
int yukiSchermX = -100;   // het midden van de paraplu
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
uint16_t yukiNatPunt(int x, int y, bool rood) {
  int top = 64;
  if (abs(x - yukiSchermX) <= YUKI_SCHERM_R) {
    top = yukiSchermBoven(x - yukiSchermX);
    for (int n = x - 1; n <= x + 1; n += 2)  // spetters waar ernaast een druppel op het doek slaat
      if (y == top - 1 && n >= 0 && n < 128 && yukiDrup[n] >= top - 1 && yukiDrup[n] < top + 5) return yukiKleur(150, 190, 255, rood);
  }
  int d = y - yukiDrup[x];
  if (yukiDrup[x] != -99 && d <= 0 && d > -3 && y < top) return d ? yukiKleur(0, 40, 110, rood) : yukiKleur(60, 120, 255, rood);
  return ZWART;
}
// De paraplu: een bol doek met banen en een schulprand, met de stok achter haar tot op de grond
uint16_t yukiParapluPunt(int x, int y, bool rood) {
  int dx = x - yukiSchermX;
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

// Wat er van Yuki op dit moment te zien is
struct YukiNu {
  int beeld = 0, x = -100, vorig = -1;  // vorig: tussenbeeld tussen twee houdingen die bijna gelijk zijn
  bool brief = false, hoed = false;
  uint8_t teken = 0;  // 1 noten, 2 uitroepteken
  uint32_t ms = 0;
} ynu;

// Welk beeld en waar, t milliseconden na het begin. false = het loopje is klaar.
bool yukiPlek(uint32_t t) {
  const YukiPas *p = YUKI_PASSEN + YUKI_BEGIN[yk.loop];
  int i = 0;
  while (i < YUKI_TEL[yk.loop] && t >= p[i].ms) t -= p[i++].ms;
  if (i >= YUKI_TEL[yk.loop]) return false;
  p += i;
  int van = p->van, naar = p->naar;
  if (yk.spiegel) { van = 128 - YB_W - van; naar = 128 - YB_W - naar; }
  ynu.x = van + (int)((long)(naar - van) * (long)t / p->ms);
  ynu.teken = 0;
  ynu.ms = t;
  switch (p->wat) {
    case YW_REN: ynu.beeld = yukiBeeld(naar > van ? YB_RUNNING_RIGHT : YB_RUNNING_LEFT, 8, 120, 220, t); break;
    case YW_ZWAAI: ynu.beeld = yukiBeeld(YB_WAVING, 4, 140, 280, t); break;
    case YW_SPRING:
      ynu.beeld = yukiBeeld(YB_JUMPING, 5, 140, 280, t);
      if (yk.loop == YL_DANS) ynu.teken = 1;
      break;
    case YW_SNUF: ynu.beeld = yukiBeeld(YB_REVIEW, 6, 150, 280, t); break;
    case YW_RONDKIJK: ynu.beeld = YB_LOOK_DIRECTIONS + (t / 180) % 16; break;
    case YW_ALARM: {
      static const uint8_t KIJK[16] = {0, 1, 2, 3, 4, 3, 2, 1, 0, 15, 14, 13, 12, 13, 14, 15};  // omhoog, naar rechts en naar links
      ynu.beeld = YB_LOOK_DIRECTIONS + KIJK[(t / 200) % 16];
      ynu.teken = 2;
      break;
    }
    default: ynu.beeld = yukiStil(t);
  }
  return true;
}

// De kleur van Yuki (met paraplu, brief, regen) op dit punt van het scherm; false = hier is niets van haar te zien.
bool yukiPunt(int x, int y, const uint16_t *pal, YukiLezer &nieuw, YukiLezer &oud, bool rood, uint16_t &k) {
  int i = x - ynu.x;
  bool in = i >= 0 && i < YB_W;
  int kx = YUKI_KRUIN[ynu.beeld][0], ky = YUKI_KRUIN[ynu.beeld][1];
  if (ynu.brief) {  // de brief in haar bek
    bool rechts = ynu.beeld >= YB_RUNNING_RIGHT && ynu.beeld < YB_RUNNING_LEFT, links = ynu.beeld >= YB_RUNNING_LEFT && ynu.beeld < YB_WAVING;
    int bx = kx + (rechts ? 14 : links ? -14 : 0), by = ky + (rechts || links ? 15 : 18), a = abs(i - bx);
    if (a <= 4 && y >= by && y < by + 6) {
      bool rand = a == 4 || y == by || y == by + 5 || a == 4 - (y - by) * 2;
      k = a <= 1 && (y == by + 2 || y == by + 3) ? yukiKleur(230, 30, 40, rood) : rand ? yukiKleur(130, 140, 160, rood) : yukiKleur(255, 255, 255, rood);
      return true;
    }
  }
  if (in) {
    if (ynu.hoed && y <= ky && y >= ky - 9) {  // feesthoedje: een puntmuts met strepen en een pluim
      int h = ky - y, half = (8 - h) / 2;
      if (h == 9 ? i == kx : abs(i - kx) <= half) {
        k = h == 9 ? yukiKleur(255, 255, 255, rood) : h % 3 == 1 ? yukiKleur(255, 210, 0, rood) : yukiKleur(220, 40, 200, rood);
        return true;
      }
    } else if (!ynu.hoed) {
      char c = yukiHoedPunt(i, y, kx, ky);
      if (c != '.') {
        k = c == 'r' ? yukiKleur(225, 30, 40, rood) : c == 'y' ? yukiKleur(255, 200, 0, rood) : c == 'w' ? yukiKleur(235, 235, 235, rood) : yukiKleur(40, 90, 220, rood);
        return true;
      }
    }
    uint8_t n = nieuw.rij[i], o = ynu.vorig >= 0 ? oud.rij[i] : n;
    if (n) {
      k = pal[n];
      if (o && o != n) k = (uint16_t)(((pal[o] & 0xF7DE) >> 1) + ((k & 0xF7DE) >> 1));
      return true;
    }
  }
  if (ynu.teken == 1)
    for (int j = 0; j < 2; j++) {
      int a = i - (j ? 55 : 1), r = y - (9 - (int)((ynu.ms / 200 + j * 5) % 9));
      if ((a >= 0 && a <= 1 && r >= 4 && r <= 5) || (a == 2 && r >= 0 && r <= 4) || (a >= 3 && a <= 4 && r == 1)) { k = yukiKleur(30, 215, 96, rood); return true; }
    }
  if (ynu.teken == 2 && i >= 3 && i <= 5 && ((y >= 2 && y <= 10) || (y >= 13 && y <= 14))) { k = yukiKleur(255, 220, 0, rood); return true; }
  if (yk.bui) {
    k = yukiParapluPunt(x, y, rood);
    if (k != ZWART) return true;
    k = yukiNatPunt(x, y, rood);
    return k != ZWART;
  }
  return false;
}

// Haar laag bijwerken: wat van haar is bovenop zetten, en waar ze net stond het beeld eronder terugzetten.
void yukiVerf(int x0, int x1) {
  static YukiLezer nieuw, oud;
  bool rood = nachtRoodNu();
  uint16_t pal[16];
  for (int i = 0; i < 15; i++) pal[i + 1] = yukiKleur(YUKI_PAL[i][0], YUKI_PAL[i][1], YUKI_PAL[i][2], rood);
  nieuw.begin(ynu.beeld);
  if (ynu.vorig >= 0) oud.begin(ynu.vorig);
  if (yk.bui) { x0 = 0; x1 = 127; }  // de regen valt over het hele scherm
  if (x0 < 0) x0 = 0;
  if (x1 > 127) x1 = 127;
  uint32_t som = 0;
  for (int y = 0; y < 64; y++) {
    nieuw.regel(y);
    if (ynu.vorig >= 0) oud.regel(y);
    for (int x = x0; x <= x1; x++) {
      uint16_t k;
      if (yukiPunt(x, y, pal, nieuw, oud, rood, k)) {
        scherm->bovenop(x, y, k);
        som += (k >> 11) + ((k >> 6) & 31) + (k & 31);
      } else if (scherm->bedekt(x, y)) scherm->herstel(x, y);
    }
  }
  scherm->zetExtra(som);
}

void yukiStop() {  // weg ermee: het beeld eronder komt terug
  if (!yukiWandelt) return;
  yukiWandelt = false;
  yk.loop = YL_GEEN;
  yukiDroog = false;
  if (yk.bui) schermOpnieuw = true;
  yk.vorig = millis();
  laagOpruimen();
}
// Mag ze nu over het beeld? Niet over een melding, alarm of effect heen, en niet met de rode nachtklok.
bool yukiMag(Inhoud in) {
  return (in == S_RUST || in == S_BERICHT || in == S_MUZIEK || in == S_TEKENING || in == S_KAART || in == S_BADGE) && !effectAan && !vuurEff.actief() &&
         !geenVerbindingScherm() && !nachtRoodNu();
}
void yukiBegin(uint8_t loop, uint32_t nu) {
  if (ramVrij() < 22000 || !laagKlaarzetten()) { yk.vorig = nu; return; }  // geen geheugen: een andere keer
  uint8_t sterkte = 0;
  bool nacht;
  uint8_t weerNuSoort = animSoortNu(sterkte, nacht);
  yk.bui = weerNuSoort == WA_REGEN || weerNuSoort == WA_ONWEER;
  yk.sterkte = sterkte;
  yukiDroog = yk.bui;  // zolang ze er is, tekent het weer zelf geen regen: die zou onder haar paraplu door vallen
  yk.loop = yk.vorigLoopje = loop;
  yk.wacht = YL_GEEN;
  yk.direct = false;
  yk.spiegel = esp_random() & 1;
  yk.start = nu | 1;
  ynu.x = -YB_W;
  ynu.vorig = -1;
  yukiWandelt = true;
}
// Elke ronde vanuit loop(), als bekend is wat er op het scherm staat: mag ze door, en is er iets waarvoor ze komt?
void yukiStap(uint32_t nu, Inhoud in) {
  static bool melding = false, muziekAanwas = false;
  static uint8_t dienst = 0;
  static uint32_t gedanst = 0;
  yukiLaad();
  bool muz = muziekSpeelt();
  if (heeftHuidig) {
    melding = true;
    dienst = huidig.dienst;
  } else if (melding) {
    melding = false;
    if (yk.stand && yk.o[YI_MELD] && !isNacht()) { yk.alarm = dienst; yukiVraag(YL_MELDING); }
  }
  if (muz && !muziekAanwas && yk.stand && yk.o[YI_DANS] && !isNacht() && (!gedanst || nu - gedanst > 600000UL)) {  // hooguit om de 10 minuten
    gedanst = nu | 1;
    yukiVraag(YL_DANS);
  }
  muziekAanwas = muz;
  if (yk.wacht && verstreken(nu, yk.wachtSinds) > 30000) { yk.wacht = YL_GEEN; yk.direct = false; }  // te laat: dan niet meer
  if (yukiWandelt) {
    if (!yk.stand || !yukiMag(in) || (yk.loop == YL_POST && !bericht.actief)) yukiStop();
    return;
  }
  if (!yk.stand || !yukiMag(in) || overgangStart) return;
  if (yk.wacht) {
    if (yk.wacht == YL_POST && !bericht.actief) { yk.wacht = YL_GEEN; return; }
    yukiBegin(yk.wacht, nu);
    return;
  }
  uint32_t tussen = yk.stand == 1 ? 300000UL : yk.stand == 2 ? 120000UL : 30000UL;
  if (nu - yk.vorig < tussen || isNacht()) return;  // 's nachts laat ze je met rust
  uint8_t loop = YL_LANGS + esp_random() % (yk.o[YI_DANS] && muz ? 5 : 4);  // langs, aankijken, springen, snuffelen, dansen
  if (loop == yk.vorigLoopje) loop = loop == YL_LANGS ? YL_KIJK : YL_LANGS;
  yukiBegin(loop, nu);
}
// Na het tekenen van het beeld zelf: haar tekenen.
void yukiTeken(uint32_t nu) {
  if (!yukiWandelt) return;
  static uint32_t vorigeDrup = 0, vorigVerf = 0, overSinds = 0;
  static int vorigX = 0, vorigBeeld = -1, vorigTik = -1;
  int oudX = ynu.x, oudBeeld = ynu.beeld;
  bool eerste = ynu.x <= -YB_W && verstreken(nu, yk.start) < 40;
  if (!yukiPlek(verstreken(nu, yk.start))) { yukiStop(); return; }
  ynu.brief = yk.loop == YL_POST;
  ynu.hoed = isJarig();
  if (ynu.beeld != oudBeeld) {
    bool zacht = (oudBeeld < YB_RUNNING_RIGHT && ynu.beeld < YB_RUNNING_RIGHT) || (oudBeeld >= YB_LOOK_DIRECTIONS && ynu.beeld >= YB_LOOK_DIRECTIONS);
    ynu.vorig = zacht ? oudBeeld : -1;
    overSinds = nu;
  } else if (ynu.vorig >= 0 && nu - overSinds >= 60) ynu.vorig = -1;
  bool druppelt = yk.bui && nu / 60 != vorigeDrup;
  if (druppelt) vorigeDrup = nu / 60;
  yukiRegenStap(nu, yk.bui ? yk.sterkte : 0);
  int tik = ynu.teken == 1 ? (int)(ynu.ms / 200) : ynu.teken * 1000;
  bool anders = eerste || druppelt || ynu.x != vorigX || ynu.beeld != vorigBeeld || (ynu.vorig >= 0) != (vorigVerf != 0) || tik != vorigTik || schermOpnieuw;
  if (!anders) return;
  // van de vorige plek tot de nieuwe: daar verandert iets. De paraplu steekt 2 punten uit.
  int x0 = min(ynu.x, vorigX) - 3, x1 = max(ynu.x, vorigX) + YB_W + 3;
  vorigX = ynu.x;
  vorigBeeld = ynu.beeld;
  vorigVerf = ynu.vorig >= 0;
  vorigTik = tik;
  yukiSchermX = yk.bui ? ynu.x + YUKI_KRUIN[ynu.beeld][0] : -100;
  if (eerste) oudX = ynu.x;
  yukiVerf(x0, x1);
}

// Yuki met haar feesthoedje als vast onderdeel van het beeld: bij de laatste 10 seconden en het nieuwjaarsvuurwerk (5.81).
// x0 = linkerkant van haar vak van 60 bij 64. Ze zwaait en zit om de beurt; er wordt alleen getekend als haar plaatje verandert.
void yukiFeest(int16_t x0, uint32_t ms, bool alles) {
  static int vorig = -1;
  static YukiLezer l;
  int beeld = ms % 2600 < 1400 ? yukiBeeld(YB_WAVING, 4, 140, 280, ms % 2600) : yukiStil(ms);
  if (beeld == vorig && !alles) return;
  vorig = beeld;
  int kx = YUKI_KRUIN[beeld][0], ky = YUKI_KRUIN[beeld][1];
  l.begin(beeld);
  for (int y = 0; y < 64; y++) {
    l.regel(y);
    for (int i = 0; i < YB_W; i++) {
      uint16_t k = ZWART;
      int h = ky - y;
      if (h >= 0 && h <= 9 && (h == 9 ? i == kx : abs(i - kx) <= (8 - h) / 2))  // puntmuts met strepen en een pluim
        k = h == 9 ? rgb(255, 255, 255) : h % 3 == 1 ? rgb(255, 210, 0) : rgb(220, 40, 200);
      else if (uint8_t c = l.rij[i]) k = rgb(YUKI_PAL[c - 1][0], YUKI_PAL[c - 1][1], YUKI_PAL[c - 1][2]);
      scherm->drawPixel(x0 + i, y, k);
    }
  }
}

// ===================================================================== app
// POST /api/yuki  doe=stand&v=0..3 (hoe vaak), doe=post&v=0..1 (brief bij berichten), doe=stel&k=<instelling>&v=<waarde>, doe=loop (nu even langs)
void apiYuki() {
  String doe = server.arg("doe");
  xSemaphoreTake(slot, portMAX_DELAY);
  yukiLaad();
  bool goed = true, bewaren = true;
  if (doe == "stand") {
    yk.stand = argGetal("v", 0, 3, yk.stand);
    yk.vorig = millis();
  } else if (doe == "post") yk.post = argGetal("v", 0, 1, yk.post);
  else if (doe == "stel") {
    String k = server.arg("k");
    goed = false;
    for (int i = 0; i < YI_AANTAL; i++)
      if (k == YI_KEY[i]) { yk.o[i] = argGetal("v", 0, YI_MAX[i], yk.o[i]); goed = true; }
    bewaren = goed;
  } else if (doe == "loop" && yk.stand) {
    bewaren = false;
    yk.direct = true;
    yukiVraag(yk.vorigLoopje >= YL_SNUF ? YL_LANGS : yk.vorigLoopje + 1);  // om de beurt: langs, aankijken, springen, snuffelen
  } else goed = bewaren = false;
  if (bewaren) yukiBewaar();
  bool uit = !yk.stand;
  xSemaphoreGive(slot);
  if (!goed) { stuurFout(uit ? "Yuki staat uit" : "onbekend"); return; }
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
