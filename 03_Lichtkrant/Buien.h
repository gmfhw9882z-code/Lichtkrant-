// Buien.h - buienalarm (versie 5.52): neerslag van Buienradar voor de komende twee uur.
// Bron: https://gpsgadget.buienradar.nl/data/raintext/?lat=..&lon=.. (gratis voor eigen gebruik, met bronvermelding "Buienradar").
// Antwoord: 24 regels "077|20:55", elke 5 minuten een waarde. mm per uur = 10^((waarde - 109) / 32); 77 is 0,1 mm/u.
// Alleen rekenwerk, geen Arduino: daardoor te testen op de computer (extra-test/test.cpp).
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define BUI_N 24
#define BUI_NAT 77    // vanaf 0,1 mm/u telt het als regen
#define BUI_MATIG 109 // 1 mm/u
#define BUI_ZWAAR 141 // 10 mm/u
struct Buien {
  uint8_t n = 0;           // aantal waarden (0 = niets)
  uint16_t t0 = 0;         // tijd van de eerste waarde, in minuten sinds middernacht
  uint8_t v[BUI_N] = {0};
};
enum BuiSoort : uint8_t { BUI_DROOG = 0, BUI_KOMT = 1, BUI_NU = 2 };

static inline float buiMm(uint8_t v) { return v ? powf(10.0f, ((int)v - 109) / 32.0f) : 0; }

// Leest het antwoord. false = onleesbaar (dan blijft de vorige stand staan).
static bool buiLees(const char *s, Buien &b) {
  Buien nieuw;
  int vorige = -1;
  while (s && *s) {
    char *e;
    long w = strtol(s, &e, 10);
    if (e == s || *e != '|') break;
    int u = -1, m = -1;
    if (sscanf(e + 1, "%2d:%2d", &u, &m) != 2 || u < 0 || u > 23 || m < 0 || m > 59) break;
    int t = u * 60 + m;
    if (vorige >= 0 && (t - vorige + 1440) % 1440 != 5) break;  // de waarden horen per 5 minuten te zijn
    vorige = t;
    if (!nieuw.n) nieuw.t0 = t;
    if (nieuw.n < BUI_N) nieuw.v[nieuw.n++] = w < 0 ? 0 : w > 255 ? 255 : w;
    s = strchr(e, '\n');
    if (s) while (*s == '\n' || *s == '\r') s++;
  }
  if (nieuw.n < 6) return false;
  b = nieuw;
  return true;
}
// Minuten van nu tot waarde i (kan negatief zijn: die 5 minuten zijn dan al begonnen)
static int buiOver(const Buien &b, int i, int nuMin) {
  int d = (b.t0 + i * 5 - nuMin) % 1440;
  if (d < -720) d += 1440;
  if (d > 720) d -= 1440;
  return d;
}
// Regent het in vak i? Een losse spetter van één vak onder 0,5 mm/u telt niet (de radar ziet vaker iets dat niet valt).
static bool buiNat(const Buien &b, int i) {
  if (i < 0 || i >= b.n || b.v[i] < BUI_NAT) return false;
  if (b.v[i] >= 99) return true;
  return (i > 0 && b.v[i - 1] >= BUI_NAT) || (i + 1 < b.n && b.v[i + 1] >= BUI_NAT);
}
// Wat komt eraan? minuten = tot de regen begint (BUI_KOMT) of ophoudt (BUI_NU; -1 = duurt langer dan we kunnen zien).
// top = de hoogste waarde van die bui.
static BuiSoort buiStand(const Buien &b, int nuMin, int &minuten, uint8_t &top) {
  minuten = -1;
  top = 0;
  int nu = -1;
  for (int i = 0; i < b.n; i++) if (buiOver(b, i, nuMin) <= 0) nu = i;
  if (nu < 0) nu = 0;
  if (buiOver(b, nu, nuMin) < -15 || buiOver(b, nu, nuMin) > 15) return BUI_DROOG;  // gegevens zijn oud of van een andere tijd
  bool natNu = buiNat(b, nu);
  int begin = nu;
  if (!natNu) {
    while (begin < b.n && !buiNat(b, begin)) begin++;
    if (begin >= b.n) return BUI_DROOG;
  }
  int eind = begin;
  while (eind < b.n && (buiNat(b, eind) || (eind + 1 < b.n && buiNat(b, eind + 1)))) {  // 5 minuten droog ertussen = zelfde bui
    if (b.v[eind] > top) top = b.v[eind];
    eind++;
  }
  if (natNu) {
    if (eind < b.n) { minuten = buiOver(b, eind, nuMin); if (minuten < 1) minuten = 1; }
    return BUI_NU;
  }
  minuten = buiOver(b, begin, nuMin);
  if (minuten < 1) minuten = 1;
  return BUI_KOMT;
}
// Tekst voor de regel onder de klok (hooguit 21 tekens). koud: bij vorst weten we niet of het regen of sneeuw is.
// Geeft false als er niets te melden is.
static bool buiTekst(BuiSoort s, int minuten, uint8_t top, bool koud, char *uit, size_t n) {
  const char *wat = koud ? "NEERSLAG" : top >= BUI_ZWAAR ? "ZWARE BUI" : "REGEN";
  if (s == BUI_KOMT) snprintf(uit, n, "%s OVER %d MIN", wat, minuten);
  else if (s == BUI_NU && minuten > 0) snprintf(uit, n, "DROOG OVER %d MIN", minuten);
  else return false;
  return true;
}

// Eén keer waarschuwen per bui. Aanroepen met de stand van nu; true = nu waarschuwen.
struct BuiAlarm {
  bool gemeld = false;
  uint32_t wanneer = 0;
  bool stap(BuiSoort s, int minuten, int vooraf, uint32_t nuMs) {
    bool straks = s == BUI_KOMT && minuten <= vooraf;
    if (gemeld) {
      // weer scherp als het nu droog is, er de eerste tijd niets komt en de vorige waarschuwing minstens een half uur geleden is
      if (nuMs - wanneer >= 1800000UL && s != BUI_NU && !(s == BUI_KOMT && minuten <= vooraf + 10)) gemeld = false;
      return false;
    }
    if (s == BUI_NU) { gemeld = true; wanneer = nuMs; return false; }  // het regent al: geen aankondiging meer
    if (!straks) return false;
    gemeld = true;
    wanneer = nuMs;
    return true;
  }
};
