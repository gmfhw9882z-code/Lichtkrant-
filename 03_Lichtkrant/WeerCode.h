// WeerCode.h - weerwaarschuwingen (code geel, oranje, rood) van het KNMI, via MeteoAlarm (versie 5.52).
// Bron: https://feeds.meteoalarm.org/feeds/meteoalarm-legacy-atom-netherlands (de waarschuwingen van het KNMI, elke paar minuten
// bijgewerkt). De oude KNMI-feed staat sinds oktober 2023 stil. De feed is 50 kB tot een paar honderd kB: we lezen hem teken voor teken en
// bewaren alleen wat voor ons adres geldt. Een waarschuwing hoort bij ons als ons punt in het getekende gebied (cap:polygon) ligt, of als
// het gebied onze provinciecode heeft (NL013 = Noord-Brabant).
// Alleen rekenwerk, geen Arduino: te testen op de computer (extra-test/test.cpp).
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Tijd.h"

enum WeerKleur : uint8_t { WC_GROEN = 0, WC_GEEL = 1, WC_ORANJE = 2, WC_ROOD = 3 };
enum WeerGevaar : uint8_t { WG_WEER, WG_WIND, WG_MIST, WG_ONWEER, WG_SNEEUW, WG_GLAD, WG_HITTE, WG_KOU, WG_REGEN, WG_WATER, WG_BRAND, WG_KUST };
static const char *const WC_KLEURNAAM[4] = {"GROEN", "GEEL", "ORANJE", "ROOD"};
static const char *const WC_GEVAAR[12] = {"WEER", "WIND", "MIST", "ONWEER", "SNEEUW", "GLADHEID", "HITTE", "KOU", "REGEN", "WATER", "BRAND", "KUST"};
struct WeerCode { uint8_t kleur, soort; uint32_t van, tot; };  // van/tot in seconden (UTC)
#define WC_MAX 4

// "2026-12-23T20:40:26+00:00" of "...Z" naar seconden sinds 1970 (0 = onleesbaar)
static uint32_t wcTijd(const char *s) {
  int j, m, d, u, mi, se;
  if (siscanf(s, "%4d-%2d-%2dT%2d:%2d:%2d", &j, &m, &d, &u, &mi, &se) != 6 || j < 2020 || j > 2100 || m < 1 || m > 12) return 0;
  int jj = m <= 2 ? j - 1 : j;
  int era = jj / 400, yoe = jj - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  long dagen = era * 146097L + (yoe * 365 + yoe / 4 - yoe / 100 + doy) - 719468L;
  long long t = (long long)dagen * 86400 + u * 3600L + mi * 60L + se;
  const char *z = strlen(s) > 19 ? s + 19 : "";
  while (*z == '.' || (*z >= '0' && *z <= '9')) z++;  // delen van seconden
  int zu, zm;
  if ((*z == '+' || *z == '-') && siscanf(z + 1, "%2d:%2d", &zu, &zm) == 2) t -= (*z == '-' ? -1 : 1) * (zu * 3600L + zm * 60L);
  return (uint32_t)t;
}
static bool wcBevat(const char *s, const char *zoek) {  // hoofdletters maken niet uit; zoek in kleine letters
  size_t n = strlen(zoek);
  for (; *s; s++) {
    size_t i = 0;
    while (i < n && s[i] && ((s[i] >= 'A' && s[i] <= 'Z') ? s[i] + 32 : s[i]) == zoek[i]) i++;
    if (i == n) return true;
  }
  return false;
}
static uint8_t wcSoort(const char *s) {
  if (wcBevat(s, "thunder")) return WG_ONWEER;
  if (wcBevat(s, "ice") || wcBevat(s, "slipper") || wcBevat(s, "black")) return WG_GLAD;
  if (wcBevat(s, "snow")) return WG_SNEEUW;
  if (wcBevat(s, "fog") || wcBevat(s, "visib")) return WG_MIST;
  if (wcBevat(s, "coast")) return WG_KUST;
  if (wcBevat(s, "wind") || wcBevat(s, "gust") || wcBevat(s, "storm")) return WG_WIND;
  if (wcBevat(s, "heat") || wcBevat(s, "high-temp") || wcBevat(s, "high temp")) return WG_HITTE;
  if (wcBevat(s, "cold") || wcBevat(s, "low-temp") || wcBevat(s, "low temp")) return WG_KOU;
  if (wcBevat(s, "rain")) return WG_REGEN;
  if (wcBevat(s, "flood")) return WG_WATER;
  if (wcBevat(s, "fire")) return WG_BRAND;
  return WG_WEER;
}

class WeerCodeLezer {
 public:
  WeerCode lijst[WC_MAX];
  int n = 0;
  int gelezen = 0;       // aantal waarschuwingen in de feed
  bool compleet = false; // het einde van de feed gezien
  void begin(float lat, float lon, const char *emma, uint32_t nu) {
    lat_ = lat; lon_ = lon; emma_ = emma; nu_ = nu;
    n = gelezen = 0;
    compleet = false;
    inTag_ = false;
    tl_ = wl_ = 0;
    wis();
  }
  void lees(const uint8_t *p, size_t len) { for (size_t i = 0; i < len; i++) teken((char)p[i]); }

 private:
  float lat_ = 0, lon_ = 0;
  const char *emma_ = "";
  uint32_t nu_ = 0;
  char tag_[28], waarde_[72];
  uint8_t tl_ = 0, wl_ = 0;
  bool inTag_ = false, inEntry_ = false, inPoly_ = false;
  // van de waarschuwing die we nu lezen
  bool ons_, echt_;
  uint8_t kleur_, soort_;
  uint32_t van_, tot_;
  // punt in veelhoek, zonder de veelhoek te bewaren: per lijnstuk tellen of een lijn naar het oosten hem kruist
  bool pBinnen_, pEerste_;
  float pLat0_, pLon0_, pLat_, pLon_;

  void wis() { ons_ = false; echt_ = true; kleur_ = 0; soort_ = WG_WEER; van_ = tot_ = 0; inEntry_ = inPoly_ = false; }
  void lijn(float la1, float lo1, float la2, float lo2) {
    if ((la1 > lat_) != (la2 > lat_) && lon_ < (lo2 - lo1) * (lat_ - la1) / (la2 - la1) + lo1) pBinnen_ = !pBinnen_;
  }
  void punt() {  // "51.2,5.3" in waarde_
    waarde_[wl_] = 0;
    wl_ = 0;
    char *k = strchr(waarde_, ',');
    if (!k) return;
    float la = strtof(waarde_, nullptr), lo = strtof(k + 1, nullptr);
    if (pEerste_) { pLat0_ = la; pLon0_ = lo; pEerste_ = false; }
    else lijn(pLat_, pLon_, la, lo);
    pLat_ = la;
    pLon_ = lo;
  }
  void teken(char c) {
    if (inTag_) {
      if (c == '>') { inTag_ = false; tag_[tl_] = 0; tagKlaar(); }
      else if (tl_ < sizeof(tag_) - 1) tag_[tl_++] = c;
      return;
    }
    if (c == '<') { inTag_ = true; tl_ = 0; return; }
    if (inPoly_) {
      if (c == ' ' || c == '\n' || c == '\r' || c == '\t') { if (wl_) punt(); }
      else if (wl_ < sizeof(waarde_) - 1) waarde_[wl_++] = c;
      return;
    }
    if (inEntry_ && wl_ < sizeof(waarde_) - 1) waarde_[wl_++] = c;
  }
  void tagKlaar() {
    bool eind = tag_[0] == '/';
    const char *t = eind ? tag_ + 1 : tag_;
    if (!eind) {
      if (!strcmp(t, "entry")) { wis(); inEntry_ = true; }
      else if (inEntry_ && !strncmp(t, "cap:polygon", 11) && tag_[tl_ ? tl_ - 1 : 0] != '/') { inPoly_ = true; pBinnen_ = false; pEerste_ = true; }
      wl_ = 0;
      return;
    }
    if (!strcmp(t, "feed")) { compleet = true; return; }
    if (!inEntry_) { wl_ = 0; return; }
    if (inPoly_) {
      if (wl_) punt();
      if (!pEerste_) { lijn(pLat_, pLon_, pLat0_, pLon0_); if (pBinnen_) ons_ = true; }
      inPoly_ = false;
      wl_ = 0;
      return;
    }
    waarde_[wl_] = 0;
    if (!strcmp(t, "entry")) klaar();
    else if (!strcmp(t, "value")) { if (!strcmp(waarde_, emma_)) ons_ = true; }
    else if (!strcmp(t, "cap:event")) soort_ = wcSoort(waarde_);
    else if (!strcmp(t, "cap:onset")) van_ = wcTijd(waarde_);
    else if (!strcmp(t, "cap:effective")) { if (!van_) van_ = wcTijd(waarde_); }
    else if (!strcmp(t, "cap:expires")) tot_ = wcTijd(waarde_);
    else if (!strcmp(t, "cap:status")) { if (strcmp(waarde_, "Actual")) echt_ = false; }
    else if (!strcmp(t, "cap:message_type")) { if (!strcmp(waarde_, "Cancel")) echt_ = false; }
    else if (!strcmp(t, "cap:responseType")) { if (!strcmp(waarde_, "AllClear")) echt_ = false; }
    else if (!strcmp(t, "cap:severity")) { if (!kleur_) kleur_ = !strcmp(waarde_, "Extreme") ? WC_ROOD : !strcmp(waarde_, "Severe") ? WC_ORANJE : !strcmp(waarde_, "Moderate") ? WC_GEEL : 0; }
    else if (!strcmp(t, "title")) {  // de titel noemt de kleur ("Yellow Wind Warning issued for ..."): die gaat voor
      if (!strncmp(waarde_, "Green", 5)) { kleur_ = WC_GROEN; echt_ = false; }
      else if (!strncmp(waarde_, "Yellow", 6)) kleur_ = WC_GEEL;
      else if (!strncmp(waarde_, "Orange", 6)) kleur_ = WC_ORANJE;
      else if (!strncmp(waarde_, "Red", 3)) kleur_ = WC_ROOD;
      if (soort_ == WG_WEER) soort_ = wcSoort(waarde_);
    }
    wl_ = 0;
  }
  void klaar() {
    gelezen++;
    if (ons_ && echt_ && kleur_ && tot_ > nu_) {
      int plek = -1;
      for (int i = 0; i < n && plek < 0; i++)
        if (lijst[i].kleur == kleur_ && lijst[i].soort == soort_) {  // zelfde waarschuwing in meer stukken: samenvoegen
          if (van_ < lijst[i].van) lijst[i].van = van_;
          if (tot_ > lijst[i].tot) lijst[i].tot = tot_;
          plek = i;
        }
      if (plek < 0) {
        if (n < WC_MAX) plek = n++;
        else for (int i = 0; i < n; i++) if (lijst[i].kleur < kleur_ && (plek < 0 || lijst[i].kleur < lijst[plek].kleur)) plek = i;  // vol: de minst erge eruit
        if (plek >= 0) lijst[plek] = {kleur_, soort_, van_, tot_};
      }
    }
    wis();
  }
};
// Telt deze waarschuwing nu mee? Hij geldt, of gaat binnen 'vooruit' seconden in.
static bool wcTelt(const WeerCode &c, uint32_t nu, uint32_t vooruit, uint8_t minKleur) { return c.kleur >= minKleur && c.tot > nu && c.van <= nu + vooruit; }
// Welke waarschuwing is de belangrijkste? Eerst de ergste kleur, dan wat nu al geldt, dan wat het eerst ingaat. -1 = geen.
// (Tot 5.53 won "geldt nu" altijd: met code geel nu en rood over een uur kwam rood pas in beeld als het begon.)
static int wcKies(const WeerCode *l, int n, uint32_t nu, uint32_t vooruit, uint8_t minKleur) {
  int b = -1;
  for (int i = 0; i < n; i++) {
    if (!wcTelt(l[i], nu, vooruit, minKleur)) continue;
    if (b < 0) { b = i; continue; }
    if (l[i].kleur != l[b].kleur) { if (l[i].kleur > l[b].kleur) b = i; continue; }
    if (l[b].van > nu && l[i].van < l[b].van) b = i;
  }
  return b;
}
// Welke waarschuwingen stonden al een keer groot op het scherm? Per kleur één bit per soort.
struct WeerCodeGemeld {
  uint16_t bits[4] = {0, 0, 0, 0};
  // rood gemeld = oranje en geel voor hetzelfde gevaar ook, anders kwam daarna nog een kaart voor minder
  void zet(const WeerCode &c) { for (int k = 1; k <= c.kleur && k < 4; k++) bits[k] |= 1u << c.soort; }
  bool al(const WeerCode &c) const { return c.kleur < 4 && (bits[c.kleur] & (1u << c.soort)); }
  void opruimen(const WeerCode *l, int n) {  // wat niet meer in de lijst staat, mag later opnieuw gemeld worden
    for (int k = 1; k < 4; k++) {
      uint16_t er = 0;
      for (int i = 0; i < n; i++) if (l[i].kleur == k) er |= 1u << l[i].soort;
      bits[k] &= er;
    }
  }
  int nieuw(const WeerCode *l, int n, uint32_t nu, uint32_t vooruit, uint8_t minKleur) const {  // de belangrijkste die nog niet gemeld is, of -1
    int b = -1;
    for (int i = 0; i < n; i++) {
      if (al(l[i]) || !wcTelt(l[i], nu, vooruit, minKleur)) continue;
      if (b < 0 || l[i].kleur > l[b].kleur || (l[i].kleur == l[b].kleur && l[i].van < l[b].van)) b = i;
    }
    return b;
  }
};
