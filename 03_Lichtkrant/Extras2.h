// Extras2.h - de vijf functies van versie 5.61: foto op het scherm, welkom thuis, de klok in de kleur van de muziek, jouw muziekweek
// en nieuwskoppen. Het rekenwerk staat in Nieuws.h, MuziekWeek.h, Thuis.h en KlokKleur.h (los te testen); hier staat wat de
// lichtkrant ermee doet. Hoort bij 03_Lichtkrant.ino en wordt daar na Extras.h ingevoegd.
//
// De foto en de muziekweek staan in de rest van het stuk flash dat de tekeningen al gebruikten (de partitie "spiffs", 128 kB):
// 0-72 kB tekeningen, 72-76 kB kop van de foto, 76-92 kB de foto, 92-128 kB de muziekweek. Ze kosten dus bijna geen werkgeheugen.
#pragma once

#define FO_KOP (TK_VAKKEN * 8192UL)
#define FO_PIX (FO_KOP + 4096)
#define FO_LANG (128UL * 64 * 2)  // twee bytes per puntje (RGB565, laagste byte eerst)
#define MW_PLEK (FO_PIX + FO_LANG)
struct FotoKop { char magie[4]; uint32_t som; };

// ===================================================================== foto op het scherm (pagina /foto)
size_t foBinnen = 0;
uint32_t foSom = 0;
const char *foFout = nullptr;

const esp_partition_t *foDeel() {
  const esp_partition_t *p = tkDeel();
  return p && p->size >= MW_PLEK + MW_SECTOREN * 4096UL ? p : nullptr;
}
bool fotoEr(uint32_t *som) {
  FotoKop k;
  const esp_partition_t *p = foDeel();
  if (!p || esp_partition_read(p, FO_KOP, &k, sizeof(k)) != ESP_OK || memcmp(k.magie, "FO01", 4)) return false;
  if (som) *som = k.som;
  return true;
}
bool tekenFoto() {
  if (!fotoEr(nullptr)) return false;
  uint16_t rij[128];
  for (int y = 0; y < 64; y++) {
    if (esp_partition_read(foDeel(), FO_PIX + y * sizeof(rij), rij, sizeof(rij)) != ESP_OK) return false;
    for (int x = 0; x < 128; x++) if (rij[x]) scherm->drawPixel(x, y, rij[x]);
  }
  return true;
}
// POST /api/foto: de telefoon heeft de foto al op maat gemaakt (128x64). De stukjes gaan meteen naar het flashgeheugen, dus er is geen
// 16 kB werkgeheugen voor nodig. De kop komt als laatste: gaat het onderweg mis, dan is er geen foto in plaats van een halve.
void fotoDeelIn() {
  HTTPUpload &u = server.upload();
  const esp_partition_t *p = foDeel();
  if (u.status == UPLOAD_FILE_START) {
    foBinnen = 0;
    foSom = 2166136261u;
    foFout = !p ? "geen opslag voor een foto" : esp_partition_erase_range(p, FO_KOP, 4096) != ESP_OK ? "opslaan mislukt" : nullptr;
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (foFout) return;
    size_t n = u.currentSize;
    if (foBinnen + n > FO_LANG) { foFout = "bestand te groot"; return; }
    for (size_t s = (foBinnen + 4095) / 4096; s * 4096 < foBinnen + n; s++)  // elke sector wissen vlak voor hij aan de beurt is
      if (esp_partition_erase_range(p, FO_PIX + s * 4096, 4096) != ESP_OK) { foFout = "opslaan mislukt"; return; }
    if (n && esp_partition_write(p, FO_PIX + foBinnen, u.buf, n) != ESP_OK) { foFout = "opslaan mislukt"; return; }
    foSom = tkSom(u.buf, n, foSom);
    foBinnen += n;
  } else if (u.status == UPLOAD_FILE_ABORTED) foFout = "afgebroken";
}
void apiFoto() {
  if (!foFout && foBinnen != FO_LANG) foFout = "geen goede foto";
  if (!foFout) {
    FotoKop k = {{'F', 'O', '0', '1'}, foSom};
    if (esp_partition_write(foDeel(), FO_KOP, &k, sizeof(k)) != ESP_OK) foFout = "opslaan mislukt";
  }
  foBinnen = 0;
  if (foFout) { stuurFout(foFout); foFout = nullptr; return; }
  if (argGetal("toon", 0, 1, 1)) startTekening(TK_FOTO, argGetal("duur", 0, 86400, 60));
  stuurOk();
}
void apiFotoHaal() {  // GET /api/foto: de bewaarde foto terug naar de telefoon
  if (!fotoEr(nullptr)) { stuurFout("er is nog geen foto"); return; }
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(FO_LANG);
  server.send(200, "application/octet-stream", "");
  uint8_t b[256];
  for (size_t p = 0; p < FO_LANG; p += sizeof(b))
    if (esp_partition_read(foDeel(), FO_PIX + p, b, sizeof(b)) != ESP_OK || !stuurRuw(b, sizeof(b))) return;
}
void apiFotoToon() {
  if (!fotoEr(nullptr)) { stuurFout("er is nog geen foto"); return; }
  startTekening(TK_FOTO, argGetal("duur", 0, 86400, 60));
  stuurOk();
}
void apiFotoWis() {
  if (foDeel()) esp_partition_erase_range(foDeel(), FO_KOP, 4096);
  if (tekening.actief && tekening.vak == TK_FOTO) { tekening.actief = false; schermOpnieuw = true; }
  stuurOk();
}

// ===================================================================== tekst zo groot mogelijk in een vak (naam, artiest, titel)
// Verdeelt t over hooguit max regels van 'breed' tekens, zonder woorden te breken. Geeft het aantal regels, of 0 als het niet past.
int verdeelTekst(const char *t, int breed, int max, char regel[][22]) {
  int n = 0;
  while (*t) {
    while (*t == ' ') t++;
    if (!*t) break;
    if (n >= max) return 0;
    int l = strlen(t);
    if (l > breed) {
      l = breed;
      if (t[l] != ' ') { while (l && t[l - 1] != ' ') l--; if (!l) return 0; }
      while (l && t[l - 1] == ' ') l--;
    }
    memcpy(regel[n], t, l);
    regel[n++][l] = 0;
    t += l;
  }
  return n;
}
void vakTekst(const char *t, int16_t y, int16_t hoog, uint8_t maxSz, uint16_t kleur) {  // in het midden van de rijen y tot y+hoog
  char r[4][22];
  uint8_t sz = maxSz;
  int n = 0;
  for (; sz; sz--) {
    int max = min(4, (hoog + sz) / (8 * sz));
    n = verdeelTekst(t, sz == 3 ? 7 : sz == 2 ? 10 : 21, max, r);
    if (n) break;
  }
  if (!sz) {  // één heel lang woord: afkappen
    sz = n = 1;
    kopie(r[0], t, sizeof(r[0]));
  }
  y += (hoog - (n * 8 * sz - sz)) / 2;
  for (int i = 0; i < n; i++, y += 8 * sz) inMidden(r[i], y, sz, kleur);
}
void hoofdletters(char *t) { for (; *t; t++) if (*t >= 'a' && *t <= 'z') *t -= 32; }

// ===================================================================== welkom thuis
// De telefoon wordt toch al elke minuut gezocht op de wifi (slimme stilte). Was hij minstens 20 minuten weg, dan volgt een groet.
ThuisWacht thuisWacht;
volatile bool welkomVraag = false;   // van de feed-taak naar het scherm
uint32_t welkomSinds = 0;

void welkomKijk(bool er) {  // in de feed-taak, na elke controle van de telefoon
  if (thuisWacht.kijk(er, millis(), isNacht()) && inst.welkomAan) welkomVraag = true;
}
void welkomTussendoor() {  // is de telefoon weg, dan elke 15 seconden kijken in plaats van elke minuut: dan komt de groet op tijd
  static uint32_t volgende = 0;
  if (!inst.welkomAan || !inst.telIp[0] || (diagBits & 2) || WiFi.status() != WL_CONNECTED) return;
  if (!thuisWacht.weg(millis()) || !isTijd(millis(), volgende)) return;
  uint8_t was = rtcFeed;
  rtcFeed = 14;
  bool er = poortOpen(inst.telIp, 62078, 1000);
  if (er) thuisLaatst = millis();
  welkomKijk(er);
  volgende = millis() + 15000;
  rtcFeed = was;
}
void tekenHuis(int16_t x, int16_t y, bool licht) {  // 25 breed, 23 hoog
  const uint16_t DAK = rgb(220, 60, 40), MUUR = rgb(150, 120, 90), RAAM = licht ? rgb(255, 210, 90) : rgb(25, 25, 45), DEUR = rgb(110, 55, 20);
  scherm->fillRect(x + 18, y + 1, 3, 6, rgb(130, 60, 45));  // schoorsteen
  for (int16_t r = 0; r < 11; r++) scherm->fillRect(x + 12 - (r * 12 + 5) / 10, y + r, 2 * ((r * 12 + 5) / 10) + 1, 1, DAK);
  scherm->fillRect(x + 3, y + 11, 19, 12, MUUR);
  scherm->fillRect(x + 5, y + 13, 5, 5, RAAM);
  scherm->fillRect(x + 15, y + 13, 5, 5, RAAM);
  scherm->fillRect(x + 11, y + 15, 3, 8, DEUR);
}
const char *welkomWie() { return inst.welkomNaam[0] ? inst.welkomNaam : strcmp(inst.vjNaam, "JARIG") ? inst.vjNaam : ""; }  // anders de naam van de verjaardag
void tekenKaartWelkom(uint32_t nu, bool alles) {
  static bool licht = false;
  bool aan = nu - kaartStart >= 700;
  if (alles) {
    scherm->fillScreen(ZWART);
    char naam[24];
    schoonTekst(naam, welkomWie(), sizeof(naam));
    hoofdletters(naam);
    int16_t y = naam[0] ? 4 : 15;
    tekenHuis(8, y + 4, licht = aan);
    tekst("WELKOM", 44, y, 2, WIT);
    tekst("THUIS", 44, y + 18, 2, WIT);
    if (naam[0]) vakTekst(naam, 40, 24, 3, rgb(255, 190, 60));
  } else if (aan != licht) {
    licht = aan;
    tekenHuis(8, (welkomWie()[0] ? 4 : 15) + 4, licht);
  }
}

// ===================================================================== jouw muziekweek
struct WeekFlits {  // het stuk flash waar de telling in staat
  bool lees(size_t p, void *d, size_t n) { return foDeel() && esp_partition_read(foDeel(), MW_PLEK + p, d, n) == ESP_OK; }
  bool zet(size_t p, const void *b, size_t n) { return foDeel() && esp_partition_write(foDeel(), MW_PLEK + p, b, n) == ESP_OK; }
  bool wis(int s) {
    vTaskDelay(1);
    return foDeel() && esp_partition_erase_range(foDeel(), MW_PLEK + s * 4096UL, 4096) == ESP_OK;
  }
} weekFlits;
MuziekWeek<WeekFlits> muziekWeek(weekFlits);
struct WeekWerk {  // werkruimte in het woordgeheugen
  uint32_t *p;
  void zet(int i, uint32_t v) { ((volatile uint32_t *)p)[i] = v; }
  uint32_t lees(int i) const { return ((volatile uint32_t *)p)[i]; }
};
WeekTop weekTop;             // wat er op de kaart staat
uint32_t weekVraagTot = 0;   // zo lang mag de kaart nog wachten tot het scherm vrij is

long weekMaandag() {  // de maandag van deze week als 20261221; 0 = de klok staat nog niet goed
  if (!tijdGeldig()) return 0;
  time_t t = time(nullptr);
  struct tm l;
  localtime_r(&t, &l);
  l.tm_hour = 12;
  l.tm_mday -= (l.tm_wday + 6) % 7;
  l.tm_isdst = -1;
  mktime(&l);
  return (l.tm_year + 1900) * 10000L + (l.tm_mon + 1) * 100 + l.tm_mday;
}
void weekKijk(const Muziek &m) {  // in de feed-taak, na elk antwoord van Spotify
  if (inst.weekAan) muziekWeek.kijk(m, weekMaandag(), millis());
}
bool weekLees(WeekTop &t) {
  WeekWerk w = {woordPak(MW_RIJEN * 4, false)};
  if (!w.p) return false;
  bool ok = muziekWeek.top(weekMaandag(), t, w);
  free(w.p);
  return ok;
}
bool weekGenoeg(const WeekTop &t) { return t.minuten >= 20 && t.nummers >= 3; }  // anders valt er niets te vertellen
// Elke seconde, vanuit extrasStap: op zondag om 12, 17 en 20 uur
void weekTijd(uint32_t nu) {
  static int laatst = -1;
  TijdNu t = tijdNu();
  if (!t.ok || t.wdag || !inst.weekAan || !inst.muziekLijn || !muziekAan) { laatst = -1; return; }
  int u = t.uur;
  if (u == laatst) return;
  bool eerste = laatst < 0;
  laatst = u;
  if ((u == 12 || u == 17 || u == 20) && (!eerste || t.min == 0)) { kaartWacht |= 8; weekVraagTot = nu + 1800000UL; }  // niet na elke herstart
}
void duurTekst(int min, char *b, size_t n) {
  if (min < 60) snprintf(b, n, "%d MIN", min); else snprintf(b, n, "%d UUR %d MIN", min / 60, min % 60);
}
void tekenKaartWeek(uint32_t nu, bool alles) {
  static uint8_t blad = 255;
  uint8_t b = (nu - kaartStart) / 8000 & 1;
  if (!alles && b == blad) return;
  blad = b;
  const uint16_t GROEN = rgb(30, 215, 96);
  char t[48], o[24];
  scherm->fillScreen(ZWART);
  inMidden("JOUW MUZIEKWEEK", 2, 1, GROEN);
  inMidden(b ? "MEESTE KEREN" : "MEESTE MINUTEN", 11, 1, rgb(120, 120, 120));
  schoonTekst(t, b ? weekTop.titel : weekTop.artiest, sizeof(t));
  hoofdletters(t);
  vakTekst(t[0] ? t : "ONBEKEND", 20, 33, 2, WIT);
  if (b) snprintf(o, sizeof(o), "%d KEER", weekTop.keer); else duurTekst(weekTop.artiestMin, o, sizeof(o));
  inMidden(o, 55, 1, GROEN);
}
void apiWeek() {  // GET /api/week: de stand voor de app
  WeekTop t;
  memset(&t, 0, sizeof(t));
  bool ok = weekLees(t);
  String o = "{";
  jsGetal(o, "ok", ok ? 1 : 0, false);
  jsGetal(o, "genoeg", weekGenoeg(t) ? 1 : 0, true);
  jsVeld(o, "ti", t.titel, true);
  jsVeld(o, "ta", t.titelArtiest, true);
  jsGetal(o, "k", t.keer, true);
  jsVeld(o, "ar", t.artiest, true);
  jsGetal(o, "am", t.artiestMin, true);
  jsGetal(o, "m", t.minuten, true);
  jsGetal(o, "n", t.nummers, true);
  o += '}';
  stuurJson(o);
}

// ===================================================================== nieuwskoppen
#define NIEUWS_ADRES "https://feeds.nos.nl/nosnieuwsalgemeen"
const uint32_t NIEUWS_OM = 5UL * 60 * 1000;  // om de 5 minuten één kop
WoordLijst<Kop, NK_MAX> koppen;
int nKoppen = 0, nieuwsFout = -1, nieuwsWie = 0;
uint32_t koppenWanneer = 0, nieuwsBeurtOm = 180000, nieuwsKeren = 0;  // eerst rustig opstarten
char nieuwsTekst[NK_LANG + 8];
LoopBand<Scherm128> nieuwsBand;

bool haalNieuws() {  // in de feed-taak
  nieuwsFout = netMag();
  if (nieuwsFout) return false;
  std::unique_ptr<KoppenLezer> l(new (std::nothrow) KoppenLezer);
  if (!l) { nieuwsFout = -2; return false; }
  l->begin();
  WiFiClientSecure veilig;
  veilig.setHandshakeTimeout(15);
  veilig.setInsecure();  // openbaar nieuws, we sturen niets geheims mee
  HTTPClient http;
  http.setTimeout(8000);
  http.useHTTP10(true);
  http.setUserAgent("Lichtkrant");
  dnsVoor(NIEUWS_ADRES);
  if (!http.begin(veilig, NIEUWS_ADRES)) { nieuwsFout = -1; return false; }
  int code = http.GET();
  if (code != 200) { nieuwsFout = code ? code : -1; http.end(); return false; }
  WiFiClient *st = http.getStreamPtr();
  uint8_t blok[256];
  uint32_t t0 = millis(), data = t0, totaal = 0;
  while (!l->klaar() && millis() - t0 < 15000 && totaal < 200000) {  // na acht koppen is het genoeg: de rest halen we niet op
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
    l->lees(blok, k);
    if ((totaal & 0x7FF) < (uint32_t)k) vTaskDelay(1);
  }
  http.end();
  if (!l->n) { nieuwsFout = -4; return false; }
  Serial.printf("Nieuws: %d koppen (%lu bytes)\n", l->n, (unsigned long)totaal);
  xSemaphoreTake(slot, portMAX_DELAY);
  Kop was = koppen.lees(0);
  if (!nKoppen || strcmp(was.t, l->kop[0].t)) nieuwsWie = 0;  // er is nieuws: dat eerst
  for (int i = 0; i < l->n; i++) koppen.zet(i, l->kop[i]);
  nKoppen = l->n;
  if (nieuwsWie >= nKoppen) nieuwsWie = 0;
  koppenWanneer = millis();
  xSemaphoreGive(slot);
  return true;
}
void extras2Net() {  // één keer per ronde van de feed-taak
  static uint32_t volgende = 90000;
  if (!inst.nieuwsAan || isNacht() || !isTijd(millis(), volgende)) return;
  rtcFeed = 19;
  volgende = millis() + (haalNieuws() ? 30UL * 60 * 1000 : 5UL * 60 * 1000);
}
bool nieuwsLoopt() { return nieuwsBand.loopt(); }
// Moet er nu een kop langs? Alleen als de onderste regel vrij is: geen muziek, geen bui of weercode, geen storing, niet 's nachts.
// true = de klok moet opnieuw getekend worden (de kop begint of is klaar).
bool nieuwsBeurt(uint32_t nu, bool wisselt) {
  bool mag = inst.nieuwsAan && nKoppen && !mzToon && !isNacht() && !geenVerbindingScherm() && verstreken(nu, koppenWanneer) < 3UL * 3600 * 1000;
  if (nieuwsBand.loopt()) {
    if (mag) return false;
    nieuwsBand.stop();
    return true;
  }
  if (!mag || !wisselt || rolActief || !isTijd(nu, nieuwsBeurtOm)) return false;
  char b[24];
  uint16_t k;
  bool dringend;
  dringendeRegel(1, b, sizeof(b), k, dringend);
  if (dringend || noodAantal()) { nieuwsBeurtOm = nu + 60000; return false; }  // de onderste regel is nu nodig voor iets belangrijkers
  Kop kop = koppen.lees(nieuwsWie);
  kopie(nieuwsTekst, "NOS: ", sizeof(nieuwsTekst));
  schoonTekst(nieuwsTekst + 5, kop.t, sizeof(nieuwsTekst) - 5);
  hoofdletters(nieuwsTekst);
  nieuwsWie = (nieuwsWie + 1) % nKoppen;
  nieuwsBand.begin(nieuwsTekst, 50, WIT, nu);
  nieuwsBeurtOm = nu + NIEUWS_OM;
  nieuwsKeren++;
  return true;
}
void nieuwsRegel(int16_t y, uint16_t kleur, int rand, bool strook) {  // vanuit tekenRust, in plaats van de onderste regel
  neemVakOp(0, y - 1, 128, 9);  // hier geen regen of sneeuw doorheen
  nieuwsBand.verplaats(y, kleur, rand);
  if (!strook) nieuwsBand.vergeet();  // het scherm is leeggemaakt
}
bool nieuwsStap(uint32_t nu) {  // elke ronde; true = de kop is helemaal voorbij
  if (!nieuwsBand.loopt()) return false;
  scherm->tellen(false);
  bool door = nieuwsBand.stap(scherm, mzLetter, nu);
  scherm->tellen(true);
  return !door;
}

// ===================================================================== de klok in de kleur van de muziek
KlokKleur klokKleur;
struct { char tijd[8], datum[24]; int16_t yTijd, yDatum; uint8_t sz; } klokStaat = {"", "", 0, 0, 3};  // wat er nu op het scherm staat

void klokTint(ThemaDef &th) {  // vanuit tekenRust: het gekozen thema, maar dan in de kleur van de hoes
  if (!klokKleur.aan) return;
  klokTinten(klokKleur.nu, th.t1, th.t2, th.dat);
  th.effect = 1;  // van boven naar onder iets donkerder
}
void klokOnthoud(const char *tijd, int16_t yTijd, uint8_t sz, const char *datum, int16_t yDatum) {
  kopie(klokStaat.tijd, tijd, sizeof(klokStaat.tijd));
  kopie(klokStaat.datum, datum, sizeof(klokStaat.datum));
  klokStaat.yTijd = yTijd;
  klokStaat.yDatum = yDatum;
  klokStaat.sz = sz;
}
bool hoesKleurGoed() { return hoesWil && hoesIs == hoesWil; }
// Elke ronde dat de klok er staat. true = de klok moet helemaal opnieuw (weer in zijn eigen kleur).
bool klokKleurStap(uint32_t nu) {
  if (!inst.muziekKleur || !mzToon || nachtRoodNu()) {
    bool was = klokKleur.aan;
    klokKleur.uit();
    return was;
  }
  if (hoesKleurGoed()) {
    uint8_t doel[3] = {hoesR, hoesG, hoesB};
    klokKleur.zet(doel, themaNu.t1, nu);
  }  // anders: de hoes van het volgende nummer is nog onderweg, zolang blijft de kleur staan
  if (rolActief || !klokKleur.stap(nu)) return false;
  // Alleen de kleur verandert: dezelfde puntjes nog een keer, zonder het scherm eerst leeg te maken (knippert niet)
  ThemaDef th = themaNu;
  klokTint(th);
  scherm->tellen(false);
  tekenTijd(klokStaat.tijd, klokStaat.yTijd, klokStaat.sz, th);
  uint16_t kDatum = rgb(th.dat[0], th.dat[1], th.dat[2]);
  if (klokStaat.datum[0]) inMidden(klokStaat.datum, klokStaat.yDatum, 1, kDatum);
  if (mzStaat) mzBeeld.artiestKleur(kDatum);
  scherm->tellen(true);
  return false;
}

// ===================================================================== kaarten, status en routes
void extras2Stap(uint32_t nu) {  // elke seconde, vanuit extrasStap (binnen het slot)
  if (welkomVraag) { welkomVraag = false; kaartWacht |= 4; welkomSinds = nu; }
  if ((kaartWacht & 4) && nu - welkomSinds > 180000UL) kaartWacht &= ~4;  // er stond al die tijd een melding op: dan is het geen groet meer
  weekTijd(nu);
  if ((kaartWacht & 8) && (int32_t)(nu - weekVraagTot) > 0) kaartWacht &= ~8;
}
void extras2Kaart(uint32_t nu) {  // het scherm is vrij: de eerste kaart die wacht
  if (kaartWacht & 4) { kaartWacht &= ~4; startKaart(KA_WELKOM, nu); return; }
  kaartWacht &= ~8;
  if (weekLees(weekTop) && weekGenoeg(weekTop)) startKaart(KA_WEEK, nu);
}
void apiWelkomTest() {
  xSemaphoreTake(slot, portMAX_DELAY);
  kaartTest = true;
  startKaart(KA_WELKOM, millis());
  xSemaphoreGive(slot);
  stuurOk();
}
void apiWeekTest() {
  WeekTop t;
  if (!weekLees(t)) { stuurFout("er is deze week nog geen muziek geteld"); return; }
  xSemaphoreTake(slot, portMAX_DELAY);
  weekTop = t;
  kaartTest = true;
  startKaart(KA_WEEK, millis());
  xSemaphoreGive(slot);
  stuurOk();
}
void apiNieuwsTest() {  // nu een kop laten zien
  if (!inst.nieuwsAan) { stuurFout("nieuwskoppen staan uit"); return; }
  if (!nKoppen) { stuurFout("er zijn nog geen koppen opgehaald"); return; }
  nieuwsBeurtOm = millis();
  stuurOk();
}
void extras2Status(String &o) {
  jsGetal(o, "foto", fotoEr(nullptr) ? 1 : 0, true);
  o += ",\"nieuws\":{";
  jsGetal(o, "f", nieuwsFout, false);
  jsGetal(o, "n", nKoppen, true);
  jsGetal(o, "g", nKoppen ? (long)(verstreken(millis(), koppenWanneer) / 1000) : -1, true);
  jsGetal(o, "k", nieuwsKeren, true);
  o += '}';
  // zo lang geleden antwoordde de telefoon (minuten), -1 = wordt niet gezocht
  jsGetal(o, "tel", inst.telIp[0] && (inst.stilAfwezig || inst.welkomAan) ? (long)(verstreken(millis(), thuisLaatst) / 60000) : -1, true);
}
const Route ROUTES3[] = {
  {"/foto", HTTP_GET, paginaExtra, nullptr},
  {"/api/foto", HTTP_GET, apiFotoHaal, nullptr},
  {"/api/foto", HTTP_POST, apiFoto, fotoDeelIn},
  {"/api/foto/toon", HTTP_POST, apiFotoToon, nullptr},
  {"/api/foto/wis", HTTP_POST, apiFotoWis, nullptr},
  {"/api/welkom/test", HTTP_POST, apiWelkomTest, nullptr},
  {"/api/week", HTTP_GET, apiWeek, nullptr},
  {"/api/week/test", HTTP_POST, apiWeekTest, nullptr},
  {"/api/nieuws/test", HTTP_POST, apiNieuwsTest, nullptr},
};
void extras2Routes() { zetRoutes(server, ROUTES3); }
