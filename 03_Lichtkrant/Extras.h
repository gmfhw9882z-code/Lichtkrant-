// Extras.h - de zes functies van versie 5.52: buienalarm, weerwaarschuwing (code geel/oranje/rood), dagen zonder reanimatie,
// Pong en Snake, eigen pixelplaatjes en het nummer dat op Spotify speelt.
// Het rekenwerk staat in Buien.h, WeerCode.h, Muziek.h en Spel.h (los te testen); hier staat wat de lichtkrant ermee doet.
// Dit bestand hoort bij 03_Lichtkrant.ino en wordt daar halverwege ingevoegd: het gebruikt de functies en gegevens die daarboven staan.
//
// Netwerk: alles gaat in de feed-taak, één verzoek tegelijk en alleen als er genoeg geheugen vrij is (netMag). Staat de diagnose
// aan (/api/diag, voor het zoeken naar crashes), dan halen deze functies niets op.
#pragma once
#include <esp_partition.h>
#include <new>
#include <memory>

// versie 5.61, staan in Extras2.h
void extras2Net();
void extras2Stap(uint32_t nu);
void extras2Kaart(uint32_t nu);
void extras2Status(String &o);
void extras2Routes();
void tekenKaartWelkom(uint32_t nu, bool alles);
void tekenKaartWeek(uint32_t nu, bool alles);
void weekKijk(const Muziek &m);
void welkomTussendoor();
bool tekenFoto();
bool fotoEr(uint32_t *som);

// Mag er nu een beveiligd verzoek uit? 0 = ja, -2 = te weinig geheugen, -3 = diagnose staat aan
// Gemeten in de simulator (5.57, met de kleine verzendbuffer uit Geheugen.cpp): Spotify, weer en NL-Alert gebruiken 30 tot 34 kB voor
// de beveiliging, de server met albumhoezen bijna 39 kB (langere sleutels). Daar komt een kB of 3 voor de verbinding zelf bij.
int netMag(size_t nodig = 42000) {
  if (diagBits) return -3;
  return ramVrij() < nodig || ramBlok() < 17000 ? -2 : 0;
}

// ===================================================================== buienalarm
Buien buien;
bool buienOk = false;
uint32_t buienWanneer = 0;
int buienFout = 0;       // 0 = ok, anders http-code, -1 verbinding, -2 geheugen, -3 diagnose, -4 onleesbaar
BuiAlarm buiAlarm;
BuiSoort buiNu = BUI_DROOG;
int buiMin = -1;
uint8_t buiTop = 0;

bool haalBuien() {
  buienFout = netMag();
  if (buienFout) return false;
  char url[100], buf[420];
  snprintf(url, sizeof(url), "https://gpsgadget.buienradar.nl/data/raintext/?lat=%s&lon=%s", WEER_LAT, WEER_LON);
  if (noodHaal(url, buf, sizeof(buf), buienFout) < 0) return false;
  Buien b;
  if (!buiLees(buf, b)) { buienFout = -4; return false; }
  xSemaphoreTake(slot, portMAX_DELAY);
  buien = b;
  buienWanneer = millis();
  buienOk = true;
  xSemaphoreGive(slot);
  return true;
}
bool buienVers() { return buienOk && inst.buiAan && verstreken(millis(), buienWanneer) < 20UL * 60 * 1000; }
bool buiKoud() { return weer.geldig && verstreken(millis(), weer.wanneer) < 2UL * 3600 * 1000 && weer.temp <= 1.0f; }

// ===================================================================== weerwaarschuwing van het KNMI (via MeteoAlarm)
WeerCode codes[WC_MAX];
int nCodes = 0;
uint32_t codesWanneer = 0;
bool codesOk = false;
int codesFout = 0;
WeerCodeGemeld codeGemeld;  // wat al een keer groot op het scherm stond
uint32_t codeHerhaal = 0;

bool haalCodes() {
  codesFout = netMag();
  if (codesFout) return false;
  if (!tijdGeldig()) { codesFout = -1; return false; }
  const char *url = "https://feeds.meteoalarm.org/feeds/meteoalarm-legacy-atom-netherlands";
  WiFiClientSecure veilig;
  veilig.setHandshakeTimeout(15);
  veilig.setInsecure();  // openbare gegevens, we sturen niets geheims mee
  HTTPClient http;
  http.setTimeout(8000);
  http.useHTTP10(true);
  http.setUserAgent("Lichtkrant");
  dnsVoor(url);
  if (!http.begin(veilig, url)) { codesFout = -1; return false; }
  int code = http.GET();
  if (code != 200) { codesFout = code ? code : -1; http.end(); return false; }
  WiFiClient *st = http.getStreamPtr();
  WeerCodeLezer l;
  l.begin(atof(WEER_LAT), atof(WEER_LON), WEER_PROVINCIE, (uint32_t)time(nullptr));
  uint8_t blok[256];
  uint32_t t0 = millis(), data = t0, totaal = 0;
  while (!l.compleet && millis() - t0 < 25000 && totaal < 1500000) {
    int a = st->available();
    if (a <= 0) {
      if (!http.connected() || millis() - data > 5000) break;
      vTaskDelay(pdMS_TO_TICKS(5));
      continue;
    }
    int k = st->read(blok, a < (int)sizeof(blok) ? a : (int)sizeof(blok));
    if (k <= 0) { vTaskDelay(pdMS_TO_TICKS(5)); continue; }
    data = millis();
    totaal += k;
    l.lees(blok, k);
    if ((totaal & 0x7FF) < (uint32_t)k) vTaskDelay(1);  // elke 2 kB even ruimte voor de rest van CPU 0
  }
  http.end();
  if (!l.compleet) { codesFout = -4; return false; }
  Serial.printf("Weercodes: %d in de feed, %d voor ons (%lu bytes)\n", l.gelezen, l.n, (unsigned long)totaal);
  xSemaphoreTake(slot, portMAX_DELAY);
  memcpy(codes, l.lijst, sizeof(codes));
  nCodes = l.n;
  codesWanneer = millis();
  codesOk = true;
  xSemaphoreGive(slot);
  return true;
}
const uint32_t CODE_VOORUIT = 12UL * 3600;  // een waarschuwing die binnen 12 uur ingaat, tonen we al
bool codesVers() { return inst.codeAan && codesOk && verstreken(millis(), codesWanneer) <= 3UL * 3600 * 1000 && tijdGeldig(); }
int codeNu() {  // plek in codes[] van de belangrijkste waarschuwing, of -1
  return codesVers() ? wcKies(codes, nCodes, (uint32_t)time(nullptr), CODE_VOORUIT, inst.codeVanaf) : -1;
}
// Welke waarschuwing moet nu een eigen kaart krijgen? Elke waarschuwing één keer, de ergste eerst; daarna komt oranje of rood dat nu geldt
// elk half uur terug. 's Nachts alleen rood. -1 = geen.
int codeKaart(uint32_t nu, bool &nieuw) {
  nieuw = false;
  if (!codesVers()) return -1;
  uint32_t t = (uint32_t)time(nullptr);
  uint8_t vanaf = isNacht() ? (uint8_t)WC_ROOD : inst.codeVanaf;
  int c = codeGemeld.nieuw(codes, nCodes, t, CODE_VOORUIT, vanaf);
  if (c >= 0) { nieuw = true; return c; }
  if (verstreken(nu, codeHerhaal) < 30UL * 60 * 1000) return -1;
  return wcKies(codes, nCodes, t, 0, vanaf < WC_ORANJE ? (uint8_t)WC_ORANJE : vanaf);
}
uint16_t codeKleur(uint8_t k) { return k == WC_ROOD ? rgb(255, 20, 10) : k == WC_ORANJE ? rgb(255, 100, 0) : rgb(255, 210, 0); }
void codeUur(uint32_t t, char *b, size_t n) {
  time_t tt = t;
  struct tm l;
  localtime_r(&tt, &l);
  snprintf(b, n, "%02d:%02d", l.tm_hour, l.tm_min);
}

// ===================================================================== dagen zonder reanimatie
// Telt de dagen sinds de laatste melding A0 of "reanimatie" in jouw plaatsen (dezelfde die meetelt als A0 in het dagoverzicht).
struct { bool klaar; long laatst, sinds; uint16_t record; } rea = {false, 0, 0, 0};  // datums als 20261223, 0 = onbekend
long dagNr(long d) {  // datum (jjjjmmdd) naar dagnummer, om het verschil in dagen te weten
  if (d < 20200101L) return 0;
  int j = d / 10000, m = d / 100 % 100, dg = d % 100;
  if (m <= 2) { j--; m += 12; }
  return 365L * j + j / 4 - j / 100 + j / 400 + (153L * (m - 3) + 2) / 5 + dg;
}
void bewaarRea() {
  Preferences p;
  p.begin("rea", false);
  p.putInt("l", rea.laatst);
  p.putInt("s", rea.sinds);
  p.putUShort("r", rea.record);
  p.end();
}
void laadRea() {  // pas als de datum bekend is
  if (rea.klaar || !vandaagT.datum) return;
  rea.klaar = true;
  Preferences p;
  p.begin("rea", true);
  rea.laatst = p.getInt("l", 0);
  rea.sinds = p.getInt("s", 0);
  rea.record = p.getUShort("r", 0);
  p.end();
  if (rea.sinds) return;
  // Eerste keer: kijken wat we al weten van de afgelopen week (dagtellingen) en uit het logboek van de laatste 50 meldingen
  rea.sinds = vandaagT.datum;
  if (vandaagT.a0) rea.laatst = vandaagT.datum;
  DagTelling h[7];
  memset(h, 0, sizeof(h));
  p.begin("tel", true);
  if (p.getBytesLength("h") == sizeof(h)) p.getBytes("h", h, sizeof(h));
  p.end();
  for (int i = 0; i < 7; i++) {
    if (!h[i].datum) continue;
    if (h[i].datum < rea.sinds) rea.sinds = h[i].datum;
    if (h[i].a0 && h[i].datum > rea.laatst) rea.laatst = h[i].datum;
  }
  for (int i = 0; i < logN; i++) {
    const LogRegel lr = logboek.lees(i);
    if (!lr.wanneer || (strcmp(lr.prio, "A0") && !bevatWoordGeenHoofd(lr.omschrijving, "reanimat"))) continue;
    time_t t = lr.wanneer;
    struct tm l;
    localtime_r(&t, &l);
    long d = (l.tm_year + 1900) * 10000L + (l.tm_mon + 1) * 100 + l.tm_mday;
    if (d > rea.laatst && d <= vandaagT.datum) rea.laatst = d;
  }
  bewaarRea();
}
int reaDagen() {  // -1 = nog onbekend
  if (!rea.klaar || !vandaagT.datum) return -1;
  long d = dagNr(vandaagT.datum) - dagNr(rea.laatst ? rea.laatst : rea.sinds);
  return d < 0 ? 0 : (int)d;
}
void reaGebeurt() {  // er is nu een reanimatie gemeld (binnen het slot, vanuit de feed-taak)
  laadRea();
  if (!rea.klaar) return;
  int d = reaDagen();
  if (rea.laatst == vandaagT.datum) return;
  if (d > rea.record) rea.record = d;
  rea.laatst = vandaagT.datum;
  bewaarRea();
}

// ===================================================================== Spotify: welk nummer speelt er
Muziek muziek;
bool muziekAan = false;        // gekoppeld met een account
uint8_t spStand = 0;           // 0 niet gekoppeld, 1 werkt, 2 opnieuw koppelen, 3 geen Premium, 4 fout (code in spFout), 5 nog niet geprobeerd
int spFout = 0;                // -2 = te weinig geheugen, -1 en lager = geen verbinding, anders de code van Spotify
uint16_t muziekVersie = 0;
uint32_t muziekWanneer = 0;    // wanneer we muziek.plekMs hoorden
uint32_t spVolgende = 0, spLaatstGespeeld = 0;
uint32_t spRustig = 0;         // sinds wanneer we rustiger vragen omdat Spotify het te vaak vond (429), 0 = gewoon
uint8_t spMis = 0;             // zoveel keer achter elkaar geen antwoord
uint32_t spKeren = 0, spDuur = 0;  // aantal keren gevraagd, en hoe lang de laatste keer duurde (ms)
String spToken;                // toegangssleutel, een uur geldig; alleen in het werkgeheugen
uint32_t spTokenTot = 0;
volatile bool spNieuw = false; // in de app net gekoppeld of ontkoppeld
uint8_t spRecht = 0;           // wat we van Spotify mogen, naast zien wat er speelt (5.59): SP_RIJ en SP_DOE
enum { SP_RIJ = 1, SP_DOE = 2 };
uint32_t spPauze = 0;          // sinds wanneer het nummer op pauze staat, 0 = niet
const uint32_t PAUZE_MS = 180000UL;  // zo lang blijft een nummer op pauze in beeld; daarna komt de klok terug
// bediening uit de app: de webserver zet hier neer wat er moet gebeuren, de feed-taak stuurt het naar Spotify
enum { DOE_NIETS, DOE_PAUZE, DOE_SPEEL, DOE_VOLGENDE, DOE_VORIGE };
volatile uint8_t spDoe = DOE_NIETS;
volatile int spDoeUit = 0;     // 0 = gelukt, 1 = bezig, -2 geheugen, -1 en lager verbinding, anders de code van Spotify
uint32_t spSnel = 0;           // net op volgende of vorige gedrukt: tot dan elke seconde kijken of het nieuwe nummer er al is
// de wachtrij: de eerste nummers die hierna komen, in het woordgeheugen
WoordLijst<RijNummer, RIJ_MAX> spRij;
volatile uint8_t spRijN = 0;
uint16_t spRijVersie = 0;
uint32_t spRijVolgende = 0, spRijWanneer = 0;
int spRijFout = 0;
uint32_t rijStart = 0;         // sinds wanneer de wachtrij groot op het scherm staat, 0 = niet
volatile bool mzWeg = false;   // de oude hoes schuift op dit moment het scherm af: nog niet overschrijven
// albumhoes (5.57): alleen opgehaald als de weergave hem gebruikt (plaat of hoes)
uint32_t *hoesBeeld = nullptr; // 64x64 kleuren, in het woordgeheugen
uint32_t hoesWil = 0, hoesIs = 0;  // kenmerk van de hoes die er hoort te staan, en van die in hoesBeeld (0 = geen)
uint8_t hoesPoging = 0;
bool hoesEcht = false;         // van hoesIs staat ook het plaatje in hoesBeeld, niet alleen de kleur (5.59)
uint32_t hoesVolgende = 0;
int hoesFout = 0;              // 0 = goed, -2 geheugen, -1 verbinding, -5 vreemd adres, 1-8 niet te lezen plaatje, anders http-code
uint8_t hoesR = 200, hoesG = 200, hoesB = 200;  // de kleur die opvalt; hoort bij dit nummer als hoesIs == hoesWil
uint8_t mzOm = 0;              // bij "vanzelf afwisselen": 0 = nu de plaat, 1 = nu de hoes (5.59)
uint8_t mzStijlNu() { return inst.muziekStijl == MB_OM ? (mzOm ? MB_HOES : MB_PLAAT) : inst.muziekStijl; }

void laadSpotify() {
  Preferences p;
  p.begin("spot", true);
  muziekAan = p.isKey("rt") && p.isKey("ci");
  p.end();
  spStand = muziekAan ? 5 : 0;
}
String spVeld(const String &j, const char *naam) {  // waarde van "naam" in het antwoord, met of zonder spaties na de dubbele punt
  int p = j.indexOf(String("\"") + naam + "\"");
  if (p < 0) return "";
  p += strlen(naam) + 2;
  while (p < (int)j.length() && (j[p] == ' ' || j[p] == ':' || j[p] == '"')) p++;
  int e = p;
  while (e < (int)j.length() && j[e] != '"' && j[e] != ',' && j[e] != '}' && j[e] != ' ') e++;
  return j.substring(p, e);
}
// Nieuwe toegangssleutel ophalen. Spotify geeft daarbij vaak ook een nieuwe koppelsleutel: die meteen bewaren, de oude werkt dan niet meer.
bool spVernieuw() {
  Preferences p;
  p.begin("spot", true);
  String rt = p.getString("rt", ""), ci = p.getString("ci", "");
  p.end();
  if (!rt.length() || !ci.length()) { muziekAan = false; spStand = 0; return false; }
  String antw;
  int code;
  {
    WiFiClientSecure veilig;
    veilig.setHandshakeTimeout(15);
    veilig.useBuiltinCACertBundle();  // hier gaat een sleutel over de lijn: het certificaat wordt echt gecontroleerd
    veilig.setTimeout(10);
    HTTPClient http;
    http.setTimeout(10000);
    http.setUserAgent("Lichtkrant");
    const char *url = "https://accounts.spotify.com/api/token";
    dnsVoor(url);
    if (!http.begin(veilig, url)) { spStand = 4; spFout = -1; return false; }
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    code = http.POST(String("grant_type=refresh_token&refresh_token=") + rt + "&client_id=" + ci);
    if (code > 0) antw = http.getString();
    http.end();
  }
  if (code == 400 && antw.indexOf("invalid_grant") >= 0) { spStand = 2; spFout = 400; return false; }  // koppeling verlopen (na 6 maanden) of ingetrokken
  if (code != 200) { spStand = 4; spFout = code; return false; }
  String at = spVeld(antw, "access_token"), nieuw = spVeld(antw, "refresh_token");
  long geldig = spVeld(antw, "expires_in").toInt();
  if (!at.length()) { spStand = 4; spFout = -4; return false; }
  if (nieuw.length() > 20 && nieuw != rt && !spNieuw) {  // niet als er in de app net iets anders gekoppeld is
    p.begin("spot", false);
    if (!p.putString("rt", nieuw)) opslagFoutTotaal++;
    p.end();
  }
  int s = antw.indexOf("\"scope\"");  // welke toestemmingen heeft deze koppeling? Een koppeling van voor 5.59 mag alleen zien wat er speelt
  String mag = s < 0 ? String("") : antw.substring(s, antw.indexOf('"', antw.indexOf('"', s + 7) + 1));
  spRecht = (s < 0 || mag.indexOf("user-read-playback-state") >= 0 ? SP_RIJ : 0) | (s < 0 || mag.indexOf("user-modify-playback-state") >= 0 ? SP_DOE : 0);  // zegt Spotify het er niet bij: gewoon proberen
  spToken = at;
  spTokenTot = millis() + (uint32_t)(geldig > 120 ? geldig - 60 : 60) * 1000UL;
  return true;
}
uint32_t spWacht(const Muziek &m) {  // zie muziekWacht() in Muziek.h
  if (spRustig && millis() - spRustig > 86400000UL) spRustig = 0;
  return muziekWacht(m, spLaatstGespeeld ? millis() - spLaatstGespeeld : 0xFFFFFFFF, isNacht(), spRustig != 0);
}
uint32_t spWachtFout() {  // geen antwoord: eerst snel nog eens, daarna rustig aan
  if (spMis < 255) spMis++;
  return spMis == 1 ? 5000 : spMis == 2 ? 15000 : 60000;
}
// Eén vraag aan api.spotify.com (5.59: voor alles dezelfde). Bij GET leest spLezer het antwoord. Geeft de http-code, -4 = onleesbaar.
MuziekLezer spLezer;  // 400 bytes, niet op de stapel; alleen voor de feed-taak
int spVraag(const char *soort, const char *pad, MuziekLezer::OpNummer op, long &wachtSec) {
  WiFiClientSecure veilig;
  veilig.setHandshakeTimeout(10);
  veilig.useBuiltinCACertBundle();
  veilig.setTimeout(10);
  HTTPClient http;
  http.setTimeout(8000);
  http.useHTTP10(true);
  http.setUserAgent("Lichtkrant");
  const char *kop[] = {"Retry-After"};
  http.collectHeaders(kop, 1);
  char url[110];
  snprintf(url, sizeof(url), "https://api.spotify.com/v1/me/player/%s", pad);
  dnsVoor(url);
  if (!http.begin(veilig, url)) return -1;
  http.addHeader("Authorization", String("Bearer ") + spToken);
  bool lees = !strcmp(soort, "GET");
  if (!lees) http.addHeader("Content-Length", "0");  // zonder deze regel weigert Spotify een opdracht (411)
  int code = http.sendRequest(soort);
  if (code == 429) wachtSec = http.header("Retry-After").toInt();
  if (code == 200 && lees) {
    MuziekLezer &l = spLezer;
    l.begin(op);
    WiFiClient *st = http.getStreamPtr();
    uint8_t blok[256];
    uint32_t t1 = millis(), data = t1;
    while (!l.klaar && millis() - t1 < 10000) {
      int a = st->available();
      if (a <= 0) {
        if (!http.connected() || millis() - data > 4000) break;
        vTaskDelay(pdMS_TO_TICKS(5));
        continue;
      }
      int k = st->read(blok, a < (int)sizeof(blok) ? a : (int)sizeof(blok));
      if (k <= 0) { vTaskDelay(pdMS_TO_TICKS(5)); continue; }
      data = millis();
      l.lees(blok, k);
    }
    if (!l.klaar) code = -4;
  }
  http.end();
  return code ? code : -1;
}
void spTeVaak(long wachtSec) {  // 429: zo lang wachten als Spotify zegt (hooguit een dag), minstens een minuut
  spStand = 4; spFout = 429;
  spRustig = millis() | 1;
  spVolgende = spRijVolgende = millis() + (uint32_t)(wachtSec <= 0 ? 600 : wachtSec < 60 ? 60 : wachtSec > 86400 ? 86400 : wachtSec) * 1000UL;
}
bool muziekSpeelt() {  // speelt er nu iets dat op het scherm mag? (kort na het einde van een nummer blijft het staan)
  if (!inst.muziekLijn || !muziekAan || !muziek.speelt || !muziek.titel[0]) return false;
  uint32_t oud = verstreken(millis(), muziekWanneer);
  return oud < 180000UL && (!muziek.duurMs || muziek.plekMs + oud < muziek.duurMs + 45000UL);
}
bool muziekPauze() {  // net op pauze gezet: het nummer blijft nog even staan (5.59)
  return inst.muziekLijn && muziekAan && !muziek.speelt && muziek.titel[0] && spPauze && verstreken(millis(), spPauze) < PAUZE_MS;
}
bool muziekToon() { return muziekSpeelt() || muziekPauze(); }
uint32_t muziekPlek() { return muziek.plekMs + (muziek.speelt ? verstreken(millis(), muziekWanneer) : 0); }

bool muziekMoet() { return inst.muziekLijn && muziekAan && spStand != 2 && isTijd(millis(), spVolgende); }
bool spZelfde(const char *a, const char *b) { return !strncmp(a, b, sizeof(RijNummer::titel) - 5); }  // de wachtrij heeft afgekapte titels
void haalMuziek() {  // in de feed-taak
  if (spNieuw) { spNieuw = false; spToken = ""; spRecht = 0; spStand = muziekAan ? 5 : 0; }
  if (!muziekMoet() || WiFi.status() != WL_CONNECTED) return;
  int mag = netMag();
  if (mag || !tijdGeldig()) { spFout = mag; spVolgende = millis() + 3000; return; }  // even geen plek (er laadt een telefoon): zo weer (5.57.1)
  rtcFeed = 13;
  uint32_t t0 = millis();
  spVolgende = t0 + 60000;
  if (!spToken.length() || (int32_t)(millis() - spTokenTot) >= 0) {
    if (!spVernieuw()) { spVolgende = millis() + (spStand == 4 ? spWachtFout() * 2 : 60000); return; }
    if (netMag()) { spVolgende = millis() + 3000; return; }
  }
  long wachtSec = 0;
  int code = spVraag("GET", "currently-playing?additional_types=track,episode", nullptr, wachtSec);
  spKeren++;
  spDuur = millis() - t0;
  static uint8_t geweigerd = 0;
  if (code == 401) {  // sleutel verlopen: straks een nieuwe; blijft hij weigeren, dan rustig aan
    spToken = "";
    if (++geweigerd > 2) { spStand = 4; spFout = 401; }
    spVolgende = millis() + (geweigerd > 2 ? 600000 : 1000);
    return;
  }
  geweigerd = 0;
  if (code == 403) { spStand = 3; spFout = 403; spVolgende = millis() + 600000; }  // geen Premium of niet bij User Management; over 10 minuten nog eens (5.57)
  else if (code == 429) { spTeVaak(wachtSec); return; }
  else if (code != 200 && code != 204) {  // een keer geen antwoord is nog geen storing
    spVolgende = millis() + spWachtFout();
    if (spMis > 1) { spStand = 4; spFout = code; }
    return;
  }
  else { spStand = 1; spFout = 0; spMis = 0; }
  Muziek &nieuw = spLezer.m;
  if (code != 200) nieuw = Muziek();
  if (nieuw.speelt) spLaatstGespeeld = millis();
  if (spStand == 1) spVolgende = millis() + spWacht(nieuw);
  xSemaphoreTake(slot, portMAX_DELAY);
  bool ander = strcmp(nieuw.titel, muziek.titel) || strcmp(nieuw.artiest, muziek.artiest);
  if (ander && nieuw.titel[0]) {
    muziekVersie++;
    if (muziekGroot) mzWeg = true;  // het scherm schuift de oude hoes zo weg
    // stond dit nummer vooraan in de wachtrij, dan schuift die een plek op; de verse wachtrij komt meteen daarna
    int weg = spRijN && spZelfde(spRij.lees(0).titel, nieuw.titel) ? 1 : spRijN;
    for (int i = weg; i < spRijN; i++) spRij.zet(i - weg, spRij.lees(i));
    spRijN = spRijN - weg;
    spRijVersie++;
    spRijVolgende = millis();
  } else if (!ander && nieuw.speelt && muziek.speelt) {  // zelfde nummer: een klein verschil in de tijd negeren, anders springt de teller heen en weer (5.57.1)
    uint32_t hier = muziekPlek();
    int32_t scheelt = (int32_t)(nieuw.plekMs - hier);
    if (scheelt > -1500 && scheelt < 1500) nieuw.plekMs = hier;
  }
  if (nieuw.speelt || !nieuw.titel[0]) spPauze = 0;
  else if (muziek.speelt) spPauze = millis() | 1;
  muziek = nieuw;
  muziekWanneer = millis();
  uint32_t wil = nieuw.titel[0] ? hoesNummer(nieuw.hoes) : hoesWil;
  if (wil != hoesWil) { hoesWil = wil; hoesPoging = 0; hoesFout = 0; hoesVolgende = millis(); }
  if (spSnel) {
    if (ander || isTijd(millis(), spSnel)) spSnel = 0;
    else if (spStand == 1) spVolgende = millis() + 1000;
  }
  xSemaphoreGive(slot);
  weekKijk(muziek);  // voor de muziekweek (5.61)
}

// ---------- pauze, verder, volgende en vorige (5.59). Heeft de toestemming "user-modify-playback-state" nodig.
void stuurMuziek() {  // in de feed-taak
  static uint8_t mis = 0;
  uint8_t wat = spDoe;
  if (!wat) return;
  if (WiFi.status() != WL_CONNECTED || netMag() || !tijdGeldig()) {  // even geen plek: 10 seconden lang blijven proberen
    if (++mis > 40) { mis = 0; spDoe = DOE_NIETS; spDoeUit = -2; }
    return;
  }
  mis = 0;
  rtcFeed = 17;
  spDoe = DOE_NIETS;
  static const char *const PAD[] = {"", "pause", "play", "next", "previous"};
  int code = -1;
  for (int keer = 0; keer < 2; keer++) {
    if ((!spToken.length() || (int32_t)(millis() - spTokenTot) >= 0) && (!spVernieuw() || netMag())) break;
    long wachtSec = 0;
    code = spVraag(wat <= DOE_SPEEL ? "PUT" : "POST", PAD[wat], nullptr, wachtSec);
    if (code == 429) spTeVaak(wachtSec);
    if (code != 401) break;
    spToken = "";
  }
  bool ok = code >= 200 && code < 300;
  if (ok) {
    xSemaphoreTake(slot, portMAX_DELAY);  // het scherm wacht niet op het volgende antwoord van Spotify
    if (wat == DOE_PAUZE && muziek.speelt) { muziek.plekMs = muziekPlek(); muziek.speelt = false; spPauze = millis() | 1; }
    if (wat == DOE_SPEEL && !muziek.speelt && muziek.titel[0]) { muziek.speelt = true; spPauze = 0; }
    muziekWanneer = millis();
    xSemaphoreGive(slot);
    spLaatstGespeeld = millis();
    if (wat >= DOE_VOLGENDE) spSnel = (millis() + 6000) | 1;
    spVolgende = millis() + (wat >= DOE_VOLGENDE ? 400 : 1500);
  }
  spDoeUit = ok ? 0 : code;
}

// ---------- de wachtrij (5.59). Heeft de toestemming "user-read-playback-state" nodig.
bool rijAan() { return rijStart && verstreken(millis(), rijStart) < (spRijN > MB_RIJ ? 20000UL : 12000UL); }
bool rijMoet() {
  return (spRecht & SP_RIJ) && inst.muziekLijn && spStand == 1 && spToken.length() && (muziekToon() || rijAan()) && isTijd(millis(), spRijVolgende);
}
int spRijTel = 0;  // zoveel nummers zijn er nu gelezen
static bool rijNummer(const Muziek &m) {
  int n = spRijTel;
  RijNummer r;
  memset(&r, 0, sizeof(r));
  MuziekLezer::zet(r.titel, sizeof(r.titel), m.titel);
  MuziekLezer::zet(r.artiest, sizeof(r.artiest), m.artiest);
  xSemaphoreTake(slot, portMAX_DELAY);
  RijNummer o = spRij.lees(n);
  if (n >= spRijN || memcmp(&o, &r, sizeof(r))) { spRij.zet(n, r); spRijVersie++; }
  xSemaphoreGive(slot);
  return ++spRijTel < RIJ_MAX;
}
void haalRij() {  // in de feed-taak
  if (!rijMoet() || WiFi.status() != WL_CONNECTED) return;
  if (netMag() || (int32_t)(millis() - spTokenTot) >= 0) { spRijVolgende = millis() + 3000; return; }
  rtcFeed = 18;
  spRij.begin();
  spRijTel = 0;
  long wachtSec = 0;
  int code = spVraag("GET", "queue", rijNummer, wachtSec);
  spRijFout = code == 200 ? 0 : code;
  if (code == 429) { spTeVaak(wachtSec); return; }
  if (code == 401) { spToken = ""; spVolgende = millis(); }
  if (code == 403) spRecht &= ~SP_RIJ;
  spRijVolgende = millis() + (code != 200 ? 15000 : spRustig ? 180000 : muziek.speelt ? 40000 : 120000);  // er kan iemand iets toevoegen
  if (code != 200) return;
  if (spRijN != spRijTel) { spRijN = spRijTel; spRijVersie++; }
  spRijWanneer = millis();
}

// ---------- albumhoes ophalen (5.57)
// Staat het nummer onder de klok, dan is alleen de kleur nodig (voor de balk): het plaatje zelf wordt dan niet bewaard (5.59).
bool hoesMoet() {
  bool beeld = inst.muziekStijl != MB_KLOK;
  return hoesWil && (hoesIs != hoesWil || (beeld && !hoesEcht)) && hoesPoging < 3 && muziekToon() && (beeld || !nachtRoodNu()) && isTijd(millis(), hoesVolgende);
}
int haalHoesNu(uint32_t *jpg, size_t plek, size_t &n) {  // 0 = gelukt
  WiFiClientSecure veilig;
  veilig.setHandshakeTimeout(15);
  veilig.useBuiltinCACertBundle();
  veilig.setTimeout(10);
  HTTPClient http;
  http.setTimeout(8000);
  http.useHTTP10(true);
  http.setUserAgent("Lichtkrant");
  dnsVoor(muziek.hoes);
  if (!http.begin(veilig, muziek.hoes)) return -1;
  int code = http.GET();
  if (code == 200) {
    WiFiClient *st = http.getStreamPtr();
    int moet = http.getSize();
    uint8_t blok[256];
    uint32_t t0 = millis(), data = t0;
    code = moet > (int)plek ? -4 : 0;
    while (!code && millis() - t0 < 10000 && (moet < 0 || (int)n < moet)) {
      int a = st->available();
      if (a <= 0) {
        if (!http.connected() || millis() - data > 4000) break;
        vTaskDelay(pdMS_TO_TICKS(5));
        continue;
      }
      int k = st->read(blok, a < (int)sizeof(blok) ? a : (int)sizeof(blok));
      if (k <= 0) { vTaskDelay(pdMS_TO_TICKS(5)); continue; }
      data = millis();
      if (n + k > plek) { code = -4; break; }
      for (int i = 0; i < k; i++) woordZet8(jpg, n + i, blok[i]);
      n += k;
    }
    if (!code && (n < 200 || (moet > 0 && (int)n < moet))) code = -4;
  } else if (!code) code = -1;
  http.end();
  return code;
}
void haalHoes() {  // in de feed-taak
  if (!hoesMoet() || WiFi.status() != WL_CONNECTED || !tijdGeldig()) return;
  rtcFeed = 16;
  hoesVolgende = millis() + 3000;
  int mag = netMag(47000);
  if (mag) { hoesFout = mag; return; }  // telt niet als poging
  hoesPoging++;
  const size_t PLEK = 8192;  // de kleine hoezen zijn 1 tot 4 kB
  uint32_t wil = hoesWil, *jpg = nullptr;
  bool beeld = inst.muziekStijl != MB_KLOK;
  size_t n = 0;
  int f = -5;
  if (hoesAdresGoed(muziek.hoes)) {
    if (beeld && !hoesBeeld) hoesBeeld = woordPak(64 * 64 * 2, false);
    jpg = !beeld || hoesBeeld ? woordPak(PLEK, false) : nullptr;
    f = jpg ? haalHoesNu(jpg, PLEK, n) : -2;
  } else hoesPoging = 3;
  for (uint32_t t1 = millis(); !f && mzWeg && millis() - t1 < 1200;) vTaskDelay(pdMS_TO_TICKS(20));  // de vorige schuift nog van het scherm
  mzWeg = false;
  // Een felle hoes (veel wit) gaf 's avonds net zoveel licht als een lamp: die wordt gedimd, na zonsondergang het meest (5.59)
  int top = 20 + (int)(30 * (zonFactor() - 0.3f) / 0.7f + 0.5f);
  xSemaphoreTake(slot, portMAX_DELAY);
  if (!f) {  // pas uitpakken als de verbinding weer dicht is: dan is er genoeg geheugen
    uint8_t rgb[3] = {200, 200, 200};
    hoesIs = 0;
    f = hoesOmzetten(jpg, n, beeld ? hoesBeeld : nullptr, top, rgb);
    if (!f) { hoesR = rgb[0]; hoesG = rgb[1]; hoesB = rgb[2]; hoesIs = wil; hoesEcht = beeld; hoesPoging = 0; }
  }
  hoesFout = f;
  hoesVolgende = millis() + (hoesPoging < 2 ? 3000 : 20000);
  xSemaphoreGive(slot);
  free(jpg);
}

void muziekRonde() {  // eerst wat er in de app gevraagd is, dan wat er speelt, de hoes en wat er hierna komt
  if (spDoe) stuurMuziek();
  if (spNieuw || muziekMoet()) haalMuziek();
  if (hoesMoet()) haalHoes();
  if (rijMoet()) haalRij();
}
// ---------- alles wat de feed-taak voor deze functies ophaalt; één keer per ronde
void extrasNet() {
  static uint32_t buiVolgende = 40000, codeVolgende = 60000;  // eerst rustig opstarten
  if (inst.buiAan && isTijd(millis(), buiVolgende)) {
    rtcFeed = 11;
    buiVolgende = millis() + (haalBuien() ? 5UL * 60 * 1000 : 2UL * 60 * 1000);
  }
  if (inst.codeAan && isTijd(millis(), codeVolgende)) {
    rtcFeed = 12;
    codeVolgende = millis() + (haalCodes() ? 15UL * 60 * 1000 : 3UL * 60 * 1000);
  }
  muziekRonde();
  extras2Net();  // nieuwskoppen (5.61)
}
void muziekTussendoor() {  // ook tussen de andere klussen van de feed-taak door: die duren samen soms tien seconden (5.57.1)
  if (millis() < 60000 || otaBezig) return;
  uint8_t was = rtcFeed;
  muziekRonde();
  rtcFeed = was;
}
// Wachten tot de volgende ronde van de feed-taak. Intussen kan er een nummer aflopen: dan meteen kijken wat er nu speelt.
void wachtRonde(uint32_t ms) {
  uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    uint32_t rest = ms - (millis() - t0);
    vTaskDelay(pdMS_TO_TICKS(rest > 250 ? 250 : rest + 1));
    if (!otaBezig && lusHartslag && verstreken(millis(), lusHartslag) > 120000) herstartMet("beeld vast");  // 5.55
    muziekTussendoor();
    if (!otaBezig) welkomTussendoor();  // is de telefoon van huis, dan vaker kijken (5.61)
    if (pushTest == 1 && !otaBezig) {  // testbericht uit de app (5.54)
      rtcFeed = 4;
      pushTest = stuurPush("Lichtkrant test", "Dit is een testbericht van je lichtkrant.", 3, "white_check_mark") == 200 ? 2 : 3;
      rtcFeed = 10;
    }
  }
}

// ===================================================================== grote kaart op het scherm (bui of weercode)
enum KaartSoort : uint8_t { KA_GEEN, KA_BUI, KA_CODE, KA_WELKOM, KA_WEEK };
uint8_t kaartNu = KA_GEEN;
uint8_t kaartWacht = 0;      // 1 = bui, 2 = weercode, 4 = welkom thuis, 8 = muziekweek: wacht tot het scherm vrij is
bool kaartTest = false, kaartPiep = false;
uint32_t kaartStart = 0, kaartDuur = 15000;
WeerCode kaartCode = {0, 0, 0, 0};
Buien kaartBui;
char kaartTitel[24] = "";
uint8_t kaartBalk[BUI_N];    // hoe hoog elke balk al getekend is
int kaartNuMin = 0;

int nuMinuut() { TijdNu t = tijdNu(); return t.ok ? t.uur * 60 + t.min : -1; }
void extraPiep() {
  if (!inst.buiPiep || !inst.geluid || isNacht() || niemandThuis() || speler.bezig()) return;
  speler.volume(tvAan && inst.tvZachter && inst.tvVolume < inst.volume ? inst.tvVolume : inst.volume);
  speler.speel("Weer:d=16,o=6,b=160:e,8p,b");
}
void startKaart(uint8_t s, uint32_t nu) {
  kaartNu = s;
  kaartStart = nu;
  kaartDuur = s == KA_CODE && kaartCode.kleur >= WC_ORANJE ? 20000 : s == KA_WELKOM ? 10000 : s == KA_WEEK ? 16000 : 15000;
  memset(kaartBalk, 0, sizeof(kaartBalk));
  schermOpnieuw = true;
  if (kaartPiep) extraPiep();
  kaartPiep = false;
}
void stopKaart() { kaartNu = KA_GEEN; kaartTest = false; schermOpnieuw = true; }

// Waarschuwingsdriehoek, 25 breed en 22 hoog
void tekenDriehoek(int16_t x, int16_t y, uint16_t k) {
  for (int16_t r = 0; r < 22; r++) {
    int16_t h = r * 12 / 21;
    scherm->fillRect(x + 12 - h, y + r, 2 * h + 1, 1, k);
  }
  scherm->fillRect(x + 11, y + 7, 3, 7, ZWART);
  scherm->fillRect(x + 11, y + 16, 3, 3, ZWART);
}
void tekenKaartCode(uint32_t nu, bool alles) {
  const WeerCode &c = kaartCode;
  uint16_t k = codeKleur(c.kleur);
  if (alles) {
    scherm->fillScreen(ZWART);
    tekenDriehoek(7, 6, k);
    tekst("CODE", 40, 6, 1, WIT);
    tekst(WC_KLEURNAAM[c.kleur], 40, 16, 2, k);
    inMidden(WC_GEVAAR[c.soort], 34, 2, WIT);
    char b[24], u[8];
    uint32_t nuT = (uint32_t)time(nullptr);
    bool later = c.van > nuT;
    uint32_t t = later ? c.van : c.tot;
    codeUur(t, u, sizeof(u));
    TijdNu tn = tijdNu();
    time_t tt = t;
    struct tm l;
    localtime_r(&tt, &l);
    bool vandaag = tn.ok && l.tm_mday == tn.dag;
    snprintf(b, sizeof(b), vandaag ? "%s %s" : "%s %s %s", later ? "VANAF" : "TOT", vandaag ? u : DAGEN[l.tm_wday], u);
    tekst(b, 5, 54, 1, k);
    tekst("KNMI", 100, 54, 1, rgb(120, 120, 120));
  }
  uint16_t r = c.kleur == WC_ROOD && ((nu / 350) & 1) ? ZWART : k;  // bij rood knippert de rand
  scherm->drawRect(0, 0, 128, 64, r);
  scherm->drawRect(1, 1, 126, 62, r);
}
// Buienkaart: titel, een grafiek van de komende twee uur (24 balkjes van 5 minuten) en de bron
void tekenKaartBui(uint32_t nu, bool alles) {
  const int16_t X0 = 4, YB = 44, HM = 29;
  if (alles) {
    memset(kaartBalk, 0, sizeof(kaartBalk));
    scherm->fillScreen(ZWART);
    inMidden(kaartTitel, 3, 1, WIT);
    for (int16_t x = X0; x < X0 + 120; x++) scherm->drawPixel(x, YB + 1, rgb(90, 90, 90));
    // streepjes op nu, 1 uur en 2 uur
    for (int i = 0; i < 3; i++) scherm->fillRect(i == 2 ? X0 + 119 : X0 + i * 60, YB + 2, 1, 2, rgb(90, 90, 90));
    tekst("NU", X0, YB + 5, 1, rgb(150, 150, 150));
    tekst("1 UUR", X0 + 46, YB + 5, 1, rgb(150, 150, 150));
    tekst("2 UUR", X0 + 91, YB + 5, 1, rgb(150, 150, 150));
    const char *bronT = "BUIENRADAR";
    tekst(bronT, 128 - 4 - tekstBreedte(bronT, 1), 57, 1, rgb(70, 70, 70));
    char t[8];
    int m = nuMinuut();
    if (m >= 0) { snprintf(t, sizeof(t), "%02d:%02d", m / 60, m % 60); tekst(t, X0, 57, 1, rgb(110, 110, 110)); }
  }
  // de balken groeien in een halve seconde, van links naar rechts
  for (int i = 0; i < kaartBui.n; i++) {
    int plek = buiOver(kaartBui, i, kaartNuMin) / 5;
    if (plek < 0 || plek > 23 || !kaartBui.v[i]) continue;
    // hoogte: 0,1 mm/u is een laag balkje, 30 mm/u en meer is vol (de schaal van Buienradar loopt gelijkmatig op)
    int h = kaartBui.v[i] < 60 ? 0 : (kaartBui.v[i] - 60) * HM / 96;
    if (h > HM) h = HM;
    int32_t dt = (int32_t)(nu - kaartStart) - plek * 25;
    int nuH = dt <= 0 ? 0 : dt >= 400 ? h : h * dt / 400;
    if (nuH <= kaartBalk[plek]) continue;
    uint8_t v = kaartBui.v[i];
    uint16_t k = v >= BUI_ZWAAR ? rgb(255, 40, 30) : v >= 125 ? rgb(255, 170, 0) : v >= BUI_MATIG ? rgb(30, 110, 255) : rgb(90, 190, 255);
    scherm->fillRect(X0 + plek * 5, YB - nuH + 1, 4, nuH - kaartBalk[plek], k);
    kaartBalk[plek] = nuH;
  }
}
void tekenKaart(uint32_t nu, bool alles) {
  switch (kaartNu) {
    case KA_CODE: tekenKaartCode(nu, alles); break;
    case KA_WELKOM: tekenKaartWelkom(nu, alles); break;
    case KA_WEEK: tekenKaartWeek(nu, alles); break;
    default: tekenKaartBui(nu, alles);
  }
}

// Elke ronde van loop(), binnen het slot. vrij = er staat nu niets belangrijkers op het scherm.
void rijOpruimen();
void extrasStap(uint32_t nu, bool vrij) {
  static uint32_t vorige = 0;
  rijOpruimen();
  if (kaartNu && nu - kaartStart >= kaartDuur) stopKaart();
  if (nu - vorige >= 1000) {
    vorige = nu;
    laadRea();
    int m = nuMinuut();
    if (buienVers() && m >= 0) {
      buiNu = buiStand(buien, m, buiMin, buiTop);
      // melden vanaf 1 vak (5 minuten) eerder dan ingesteld: "regen over 10 min" komt dan ook echt op tijd
      if (buiAlarm.stap(buiNu, buiMin, inst.buiVooraf, nu) && !isNacht()) kaartWacht |= 1;
      if ((kaartWacht & 1) && (buiNu != BUI_KOMT || buiMin > (inst.buiVooraf > 20 ? inst.buiVooraf + 10 : 30))) kaartWacht &= ~1;  // moest te lang wachten: niet meer zinvol
    } else { buiNu = BUI_DROOG; buiMin = -1; kaartWacht &= ~1; }
    if (codesOk) codeGemeld.opruimen(codes, nCodes);
    bool nieuw;
    if (codeKaart(nu, nieuw) >= 0) kaartWacht |= 2; else kaartWacht &= ~2;
    extras2Stap(nu);
  }
  if (!vrij || kaartNu || !kaartWacht) return;
  if (kaartWacht & 2) {
    kaartWacht &= ~2;
    bool nieuw;
    int c = codeKaart(nu, nieuw);
    if (c >= 0) {  // pas als gemeld onthouden nu hij echt op het scherm komt
      kaartCode = codes[c];
      codeGemeld.zet(kaartCode);
      codeHerhaal = nu;
      kaartPiep = nieuw;
      startKaart(KA_CODE, nu);
    }
  } else if (!(kaartWacht & 1)) extras2Kaart(nu);  // welkom thuis of de muziekweek (5.61)
  else {
    kaartWacht &= ~1;
    kaartBui = buien;
    kaartNuMin = nuMinuut();
    if (buiTekst(buiNu, buiMin, buiTop, buiKoud(), kaartTitel, sizeof(kaartTitel))) { kaartPiep = true; startKaart(KA_BUI, nu); }
  }
}

// ---------- regels onder de klok
// Dringend (bui op komst of weercode): komt om de 18 seconden een keer langs, tussen de gewone regels door. Zijn er meer (een bui en twee
// waarschuwingen), dan om de beurt. dringend = er is iets, ook als het nu niet aan de beurt is.
bool dringendeRegel(uint32_t wissel, char *b, size_t n, uint16_t &kleur, bool &dringend) {
  char bt[24];
  bool bui = buienVers() && (buiNu == BUI_NU || (buiNu == BUI_KOMT && buiMin <= 60)) && buiTekst(buiNu, buiMin, buiTop, buiKoud(), bt, sizeof(bt));
  uint32_t t = codesVers() ? (uint32_t)time(nullptr) : 0;
  int wie[WC_MAX], k = 0;
  if (t) for (int i = 0; i < nCodes; i++) if (wcTelt(codes[i], t, CODE_VOORUIT, inst.codeVanaf)) wie[k++] = i;
  dringend = bui || k > 0;
  if (!dringend || wissel % 3) return false;
  int beurt = (wissel / 3) % (k + (bui ? 1 : 0));
  if (beurt == k) {
    kopie(b, bt, n);
    kleur = rgb(70, 160, 255);
    return true;
  }
  const WeerCode &c = codes[wie[beurt]];
  if (c.van > t) {
    char u[8];
    codeUur(c.van, u, sizeof(u));
    snprintf(b, n, "CODE %s OM %s", WC_KLEURNAAM[c.kleur], u);
  } else snprintf(b, n, "CODE %s %s", WC_KLEURNAAM[c.kleur], WC_GEVAAR[c.soort]);
  kleur = codeKleur(c.kleur);
  return true;
}
bool reaRegel(char *b, size_t n) {
  if (!inst.reaAan) return false;
  int d = reaDagen();
  if (d < 1) return false;  // vandaag was er een: dan staat er niets
  snprintf(b, n, d < 100 ? "%dD ZONDER REANIMATIE" : "%dD GEEN REANIMATIE", d);
  return true;
}

// ---------- het nummer op het scherm (5.57, 5.59): plaat, hoes, om en om, of onder de klok; zie MuziekBeeld.h
MuziekBeeld<Scherm128> mzBeeld;
WachtrijBeeld<Scherm128> *rijBeeld = nullptr;  // 1,3 kB, alleen zolang de wachtrij op het scherm staat
char mzTitel[100] = "", mzArtiest[100] = "", mzKlok[6] = "";
char mzVolgT[64] = "", mzVolgA[48] = "", mzVolgR[124] = "";  // het volgende nummer; mzVolgR = "HIERNA: titel - artiest"
uint16_t mzVersie = 0, mzRijVersie = 0, mzVolgVersie = 0;
bool mzRood = false;          // het blok staat er in het rood van de nachtklok
bool mzNieuw = false;         // er is een ander nummer sinds het laatst getekende beeld
bool mzToon = false;          // het blok onder de klok hoort er te staan
bool mzStilte = false;        // en het stond daar op pauze
bool mzStaat = false;         // en het staat er ook echt
uint32_t *mzPlaat = nullptr;  // wat er van de draaiende plaat op het scherm staat (2 kB in het woordgeheugen)

uint8_t mzLetter(char c, uint8_t kolom) {  // kolom 0-4 van een letter uit het lettertype van het scherm
  static GFXcanvas1 vel(6, 8);
  static int in = -1;
  static uint8_t kol[5];
  if (!vel.getBuffer() || kolom > 4) return 0;
  if (in != c) {
    vel.fillScreen(0);
    vel.drawChar(0, 0, c, 1, 0, 1);
    for (int x = 0; x < 5; x++) { kol[x] = 0; for (int y = 0; y < 7; y++) if (vel.getPixel(x, y)) kol[x] |= 1 << y; }
    in = c;
  }
  return kol[kolom];
}
void mzTekst(char *doel, const char *bron, size_t n) {  // letters die het scherm kent, in hoofdletters
  schoonTekst(doel, bron, n);
  for (char *p = doel; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
}
void maakMuziekTekst() {
  if (mzVersie != muziekVersie) {
    mzVersie = muziekVersie;
    mzNieuw = true;
    mzOm = !mzOm;  // vanzelf afwisselen: per nummer om en om de plaat en de hoes
    mzTekst(mzTitel, muziek.titel, sizeof(mzTitel));
    mzTekst(mzArtiest, muziek.artiest, sizeof(mzArtiest));
    if (!mzTitel[0]) kopie(mzTitel, "ONBEKEND NUMMER", sizeof(mzTitel));
  }
  if (mzRijVersie != spRijVersie) {
    mzRijVersie = spRijVersie;
    char oud[sizeof(mzVolgR)];
    strcpy(oud, mzVolgR);
    mzVolgT[0] = mzVolgA[0] = mzVolgR[0] = 0;
    if (spRijN) {
      RijNummer r = spRij.lees(0);
      mzTekst(mzVolgT, r.titel, sizeof(mzVolgT));
      mzTekst(mzVolgA, r.artiest, sizeof(mzVolgA));
      if (mzVolgT[0]) snprintf(mzVolgR, sizeof(mzVolgR), mzVolgA[0] ? "HIERNA: %s - %s" : "HIERNA: %s", mzVolgT, mzVolgA);
    }
    if (strcmp(oud, mzVolgR)) mzVolgVersie++;  // alleen bij een ander nummer begint de regel weer vooraan
  }
}
MbStand muziekStand() {
  MbStand m = {mzTitel, mzArtiest, mzKlok, muziekPlek(), muziek.duurMs, hoesBeeld, hoesR, hoesG, hoesB};
  m.past = hoesWil && hoesIs == hoesWil && (hoesEcht || inst.muziekStijl == MB_KLOK);
  m.komt = !m.past && hoesWil && !hoesFout && hoesPoging < 3;
  m.pauze = !muziek.speelt;
  m.klokMee = inst.muziekKleur;
  m.metVolg = spRecht & SP_RIJ;
  m.volgT = mzVolgT;
  m.volgA = mzVolgA;
  m.volgR = mzVolgR[0] ? mzVolgR + 8 : mzVolgR;
  m.volgVersie = mzVolgVersie;
  return m;
}
// Hele scherm voor de muziek? Niet met de rode nachtklok en niet zonder verbinding: dan blijft de klok staan.
// De wachtrij mag altijd: daar is net om gevraagd.
bool muziekVol() { return !geenVerbindingScherm() && (rijAan() || (inst.muziekStijl != MB_KLOK && muziekToon() && !nachtRoodNu())); }

void tekenRij(uint32_t nu, bool alles) {  // de wachtrij: drie nummers per bladzijde, daarna gaat het scherm vanzelf terug
  static uint16_t versie = 0;
  static uint8_t blad = 0;
  if (!rijBeeld) { rijBeeld = new (std::nothrow) WachtrijBeeld<Scherm128>; alles = true; }
  if (!rijBeeld) { rijStart = 0; return; }
  uint8_t b = spRijN > MB_RIJ && verstreken(nu, rijStart) >= 10000 ? 1 : 0;
  if (!alles && versie == spRijVersie && blad == b) { rijBeeld->stap(scherm, mzLetter, nu); return; }
  versie = spRijVersie;
  blad = b;
  bool rood = nachtRoodNu();
  uint16_t r = rgb(170, 0, 0);
  int n = spRijN - b * MB_RIJ;
  if (n > MB_RIJ) n = MB_RIJ;
  for (int i = 0; i < n; i++) {
    RijNummer x = spRij.lees(b * MB_RIJ + i);
    mzTekst(rijBeeld->t[i], x.titel, sizeof(rijBeeld->t[i]));
    mzTekst(rijBeeld->a[i], x.artiest, sizeof(rijBeeld->a[i]));
  }
  scherm->fillScreen(ZWART);
  rijBeeld->begin(scherm, mzLetter, n, b * MB_RIJ + 1, mzKlok, rood ? r : rgb(30, 215, 96), rood ? r : rgb(30, 215, 96), rood ? r : WIT, rood ? r : rgb(160, 160, 160), nu);
  if (n <= 0) {
    bool laden = !spRijFout && (!spRijWanneer || verstreken(millis(), spRijWanneer) > verstreken(millis(), rijStart));
    inMidden(laden ? "EVEN LADEN..." : spRijFout ? "LUKT NU NIET" : "NIETS IN DE WACHTRIJ", 34, 1, rood ? r : WIT);
  }
  scherm->beeldKlaar();
}
void rijOpruimen() { if (!rijAan()) { rijStart = 0; if (rijBeeld) { delete rijBeeld; rijBeeld = nullptr; schermOpnieuw = true; } } }  // elke ronde

void tekenMuziek(uint32_t nu, bool alles) {
  static uint8_t stijl = 0;
  static int minuut = -1;
  TijdNu t = tijdNu();
  int m = t.ok ? t.uur * 60 + t.min : -2;
  if (m != minuut || alles) {
    minuut = m;
    if (t.ok) snprintf(mzKlok, sizeof(mzKlok), "%02d:%02d", t.uur % 24, t.min % 60); else kopie(mzKlok, "--:--", sizeof(mzKlok));
    mzBeeld.klok(mzKlok);
    if (rijBeeld) alles = true;
  }
  maakMuziekTekst();
  if (rijAan()) { tekenRij(nu, alles); return; }
  uint8_t wil = mzStijlNu();
  if (wil == MB_PLAAT && !mzPlaat) { mzPlaat = woordPak(64 * 64 / 2, false); mzBeeld.plaat.maat(mzPlaat); }
  if (alles) {
    scherm->fillScreen(ZWART);
    mzBeeld.begin(scherm, mzLetter, wil, muziekStand(), nu, true);
  } else if (mzNieuw || stijl != wil) mzBeeld.wissel(scherm, mzLetter, wil, muziekStand(), nu);
  else mzBeeld.stap(scherm, mzLetter, muziekStand(), nu);
  stijl = wil;
  mzNieuw = false;
  mzWeg = mzBeeld.weg();
}
// Beslist of het blok onder de klok er hoort te staan. true = de klok moet opnieuw getekend worden.
bool muziekBeurt() {
  bool toon = muziekToon(), stil = toon && !muziek.speelt;
  bool anders = toon != mzToon || stil != mzStilte || (toon && mzVersie != muziekVersie);
  mzToon = toon;
  mzStilte = stil;
  mzWeg = false;
  if (toon) maakMuziekTekst();
  return anders;
}
uint16_t mzBalkKleur(const MbStand &m) { return m.pauze ? rgb(136, 136, 136) : m.past ? rgb(m.r, m.g, m.b) : rgb(30, 215, 96); }
void muziekRustRegel(int16_t y, uint16_t kleur, bool rood, const char *dringend, uint16_t kDringend, bool strook) {  // vanuit tekenRust
  static char dr[24];  // de lopende regel leest deze tekst elke ronde opnieuw
  if (dringend) kopie(dr, dringend, sizeof(dr));
  neemVakOp(0, y - 1, 128, 65 - y);  // hier geen regen of sneeuw doorheen
  mzStaat = true;
  mzRood = rood;
  if (strook) return;  // alleen de klok rolt, dit blok staat er nog
  MbStand m = muziekStand();
  MuziekBeeld<Scherm128>::Kleuren k;
  if (rood) k = {kleur, kleur, kleur, kleur, rgb(40, 0, 0)};
  else k = {rgb(30, 215, 96), WIT, kleur, mzBalkKleur(m), rgb(72, 72, 72)};
  // op de regel van de artiest: iets dringends (bui, weercode), en anders om de beurt het volgende nummer; vlak voor het eind steeds (5.59)
  const char *in = dringend ? dr : m.metVolg && mzVolgR[0] && ((millis() / RUST_WISSEL_MS) % 3 == 2 || MuziekBeeld<Scherm128>::straks(m)) ? mzVolgR : nullptr;
  mzBeeld.beginBlok(scherm, mzLetter, m, y, k, in, dringend || rood ? kDringend : rgb(176, 176, 176), millis(), mzNieuw);
  mzNieuw = false;
}
void muziekRustStap(uint32_t nu) {  // elke ronde, als alleen de klok er staat
  scherm->tellen(false);
  MbStand m = muziekStand();
  if (!mzRood) mzBeeld.balkKleur(mzBalkKleur(m));
  mzBeeld.stapBlok(scherm, mzLetter, m, nu);
  scherm->tellen(true);
}

// ===================================================================== eigen pixelplaatjes (pagina /teken)
// Ze staan in een stuk flashgeheugen dat de lichtkrant nog niet gebruikte (de partitie "spiffs", 128 kB), dus ze kosten geen plek bij
// de instellingen en geen werkgeheugen. Elk plaatje is 4224 bytes: een kop van 128 (naam en 16 kleuren) en 128x64 puntjes van een halve byte.
#define TK_VAKKEN 9        // 0 = het laatst getoonde schetsje, 1-8 = bewaard
#define TK_FOTO TK_VAKKEN  // geen vak, maar de foto (5.61, zie Extras2.h)
#define TK_KOP 128
#define TK_PIX 4096
struct TekenKop { char magie[4]; char naam[24]; uint8_t palet[16][3]; uint32_t som; uint8_t vrij[48]; };
static_assert(sizeof(TekenKop) == TK_KOP, "kop van een plaatje moet 128 bytes zijn");
struct { bool actief; uint8_t vak; uint32_t start, duurMs; } tekening = {false, 0, 0, 0};
uint8_t *tkBuf = nullptr;
size_t tkBinnen = 0;
const char *tkFout = nullptr;

const esp_partition_t *tkDeel() {
  static const esp_partition_t *p = nullptr;
  if (!p) p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, nullptr);
  return p && p->size >= TK_VAKKEN * 8192UL ? p : nullptr;
}
bool tkLeesKop(int vak, TekenKop &k) {
  const esp_partition_t *p = tkDeel();
  if (!p || vak < 0 || vak >= TK_VAKKEN || esp_partition_read(p, vak * 8192UL, &k, sizeof(k)) != ESP_OK) return false;
  k.naam[sizeof(k.naam) - 1] = 0;
  return !memcmp(k.magie, "TK01", 4);
}
uint32_t tkSom(const uint8_t *d, size_t n, uint32_t h = 2166136261u) { while (n--) h = (h ^ *d++) * 16777619u; return h; }
bool tkBewaar(int vak, const uint8_t *d) {  // d = kop + puntjes
  const esp_partition_t *p = tkDeel();
  if (!p) return false;
  TekenKop k;
  memcpy(&k, d, sizeof(k));
  k.naam[sizeof(k.naam) - 1] = 0;
  // ook over naam en kleuren (5.54): anders denkt een telefoon na alleen een andere kleur dat hij de tekening al heeft
  k.som = tkSom((const uint8_t *)k.naam, sizeof(k.naam) + sizeof(k.palet), tkSom(d + TK_KOP, TK_PIX));
  // eerst de puntjes, dan pas de kop: valt de stroom weg, dan is het vak leeg in plaats van half
  return esp_partition_erase_range(p, vak * 8192UL, 8192) == ESP_OK && esp_partition_write(p, vak * 8192UL + 4096, d + TK_KOP, TK_PIX) == ESP_OK &&
         esp_partition_write(p, vak * 8192UL, &k, sizeof(k)) == ESP_OK;
}
void startTekening(int vak, long sec) {
  tekening.actief = true;
  tekening.vak = vak;
  tekening.start = millis();
  if (info == I_VERBONDEN) info = I_GEEN;
  tekening.duurMs = sec > 0 ? (sec > 86400 ? 86400 : sec) * 1000UL : 0;
  schermOpnieuw = true;
}
void tekenTekening(bool alles) {
  if (!alles) return;
  scherm->fillScreen(ZWART);
  if (tekening.vak == TK_FOTO) {
    if (!tekenFoto()) { tekening.actief = false; schermOpnieuw = true; }
    return;
  }
  TekenKop k;
  if (!tkLeesKop(tekening.vak, k)) { tekening.actief = false; schermOpnieuw = true; return; }
  uint16_t pal[16];
  for (int i = 0; i < 16; i++) pal[i] = rgb(k.palet[i][0], k.palet[i][1], k.palet[i][2]);
  uint8_t rij[64];
  for (int y = 0; y < 64; y++) {
    if (esp_partition_read(tkDeel(), tekening.vak * 8192UL + 4096 + y * 64, rij, 64) != ESP_OK) return;
    for (int x = 0; x < 128; x++) {
      uint16_t c = pal[(x & 1) ? rij[x / 2] & 15 : rij[x / 2] >> 4];
      if (c) scherm->drawPixel(x, y, c);
    }
  }
}
// Staan er een eigen bericht en een plaatje aan, dan wint het nieuwste
bool tekeningVoor() { return tekening.actief && (!bericht.actief || (int32_t)(tekening.start - bericht.start) >= 0); }

void tekenDeelIn() {  // POST /api/teken: het bestand komt in stukjes binnen
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    free(tkBuf);
    tkBuf = (uint8_t *)malloc(TK_KOP + TK_PIX);
    tkBinnen = 0;
    tkFout = tkBuf ? nullptr : "geen geheugen vrij";
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (tkFout) return;
    if (tkBinnen + u.currentSize > TK_KOP + TK_PIX) { tkFout = "bestand te groot"; return; }
    memcpy(tkBuf + tkBinnen, u.buf, u.currentSize);
    tkBinnen += u.currentSize;
  } else if (u.status == UPLOAD_FILE_ABORTED) { free(tkBuf); tkBuf = nullptr; tkBinnen = 0; tkFout = "afgebroken"; }
}
void apiTeken() {
  int vak = argGetal("i", 0, TK_VAKKEN - 1, 0);
  if (!tkFout && (!tkBuf || tkBinnen != TK_KOP + TK_PIX || memcmp(tkBuf, "TK01", 4))) tkFout = "geen goed plaatje";
  if (!tkFout && !tkDeel()) tkFout = "geen opslag voor plaatjes";
  if (!tkFout && !tkBewaar(vak, tkBuf)) tkFout = "opslaan mislukt";
  free(tkBuf);
  tkBuf = nullptr;
  tkBinnen = 0;
  if (tkFout) { stuurFout(tkFout); tkFout = nullptr; return; }
  if (argGetal("toon", 0, 1, 0)) startTekening(vak, argGetal("duur", 0, 86400, 600));
  else if (tekening.actief && tekening.vak == vak) schermOpnieuw = true;
  stuurOk();
}
void apiTekenHaal() {  // GET /api/teken?i=3: het plaatje terug naar de telefoon
  int vak = argGetal("i", 0, TK_VAKKEN - 1, 0);
  TekenKop k;
  if (!tkLeesKop(vak, k)) { stuurFout("leeg"); return; }
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(TK_KOP + TK_PIX);
  server.send(200, "application/octet-stream", "");
  uint8_t b[256];
  for (size_t p = 0; p < TK_KOP + TK_PIX;) {
    size_t n = p < TK_KOP ? TK_KOP - p : TK_KOP + TK_PIX - p;
    if (n > sizeof(b)) n = sizeof(b);
    if (p < TK_KOP) memcpy(b, (uint8_t *)&k + p, n);
    else if (esp_partition_read(tkDeel(), vak * 8192UL + 4096 + (p - TK_KOP), b, n) != ESP_OK) return;
    if (!stuurRuw(b, n)) return;
    p += n;
  }
}
void apiTekenLijst() {
  String o = "{\"vakken\":[";
  bool eerste = true;
  for (int i = 0; i < TK_VAKKEN; i++) {
    TekenKop k;
    if (!tkLeesKop(i, k)) continue;
    if (!eerste) o += ',';
    eerste = false;
    o += '{';
    jsGetal(o, "i", i, false);
    jsVeld(o, "n", k.naam, true);
    jsGetal(o, "s", (long)(k.som & 0x7FFFFFFF), true);
    o += '}';
  }
  o += ']';
  jsGetal(o, "nu", tekening.actief ? tekening.vak : -1, true);
  jsGetal(o, "kan", tkDeel() ? 1 : 0, true);
  jsGetal(o, "foto", fotoEr(nullptr) ? 1 : 0, true);  // er is een foto bewaard (5.61)
  o += '}';
  stuurJson(o);
}
void apiTekenToon() {
  int vak = argGetal("i", 0, TK_VAKKEN - 1, 0);
  TekenKop k;
  if (!tkLeesKop(vak, k)) { stuurFout("dit vak is leeg"); return; }
  startTekening(vak, argGetal("duur", 0, 86400, 600));
  stuurOk();
}
void apiTekenStop() { tekening.actief = false; schermOpnieuw = true; stuurOk(); }
void apiTekenWis() {
  int vak = argGetal("i", 0, TK_VAKKEN - 1, 0);
  if (tkDeel()) esp_partition_erase_range(tkDeel(), vak * 8192UL, 4096);
  if (tekening.actief && tekening.vak == vak) { tekening.actief = false; schermOpnieuw = true; }
  stuurOk();
}

// ===================================================================== Pong en Snake (pagina /spel)
#define SPEL_POORT 81
Spel *spel = nullptr;
WsServer<WiFiServer, WiFiClient> *spelWs = nullptr;
char spelIds[2][10];              // welke telefoon is speler 1 en 2 (de pagina stuurt een eigen naam, zo vindt hij na wegvallen zijn plek terug)
int8_t spelWie[WS_MAX];           // welke speler zit op deze verbinding (-1 = kijkt mee)
bool spelStil = false;            // even niet verder rekenen: iemand is weg of er staat een belangrijke melding
bool spelStop = false, spelGeluidAan = true;
uint32_t spelLeegSinds = 0, spelInvoerMs = 0, spelMistSinds = 0, spelMelding = 0xFFFFFFFF;

bool spelErnstig() { return heeftHuidig && huidig.rang <= 2; }  // A0/reanimatie, Lifeliner en GRIP gaan voor een spel; de rest niet
void spelStuur(int i) {
  char b[60];
  snprintf(b, sizeof(b), "s%d;%d;%d;%d;%d;%d;%d;%d;%d", i >= 0 && i < WS_MAX ? spelWie[i] : -1, (int)spel->fase, spel->punt[0], spel->punt[1], spel->score, spel->record,
           spel->nieuwRecord ? 1 : 0, spel->winnaar, spelStil ? 1 : 0);
  spelWs->stuur(i, b);
}
void spelIedereen() { for (int i = 0; i < WS_MAX; i++) if (spelWs->er(i)) spelStuur(i); }
bool spelErIs(int speler) { for (int i = 0; i < WS_MAX; i++) if (spelWs->er(i) && spelWie[i] == speler) return true; return false; }
bool spelCompleet() { return spelErIs(0) && (spel->spelers < 2 || spelErIs(1)); }
void spelRecordSleutel(char *k) { k[0] = 'r'; k[1] = '0' + spel->niveau; k[2] = spel->doorMuur ? 'm' : 'v'; k[3] = 0; }
void spelBericht(int i, const char *t) {  // van een telefoon (in loop)
  if (!spel) return;
  if (!t) { spelWie[i] = -1; return; }        // verbinding weg
  if (!t[0]) { spelWie[i] = -1; return; }     // net verbonden: eerst de naam afwachten
  uint32_t nu = millis();
  int wie = spelWie[i];
  switch (t[0]) {
    case 'i': {
      int p = -1;
      for (int s = 0; s < spel->spelers && p < 0; s++) if (!strncmp(spelIds[s], t + 1, sizeof(spelIds[s]) - 1)) p = s;
      for (int s = 0; s < spel->spelers && p < 0; s++) if (!spelIds[s][0] || !spelErIs(s)) p = s;  // vrije plek
      if (p >= 0) {
        kopie(spelIds[p], t + 1, sizeof(spelIds[p]));
        for (int j = 0; j < WS_MAX; j++) if (spelWie[j] == p) spelWie[j] = -1;  // oude verbinding van dezelfde telefoon
      }
      spelWie[i] = p;
      spelInvoerMs = nu;
      spelStuur(i);
      break;
    }
    case 'p': if (wie >= 0) { spel->batje(wie, atoi(t + 1)); spelInvoerMs = nu; } break;
    case 'r': if (wie == 0) { spel->richting(t[1]); spelInvoerMs = nu; } break;
    case 's': if (wie >= 0 && (spel->fase == SF_KLAAR || spel->fase == SF_WACHT) && spelCompleet()) { spel->start(nu); spelInvoerMs = nu; } break;
    case 'x': if (wie >= 0) spelStop = true; break;
    default: break;  // 'k' = teken van leven
  }
}
void stopSpel() {
  if (!spel) return;
  spelWs->iedereen("x");
  delete spelWs;
  spelWs = nullptr;
  delete spel;
  spel = nullptr;
  spelStop = false;
  schermOpnieuw = true;
}
bool startSpel(int soort, int spelers, int niveau, bool muur, bool geluid) {
  stopSpel();
  if (ramVrij() < 24000 || ramBlok() < 9000) return false;  // eerst kijken: ook "new (nothrow)" wacht anders en herstart
  spel = new (std::nothrow) Spel;
  spelWs = new (std::nothrow) WsServer<WiFiServer, WiFiClient>(SPEL_POORT);
  if (!spel || !spelWs) { delete spel; delete spelWs; spel = nullptr; spelWs = nullptr; return false; }
  spel->begin(soort, soort == SP_SNAKE ? 1 : spelers, niveau, muur, 0, esp_random());
  if (soort == SP_SNAKE) {
    char k[4];
    spelRecordSleutel(k);
    Preferences p;
    p.begin("spel", true);
    spel->record = p.getUShort(k, 0);
    p.end();
  }
  memset(spelIds, 0, sizeof(spelIds));
  for (int i = 0; i < WS_MAX; i++) spelWie[i] = -1;
  spelStil = spelStop = false;
  spelGeluidAan = geluid;
  spelLeegSinds = spelInvoerMs = millis();
  spelMistSinds = 0;
  spelMelding = heeftHuidig ? huidig.volgnr : 0xFFFFFFFF;
  spelWs->begin(spelBericht, millis());
  if (info == I_VERBONDEN) info = I_GEEN;  // net opgestart: meteen het spel laten zien
  schermOpnieuw = true;
  return true;
}
void spelLus() {  // elke ronde van loop(): berichten van de telefoons meteen verwerken
  if (!spel) return;
  uint32_t nu = millis();
  spelWs->stap(nu);
  if (spelWs->aantal()) spelLeegSinds = nu;
  bool weg = nu - spelLeegSinds > 60000;                                                     // al een minuut geen telefoon meer
  bool lang = nu - spelInvoerMs > (spel->fase == SF_KLAAR || spel->fase == SF_WACHT ? 120000UL : 180000UL);  // niemand doet iets
  if (spelStop || weg || lang) stopSpel();
}
void tekenSpel(uint32_t nu, bool alles) {
  // iedereen er? Dan beginnen of verder; anders wachten, en na een halve minuut terug naar het beginscherm
  bool er = spelCompleet();
  if (!er) {
    if (!spelMistSinds) spelMistSinds = nu ? nu : 1;
    if (!spelStil && nu - spelMistSinds > 300) { spelStil = true; spelIedereen(); }
    if (spel->fase != SF_WACHT && nu - spelMistSinds > 30000) { spel->wacht(); spelStil = false; }
  } else {
    spelMistSinds = 0;
    if (spelStil) { spelStil = false; spel->hervat(nu); alles = true; spelIedereen(); }
    else if (alles && spel->fase != SF_WACHT) spel->hervat(nu);  // terug van een belangrijke melding: opnieuw aftellen
    if (spel->fase == SF_WACHT) spel->start(nu);
  }
  if (!spelStil || alles || spel->fase == SF_WACHT) spel->stap(scherm, nu, alles);
  if (spel->veranderd) {
    spel->veranderd = false;
    spelIedereen();
    if (spel->soort == SP_SNAKE && spel->fase == SF_AF && spel->nieuwRecord) {
      char k[4];
      spelRecordSleutel(k);
      Preferences p;
      p.begin("spel", false);
      p.putUShort(k, spel->record);
      p.end();
    }
  }
  if (spel->geluid) {
    static const char *const TOON[6] = {"", "T:d=32,o=6,b=200:c", "P:d=16,o=5,b=180:g", "H:d=32,o=6,b=200:e,a", "A:d=8,o=5,b=180:g,e,c", "W:d=16,o=6,b=180:c,e,g,8c7"};
    if (spelGeluidAan && inst.geluid && !isNacht() && spel->geluid < 6) { speler.volume(inst.volume); speler.speel(TOON[spel->geluid]); }
    spel->geluid = SG_NIETS;
  }
}
// Een melding tijdens een spel: de spelers zien op hun telefoon wat er is (1 = hij staat nu op de lichtkrant, het spel wacht). Binnen het slot aanroepen.
void spelMeld() {
  if (!spel || !heeftHuidig || huidig.volgnr == spelMelding) return;
  spelMelding = huidig.volgnr;
  char b[90];
  snprintf(b, sizeof(b), "m%d%s %s %s", spelErnstig() ? 1 : 0, DIENST_KORT[huidig.dienst], huidig.prio, huidig.plaats);
  spelWs->iedereen(b);
}
void apiSpelStatus() {
  String o = "{";
  jsGetal(o, "aan", spel ? 1 : 0, false);
  if (spel) {
    jsGetal(o, "soort", spel->soort, true);
    jsGetal(o, "spelers", spel->spelers, true);
    jsGetal(o, "er", spelWs->aantal(), true);
  }
  jsVeld(o, "ip", WiFi.localIP().toString().c_str(), true);
  jsGetal(o, "poort", SPEL_POORT, true);
  o += '}';
  stuurJson(o);
}
void apiSpelStart() {
  if (WiFi.status() != WL_CONNECTED) { stuurFout("de lichtkrant heeft geen wifi"); return; }
  if (!startSpel(argGetal("soort", 0, 1, 0), argGetal("spelers", 1, 2, 1), argGetal("niveau", 0, 2, 1), argGetal("muur", 0, 1, 0), argGetal("geluid", 0, 1, 1))) {
    stuurFout("geen geheugen vrij");
    return;
  }
  apiSpelStatus();
}
void apiSpelStop() { spelStop = true; stuurOk(); }

// ===================================================================== web-API van de rest
void paginaExtra() {  // /spel, /teken en /foto: dezelfde pagina, die kijkt zelf welk adres je opende
  if (server.header("If-None-Match") == EXTRA_ETAG) {
    server.sendHeader("ETag", EXTRA_ETAG);
    server.sendHeader("Cache-Control", "max-age=300");
    server.send(304);
    return;
  }
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("ETag", EXTRA_ETAG);
  server.sendHeader("Cache-Control", "max-age=300");
  stuurPagina((const uint8_t *)EXTRA_GZ, EXTRA_GZ_LEN);
}
void apiBuiTest() {  // voorbeeld van een bui, om te zien hoe het eruitziet
  static const uint8_t V[BUI_N] = {0, 0, 0, 92, 108, 122, 134, 146, 139, 126, 117, 104, 90, 0, 0, 0, 0, 84, 96, 101, 88, 0, 0, 0};
  int m = nuMinuut();
  if (m < 0) m = 720;
  xSemaphoreTake(slot, portMAX_DELAY);
  kaartBui.n = BUI_N;
  kaartBui.t0 = m;
  memcpy(kaartBui.v, V, BUI_N);
  kaartNuMin = m;
  strcpy(kaartTitel, "REGEN OVER 15 MIN");
  kaartTest = kaartPiep = true;
  startKaart(KA_BUI, millis());
  xSemaphoreGive(slot);
  stuurOk();
}
void apiCodeTest() {
  uint32_t nu = tijdGeldig() ? (uint32_t)time(nullptr) : 1798000000u;
  xSemaphoreTake(slot, portMAX_DELAY);
  kaartCode = {(uint8_t)argGetal("k", 1, 3, 2), (uint8_t)argGetal("s", 1, 11, WG_WIND), nu - 60, nu + 6 * 3600};
  kaartTest = kaartPiep = true;
  startKaart(KA_CODE, millis());
  xSemaphoreGive(slot);
  stuurOk();
}
void apiRea() {  // de teller goedzetten: dagen = hoeveel dagen geleden was de laatste
  if (!server.hasArg("dagen")) { stuurFout("geen aantal"); return; }
  long d = server.arg("dagen").toInt();
  if (d < 0 || d > 3650) { stuurFout("kies 0 tot 3650 dagen"); return; }
  xSemaphoreTake(slot, portMAX_DELAY);
  bool ok = rea.klaar && tijdGeldig();
  if (ok) {
    time_t t = time(nullptr);
    struct tm l;
    localtime_r(&t, &l);
    l.tm_hour = 12;
    l.tm_mday -= d;
    l.tm_isdst = -1;
    mktime(&l);
    rea.laatst = (l.tm_year + 1900) * 10000L + (l.tm_mon + 1) * 100 + l.tm_mday;
    bewaarRea();
  }
  schermOpnieuw = true;
  xSemaphoreGive(slot);
  if (ok) stuurOk(); else stuurFout("de lichtkrant weet nog niet hoe laat het is");
}
// Koppelen: ci = Client ID van je eigen Spotify-app, rt = de sleutel die de koppelpagina op GitHub Pages teruggeeft. Alleen thuis te gebruiken.
void apiSpotify() {
  String ci = server.arg("ci"), rt = server.arg("rt");
  bool ok = ci.length() == 32 && rt.length() >= 20 && rt.length() < 1000;
  for (size_t i = 0; i < ci.length() && ok; i++) ok = isalnum((unsigned char)ci[i]);
  for (size_t i = 0; i < rt.length() && ok; i++) ok = isalnum((unsigned char)rt[i]) || rt[i] == '-' || rt[i] == '_' || rt[i] == '.' || rt[i] == '~';
  if (!ok) { stuurFout("de gegevens van Spotify kloppen niet"); return; }
  Preferences p;
  p.begin("spot", false);
  ok = p.putString("ci", ci) && p.putString("rt", rt);
  p.end();
  if (!ok) { stuurFout("opslaan mislukt: het geheugen van de lichtkrant is vol"); return; }
  muziekAan = true;
  spStand = 5;
  spFout = 0;
  spVolgende = millis();
  spNieuw = true;
  if (!inst.muziekLijn) { inst.muziekLijn = true; bewaarInstellingen(); }
  stuurOk();
}
void apiSpotifyLos() {
  Preferences p;
  p.begin("spot", false);
  p.clear();
  p.end();
  muziekAan = false;
  spStand = 0;
  spNieuw = true;
  xSemaphoreTake(slot, portMAX_DELAY);
  muziek.speelt = false;
  spPauze = 0;
  spRecht = spRijN = 0;
  spRijVersie++;
  xSemaphoreGive(slot);
  schermOpnieuw = true;
  stuurOk();
}
// Bediening (5.59): d = pauze, speel, volgende, vorige, rij (de wachtrij op het scherm) of rijuit. De app leest in /api/status (dc) of het lukte.
void apiSpotifyDoe() {
  String d = server.arg("d");
  static const char *const WAT[] = {"", "pauze", "speel", "volgende", "vorige"};
  if (d == "rijuit") { rijStart = 0; schermOpnieuw = true; stuurOk(); return; }
  if (!muziekAan) { stuurFout("Spotify is nog niet gekoppeld"); return; }
  if (spStand == 5) { stuurFout("even wachten: de lichtkrant maakt net verbinding met Spotify"); return; }
  int i = 1;
  while (i <= DOE_VORIGE && d != WAT[i]) i++;
  if (d != "rij" && i > DOE_VORIGE) { stuurFout("die opdracht ken ik niet"); return; }
  if (!(spRecht & (d == "rij" ? SP_RIJ : SP_DOE))) { stuurFout("koppel Spotify opnieuw: daar is een extra toestemming voor nodig"); return; }
  if (d == "rij") {
    rijStart = millis() | 1;
    spRijVolgende = millis();
    schermOpnieuw = true;
  } else { spDoeUit = 1; spDoe = i; }
  stuurOk();
}
void apiSpotifyRij() {  // de nummers die hierna komen
  String o = "{\"ok\":1,\"r\":[";
  xSemaphoreTake(slot, portMAX_DELAY);
  for (int i = 0; i < spRijN; i++) {
    RijNummer r = spRij.lees(i);
    o += i ? ",{" : "{";
    jsVeld(o, "t", r.titel, false);
    jsVeld(o, "a", r.artiest, true);
    o += '}';
  }
  xSemaphoreGive(slot);
  o += ']';
  if (spRecht != (SP_RIJ | SP_DOE)) {  // nog een keer koppelen kan dan zonder de Client ID opnieuw in te vullen (die is niet geheim)
    Preferences p;
    p.begin("spot", true);
    jsVeld(o, "ci", p.getString("ci", "").c_str(), true);
    p.end();
  }
  o += '}';
  stuurJson(o);
}
// Stukje voor /api/status
void extrasStatus(String &o) {
  xSemaphoreTake(slot, portMAX_DELAY);
  o += ",\"bui\":{";
  jsGetal(o, "f", buienFout, false);
  jsGetal(o, "g", buienOk ? (long)((millis() - buienWanneer) / 1000) : -1, true);
  jsGetal(o, "s", buiNu, true);
  jsGetal(o, "m", buiMin, true);
  o += "},\"code\":{";
  jsGetal(o, "f", codesFout, false);
  jsGetal(o, "g", codesOk ? (long)((millis() - codesWanneer) / 1000) : -1, true);
  o += ",\"l\":[";
  for (int i = 0; i < nCodes; i++) {
    if (i) o += ',';
    o += '{';
    jsGetal(o, "k", codes[i].kleur, false);
    jsVeld(o, "s", WC_GEVAAR[codes[i].soort], true);
    jsGetal(o, "v", codes[i].van, true);
    jsGetal(o, "t", codes[i].tot, true);
    o += '}';
  }
  o += "]},\"rea\":{";
  jsGetal(o, "d", reaDagen(), false);
  jsGetal(o, "l", rea.laatst, true);
  jsGetal(o, "s", rea.sinds, true);
  jsGetal(o, "r", rea.record, true);
  o += "},\"muz\":{";
  jsGetal(o, "st", spStand, false);
  jsGetal(o, "f", spFout, true);
  jsGetal(o, "p", muziekSpeelt() ? 1 : 0, true);
  jsVeld(o, "ti", muziek.titel, true);
  jsVeld(o, "ar", muziek.artiest, true);
  jsGetal(o, "h", hoesIs && hoesIs == hoesWil ? 1 : 0, true);  // albumhoes (5.57)
  jsGetal(o, "hf", hoesFout, true);
  jsGetal(o, "n", spKeren, true);      // zo vaak gevraagd, de laatste keer duurde d ms, en hv keer ging het verbinden snel (5.57.1)
  jsGetal(o, "d", spDuur, true);
  jsGetal(o, "hv", tlsHervat, true);
  jsGetal(o, "pz", muziekPauze() ? 1 : 0, true);   // op pauze (5.59)
  jsGetal(o, "rc", spRecht, true);                 // toestemmingen: 1 = wachtrij, 2 = bedienen
  jsGetal(o, "dc", spDoeUit, true);                // laatste opdracht: 0 gelukt, 1 bezig, anders de fout
  jsGetal(o, "rn", spRijN, true);                  // nummers in de wachtrij (hooguit 6), rf = fout bij het ophalen
  jsGetal(o, "rf", spRijFout, true);
  jsGetal(o, "ro", rijAan() ? 1 : 0, true);        // de wachtrij staat op het scherm
  o += '}';
  xSemaphoreGive(slot);
  jsGetal(o, "spel", spel ? 1 : 0, true);
  jsGetal(o, "teken", tekening.actief ? tekening.vak : -1, true);  // 9 = de foto
  extras2Status(o);
}
const Route ROUTES2[] = {
  {"/spel", HTTP_GET, paginaExtra, nullptr},
  {"/teken", HTTP_GET, paginaExtra, nullptr},
  {"/api/spel", HTTP_GET, apiSpelStatus, nullptr},
  {"/api/spel/start", HTTP_POST, apiSpelStart, nullptr},
  {"/api/spel/stop", HTTP_POST, apiSpelStop, nullptr},
  {"/api/teken", HTTP_GET, apiTekenHaal, nullptr},
  {"/api/teken", HTTP_POST, apiTeken, tekenDeelIn},
  {"/api/teken/lijst", HTTP_GET, apiTekenLijst, nullptr},
  {"/api/teken/toon", HTTP_POST, apiTekenToon, nullptr},
  {"/api/teken/stop", HTTP_POST, apiTekenStop, nullptr},
  {"/api/teken/wis", HTTP_POST, apiTekenWis, nullptr},
  {"/api/bui/test", HTTP_POST, apiBuiTest, nullptr},
  {"/api/code/test", HTTP_POST, apiCodeTest, nullptr},
  {"/api/rea", HTTP_POST, apiRea, nullptr},
  {"/api/spotify", HTTP_POST, apiSpotify, nullptr},
  {"/api/spotify/los", HTTP_POST, apiSpotifyLos, nullptr},
  {"/api/spotify/doe", HTTP_POST, apiSpotifyDoe, nullptr},
  {"/api/spotify/rij", HTTP_GET, apiSpotifyRij, nullptr},
};
void extrasRoutes() {
  zetRoutes(server, ROUTES2);
  extras2Routes();
}
