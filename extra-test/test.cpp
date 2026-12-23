// Test van de rekenbestanden van versie 5.52 op een gewone computer:
//   g++ -std=c++17 -Wall -I../03_Lichtkrant test.cpp -o /tmp/extra-test && /tmp/extra-test [meteoalarm.xml]
#include <stdio.h>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "Buien.h"
#include "WeerCode.h"
#include "Muziek.h"
#include "Spel.h"
static int fouten = 0, gedaan = 0;
#define CHECK(c) do { gedaan++; if (!(c)) { printf("FOUT regel %d: %s\n", __LINE__, #c); fouten++; } } while (0)

static std::string bui(int t0, std::vector<int> v) {
  std::string s;
  char b[16];
  for (int i = 0; i < 24; i++) { int t = (t0 + i * 5) % 1440; snprintf(b, sizeof(b), "%03d|%02d:%02d\r\n", i < (int)v.size() ? v[i] : 0, t / 60, t % 60); s += b; }
  return s;
}
static void testBuien() {
  Buien b;
  int m; uint8_t top; char t[24];
  CHECK(!buiLees("", b)); CHECK(!buiLees("<html>storing</html>", b)); CHECK(!buiLees("000|25:00\n", b));
  CHECK(buiLees(bui(600, {}).c_str(), b) && b.n == 24 && b.t0 == 600);
  CHECK(buiStand(b, 603, m, top) == BUI_DROOG);
  CHECK(fabsf(buiMm(109) - 1.0f) < 0.01f && fabsf(buiMm(77) - 0.1f) < 0.01f && buiMm(0) == 0);
  // regen begint om 10:15, nu is het 10:03
  CHECK(buiLees(bui(600, {0, 0, 0, 90, 110, 120, 100}).c_str(), b));
  CHECK(buiStand(b, 603, m, top) == BUI_KOMT && m == 12 && top == 120);
  CHECK(buiTekst(BUI_KOMT, m, top, false, t, sizeof(t)) && !strcmp(t, "REGEN OVER 12 MIN"));
  CHECK(buiTekst(BUI_KOMT, 105, 200, false, t, sizeof(t)) && !strcmp(t, "ZWARE BUI OVER 105 MI") == 0 && strlen(t) <= 22);
  CHECK(buiTekst(BUI_KOMT, m, top, true, t, sizeof(t)) && !strcmp(t, "NEERSLAG OVER 12 MIN"));
  // midden in de bui: droog over 27 - 3 = om 10:35
  CHECK(buiStand(b, 618, m, top) == BUI_NU && m == 17);
  CHECK(buiTekst(BUI_NU, m, top, false, t, sizeof(t)) && !strcmp(t, "DROOG OVER 17 MIN"));
  // één losse spetter telt niet, één stevig vak wel
  CHECK(buiLees(bui(600, {0, 0, 80}).c_str(), b) && buiStand(b, 600, m, top) == BUI_DROOG);
  CHECK(buiLees(bui(600, {0, 0, 105}).c_str(), b) && buiStand(b, 600, m, top) == BUI_KOMT && m == 10);
  // 5 minuten droog tussendoor is dezelfde bui
  CHECK(buiLees(bui(600, {100, 100, 0, 100, 100}).c_str(), b) && buiStand(b, 600, m, top) == BUI_NU && m == 25);
  // de hele twee uur nat: geen eindtijd bekend, dan geen regel
  CHECK(buiLees(bui(600, std::vector<int>(24, 100)).c_str(), b) && buiStand(b, 600, m, top) == BUI_NU && m == -1);
  CHECK(!buiTekst(BUI_NU, m, top, false, t, sizeof(t)));
  // over middernacht: eerste waarde 23:50, regen om 00:10, nu 23:52
  CHECK(buiLees(bui(1430, {0, 0, 0, 0, 110, 110}).c_str(), b) && buiStand(b, 1432, m, top) == BUI_KOMT && m == 18);
  CHECK(buiStand(b, 2, m, top) == BUI_KOMT && m == 8);
  // eerste waarde ligt een paar minuten in de toekomst (zo geeft Buienradar het echt: 21:57 -> 22:00)
  CHECK(buiLees(bui(1320, {110, 110}).c_str(), b) && buiStand(b, 1317, m, top) == BUI_NU);
  // oude gegevens (uren geleden) niet gebruiken
  CHECK(buiLees(bui(600, {110, 110}).c_str(), b) && buiStand(b, 900, m, top) == BUI_DROOG);
  // alarm: één keer per bui
  BuiAlarm a;
  uint32_t ms = 1000;
  CHECK(!a.stap(BUI_DROOG, -1, 15, ms));
  CHECK(!a.stap(BUI_KOMT, 40, 15, ms));
  CHECK(a.stap(BUI_KOMT, 15, 15, ms));
  CHECK(!a.stap(BUI_KOMT, 14, 15, ms + 60000));
  CHECK(!a.stap(BUI_DROOG, -1, 15, ms + 120000));          // verwachting even weg
  CHECK(!a.stap(BUI_KOMT, 10, 15, ms + 300000));           // en weer terug: niet nog eens
  CHECK(!a.stap(BUI_NU, 20, 15, ms + 1900000));
  CHECK(!a.stap(BUI_KOMT, 60, 15, ms + 2000000));          // droog, volgende bui over een uur: weer scherp
  CHECK(a.stap(BUI_KOMT, 15, 15, ms + 4000000));
  BuiAlarm c;
  CHECK(!c.stap(BUI_NU, 20, 15, ms));                      // het regent al bij het opstarten
}

static std::string ingang(const char *kleur, const char *ernst, const char *wat, const char *onset, const char *expires, const char *gebied, const char *type = "Alert") {
  std::string s = "<entry>\n <cap:areaDesc>x</cap:areaDesc>\n <cap:event>";
  s += ernst; s += " "; s += wat; s += "</cap:event><cap:expires>"; s += expires; s += "</cap:expires><cap:onset>"; s += onset;
  s += "</cap:onset><cap:severity>"; s += ernst; s += "</cap:severity><cap:message_type>"; s += type; s += "</cap:message_type><cap:status>Actual</cap:status>";
  s += gebied; s += "<title>"; s += kleur; s += " "; s += wat; s += " Warning issued for The Netherlands - Zuid-Nederland</title></entry>\n";
  return s;
}
static void lees(WeerCodeLezer &l, const std::string &s, uint32_t nu, size_t blok = 512) {
  l.begin(51.69f, 5.30f, "NL013", nu);
  for (size_t i = 0; i < s.size(); i += blok) l.lees((const uint8_t *)s.data() + i, s.size() - i < blok ? s.size() - i : blok);
}
static void testCodes(const char *bestand) {
  CHECK(wcTijd("2026-12-23T20:40:26+00:00") == 1798058426u);
  CHECK(wcTijd("2026-12-23T21:40:26+01:00") == 1798058426u);
  CHECK(wcTijd("2026-12-23T20:40:26.802268Z") == 1798058426u);
  CHECK(wcTijd("1970-01-01T00:00:00Z") == 0 && wcTijd("onzin") == 0);
  uint32_t nu = 1798058426u;
  const char *van = "2026-12-23T18:00:00+00:00", *tot = "2026-12-24T06:00:00+00:00";
  std::string zuid = "<cap:polygon>51.9,4.2 51.9,6.2 51.2,6.2 51.2,4.2 51.9,4.2</cap:polygon>";
  std::string noord = "<cap:polygon>53.5,4.9 53.5,7.1 52.6,7.1 52.6,4.9 53.5,4.9</cap:polygon>";
  std::string prov = "<cap:geocode><valueName>EMMA_ID</valueName><value>NL013</value></cap:geocode>";
  WeerCodeLezer l;
  std::string s = "<feed>" + ingang("Yellow", "Moderate", "Wind", van, tot, zuid.c_str()) + "</feed>";
  for (size_t blok : {1, 7, 512}) { lees(l, s, nu, blok); CHECK(l.compleet && l.gelezen == 1 && l.n == 1 && l.lijst[0].kleur == WC_GEEL && l.lijst[0].soort == WG_WIND); }
  lees(l, "<feed>" + ingang("Orange", "Severe", "Thunderstorm", van, tot, noord.c_str()) + "</feed>", nu); CHECK(l.n == 0 && l.gelezen == 1);
  lees(l, "<feed>" + ingang("Red", "Extreme", "Snow-ice", van, tot, prov.c_str()) + "</feed>", nu); CHECK(l.n == 1 && l.lijst[0].kleur == WC_ROOD && l.lijst[0].soort == WG_GLAD);
  // groen, ingetrokken en verlopen tellen niet
  lees(l, "<feed>" + ingang("Green", "Minor", "Fog", van, tot, zuid.c_str()) + ingang("Orange", "Severe", "Wind", van, tot, zuid.c_str(), "Cancel") +
              ingang("Yellow", "Moderate", "Wind", "2026-12-22T00:00:00+00:00", "2026-12-23T00:00:00+00:00", zuid.c_str()) + "</feed>", nu);
  CHECK(l.gelezen == 3 && l.n == 0);
  // twee stukken van dezelfde waarschuwing worden er één; de kleur van de volgende lekt niet door
  lees(l, "<feed>" + ingang("Yellow", "Moderate", "Fog", van, "2026-12-23T23:00:00+00:00", zuid.c_str()) + ingang("Yellow", "Moderate", "Fog", "2026-12-23T23:00:00+00:00", tot, zuid.c_str()) +
              ingang("Orange", "Severe", "Rain", "2026-12-24T03:00:00+00:00", tot, prov.c_str()) + ingang("Yellow", "Moderate", "Wind", van, tot, noord.c_str()) + "</feed>", nu);
  CHECK(l.n == 2 && l.lijst[0].soort == WG_MIST && l.lijst[0].tot == wcTijd(tot) && l.lijst[1].kleur == WC_ORANJE && l.lijst[1].soort == WG_REGEN);
  CHECK(wcKies(l.lijst, l.n, nu, 43200, 1) == 0);                              // geel geldt nu, oranje pas later
  CHECK(wcKies(l.lijst, l.n, wcTijd("2026-12-24T04:00:00Z"), 43200, 1) == 1);  // dan geldt oranje
  CHECK(wcKies(l.lijst, l.n, nu, 43200, 2) == 1);                              // alleen vanaf oranje: de komende
  CHECK(wcKies(l.lijst, l.n, nu, 3600, 2) == -1);
  // meer dan vier soorten: de ergste blijven
  std::string v = "<feed>";
  for (const char *w : {"Wind", "Fog", "Rain", "Flood"}) v += ingang("Yellow", "Moderate", w, van, tot, zuid.c_str());
  v += ingang("Red", "Extreme", "Thunderstorm", van, tot, zuid.c_str()) + "</feed>";
  lees(l, v, nu); CHECK(l.n == 4 && l.lijst[wcKies(l.lijst, l.n, nu, 0, 1)].kleur == WC_ROOD);
  lees(l, s.substr(0, s.size() / 2), nu); CHECK(!l.compleet && l.n == 0);  // afgebroken verbinding
  // langste regel onder de klok
  for (int k = 1; k < 4; k++) for (int g = 0; g < 12; g++) CHECK(strlen("CODE ") + strlen(WC_KLEURNAAM[k]) + 1 + strlen(WC_GEVAAR[g]) <= 21);
  if (bestand) {
    std::ifstream f(bestand);
    std::stringstream ss; ss << f.rdbuf();
    std::string x = ss.str();
    uint32_t t = 1798058426u;
    lees(l, x, t);
    printf("echte feed: %d waarschuwingen, compleet %d, voor ons %d\n", l.gelezen, l.compleet, l.n);
    CHECK(l.compleet && l.gelezen > 0);
    // zelfde feed, maar dan alsof we in Harlingen wonen
    l.begin(53.17f, 5.42f, "NL809", t); l.lees((const uint8_t *)x.data(), x.size());
    printf("in Harlingen: %d", l.n); for (int i = 0; i < l.n; i++) printf(" [%s %s %u-%u]", WC_KLEURNAAM[l.lijst[i].kleur], WC_GEVAAR[l.lijst[i].soort], l.lijst[i].van, l.lijst[i].tot); printf("\n");
  }
}

static void testMuziek() {
  const char *j = R"({"timestamp":1,"context":{"type":"playlist","name":"FOUT"},"progress_ms": 61234,"item":{"album":{"name":"Album","artists":[{"name":"FOUT2"}],"images":[{"url":"https:\/\/x","height":640}]},
   "artists":[{"external_urls":{"spotify":"x"},"name":"Bl\u00f8f","type":"artist"},{"name":"Counting Crows"}],"available_markets":["NL","BE"],"disc_number":1,"duration_ms":201000,"explicit":false,"external_ids":{"isrc":"x"},
   "name":"Holiday \"In\" Spain \ud83c\udf89","popularity":60,"track_number":3},"currently_playing_type":"track","is_playing":true})";
  MuziekLezer l;
  for (size_t blok : {1, 5, 4096}) {
    l.begin();
    size_t n = strlen(j);
    for (size_t i = 0; i < n; i += blok) l.lees((const uint8_t *)j + i, n - i < blok ? n - i : blok);
    CHECK(l.klaar && l.m.speelt && l.m.plekMs == 61234 && l.m.duurMs == 201000);
    CHECK(!strcmp(l.m.titel, "Holiday \"In\" Spain \xF0\x9F\x8E\x89"));
    CHECK(!strcmp(l.m.artiest, "Bl\xC3\xB8" "f, Counting Crows"));
  }
  const char *p = R"({"is_playing":false,"item":{"name":"Aflevering 12","duration_ms":1800000,"show":{"name":"De Podcast","publisher":"x"}},"progress_ms":null})";
  l.begin(); l.lees((const uint8_t *)p, strlen(p));
  CHECK(l.klaar && !l.m.speelt && !strcmp(l.m.titel, "Aflevering 12") && !strcmp(l.m.artiest, "De Podcast"));
  const char *leeg = R"({"is_playing":true,"item":null,"currently_playing_type":"ad"})";
  l.begin(); l.lees((const uint8_t *)leeg, strlen(leeg)); CHECK(l.klaar && l.m.speelt && !l.m.titel[0]);
  // te lange titel: netjes afgekapt, geen half teken; diepe nesting en rommel mogen niets stukmaken
  std::string lang = "{\"item\":{\"name\":\"";
  for (int i = 0; i < 80; i++) lang += "\xC3\xA9";
  lang += "\"}}";
  l.begin(); l.lees((const uint8_t *)lang.data(), lang.size()); CHECK(strlen(l.m.titel) == 94);
  std::string diep(400, '['); diep += std::string(400, ']');
  l.begin(); l.lees((const uint8_t *)diep.data(), diep.size());
  uint32_t r = 7;
  for (int k = 0; k < 20000; k++) { r = r * 1103515245 + 12345; uint8_t c = "{}[]\",:\\u0n1a\xC3"[(r >> 16) % 15]; l.lees(&c, 1); }
  CHECK(strlen(l.m.titel) < sizeof(l.m.titel) && strlen(l.m.artiest) < sizeof(l.m.artiest));
}

// Namaakscherm; drawChar tekent alleen een blokje per letter, dat is genoeg om te vergelijken
struct Scherm {
  uint16_t p[64][128] = {};
  int buiten = 0;
  uint16_t color565(uint8_t r, uint8_t g, uint8_t b) { return (r & 0xF8) << 8 | (g & 0xFC) << 3 | b >> 3; }
  void drawPixel(int16_t x, int16_t y, uint16_t k) { if (x < 0 || y < 0 || x > 127 || y > 63) { buiten++; return; } p[y][x] = k; }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t k) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) drawPixel(x + i, y + j, k); }
  void drawChar(int16_t x, int16_t y, unsigned char c, uint16_t k, uint16_t, uint8_t sz) { for (int j = 0; j < 7 * sz; j++) for (int i = 0; i < 5 * sz; i++) if ((c * 7 + i / sz * 3 + j / sz * 5) % 3) drawPixel(x + i, y + j, k); }
};
static bool gelijk(const Scherm &a, const Scherm &b) { return !memcmp(a.p, b.p, sizeof(a.p)); }
// Het beeld dat stukje bij beetje is bijgewerkt, moet precies hetzelfde zijn als een beeld dat in één keer wordt getekend
static void testSpel() {
  int gelijkFout = 0, buiten = 0, potjes = 0, maxLang = 0, winst[2] = {0, 0};
  uint32_t nu = 1000;
  for (int spel = 0; spel < 60; spel++) {
    Spel *s = new Spel;
    Scherm *a = new Scherm;
    bool snake = spel % 2;
    s->begin(snake ? SP_SNAKE : SP_PONG, spel % 4 == 2 ? 2 : 1, spel % 3, spel % 4 == 3, 5, 1234 + spel * 77);
    s->stap(a, nu, true);
    s->start(nu);
    uint32_t r = spel * 99 + 1, begin = nu;
    while (s->fase != SF_KLAAR && nu - begin < 240000) {
      nu += 20 + (r % 7 == 0 ? 25 : 0);
      r = r * 1103515245 + 12345;
      if (snake) { if ((r >> 16) % 9 == 0) s->richting("udlr"[(r >> 20) % 4]); }
      else { if ((r >> 16) % 3 == 0) s->batje(0, (r >> 18) % 256); if (s->spelers == 2) s->batje(1, (r >> 10) % 256); }
      s->stap(a, nu, false);
      if ((r >> 8) % 11 == 0 && s->fase == SF_SPEEL) {
        Spel *k = new Spel(*s);
        Scherm *b = new Scherm;
        k->stap(b, nu, true);
        if (!gelijk(*a, *b)) gelijkFout++;
        buiten += b->buiten;
        delete k; delete b;
      }
      if ((r >> 6) % 997 == 0) { s->hervat(nu); }  // onderbroken door een melding
    }
    if (s->fase == SF_KLAAR) { potjes++; if (!snake && s->spelers == 1) winst[s->winnaar - 1]++; }
    if (snake && s->score > maxLang) maxLang = s->score;
    s->stap(a, nu, false);
    s->start(nu);
    CHECK(s->score == 0 && s->punt[0] == 0);
    buiten += a->buiten;
    delete s; delete a;
  }
  printf("spellen: %d potjes uitgespeeld, beste slang %d, willekeurig tegen de computer: %d gewonnen, %d verloren\n", potjes, maxLang, winst[0], winst[1]);
  CHECK(gelijkFout == 0);
  if (gelijkFout) printf("  %d keer een ander beeld\n", gelijkFout);
  CHECK(potjes > 50);
  // een speler die de bal netjes volgt moet op elk niveau kunnen winnen van 'makkelijk', en 'moeilijk' moet moeilijker zijn
  int gew[3] = {0, 0, 0};
  for (int niv = 0; niv < 3; niv++)
    for (int q = 0; q < 12; q++) {
      Spel s; Scherm *a = new Scherm;
      s.begin(SP_PONG, 1, niv, false, 0, 5 + q * 31 + niv);
      s.start(nu);
      uint32_t begin = nu;
      uint32_t r = q + 3;
      while (s.fase != SF_KLAAR && nu - begin < 600000) {
        nu += 20;
        r = r * 1103515245 + 12345;
        // de bal zoeken op het scherm (3x3 wit), zoals een mens: met een foutje
        int by = -1; for (int y = 0; y < 62 && by < 0; y++) for (int x = 8; x < 120; x++) if (a->p[y][x] == 0xFFFF && a->p[y + 2][x + 2] == 0xFFFF) { by = y; break; }
        if (by >= 0 && (r >> 16) % 4 == 0) s.batje(0, (by - 6 + (int)((r >> 20) % 13) - 6) * 255 / 50);
        s.stap(a, nu, false);
      }
      if (s.winnaar == 1) gew[niv]++;
      delete a;
    }
  printf("een redelijke speler wint van de computer: makkelijk %d/12, gewoon %d/12, moeilijk %d/12\n", gew[0], gew[1], gew[2]);
  CHECK(gew[0] >= 9 && gew[0] >= gew[2]);
  // Snake: achteruit mag niet, door de muur wel als dat aan staat
  Spel s; Scherm *a = new Scherm;
  s.begin(SP_SNAKE, 1, 1, false, 0, 9); s.start(nu); s.richting('l');
  uint32_t t0 = nu;
  while (s.fase != SF_KLAAR && nu - t0 < 20000) { nu += 20; s.stap(a, nu, false); }
  CHECK(s.fase == SF_KLAAR && nu - t0 > 2400 + 20 * 100);  // rechtdoor tegen de muur
  s.begin(SP_SNAKE, 1, 1, true, 0, 9); s.start(nu); t0 = nu;
  while (s.fase != SF_KLAAR && nu - t0 < 20000) { nu += 20; s.stap(a, nu, false); }
  CHECK(s.fase == SF_SPEEL);
  delete a;
}
int main(int argc, char **argv) {
  testBuien();
  testCodes(argc > 1 ? argv[1] : nullptr);
  testMuziek();
  testSpel();
  if (fouten) printf("%d FOUTEN van %d\n", fouten, gedaan); else printf("alles goed (%d controles)\n", gedaan);
  return fouten ? 1 : 0;
}
