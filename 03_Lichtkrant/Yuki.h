// Yuki.h - het huisdier op het scherm (versie 5.65): Yuki, de hond. Yent en papa verzorgen haar samen vanuit de app.
// De plaatjes staan in YukiPlaatjes.h (in het flashgeheugen). Er wordt geen extra werkgeheugen gepakt: elk puntje van haar vak
// wordt in een keer geschreven (hond of achtergrond), dus ook zonder buffer flikkert er niets.
// Hoort bij 03_Lichtkrant.ino en wordt daar na Extras2.h ingevoegd.
#pragma once
#include "YukiPlaatjes.h"

#define YUKI_Y 12           // bovenkant van haar vak; de onderste rij van het scherm is de vloer
#define YUKI_THUIS 2        // waar ze gaat zitten
#define YUKI_BEZOEK_MS 20000UL
#define YUKI_HONGER_MIN 480   // na 8 uur zonder eten: honger
#define YUKI_ZIELIG_MIN 840   // na 14 uur: zielig
#define YUKI_VOL_MIN 90       // zo kort na het eten hoeft ze niets

enum YukiDoe : uint8_t { YD_BEZOEK, YD_ETEN, YD_VOL, YD_AAI, YD_SPEEL, YD_ROEP };

struct YukiStaat {
  bool geladen = false;
  uint8_t stand = 1;            // 0 niet in beeld, 1 af en toe, 2 vaak, 3 altijd (in plaats van de klok)
  uint32_t gegeten = 0;         // tijdstip (epoch), 0 = nog nooit
  long dag = 0;                 // de dag waarop de tellers horen
  uint8_t papa = 0, ik = 0;     // hoe vaak vandaag gevoerd
  uint8_t wie = 0;              // wie het laatst iets deed: 0 ik, 1 papa
  YukiDoe doe = YD_BEZOEK;
  uint32_t doeStart = 0, doeTot = 0;  // loopt er iets (millis)
  uint32_t vorigBezoek = 0;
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
  return yk.doeTot;
}
void yukiStart(YukiDoe doe, uint32_t nu, uint32_t ms) {
  yk.doe = doe;
  yk.doeStart = nu;
  yk.doeTot = nu + ms;
  if (!yk.doeTot) yk.doeTot = 1;
  schermOpnieuw = true;
}
// Alleen aangeroepen als er verder niets op het scherm hoeft: is het tijd voor Yuki?
bool yukiRust(uint32_t nu) {
  yukiLaad();
  if (!yk.stand || geenVerbindingScherm()) return false;
  if (yk.stand == 3) return true;
  if (yukiActie(nu)) return true;
  if (isNacht()) return false;  // 's nachts slaapt ze en blijft de klok staan
  if (nu - yk.vorigBezoek < (yk.stand == 2 ? 120000UL : 300000UL)) return false;
  yk.vorigBezoek = nu;
  yukiStart(YD_BEZOEK, nu, YUKI_BEZOEK_MS);
  return true;
}

// ===================================================================== tekenen
uint16_t yukiKleur(uint8_t r, uint8_t g, uint8_t b, bool rood) {
  if (rood) return rgb((uint8_t)((r * 3 + g * 6 + b) / 14), 0, 0);  // nachtrood: alleen rood, en zachter
  return rgb(r, g, b);
}
// Wat er achter haar staat: de vloer en de voerbak (met brokken)
uint16_t yukiAchter(int x, int y, int brokken, bool rood) {
  if (y == 63) return yukiKleur(60, 40, 25, rood);
  if (x >= 50 && x <= 62 && y >= 58) return yukiKleur(40, 110, 220, rood);
  if (brokken > 0 && y >= 56 && y < 58 && x >= 52 && x < 52 + brokken && ((x + y) & 1)) return yukiKleur(200, 120, 50, rood);
  return ZWART;
}
void yukiVak(int beeld, int px, int brokken, bool rood, int balX, int balY) {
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
    for (int x = 0; x < 64; x++) {
      int i = x - px;
      uint16_t k = i >= 0 && i < YB_W && rij[i] ? pal[rij[i]] : yukiAchter(x, y, brokken, rood);
      if (balX >= 0 && abs(x - balX) <= 2 && abs(y - balY) <= 2 && abs(x - balX) + abs(y - balY) < 4) k = yukiKleur(230, 40, 40, rood);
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
void yukiRegel(const char *s, int16_t y, uint16_t k) {  // in het midden van de rechterhelft (hooguit 10 tekens)
  char t[11];
  kopie(t, s, sizeof(t));
  tekst(t, 64 + (64 - (int)strlen(t) * 6 + 1) / 2, y, 1, k);
}

void tekenYuki(uint32_t nu, bool alles) {
  static int vorigBeeld = -1, vorigX = 0, vorigeMinuut = -1, vorigeKop = -1, vorigeExtra = -1;
  yukiLaad();
  bool rood = nachtRoodNu(), nacht = isNacht();
  bool actie = yukiActie(nu) && yk.doe != YD_BEZOEK;
  uint32_t t = nu - yk.doeStart;
  long honger = yukiHonger();
  bool trek = honger < 0 || honger >= YUKI_HONGER_MIN, zielig = honger >= YUKI_ZIELIG_MIN;
  int beeld, x = YUKI_THUIS, brokken = trek ? 0 : honger < 240 ? 9 : 4, balX = -1, balY = 0;
  int harten = -1;  // stap van de opstijgende hartjes
  char r1[11] = "", r2[11] = "";

  if (actie && (yk.doe == YD_ETEN)) {
    if (t < 4500) {  // hoofd omlaag, de brokken gaan op
      beeld = YB_LOOK_DIRECTIONS + ((t / 220) & 1 ? 8 : 7);
      brokken = 9 - (int)(t / 500);
      kopie(r1, "MJAM!", sizeof(r1));
    } else {
      beeld = yukiBeeld(YB_JUMPING, 5, 140, 280, t - 4500);
      brokken = 0;
      harten = (t - 4500) / 120;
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
    harten = t / 120;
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
  } else if (actie) {  // geroepen: komt aanrennen en zwaait
    if (t < 1200) { x = -44 + (int)t * (44 + YUKI_THUIS) / 1200; beeld = yukiBeeld(YB_RUNNING_RIGHT, 8, 120, 220, t); }
    else beeld = yukiBeeld(YB_WAVING, 4, 140, 280, t - 1200);
    kopie(r1, "WOEF!", sizeof(r1));
  } else {  // gewoon: op bezoek, of de hele tijd
    bool bezoek = yk.stand != 3;
    uint32_t tt = bezoek ? t : nu;
    if (bezoek && t < 1200) {
      x = -44 + (int)t * (44 + YUKI_THUIS) / 1200;
      beeld = yukiBeeld(YB_RUNNING_RIGHT, 8, 120, 220, t);
    } else if (bezoek && yk.doe == YD_BEZOEK && t + 1200 > YUKI_BEZOEK_MS) {
      uint32_t weg = t + 1200 - YUKI_BEZOEK_MS;
      x = YUKI_THUIS - (int)(weg < 1200 ? weg : 1200) * 50 / 1200;
      beeld = yukiBeeld(YB_RUNNING_LEFT, 8, 120, 220, t);
    } else if (nacht) {
      beeld = YB_FAILED + 4;  // kop omlaag, ogen dicht
      kopie(r1, "Z Z Z", sizeof(r1));
    } else if (zielig) beeld = yukiBeeld(YB_FAILED, 8, 140, 240, tt);
    else if (trek) beeld = yukiBeeld(YB_WAITING, 6, 150, 260, tt);
    else {  // om de 4 seconden iets anders: zitten, rondkijken, zwaaien, snuffelen
      uint32_t beurt = tt / 4000, deel = tt % 4000;
      switch (beurt % 5) {
        case 1: beeld = YB_LOOK_DIRECTIONS + (beurt * 3 + deel / 500) % 16; break;
        case 3: beeld = deel < 1400 ? yukiBeeld(YB_WAVING, 4, 140, 280, deel) : yukiBeeld(YB_IDLE, 6, 130, 320, deel); break;
        case 4: beeld = yukiBeeld(YB_REVIEW, 6, 150, 280, deel); break;
        default: beeld = yukiBeeld(YB_IDLE, 6, 130, 320, deel);
      }
    }
    if (!nacht && trek) { kopie(r1, zielig ? "ZIELIG..." : "HONGER!", sizeof(r1)); kopie(r2, "VOER MIJ", sizeof(r2)); }
  }

  TijdNu tn = tijdNu();
  int minuut = tn.ok ? tn.uur * 60 + tn.min : -1;
  int kop = (r1[0] ? (uint8_t)r1[0] * 256 + (uint8_t)r1[1] : 0) * 4 + rood + 2 * (yk.wie != 0);
  int extra = harten < 0 ? -1 : harten;
  if (alles) {
    scherm->fillScreen(ZWART);
    vorigBeeld = -1;
    vorigeMinuut = -2;
    vorigeKop = -1;
    vorigeExtra = -2;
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
  if (beeld != vorigBeeld || x != vorigX || balX >= 0 || actie) {
    vorigBeeld = beeld;
    vorigX = x;
    yukiVak(beeld, x, brokken, rood, balX, balY);
  }
  if (extra != vorigeExtra) {  // hartjes stijgen op in de strook boven haar
    vorigeExtra = extra;
    scherm->fillRect(0, 0, 64, YUKI_Y, ZWART);
    if (extra >= 0)
      for (int i = 0; i < 3; i++) yukiHart(8 + i * 18, (21 - (extra + i * 4) % 14) % 14 - 3, yukiKleur(255, 50, 90, rood));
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
  if (doe == "stand") {
    yk.stand = argGetal("v", 0, 3, yk.stand);
    yk.doeTot = 0;
    yk.vorigBezoek = nu;
    schermOpnieuw = true;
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
  if (goed && doe != "stand" && inst.geluid && !isNacht() && magGeluid() && !heeftHuidig) {
    speler.volume(inst.volume);
    speler.speel("Woef:d=32,o=5,b=140:g,c,8p,g,c");
  }
  if (bewaren) yukiBewaar();
  xSemaphoreGive(slot);
  if (!goed) { stuurFout("onbekend"); return; }
  stuurJson(vol ? "{\"ok\":1,\"vol\":1}" : "{\"ok\":1}");
}
void yukiStatus(String &o) {
  yukiLaad();
  yukiDag();
  o += ",\"yuki\":{";
  jsGetal(o, "st", yk.stand, false);
  jsGetal(o, "h", yukiHonger(), true);
  jsGetal(o, "ep", yk.papa, true);
  jsGetal(o, "ey", yk.ik, true);
  o += '}';
}
const Route ROUTES4[] = {
  {"/api/yuki", HTTP_POST, apiYuki, nullptr},
};
void yukiRoutes() { zetRoutes(server, ROUTES4); }
