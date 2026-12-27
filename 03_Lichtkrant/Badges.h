// Badges.h - pixelmedailles bij bijzondere momenten (versie 5.68). Verdiend blijft verdiend (NVS "bad").
// Het tellen begint bij de eerste start met deze versie: eerdere meldingen zijn niet bewaard.
#pragma once

#define BD_AANTAL 9
// nummer van de emoji in de medaille (Emoji.h); de volgorde van de badges niet veranderen, de app kent dezelfde
const uint8_t BD_EMOJI[BD_AANTAL] = {24, 14, 31, 23, 23, 22, 30, 19, 21};
const char *const BD_NAAM[BD_AANTAL][2] = {{"EERSTE", "MELDING"}, {"100", "MELDINGEN"}, {"1000", "MELDINGEN"}, {"EERSTE", "LIFELINER"}, {"10x", "LIFELINER"},
                                           {"ALLE DRIE", "OP EEN DAG"}, {"NACHT", "BRAKER"}, {"DRUKKE", "DAG"}, {"EERSTE", "GRIP"}};
struct BadgeStand { uint32_t tot; uint16_t mmt; uint32_t datum[BD_AANTAL]; };
BadgeStand bdg = {};
volatile uint16_t badgeWacht = 0;  // verdiend, nog niet getoond
uint32_t badgeStart = 0, badgeGezien = 0;
uint8_t badgeToon = 0;
#define BADGE_MS 10000

void badgesLaad() {
  Preferences p;
  p.begin("bad", true);
  if (p.getBytesLength("b") == sizeof(bdg)) p.getBytes("b", &bdg, sizeof(bdg));
  p.end();
}
void badgeGeef(uint8_t n, uint32_t datum) {
  if (bdg.datum[n]) return;
  bdg.datum[n] = datum;
  badgeWacht |= 1 << n;
}
// Bij elke echte melding, na telMelding (dus vandaagT is bij). Binnen het slot.
void badgesMelding(const Melding &m) {
  TijdNu t = tijdNu();
  if (!t.ok) return;
  uint32_t d = datumGetal(t);
  bdg.tot++;
  if (m.dienst == D_MMT && bdg.mmt < 65000) bdg.mmt++;
  badgeGeef(0, d);
  if (bdg.tot >= 100) badgeGeef(1, d);
  if (bdg.tot >= 1000) badgeGeef(2, d);
  if (m.dienst == D_MMT) badgeGeef(3, d);
  if (bdg.mmt >= 10) badgeGeef(4, d);
  if (vandaagT.dienst[D_AMBU] && vandaagT.dienst[D_BRW] && vandaagT.dienst[D_POL]) badgeGeef(5, d);
  if (t.uur >= 2 && t.uur < 5) badgeGeef(6, d);
  if (vandaagT.tot >= 25) badgeGeef(7, d);
  if (m.grip) badgeGeef(8, d);
  Preferences p;
  p.begin("bad", false);
  p.putBytes("b", &bdg, sizeof(bdg));
  p.end();
}
// Is er een badge te vieren? Niet 's nachts: dan wacht hij tot de ochtend.
bool badgeNu(uint32_t nu) {
  if (!badgeWacht || isNacht()) return false;
  if (!badgeStart || nu - badgeGezien > 500) {  // nieuw, of er kwam iets tussen: opnieuw de volle tijd
    badgeToon = 0;
    while (!(badgeWacht & (1 << badgeToon))) badgeToon++;
    badgeStart = nu | 1;
    startEffect(1, 255);  // confetti
  } else if (nu - badgeStart >= BADGE_MS) {
    badgeWacht &= ~(1 << badgeToon);
    badgeStart = 0;
    return false;
  }
  badgeGezien = nu;
  return true;
}
void tekenBadge(bool alles) {
  if (!alles) return;
  uint8_t n = badgeToon;
  scherm->fillScreen(ZWART);
  scherm->fillTriangle(10, 0, 22, 0, 24, 22, rgb(220, 30, 40));  // lint
  scherm->fillTriangle(38, 0, 26, 0, 24, 22, rgb(30, 90, 220));
  scherm->fillCircle(24, 36, 20, rgb(150, 105, 0));
  scherm->fillCircle(24, 36, 18, rgb(255, 200, 30));
  scherm->fillCircle(24, 36, 14, ZWART);
  tekenEmoji(scherm, 0x80 + BD_EMOJI[n], 14, 26, 3);
  const int16_t mid = 87;  // midden van de rechterkant
  auto regel = [&](const char *s, int16_t y, uint16_t k) { tekst(s, mid - tekstBreedte(s, 1) / 2, y, 1, k); };
  regel("BADGE!", 8, GEEL);
  regel(BD_NAAM[n][0], 24, WIT);
  regel(BD_NAAM[n][1], 34, WIT);
  if (bdg.datum[n]) {
    char d[12];
    snprintf(d, sizeof(d), "%d-%d-%d", (int)(bdg.datum[n] % 100), (int)(bdg.datum[n] / 100 % 100), (int)(bdg.datum[n] / 10000));
    regel(d, 52, GRIJS);
  }
}
void apiBadges() {
  String o = "{\"tot\":" + String(bdg.tot) + ",\"mmt\":" + String(bdg.mmt) + ",\"d\":[";
  for (int i = 0; i < BD_AANTAL; i++) o += (i ? "," : "") + String(bdg.datum[i]);
  o += "]}";
  server.send(200, "application/json", o);
}
void apiBadgeToon() {  // een verdiende badge nog eens op het scherm
  int n = server.arg("n").toInt();
  if (!server.hasArg("n") || n < 0 || n >= BD_AANTAL || !bdg.datum[n]) { stuurFout("die badge heb je nog niet"); return; }
  if (isNacht()) { stuurFout("'s nachts niet, probeer het overdag"); return; }
  badgeWacht |= 1 << n;
  badgeStart = 0;
  stuurOk();
}
