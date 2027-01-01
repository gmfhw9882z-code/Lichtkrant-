// Gast.h - het gastenportaal (5.82): bezoek opent /gast (of scant de QR-code op het scherm) en zet een tekst of animatie op de
// lichtkrant. Gasten staan altijd achteraan: een melding, noodmelding, waarschuwing of het aftellen gaat voor. Wat dan bezig is
// stopt meteen en komt daarna opnieuw. Gasten maken geen geluid. Staat in het hoofdbestand na Extras.h.
#pragma once
#include "Qr.h"
#include "GastPagina.h"

#define GAST_RIJ 5              // zoveel wensen kunnen wachten
#define GAST_TEKST_MS 15000     // een stilstaande tekst blijft zo lang
#define GAST_LANG_MS 25000      // een lange (schuivende) tekst zo lang
#define GAST_PAUZE_MS 8000      // na een adempauze: eerst weer even het gewone scherm
#define GAST_WACHT_MS 12000     // per telefoon zo lang tussen twee wensen
#define GAST_HOST_MS 30000      // na een eigen bericht wachten de gasten even
#define GAST_QR_MS 60000

struct GastWens {
  uint32_t nr, ip;
  uint8_t soort;    // 1 tekst, 2 animatie, 3 foto (5.88)
  uint8_t effect, emoji, stijl;
  char kleur[8];    // "#rrggbb" of "regenb." (= regenboog)
  char tekst[104];  // al omgezet naar de tekens van de lichtkrant
};
static GastWens gastRij[GAST_RIJ];
static uint8_t gastAantal = 0;
static GastWens gastNu;            // wat er nu speelt (soort 0 = niets)
static Bericht gastBewaard;        // het bericht van de bewoner dat even opzij staat
static uint32_t gastNr = 0;
static uint32_t gastPauzeTot = 0;
static uint32_t gastHostTot = 0;    // net een bericht van de bewoner: gasten wachten even
static uint32_t qrTot = 0;
static struct { uint32_t ip, tijd; } gastIp[8];

// Waarom mag een gast nu niet op het scherm? 0 = het mag. De gastenpagina zegt de reden erbij.
enum { GR_VRIJ, GR_MELDING, GR_NIEUWJAAR, GR_WEER, GR_BEZET, GR_SPEL };
bool spelBezig();  // SpelHal.h
void spelStoppen();
bool tekenFoto();  // Extras2.h

// ---------- foto's van gasten (5.88). Ze staan in de partitie "coredump": de bewaarde foto en de tekeningen van de bewoner blijven
// staan, en het kost geen werkgeheugen. De eerste sector blijft leeg, dan ziet de ESP32 er geen crashverslag in. Er is plaats voor
// een foto tegelijk. Een crash schrijft er overheen; dat mag, de rij is dan toch weg.
#define TK_GASTFOTO (TK_VAKKEN + 1)
#define GF_PIX 4096UL
#define GF_LANG (128UL * 64 * 2)
static size_t gfBinnen = 0;
static const char *gfFout = nullptr;
static char gastFotoNaam[24];
static decltype(tekening) gastTekening;  // wat de bewoner liet zien voordat de foto kwam

static const esp_partition_t *gfDeel() {
  static const esp_partition_t *p = nullptr;
  if (!p) p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_COREDUMP, nullptr);
  return p && p->size >= GF_PIX + GF_LANG ? p : nullptr;
}
static bool gfKlaarstaan() {  // wacht er al een foto, of is hij in beeld?
  if (gastNu.soort == 3) return true;
  for (int i = 0; i < gastAantal; i++)
    if (gastRij[i].soort == 3) return true;
  return false;
}
bool gastFotoBezig() { return gastNu.soort == 3; }
void tekenGastFoto() {
  uint16_t rij[128];
  for (int y = 0; y < 64; y++) {
    if (esp_partition_read(gfDeel(), GF_PIX + y * sizeof(rij), rij, sizeof(rij)) != ESP_OK) return;
    for (int x = 0; x < 128; x++) if (rij[x]) scherm->drawPixel(x, y, rij[x]);
  }
  int b = tekstBreedte(gastFotoNaam, 1);
  scherm->fillRect(0, 55, b + 3, 9, ZWART);
  tekst(gastFotoNaam, 1, 56, 1, scherm->color565(230, 230, 230));
}
static void gastFotoWeg() {  // het scherm teruggeven, behalve als de bewoner intussen zelf iets liet zien
  if (tekening.actief && tekening.vak == TK_GASTFOTO) { tekening = gastTekening; schermOpnieuw = true; }
}

static int gastReden() {
  if (noodToon >= 0 || heeftHuidig) return GR_MELDING;
  TijdNu t = tijdNu();  // de laatste twee minuten van het jaar zijn van het aftellen
  if (feestTot || aftelTien() || (t.ok && t.maand == 12 && t.dag == 31 && t.uur == 23 && t.min >= 58)) return GR_NIEUWJAAR;
  if (kaartNu) return GR_WEER;
  if (!inst.gasten || info != I_GEEN || (apModus && instelschermNodig()) || otaBezig) return GR_BEZET;
  if (spelBezig()) return GR_SPEL;
  return GR_VRIJ;
}
bool gastMag(uint32_t nu) { return gastReden() == GR_VRIJ; }

// De bewoner neemt het scherm over (eigen bericht, of stoppen): de gast is weg en er komt niets terug.
void gastHost() {
  if (gastNu.soort == 1) gastNu.soort = 0;
  if (gastNu.soort == 3) { gastFotoWeg(); gastNu.soort = 0; }
  gastPauzeTot = gastHostTot = millis() + GAST_HOST_MS;
  spelStoppen();
}

// Stop wat er speelt. terug = vooraan in de rij, zodat het daarna opnieuw komt.
static void gastStop(bool terug) {
  if (!gastNu.soort) return;
  if (gastNu.soort == 1) {
    bericht = gastBewaard;
    schermOpnieuw = true;
  } else if (gastNu.soort == 3) gastFotoWeg();
  else if (effectAan && effectSoort == gastNu.effect) stopEffect();
  if (terug && gastAantal < GAST_RIJ) {
    memmove(gastRij + 1, gastRij, gastAantal * sizeof(GastWens));
    gastRij[0] = gastNu;
    gastAantal++;
  }
  gastNu.soort = 0;
}

// ---------- gastenboek: de laatste 20 teksten van gasten, in het blijvende geheugen
#define BOEK_MAX 20
struct BoekRegel { uint32_t tijd; char tekst[104]; };

static void boekSchrijf(const char *tekst) {
  BoekRegel r;
  memset(&r, 0, sizeof(r));
  r.tijd = tijdGeldig() ? (uint32_t)time(nullptr) : 0;
  kopie(r.tekst, tekst, sizeof(r.tekst));
  Preferences p;
  p.begin("gast", false);
  uint32_t n = p.getUInt("n", 0);
  char k[5];
  snprintf(k, sizeof(k), "g%u", (unsigned)(n % BOEK_MAX));
  opslagCheck(p.putBytes(k, &r, sizeof(r)));
  p.putUInt("n", n + 1);
  p.end();
}

void apiGastBoek() {  // nieuwste eerst
  Preferences p;
  String o = "{\"b\":[";
  p.begin("gast", true);
  uint32_t n = p.getUInt("n", 0);
  for (uint32_t i = 0; i < n && i < BOEK_MAX; i++) {
    BoekRegel r;
    char k[5], uit[320];
    snprintf(k, sizeof(k), "g%u", (unsigned)((n - 1 - i) % BOEK_MAX));
    if (p.getBytes(k, &r, sizeof(r)) != sizeof(r)) continue;
    r.tekst[sizeof(r.tekst) - 1] = 0;
    internNaarUtf8(r.tekst, uit, sizeof(uit));
    if (o[o.length() - 1] == '}') o += ',';
    o += '{';
    jsGetal(o, "t", r.tijd, false);
    jsVeld(o, "m", uit, true);
    o += '}';
  }
  p.end();
  o += "]}";
  stuurJson(o);
}
void apiGastBoekWis() {
  Preferences p;
  p.begin("gast", false);
  p.clear();
  p.end();
  stuurOk();
}

// ---------- stemmen: de bewoner stelt een vraag met twee antwoorden, gasten kiezen op hun telefoon
#define STEMMERS 40
static struct {
  uint32_t id;  // 0 = geen stemming
  bool open;
  char vraag[44], a[11], b[11];
  uint16_t na, nb;
  uint32_t ip[STEMMERS];
  uint8_t keus[STEMMERS], n;
} stem;
static uint32_t stemTot = 0, stemVolgende = 0;

static void stemToon(uint32_t ms) {
  stemTot = (millis() + ms) | 1;
  stemVolgende = millis() + 120000;
  schermOpnieuw = true;
}
bool gastStem() { return stemTot != 0; }

static void stemStap(uint32_t nu) {
  if (stemTot && (int32_t)(nu - stemTot) >= 0) stemTot = 0;
  if (stem.id && stem.open && !stemTot && (int32_t)(nu - stemVolgende) >= 0) stemToon(12000);
}

void tekenStem(bool alles) {
  if (!alles) return;
  scherm->fillScreen(ZWART);
  const uint16_t wit = scherm->color565(230, 230, 230), amber = scherm->color565(255, 176, 32), blauw = scherm->color565(70, 180, 255),
                 grijs = scherm->color565(40, 40, 48);
  // de vraag over hooguit twee regels van 21 tekens, liefst gebroken op een spatie
  char r1[22], r2[22] = "";
  size_t l = strlen(stem.vraag), knip = l;
  if (l > 21) {
    knip = 21;
    for (size_t i = 21; i > 8; i--)
      if (stem.vraag[i] == ' ' && l - i <= 22) { knip = i; break; }
    kopie(r2, stem.vraag + knip + (stem.vraag[knip] == ' '), sizeof(r2));
  }
  kopie(r1, stem.vraag, knip + 1);
  if (r2[0]) { inMidden(r1, 0, 1, wit); inMidden(r2, 9, 1, wit); }
  else inMidden(r1, 4, 1, wit);
  int som = stem.na + stem.nb;
  for (int i = 0; i < 2; i++) {
    int y = i ? 43 : 21, n = i ? stem.nb : stem.na;
    uint16_t k = i ? blauw : amber;
    char aantal[8];
    snprintf(aantal, sizeof(aantal), "%d", n);
    tekst(i ? stem.b : stem.a, 1, y, 1, k);
    tekst(aantal, 127 - tekstBreedte(aantal, 1), y, 1, wit);
    scherm->fillRect(1, y + 10, 126, 8, grijs);
    if (n) scherm->fillRect(1, y + 10, 126 * n / som, 8, k);
  }
}

static void stemJson(String &o, uint32_t ip) {
  if (!stem.id) return;
  int mijn = -1;
  for (int i = 0; i < stem.n; i++)
    if (stem.ip[i] == ip) mijn = stem.keus[i];
  char uit[140];
  o += ",\"s\":{";
  jsGetal(o, "id", stem.id, false);
  jsGetal(o, "open", stem.open, true);
  internNaarUtf8(stem.vraag, uit, sizeof(uit));
  jsVeld(o, "q", uit, true);
  jsVeld(o, "a", stem.a, true);
  jsVeld(o, "b", stem.b, true);
  jsGetal(o, "na", stem.na, true);
  jsGetal(o, "nb", stem.nb, true);
  jsGetal(o, "mijn", mijn, true);
  o += '}';
}

static bool stemGeef(uint32_t ip, int keus) {
  if (!stem.id || !stem.open) return false;
  int i = 0;
  while (i < stem.n && stem.ip[i] != ip) i++;
  if (i == stem.n) {
    if (stem.n >= STEMMERS) return false;
    stem.ip[stem.n++] = ip;
  } else if (stem.keus[i] == keus) return true;
  else if (stem.keus[i]) stem.nb--;
  else stem.na--;
  stem.keus[i] = keus;
  if (keus) stem.nb++;
  else stem.na++;
  stemToon(8000);
  return true;
}

void apiStemStart() {
  String q = server.arg("vraag"), a = server.arg("a"), b = server.arg("b");
  q.trim(); a.trim(); b.trim();
  if (!q.length()) { stuurFout("Typ eerst een vraag"); return; }
  xSemaphoreTake(slot, portMAX_DELAY);
  uint32_t id = stem.id + 1;
  memset(&stem, 0, sizeof(stem));
  stem.id = id;
  stem.open = true;
  schoonTekst(stem.vraag, q, sizeof(stem.vraag));
  schoonTekst(stem.a, a.length() ? a : String("Ja"), sizeof(stem.a));
  schoonTekst(stem.b, b.length() ? b : String("Nee"), sizeof(stem.b));
  stemToon(20000);
  xSemaphoreGive(slot);
  stuurOk();
}
void apiStemStop() {  // eerste keer: sluiten en de uitslag tonen
  xSemaphoreTake(slot, portMAX_DELAY);
  if (stem.id && stem.open) { stem.open = false; stemToon(30000); }
  xSemaphoreGive(slot);
  stuurOk();
}

// Elke ronde van loop(), binnen het slot en voordat bepaald wordt wat er op het scherm komt.
void gastStap(uint32_t nu) {
  if (qrTot && (int32_t)(nu - qrTot) >= 0) qrTot = 0;
  stemStap(nu);
  if (!gastMag(nu)) { gastStop(true); return; }
  if (gastNu.soort == 1 && (!bericht.actief || verstreken(nu, bericht.start) >= bericht.duurMs)) {
    gastStop(false);
    gastPauzeTot = gastAantal ? nu + GAST_PAUZE_MS : nu;  // staat er niemand te wachten, dan mag de volgende meteen (5.85)
  }
  if (gastNu.soort == 2 && (!effectAan || effectSoort != gastNu.effect)) {
    gastNu.soort = 0;
    gastPauzeTot = gastAantal ? nu + 2000 : nu;
  }
  if (gastNu.soort == 3 && (!tekening.actief || tekening.vak != TK_GASTFOTO)) {
    if (tekening.vak == TK_GASTFOTO) { tekening = gastTekening; schermOpnieuw = true; }  // tijd om: terug naar wat er stond
    gastNu.soort = 0;
    gastPauzeTot = gastAantal ? nu + GAST_PAUZE_MS : nu;
  }
  if (gastNu.soort || !gastAantal || qrTot || (int32_t)(nu - gastPauzeTot) < 0) return;
  if (gastRij[0].soort == 2) {
    if (effectAan) return;  // er speelt al een effect van de bewoner
    gastNu = gastRij[0];
    if (!startEffect(gastNu.effect, gastNu.emoji, 1)) { gastNu.soort = 0; gastPauzeTot = nu + 3000; return; }  // later nog eens
  } else if (gastRij[0].soort == 3) {
    gastNu = gastRij[0];
    gastTekening = tekening;
    startTekening(TK_GASTFOTO, GAST_TEKST_MS / 1000);
  } else {
    gastNu = gastRij[0];
    gastBewaard = bericht;
    kopie(bericht.tekst, gastNu.tekst, sizeof(bericht.tekst));
    bericht.regenboog = !strcmp(gastNu.kleur, "regenb.");
    kopie(bericht.kleur, bericht.regenboog ? "regenboog" : gastNu.kleur, sizeof(bericht.kleur));
    bericht.k565 = kleurVanHex(bericht.kleur);
    bericht.duurMs = strlen(gastNu.tekst) > 36 ? GAST_LANG_MS : GAST_TEKST_MS;
    bericht.start = nu;
    bericht.stijl = aftelNu() ? 0 : gastNu.stijl;  // tijdens het aftellen geen stijl die het hele scherm gebruikt
    bericht.actief = true;
    schermOpnieuw = true;
  }
  gastAantal--;
  memmove(gastRij, gastRij + 1, gastAantal * sizeof(GastWens));
}

bool gastTekstBezig() { return gastNu.soort == 1; }
bool gastQr() { return qrTot != 0; }

// De QR-code links (zwart op wit, 2 ledjes per vakje) en de uitleg rechts.
void tekenGastQr(bool alles) {
  if (!alles) return;
  char adres[34];
  if (WiFi.status() == WL_CONNECTED) snprintf(adres, sizeof(adres), "http://%s/gast", WiFi.localIP().toString().c_str());
  else kopie(adres, "http://192.168.4.1/gast", sizeof(adres));
  uint32_t q[QR_MAAT];
  if (!qrMaak(adres, q)) return;
  scherm->fillScreen(ZWART);
  const uint16_t wit = scherm->color565(170, 170, 170);
  scherm->fillRect(0, 3, 58, 58, wit);
  for (int y = 0; y < QR_MAAT; y++)
    for (int x = 0; x < QR_MAAT; x++)
      if (q[y] >> x & 1) scherm->fillRect(4 + 2 * x, 7 + 2 * y, 2, 2, ZWART);
  const uint16_t amber = scherm->color565(255, 176, 32), wt = scherm->color565(230, 230, 230);
  tekst("SCAN", 69, 8, 2, amber);
  tekst("MIJ", 75, 26, 2, amber);
  tekst("zeg iets", 69, 46, 1, wt);
  tekst("leuks!", 75, 55, 1, wt);
}

// Onder een gasttekst blijft op oudjaarsavond het aftellen staan.
void gastAftelStrook(bool alles) {
  static char vorige[24] = "";
  if ((!gastTekstBezig() && !gastFotoBezig()) || aftelNu() != 1) return;
  if (!alles && !strcmp(vorige, aftelTekst)) return;
  kopie(vorige, aftelTekst, sizeof(vorige));
  scherm->fillRect(0, 55, 128, 9, ZWART);
  inMidden(aftelTekst, 56, 1, scherm->color565(255, 176, 32));
}

void paginaGast() {
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control", "max-age=60");
  stuurPagina((const uint8_t *)GAST_GZ, GAST_GZ_LEN);
}

static void gastAntwoord(uint32_t nr, uint32_t ip) {
  String o = "{\"ok\":1";
  int voor = -1;  // -1 = klaar, 0 = nu in beeld, anders de plek in de rij
  if (nr && gastNu.soort && gastNu.nr == nr) voor = 0;
  for (int i = 0; i < gastAantal; i++)
    if (gastRij[i].nr == nr) voor = i + 1;
  jsGetal(o, "aan", inst.gasten, true);
  int reden = gastReden();
  bool baas = !gastNu.soort && (int32_t)(gastHostTot - millis()) > 0;
  jsGetal(o, "bezet", reden ? reden : qrTot || baas ? GR_BEZET : GR_VRIJ, true);
  jsGetal(o, "voor", voor > 0 ? voor - 1 + (gastNu.soort ? 1 : 0) : 0, true);  // hoeveel er echt voor je zijn
  jsGetal(o, "nr", nr, true);
  jsGetal(o, "plek", voor, true);
  if (inst.gasten) stemJson(o, ip);
  o += '}';
  stuurJson(o);
}

void apiGastStand() {
  xSemaphoreTake(slot, portMAX_DELAY);
  gastAntwoord(strtoul(server.arg("nr").c_str(), nullptr, 10), (uint32_t)server.client().remoteIP());
  xSemaphoreGive(slot);
}

// Een naam is verplicht (5.86): er moet minstens een letter of cijfer in staan.
static bool naamGoed(const char *s) {
  for (; *s; s++)
    if (isalnum((unsigned char)*s)) return true;
  return false;
}

// niet te snel achter elkaar vanaf dezelfde telefoon: geeft de plek in gastIp, of -1 als het nog te vroeg is
static int gastIpPlek(uint32_t ip, uint32_t nu) {
  int plek = 0;
  for (int i = 0; i < 8; i++) {
    if (gastIp[i].ip == ip) { plek = i; break; }
    if (nu - gastIp[i].tijd > nu - gastIp[plek].tijd) plek = i;
  }
  return gastIp[plek].ip == ip && nu - gastIp[plek].tijd < GAST_WACHT_MS ? -1 : plek;
}

// POST /api/gast/foto?naam=..: 128x64 puntjes van twee bytes, door de telefoon op maat gemaakt. Meteen naar het flashgeheugen.
void gastFotoDeel() {
  HTTPUpload &u = server.upload();
  const esp_partition_t *p = gfDeel();
  if (u.status == UPLOAD_FILE_START) {
    gfBinnen = 0;
    gfFout = !inst.gasten ? "Het gastenportaal staat uit" : !p ? "Foto's kunnen niet op deze lichtkrant"
             : gfKlaarstaan() ? "Er staat al een foto klaar. Probeer het zo weer" : nullptr;
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (gfFout) return;
    size_t n = u.currentSize;
    if (gfBinnen + n > GF_LANG) { gfFout = "Die foto is te groot"; return; }
    for (size_t s = (gfBinnen + 4095) / 4096; s * 4096 < gfBinnen + n; s++)  // elke sector wissen vlak voor hij aan de beurt is
      if (esp_partition_erase_range(p, GF_PIX + s * 4096, 4096) != ESP_OK) { gfFout = "Opslaan mislukt"; return; }
    if (n && esp_partition_write(p, GF_PIX + gfBinnen, u.buf, n) != ESP_OK) { gfFout = "Opslaan mislukt"; return; }
    gfBinnen += n;
  } else if (u.status == UPLOAD_FILE_ABORTED) gfFout = "Afgebroken";
}
void apiGastFoto() {
  uint32_t ip = (uint32_t)server.client().remoteIP(), nu = millis();
  const char *fout = gfFout ? gfFout : gfBinnen != GF_LANG ? "Geen goede foto" : nullptr;
  gfFout = nullptr;
  gfBinnen = 0;
  GastWens w;
  memset(&w, 0, sizeof(w));
  w.ip = ip;
  w.soort = 3;
  String naam = server.arg("naam");
  naam.trim();
  schoonTekst(w.tekst, naam.substring(0, 16), sizeof(gastFotoNaam));
  int plek = gastIpPlek(ip, nu);
  if (!fout && !naamGoed(w.tekst)) fout = "Vul eerst je naam in";
  if (!fout && plek < 0) fout = "Wacht even en probeer het dan opnieuw";
  if (fout) { stuurFout(fout); return; }
  xSemaphoreTake(slot, portMAX_DELAY);
  if (gastAantal >= GAST_RIJ) {
    xSemaphoreGive(slot);
    stuurFout("De rij is vol. Probeer het over een minuut");
    return;
  }
  gastIp[plek] = {ip, nu};
  w.nr = ++gastNr;
  kopie(gastFotoNaam, w.tekst, sizeof(gastFotoNaam));
  gastRij[gastAantal++] = w;
  gastAntwoord(w.nr, ip);
  xSemaphoreGive(slot);
}

void apiGast() {
  if (!inst.gasten) { stuurFout("Het gastenportaal staat uit"); return; }
  if (!server.hasArg("weg")) {
    char n[24];
    schoonTekst(n, server.arg("naam"), sizeof(n));
    if (!naamGoed(n)) { stuurFout("Vul eerst je naam in"); return; }
  }
  uint32_t ip = (uint32_t)server.client().remoteIP(), nu = millis();
  if (server.hasArg("stem")) {
    xSemaphoreTake(slot, portMAX_DELAY);
    bool ok = stemGeef(ip, server.arg("stem") == "1");
    if (ok) gastAntwoord(0, ip);
    xSemaphoreGive(slot);
    if (!ok) stuurFout("De stemming is gesloten");
    return;
  }
  if (server.hasArg("weg")) {  // een gast trekt zijn eigen wens in (alleen vanaf dezelfde telefoon)
    uint32_t nr = strtoul(server.arg("weg").c_str(), nullptr, 10);
    xSemaphoreTake(slot, portMAX_DELAY);
    for (int i = 0; i < gastAantal; i++)
      if (gastRij[i].nr == nr && gastRij[i].ip == ip) {
        gastAantal--;
        memmove(gastRij + i, gastRij + i + 1, (gastAantal - i) * sizeof(GastWens));
        break;
      }
    if (gastNu.soort && gastNu.nr == nr && gastNu.ip == ip) gastStop(false);
    gastAntwoord(nr, ip);
    xSemaphoreGive(slot);
    return;
  }
  GastWens w;
  memset(&w, 0, sizeof(w));
  w.ip = ip;
  w.emoji = 255;
  if (server.hasArg("effect")) {
    int e = argGetal("effect", 0, EF_AANTAL - 1, 0);
    if (e == EF_PIEMEL || e == EF_EIGEN) { stuurFout("Die animatie is niet voor gasten"); return; }
    int emo = server.hasArg("emoji") && server.arg("emoji").length() ? server.arg("emoji").toInt() : 255;
    w.soort = 2;
    w.effect = e;
    w.emoji = emo >= 0 && emo < EMOJI_AANTAL ? emo : 255;
  } else {
    String t = server.arg("tekst");
    t.trim();
    String naam = server.arg("naam");
    naam.trim();
    if (t.length() && naam.length()) t += " - " + naam.substring(0, 16);
    utf8NaarIntern(t.c_str(), t.length(), w.tekst, sizeof(w.tekst));
    if (!w.tekst[0]) { stuurFout("Typ eerst een tekst"); return; }
    w.soort = 1;
    w.stijl = argGetal("stijl", 0, BS_AANTAL - 1, 0);
    String k = server.arg("kleur");
    bool hex = k.length() == 7 && k[0] == '#';
    for (int i = 1; hex && i < 7; i++) hex = isxdigit((unsigned char)k[i]);
    kopie(w.kleur, k == "regenboog" ? "regenb." : hex ? k.c_str() : "#ffffff", sizeof(w.kleur));
  }
  int plek = gastIpPlek(ip, nu);
  if (plek < 0) { stuurFout("Wacht even en probeer het dan opnieuw"); return; }
  xSemaphoreTake(slot, portMAX_DELAY);
  if (gastAantal >= GAST_RIJ) {
    xSemaphoreGive(slot);
    stuurFout("De rij is vol. Probeer het over een minuut");
    return;
  }
  gastIp[plek] = {ip, nu};
  w.nr = ++gastNr;
  gastRij[gastAantal++] = w;
  gastAntwoord(w.nr, ip);
  xSemaphoreGive(slot);
  if (w.soort == 1) boekSchrijf(w.tekst);  // buiten het slot: schrijven duurt even
}

// Knoppen in de gewone app
void apiGastQr() {
  xSemaphoreTake(slot, portMAX_DELAY);
  qrTot = server.arg("uit") == "1" ? 0 : (millis() + GAST_QR_MS) | 1;
  schermOpnieuw = true;
  xSemaphoreGive(slot);
  stuurOk();
}
void apiGastLeeg() {
  xSemaphoreTake(slot, portMAX_DELAY);
  gastAantal = 0;
  gastStop(false);
  xSemaphoreGive(slot);
  stuurOk();
}

const Route ROUTES_GAST[] = {
  {"/gast", HTTP_GET, paginaGast, nullptr},
  {"/api/gast", HTTP_GET, apiGastStand, nullptr},
  {"/api/gast", HTTP_POST, apiGast, nullptr},
  {"/api/gast/foto", HTTP_POST, apiGastFoto, gastFotoDeel},
  {"/api/gast/qr", HTTP_POST, apiGastQr, nullptr},
  {"/api/gast/leeg", HTTP_POST, apiGastLeeg, nullptr},
  {"/api/gast/boek", HTTP_GET, apiGastBoek, nullptr},
  {"/api/gast/boek/wis", HTTP_POST, apiGastBoekWis, nullptr},
  {"/api/stem/start", HTTP_POST, apiStemStart, nullptr},
  {"/api/stem/stop", HTTP_POST, apiStemStop, nullptr},
};
