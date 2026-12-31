// SpelHal.h - de spelletjes (5.84): de pagina /spel, de snelle verbinding met de telefoons en de toplijst.
// Het spel zelf staat in Spel.h. Dit bestand hoort bij 03_Lichtkrant.ino en wordt daar na Gast.h ingevoegd.
// Een melding, noodmelding, weerwaarschuwing of de QR-code gaat voor: het spel wacht. Tijdens het aftellen naar nieuwjaar stopt het.
#include "Spel.h"
#include "Ws.h"
#include "SpelPagina.h"

#define SPEL_POORT 81
static Spel *spel = nullptr;
static WsServer<WiFiServer, WiFiClient> *spelWs = nullptr;
static char spelId[2][10];        // welke telefoon is speler 1 en 2: zo vindt hij na wegvallen zijn plek terug
static int8_t spelWie[WS_MAX];    // welke speler op deze verbinding zit (-1 = geen)
static uint32_t spelInvoer, spelSinds, spelLeeg, spelEr[2];
static uint16_t spelVersie;
static uint8_t spelPauze, spelFaseWas;
static bool spelWeg = false;
static const char *const SPEL_NAMEN[SP_AANTAL] = {"Snake", "Tetris", "Kruisje rondje", "Kamertje verhuren", "Vier op een rij",
                                                 "Reactietest", "Flappy Yuki", "Kleurenreeks", "Galgje", "Zeeslag", "Snake met twee"};

static int spelReden() {
  if (noodToon >= 0 || heeftHuidig) return GR_MELDING;
  if (feestTot || aftelTien() || aftelNu()) return GR_NIEUWJAAR;
  if (kaartNu) return GR_WEER;
  if (qrTot || info != I_GEEN || (apModus && instelschermNodig()) || otaBezig) return GR_BEZET;
  return GR_VRIJ;
}
bool spelBezig() { return spel != nullptr; }
bool spelZichtbaar() { return spel && !spelReden(); }
void spelStoppen() { spelWeg = true; }  // de bewoner neemt het scherm over

static bool spelErIs(int speler) {
  for (int i = 0; i < WS_MAX; i++) if (spelWs->er(i) && spelWie[i] == speler) return true;
  return false;
}
static void spelStuur(int i) {
  char b[100];
  snprintf(b, sizeof(b), "s%d;%d;%d;%d;%d;%d;%d;%d;%d", spelWie[i], spel->soort, spel->fase, spel->beurt, spel->winnaar, spel->score, spel->punt[0], spel->punt[1], spelPauze);
  spelWs->stuur(i, b);
  snprintf(b, sizeof(b), "n%s;%s", spel->naam[0], spel->naam[1]);
  spelWs->stuur(i, b);
  b[0] = 'b';
  spel->bordTekst(b + 1, spelWie[i]);
  if (b[1]) spelWs->stuur(i, b);
}
static void spelIedereen() {
  for (int i = 0; i < WS_MAX; i++) if (spelWs->er(i)) spelStuur(i);
}
static void spelTopLees(int soort, SpelTop *top) {
  char k[3] = {'t', (char)('0' + soort), 0};
  memset(top, 0, sizeof(SpelTop) * 3);
  Preferences p;
  if (!p.begin("spel", true)) return;
  if (p.getBytesLength(k) == sizeof(SpelTop) * 3) p.getBytes(k, top, sizeof(SpelTop) * 3);
  p.end();
  for (int i = 0; i < 3; i++) top[i].naam[SPEL_NAAM - 1] = 0;
}
static void spelBericht(int i, const char *t) {  // van een telefoon (in loop)
  if (!spel) return;
  if (!t || !t[0]) { spelWie[i] = -1; return; }  // weg, of net verbonden: eerst de naam afwachten
  uint32_t nu = millis();
  int wie = spelWie[i];
  if (t[0] == 'j') {  // j<telefoon>;<naam>
    const char *s = strchr(t + 1, ';');
    char id[10] = "", naam[SPEL_NAAM];
    size_t n = s ? (size_t)(s - t - 1) : strlen(t + 1);
    memcpy(id, t + 1, n < sizeof(id) - 1 ? n : sizeof(id) - 1);
    schoonTekst(naam, String(s ? s + 1 : ""), sizeof(naam));
    if (!naamGoed(naam)) { spelWie[i] = -1; spelWs->stuur(i, "g"); return; }  // zonder naam geen speler (5.86)
    int p = -1;
    for (int k = 0; k < spel->spelers() && p < 0; k++) if (!strcmp(spelId[k], id)) p = k;
    bool open = spel->fase == SF_WACHT || spel->fase == SF_KLAAR;
    for (int k = 0; k < spel->spelers() && p < 0; k++) if (!spelId[k][0] || (open && !spelErIs(k))) p = k;
    if (p >= 0) {
      strcpy(spelId[p], id);
      for (int j = 0; j < WS_MAX; j++) if (spelWie[j] == p) spelWie[j] = -1;  // oude verbinding van dezelfde telefoon
      strcpy(spel->naam[p], naam);
      spelEr[p] = nu;
    }
    spelWie[i] = p;
    spelInvoer = nu;
    if (p < 0) { spelWs->stuur(i, "v"); return; }  // vol
    if (spel->fase == SF_WACHT && spelErIs(0) && (spel->spelers() < 2 || spelErIs(1))) spel->start(nu);
    spel->versie++;
    return;
  }
  if (wie < 0 || t[0] == 'k') return;
  spelInvoer = nu;
  if (t[0] == 'x') spelWeg = true;
  else if (spelPauze) return;
  else if (t[0] == 'r') spel->toets(t[1], wie);
  else if (t[0] == 'z') spel->zet(wie, atoi(t + 1), nu);
  else if (t[0] == 'w') spel->woordIn(wie, t + 1);
  else if (t[0] == 's' && spel->fase == SF_KLAAR && (spel->spelers() < 2 || (spelErIs(0) && spelErIs(1)))) spel->start(nu);
}
static void stopSpel() {
  if (!spel) return;
  spelWs->iedereen("x");
  delete spelWs;
  delete spel;
  spelWs = nullptr;
  spel = nullptr;
  schermOpnieuw = true;
}
void spelLus() {  // elke ronde van loop()
  if (!spel) return;
  spelWs->stap(millis());
  uint32_t nu = millis();  // na de berichten: spelInvoer mag niet later zijn dan nu
  int reden = spelReden();
  if (reden != spelPauze) {
    if (!reden) { spel->hervat(nu); schermOpnieuw = true; }
    spelPauze = reden;
    spel->versie++;
  }
  if (reden) { spelInvoer = spelSinds = nu; }  // wachten telt niet mee
  if (spel->fase != spelFaseWas) { spelFaseWas = spel->fase; spelSinds = nu; }
  bool iemand = false, mist = false;
  for (int k = 0; k < spel->spelers(); k++) {
    if (spelErIs(k)) { spelEr[k] = nu; iemand = true; }
    else if (spel->fase == SF_SPEEL && nu - spelEr[k] > 30000) mist = true;
  }
  if (iemand) spelLeeg = nu;
  if (spelWeg || reden == GR_NIEUWJAAR || mist || nu - spelLeeg > 30000 || nu - spelInvoer > 180000UL
      || (spel->fase == SF_KLAAR && nu - spelSinds > 45000) || (spel->fase == SF_WACHT && nu - spelSinds > 120000UL)) {
    stopSpel();
    return;
  }
  if (spel->bewaarTop) {
    spel->bewaarTop = false;
    char k[3] = {'t', (char)('0' + spel->soort), 0};
    Preferences p;
    if (p.begin("spel", false)) { p.putBytes(k, spel->top, sizeof(spel->top)); p.end(); }
  }
  if (spel->versie != spelVersie) { spelVersie = spel->versie; spelIedereen(); }
}
void tekenSpel(uint32_t nu, bool alles) {
  if (spel) spel->stap(scherm, nu, alles);
}

void paginaSpel() {
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control", "max-age=60");
  stuurPagina((const uint8_t *)SPEL_GZ, SPEL_GZ_LEN);
}
void apiSpelStand() {
  String o = "{\"ok\":1";
  jsGetal(o, "soort", spel ? spel->soort : -1, true);
  jsGetal(o, "reden", spelReden(), true);
  jsVeld(o, "ip", WiFi.localIP().toString().c_str(), true);
  jsVeld(o, "a", spel ? spel->naam[0] : "", true);
  jsVeld(o, "b", spel ? spel->naam[1] : "", true);
  o += ",\"top\":[";
  for (int s = 0; s < SP_AANTAL; s++) {
    SpelTop top[3] = {};
    if (Spel::alleen(s)) spelTopLees(s, top);
    o += s ? ",[" : "[";
    for (int i = 0; i < 3 && top[i].score; i++) {
      o += i ? ",{" : "{";
      jsVeld(o, "n", top[i].naam, false);
      jsGetal(o, "s", top[i].score, true);
      o += '}';
    }
    o += ']';
  }
  o += "]}";
  stuurJson(o);
}
void apiSpelStart() {
  int soort = argGetal("soort", 0, SP_AANTAL - 1, 0);
  if (WiFi.status() != WL_CONNECTED) { stuurFout("De lichtkrant heeft geen wifi"); return; }
  if (spelReden() == GR_NIEUWJAAR) { stuurFout("Het aftellen loopt. Spelen kan na middernacht"); return; }
  if (spel && spel->soort == soort) { apiSpelStand(); return; }
  if (spel && spel->fase != SF_KLAAR && spelWs->aantal()) {
    char b[60];
    snprintf(b, sizeof(b), "Er wordt nu %s gespeeld", SPEL_NAMEN[spel->soort]);
    stuurFout(b);
    return;
  }
  stopSpel();
  if (ramVrij() < 24000 || ramBlok() < 9000) { stuurFout("De lichtkrant heeft even geen geheugen vrij"); return; }
  spel = new (std::nothrow) Spel;
  spelWs = new (std::nothrow) WsServer<WiFiServer, WiFiClient>(SPEL_POORT);
  if (!spel || !spelWs) { delete spel; delete spelWs; spel = nullptr; spelWs = nullptr; stuurFout("De lichtkrant heeft even geen geheugen vrij"); return; }
  spel->begin(soort, esp_random());
  if (spel->spelers() == 1) spelTopLees(soort, spel->top);
  memset(spelId, 0, sizeof(spelId));
  for (int i = 0; i < WS_MAX; i++) spelWie[i] = -1;
  spelWeg = false;
  spelPauze = 0;
  spelFaseWas = SF_WACHT;
  spelVersie = 0;
  spelInvoer = spelSinds = spelLeeg = spelEr[0] = spelEr[1] = millis();
  spelWs->begin(spelBericht, millis());
  if (info == I_VERBONDEN) info = I_GEEN;  // net opgestart: meteen het spel laten zien
  schermOpnieuw = true;
  apiSpelStand();
}
void apiSpelStop() {
  spelWeg = true;
  stuurOk();
}
const Route ROUTES_SPEL[] = {
  {"/spel", HTTP_GET, paginaSpel, nullptr},
  {"/papa/spel", HTTP_GET, paginaSpel, nullptr},
  {"/api/spel", HTTP_GET, apiSpelStand, nullptr},
  {"/api/spel/start", HTTP_POST, apiSpelStart, nullptr},
  {"/api/spel/stop", HTTP_POST, apiSpelStop, nullptr},
};
