// Test van de rekenbestanden (tijd, meldingen, buien, weercodes, muziek, spel, nieuws, muziekweek, thuiskomst, verjaardagen) op een gewone computer:
//   g++ -std=c++17 -Wall -I../03_Lichtkrant test.cpp -o /tmp/extra-test && /tmp/extra-test [meteoalarm.xml [nieuws.xml]]
#include <stdio.h>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include "Tijd.h"
#include "Meldingen.h"
#include "Buien.h"
#include "WeerCode.h"
#include "Muziek.h"
#include "MuziekBeeld.h"
#include "Spel.h"
#include "Nieuws.h"
#include "MuziekWeek.h"
#include "Thuis.h"
#include "KlokKleur.h"
#include "Herstart.h"
#include "Jarigen.h"
#include "Blus.h"
static int fouten = 0, gedaan = 0;
#define CHECK(c) do { gedaan++; if (!(c)) { printf("FOUT regel %d: %s\n", __LINE__, #c); fouten++; } } while (0)

static void testTijd() {
  // twee kernen: 'toen' is net iets later gezet dan 'nu' gelezen
  CHECK(verstreken(1000, 1000) == 0 && verstreken(1500, 1000) == 500);
  CHECK(verstreken(1000, 1003) == 0);                                    // gaf eerst 4294967293 ms: valse herstart, AMBER Alert weg
  CHECK(verstreken(300001, 0) > 300000 && verstreken(86400001u, 0) > 86400000u);
  CHECK(verstreken(5, 0xFFFFFFF0u) == 21);                               // na 49 dagen begint de teller opnieuw: blijft goed gaan
  // 'volgende' is een moment hooguit een uur vooruit; het onderdeel kan weken uit gestaan hebben
  CHECK(isTijd(1000, 1000) && isTijd(1001, 1000) && !isTijd(1000, 1001) && !isTijd(0, 900000));
  CHECK(!isTijd(0xFFFFFF00u, 500) && isTijd(600, 500));                  // over de 49 dagen heen
  CHECK(isTijd(30u * 86400000u, 1000));                                  // 30 dagen uit geweest: gaf eerst "nog niet"
  CHECK(minutenSinds(12 * 60 + 5, "12:01") == 4 && minutenSinds(720, "12:00") == 0);
  CHECK(minutenSinds(719, "12:00") == 0 && minutenSinds(715, "12:00") == 0);  // klok van de feed loopt voor
  CHECK(minutenSinds(2, "23:59") == 3 && minutenSinds(1439, "00:01") == 0);   // rond middernacht
  CHECK(minutenSinds(600, "18:00") == 16 * 60);                          // van gisteren
  CHECK(minutenSinds(600, "") == -1 && minutenSinds(600, "onzin") == -1 && minutenSinds(600, nullptr) == -1);
}

static bool heleUtf8(const char *t) {  // geen halve letters
  for (const unsigned char *b = (const unsigned char *)t; *b;) {
    int n = *b < 0x80 ? 0 : *b >= 0xF0 ? 3 : *b >= 0xE0 ? 2 : *b >= 0xC0 ? 1 : -1;
    if (n < 0) return false;
    for (b++; n; n--, b++) if ((*b & 0xC0) != 0x80) return false;
  }
  return true;
}
static Melding uitFeed(const char *titel) {  // één item door de echte lezer en het filter
  static Filter f;
  kopie(f.plaatsen, "'s-Hertogenbosch\nDen Bosch\nRosmalen", sizeof(f.plaatsen));
  kopie(f.regio, "Den Bosch, Uden, Oss", sizeof(f.regio));
  kopie(f.llcaps, "0923993, 1420059, 0120901", sizeof(f.llcaps));
  static Verzamelaar v;
  v.begin(&f);
  std::string a = std::string("<title>") + titel + "</title>";
  rssRegel(v, "<item>"); rssRegel(v, a.c_str()); rssRegel(v, "<pubDate>Fri, 25 Dec 2026 11:39:55 +0100</pubDate>"); rssRegel(v, "</item>");
  v.klaar();
  Melding leeg;
  memset(&leeg, 0, sizeof(leeg));
  leeg.dienst = 99;
  return v.n ? v.gevonden[0] : leeg;
}
static void testMeldingen() {
  Melding m = uitFeed("1120121  - A1 Rosmalen Rit: 146880");
  CHECK(m.dienst == D_AMBU && !strcmp(m.prio, "A1") && m.rit == 146880 && !strcmp(m.plaats, "ROSMALEN") && !strcmp(m.tijd, "11:39"));
  CHECK(uitFeed("2029577  - A2 Vogelwaarde rit: 230820 (Directe inzet: ja)").dienst == 99);  // andere plaats
  // "politie" in de tekst maakt van een brandweer- of ambulancerit geen politiemelding
  m = uitFeed("1002157  - P 1 BNH-01 Assistentie politie Hinthamerstraat 's-Hertogenbosch 212431"); CHECK(m.dienst == D_BRW && !strcmp(m.prio, "P1"));
  m = uitFeed("1120121  - A1 Politiebureau Vogelstraat 's-Hertogenbosch Rit: 146881"); CHECK(m.dienst == D_AMBU && m.rit == 146881);
  CHECK(uitFeed("1130999  - Persinformatie politie 's-Hertogenbosch").dienst == D_POL);
  // tekens uit de feed
  char s[64];
  strcpy(s, "Caf&#233; &#8217;t Hoekje &amp; zo&nbsp;&#x2013; ok"); ontsnap(s); CHECK(!strcmp(s, "Caf\xC3\xA9 't Hoekje & zo - ok"));
  strcpy(s, "a & b; &#0; &#128512;"); ontsnap(s); CHECK(!strcmp(s, "a & b; &#0; &#128512;") || !strcmp(s, "a & b; &#0;  "));
  strcpy(s, "&#39;s-Hertogenbosch &lt;x&gt; &quot;y&quot; &apos;"); ontsnap(s); CHECK(!strcmp(s, "'s-Hertogenbosch <x> \"y\" '"));
  m = uitFeed("1120121  - A2 Caf&#233;straat &#39;s-Hertogenbosch"); CHECK(strstr(m.omschrijving, "CAFESTRAAT") && !strcmp(m.plaats, "DEN BOSCH"));
  // hele woorden: afstand en aanrijtijd van de goede plaats
  CHECK(heelWoord("ESCH", "ESCH") && !heelWoord("HEESCH", "ESCH") && !heelWoord("ROSSUM", "OSS") && !heelWoord("OSSENDRECHT", "OSS") && !heelWoord("UDENHOUT", "UDEN"));
  CHECK(heelWoord("S HERTOGENBOSCH", "HERTOGENBOSCH") && heelWoord("HEESWIJK DINTHER", "DINTHER") && heelWoord("SINT MICHIELSGESTEL", "MICHIELSGESTEL") && !heelWoord("MOERGESTEL", "MICHIELSGESTEL"));
  CHECK(heelWoord("ROSSUM OSS", "OSS") && !heelWoord("", "OSS") && !heelWoord("OSS", ""));
}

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
  CHECK(wcKies(l.lijst, l.n, nu, 43200, 1) == 1);                              // geel geldt nu, maar oranje komt eraan: die is belangrijker
  CHECK(wcKies(l.lijst, l.n, nu, 3600, 1) == 0);                               // oranje is nog te ver weg: dan geel
  CHECK(wcKies(l.lijst, l.n, wcTijd("2026-12-24T04:00:00Z"), 43200, 1) == 1);  // dan geldt oranje
  CHECK(wcKies(l.lijst, l.n, nu, 43200, 2) == 1);                              // alleen vanaf oranje: de komende
  CHECK(wcKies(l.lijst, l.n, nu, 3600, 2) == -1);
  {  // elke waarschuwing krijgt één keer een eigen kaart, de ergste eerst
    WeerCode c[4] = {{WC_GEEL, WG_WIND, nu - 100, nu + 90000}, {WC_ROOD, WG_WIND, nu + 3600, nu + 90000}, {WC_ORANJE, WG_REGEN, nu + 7200, nu + 90000}, {WC_ORANJE, WG_MIST, nu + 1800, nu + 90000}};
    WeerCodeGemeld g;
    CHECK(g.nieuw(c, 4, nu, 43200, 1) == 1); g.zet(c[1]);
    CHECK(g.al(c[0]));                                      // geel voor dezelfde wind hoeft daarna niet meer
    CHECK(g.nieuw(c, 4, nu, 43200, 1) == 3); g.zet(c[3]);   // twee keer oranje: wat het eerst ingaat
    CHECK(g.nieuw(c, 4, nu, 43200, 1) == 2); g.zet(c[2]);
    CHECK(g.nieuw(c, 4, nu, 43200, 1) == -1);
    g.opruimen(c, 4); CHECK(g.al(c[2]) && g.al(c[0]));
    g.opruimen(c, 2); CHECK(!g.al(c[2]) && g.al(c[1]));     // uit de lijst: mag later opnieuw
    CHECK(wcKies(c, 4, nu, 0, WC_ORANJE) == -1 && wcKies(c, 4, nu + 4000, 0, WC_ORANJE) == 1);  // herhalen: alleen wat nu geldt
  }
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
  const char *j = R"({"timestamp":1,"context":{"type":"playlist","name":"FOUT"},"progress_ms": 61234,"item":{"album":{"name":"Album","artists":[{"name":"FOUT2"}],"images":[{"url":"https:\/\/i.scdn.co\/image\/groot","height":640,"width":640},{"url":"https:\/\/i.scdn.co\/image\/midden","height":300,"width":300},{"height":64,"width":64,"url":"https:\/\/i.scdn.co\/image\/klein"}]},
   "artists":[{"external_urls":{"spotify":"x"},"images":[{"url":"https://fout","width":10}],"name":"Bl\u00f8f","type":"artist"},{"name":"Counting Crows"}],"available_markets":["NL","BE"],"disc_number":1,"duration_ms":201000,"explicit":false,"external_ids":{"isrc":"x"},
   "name":"Holiday \"In\" Spain \ud83c\udf89","popularity":60,"track_number":3},"currently_playing_type":"track","is_playing":true})";
  MuziekLezer l;
  for (size_t blok : {1, 5, 4096}) {
    l.begin();
    size_t n = strlen(j);
    for (size_t i = 0; i < n; i += blok) l.lees((const uint8_t *)j + i, n - i < blok ? n - i : blok);
    CHECK(l.klaar && l.m.speelt && l.m.plekMs == 61234 && l.m.duurMs == 201000);
    CHECK(!strcmp(l.m.titel, "Holiday \"In\" Spain \xF0\x9F\x8E\x89"));
    CHECK(!strcmp(l.m.artiest, "Bl\xC3\xB8" "f, Counting Crows"));
    CHECK(!strcmp(l.m.hoes, "https://i.scdn.co/image/klein"));
  }
  const char *p = R"({"is_playing":false,"item":{"name":"Aflevering 12","duration_ms":1800000,"show":{"name":"De Podcast","publisher":"x"}},"progress_ms":null})";
  l.begin(); l.lees((const uint8_t *)p, strlen(p));
  CHECK(l.klaar && !l.m.speelt && !strcmp(l.m.titel, "Aflevering 12") && !strcmp(l.m.artiest, "De Podcast") && !l.m.hoes[0]);
  // hoes van een aflevering, of anders van de podcast zelf; alleen te grote plaatjes of een te lang adres = geen hoes (5.57)
  auto hoes = [&](std::string x) { l.begin(); l.lees((const uint8_t *)x.data(), x.size()); CHECK(l.klaar); return std::string(l.m.hoes); };
  CHECK(hoes(R"({"item":{"images":[{"url":"https://a/640","width":640},{"url":"https://a/64","width":64}],"name":"x"},"is_playing":true})") == "https://a/64");
  CHECK(hoes(R"({"item":{"show":{"images":[{"url":"https://b/64","height":64,"width":64}],"name":"s"},"name":"x"}})") == "https://b/64");
  CHECK(hoes(R"({"item":{"album":{"images":[{"url":"https://a/640","width":640},{"url":"https://a/300","width":300}]}}})") == "");
  CHECK(hoes(R"({"item":{"album":{"images":[{"url":"https://a/geen","width":null}]}}})") == "");
  CHECK(hoes(R"({"item":{"album":{"images":[]},"name":"lokaal bestand"}})") == "");
  CHECK(hoes("{\"item\":{\"album\":{\"images\":[{\"width\":64,\"url\":\"https://" + std::string(100, 'a') + "\"}]}}}") == "");
  CHECK(hoes("{\"item\":{\"album\":{\"images\":[{\"width\":64,\"url\":\"https://" + std::string(400, 'a') + "\"}]}}}") == "");
  const char *leeg = R"({"is_playing":true,"item":null,"currently_playing_type":"ad"})";
  l.begin(); l.lees((const uint8_t *)leeg, strlen(leeg)); CHECK(l.klaar && l.m.speelt && !l.m.titel[0]);
  // te lange titel: netjes afgekapt, geen half teken; diepe nesting en rommel mogen niets stukmaken
  std::string lang = "{\"item\":{\"name\":\"";
  for (int i = 0; i < 80; i++) lang += "\xC3\xA9";
  lang += "\"}}";
  l.begin(); l.lees((const uint8_t *)lang.data(), lang.size()); CHECK(strlen(l.m.titel) == 94);
  std::string diep(400, '['); diep += std::string(400, ']');
  l.begin(); l.lees((const uint8_t *)diep.data(), diep.size());
  // de wachtrij (5.59): alleen de nummers onder "queue", in volgorde, en niet meer dan we vragen
  static std::vector<std::string> rij;
  static size_t hoeveel;
  auto op = [](const Muziek &m) { rij.push_back(std::string(m.titel) + "|" + m.artiest); return rij.size() < hoeveel; };
  std::string q = R"({"currently_playing":{"name":"Nu","artists":[{"name":"X"}],"album":{"name":"Fout","images":[{"url":"https://a/64","width":64}]}},"queue":[
   {"album":{"name":"Album","artists":[{"name":"Fout"}],"images":[{"url":"https://a/64","width":64}]},"artists":[{"name":"Bl\u00f8f"},{"name":"Counting Crows"}],"duration_ms":1000,"name":"Holiday in Spain","type":"track"},
   {"artists":[{"name":"Adele"}],"name":"Someone Like You","external_ids":{"name":"fout"}},{"name":"Aflevering","show":{"name":"De Podcast","images":[]}},{"name":"Vier","artists":[]}],"name":"fout"})";
  for (size_t stuk : {(size_t)1, (size_t)7, q.size()}) for (size_t wil : {(size_t)2, (size_t)9}) {
    rij.clear(); hoeveel = wil;
    l.begin(op);
    for (size_t i = 0; i < q.size(); i += stuk) l.lees((const uint8_t *)q.data() + i, std::min(stuk, q.size() - i));
    CHECK(l.klaar && rij.size() == std::min(wil, (size_t)4));
    CHECK(rij[0] == "Holiday in Spain|Bl\xC3\xB8" "f, Counting Crows" && rij[1] == "Someone Like You|Adele");
    if (wil > 2) CHECK(rij[2] == "Aflevering|De Podcast" && rij[3] == "Vier|");
  }
  for (const char *x : {R"({"currently_playing":null,"queue":[]})", R"({"queue":null})", R"({"queue":{"name":"x"}})", R"({"item":{"name":"x"}})"}) {
    rij.clear(); hoeveel = 9; l.begin(op); l.lees((const uint8_t *)x, strlen(x)); CHECK(l.klaar && rij.empty());
  }
  l.begin();
  uint32_t r = 7;
  for (int k = 0; k < 20000; k++) { r = r * 1103515245 + 12345; uint8_t c = "{}[]\",:\\u0n1a\xC3"[(r >> 16) % 15]; l.lees(&c, 1); }
  CHECK(strlen(l.m.titel) < sizeof(l.m.titel) && strlen(l.m.artiest) < sizeof(l.m.artiest));
}

// Namaakscherm; drawChar tekent alleen een blokje per letter, dat is genoeg om te vergelijken
struct Scherm {
  uint16_t p[64][128] = {};
  int buiten = 0;
  // stroommeting van Scherm128 (5.59)
  uint32_t som = 0, vul = 0;
  void telBegin() { som = 0; }
  uint32_t telEind() { return som; }
  void zetVul(uint32_t v) { vul = v; }
  uint16_t color565(uint8_t r, uint8_t g, uint8_t b) { return (r & 0xF8) << 8 | (g & 0xFC) << 3 | b >> 3; }
  void drawPixel(int16_t x, int16_t y, uint16_t k) { som += (k >> 11) + (k >> 6 & 31) + (k & 31); if (x < 0 || y < 0 || x > 127 || y > 63) { buiten++; return; } p[y][x] = k; }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t k) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) drawPixel(x + i, y + j, k); }
  void drawChar(int16_t x, int16_t y, unsigned char c, uint16_t k, uint16_t, uint8_t sz) { for (int j = 0; j < 7 * sz; j++) for (int i = 0; i < 5 * sz; i++) if ((c * 7 + i / sz * 3 + j / sz * 5) % 3) drawPixel(x + i, y + j, k); }
};
static bool gelijk(const Scherm &a, const Scherm &b) { return !memcmp(a.p, b.p, sizeof(a.p)); }
// Spotify op het scherm (5.57): bijgewerkt beeld = in een keer getekend beeld, niets buiten het scherm, en rare titels geven geen crash
static uint8_t proefLetter(char c, uint8_t k) { return c == ' ' ? 0 : (uint8_t)(c * 37 + k * 11) & 0x7F; }
static void testMuziekBeeld() {
  CHECK(hoesAdresGoed("https://i.scdn.co/image/ab67616d00004851ab") && hoesAdresGoed("https://image-cdn-ak.spotifycdn.com/image/a1"));
  for (const char *u : {"http://i.scdn.co/image/a", "https://i.scdn.co.fout.nl/a", "https://scdn.co@fout.nl/a", "https://fout.nl/i.scdn.co/a", "https://i.scdn.co", "https://i.scdn.co:99/a", "https://.scdn.co/a b", ""}) CHECK(!hoesAdresGoed(u));
  MbRegels r;
  CHECK(mbBreek("HOLIDAY IN SPAIN", 16, 2, r) == 2 && r.lengte[0] == 10 && r.begin[1] == 11 && r.lengte[1] == 5);
  CHECK(mbBreek("NEDERLANDSTALIG", 15, 4, r) == 0 && mbBreek("A B C D E F G H I J K L M", 25, 2, r) == 0 && mbBreek("", 0, 2, r) == 0);
  CHECK(mbKortTot("COME TOGETHER - REMASTERED 2009") == 13 && mbKortTot("ENTER SANDMAN (FEAT. X)") == 13 && mbKortTot("(INTRO)") == 0 && mbKortTot("HALLO") == 0);
  static uint32_t hoes[2048], v1[512], v2[512];
  HoesKleur hk;
  CHECK(hk.kleur(0, 0, 0, 0, 0) == 0 && hk.kleur(8, 8, 8, 1, 1) == 0 && hk.kleur(255, 255, 255, 3, 2) == 0xFFDF);
  for (int i = 0; i < 4096; i++) woordZet16(hoes, i, hk.kleur(i % 256, i / 16, 255 - i % 256, i % 64, i / 64));
  uint8_t kr = 200, kg = 90, kb = 40;
  // de hoes meten en dimmen (5.59): wit geeft het meeste licht en wordt gedimd, een donkere hoes blijft zoals hij is
  HoesMaat wit, donker, rood;
  for (int i = 0; i < 4096; i++) { wit.punt(255, 255, 255); donker.punt(20, 20, 24); rood.punt(i < 400 ? 200 : 30, 30, 30); }
  CHECK(wit.licht() == 100 && wit.deel(20) == 51 && wit.deel(50) == 128 && donker.licht() < 2 && donker.deel(20) == 256 && HoesMaat().deel(20) == 256);
  uint8_t c1, c2, c3;
  wit.opvallend(c1, c2, c3); CHECK(c1 == 200 && c2 == 200 && c3 == 200);
  HoesMaat().opvallend(c1, c2, c3); CHECK(c1 == 200 && c2 == 200 && c3 == 200);
  rood.opvallend(c1, c2, c3); CHECK(c1 == 255 && c2 < 80 && c3 < 80);
  hk.dim(51); CHECK((hk.kleur(255, 255, 255, 0, 0) >> 11) < 20 && hk.kleur(255, 255, 255, 0, 0) != 0); hk.dim(256);
  const char *titels[] = {"", "A", "HOLIDAY IN SPAIN", "BOHEMIAN RHAPSODY - REMASTERED 2011", "NEDERLANDSTALIGHEIDSLIEDJE MET EEN HELE LANGE TITEL", "          ", "A B C D E F G H I J K L M N O P Q R S T U V W X Y Z",
                          "EEN TWEE DRIE VIER VIJF ZES ZEVEN ACHT NEGEN TIEN ELF TWAALF DERTIEN VEERTIEN VIJFTIEN ZESTIEN ZEVE"};
  int fout = 0, buiten = 0;
  for (const char *t : titels) for (const char *a : titels) for (int stijl = 0; stijl < 3; stijl++) for (uint32_t duur : {0u, 4000u, 201000u, 36000000u}) {
    MuziekBeeld<Scherm> b, c;
    b.plaat.maat(v1); c.plaat.maat(v2);
    static Scherm x, y;
    x = Scherm(); y = Scherm();
    bool volg = duur == 201000 || duur == 36000000;
    MuziekBeeld<Scherm>::Kleuren k = {1, 2, 3, 4, 5};
    MbStand m = {t, a, "22:31", duur / 3, duur, duur == 4000 ? nullptr : hoes, kr, kg, kb};
    m.metVolg = volg; m.volgT = a; m.volgA = t; m.volgR = a;
    uint32_t nu = 0xFFFFFF00u;  // ook als millis() rondloopt (na 49 dagen)
    if (stijl == MB_KLOK) b.beginBlok(&x, proefLetter, m, 41, k, nullptr, 0, nu, true); else b.begin(&x, proefLetter, stijl, m, nu, true);
    for (int i = 0; i < 30; i++) {
      nu += 40 + i * 7; m.plek += 40 + i * 7;
      if (stijl == MB_KLOK) b.stapBlok(&x, proefLetter, m, nu); else b.stap(&x, proefLetter, m, nu);
    }
    // lopende tekst begint bij een nieuw beeld weer vooraan, en de plaat draait: daarom alleen vergelijken waar de hoes, het teken en de balk staan
    if (stijl != MB_KLOK) {
      c.begin(&y, proefLetter, stijl, m, nu, true);
      for (int py = 0; py < 64; py++) for (int px = 0; px < 128; px++)
        if (((px < 64 && stijl == MB_HOES) || (px > 66 && (py < 14 || (stijl == MB_HOES && py >= (volg ? 47 : 55) && py < (volg ? 56 : 64))))) && x.p[py][px] != y.p[py][px]) fout++;
      // een ander nummer met een andere weergave, tussendoor pauze, en op willekeurige momenten komt de hoes binnen (5.59)
      int naar = stijl == MB_HOES ? MB_PLAAT : (int)(duur / 1000) % 2 ? MB_HOES : MB_PLAAT;
      m.titel = a; m.artiest = t; m.plek = 0; m.past = false; m.komt = true; m.volgVersie++;
      b.wissel(&x, proefLetter, naar, m, nu);
      for (int i = 0; i < 160; i++) {
        nu += 25; m.plek += 25;
        if (i == (int)(duur / 1000 % 37)) { m.past = true; m.komt = false; }
        m.pauze = i > 90 && i < 110;
        b.stap(&x, proefLetter, m, nu);
      }
      y = Scherm();
      c.begin(&y, proefLetter, naar, m, nu, true);
      for (int py = 0; py < 64; py++) for (int px = 0; px < 128; px++)
        if (((px < 64 && naar == MB_HOES) || (px > 66 && (py < 14 || (naar == MB_HOES && py >= (volg ? 47 : 55) && py < (volg ? 56 : 64))))) && x.p[py][px] != y.p[py][px]) fout++;
      if (b.weg()) fout++;
    }
    buiten += x.buiten + y.buiten;
  }
  // de plaat: bijgewerkt = in een keer getekend, waar de arm ook hangt en hoe ver de plaat ook weggeschoven is (5.59)
  {
    static Scherm x, y;
    x = Scherm();
    Plaat p, q;
    p.maat(v1); q.maat(v2); p.kleuren(&x, 200, 90, 40); q.kleuren(&x, 200, 90, 40);
    uint32_t z = 5;
    int anders = 0;
    for (int i = 0; i < 400; i++) {
      z = z * 1103515245 + 12345;
      uint16_t hoek = z >> 16;
      int ver = (z >> 7) % 1001, op = i % 3 ? 1000 : (z >> 3) % 1001, af = i % 4 ? 0 : (z >> 9) % 65;
      p.teken(&x, hoek, ver, i == 0, op, af);
      y = Scherm();
      q.teken(&y, hoek, ver, true, op, af);
      if (!gelijk(x, y)) anders++;
    }
    CHECK(anders == 0 && x.buiten == 0);
  }
  // de wachtrij op het scherm
  for (const char *t : titels) {
    static Scherm x;
    x = Scherm();
    WachtrijBeeld<Scherm> *w = new WachtrijBeeld<Scherm>;
    for (int i = 0; i < MB_RIJ; i++) { snprintf(w->t[i], sizeof(w->t[i]), "%s", t); snprintf(w->a[i], sizeof(w->a[i]), "%s", t); }
    w->begin(&x, proefLetter, 7, 4, "22:31", 1, 2, 3, 4, 0xFFFFFF00u);
    for (int i = 0; i < 300; i++) w->stap(&x, proefLetter, 0xFFFFFF00u + i * 40);
    buiten += x.buiten;
    delete w;
  }
  static Scherm h, l;  // de hoes heeft rechte hoeken en de bogen in het teken van Spotify staan recht (5.57.1)
  for (int i = 0; i < 4096; i++) woordZet16(hoes, i, 0xFFFF);
  mbHoes(&h, hoes);
  mbLogo(&l, 0, 0, 0xFFFF);
  int leeg = 0, scheef = 0;
  for (int i = 0; i < 4096; i++) if (!h.p[i / 64][i % 64]) leeg++;
  for (int i = 0; i < 169; i++) if (l.p[i / 13][i % 13] != l.p[i / 13][12 - i % 13]) scheef++;
  CHECK(leeg == 0 && scheef == 0);
  Muziek w;  // hoe snel we Spotify weer vragen (5.57.1)
  w.speelt = true; w.duurMs = 200000; w.plekMs = 1000;
  CHECK(muziekWacht(w, 0, false, false) == 4000 && muziekWacht(w, 0, true, true) == 20000);
  w.plekMs = 198000; CHECK(muziekWacht(w, 0, false, false) == 2600);
  w.plekMs = 200500; CHECK(muziekWacht(w, 0, false, false) == 1500);
  w.duurMs = 0; CHECK(muziekWacht(w, 0, false, false) == 4000);
  w.speelt = false;
  CHECK(muziekWacht(w, 1000, false, false) == 4000 && muziekWacht(w, 300000, true, false) == 8000 && muziekWacht(w, 700000, false, false) == 15000 &&
        muziekWacht(w, 0xFFFFFFFF, true, false) == 30000 && muziekWacht(w, 0xFFFFFFFF, false, true) == 75000);
  CHECK(fout == 0 && buiten == 0);
  if (fout || buiten) printf("  %d puntjes anders, %d buiten het scherm\n", fout, buiten);
}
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
// --- 5.61: nieuwskoppen, muziekweek, thuiskomst en de kleur van de klok ---
static void testNieuws(const char *bestand) {
  static KoppenLezer l;
  auto lees = [&](const std::string &x, size_t blok) { l.begin(); for (size_t i = 0; i < x.size(); i += blok) l.lees((const uint8_t *)x.data() + i, std::min(blok, x.size() - i)); };
  std::string x = "<?xml version=\"1.0\"?><rss><channel><title><![CDATA[NOS Nieuws]]></title><image><title>NOS</title></image>"
    "<item><title><![CDATA[Isra\xC3\xABl & 'de rest'  praten\n verder]]></title><description><![CDATA[<p>Tekst met <b>vet</b> en a < b</p>]]></description></item>"
    "<item><description><![CDATA[<p>Eerst de tekst</p>]]></description><title>Caf&eacute; &amp; bar: 5 &lt; 6 &#233;&#xE9;n Q&A</title></item>"
    "<item><title><![CDATA[Isra\xC3\xABl & 'de rest'  praten\n verder]]></title></item>"
    "<item><title></title></item><item><title><![CDATA[Haken [1] en ]] erin]]]></title></item></channel></rss>";
  for (size_t blok : {1, 3, 700}) {
    lees(x, blok);
    CHECK(l.n == 3);
    CHECK(!strcmp(l.kop[0].t, "Isra\xC3\xABl & 'de rest' praten verder"));
    CHECK(!strcmp(l.kop[1].t, "Caf & bar: 5 < 6 \xC3\xA9\xC3\xA9n Q&A"));  // onbekende code valt weg, de rest blijft goed
    CHECK(!strcmp(l.kop[2].t, "Haken [1] en ]] erin]"));
  }
  std::string lang = "<item><title><![CDATA[";
  for (int i = 0; i < 60; i++) lang += "w\xC3\xB6" "ord ";
  lees(lang + "]]></title></item>", 64);
  size_t n = strlen(l.kop[0].t);
  CHECK(l.n == 1 && heleUtf8(l.kop[0].t) && n < NK_LANG && n > 100 && !strcmp(l.kop[0].t + n - 5, "rd..."));
  std::string een = "<item><title>";
  for (int i = 0; i < 200; i++) een += "\xC3\xB6";
  lees(een + "</title></item>", 9);
  CHECK(l.n == 1 && heleUtf8(l.kop[0].t) && strlen(l.kop[0].t) < NK_LANG);
  std::string veel;
  for (int i = 0; i < 30; i++) veel += "<item><title>Kop nummer " + std::to_string(i) + "</title></item>";
  lees(veel, 50);
  CHECK(l.n == NK_MAX && l.klaar() && !strcmp(l.kop[7].t, "Kop nummer 7"));
  uint32_t r = 5;  // rommel mag niets stukmaken
  l.begin();
  for (int k = 0; k < 400000; k++) {
    r = r * 1103515245 + 12345;
    static const char *stuk[] = {"<", ">", "<item>", "<title>", "</title>", "<![CDATA[", "]]>", "]", "&", ";", "&#x", "&#99999999999;", "tekst ", "\xC3", "\n", "title", "/"};
    const char *q = stuk[(r >> 16) % 17];
    l.lees((const uint8_t *)q, strlen(q));
    if (l.klaar()) l.begin();
  }
  for (int i = 0; i < l.n; i++) CHECK(strlen(l.kop[i].t) < NK_LANG);
  if (bestand) {
    std::ifstream f(bestand); std::stringstream b; b << f.rdbuf();
    lees(b.str(), 512);
    CHECK(l.n == NK_MAX);
    for (int i = 0; i < l.n; i++) printf("  %s\n", l.kop[i].t);
  }
}
struct Strook {  // namaakscherm van één regel
  uint8_t p[9][128] = {};
  int buiten = 0, gezet = 0;
  void drawPixel(int x, int y, uint16_t c) { if (x < 0 || y < 0 || x > 127 || y > 8) buiten++; else p[y][x] = c != 0; gezet++; }
};
static void testLoopBand() {
  static LoopBand<Strook> b;
  Strook s;
  auto f = [](char c, int k) -> uint8_t { return c == ' ' ? 0 : (uint8_t)(c * 7 + k * 13) | 1; };
  const char *t = "NOS: EEN KOP VAN HET NIEUWS";
  int lang = strlen(t) * 6;
  b.begin(t, 1, 0xFFFF, 1000);
  uint32_t nu = 1000, eind = 1000 + b.duur();
  bool goed = true, bezig = true;
  int meest = 0;
  for (; bezig && nu < eind + 5000; nu += 25) {
    int voor = s.gezet;
    bezig = b.stap(&s, f, nu);
    meest = std::max(meest, s.gezet - voor);
    int plek = std::min((int)((nu - 1000) / 32) - 128, lang);
    for (int x = 0; x < 128; x++) {
      int q = x + plek;
      uint8_t k = q >= 0 && q < lang && q % 6 < 5 ? f(t[q / 6], q % 6) & 0x7F : 0;
      for (int y = 0; y < 7; y++) goed &= s.p[1 + y][x] == (k >> y & 1);
    }
  }
  int over = 0;
  for (auto &r : s.p) for (uint8_t q : r) over += q;
  CHECK(goed && !bezig && !over && !s.buiten && !b.loopt() && nu >= eind && nu < eind + 100);
  CHECK(meest < 128 * 7);
  // halverwege opnieuw tekenen (het scherm is leeggemaakt) en daarna op een andere regel
  b.begin(t, 1, 0xFFFF, 0);
  b.stap(&s, f, 5000);
  Strook s2;
  b.vergeet();
  b.stap(&s2, f, 5000);
  CHECK(!memcmp(s.p, s2.p, sizeof(s.p)));
  Strook s3;  // met een versierde rand om het scherm: daar blijft hij af
  b.verplaats(1, 0xFFFF, 3);
  b.vergeet();
  b.stap(&s3, f, 5000);
  bool vrij = true, zelfde = true;
  for (int y = 0; y < 9; y++) for (int x = 0; x < 128; x++) if (x < 3 || x > 124) vrij &= !s3.p[y][x]; else zelfde &= s3.p[y][x] == s2.p[y][x];
  CHECK(vrij && zelfde);
  b.stop();
  CHECK(!b.stap(&s, f, 5100) && !b.duur());
}
struct Flits {  // namaakflash: schrijven kan alleen bitjes uitzetten, wissen gaat per sector; na 'stroom' bytes valt de stroom weg
  uint8_t d[MW_SECTOREN * 4096];
  int gewist = 0, geschreven = 0;
  long stroom = -1;
  Flits() { memset(d, 0xFF, sizeof(d)); }
  bool lees(size_t p, void *w, size_t n) { CHECK(p + n <= sizeof(d)); memcpy(w, d + p, n); return true; }
  bool zet(size_t p, const void *b, size_t n) {
    CHECK(p + n <= sizeof(d));
    geschreven++;
    for (size_t i = 0; i < n; i++) { if (!stroom) return false; if (stroom > 0) stroom--; d[p + i] &= ((const uint8_t *)b)[i]; }
    return true;
  }
  bool wis(int s) { if (!stroom) return false; if (stroom > 0) stroom--; gewist++; memset(d + s * 4096, 0xFF, 4096); return true; }
};
struct Werk { uint32_t w[MW_RIJEN]; void zet(int i, uint32_t v) { w[i] = v; } uint32_t lees(int i) const { return w[i]; } };
static Muziek nummer(const char *titel, const char *artiest, uint32_t duur, int hoofd = 0) {
  Muziek m;
  kopie(m.titel, titel, sizeof(m.titel));
  kopie(m.artiest, artiest, sizeof(m.artiest));
  m.hoofd = hoofd ? hoofd : strlen(m.artiest);
  m.duurMs = duur;
  m.speelt = true;
  return m;
}
template <class M> static void speel(M &w, Muziek m, long week, uint32_t &nu, uint32_t van, uint32_t tot, uint32_t stap = 4000) {
  for (uint32_t p = van; p < tot; p += stap) { m.plekMs = p; w.kijk(m, week, nu); nu += stap; }
}
static void testMuziekWeek() {
  static Werk werk;
  WeekTop t;
  uint32_t nu = 100000;
  auto *f = new Flits;
  auto *w = new MuziekWeek<Flits>(*f);
  Muziek a = nummer("Nummer A", "Artiest Een", 200000), b = nummer("Nummer B", "Artiest Twee, Artiest Een", 180000, 12), c = nummer("Nummer C", "Artiest Twee", 240000);
  CHECK(!w->top(20261221, t, werk));
  for (int i = 0; i < 3; i++) speel(*w, a, 20261221, nu, 0, 200000);
  // hetzelfde nummer drie keer achter elkaar = drie keer
  for (int i = 0; i < 2; i++) { speel(*w, b, 20261221, nu, 0, 180000); speel(*w, c, 20261221, nu, 0, 240000); }
  speel(*w, nummer("Overgeslagen", "Niemand", 200000), 20261221, nu, 0, 20000);
  w->kijk(Muziek(), 20261221, nu);
  CHECK(w->top(20261221, t, werk));
  printf("  %s (%s) %d keer %d min; %s %d min; totaal %d min, %d nummers\n", t.titel, t.titelArtiest, t.keer, t.titelMin, t.artiest, t.artiestMin, t.minuten, t.nummers);
  CHECK(!strcmp(t.titel, "Nummer A") && t.keer == 3 && t.titelMin >= 9 && t.titelMin <= 10 && !strcmp(t.titelArtiest, "Artiest Een"));
  CHECK(!strcmp(t.artiest, "Artiest Twee") && t.artiestMin >= 13 && t.artiestMin <= 15);  // B en C samen: de hoofdartiest telt
  CHECK(t.nummers == 3 && t.minuten >= 23 && t.minuten <= 25);
  // stroom eraf en weer aan: alles staat er nog
  MuziekWeek<Flits> w2(*f);
  WeekTop t2;
  CHECK(w2.top(20261221, t2, werk) && !memcmp(&t, &t2, sizeof(t)));
  // op pauze, doorspoelen en terugspoelen
  speel(w2, c, 20261221, nu, 0, 60000);
  Muziek p = c; p.speelt = false; p.plekMs = 60000;
  for (int i = 0; i < 100; i++) { w2.kijk(p, 20261221, nu); nu += 8000; }
  speel(w2, c, 20261221, nu, 200000, 230000);  // doorgespoeld
  w2.kijk(Muziek(), 20261221, nu);
  w2.top(20261221, t2, werk);
  CHECK(t2.artiestMin - t.artiestMin >= 1 && t2.artiestMin - t.artiestMin <= 2);
  // een andere week: leeg, en een podcast of een klok die niet goed staat telt niet
  CHECK(!w2.top(20261228, t2, werk));
  Muziek pod = nummer("Aflevering", "Show", 900000); pod.podcast = true;
  int voor = f->geschreven;
  speel(w2, pod, 20261228, nu, 0, 900000);
  speel(w2, a, 0, nu, 0, 200000);
  CHECK(f->geschreven == voor && f->gewist == 1);
  speel(w2, a, 20261228, nu, 0, 200000);
  speel(w2, b, 20261228, nu, 0, 100000);
  CHECK(w2.top(20261228, t2, werk) && t2.nummers == 2 && f->gewist == 2 + 0);  // alleen de sector die gebruikt was
  // over de weekgrens heen spelen
  speel(w2, c, 20261228, nu, 0, 120000);
  speel(w2, c, 20270104, nu, 120000, 240000);
  CHECK(w2.top(20270104, t2, werk) && t2.nummers == 1 && !strcmp(t2.titel, "Nummer C"));
  // heel veel verschillende nummers: vol is vol, en niets loopt over
  int gewist = f->gewist;
  for (int i = 0; i < 400; i++) speel(w2, nummer(("Titel " + std::to_string(i)).c_str(), ("Artiest " + std::to_string(i % 40)).c_str(), 100000), 20270111, nu, 0, 100000, 10000);
  CHECK(w2.top(20270111, t2, werk) && t2.nummers == MW_RIJEN - 1 && f->gewist > gewist);
  gewist = f->gewist;
  speel(w2, a, 20270118, nu, 0, 100000);
  CHECK(f->gewist == gewist + MW_SECTOREN);
  // een week lang hetzelfde nummer: de turflijsten lopen vol, verder niets
  for (int i = 0; i < 400; i++) speel(w2, a, 20270118, nu, 0, 200000);
  CHECK(w2.top(20270118, t2, werk) && t2.keer == 64 && t2.titelMin == 256);
  // lange namen worden netjes afgekapt
  std::string lt, la;
  for (int i = 0; i < 40; i++) { lt += "\xC3\xA9"; la += "\xE2\x82\xAC"; }
  Muziek l = nummer(lt.c_str(), la.c_str(), 200000);
  for (int i = 0; i < 70; i++) speel(w2, l, 20270125, nu, 0, 200000);
  CHECK(w2.top(20270125, t2, werk) && heleUtf8(t2.titel) && heleUtf8(t2.artiest) && strlen(t2.titel) == 42 && strlen(t2.artiest) == 39);
  delete w;
  // stroom eraf op elk moment: daarna leest hij nooit onzin en telt hij gewoon door
  int stuk = 0;
  for (long weg = 0; weg < 700; weg++) {
    memset(f->d, 0xFF, sizeof(f->d));
    f->stroom = -1;
    { MuziekWeek<Flits> v(*f); speel(v, b, 20261221, nu, 0, 100000); }  // de vorige week
    f->stroom = weg;
    { MuziekWeek<Flits> v(*f); speel(v, a, 20261228, nu, 0, 100000); speel(v, c, 20261228, nu, 0, 100000); }
    f->stroom = -1;
    MuziekWeek<Flits> v(*f);
    if (v.top(20261228, t2, werk)) for (const char *q : {t2.titel, t2.artiest, t2.titelArtiest}) stuk += !*q || (strcmp(q, "Nummer A") && strcmp(q, "Nummer C") && strcmp(q, "Artiest Een") && strcmp(q, "Artiest Twee"));
    speel(v, a, 20261228, nu, 0, 200000); speel(v, a, 20261228, nu, 0, 200000); speel(v, a, 20261228, nu, 0, 200000);
    if (!v.top(20261228, t2, werk) || strcmp(t2.titel, "Nummer A") || t2.keer < 3 || strcmp(t2.artiest, "Artiest Een") || t2.nummers > 2) stuk++;
  }
  CHECK(!stuk);
  // rommel in de flash (er stond nog iets anders): eerst wissen
  uint32_t r = 9;
  for (auto &q : f->d) { r = r * 1103515245 + 12345; q = r >> 16; }
  MuziekWeek<Flits> v(*f);
  CHECK(!v.top(20261228, t2, werk));
  gewist = f->gewist;
  speel(v, a, 20261228, nu, 0, 200000);
  CHECK(v.top(20261228, t2, werk) && t2.nummers == 1 && !strcmp(t2.titel, "Nummer A") && f->gewist == gewist + MW_SECTOREN);
  delete f;
}
static void testThuis() {
  const uint32_t MIN = 60000;
  auto proef = [&](std::vector<std::pair<int, bool>> minuten, bool nacht) {  // elke stap: tot deze minuut, telefoon er wel of niet
    ThuisWacht t;
    int groeten = 0;
    uint32_t nu = 0xFFFFFFFF - 5 * MIN;  // en meteen over de 49 dagen heen
    int m = 0;
    for (auto &d : minuten) for (; m < d.first; m++) { groeten += t.kijk(d.second, nu, nacht); nu += MIN; }
    return groeten;
  };
  CHECK(proef({{60, true}}, false) == 0);
  CHECK(proef({{60, true}, {75, false}, {90, true}}, false) == 0);   // even geen antwoord: de telefoon sliep
  CHECK(proef({{60, true}, {85, false}, {120, true}}, false) == 1);  // weg geweest: één groet
  CHECK(proef({{60, true}, {85, false}, {120, true}}, true) == 0 && proef({{60, true}, {125, false}, {150, true}}, true) == 1);
  CHECK(proef({{5, false}, {20, true}}, false) == 0);                // lichtkrant net aan, telefoon was er even niet
  CHECK(proef({{300, false}, {305, true}, {400, false}, {410, true}}, false) == 2);
  ThuisWacht t;  // de lichtkrant zelf had een uur geen wifi
  t.kijk(true, 0, false);
  CHECK(!t.weg(60000) && !t.kijk(true, 60 * MIN, false));
  t.kijk(false, 61 * MIN, false);
  CHECK(!t.weg(61 * MIN) && t.weg(64 * MIN));
}
static void testKlokKleur() {
  KlokKleur k;
  uint8_t groen[3] = {0, 200, 90}, rood[3] = {255, 0, 0}, blauw[3] = {0, 0, 255};
  CHECK(!k.stap(0));
  k.zet(rood, groen, 1000);
  CHECK(k.aan && !memcmp(k.nu, groen, 3));  // begint bij de kleur die er stond
  k.zet(rood, groen, 1100);                 // dezelfde kleur nog eens: niet opnieuw beginnen
  CHECK(k.stap(1750) && k.nu[0] > 110 && k.nu[0] < 145 && k.nu[1] > 85 && k.nu[1] < 115);
  uint8_t half[3]; memcpy(half, k.nu, 3);
  k.zet(blauw, groen, 1750);                // halverwege een ander nummer: vanaf hier verder, geen sprong
  CHECK(k.stap(1751) && abs(k.nu[0] - half[0]) < 3);
  CHECK(k.stap(9000) && !memcmp(k.nu, blauw, 3) && !k.stap(9100));
  k.uit();
  CHECK(!k.aan && !k.stap(9200));
  uint8_t t1[3], t2[3], dat[3];
  for (int r = 0; r < 256; r += 15) for (int g = 0; g < 256; g += 15) for (int b = 0; b < 256; b += 15) {  // altijd goed te lezen
    uint8_t q[3] = {(uint8_t)r, (uint8_t)g, (uint8_t)b};
    klokTinten(q, t1, t2, dat);
    int licht = (t1[0] * 54 + t1[1] * 183 + t1[2] * 19) >> 8, onder = (t2[0] * 54 + t2[1] * 183 + t2[2] * 19) >> 8;
    if (licht < 100 || onder < 55 || t1[0] < t2[0] || t2[1] < dat[1]) { CHECK(false); return; }
  }
}
static bool heeft(const char *regel, uint8_t soort, const char *woord) {  // uitleg van deze startregel: soort en een woord eruit
  HerstartUitleg u = herstartUitleg(regel);
  return u.soort == soort && strstr(u.tekst, woord);
}
static void testHerstart() {
  // zelf gedaan: hier hoeft de app niets over te zeggen
  for (const char *r : {"b160 software: app hp90k min40k bl60k up12m", "b160 software: update hp90k min40k bl60k up800m", "b160 software: update uit app hp9k min4k bl6k up1m",
                        "b160 software: update van computer hp9k min4k bl6k up1m", "b160 software: terug naar vorige versie hp9k min4k bl6k up1m"})
    CHECK(herstartUitleg(r).soort == HS_ZELF);
  // van buiten: stroom, knop, wifi. Er staat bij wat je zelf kunt nakijken
  CHECK(heeft("b160 stroom aan", HS_BUITEN, "stroom"));
  CHECK(heeft("b160 spanning te laag", HS_BUITEN, "spanning"));
  CHECK(heeft("b160 reset-knop", HS_BUITEN, "resetknop"));
  CHECK(heeft("b160 software: wifi 10 min weg hp90k min40k bl60k up30m", HS_BUITEN, "wifi"));
  for (const char *r : {"b160 stroom aan", "b160 spanning te laag", "b160 software: wifi 10 min weg hp9k min4k bl6k up30m"}) CHECK(herstartUitleg(r).raad[0]);
  // fouten in het programma
  CHECK(heeft("b160 software: geheugen op hp40k min3k bl20k up1449m", HS_FOUT, "geheugen"));
  CHECK(heeft("b160 software: heap kapot hp40k min3k bl20k up1449m", HS_FOUT, "geheugen"));
  CHECK(heeft("b160 software: beeld vast hp40k min3k bl20k up1449m", HS_FOUT, "beeld"));
  CHECK(heeft("b160 software: feed-taak vast hp40k min3k bl20k up1449m", HS_FOUT, "meldingen"));
  CHECK(heeft("b160 software: ota-fout hp40k min3k bl20k up1449m", HS_FOUT, "Bijwerken"));
  CHECK(heeft("b160 software: terug mislukt hp40k min3k bl20k up1449m", HS_FOUT, "vorige versie"));
  CHECK(heeft("b160 crash L2F3P100 up1449m stk5000/4000", HS_FOUT, "crash"));
  CHECK(heeft("b160 waakhond taak L2F3P100 up1449m stk5000/4000", HS_FOUT, "reageerde"));
  CHECK(heeft("b160 software", HS_FOUT, "reden"));
  // een reden die (nog) niet in de lijst staat, wordt nooit verzwegen
  CHECK(herstartUitleg("b160 software: iets nieuws hp40k min3k bl20k up5m").soort == HS_FOUT);
  CHECK(herstartUitleg("b160 onbekend").soort == HS_FOUT && herstartUitleg("").soort == HS_FOUT);
  // hoe lang hij ervoor aan stond
  CHECK(herstartMinuten("b160 software: geheugen op hp40k min3k bl20k up1449m") == 1449);
  CHECK(herstartMinuten("b160 crash L2F3P100 up0m stk5000/4000") == 0);
  CHECK(herstartMinuten("b160 stroom aan") == -1 && herstartMinuten("b160 software: update up") == -1 && herstartMinuten("") == -1);

  HerstartStand s = {};
  CHECK(!herstartErbij(s, "b160 software: app hp9k min4k bl6k up1m") && s.n == 0);       // zelf gedaan telt niet
  CHECK(herstartErbij(s, "b160 stroom aan") && s.n == 1 && !strcmp(s.regel, "b160 stroom aan"));
  s.wanneer = 1798000000;
  CHECK(herstartErbij(s, "b160 crash L2F3P100 up9m stk1/1") && s.n == 2 && strstr(s.regel, "crash") && s.wanneer == 0);  // van deze is de tijd nog niet bekend
  s.wanneer = 1798000500;
  // stekker eruit na een crash: de crash blijft staan, anders zie je hem nooit
  CHECK(!herstartErbij(s, "b160 stroom aan") && s.n == 3 && strstr(s.regel, "crash") && s.wanneer == 1798000500);
  CHECK(!herstartErbij(s, "b161 software: update hp9k min4k bl6k up1m") && s.n == 3 && strstr(s.regel, "crash"));
  CHECK(herstartErbij(s, "b161 software: geheugen op hp9k min4k bl6k up1m") && s.n == 4 && strstr(s.regel, "geheugen"));
  s.n = 0;  // weggetikt: dan telt de oude fout niet meer mee
  CHECK(herstartErbij(s, "b161 stroom aan") && s.n == 1 && strstr(s.regel, "stroom"));
  s.n = 65535;
  herstartErbij(s, "b161 stroom aan");
  CHECK(s.n == 65535);
  std::string lang = "b161 software: " + std::string(200, 'x');
  s.n = 0;
  CHECK(herstartErbij(s, lang.c_str()) && strlen(s.regel) == sizeof(s.regel) - 1);
}
static void testJarigen() {
  Jarige x = {};
  CHECK(leesJarige("27-12 SAM", x) && x.d == 27 && x.m == 12 && x.j == 0 && !strcmp(x.n, "SAM"));
  CHECK(leesJarige("  1-2-2008 Jo en Bo  \r\n", x) && x.d == 1 && x.m == 2 && x.j == 2008 && !strcmp(x.n, "Jo en Bo"));
  CHECK(leesJarige("29-02 SCHRIKKEL", x) && x.d == 29 && x.m == 2);
  CHECK(!leesJarige("31-04 X", x) && !leesJarige("0-1 X", x) && !leesJarige("12-13 X", x) && !leesJarige("vandaag", x) && !leesJarige("", x) && !leesJarige("12", x));
  CHECK(leesJarige("12-03-12 X", x) && x.j == 0);  // onzinjaar: geen leeftijd
  // naam die niet past: niet midden in een letter afbreken (é is twee bytes)
  std::string naam = "01-01 " + std::string(22, 'a') + "\xc3\xa9zz";
  CHECK(leesJarige(naam.c_str(), x) && strlen(x.n) == 22);
  // vandaag jarig; 29 februari in een gewoon jaar op de 28e
  CHECK(leesJarige("29-02 S", x) && jarigOp(x, 29, 2, 2028) && !jarigOp(x, 28, 2, 2028) && jarigOp(x, 28, 2, 2027) && !jarigOp(x, 1, 3, 2027));
  CHECK(schrikkelJaar(2000) && schrikkelJaar(2028) && !schrikkelJaar(2100) && !schrikkelJaar(2027));
  CHECK(dagNummer(1970, 1, 1) == 0 && dagNummer(2027, 1, 1) - dagNummer(2026, 1, 1) == 365 && dagNummer(2028, 3, 1) - dagNummer(2028, 2, 28) == 2);
  CHECK(dagenTotDatum(27, 12, 27, 12, 2026) == 0 && dagenTotDatum(31, 12, 27, 12, 2026) == 4 && dagenTotDatum(1, 1, 27, 12, 2026) == 5);
  CHECK(dagenTotDatum(26, 12, 27, 12, 2026) == 364 && dagenTotDatum(29, 2, 1, 1, 2027) == 58 && dagenTotDatum(29, 2, 1, 1, 2028) == 59);
  char u[64];
  vulDagen("NOG {31-12} DAGEN", u, sizeof(u), 27, 12, 2026);
  CHECK(!strcmp(u, "NOG 4 DAGEN"));
  vulDagen("{1-1}/{27-12}", u, sizeof(u), 27, 12, 2026);
  CHECK(!strcmp(u, "5/0"));
  vulDagen("{x} {99-99} {1-1 {", u, sizeof(u), 27, 12, 2026);  // wat niet klopt blijft staan
  CHECK(!strcmp(u, "{x} {99-99} {1-1 {"));
  char kort[6];
  vulDagen("AB {26-12}", kort, sizeof(kort), 27, 12, 2026);  // 364 past niet: afkappen binnen de buffer
  CHECK(!strcmp(kort, "AB 36"));
}
static void testBlus() {
  bool groot = false;
  CHECK(blusSoort("BRAND WEG (AUTO) BERGHEMSEWEG") == BL_AUTO);
  CHECK(blusSoort("BRAND WEG (VRACHTAUTO) A2") == BL_VRACHT);
  CHECK(blusSoort("BRAND WEG (BROMFIETS)") == BL_SCOOTER);
  CHECK(blusSoort("BRAND WONING SCHOOLSTRAAT") == BL_WONING);
  CHECK(blusSoort("BRAND WONING (SCHOORSTEEN)") == BL_SCHOORSTEEN);
  CHECK(blusSoort("(GROTE BR) BRAND BIJEENKOMST", &groot) == BL_GEBOUW && groot);
  CHECK(blusSoort("BRAND BIJGEBOUW (LOODS/GROTE SCHUUR)") == BL_SCHUUR);
  CHECK(blusSoort("BRAND CONTAINER (ONDERGRONDS)") == BL_CONTAINER);
  CHECK(blusSoort("BRAND AFVAL") == BL_AFVAL);
  CHECK(blusSoort("BRAND NATUUR") == BL_NATUUR);
  CHECK(blusSoort("BRAND BUITEN") == BL_BUITEN);
  CHECK(blusSoort("AUTOBRAND") == BL_AUTO);
  CHECK(blusSoort("OMS BRANDMELDING SCHOOL") == BL_GEEN);
  CHECK(blusSoort("BRANDGERUCHT WONING") == BL_GEEN);
  CHECK(blusSoort("(INTREKKEN ALARM BRW) BRAND WONING") == BL_GEEN);
  CHECK(blusSoort("(OEFENING) BRAND WONING") == BL_GEEN);
  CHECK(blusSoort("LIFTOPSLUITING BRANDSMALAAN") == BL_GEEN);
  CHECK(blusSoort("") == BL_GEEN);
  // elk soort, het hele halve minuut: nooit buiten het vak (de tekeningen passen ook)
  static long punten, mis;
  punten = mis = 0;
  for (int sr = 1; sr < BL_AANTAL; sr++) {
    const BlusDing &d = blusDing(sr);
    for (int r = 0; r < d.hoog; r++) CHECK(strlen(d.rij[r]) == strlen(d.rij[0]));
    CHECK(strlen(d.rij[0]) < 80 && d.hoog < BLUS_H);
    for (uint32_t t = 0; t < BLUS_MS; t += 370)
      blusTeken(sr, t & 1, t, [](int, int, uint32_t, uint32_t *k) { *k = 1; return true; },
                [](int x, int y, uint32_t) { punten++; if (x < 0 || x > 127 || y < 0 || y >= BLUS_H) mis++; });
  }
  CHECK(punten > 0 && mis == 0);
  CHECK(blusVuur(0) == 256 && blusVuur(BLUS_UIT_MS) == 0);
}

int main(int argc, char **argv) {
  testJarigen();
  testHerstart();
  testTijd();
  testMeldingen();
  testBuien();
  testCodes(argc > 1 ? argv[1] : nullptr);
  testMuziek();
  testMuziekBeeld();
  testSpel();
  testNieuws(argc > 2 ? argv[2] : nullptr);
  testLoopBand();
  testMuziekWeek();
  testThuis();
  testKlokKleur();
  testBlus();
  if (fouten) printf("%d FOUTEN van %d\n", fouten, gedaan); else printf("alles goed (%d controles)\n", gedaan);
  return fouten ? 1 : 0;
}
