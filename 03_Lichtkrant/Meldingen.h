/*
  Meldingen.h - lezen, filteren en opmaken van P2000-meldingen.

  Dit bestand gebruikt alleen gewone C/C++ (geen Arduino-functies),
  zodat het ook op een computer getest kan worden.

  Twee bronnen:
    1. Hoofdbron (RSS):   http://p2000.brandweer-berkel-enschot.nl/rss.asp
       Per capcode een <item>; de titel is "1120121  - A1 Rosmalen Rit: 146880".
    2. Reservebron (HTML): https://www.p2000-online.net/p2000.py?aantal=30
       Per melding een tabelregel met tijd, dienst, regio, tekst en capcodes.
  Beide worden regel voor regel gelezen, zodat er weinig geheugen nodig is.

  LET OP: de opmaak van beide sites kan veranderen. Dan herkent de code
  niets meer en schakelt hij over op de andere bron.
*/
#pragma once
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#define MAX_CAPS 8

enum Dienst : uint8_t { D_AMBU = 0, D_BRW = 1, D_POL = 2, D_MMT = 3, D_MELD = 4 };
static const char *DIENST_KORT[5] = {"AMBU", "BRW", "POL", "MMT", "MELD"};

// Een ruwe melding zoals die uit de feed komt (capcodes al samengevoegd).
struct Ruw {
  char tijd[6];            // "13:34"
  char tekst[200];
  char caps[MAX_CAPS][8];  // capcodes, 7 cijfers
  uint8_t ncaps;
  char hint;               // reservebron: 'A' ambulance, 'B' brandweer, 'P' politie, 0 onbekend
  bool brabantNoord;       // reservebron: regio is Brabant Noord
};

// Een melding die door het filter is gekomen en klaar is voor het scherm.
struct Melding {
  uint8_t dienst;
  char prio[4];            // "A1", "P1" of ""
  bool crit;               // A0 of reanimatie
  char tijd[6];
  char plaats[32];         // "DEN BOSCH"
  char eenheden[96];       // "21-121  21-342", "TS 21-2432 ROSMALEN" of "PERSINFORMATIE"
  char omschrijving[160];
  uint8_t rang;            // 0 = belangrijkst
  bool vws;                // voorwaardenscheppend: ambulance dekt een ander gebied af, gaat niet naar een patiënt
  uint8_t grip;            // 0 = geen GRIP, anders 1..4 (5 = "GRIP" zonder getal)
  bool update;             // zelfde incident kwam terug met hogere prio/opgeschaald: toon "UPDATE"
  uint32_t rit;            // ambulance-ritnummer ("Rit: 146908"), 0 = onbekend; zelfde rit = zelfde incident
  uint32_t binnen;         // millis() bij binnenkomst
  uint32_t sleutel;        // om dubbele meldingen te herkennen
  uint32_t volgnr;         // volgorde van binnenkomst (oudste eerst uit de wachtrij)
};

// Lijsten (komma of nieuwe regel als scheiding), aan te passen via de instellingenpagina.
struct Filter {
  char plaatsen[200];      // alle diensten alleen voor deze plaatsen
  char regio[700];         // Brabant-Noord, alleen voor de Lifeliner
  char llcaps[80];         // capcodes van de Lifeliners
};

// ---------------------------------------------------------------- tekst-hulpjes

static void kopie(char *doel, const char *bron, size_t n) {
  if (!n) return;
  size_t i = 0;
  for (; bron[i] && i + 1 < n; i++) doel[i] = bron[i];
  doel[i] = 0;
}

// Een tekst die niet paste (doel is vol, n bytes) netjes laten eindigen op "...": een letter met accent of een emoji wordt niet doormidden
// geknipt. ntfy maakt van een bericht met een halve letter een bijlage in plaats van tekst (5.54).
static void netjesAfkappen(char *doel, size_t n) {
  if (n < 5) return;
  size_t i = n - 4;
  while (i && ((unsigned char)doel[i] & 0xC0) == 0x80) i--;  // terug naar het begin van het teken
  memcpy(doel + i, "...", 4);
}

static void plak(char *doel, const char *bron, size_t n) {
  size_t l = strlen(doel);
  if (l + 1 < n) kopie(doel + l, bron, n - l);
}

// UTF-8 letter met accent (é, ë, ...) -> gewone letter. Geeft 0 als onbekend.
static char zonderAccent(unsigned char b) {
  unsigned char k = (b >= 0x80 && b <= 0x9F) ? b + 0x20 : b;  // hoofdletter -> kleine letter
  if (k >= 0xA0 && k <= 0xA5) return 'a';
  if (k == 0xA7) return 'c';
  if (k >= 0xA8 && k <= 0xAB) return 'e';
  if (k >= 0xAC && k <= 0xAF) return 'i';
  if (k == 0xB1) return 'n';
  if (k >= 0xB2 && k <= 0xB6) return 'o';
  if (k >= 0xB9 && k <= 0xBC) return 'u';
  return 0;
}

// Naar hoofdletters zonder accenten; alleen tekens die het 5x7-lettertype kent.
static void naarScherm(const char *in, char *uit, size_t n) {
  size_t j = 0;
  for (size_t i = 0; in[i] && j + 1 < n; i++) {
    unsigned char c = (unsigned char)in[i];
    if (c == 0xC3 && in[i + 1]) {
      char z = zonderAccent((unsigned char)in[++i]);
      if (z) uit[j++] = (char)toupper(z);
      continue;
    }
    if (c >= 0x80) continue;
    uit[j++] = (char)toupper(c);
  }
  uit[j] = 0;
}

// Voor vergelijken: kleine letters, geen accenten, geen apostrof,
// alle andere tekens een spatie, nooit twee spaties achter elkaar.
static void normaal(const char *in, char *uit, size_t n) {
  size_t j = 0;
  bool spatie = true;
  for (size_t i = 0; in[i] && j + 1 < n; i++) {
    unsigned char c = (unsigned char)in[i];
    char z = 0;
    if (c == 0xC3 && in[i + 1]) z = zonderAccent((unsigned char)in[++i]);
    else if (c == '\'' || c == '`') continue;
    else if (c < 0x80 && isalnum(c)) z = (char)tolower(c);
    if (z) { uit[j++] = z; spatie = false; }
    else if (!spatie) { uit[j++] = ' '; spatie = true; }
  }
  if (j && uit[j - 1] == ' ') j--;
  uit[j] = 0;
}

// XML/HTML-tekens terugzetten: &#39; &#233; &#x2019; &amp; &quot; &lt; &gt; &apos; &nbsp; (letters met een accent worden UTF-8, zoals in de rest van de feed)
static void ontsnap(char *s) {
  char *r = s, *w = s;
  while (*r) {
    if (*r == '&') {
      const char *sc = strchr(r, ';');
      if (sc && sc - r <= 8) {
        unsigned long c = 0;
        if (!strncmp(r, "&apos;", 6)) c = '\'';
        else if (!strncmp(r, "&amp;", 5)) c = '&';
        else if (!strncmp(r, "&quot;", 6)) c = '"';
        else if (!strncmp(r, "&lt;", 4)) c = '<';
        else if (!strncmp(r, "&gt;", 4)) c = '>';
        else if (!strncmp(r, "&nbsp;", 6)) c = ' ';
        else if (r[1] == '#') c = (r[2] == 'x' || r[2] == 'X') ? strtoul(r + 3, nullptr, 16) : strtoul(r + 2, nullptr, 10);
        if (c == 0x2018 || c == 0x2019) c = '\'';
        else if (c == 0x201C || c == 0x201D || c == 0x201E) c = '"';
        else if (c == 0x2013 || c == 0x2014) c = '-';
        else if (c == 0xA0) c = ' ';
        if (c) {  // de tekst wordt nooit langer: "&#233;" is 6 tekens, de letter 2
          if (c < 0x80) *w++ = (char)c;
          else if (c < 0x800) { *w++ = (char)(0xC0 | (c >> 6)); *w++ = (char)(0x80 | (c & 63)); }
          else *w++ = ' ';  // kent het scherm niet
          r = (char *)sc + 1;
          continue;
        }
      }
    }
    *w++ = *r++;
  }
  *w = 0;
}

static uint32_t hashTekst(const char *a, const char *b) {
  uint32_t h = 2166136261u;
  for (const char *p = a; *p; p++) { h ^= (uint8_t)*p; h *= 16777619u; }
  h ^= '|';
  h *= 16777619u;
  for (const char *p = b; *p; p++) { h ^= (uint8_t)*p; h *= 16777619u; }
  return h;
}

// Loopt door een lijst met komma's of nieuwe regels. Geeft false als hij op is.
static bool volgendeInLijst(const char *&p, char *item, size_t n) {
  while (*p == ',' || *p == '\n' || *p == '\r' || *p == ';' || *p == ' ') p++;
  if (!*p) return false;
  size_t j = 0;
  while (*p && *p != ',' && *p != '\n' && *p != '\r' && *p != ';') {
    if (j + 1 < n) item[j++] = *p;
    p++;
  }
  while (j && item[j - 1] == ' ') j--;
  item[j] = 0;
  return true;
}

// Staat een plaats uit de lijst als heel woord in de tekst? Zo ja: kopieer hem naar 'gevonden'.
static bool zoekPlaats(const char *tekstNormaal, const char *lijst, char *gevonden, size_t n) {
  char item[48], itemN[48], zoek[52];
  char buf[220];
  snprintf(buf, sizeof(buf), " %s ", tekstNormaal);
  const char *p = lijst;
  while (volgendeInLijst(p, item, sizeof(item))) {
    normaal(item, itemN, sizeof(itemN));
    if (!itemN[0]) continue;
    snprintf(zoek, sizeof(zoek), " %s ", itemN);
    if (strstr(buf, zoek)) { kopie(gevonden, item, n); return true; }
  }
  return false;
}

static bool inLijst(const char *woord, const char *lijst) {
  char item[16];
  const char *p = lijst;
  while (volgendeInLijst(p, item, sizeof(item)))
    if (!strcmp(item, woord)) return true;
  return false;
}

static bool bevatWoordGeenHoofd(const char *tekst, const char *woord) {
  // hoofdletterongevoelig zoeken
  size_t lw = strlen(woord);
  for (const char *p = tekst; *p; p++) {
    size_t i = 0;
    while (i < lw && p[i] && tolower((unsigned char)p[i]) == tolower((unsigned char)woord[i])) i++;
    if (i == lw) return true;
  }
  return false;
}

// Staat 'woord' (mag ook uit meer woorden bestaan) als geheel in de tekst? "ESCH" niet in "HEESCH", "OSS" niet in "ROSSUM".
static bool heelWoord(const char *tekst, const char *woord) {
  size_t l = strlen(woord);
  if (!l) return false;
  for (const char *p = tekst; (p = strstr(p, woord)); p++)
    if ((p == tekst || !isalnum((unsigned char)p[-1])) && !isalnum((unsigned char)p[l])) return true;
  return false;
}

// ---------------------------------------------------------------- herkennen

// Prioriteit aan het begin van de tekst: A0..B2 of "P 1".."P 3".
static void leesPrio(const char *t, char *prio) {
  prio[0] = 0;
  while (*t == ' ') t++;
  char a = (char)toupper((unsigned char)t[0]);
  if ((a == 'A' && t[1] >= '0' && t[1] <= '2') || (a == 'B' && (t[1] == '1' || t[1] == '2'))) {
    if (!isalnum((unsigned char)t[2])) { prio[0] = a; prio[1] = t[1]; prio[2] = 0; }
    return;
  }
  if (a == 'P') {
    const char *q = t + 1;
    if (*q == ' ') q++;
    if (*q >= '1' && *q <= '3' && !isalnum((unsigned char)q[1])) { prio[0] = 'P'; prio[1] = *q; prio[2] = 0; }
  }
}

// Volgorde (10 dec): A0/reanimatie (een A0 is een reanimatie) > MMT (altijd boven alles behalve
// reanimatie) > GRIP > A1/P1 > A2/P2 > B1/P3 > B2 > rest > VWS (voorwaardenscheppend, rang 8).
// Een Lifeliner naar een reanimatie is rang 0.
static uint8_t rangVan(uint8_t dienst, const char *prio, bool crit, uint8_t grip = 0) {
  if (crit || !strcmp(prio, "A0")) return 0;
  if (dienst == D_MMT) return 1;
  if (grip) return 2;
  if (!strcmp(prio, "A1") || !strcmp(prio, "P1")) return 3;
  if (!strcmp(prio, "A2") || !strcmp(prio, "P2")) return 4;
  if (!strcmp(prio, "B1") || !strcmp(prio, "P3")) return 5;
  if (!strcmp(prio, "B2")) return 6;
  return 7;
}

// Mag de nieuwe melding over de huidige heen? Alleen als hij hoger staat;
// een A0/reanimatie gaat ook over een andere A0/reanimatie.
static bool gaatVoor(uint8_t nieuw, uint8_t huidig) {
  return nieuw < huidig || (nieuw == 0 && huidig == 0);
}

// GRIP 1..4 in de tekst? Geeft het getal, 5 voor "GRIP" zonder getal, 0 als er geen GRIP in staat.
static uint8_t leesGrip(const char *tekst) {
  for (const char *p = tekst; *p; p++) {
    if (p != tekst && isalnum((unsigned char)p[-1])) continue;
    if (tolower((unsigned char)p[0]) != 'g' || tolower((unsigned char)p[1]) != 'r' || tolower((unsigned char)p[2]) != 'i' ||
        tolower((unsigned char)p[3]) != 'p' || isalpha((unsigned char)p[4])) continue;
    const char *q = p + 4;
    while (*q == ' ' || *q == ':' || *q == '-') q++;
    if (*q >= '1' && *q <= '4' && !isdigit((unsigned char)q[1])) return *q - '0';
    return 5;
  }
  return 0;
}

// Ritnummer van een ambulancerit: "Rit: 146908" / "rit 146908". 0 als er geen is.
static uint32_t leesRit(const char *tekst) {
  for (const char *p = tekst; *p; p++) {
    if (p != tekst && isalpha((unsigned char)p[-1])) continue;
    if (tolower((unsigned char)p[0]) != 'r' || tolower((unsigned char)p[1]) != 'i' || tolower((unsigned char)p[2]) != 't' ||
        isalpha((unsigned char)p[3])) continue;
    const char *q = p + 3;
    while (*q == ' ' || *q == ':') q++;
    uint32_t n = 0; int c = 0;
    while (isdigit((unsigned char)*q) && c < 9) { n = n * 10 + (*q - '0'); q++; c++; }
    if (c >= 4) return n;
  }
  return 0;
}

static bool isBonCode(const char *w) {  // BON-02, BDH-01, BNH-01, BZB-02 ... (regiocode, geen voertuig)
  return strlen(w) == 6 && w[0] == 'B' && isalpha((unsigned char)w[1]) && isalpha((unsigned char)w[2]) &&
         w[3] == '-' && isdigit((unsigned char)w[4]) && isdigit((unsigned char)w[5]);
}

static bool alleenCijfers(const char *w, size_t *len) {
  size_t i = 0;
  for (; w[i]; i++) if (!isdigit((unsigned char)w[i])) return false;
  if (len) *len = i;
  return i > 0;
}

// "21-102", "11-102", "102": cijfers met hoogstens één streepje
static bool isRoepnummer(const char *w) {
  int streep = 0, cijfers = 0;
  for (const char *p = w; *p; p++) {
    if (*p == '-') streep++;
    else if (isdigit((unsigned char)*p)) cijfers++;
    else return false;
  }
  return cijfers >= 1 && cijfers <= 7 && streep <= 1 && w[0] != '-' && w[strlen(w) - 1] != '-';
}

// Regiocodes: brandweer en ambulancezorg gebruiken dezelfde nummers (Nationaal nummerplan brandweer en
// Nationaal nummerplan ambulancezorg 6.2). Korte namen voor het scherm.
static const char *REGIO_KORT[27] = {"", "GRONINGEN", "FRIESLAND", "DRENTHE", "IJSSELLAND", "TWENTE", "NO-GELDERL",
  "GLD-MIDDEN", "GLD-ZUID", "UTRECHT", "NH-NOORD", "ZAANSTREEK", "KENNEMERL", "AMSTERDAM", "GOOI", "HAAGLANDEN",
  "HOLL-MIDDEN", "RIJNMOND", "ZH-ZUID", "ZEELAND", "MWB", "BRAB-NOORD", "BRAB-ZO", "LIMB-NOORD", "LIMB-ZUID",
  "FLEVOLAND", "LANDELIJK"};
#define EIGEN_REGIO 21
static const char *regioNaam(int r) { return r >= 1 && r <= 26 ? REGIO_KORT[r] : ""; }

// Ambulanceroepnummer NN-txx -> scherm. Nummerplan ambulancezorg: t = soort voertuig.
// 1 = ALS-ambulance en 2 = middencomplex: alleen het nummer (9 dec). 3xx: 01-19 special care (MICU),
// 20-29 motor, 30-39 Defensie, 40-79 rapid responder (eigenaar, 10 dec: "RR" ervoor), 80-89 RR/OvD-G.
// 4xx = zorgambulance. Uit een andere regio komt de regio erachter (10 dec): "08-117 GLD-ZUID".
static void ambuNummer(const char *v, char *e, size_t n) {
  const char *s = strchr(v, '-');
  const char *soort = "";
  int regio = s && s - v == 2 && isdigit((unsigned char)v[0]) && isdigit((unsigned char)v[1]) ? (v[0] - '0') * 10 + (v[1] - '0') : 0;
  if (s && strlen(s + 1) == 3 && isdigit((unsigned char)s[1]) && isdigit((unsigned char)s[2]) && isdigit((unsigned char)s[3])) {
    int xx = (s[2] - '0') * 10 + (s[3] - '0');
    if (s[1] == '3') soort = xx <= 19 ? "MICU " : xx <= 29 ? "MOTOR " : xx <= 39 ? "DEF " : "RR ";
    else if (s[1] == '4') soort = "ZORG ";
  }
  if (regio && regio != EIGEN_REGIO && regioNaam(regio)[0]) snprintf(e, n, "%s%s %s", soort, v, regioNaam(regio));
  else snprintf(e, n, "%s%s", soort, v);
}

// Ambulance-capcodes: de eerste 4 cijfers zeggen welke regio, de laatste 3 zijn het eenheidsnummer
// (1120109 = 21-109). Afgeleid uit de feed van 9 en 10 dec: bij 0120, 0123, 0126, 0220, 0820, 0920, 0923, 1420,
// 1520 en 1523 stond het roepnummer ook in de tekst (942 keer, altijd dezelfde regio). De rest is afgeleid
// uit de plaatsen in die meldingen. Regio's in het noorden en Flevoland kwamen niet voor: die staan er niet in.
struct AmbuVoorvoegsel { const char *v; uint8_t regio; };
static const AmbuVoorvoegsel AMBU_VV[] = {
  {"0120", 13}, {"0123", 11}, {"0126", 12}, {"0220", 10}, {"0723", 14}, {"0726", 9}, {"0820", 6}, {"0920", 7},
  {"0923", 8}, {"1020", 23}, {"1023", 24}, {"1120", 21}, {"1123", 22}, {"1220", 20}, {"1320", 19}, {"1420", 17},
  {"1520", 15}, {"1523", 16}, {nullptr, 0}};
// Capcode -> "21-109" / "RR 21-342" / "08-117 GLD-ZUID". false als het geen ambulance-eenheid is
// (groepscodes zoals 1523001 en 0120999 hebben geen geldig soortcijfer).
static bool ambuVanCapcode(const char *c, char *e, size_t n) {
  if (strlen(c) != 7) return false;
  for (int i = 0; AMBU_VV[i].v; i++) {
    if (strncmp(c, AMBU_VV[i].v, 4)) continue;
    if (c[4] < '1' || c[4] > '4') return false;  // alleen ambulances (soort 1 t/m 4)
    char v[8];
    snprintf(v, sizeof(v), "%02u-%s", AMBU_VV[i].regio, c + 4);
    ambuNummer(v, e, n);
    return true;
  }
  return false;
}

// Brandweerposten in Brabant-Noord: postnummer (3e en 4e cijfer van het roepnummer) -> plaats.
// Bron: voertuiglijsten per kazerne op 112radar.nl (opgehaald 10 dec 2026). Leeg = onbekend.
static const char *POST_BN[47] = {
  "REGIO", "", "", "BERGHEM", "BERLICUM", "BOEKEL", "BOXMEER", "BOXTEL", "CUIJK", "", "", "", "GEFFEN", "GRAVE",
  "", "HAPS", "", "HEESCH", "HEESWIJK", "HELVOIRT", "DEN BOSCH", "", "LIEMPDE", "LITH", "ROSMALEN", "MEGEN", "MILL",
  "NISTELRODE", "WANROIJ", "OEFFELT", "ST ANTHONIS", "OSS", "RAVENSTEIN", "ZEELAND", "SCHAIJK", "SCHIJNDEL",
  "ST-MICHIELSGESTEL", "ST-OEDENRODE", "UDEN", "VEGHEL", "VIERLINGSBEEK", "ERP", "VUGHT", "VLIJMEN", "HEUSDEN",
  "DRUNEN", "CROMVOIRT"};
// Soort brandweervoertuig uit het 5e cijfer (nummerplan brandweer): 0 personen/materieel, 1 waterongevallen,
// 2 gevaarlijke stoffen, 3 tankautospuit, 4 tankautospuit bos/duin, 5 redvoertuig (hoogwerker/autoladder),
// 6 bijzonder brandbestrijdingsmaterieel, 7 hulpverlening, 8 overig materieel, 9 staf en commando (x90 = OvD).
static const char *BRW_SOORT[10] = {"PM", "WO", "OGS", "TS", "TS", "HW", "BB", "HV", "MAT", "CMD"};
static const char *BW_VOERTUIG[] = {"TS", "HV", "WT", "AL", "HW", "DA", "HOVD", "OVD", nullptr};
static bool isVoertuig(const char *w) {
  for (int i = 0; BW_VOERTUIG[i]; i++) if (!strcmp(w, BW_VOERTUIG[i])) return true;
  return false;
}

static void voegEenheidToe(char *lijst, size_t n, const char *e) {
  // geen dubbele
  char zoek[40];
  snprintf(zoek, sizeof(zoek), "%s", e);
  const char *p = lijst;
  size_t le = strlen(zoek);
  while ((p = strstr(p, zoek))) {
    bool begin = (p == lijst || p[-1] == ' ');
    bool eind = (p[le] == 0 || p[le] == ' ');
    if (begin && eind) return;
    p += le;
  }
  if (lijst[0]) plak(lijst, "  ", n);
  plak(lijst, e, n);
}

// Woorden van de tekst (hoofdletters), gesplitst op spaties.
#define MAX_WOORDEN 40
struct Woorden {
  char buf[200];
  char *w[MAX_WOORDEN];
  int n;
};
static void splits(const char *tekstScherm, Woorden &ws) {
  kopie(ws.buf, tekstScherm, sizeof(ws.buf));
  ws.n = 0;
  char *p = ws.buf;
  while (*p && ws.n < MAX_WOORDEN) {
    while (*p == ' ') *p++ = 0;
    if (!*p) break;
    ws.w[ws.n++] = p;
    while (*p && *p != ' ') p++;
  }
}

// Bekende capcodes in Brabant-Noord -> wat er op het scherm komt.
// Bron: capcodelijst van p2000.bommel.net (opgehaald 9 dec 2026). "" = wel bekend, maar geen eenheid
// (bijvoorbeeld een monitorcode); die wordt overgeslagen.
struct CapEenheid { const char *cap; const char *eenheid; };
static const CapEenheid CAP_TABEL[] = {
  // Ambulance Den Bosch en omgeving
  {"1121010", "21-101"}, {"1121020", "21-102"}, {"1121040", "21-104"}, {"1121050", "21-105"},
  {"1121060", "21-106"}, {"1121070", "21-107"}, {"1121080", "21-108"}, {"1121090", "21-109"},
  {"1121110", "21-111"}, {"1121120", "21-112"}, {"1121130", "21-113"}, {"1121220", "21-122"},
  {"1121230", "21-123"}, {"1121260", "21-126"}, {"1121290", "21-129"}, {"1121310", "21-131"},
  {"1120341", "RR 21-341"}, {"1120342", "RR 21-342"},
  {"1120441", "ZORGAMBU OSS"}, {"1120442", "ZORGAMBU"},
  {"1121801", "OVD-G 801"}, {"1121802", "OVD-G 802"}, {"1121803", "OVD-G 803"}, {"1121804", "OVD-G 804"},
  {"1121805", "OVD-G 805"},
  // Brandweer Den Bosch en Rosmalen (de feed noemt geen voertuigen, wel de kazerne)
  {"1100020", "OVD"}, {"1100021", "BEROEPSPLOEG"}, {"1170851", "KAZERNE DEN BOSCH"},
  {"1170855", "OFFICIEREN"}, {"1171071", "KAZERNE ROSMALEN"}, {"1170011", "OVD-D1"},
  // Rosmalen (bron: scannerforum.nl "Capcodes Brandweer Brabant-Noord", p2000.net): 1161051 = PreCom telling
  // 1e TS Rosmalen, 1171051/1171052 = A/B-ploeg, 1171061/1171062 = A/B-ploeg vertraagd. Het voertuig zelf
  // (bijvoorbeeld 212432 = TS 21-2432) staat in de tekst; staat het er niet in, dan "TS ROSMALEN".
  {"1161051", "TS ROSMALEN"}, {"1171051", "TS ROSMALEN"}, {"1171052", "TS ROSMALEN"},
  {"1171061", "TS ROSMALEN"}, {"1171062", "TS ROSMALEN"},
  {"1170001", "CVD"}, {"1170002", "HOVD"}, {"1170005", "AGS"}, {"1170071", "TBO"},
  // Monitor- en lichtkrantcodes: geen eenheid
  {"1170899", ""}, {"1171099", ""}, {"1180898", ""}, {"1180899", ""}, {"1181098", ""}, {"1181099", ""},
  {"1181090", ""}, {"1171097", ""}, {"1171098", ""},
  {"1180000", ""}, {"1130999", ""},
  {nullptr, nullptr}};

static const char *eenheidVanCapcode(const char *cap) {
  for (int i = 0; CAP_TABEL[i].cap; i++)
    if (!strcmp(CAP_TABEL[i].cap, cap)) return CAP_TABEL[i].eenheid;
  return nullptr;
}

// Eenheden: alleen roepnummers (9 dec). Ambulance "21-102", brandweer "TS-101",
// Lifeliner "LL3", politie altijd "PERSINFORMATIE".
// Brandweer: zescijferige roepnummers achter in de tekst, zoals "212432" = 21-2432.
// Nationaal Nummerplan Brandweer (NIPV, 2008): regio (21) + post (24) + type (3) + volgnummer (2).
// Type 3 en 4 = tankautospuit (TS), 7 = hulpverlening (HV); andere types alleen het nummer.
static void brwVoertuigenUitTekst(const char *tekst, char *uit, size_t n) {
  char scherm[200];
  naarScherm(tekst, scherm, sizeof(scherm));
  Woorden ws;
  splits(scherm, ws);
  for (int i = 0; i < ws.n; i++) {
    const char *w = ws.w[i];
    size_t lc = 0;
    if (!alleenCijfers(w, &lc) || lc != 6) continue;
    int regio = (w[0] - '0') * 10 + (w[1] - '0');
    if (regio < 1 || regio > 25) continue;
    char e[40];
    const char *soort = w[4] == '9' && w[5] == '0' ? "OVD" : BRW_SOORT[w[4] - '0'];
    int post = (w[2] - '0') * 10 + (w[3] - '0');
    // plaats erachter (10 dec): kazerne in Brabant-Noord, anders de regio
    const char *waar = regio == EIGEN_REGIO ? (post < 47 ? POST_BN[post] : "") : regioNaam(regio);
    snprintf(e, sizeof(e), "%s %c%c-%s%s%s", soort, w[0], w[1], w + 2, waar[0] ? " " : "", waar);
    voegEenheidToe(uit, n, e);
  }
}

static void maakEenheden(const Ruw &r, uint8_t dienst, const Filter &f, char *uit, size_t n) {
  uit[0] = 0;
  if (dienst == D_POL) { kopie(uit, "PERSINFORMATIE", n); return; }
  // Brandweer: voertuigen uit de tekst gaan voor; staat er geen in, dan de naam uit de capcodetabel.
  if (dienst == D_BRW) brwVoertuigenUitTekst(r.tekst, uit, n);
  bool brwHeeftVoertuig = dienst == D_BRW && uit[0];
  for (int i = 0; i < r.ncaps; i++) {
    if (brwHeeftVoertuig) break;
    const char *c = r.caps[i];
    if (inLijst(c, f.llcaps)) {
      if (!strcmp(c, "0120901")) voegEenheidToe(uit, n, "LL1");
      else if (!strcmp(c, "1420059")) voegEenheidToe(uit, n, "LL2");
      else if (!strcmp(c, "0923993")) voegEenheidToe(uit, n, "LL3");
      else voegEenheidToe(uit, n, "LL");
    } else if (const char *e = eenheidVanCapcode(c)) {
      if (e[0]) voegEenheidToe(uit, n, e);
    } else if (dienst != D_BRW) {
      // Ambulance, ook uit een andere regio: capcode 1120109 = 21-109, 0923117 = 08-117 GLD-ZUID
      char e[32];
      if (ambuVanCapcode(c, e, sizeof(e))) voegEenheidToe(uit, n, e);
    }
  }
  char scherm[200];
  naarScherm(r.tekst, scherm, sizeof(scherm));
  Woorden ws;
  splits(scherm, ws);
  for (int i = 0; i + 1 < ws.n; i++) {
    const char *w = ws.w[i], *v = ws.w[i + 1];
    char e[24];
    // brandweervoertuig: "TS 101", "TS-101", "TS 21-1234"
    if (isVoertuig(w) && isRoepnummer(v)) {
      snprintf(e, sizeof(e), strchr(v, '-') ? "%s %s" : "%s-%s", w, v);
      voegEenheidToe(uit, n, e);
      i++;
      continue;
    }
    // "AMBU 11-102": alleen het nummer; rapid responder: "RR 21-342"
    size_t lw = strlen(w);
    bool letters = lw >= 2 && lw <= 5;
    for (size_t k = 0; k < lw && letters; k++) if (!isalpha((unsigned char)w[k])) letters = false;
    if (letters && strchr(v, '-') && isRoepnummer(v) && strcmp(w, "RIT") && dienst != D_BRW) {
      char e2[32];
      ambuNummer(v, e2, sizeof(e2));
      voegEenheidToe(uit, n, e2);
      i++;
    }
  }
  // "TS-101" als één woord
  for (int i = 0; i < ws.n; i++) {
    char kop[6];
    const char *s = strchr(ws.w[i], '-');
    if (!s || s - ws.w[i] > 4 || isBonCode(ws.w[i])) continue;
    kopie(kop, ws.w[i], (size_t)(s - ws.w[i]) + 1);
    if (isVoertuig(kop) && isRoepnummer(s + 1)) voegEenheidToe(uit, n, ws.w[i]);
  }
}

// Plaatsnaam voor het scherm: 's-Hertogenbosch -> DEN BOSCH.
static void maakPlaats(const char *gevonden, char *uit, size_t n) {
  char nn[48];
  normaal(gevonden, nn, sizeof(nn));
  if (!strcmp(nn, "s hertogenbosch") || !strcmp(nn, "den bosch")) { kopie(uit, "DEN BOSCH", n); return; }
  naarScherm(gevonden, uit, n);
}

// Omschrijving: de tekst zonder prio, BON-code, AMBU, roepnummers, plaats, postcode en ritnummers.
static void maakOmschrijving(const Ruw &r, const char *plaatsGevonden, const char *eenheden,
                             uint8_t dienst, char *uit, size_t n) {
  char scherm[200];
  naarScherm(r.tekst, scherm, sizeof(scherm));
  Woorden ws;
  splits(scherm, ws);
  bool weg[MAX_WOORDEN] = {false};
  int start = 0;
  // prio aan het begin
  if (ws.n && strlen(ws.w[0]) == 2 && (ws.w[0][0] == 'A' || ws.w[0][0] == 'B') && isdigit((unsigned char)ws.w[0][1])) weg[0] = true, start = 1;
  else if (ws.n > 1 && !strcmp(ws.w[0], "P") && isdigit((unsigned char)ws.w[1][0]) && !ws.w[1][1]) weg[0] = weg[1] = true, start = 2;
  else if (ws.n && ws.w[0][0] == 'P' && isdigit((unsigned char)ws.w[0][1]) && !ws.w[0][2]) weg[0] = true, start = 1;
  (void)start;
  // plaats (kan uit meer woorden bestaan)
  char pn[48];
  normaal(plaatsGevonden, pn, sizeof(pn));
  for (int i = 0; i < ws.n; i++) {
    char samen[120] = "", wn[48];
    for (int k = i; k < ws.n && k < i + 4; k++) {
      normaal(ws.w[k], wn, sizeof(wn));
      if (samen[0] && wn[0]) plak(samen, " ", sizeof(samen));
      plak(samen, wn, sizeof(samen));
      if (!strcmp(samen, pn)) { for (int m = i; m <= k; m++) weg[m] = true; break; }
      if (strncmp(pn, samen, strlen(samen))) break;
    }
  }
  for (int i = 0; i < ws.n; i++) {
    char *w = ws.w[i];
    size_t lc = 0;
    if (!strcmp(w, "AMBU") || !strcmp(w, "BON") || !strcmp(w, "RIT") || !strcmp(w, "RIT:") || !strcmp(w, ":") ||
        !strcmp(w, "-") || isBonCode(w)) { weg[i] = true; continue; }
    if (!strcmp(w, "REGIO") && i + 1 < ws.n && alleenCijfers(ws.w[i + 1], &lc)) { weg[i] = weg[i + 1] = true; continue; }  // "regio 21"
    if (alleenCijfers(w, &lc) && lc == 4 && i + 1 < ws.n && strlen(ws.w[i + 1]) == 2 &&
        isalpha((unsigned char)ws.w[i + 1][0]) && isalpha((unsigned char)ws.w[i + 1][1])) { weg[i] = weg[i + 1] = true; continue; }  // 5241 AB
    if (alleenCijfers(w, &lc) && lc >= 3) { weg[i] = true; continue; }       // rit- en bonnummers
    if (strlen(w) == 6 && i + 1 < ws.n && !strcmp(ws.w[i + 1], "BON")) { weg[i] = true; continue; }  // plaatscode zoals ROTTDM bon
    if (strlen(w) == 6 && isdigit((unsigned char)w[0]) && isdigit((unsigned char)w[3]) &&
        isalpha((unsigned char)w[4]) && isalpha((unsigned char)w[5])) { weg[i] = true; continue; }  // 3312CP
    // roepnummers die al bij de eenheden staan (en het woord ervoor zoals "AMBU" of "TS")
    if (isRoepnummer(w) && strchr(w, '-')) {
      const char *p = strstr(eenheden, w);
      if (p) { weg[i] = true; if (i > 0 && (isVoertuig(ws.w[i - 1]) || strlen(ws.w[i - 1]) <= 4)) weg[i - 1] = weg[i - 1] || isVoertuig(ws.w[i - 1]); continue; }
    }
    if (isVoertuig(w) && i + 1 < ws.n && isRoepnummer(ws.w[i + 1])) { weg[i] = weg[i + 1] = true; continue; }
    char *s = strchr(w, '-');
    if (s && s - w <= 4) {
      char kop[6];
      kopie(kop, w, (size_t)(s - w) + 1);
      if (isVoertuig(kop) && isRoepnummer(s + 1)) { weg[i] = true; continue; }
    }
  }
  uit[0] = 0;
  for (int i = 0; i < ws.n; i++) {
    if (weg[i]) continue;
    if (uit[0]) plak(uit, " ", n);
    plak(uit, ws.w[i], n);
  }
  // Korter en duidelijker (5.31): een paar vaste woorden uit de feed (hele woorden, nooit midden in een woord)
  {
    static const char *VAN[] = {"WEGVERVOER", "STANK/HINDER", "LIFTOPSLUITING"};
    static const char *NAAR[] = {"WEG", "STANK", "LIFT VAST"};
    char tmp[160] = "";
    char kopieUit[160];
    kopie(kopieUit, uit, sizeof(kopieUit));
    for (char *w = strtok(kopieUit, " "); w; w = strtok(nullptr, " ")) {
      const char *nw = w;
      if (dienst == D_BRW && !strcmp(w, "BR")) nw = "BRAND";  // "BR winkel" = brand in een winkel (alleen bij de brandweer)
      for (int q = 0; q < 3; q++) if (!strcmp(w, VAN[q])) nw = NAAR[q];
      if (tmp[0]) plak(tmp, " ", sizeof(tmp));
      plak(tmp, nw, sizeof(tmp));
    }
    kopie(uit, tmp, n);
  }
  // losse leestekens aan begin en eind weg
  size_t l = strlen(uit);
  while (l && (uit[l - 1] == ' ' || uit[l - 1] == '-' || uit[l - 1] == ':' || uit[l - 1] == '/')) uit[--l] = 0;
  size_t b = 0;
  while (uit[b] == ' ' || uit[b] == '-' || uit[b] == ':' || uit[b] == '/') b++;
  if (b) memmove(uit, uit + b, strlen(uit + b) + 1);
  if (!uit[0]) {
    static const char *LANG[5] = {"AMBULANCE", "BRANDWEER", "POLITIE", "LIFELINER", "MELDING"};
    kopie(uit, LANG[dienst], n);
  }
}

// Haal VWS, (VWS) en voorwaardenscheppend/voorwaardescheppend uit de omschrijving. Blijft er niets over: AMBULANCE.
static void haalWoordWeg(char *o) {
  char uit[160] = "";
  char w[160];
  const char *p = o;
  while (*p) {
    while (*p == ' ') p++;
    if (!*p) break;
    const char *e = p;
    while (*e && *e != ' ') e++;
    size_t l = (size_t)(e - p) < sizeof(w) ? (size_t)(e - p) : sizeof(w) - 1;
    memcpy(w, p, l); w[l] = 0;
    char k[160]; size_t j = 0;
    for (size_t i = 0; w[i]; i++) if (isalpha((unsigned char)w[i])) k[j++] = toupper((unsigned char)w[i]);
    k[j] = 0;
    if (strcmp(k, "VWS") && strncmp(k, "VOORWAARDE", 10)) {
      if (uit[0]) plak(uit, " ", sizeof(uit));
      plak(uit, w, sizeof(uit));
    }
    p = e;
  }
  kopie(o, uit[0] ? uit : "AMBULANCE", 160);
}

// Het filter: geeft true als de melding op het scherm moet, en vult m.
static bool beoordeel(const Ruw &r, const Filter &f, Melding &m, char *waarom, size_t nw) {
  char tn[220], gevonden[48];
  normaal(r.tekst, tn, sizeof(tn));
  memset(&m, 0, sizeof(m));
  leesPrio(r.tekst, m.prio);
  m.crit = !strcmp(m.prio, "A0") || bevatWoordGeenHoofd(r.tekst, "reanimat");
  kopie(m.tijd, r.tijd, sizeof(m.tijd));

  // dienst
  uint8_t dienst = D_MELD;
  if (m.prio[0] == 'A' || m.prio[0] == 'B') dienst = D_AMBU;
  else if (m.prio[0] == 'P') dienst = D_BRW;
  else if (r.hint == 'A' || bevatWoordGeenHoofd(r.tekst, "ambu")) dienst = D_AMBU;
  else if (r.hint == 'B') dienst = D_BRW;
  // "politie" in de tekst telt alleen zonder prioriteit (5.54): "P 1 Assistentie politie" is een brandweerrit, de politie heeft zelf geen A, B of P
  if (r.hint == 'P' || (!m.prio[0] && bevatWoordGeenHoofd(r.tekst, "politie"))) dienst = D_POL;
  // Capcodes 113xxxx zijn politie (o.a. 1130999 Persinformatie Brabant-Noord); test 10 dec.
  if (!m.prio[0]) for (int i = 0; i < r.ncaps; i++) if (!strncmp(r.caps[i], "113", 3)) dienst = D_POL;

  bool ll = false;
  for (int i = 0; i < r.ncaps; i++) if (inLijst(r.caps[i], f.llcaps)) ll = true;
  if (bevatWoordGeenHoofd(r.tekst, "lifeliner") || bevatWoordGeenHoofd(r.tekst, "traumaheli")) ll = true;
  if (!ll) { char b[224]; snprintf(b, sizeof(b), " %s ", tn); if (strstr(b, " mmt ")) ll = true; }

  bool stad = zoekPlaats(tn, f.plaatsen, gevonden, sizeof(gevonden));
  if (ll) {
    bool inRegio = stad || zoekPlaats(tn, f.regio, gevonden, sizeof(gevonden));
    if (!inRegio && r.brabantNoord) { inRegio = true; kopie(gevonden, "BRABANT-NOORD", sizeof(gevonden)); }
    if (!inRegio) { snprintf(waarom, nw, "Lifeliner buiten Brabant-Noord"); return false; }
    dienst = D_MMT;
  } else if (!stad) {
    snprintf(waarom, nw, "andere plaats");
    return false;
  }
  m.dienst = dienst;
  maakPlaats(gevonden, m.plaats, sizeof(m.plaats));
  maakEenheden(r, dienst, f, m.eenheden, sizeof(m.eenheden));
  maakOmschrijving(r, gevonden, m.eenheden, dienst, m.omschrijving, sizeof(m.omschrijving));
  m.grip = leesGrip(r.tekst);
  m.rit = dienst == D_AMBU ? leesRit(r.tekst) : 0;
  m.rang = rangVan(dienst, m.prio, m.crit, m.grip);
  if (m.grip && !bevatWoordGeenHoofd(m.omschrijving, "grip")) {  // GRIP altijd vooraan in de omschrijving
    char g[sizeof(m.omschrijving)] = "GRIP ";
    if (m.grip <= 4) { char c[3] = {(char)('0' + m.grip), ' ', 0}; plak(g, c, sizeof(g)); }
    plak(g, m.omschrijving, sizeof(g));
    kopie(m.omschrijving, g, sizeof(m.omschrijving));
  }
  // VWS = voorwaardenscheppend (10 dec): geen patiënt, de ambulance gaat een ander gebied afdekken.
  // In de feed als "VWS", "(VWS)" of voluit. Laagste voorrang, eigen omschrijving, telt nergens mee.
  if (dienst == D_AMBU && !m.crit) {
    char b[224];
    snprintf(b, sizeof(b), " %s ", tn);
    if (strstr(b, " vws ") || bevatWoordGeenHoofd(r.tekst, "voorwaarde")) {
      m.vws = true;
      m.rang = 8;  // onder "rest" (7)
      // "VWS" staat al naast de prio (10 dec): niet ook nog in de omschrijving
      haalWoordWeg(m.omschrijving);
    }
  }
  m.sleutel = hashTekst(r.tijd, r.tekst);
  snprintf(waarom, nw, "doorgelaten");
  return true;
}

// ---------------------------------------------------------------- feeds lezen

// Verzamelt meldingen uit een feed. Opeenvolgende regels met dezelfde tekst
// (een melding voor meerdere capcodes) worden één melding. Elke afgeronde melding
// gaat meteen door het filter; alleen de doorgelaten meldingen worden bewaard.
#define MAX_GEVONDEN 12
struct Verzamelaar {
  const Filter *filter = nullptr;
  Melding gevonden[MAX_GEVONDEN];  // nieuwste eerst, zoals in de feed
  int n = 0;
  int gelezen = 0;                 // aantal unieke meldingen in de feed (om te zien of de bron werkt)
  Ruw groep;                       // melding die nog wordt samengevoegd
  bool heeftGroep = false;
  Ruw bezig;                       // RSS: item dat nu wordt gelezen
  bool inItem = false;

  void begin(const Filter *f) { filter = f; n = 0; gelezen = 0; heeftGroep = false; inItem = false; }

  void rondAf() {
    if (!heeftGroep) return;
    heeftGroep = false;
    gelezen++;
    Melding m;
    char waarom[40];
    if (filter && beoordeel(groep, *filter, m, waarom, sizeof(waarom)) && n < MAX_GEVONDEN) gevonden[n++] = m;
  }

  void bewaar(const Ruw &r) {
    if (!r.tekst[0]) return;
    if (heeftGroep && !strcmp(groep.tekst, r.tekst) && !strcmp(groep.tijd, r.tijd)) {
      for (int i = 0; i < r.ncaps && groep.ncaps < MAX_CAPS; i++) {
        bool al = false;
        for (int k = 0; k < groep.ncaps; k++) if (!strcmp(groep.caps[k], r.caps[i])) al = true;
        if (!al) kopie(groep.caps[groep.ncaps++], r.caps[i], 8);
      }
      if (r.brabantNoord) groep.brabantNoord = true;
      return;
    }
    rondAf();
    groep = r;
    heeftGroep = true;
  }

  void klaar() { rondAf(); }
};

static const char *tussen(const char *regel, const char *open, const char *sluit, char *uit, size_t n) {
  const char *a = strstr(regel, open);
  if (!a) return nullptr;
  a += strlen(open);
  const char *b = strstr(a, sluit);
  if (!b) return nullptr;
  size_t l = (size_t)(b - a);
  if (l >= n) l = n - 1;
  memcpy(uit, a, l);
  uit[l] = 0;
  return b + strlen(sluit);
}

// Hoofdbron: één regel van rss.asp.
static void rssRegel(Verzamelaar &v, const char *regel) {
  char buf[220];
  if (strstr(regel, "<item>")) { memset(&v.bezig, 0, sizeof(v.bezig)); v.inItem = true; return; }
  if (!v.inItem) return;
  if (tussen(regel, "<title>", "</title>", buf, sizeof(buf))) {
    ontsnap(buf);
    // "1120121  - A1 Rosmalen Rit: 146880"
    char *streep = strstr(buf, " - ");
    if (streep && streep - buf <= 9) {
      char cap[10];
      size_t l = (size_t)(streep - buf);
      kopie(cap, buf, l + 1 > sizeof(cap) ? sizeof(cap) : l + 1);
      char *e = cap + strlen(cap);
      while (e > cap && e[-1] == ' ') *--e = 0;
      size_t lc;
      if (alleenCijfers(cap, &lc) && lc == 7) { kopie(v.bezig.caps[0], cap, 8); v.bezig.ncaps = 1; }
      const char *t = streep + 3;
      while (*t == ' ') t++;
      kopie(v.bezig.tekst, t, sizeof(v.bezig.tekst));
    } else {
      kopie(v.bezig.tekst, buf, sizeof(v.bezig.tekst));
    }
    return;
  }
  if (tussen(regel, "<pubDate>", "</pubDate>", buf, sizeof(buf))) {
    // "Wed, 9 Dec 2026 13:34:55 +0100": eerste hh:mm
    for (char *p = buf; p[0] && p[1] && p[2] && p[3] && p[4]; p++)
      if (isdigit((unsigned char)p[0]) && isdigit((unsigned char)p[1]) && p[2] == ':' && isdigit((unsigned char)p[3])) {
        kopie(v.bezig.tijd, p, 6);
        break;
      }
    return;
  }
  if (strstr(regel, "</item>")) {
    v.inItem = false;
    v.bewaar(v.bezig);
  }
}

// Reservebron: één regel van p2000-online.net (één tabelregel per melding).
static void reserveRegel(Verzamelaar &v, const char *regel) {
  char buf[220];
  const char *na = tussen(regel, "class=\"DT\">", "</td>", buf, sizeof(buf));
  if (!na) return;
  Ruw r;
  memset(&r, 0, sizeof(r));
  // "09-12-2026 13:34:06"
  const char *spatie = strchr(buf, ' ');
  if (spatie) kopie(r.tijd, spatie + 1, 6);
  // dienst: <td class="Am">, "Br", "Po"
  const char *k = strstr(na, "<td class=\"");
  if (k) {
    k += 11;
    if (!strncmp(k, "Am", 2)) r.hint = 'A';
    else if (!strncmp(k, "Br", 2)) r.hint = 'B';
    else if (!strncmp(k, "Po", 2)) r.hint = 'P';
  }
  if (tussen(na, "class=\"Regio\">", "</td>", buf, sizeof(buf))) r.brabantNoord = !strcmp(buf, "Brabant Noord");
  const char *md = strstr(na, "class=\"Md");
  if (!md) return;
  md = strchr(md, '>');
  if (!md) return;
  md++;
  const char *eind = strstr(md, "</td>");
  if (!eind) return;
  size_t l = (size_t)(eind - md);
  if (l >= sizeof(r.tekst)) l = sizeof(r.tekst) - 1;
  memcpy(r.tekst, md, l);
  r.tekst[l] = 0;
  ontsnap(r.tekst);
  // capcodes: <td class="OmsAm">1420999 Ambulance ...
  const char *p = eind;
  while ((p = strstr(p, "class=\"Oms")) && r.ncaps < MAX_CAPS) {
    p = strchr(p, '>');
    if (!p) break;
    p++;
    char cap[8];
    int i = 0;
    while (isdigit((unsigned char)p[i]) && i < 7) { cap[i] = p[i]; i++; }
    cap[i] = 0;
    if (i >= 6) {
      // deze site laat de voorloopnul weg: 923100 = 0923100
      char c7[8];
      if (i == 6) { c7[0] = '0'; memcpy(c7 + 1, cap, 7); } else kopie(c7, cap, sizeof(c7));
      kopie(r.caps[r.ncaps++], c7, 8);
    }
  }
  v.bewaar(r);
}
