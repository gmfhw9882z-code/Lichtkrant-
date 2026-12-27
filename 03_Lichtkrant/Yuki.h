// Yuki.h - het huisdier op het scherm (versie 5.65, reacties sinds 5.66, post en feesthoedje sinds 5.67): Yuki, de hond. Yent en papa verzorgen haar samen vanuit de app.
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
#define YUKI_HONGER_MIN 480   // na 8 uur zonder eten: honger
#define YUKI_ZIELIG_MIN 840   // na 14 uur: zielig
#define YUKI_VOL_MIN 90       // zo kort na het eten hoeft ze niets

enum YukiDoe : uint8_t { YD_BEZOEK, YD_ETEN, YD_VOL, YD_AAI, YD_SPEEL, YD_ROEP, YD_ALARM, YD_DANS, YD_BRIEF };
enum YukiStrook : uint8_t { YS_NIETS, YS_HARTEN, YS_NOTEN, YS_UITROEP, YS_PARAPLU };

struct YukiStaat {
  bool geladen = false;
  uint8_t stand = 1;            // 0 uit (ook de knoppen), 1 af en toe, 2 vaak, 3 altijd (in plaats van de klok)
  uint32_t gegeten = 0;         // tijdstip (epoch), 0 = nog nooit
  long dag = 0;                 // de dag waarop de tellers horen
  uint8_t papa = 0, ik = 0;     // hoe vaak vandaag gevoerd
  uint8_t wie = 0;              // wie het laatst iets deed: 0 ik, 1 papa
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
  yk.gegeten = p.getUInt("te", 0);
  yk.dag = p.getInt("dg", 0);
  yk.papa = p.getUChar("ep", 0);
  yk.ik = p.getUChar("ey", 0);
  yk.wie = p.getUChar("wie", 0);
  yk.post = p.getUChar("po", 1);
  p.end();
}
void yukiBewaar() {
  Preferences p;
  if (!p.begin("yuki", false)) { opslagCheck(0); return; }
  opslagCheck(p.putUChar("st", yk.stand));
  opslagCheck(p.putUInt("te", yk.gegeten));
  opslagCheck(p.putInt("dg", yk.dag));
  opslagCheck(p.putUChar("ep", yk.papa));
  opslagCheck(p.putUChar("ey", yk.ik));
  opslagCheck(p.putUChar("wie", yk.wie));
  opslagCheck(p.putUChar("po", yk.post));
  p.end();
}
void yukiDag() {  // nieuwe dag: de tellers weer op nul
  TijdNu t = tijdNu();
  if (!t.ok || datumGetal(t) == yk.dag) return;
  yk.dag = datumGetal(t);
  yk.papa = yk.ik = 0;
}
long yukiHonger() {  // minuten sinds het laatste eten, -1 = onbekend
  if (!yk.gegeten || !tijdGeldig()) return -1;
  long s = (long)(time(nullptr) - (time_t)yk.gegeten);
  return s > 0 ? s / 60 : 0;
}
const char *yukiNaam(uint8_t wie) { return wie ? "PAPA" : inst.welkomNaam[0] ? inst.welkomNaam : "YENT"; }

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
// Wat er achter haar staat: de vloer en de voerbak (met brokken)
uint16_t yukiAchter(int x, int y, int brokken, bool paraplu, bool rood) {
  if (paraplu && x == 41 && y < 52) return yukiKleur(170, 170, 170, rood);  // de steel
  if (y == 63) return yukiKleur(60, 40, 25, rood);
  if (brokken < 0) return ZWART;  // zonder voerbak (ze brengt een bericht)
  if (x >= 50 && x <= 62 && y >= 58) return yukiKleur(40, 110, 220, rood);
  if (brokken > 0 && y >= 56 && y < 58 && x >= 52 && x < 52 + brokken && ((x + y) & 1)) return yukiKleur(200, 120, 50, rood);
  return ZWART;
}
void yukiVak(int beeld, int px, int brokken, bool paraplu, bool tong, bool rood, int balX, int balY, int breed = 64, bool brief = false) {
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
  for (int r = 0; r < YB_H; r++) {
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
      uint16_t k = i >= 0 && i < YB_W && rij[i] ? pal[rij[i]] : yukiAchter(x, y, brokken, paraplu, rood);
      if (balX >= 0 && abs(x - balX) <= 2 && abs(y - balY) <= 2 && abs(x - balX) + abs(y - balY) < 4) k = yukiKleur(230, 40, 40, rood);
      if (tong && i >= 22 && i <= 23 && r >= 25 && r <= 27) k = yukiKleur(255, 60, 110, rood);  // hijgen
      if (hoed && r <= ky && r >= ky - 8) {  // feesthoedje: een puntmuts met strepen en een pluim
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
void yukiHart(int x, int y, uint16_t k) {
  static const uint8_t H[5] = {0b01010, 0b11111, 0b11111, 0b01110, 0b00100};
  for (int r = 0; r < 5; r++)
    for (int i = 0; i < 5; i++)
      if (H[r] >> (4 - i) & 1) scherm->drawPixel(x + i, y + r, k);
}
// De strook boven haar: opstijgende hartjes of muzieknoten, een uitroepteken of de paraplu
void yukiStrook(uint8_t soort, int stap, bool rood) {
  scherm->fillRect(0, 0, 64, YUKI_Y, ZWART);
  if (soort == YS_HARTEN)
    for (int i = 0; i < 3; i++) yukiHart(8 + i * 18, (21 - (stap + i * 4) % 14) % 14 - 3, yukiKleur(255, 50, 90, rood));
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
  if (soort == YS_PARAPLU) {
    for (int dy = 0; dy <= 8; dy++) {  // halve ellips: 41 breed, 9 hoog
      int half = (int)(20.0f * sqrtf(1.0f - (8 - dy) * (8 - dy) / 81.0f));
      for (int x = 24 - half; x <= 24 + half; x++)
        scherm->drawPixel(x, 2 + dy, yukiKleur((x + 100) / 8 & 1 ? 40 : 230, 90, (x + 100) / 8 & 1 ? 230 : 60, rood));
    }
    scherm->fillRect(41, 9, 1, 3, yukiKleur(170, 170, 170, rood));
    scherm->fillRect(24, 0, 1, 2, yukiKleur(170, 170, 170, rood));
  }
}
void yukiRegel(const char *s, int16_t y, uint16_t k) {  // in het midden van de rechterhelft (hooguit 10 tekens)
  char t[11];
  kopie(t, s, sizeof(t));
  tekst(t, 64 + (64 - (int)strlen(t) * 6 + 1) / 2, y, 1, k);
}

void tekenYuki(uint32_t nu, bool alles) {
  static int vorigBeeld = -1, vorigX = 0, vorigeMinuut = -1, vorigeExtra = -1, vorigVak = -1;
  static uint32_t vorigeKop = 0;
  yukiLaad();
  bool rood = nachtRoodNu(), nacht = isNacht();
  bool actie = yukiActie(nu) && yk.doe != YD_BEZOEK;
  uint32_t t = nu - yk.doeStart;
  long honger = yukiHonger();
  if (actie && yk.doe == YD_BRIEF) {  // een bericht: ze rent het beeld in met een brief in haar bek
    int beeld, x = YUKI_POST_X;
    if (t < 2200) { x = -48 + (int)t * (48 + YUKI_POST_X) / 2200; beeld = yukiBeeld(YB_RUNNING_RIGHT, 8, 120, 220, t); }
    else beeld = yukiBeeld(YB_IDLE, 6, 130, 320, t);
    if (alles) {
      scherm->fillScreen(ZWART);
      inMidden("POST!", 2, 1, yukiKleur(255, 190, 60, rood));
      vorigBeeld = -1;
    }
    if (beeld != vorigBeeld || x != vorigX) {
      vorigBeeld = beeld;
      vorigX = x;
      yukiVak(beeld, x, -1, false, false, rood, -1, 0, 128, true);
    }
    if (alles) scherm->beeldKlaar();
    else scherm->tellen(false);
    return;
  }
  bool trek = honger < 0 || honger >= YUKI_HONGER_MIN, zielig = honger >= YUKI_ZIELIG_MIN;
  int beeld, x = YUKI_THUIS, brokken = trek ? 0 : honger < 240 ? 9 : 4, balX = -1, balY = 0;
  uint8_t strook = YS_NIETS;
  int stap = 0;
  bool paraplu = false, tong = false;
  bool wVers = weer.geldig && verstreken(nu, weer.wanneer) < 2UL * 3600 * 1000;
  int soort = wVers ? weerSoort(weer.code, false) : 0;
  bool regen = soort == 4 || soort == 6, warm = wVers && weer.temp >= 25;
  char r1[11] = "", r2[11] = "";

  if (actie && (yk.doe == YD_ETEN)) {
    if (t < 4500) {  // hoofd omlaag, de brokken gaan op
      beeld = YB_LOOK_DIRECTIONS + ((t / 220) & 1 ? 8 : 7);
      brokken = 9 - (int)(t / 500);
      kopie(r1, "MJAM!", sizeof(r1));
    } else {
      beeld = yukiBeeld(YB_JUMPING, 5, 140, 280, t - 4500);
      brokken = 0;
      strook = YS_HARTEN;
      stap = (t - 4500) / 120;
      kopie(r1, "LEKKER!", sizeof(r1));
    }
    snprintf(r2, sizeof(r2), "%s", yukiNaam(yk.wie));
  } else if (actie && yk.doe == YD_VOL) {
    beeld = yukiBeeld(YB_REVIEW, 6, 150, 280, t);
    brokken = 9;
    kopie(r1, "IK ZIT", sizeof(r1));
    kopie(r2, "VOL!", sizeof(r2));
  } else if (actie && yk.doe == YD_AAI) {
    beeld = yukiBeeld(YB_RUNNING, 6, 120, 220, t);  // ogen dicht, genieten
    strook = YS_HARTEN;
    stap = t / 120;
    snprintf(r1, sizeof(r1), "%s", yukiNaam(yk.wie));
    kopie(r2, "AAIT YUKI", sizeof(r2));
  } else if (actie && yk.doe == YD_SPEEL) {
    int f = t % 2400;
    brokken = 0;
    if (t < 7200) {  // achter de bal aan, heen en weer
      bool heen = f < 1200;
      x = heen ? -4 + f * 22 / 1200 : 18 - (f - 1200) * 22 / 1200;
      beeld = yukiBeeld(heen ? YB_RUNNING_RIGHT : YB_RUNNING_LEFT, 8, 120, 220, t);
      balX = heen ? 46 + f * 14 / 1200 : 60 - (f - 1200) * 14 / 1200;
      balY = 60 - abs((int)(t % 600) - 300) / 20;
    } else beeld = yukiBeeld(YB_JUMPING, 5, 140, 280, t);
    snprintf(r1, sizeof(r1), "%s", yukiNaam(yk.wie));
    kopie(r2, "SPEELT!", sizeof(r2));
  } else if (actie && yk.doe == YD_ALARM) {  // er was een melding: oren omhoog, kijken waar het was
    static const uint8_t KIJK[6] = {0, 0, 4, 4, 12, 12};  // omhoog, rechts, links
    beeld = YB_LOOK_DIRECTIONS + KIJK[(t / 500) % 6];
    strook = YS_UITROEP;
    kopie(r1, "WOEF?!", sizeof(r1));
    kopie(r2, yk.alarm == D_AMBU ? "AMBULANCE" : yk.alarm == D_BRW ? "BRANDWEER" : yk.alarm == D_POL ? "POLITIE" : yk.alarm == D_MMT ? "LIFELINER" : "MELDING", sizeof(r2));
  } else if ((actie && yk.doe == YD_DANS) || (!actie && !nacht && !(trek && honger >= 0) && muziekSpeelt() && (yk.stand == 3 || t >= 1200))) {  // muziek: dansen
    uint32_t deel = (nu / 1400) % 4;
    beeld = deel & 1 ? yukiBeeld(deel == 1 ? YB_RUNNING_LEFT : YB_RUNNING_RIGHT, 8, 90, 90, nu) : yukiBeeld(YB_JUMPING, 5, 120, 160, nu);
    strook = YS_NOTEN;
    stap = nu / 200;
    kopie(r1, "DANSEN!", sizeof(r1));
  } else if (actie) {  // geroepen: komt aanrennen en zwaait
    if (t < 1200) { x = -44 + (int)t * (44 + YUKI_THUIS) / 1200; beeld = yukiBeeld(YB_RUNNING_RIGHT, 8, 120, 220, t); }
    else beeld = yukiBeeld(YB_WAVING, 4, 140, 280, t - 1200);
    kopie(r1, "WOEF!", sizeof(r1));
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
    } else if (zielig) beeld = yukiBeeld(YB_FAILED, 8, 140, 240, tt);
    else if (warm) {  // hijgen: tong uit de bek
      beeld = yukiBeeld(YB_IDLE, 2, 400, 400, tt);
      tong = (tt / 250) & 1;
      kopie(r1, "PUF PUF", sizeof(r1));
      kopie(r2, "WARM!", sizeof(r2));
    } else if (trek) beeld = yukiBeeld(YB_WAITING, 6, 150, 260, tt);
    else if (regen) beeld = yukiBeeld(YB_IDLE, 6, 130, 320, tt);
    else {  // om de 4 seconden iets anders: zitten, rondkijken, zwaaien, snuffelen
      uint32_t beurt = tt / 4000, deel = tt % 4000;
      switch (beurt % 5) {
        case 1: beeld = YB_LOOK_DIRECTIONS + (beurt * 3 + deel / 500) % 16; break;
        case 3: beeld = deel < 1400 ? yukiBeeld(YB_WAVING, 4, 140, 280, deel) : yukiBeeld(YB_IDLE, 6, 130, 320, deel); break;
        case 4: beeld = yukiBeeld(YB_REVIEW, 6, 150, 280, deel); break;
        default: beeld = yukiBeeld(YB_IDLE, 6, 130, 320, deel);
      }
    }
    if (regen && !nacht && x == YUKI_THUIS) {  // paraplu, ook als ze honger heeft
      paraplu = true;
      strook = YS_PARAPLU;
      if (!r1[0]) kopie(r1, "REGEN!", sizeof(r1));
    }
    if (!r1[0] && !nacht && isJarig()) kopie(r1, "HOERA!", sizeof(r1));
    if (!nacht && trek) { kopie(r1, zielig ? "ZIELIG..." : "HONGER!", sizeof(r1)); kopie(r2, "VOER MIJ", sizeof(r2)); }
  }

  TijdNu tn = tijdNu();
  int minuut = tn.ok ? tn.uur * 60 + tn.min : -1;
  uint32_t kop = 2166136261u ^ rood;
  for (const char *c = r1; *c; c++) kop = (kop ^ *c) * 16777619u;
  for (const char *c = r2; *c; c++) kop = (kop ^ *c) * 16777619u;
  int extra = strook * 100000 + (strook == YS_HARTEN || strook == YS_NOTEN ? stap % 100000 : 0) + rood * 1000000;
  int vak = paraplu + 2 * tong + 4 * rood + 8 * brokken;
  if (alles) {
    scherm->fillScreen(ZWART);
    vorigBeeld = -1;
    vorigeMinuut = -2;
    vorigeKop = 0;
    vorigeExtra = -1;
  }
  if (minuut != vorigeMinuut) {
    vorigeMinuut = minuut;
    char k[8] = "--:--";
    if (tn.ok) snprintf(k, sizeof(k), "%02d:%02d", tn.uur, tn.min);
    scherm->fillRect(65, 1, 63, 14, ZWART);
    tekst(k, 67, 1, 2, rood ? rgb(150, 0, 0) : rgb(themaNu.t1[0], themaNu.t1[1], themaNu.t1[2]));
  }
  if (kop != vorigeKop) {
    vorigeKop = kop;
    scherm->fillRect(64, 18, 64, 45, ZWART);
    yukiRegel("YUKI", 21, yukiKleur(255, 190, 60, rood));
    yukiRegel(r1, 35, yukiKleur(255, 255, 255, rood));
    yukiRegel(r2, 45, yukiKleur(150, 200, 255, rood));
    // de maag: vijf blokjes, leeg na 14 uur
    int vol = honger < 0 ? 0 : 5 - (int)(honger * 5 / YUKI_ZIELIG_MIN);
    for (int i = 0; i < 5; i++)
      scherm->fillRect(79 + i * 7, 57, 5, 4, i < vol ? yukiKleur(vol > 2 ? 40 : 230, vol > 2 ? 200 : 110, 40, rood) : yukiKleur(45, 45, 45, rood));
  }
  scherm->fillRect(64, 63, 64, 1, yukiKleur(60, 40, 25, rood));
  if (beeld != vorigBeeld || x != vorigX || vak != vorigVak || balX >= 0 || actie) {
    vorigVak = vak;
    vorigBeeld = beeld;
    vorigX = x;
    yukiVak(beeld, x, brokken, paraplu, tong, rood, balX, balY);
  }
  if (extra != vorigeExtra) {
    vorigeExtra = extra;
    yukiStrook(strook, stap, rood);
  }
  if (alles) scherm->beeldKlaar();  // wat hierna bijgetekend wordt telt niet mee voor de stroombegrenzing
  else scherm->tellen(false);
}

// ===================================================================== app
// POST /api/yuki  doe=voer|aai|speel|roep (wie=papa voor papa's app), of doe=stand&v=0..3
void apiYuki() {
  String doe = server.arg("doe");
  uint8_t wie = server.arg("wie") == "papa";
  xSemaphoreTake(slot, portMAX_DELAY);
  yukiLaad();
  yukiDag();
  uint32_t nu = millis();
  bool goed = true, bewaren = true, vol = false;
  bool uit = !yk.stand && doe != "stand" && doe != "post";  // uitgezet (5.66): geen beeld, geen geluid, ook niet via de knoppen
  if (uit) goed = bewaren = false;
  else if (doe == "stand") {
    yk.stand = argGetal("v", 0, 3, yk.stand);
    yk.doeTot = 0;
    yk.vorigBezoek = nu;
    schermOpnieuw = true;
  } else if (doe == "post") {
    yk.post = argGetal("v", 0, 1, yk.post);
  } else if (doe == "voer") {
    long h = yukiHonger();
    vol = h >= 0 && h < YUKI_VOL_MIN;
    yk.wie = wie;
    if (vol) { bewaren = false; yukiStart(YD_VOL, nu, 5000); }
    else {
      if (tijdGeldig()) yk.gegeten = time(nullptr);
      uint8_t &n = wie ? yk.papa : yk.ik;
      if (n < 99) n++;
      yukiStart(YD_ETEN, nu, 8000);
    }
  } else if (doe == "aai" || doe == "speel" || doe == "roep") {
    yk.wie = wie;
    bewaren = false;
    if (doe == "aai") yukiStart(YD_AAI, nu, 5000);
    else if (doe == "speel") yukiStart(YD_SPEEL, nu, 9000);
    else yukiStart(YD_ROEP, nu, 9000);
  } else goed = bewaren = false;
  if (goed && doe != "stand" && doe != "post" && inst.geluid && !isNacht() && magGeluid() && !heeftHuidig) {
    speler.volume(inst.volume);
    speler.speel("Woef:d=32,o=5,b=140:g,c,8p,g,c");
  }
  if (bewaren) yukiBewaar();
  xSemaphoreGive(slot);
  if (!goed) { stuurFout(uit ? "Yuki staat uit" : "onbekend"); return; }
  stuurJson(vol ? "{\"ok\":1,\"vol\":1}" : "{\"ok\":1}");
}
void yukiStatus(String &o) {
  yukiLaad();
  yukiDag();
  o += ",\"yuki\":{";
  jsGetal(o, "st", yk.stand, false);
  jsGetal(o, "po", yk.post, true);
  jsGetal(o, "h", yukiHonger(), true);
  jsGetal(o, "ep", yk.papa, true);
  jsGetal(o, "ey", yk.ik, true);
  o += '}';
}
const Route ROUTES4[] = {
  {"/api/yuki", HTTP_POST, apiYuki, nullptr},
};
void yukiRoutes() { zetRoutes(server, ROUTES4); }
