// Noodmeldingen (versie 5.19): AMBER Alert, Vermist Kind Alert (Burgernet) en NL-Alert.
// Dit bestand bevat alleen de logica (lezen van de feeds, gebied bepalen, tekst opschonen) en gebruikt geen Arduino-code,
// zodat ze ook op een gewone computer getest kan worden (zie nood-test/ in de repo).
//
// Bronnen (allebei openbaar en zonder sleutel):
//  - AMBER Alert + Vermist Kind Alert: https://services.burgernet.nl/landactiehost/api/v1/alerts  (officiële open API van
//    Burgernet/politie, beschreven in "Technische koppelingen Burgernet-AMBER Alert v1.1"). Testfeed: .../api/test/alerts
//  - NL-Alert: https://api.public-warning.app/api/v1/providers/nl-alert/alerts  (de feed van de website "Actueel NL-Alert";
//    geen officiële garantie, kan verdwijnen).
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <strings.h>
#include <ctype.h>
#include "Tijd.h"

enum NoodSoort : uint8_t { N_AMBER = 0, N_VERMIST = 1, N_NLALERT = 2, N_EXTRA = 3 };

struct NoodMelding {
  uint8_t soort;
  bool intrek;       // sluitbericht ("Cancel")
  bool test;         // testbericht
  char id[24];
  char titel[40];    // naam en leeftijd van het kind
  char tekst[420];
  uint32_t sent;     // unix-tijd van het bericht (0 = onbekend)
  uint32_t stop;     // unix-tijd waarop het vervalt (0 = onbekend)
};

// ---------- kleine JSON-hulpjes (geen volledige parser: de feeds zijn klein en vast van vorm)

// Leest een JSON-tekst vanaf het openingsaanhalingsteken p; geeft de plek na het sluitende teken terug (of nullptr).
inline const char *noodTekst(const char *p, const char *eind, char *uit, size_t n) {
  if (!p || p >= eind || *p != '"') return nullptr;
  p++;
  size_t j = 0;
  while (p < eind && *p != '"') {
    unsigned c = (unsigned char)*p;
    if (c == '\\' && p + 1 < eind) {
      p++;
      char e = *p++;
      uint32_t cp = 0;
      if (e == 'n' || e == 'r' || e == 't') cp = ' ';
      else if (e == 'u' && p + 4 <= eind) {
        char h[5] = {p[0], p[1], p[2], p[3], 0};
        cp = (uint32_t)strtoul(h, nullptr, 16);
        p += 4;
        if (cp >= 0xD800 && cp <= 0xDFFF) cp = '?';  // los surrogaat: niet ondersteund
      } else cp = (unsigned char)e;  // \" \\ \/
      if (cp < 0x80) { if (j + 1 < n) uit[j++] = (char)cp; }
      else if (cp < 0x800) { if (j + 2 < n) { uit[j++] = 0xC0 | (cp >> 6); uit[j++] = 0x80 | (cp & 63); } }
      else if (j + 3 < n) { uit[j++] = 0xE0 | (cp >> 12); uit[j++] = 0x80 | ((cp >> 6) & 63); uit[j++] = 0x80 | (cp & 63); }
      continue;
    }
    if (j + 1 < n) uit[j++] = (char)c;  // te lange tekst wordt afgekapt, de rest slaan we over
    p++;
  }
  if (p >= eind) return nullptr;  // afgebroken feed
  uit[j] = 0;
  return p + 1;
}

// Zoekt "sleutel": in [van, tot) op het hoogste niveau van dit stuk en geeft de plek van de waarde terug.
// Alleen op diepte 0 (geneste objecten en lijsten worden overgeslagen) en niet in tekst.
inline const char *noodWaarde(const char *van, const char *tot, const char *sleutel) {
  size_t kl = strlen(sleutel);
  int diepte = 0;
  if (van < tot && (*van == '{' || *van == '[')) van++;  // we kijken in het object zelf
  for (const char *p = van; p < tot; p++) {
    if (*p == '"') {
      const char *s = p + 1;
      while (s < tot && *s != '"') { if (*s == '\\') s++; s++; }
      if (diepte == 0 && (size_t)(s - (p + 1)) == kl && !strncmp(p + 1, sleutel, kl) && s + 1 < tot && s[1] == ':') {
        const char *w = s + 2;
        while (w < tot && (*w == ' ')) w++;
        return w;
      }
      p = s;
    } else if (*p == '{' || *p == '[') diepte++;
    else if (*p == '}' || *p == ']') diepte--;
  }
  return nullptr;
}

// Het einde van het object of de lijst dat bij p begint (p staat op { of [); nullptr als hij afgebroken is.
inline const char *noodEinde(const char *p, const char *tot) {
  int diepte = 0;
  for (; p < tot; p++) {
    if (*p == '"') {
      p++;
      while (p < tot && *p != '"') { if (*p == '\\') p++; p++; }
    } else if (*p == '{' || *p == '[') diepte++;
    else if (*p == '}' || *p == ']') { if (--diepte == 0) return p + 1; }
  }
  return nullptr;
}

// Tekst of getal als tekst ("Sent": "169..." of 169...). null of ontbrekend = false.
inline bool noodLees(const char *van, const char *tot, const char *sleutel, char *uit, size_t n) {
  uit[0] = 0;
  const char *w = noodWaarde(van, tot, sleutel);
  if (!w || w >= tot) return false;
  if (*w == '"') return noodTekst(w, tot, uit, n) != nullptr;
  size_t j = 0;
  if (!strncmp(w, "null", 4)) return false;
  while (w < tot && (isdigit((unsigned char)*w) || *w == '.' || *w == '-') && j + 1 < n) uit[j++] = *w++;
  uit[j] = 0;
  return j > 0;
}

// "2026-12-11T20:07:23Z" -> unix-tijd (UTC)
inline uint32_t noodIsoNaarTijd(const char *s) {
  int j, m, d, uu, mi, ss;
  if (!s || siscanf(s, "%d-%d-%dT%d:%d:%d", &j, &m, &d, &uu, &mi, &ss) != 6) return 0;
  j -= m <= 2;
  long era = (j >= 0 ? j : j - 399) / 400;
  long yoe = j - era * 400;
  long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  long dagen = era * 146097 + doe - 719468;
  return (uint32_t)(dagen * 86400L + uu * 3600L + mi * 60L + ss);
}

// ---------- afstand en gebied

inline float noodAfstandKm(float lat1, float lon1, float lat2, float lon2) {  // vlakke benadering, genoeg voor Nederland
  float dx = (lon2 - lon1) * 111.32f * cosf(lat1 * 0.017453293f), dy = (lat2 - lat1) * 110.57f;
  return sqrtf(dx * dx + dy * dy);
}

// Afstand van punt (lat,lon) tot het lijnstuk a-b in km.
inline float noodAfstandStuk(float lat, float lon, float alat, float alon, float blat, float blon) {
  float k = cosf(lat * 0.017453293f);
  float px = (lon)*111.32f * k, py = lat * 110.57f, ax = alon * 111.32f * k, ay = alat * 110.57f, bx = blon * 111.32f * k, by = blat * 110.57f;
  float dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
  float t = l2 > 0 ? ((px - ax) * dx + (py - ay) * dy) / l2 : 0;
  t = t < 0 ? 0 : t > 1 ? 1 : t;
  float cx = ax + t * dx - px, cy = ay + t * dy - py;
  return sqrtf(cx * cx + cy * cy);
}

// Een veelhoek als tekst "lat,lon lat,lon ...": ligt het punt erin of er binnen buffKm van?
inline bool noodVeelhoekDichtbij(const char *s, const char *eind, float lat, float lon, float buffKm) {
  float eerstLat = 0, eerstLon = 0, vorLat = 0, vorLon = 0;
  int n = 0;
  bool binnen = false;
  float dichtst = 1e9f;
  const char *p = s;
  while (p < eind) {
    char *e1;
    float a = strtof(p, &e1);
    if (e1 == p || e1 >= eind || *e1 != ',') break;
    char *e2;
    float b = strtof(e1 + 1, &e2);
    if (e2 == e1 + 1) break;
    p = e2;
    while (p < eind && *p == ' ') p++;
    if (n == 0) { eerstLat = a; eerstLon = b; }
    else {
      float d = noodAfstandStuk(lat, lon, vorLat, vorLon, a, b);
      if (d < dichtst) dichtst = d;
      if ((vorLon > lon) != (b > lon) && lat < (a - vorLat) * (lon - vorLon) / (b - vorLon) + vorLat) binnen = !binnen;
    }
    vorLat = a; vorLon = b;
    n++;
  }
  if (n < 3) return false;
  float d = noodAfstandStuk(lat, lon, vorLat, vorLon, eerstLat, eerstLon);  // sluitstuk
  if (d < dichtst) dichtst = d;
  if ((vorLon > lon) != (eerstLon > lon) && lat < (eerstLat - vorLat) * (lon - vorLon) / (eerstLon - vorLon) + vorLat) binnen = !binnen;
  return binnen || dichtst <= buffKm;
}

// ---------- tekst opschonen

inline bool noodBevat(const char *hooi, const char *naald) {  // hoofdletterloos zoeken
  size_t nl = strlen(naald);
  for (; *hooi; hooi++) {
    size_t i = 0;
    while (i < nl && hooi[i] && tolower((unsigned char)hooi[i]) == tolower((unsigned char)naald[i])) i++;
    if (i == nl) return true;
  }
  return false;
}

// Woorden die bij "kijk voor meer informatie op https://..." horen en dus samen met het webadres weg mogen.
inline bool noodVulwoord(const char *w, size_t l) {
  static const char *const V[] = {"meer", "voor", "de", "het", "laatste", "actuele", "kijk", "zie", "op", "en", "alle", "verdere", "nadere", "lees", "ook", "ga", "naar"};
  for (const char *v : V) if (strlen(v) == l && !strncasecmp(v, w, l)) return true;
  return false;
}

// NL-Alert-teksten bestaan uit "Nederlands *** English" en eindigen vaak met "Meer informatie op https://...".
// We houden het Nederlandse deel zonder webadressen (die zijn op het scherm niet te gebruiken).
inline void noodSchoon(const char *in, char *uit, size_t n) {
  char t[900];
  size_t j = 0;
  for (const char *p = in; *p && j + 1 < sizeof(t); p++) {
    if (p[0] == ' ' && p[1] == '*' && p[2] == '*' && p[3] == '*') break;
    if (p[0] == '*' && p[1] == '*' && p[2] == '*') break;
    t[j++] = *p;
  }
  t[j] = 0;
  // Webadressen eruit, samen met "meer informatie op" ervoor. De rest van de zin blijft staan (5.54): bij "Sluit ramen en deuren en kijk voor
  // meer informatie op https://..." viel eerst de hele zin weg.
  for (;;) {
    char *h = strstr(t, "http");
    if (!h) break;
    char *z = h;
    while (z > t && z[-1] != '.' && z[-1] != '!' && z[-1] != '?') z--;  // begin van de zin
    char *e = h;
    while (*e && *e != ' ') e++;
    char *w = h, *info = nullptr;
    for (char *q = z; q < h; q++) if (!strncasecmp(q, "info", 4) && (q == t || !isalpha((unsigned char)q[-1]))) info = q;
    if (info && h - info <= 45) {
      w = info;
      for (;;) {  // de vulwoorden ervoor horen erbij
        char *s = w;
        while (s > z && s[-1] == ' ') s--;
        char *v = s;
        while (v > z && v[-1] != ' ') v--;
        if (v == s || !noodVulwoord(v, s - v)) break;
        w = v;
      }
      bool zinVoor = false;
      for (char *q = z; q < w; q++) if (isalnum((unsigned char)*q)) zinVoor = true;
      if (zinVoor) {  // er blijft een stuk zin staan: netjes afsluiten
        while (w > z && strchr(" ,;:-", w[-1])) w--;
        *w++ = '.';
        *w++ = ' ';
      }
    }
    while (*e == ' ') e++;
    memmove(w, e, strlen(e) + 1);
  }
  // dubbele spaties weg
  size_t o = 0;
  bool sp = true;
  for (const char *p = t; *p && o + 1 < n; p++) {
    if (*p == ' ') { if (sp) continue; sp = true; }
    else sp = false;
    uit[o++] = *p;
  }
  while (o && uit[o - 1] == ' ') o--;
  uit[o] = 0;
  if (!o && n) snprintf(uit, n, "%s", in);  // er bleef niets over: liever het webadres dan een lege melding (die zou niet getoond worden)
}

// ---------- AMBER Alert en Vermist Kind Alert (Burgernet)

// Leest de JSON van de Landactiehost. Geeft het aantal meldingen terug.
// Vermist Kind Alert (regionaal): alleen als het adres (lat, lon) in of bij het actiegebied ligt (modus 1) of altijd (modus 2).
inline bool noodGetal(const char *&s, float &uit) {  // leest een getal en schuift s erachter
  char *e;
  uit = strtof(s, &e);
  if (e == s) return false;
  s = e;
  return true;
}
inline int noodLeesAmber(const char *json, NoodMelding *uit, int max, float lat, float lon, int vermistModus) {
  const char *tot = json + strlen(json);
  int n = 0;
  const char *p = json;
  while (p < tot && *p != '[') p++;
  if (p >= tot) return 0;
  p++;
  while (p < tot && n < max) {
    while (p < tot && *p != '{') p++;
    if (p >= tot) break;
    const char *e = noodEinde(p, tot);
    if (!e) break;  // afgebroken
    char b[24], niv[8], type[12];
    NoodMelding &m = uit[n];
    memset(&m, 0, sizeof(m));
    noodLees(p, e, "AlertId", m.id, sizeof(m.id));
    noodLees(p, e, "AlertLevel", niv, sizeof(niv));
    noodLees(p, e, "Type", type, sizeof(type));
    noodLees(p, e, "Sent", b, sizeof(b));
    m.sent = (uint32_t)strtoul(b, nullptr, 10);
    m.intrek = !strcasecmp(type, "Cancel");
    m.soort = atoi(niv) == 5 ? N_VERMIST : N_AMBER;
    const char *mw = noodWaarde(p, e, "Message");
    if (mw && *mw == '{') {
      const char *me = noodEinde(mw, e);
      if (me) {
        noodLees(mw, me, "Title", m.titel, sizeof(m.titel));
        char d[600];
        noodLees(mw, me, "Description", d, sizeof(d));
        noodSchoon(d, m.tekst, sizeof(m.tekst));
      }
    }
    bool dichtbij = true;
    if (m.soort == N_VERMIST && vermistModus != 2) {  // gebied: cirkel "lat,lon straal-in-meters"
      dichtbij = false;
      const char *aw = noodWaarde(p, e, "Area");
      char c[80] = "";
      if (aw && *aw == '{') {
        const char *ae = noodEinde(aw, e);
        if (ae) noodLees(aw, ae, "Circle", c, sizeof(c));
      }
      float clat, clon, straal;
      const char *z = c;
      if (noodGetal(z, clat) && *z++ == ',' && noodGetal(z, clon) && noodGetal(z, straal)) dichtbij = noodAfstandKm(lat, lon, clat, clon) <= straal / 1000.0f + 5.0f;
      else dichtbij = true;  // geen gebied meegegeven: dan voor iedereen
    }
    p = e;
    if (!m.id[0]) continue;
    if (m.intrek || dichtbij) n++;
  }
  return n;
}

// ---------- NL-Alert

// modus 1 = alleen alerts in of binnen buffKm van het adres, 2 = heel Nederland. Alleen berichten die nog gelden (stop later dan nu)
// en niet ouder zijn dan maxUur. nu = 0: tijd onbekend, dan alles zonder tijdcontrole.
inline int noodLeesNl(const char *json, NoodMelding *uit, int max, float lat, float lon, int modus, float buffKm, uint32_t nu, int maxUur) {
  const char *tot = json + strlen(json);
  const char *p = strstr(json, "\"data\"");
  if (!p) return 0;
  p = strchr(p, '[');
  if (!p) return 0;
  p++;
  int n = 0;
  while (p < tot && n < max) {
    while (p < tot && *p != '{') p++;
    if (p >= tot) break;
    const char *e = noodEinde(p, tot);
    if (!e) break;
    NoodMelding &m = uit[n];
    memset(&m, 0, sizeof(m));
    m.soort = N_NLALERT;
    char b[40];
    noodLees(p, e, "id", m.id, sizeof(m.id));
    if (noodLees(p, e, "start_at", b, sizeof(b))) m.sent = noodIsoNaarTijd(b);
    if (noodLees(p, e, "stop_at", b, sizeof(b))) m.stop = noodIsoNaarTijd(b);
    char t[1300];
    noodLees(p, e, "message", t, sizeof(t));
    noodSchoon(t, m.tekst, sizeof(m.tekst));
    m.test = noodBevat(t, "testbericht") || noodBevat(t, "dit is een test");
    bool ok = m.id[0] && m.tekst[0];
    if (ok && nu) {
      if (m.stop && m.stop <= nu) ok = false;                       // al afgelopen
      if (m.sent && nu > m.sent && nu - m.sent > (uint32_t)maxUur * 3600u) ok = false;  // te oud
    }
    if (ok && modus != 2) {
      ok = false;
      const char *aw = noodWaarde(p, e, "area");
      if (aw && *aw == '[') {
        const char *ae = noodEinde(aw, e);
        const char *q = aw + 1;
        while (ae && q < ae && !ok) {
          while (q < ae && *q != '"') q++;
          if (q >= ae) break;
          const char *s = q + 1, *se = s;
          while (se < ae && *se != '"') se++;
          if (noodVeelhoekDichtbij(s, se, lat, lon, buffKm)) ok = true;
          q = se + 1;
        }
      } else ok = true;  // geen gebied bekend: liever te veel dan missen
    }
    p = e;
    if (ok) n++;
  }
  return n;
}

// Tekst in regels van maximaal br tekens, op woordgrenzen. Geeft het aantal regels.
inline int noodRegels(const char *s, char regels[][22], int max, int br) {
  int n = 0;
  const char *p = s;
  while (*p && n < max) {
    while (*p == ' ') p++;
    if (!*p) break;
    int l = 0;
    int lastSp = -1;
    while (p[l] && l < br) { if (p[l] == ' ') lastSp = l; l++; }
    int neem = l;
    if (p[l] && p[l] != ' ' && lastSp > 0) neem = lastSp;  // woord past niet meer: naar de volgende regel
    memcpy(regels[n], p, neem);
    regels[n][neem] = 0;
    n++;
    p += neem;
  }
  return n;
}
