// Yuki.h - het huisdier op het scherm (versie 5.65): Yuki, de hond. Ze komt vanzelf langs en reageert zelf; verzorgen hoeft niet (5.72).
// De plaatjes staan in YukiPlaatjes.h (in het flashgeheugen). Er wordt geen extra werkgeheugen gepakt: elk puntje van haar vak
// wordt in een keer geschreven (hond of achtergrond), dus ook zonder buffer flikkert er niets.
// Hoort bij 03_Lichtkrant.ino en wordt daar na Extras2.h ingevoegd.
#pragma once
#include "YukiPlaatjes.h"

#define YUKI_Y 12           // bovenkant van haar vak; de onderste rij van het scherm is de vloer
#define YUKI_THUIS 2        // waar ze gaat zitten
#define YUKI_BEZOEK_MS 20000UL
#define YUKI_POST_MS 3800UL  // zo lang doet ze over het brengen van een bericht
#define YUKI_POST_X 40
uint8_t animSoortNu(uint8_t &sterkte, bool &nacht);  // voor de regen op haar scherm (verderop)
enum YukiDoe : uint8_t { YD_BEZOEK, YD_ALARM, YD_DANS, YD_BRIEF };
enum YukiStrook : uint8_t { YS_NIETS, YS_NOTEN, YS_UITROEP };

struct YukiStaat {
  bool geladen = false;
  uint8_t stand = 1;            // 0 uit, 1 af en toe, 2 vaak, 3 altijd (in plaats van de klok)
  YukiDoe doe = YD_BEZOEK;
  uint32_t doeStart = 0, doeTot = 0;  // loopt er iets (millis)
  uint32_t vorigBezoek = 0;
  uint8_t alarm = 0;                  // dienst van de melding waar ze op reageert
  uint8_t post = 1;                   // eigen berichten eerst door haar laten brengen
} yk;

void yukiLaad() {
  if (yk.geladen) return;
  yk.geladen = true;
  Preferences p;
  if (!p.begin("yuki", true)) return;
  yk.stand = p.getUChar("st", 1);
  yk.post = p.getUChar("po", 1);
  p.end();
}
void yukiBewaar() {
  Preferences p;
  if (!p.begin("yuki", false)) { opslagCheck(0); return; }
  opslagCheck(p.putUChar("st", yk.stand));
  opslagCheck(p.putUChar("po", yk.post));
  p.end();
}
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
    if (mag) { yk.alarm = dienst; yukiStart(YD_ALARM, nu, 8000); }
  }
  bool muz = muziekSpeelt();
  if (muz && !muziekAanwas && mag && !heeftHuidig && (!gedanst || nu - gedanst > 600000UL)) {  // hooguit om de 10 minuten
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
#define YUKI_SCHERM_R 23  // halve breedte van de paraplu
int yukiSchermX() { return YUKI_THUIS + YUKI_KRUIN[YB_IDLE][0]; }  // midden boven haar kop
int yukiSchermBoven(int dx) {  // eerste rij van het doek in deze kolom (11 = de onderrand)
  float u = (float)dx / YUKI_SCHERM_R;
  return 11 - (int)(10.0f * sqrtf(1.0f - u * u));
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
  if (abs(dx) <= YUKI_SCHERM_R && y <= 11 && y >= yukiSchermBoven(dx)) {
    int schulp = (dx + YUKI_SCHERM_R + 100 * 8) % 8;  // zes boogjes langs de onderrand
    if ((y == 11 && schulp >= 2 && schulp <= 6) || (y == 10 && schulp >= 3 && schulp <= 5)) return ZWART;
    int half = max(1, (int)(YUKI_SCHERM_R * sqrtf(1.0f - (11 - y) * (11 - y) / 100.0f)));
    int baan = (dx * 6 / (half + 1) + 6) / 2;  // de banen lopen samen in de punt
    return baan & 1 ? yukiKleur(40, 90, 230, rood) : yukiKleur(230, 50, 60, rood);
  }
  if (dx == 0 && (y == 0 || (y > 9 && y < 63))) return yukiKleur(170, 170, 170, rood);  // punt en stok
  return ZWART;
}

// Wat er achter haar staat: de vloer, de paraplu en de regen
uint16_t yukiAchter(int x, int y, bool paraplu, bool rood) {
  if (y == 63) return yukiKleur(60, 40, 25, rood);
  if (paraplu) {
    uint16_t k = yukiParapluPunt(x, y, rood);
    if (k != ZWART) return k;
  }
  return yukiNatPunt(x, y, paraplu, rood);
}
void yukiVak(int beeld, int px, bool paraplu, bool tong, bool rood, int breed = 64, bool brief = false, int vanaf = YUKI_Y) {
  bool hoed = isJarig();
  int kx = YUKI_KRUIN[beeld][0], ky = YUKI_KRUIN[beeld][1];
  bool opzij = beeld >= YB_RUNNING_RIGHT && beeld < YB_RUNNING_LEFT;
  int bx = kx + (opzij ? 11 : 0), by = ky + (opzij ? 12 : 14);  // waar haar bek zit
  const YukiBeeld &b = YUKI_BEELD[beeld];
  uint16_t pal[16];
  for (int i = 0; i < 15; i++) pal[i + 1] = yukiKleur(YUKI_PAL[i][0], YUKI_PAL[i][1], YUKI_PAL[i][2], rood);
  const uint8_t *d = YUKI_DATA + b.start;
  int over = 0;
  uint8_t c = 0;
  uint8_t rij[YB_W];
  for (int r = vanaf - YUKI_Y; r < YB_H; r++) {  // r < 0: de strook boven haar (paraplu en regen)
    memset(rij, 0, sizeof(rij));
    if (r >= b.y && r < b.y + b.h)
      for (int i = 0; i < b.w; i++) {
        if (!over) { over = (*d >> 4) + 1; c = *d & 15; d++; }
        over--;
        rij[b.x + i] = c;
      }
    int y = YUKI_Y + r;
    for (int x = 0; x < breed; x++) {
      int i = x - px;
      uint16_t k = i >= 0 && i < YB_W && rij[i] ? pal[rij[i]] : yukiAchter(x, y, paraplu, rood);
      if (tong && i >= 22 && i <= 23 && r >= 25 && r <= 27) k = yukiKleur(255, 60, 110, rood);  // hijgen
      if (hoed && r >= 0 && r <= ky && r >= ky - 8) {  // feesthoedje: een puntmuts met strepen en een pluim
        int h = ky - r, half = (7 - h) / 2;
        if (h == 8) { if (i == kx) k = yukiKleur(255, 255, 255, rood); }
        else if (abs(i - kx) <= half) k = h % 3 == 1 ? yukiKleur(255, 210, 0, rood) : yukiKleur(220, 40, 200, rood);
      }
      if (brief && abs(i - bx) <= 4 && r >= by && r < by + 6) {  // de brief in haar bek
        bool rand = abs(i - bx) == 4 || r == by || r == by + 5 || abs(i - bx) == 4 - (r - by) * 2;
        k = abs(i - bx) <= 1 && (r == by + 2 || r == by + 3) ? yukiKleur(230, 30, 40, rood) : rand ? yukiKleur(130, 140, 160, rood) : yukiKleur(255, 255, 255, rood);
      }
      scherm->drawPixel(x, y, k);
    }
  }
}
// welk beeld van een reeks hoort bij tijd t; de tijden per beeld komen uit animaties.json
int yukiBeeld(int begin, int n, uint16_t stap, uint16_t laatste, uint32_t t) {
  uint32_t i = t % ((uint32_t)stap * (n - 1) + laatste) / stap;
  return begin + (i < (uint32_t)n ? i : n - 1);
}
// De strook boven haar: muzieknoten of een uitroepteken
void yukiStrook(uint8_t soort, int stap, bool rood) {
  scherm->fillRect(0, 0, 64, YUKI_Y, ZWART);
  if (soort == YS_NOTEN)
    for (int i = 0; i < 3; i++) {
      int x = 6 + i * 20 + ((stap + i) & 2), y = 7 - (stap + i * 3) % 8;
      uint16_t k = yukiKleur(30, 215, 96, rood);
      scherm->fillRect(x, y + 4, 2, 2, k);
      scherm->fillRect(x + 2, y, 1, 5, k);
      scherm->fillRect(x + 3, y + 1, 2, 1, k);
    }
  if (soort == YS_UITROEP) {
    uint16_t k = yukiKleur(255, 220, 0, rood);
    scherm->fillRect(24, 1, 3, 7, k);
    scherm->fillRect(24, 9, 3, 2, k);
  }
}
// De rechterhelft staat als masker van 1 bit per punt klaar (512 bytes), zodat de regen tussen de letters door kan vallen
// zonder zwarte vlakken om de tekst.
GFXcanvas1 &yukiDoek() {
  static GFXcanvas1 doek(64, 64);
  return doek;
}
void yukiRegel(const char *s, int16_t y) {  // in het midden van de rechterhelft (hooguit 10 tekens)
  char t[11];
  kopie(t, s, sizeof(t));
  GFXcanvas1 &d = yukiDoek();
  d.setTextSize(1);
  d.setCursor((64 - (int)strlen(t) * 6 + 1) / 2, y);
  d.print(t);
}
void yukiRechts(bool rood) {
  GFXcanvas1 &d = yukiDoek();
  uint16_t klok = rood ? rgb(150, 0, 0) : rgb(themaNu.t1[0], themaNu.t1[1], themaNu.t1[2]);
  uint16_t naam = yukiKleur(255, 190, 60, rood), een = yukiKleur(255, 255, 255, rood), twee = yukiKleur(150, 200, 255, rood);
  for (int y = 0; y < 64; y++)
    for (int x = 0; x < 64; x++) {
      uint16_t k;
      if (y == 63) k = yukiKleur(60, 40, 25, rood);
      else if (d.getPixel(x, y)) k = y < 18 ? klok : y < 31 ? naam : y < 44 ? een : twee;
      else k = yukiNatPunt(64 + x, y, false, rood);
      scherm->drawPixel(64 + x, y, k);
    }
}

void tekenYuki(uint32_t nu, bool alles) {
  static int vorigBeeld = -1, vorigX = 0, vorigeMinuut = -1, vorigeExtra = -1, vorigVak = -1;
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
    if (t < 2200) { x = -48 + (int)t * (48 + YUKI_POST_X) / 2200; beeld = yukiBeeld(YB_RUNNING_RIGHT, 8, 120, 220, t); }
    else beeld = yukiBeeld(YB_IDLE, 6, 130, 320, t);
    if (alles) {
      scherm->fillScreen(ZWART);
      inMidden("POST!", 2, 1, yukiKleur(255, 190, 60, rood));
      vorigBeeld = -1;
    }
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
  char r1[11] = "", r2[11] = "";

  if (actie && yk.doe == YD_ALARM) {  // er was een melding: oren omhoog, kijken waar het was
    static const uint8_t KIJK[6] = {0, 0, 4, 4, 12, 12};  // omhoog, rechts, links
    beeld = YB_LOOK_DIRECTIONS + KIJK[(t / 500) % 6];
    strook = YS_UITROEP;
    kopie(r1, "WOEF?!", sizeof(r1));
    kopie(r2, yk.alarm == D_AMBU ? "AMBULANCE" : yk.alarm == D_BRW ? "BRANDWEER" : yk.alarm == D_POL ? "POLITIE" : yk.alarm == D_MMT ? "LIFELINER" : "MELDING", sizeof(r2));
  } else if ((actie && yk.doe == YD_DANS) || (!actie && !nacht && muziekSpeelt() && (yk.stand == 3 || t >= 1200))) {  // muziek: dansen
    uint32_t deel = (nu / 1400) % 4;
    beeld = deel & 1 ? yukiBeeld(deel == 1 ? YB_RUNNING_LEFT : YB_RUNNING_RIGHT, 8, 90, 90, nu) : yukiBeeld(YB_JUMPING, 5, 120, 160, nu);
    strook = YS_NOTEN;
    stap = nu / 200;
    kopie(r1, "DANSEN!", sizeof(r1));
  } else {  // gewoon: op bezoek, of de hele tijd
    bool bezoek = yk.stand != 3;
    uint32_t tt = bezoek ? t : nu;
    if (nacht) {
      beeld = YB_FAILED + 4;  // kop omlaag, ogen dicht
      kopie(r1, "Z Z Z", sizeof(r1));
    } else if (bezoek && t < 1200) {
      x = -44 + (int)t * (44 + YUKI_THUIS) / 1200;
      beeld = yukiBeeld(YB_RUNNING_RIGHT, 8, 120, 220, t);
    } else if (bezoek && yk.doe == YD_BEZOEK && t + 1200 > YUKI_BEZOEK_MS) {
      uint32_t weg = t + 1200 - YUKI_BEZOEK_MS;
      x = YUKI_THUIS - (int)(weg < 1200 ? weg : 1200) * 50 / 1200;
      beeld = yukiBeeld(YB_RUNNING_LEFT, 8, 120, 220, t);
    } else if (warm) {  // hijgen: tong uit de bek
      beeld = yukiBeeld(YB_IDLE, 2, 400, 400, tt);
      tong = (tt / 250) & 1;
      kopie(r1, "PUF PUF", sizeof(r1));
      kopie(r2, "WARM!", sizeof(r2));
    } else if (regen) beeld = yukiBeeld(YB_IDLE, 6, 130, 320, tt);
    else {  // om de 4 seconden iets anders: zitten, rondkijken, zwaaien, snuffelen
      uint32_t beurt = tt / 4000, deel = tt % 4000;
      switch (beurt % 5) {
        case 1: beeld = YB_LOOK_DIRECTIONS + (beurt * 3 + deel / 500) % 16; break;
        case 3: beeld = deel < 1400 ? yukiBeeld(YB_WAVING, 4, 140, 280, deel) : yukiBeeld(YB_IDLE, 6, 130, 320, deel); break;
        case 4: beeld = yukiBeeld(YB_REVIEW, 6, 150, 280, deel); break;
        default: beeld = yukiBeeld(YB_IDLE, 6, 130, 320, deel);
      }
    }
    if (regen && x == YUKI_THUIS) {  // paraplu, ook als ze slaapt
      paraplu = true;
      if (!r1[0]) kopie(r1, "REGEN!", sizeof(r1));
    }
    if (!r1[0] && !nacht && isJarig()) kopie(r1, "HOERA!", sizeof(r1));
  }

  TijdNu tn = tijdNu();
  int minuut = tn.ok ? tn.uur * 60 + tn.min : -1;
  uint32_t kop = 2166136261u ^ rood;
  for (const char *c = r1; *c; c++) kop = (kop ^ *c) * 16777619u;
  for (const char *c = r2; *c; c++) kop = (kop ^ *c) * 16777619u;
  int extra = strook * 100000 + (strook == YS_NOTEN ? stap % 100000 : 0) + rood * 1000000;
  int vak = paraplu + 2 * tong + 4 * rood;
  bool heel = strook == YS_NIETS && (paraplu || bui);  // de strook hoort dan bij het beeld zelf
  static bool vorigHeel = false, vorigeBui = false;
  if (heel != vorigHeel || bui != vorigeBui) alles = true;
  vorigHeel = heel;
  vorigeBui = bui;
  if (alles) {
    scherm->fillScreen(ZWART);
    vorigBeeld = -1;
    vorigeMinuut = -2;
    vorigeKop = 0;
    vorigeExtra = -1;
  }
  bool rechts = druppelt || alles;
  if (minuut != vorigeMinuut || kop != vorigeKop) {
    vorigeMinuut = minuut;
    vorigeKop = kop;
    rechts = true;
    GFXcanvas1 &d = yukiDoek();
    d.fillScreen(0);
    d.setTextColor(1);
    d.setTextWrap(false);
    char k[8] = "--:--";
    if (tn.ok) snprintf(k, sizeof(k), "%02d:%02d", tn.uur, tn.min);
    d.setTextSize(2);
    d.setCursor(3, 1);
    d.print(k);
    yukiRegel("YUKI", 21);
    yukiRegel(r1, 35);
    yukiRegel(r2, 45);
  }
  if (rechts) yukiRechts(rood);
  if (beeld != vorigBeeld || x != vorigX || vak != vorigVak || actie || druppelt) {
    vorigVak = vak;
    vorigBeeld = beeld;
    vorigX = x;
    yukiVak(beeld, x, paraplu, tong, rood, 64, false, heel ? 0 : YUKI_Y);
  }
  if (!heel && extra != vorigeExtra) {
    vorigeExtra = extra;
    yukiStrook(strook, stap, rood);
  }
  if (alles) scherm->beeldKlaar();  // wat hierna bijgetekend wordt telt niet mee voor de stroombegrenzing
  else scherm->tellen(false);
}

// ===================================================================== app
// POST /api/yuki  doe=stand&v=0..3 (hoe vaak ze komt) of doe=post&v=0..1 (berichten brengen)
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
  else goed = false;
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
  o += '}';
}
const Route ROUTES4[] = {
  {"/api/yuki", HTTP_POST, apiYuki, nullptr},
};
void yukiRoutes() { zetRoutes(server, ROUTES4); }
