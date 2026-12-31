/*
  P2000-lichtkrant - stap 3: DE ECHTE LICHTKRANT (128x64, 4 panelen in 2x2)
  ------------------------------------------------------------
  Haalt elke 30 seconden de P2000-feed op en toont meldingen voor
  's-Hertogenbosch/Den Bosch/Rosmalen, en Lifeliner-inzetten in Brabant-Noord.
  Geen melding? Dan een gedimde klok met datum en het aantal meldingen van vandaag.

  Wat zit erin:
  - Hoofdbron (RSS) en reservebron (p2000-online.net). Werkt de hoofdbron niet,
    dan schakelt hij vanzelf over. Werkt geen van beide: "GEEN VERBINDING".
  - Eén melding tegelijk. Volgorde: MMT voor een A0 > A0/reanimatie > MMT >
    A1/P1 > A2/P2 > B1/P3 > B2 > rest. Een hogere melding gaat er meteen overheen.
  - Weergaveduur: 60 seconden. Staat er iets in de wachtrij, dan 30 seconden;
    een nieuwe melding na 30 seconden gaat meteen.
  - Zoemer (piëzo 35 mm, Tinytronics 000887). Nachtmodus 23:00-07:00: GEEN geluid (scherm blijft even fel, 9 dec).
  - Lichtsensor (LDR) past de helderheid aan het licht in de kamer aan.
  - Draadloos updaten (OTA) met wachtwoord: in de Arduino IDE verschijnt "lichtkrant" als netwerkpoort,
    of upload een .bin-bestand in de telefoon-app (Instellingen > Software bijwerken).
  - Versie 5.0 (10 dec), alles aan/uit in de app: verjaardag met Happy Birthday, dagoverzicht om 22:00
    (en in de app), jaarteller Lifeliner en A1 met record, weer onder de klok (Open-Meteo), rode nachtklok,
    helderheid volgt de zon, slimme stilte (telefoon niet thuis / tv aan), pushberichten op de iPhone
    laatste melding herhalen, zelftest en
    opstartanimatie, brandweer- en politievoertuig en Lifeliner-helikopter, vuurwerk op 1 januari 00:00.
  - Versie 5.2 (13 dec): emoji in eigen berichten (35 pixel-emoji, Emoji.h), meer klokthema's en zelf
    thema's maken (kleurverloop, regenboog, om en om), digitale cijfers, en een achtergrond op de klok
    die het echte weer volgt: regen, sneeuw, wolken, onweer met bliksem, mist, zon, sterren (WeerAnim.h).
  - Versie 5.4 (13 dec): rollende letters op de klok: verandert de tijd, de datum of de regel onderaan, dan rollen de
    oude letters omhoog weg en komen de nieuwe van onderen binnen (0,45 s). Bij de tijd rollen alleen de tekens die veranderen.
  - Bewaking: loopt de code vast of is de wifi/feed lang weg, dan start hij vanzelf opnieuw.
  - Telefoon-app: open http://lichtkrant.local (of het IP-adres op het opstartscherm) op je telefoon
    in hetzelfde wifi. Daar: eigen berichten met een deuntje op het scherm zetten, helderheid, geluid,
    volume, geluid per soort melding, hoe lang een melding blijft staan, eigen melodieën, wifi.
    Alles wordt meteen bewaard en gebruikt, zonder herstart.
  - Wifi instellen zonder code: lukt verbinden niet (of is er nog geen wifi ingesteld), dan zet de
    lichtkrant een eigen wifi aan ("Lichtkrant-xxxx"). Verbind je telefoon daarmee; de instelpagina
    opent vanzelf (of ga naar 192.168.4.1). Het scherm laat zien wat je moet doen.
  - Opstartscherm: "verbinden met ...", daarna het adres (lichtkrant.local en het IP-adres).

  Bibliotheken: "ESP32 HUB75 LED MATRIX PANEL DMA Display" (mrcodetastic, 3.x)
                en "Adafruit GFX Library". De rest zit in de ESP32-boardpakket.
  Board:        "ESP32 Dev Module".

  Bestanden in deze map: Meldingen.h (feed lezen en filteren), Scherm128.h (vier panelen = 128x64),
  Geluid.h (melodieën op de zoemer), Emoji.h (pixel-emoji), WeerAnim.h (weer op de achtergrond), Pagina.h (de telefoon-app, ingepakt; gemaakt uit
  telefoon-app/index.html met telefoon-app/maak_pagina.py, niet met de hand aanpassen).

  Partition Scheme: "Minimal SPIFFS (1.9MB APP with OTA)" (anders past hij niet).

  LET OP: deze code is NIET fysiek getest. De versie met de telefoon-app is ook nog niet met de
  echte ESP32-compiler gecompileerd (alleen gecontroleerd met de echte bibliotheekbestanden en een
  gewone computercompiler). Het filter (Meldingen.h) is wel getest op echte feedtekst.
*/

#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <lwip/sockets.h>
#include <lwip/netdb.h>
#include <fcntl.h>
#include <errno.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <esp_system.h>
#include <nvs.h>
#include <Update.h>
#include <HTTPUpdate.h>
#include <esp_ota_ops.h>
#include <DNSServer.h>
#include <time.h>
#include <esp_log.h>
#include <esp_rom_sys.h>
#include <esp_core_dump.h>  // 5.42: na een crash de plek (PC en terugkeeradressen) uit het flashgeheugen lezen
#include <esp_heap_caps.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include "Scherm128.h"
#include "Tijd.h"      // versie 5.54: tijdsommen die tegen twee kernen kunnen
#include "Meldingen.h"
#include "Geluid.h"
#include "Aanwezig.h"  // versie 5.62: is de telefoon op de wifi?
#include "Pagina.h"
#include "Emoji.h"     // versie 5.2
#include "Effecten.h"  // versie 5.46: vuurwerk, confetti, ballonnen, emoji-regen en meer
#include "Jarigen.h"    // versie 5.62: meer verjaardagen
#include "Laatste.h"   // versie 5.22: overzichtsscherm laatste meldingen
#include "Rijtijden.h"  // versie 5.28: vooraf uitgerekende rijtijden per plaats
#include "Posten.h"     // versie 5.26: posten voor de geschatte aanrijtijd
#include "Nood.h"      // versie 5.20: AMBER Alert, Vermist Kind Alert en NL-Alert
#include "WeerAnim.h"  // versie 5.2
#include "ThemaAnim.h"
#include "Indeling.h"
#include "Vrij.h"  // versie 5.64: bewegende klokthema's
#include "Buien.h"     // versie 5.52: buienalarm (Buienradar)
#include "WeerCode.h"  // versie 5.52: code geel, oranje en rood van het KNMI
#include "Muziek.h"    // versie 5.52: het nummer dat op Spotify speelt
#include "MuziekBeeld.h"  // versie 5.57: hoe dat op het scherm staat (plaat, albumhoes of onder de klok)
#include "Hoes.h"
#include "Nieuws.h"      // versie 5.61: nieuwskoppen
#include "MuziekWeek.h"  // versie 5.61: meest gespeelde artiest en nummer van de week
#include "Thuis.h"       // versie 5.61: komt de telefoon net thuis?
#include "KlokKleur.h"   // versie 5.61: de klok in de kleur van de muziek
#include "Extra.h"     // versie 5.52: pagina voor /teken en /foto (extra-app/maak_extra.py)
#include "Geheugen.h"
#include "Routes.h"    // versie 5.61: de adressen van de webserver
#include <new>
#include "Herstart.h"  // versie 5.60: waarom hij opnieuw opstartte, in gewone taal
#include "Bouw.h"      // bouwnummer: GitHub vult dit zelf in (versie 5.3)

#define VERSIE "5.88 (31 dec)"

uint8_t diagBits = 0;  // diagnose-schakelaars, zie bij dnsVoor

// ---------- Automatisch bijwerken (versie 5.3) ----------
// GitHub bouwt bij elke wijziging zelf een nieuwe versie en zet die hier neer. De lichtkrant kijkt elke nacht
// tussen 03:00 en 04:00 (of als je in de app op "Nu op update controleren" drukt) of er een hoger bouwnummer is.
const char *UPDATE_ADRES = "https://github.com/gmfhw9882z-code/Lichtkrant-/releases/latest/download/";

// ---------- Wifi ----------
// Hoeft niet meer: je kunt de wifi ook via de telefoon instellen (zie boven). Vul je het hier wel in,
// dan gebruikt hij dit zolang er via de telefoon nog niets is ingesteld.
const char *WIFI_NAAM       = "JOUW_WIFI_NAAM";
const char *WIFI_WACHTWOORD = "JOUW_WIFI_WACHTWOORD";

// Wachtwoord voor draadloos updaten (zelf iets verzinnen; de IDE vraagt erom bij uploaden).
// Dit is het beginwachtwoord: daarna kun je het in de telefoon-app veranderen (Software bijwerken).
const char *OTA_WACHTWOORD = "kies-een-wachtwoord";

const char *TIJDZONE   = "CET-1CEST,M3.5.0,M10.5.0/3";
const char *NTP_SERVER = "pool.ntp.org";

// ---------- Feeds ----------
const char *BRON_HOOFD   = "http://p2000.brandweer-berkel-enschot.nl/rss.asp";
const char *BRON_RESERVE = "https://www.p2000-online.net/p2000.py?aantal=30";
const uint32_t OPHAAL_MS = 30000;            // nooit vaker dan elke 30 seconden
const uint32_t GEEN_VERBINDING_MS = 120000;  // 2 minuten niets = "GEEN VERBINDING"
const uint32_t HOOFD_OPNIEUW_MS = 600000;    // op de reserve: elke 10 minuten de hoofdbron proberen

// ---------- Weergaveduur (9 dec): standaard 60 s, 30 s als er iets wacht. Instelbaar via de telefoon.
const uint8_t  MAX_LEEFTIJD_MIN = 5;  // oudere meldingen niet meer tonen (bij opstarten/overschakelen)

// ---------- Paneel (zelfde als de tafeltest) ----------
#define PANEEL_BREED 64
#define PANEEL_HOOG  32
#define PANEEL_KETEN  4
#define KETTING_OMGEKEERD false
#define ONDER_GEDRAAID    true
#define R1_PIN 25
#define G1_PIN 26
#define B1_PIN 27
#define R2_PIN 14
#define G2_PIN 12
#define B2_PIN 13
#define A_PIN  23
#define B_PIN  19
#define C_PIN   5
#define D_PIN  17
#define E_PIN  -1
#define LAT_PIN 4
#define OE_PIN 15
#define CLK_PIN 16

// ---------- Zoemer en lichtsensor ----------
#define ZOEMER_PIN 32   // piëzo: + naar GPIO 32, - naar GND
#define LICHT_PIN  34   // TEMT6000-lichtsensor: VCC naar 3V3, GND naar GND, SIG/OUT naar GPIO 34
#define LICHT_VOL  1500 // sensorwaarde (0-4095) waarbij het scherm op volle sterkte mag; de waarde
                        // staat op de instellingenpagina, pas hem aan als het scherm te donker/fel is

// Eén 5V 4A-adapter voor vier panelen (+ ESP32): helderheid nooit boven 96 van 255.
#define MAX_HELDER 96

// ---------- Instellingen (aan te passen via de telefoon, bewaard in het geheugen) ----------
#define MAX_MELODIE 600   // tekens per melodie (RTTTL)
struct Instellingen {
  uint8_t helderMelding = 96;   // max 96: één 5V 4A-adapter voor vier panelen
  uint8_t helderRust = 15;
  uint8_t nachtBegin = 23;
  uint8_t nachtEind = 7;
  bool geluid = true;           // geluid bij meldingen (eigen berichten spelen altijd hun deuntje)
  bool lichtsensor = true;
  uint8_t volume = 8;           // 1-10
  uint16_t duurLang = 60;       // seconden, niets in de wachtrij
  uint16_t duurKort = 30;       // seconden, wel iets in de wachtrij
  uint8_t klokThema = 0;        // 0 oranje, 1 wit, 2 blauw, 3 groen, 4 rood, 5 paars, 6 eigen kleur,
                                // 7 regenboog, 8 zonsondergang, 9 ijs, 10 kerst, 11 neon, 12-15 eigen thema 1-4, 16-31 (16-23 met versiering)
  uint8_t klokStijl = 0;        // 0 gewone cijfers, 1 digitaal (zeven streepjes) (versie 5.2)
  uint8_t achtergrond = 0;      // 0 het weer, 1-10 levende achtergrond (ThemaAnim.h, versie 5.64)
  char volgorde[5] = INDELING_GEWOON;  // klokscherm: K klok, D datum, W weer, R onderste regel (5.75)
  uint8_t uitlijn[4] = {1, 1, 1, 1};   // per onderdeel (klok, datum, weer, regel): 0 links, 1 midden, 2 rechts
  uint8_t weerPlek = 0;                // 0 eigen rij, 1 links naast de klok, 2 rechts naast de klok
  char vrij[VRIJ_LANG] = "";           // zelf geplaatst (Vrij.h, 5.80); leeg = de indeling hierboven
  bool regelAan = true;                // de wisselende onderste regel (waarschuwingen en nieuws komen altijd)
  uint8_t achterDim = 0;               // achtergrond: 0 vol, 1 half, 2 zacht
  uint8_t stadAan = TA_AAN_ALLES;      // wat er in de skyline en op het strand leeft (ThemaAnim.h, 5.79)
  bool skylineZwart = false;    // bij de skyline: zwart achter de gebouwen in plaats van de lucht (5.72)
  bool weerAnim = true;         // achtergrond volgt het weer (versie 5.2)
  bool rol = true;              // een nieuwe melding draait in beeld alsof het scherm een rol is (5.77, was splitflap)
  char eigenThema[4][40] = {"", "", "", ""};  // "effect,#tijd,#tijd2,#datum,naam" (versie 5.2)
  bool klokGroot = false;       // grote cijfers in rust
  char klokEigen[8] = "#ffaa3c"; // eigen klokkleur (thema 6), "#rrggbb"
  bool striping = false;        // striping van de dienst in de lege hoeken van een melding
  bool ambuRijdt = true;        // ambulance rechtsonder bij ambulancemeldingen (staat stil, lijkt te rijden)
  char geluidSoort[4][MAX_MELODIE + 1];  // 0 = A0/reanimatie, 1 = MMT, 2 = A1/P1, 3 = rest
  // versie 5.0
  bool vjAan = false;           // verjaardagen (de lijst zelf staat in jarigen[])
  bool pushAan = false;         // bediening onderweg: Seinpost stuurt opdrachten via ntfy.sh
  char pushTopic[48] = "";
  bool seizoen = true;          // seizoensklok: groet met kerst en oud en nieuw, aftellen tot kerst (sinds 5.56 geen sneeuw meer)
  bool weerAan = true;          // weer onder de klok
  bool jaarAan = true;          // jaarteller en record onder de klok
  bool cyclus = true;           // elke minuut: 20 s klok, 20 s laatste meldingen, 20 s klok (5.19)
  bool radar = true;            // Lifeliner: radar met richting vanaf huis
  bool stilDienst[5] = {false, false, false, false, false};  // geen zoemer voor deze dienst (AMBU, BRW, POL, MMT, MELD)
  bool nachtRood = false;       // 's nachts een gedimde rode klok (los van "stil 's nachts")
  bool overzicht = true;        // dagoverzicht om 22:00 op het scherm
  bool zonVolgen = true;        // helderheid volgt zonsopkomst en -ondergang
  bool opstartAnim = true;      // ambulance rijdt het scherm op bij het aanzetten
  bool zelftestAan = true;      // alle leds en kleuren testen bij het aanzetten
  bool voertuigen = true;       // brandweer- en politievoertuig in de lege hoek
  bool heli = true;             // Lifeliner-helikopter (vliegt over het scherm + in de hoek)
  bool vuurwerk = true;         // vuurwerk op 1 januari om 00:00
  bool stilAfwezig = false;     // geen geluid als je telefoon niet thuis is
  bool gasten = true;           // gastenportaal op /gast (5.82)
  char telIp[16] = "";
  char otaPw[33] = "";          // wachtwoord voor updaten (Arduino IDE en app)
  bool autoUpdate = true;       // elke nacht zelf bijwerken vanaf GitHub (versie 5.3)
  bool noodAmber = true;        // AMBER Alert (versie 5.20)
  uint8_t noodVermist = 1;      // Vermist Kind Alert van Burgernet: 0 uit, 1 in mijn omgeving, 2 heel Nederland
  uint8_t noodNl = 1;           // NL-Alert: 0 uit, 1 in mijn omgeving (binnen 10 km), 2 heel Nederland
  bool noodNacht = false;       // noodmeldingen laten 's nachts ook geluid horen
  // versie 5.52
  bool buiAan = false;          // buienalarm: standaard uit (extra netwerkverkeer) zolang de lwIP-crash niet is opgelost
  uint8_t buiVooraf = 15;       // zoveel minuten van tevoren een groot scherm (5-60)
  bool buiPiep = false;         // piepje bij een bui of een nieuwe weerwaarschuwing
  bool codeAan = false;         // weerwaarschuwingen van het KNMI: standaard uit, om dezelfde reden
  uint8_t codeVanaf = 1;        // 1 vanaf geel, 2 vanaf oranje, 3 alleen rood
  bool reaAan = true;           // dagen zonder reanimatie in de wisselregel
  bool muziekLijn = true;       // Spotify op het scherm (werkt pas na koppelen)
  uint8_t muziekStijl = 0;      // 0 = onder de klok, 1 = draaiende plaat, 2 = albumhoes (5.57), 3 = om en om plaat en hoes (5.59)
  // versie 5.61
  bool welkomAan = true;        // korte groet als je telefoon thuiskomt (werkt pas als telIp bekend is)
  char welkomNaam[24] = "";     // leeg = alleen "WELKOM THUIS"
  bool muziekKleur = true;      // speelt er muziek onder de klok, dan krijgt de klok de kleur van de albumhoes
  bool weekAan = true;          // op zondag je meest gespeelde artiest en nummer
  bool nieuwsAan = true;        // af en toe een nieuwskop langs de onderste regel
  // versie 5.62: zelf aan te passen
  uint8_t wegNa = 10;           // "weg" als de telefoon zo lang niet gezien is (2-30 minuten)
  uint8_t overgang = 4;         // nieuw beeld: 0 meteen, 1 schuiven, 2 oplossen, 3 vegen, 4 om en om
  uint8_t schuifStand = 3;      // snelheid van schuivende tekst, 1-5
  uint16_t klokSec = 60;        // klok en overzicht om en om: zo lang de klok
  uint8_t overzichtSec = 0;     // en zo lang de laatste meldingen (0 = geen overzicht)
  uint8_t wisselSec = 6;        // de onderste regel wisselt om de zoveel seconden
  uint8_t datumStijl = 0;       // 0 lang, 1 kort, 2 geen datum
  bool knipper = false;         // knipperende dubbele punt
  uint8_t helderNacht = 0;      // helderheid van de klok 's nachts, 0 = vanzelf
  bool horror = true;           // horrormomenten tussen 00:00 en 04:00 (5.70)
  bool nachtUit = false;        // scherm uit 's nachts (meldingen en berichten blijven)
  char kleurDienst[5][8] = {"", "", "", "", ""};  // AMBU, BRW, POL, MMT, MELD; leeg = standaard
  char regel[3][41] = {"", "", ""};  // eigen regels onder de klok; {25-12} = dagen tot die datum
  int8_t fx[7] = {-1, -1, -1, EF_CONFETTI, -1, -1, -1};  // effect bij A0, MMT, GRIP, jarig, thuiskomst, heel uur, eigen bericht
} inst;

Jarige jarigen[MAX_JARIG];
uint8_t nJarig = 0;
uint32_t thuisLaatst = 0;  // laatste keer dat de telefoon antwoordde; 0 = sinds het aanzetten nog niet
uint8_t telMac[6];
bool telMacBekend = false;

// Standaardgeluiden (zelfde piepjes als eerst). Zelfde teksten als in de telefoon-app.
const char *STANDAARD_GELUID[4] = {
    "Piep:d=4,o=7,b=150:e,8p,e,8p,e",   // drie lange piepen
    "Sirene:d=4,o=7,b=240:d,f#,d,f#",   // twee tonen
    "Kort2:d=8,o=7,b=200:e,16p,e",      // twee korte piepen
    "Kort1:d=16,o=7,b=125:e"};          // één korte piep

// Eigen melodieën (8 plekken), favorieten (8) en ingeplande berichten (6). Staan alleen in het
// geheugen dat blijft bewaard (Preferences); worden pas gelezen als ze nodig zijn (scheelt werkgeheugen).
#define MAX_EIGEN 8
#define MAX_FAV 8
#define MAX_PLAN 6
enum PlanModus : uint8_t { P_UIT = 0, P_EENMALIG = 1, P_ELKE_DAG = 2, P_ELK_JAAR = 3, P_ELKE_WEEK = 4 };  // 4: elke week op de weekdag van de gekozen datum (5.20)
struct Plan { uint8_t modus; uint16_t jaar; uint8_t maand, dag, uur, minuut; };
Plan plan[MAX_PLAN];
int laatstePlanMinuut = -1;

// Eigen bericht van de telefoon
struct Bericht {
  bool actief = false;
  char tekst[104];
  char kleur[12];       // "#rrggbb" of "regenboog"
  bool regenboog = false;
  uint16_t k565 = 0;
  uint32_t start = 0;
  uint32_t duurMs = 0;  // 0 = tot je op stoppen drukt
  uint8_t stijl = 0;    // hoe het verschijnt (Stijlen.h, 5.66)
} bericht;
Speler speler;

// Opmaak van een eigen bericht (hier bovenaan, zodat de Arduino IDE het type kent)
struct Opmaak {
  uint8_t sz = 2;
  uint8_t n = 0;
  char r[8][22];
  bool schuif = false;
};
enum Inhoud { S_RUST, S_MELDING, S_BERICHT, S_INSTELMODUS, S_INFO, S_FEEST, S_NOOD, S_EFFECT, S_VRIJ, S_KAART, S_TEKENING, S_MUZIEK, S_YUKI, S_BADGE, S_QR, S_STEM, S_SPEL };
void spelLus();  // SpelHal.h
bool spelZichtbaar();
void tekenSpel(uint32_t nu, bool alles);

// Staan verderop in dit bestand (de Arduino IDE regelt dit ook zelf, maar zo is het duidelijk)
void gastHost();  // Gast.h
void gastStap(uint32_t nu);
bool gastTekstBezig();
bool gastFotoBezig();
void tekenGastFoto();
bool gastQr();
void tekenGastQr(bool alles);
bool gastStem();
bool gastMag(uint32_t nu);
void tekenStem(bool alles);
void gastAftelStrook(bool alles);
struct Melding;
void telMelding(const Melding &m);
void badgesMelding(const Melding &m);  // Badges.h
void badgesLaad();
bool badgeNu(uint32_t nu);
void tekenBadge(bool alles);
void tekenStijl(uint32_t nu, bool alles);  // Stijlen.h
void apiBadges();
void apiBadgeToon();
bool niemandThuis();
void fxStart(int welke);
void zetDienstKleuren();
uint16_t kleurVanHex(const char *h);
float zonFactor();
bool nachtRoodNu();
void controleerTellingDag();
int16_t tekstBreedte(const char *s, uint8_t sz);
void tekst(const char *s, int16_t x, int16_t y, uint8_t sz, uint16_t kleur);
void inMidden(const char *s, int16_t y, uint8_t sz, uint16_t kleur);
uint16_t regenboogKleur(int i, uint32_t nu);
extern bool testBezig;
bool haalWeer();
void controleerAanwezig();
void aanwezigTussendoor();
void bewaarMac();
void schoonTekst(char *doel, const String &bron, size_t n);
// versie 5.52, staan in Extras.h
void extrasNet();
void wachtRonde(uint32_t ms);
void muziekTussendoor();
void reaGebeurt();
bool reaRegel(char *b, size_t n);
bool dringendeRegel(uint32_t wissel, char *b, size_t n, uint16_t &kleur, bool &dringend);
void muziekRustRegel(int16_t y, uint16_t kleur, bool rood, const char *dringend, uint16_t kDringend, bool strook);
void extrasStatus(String &o);
void yukiStatus(String &o);
void yukiStap(uint32_t nu, Inhoud in);
void yukiTeken(uint32_t nu);
void yukiStop();
void yukiPost();
void yukiRoutes();
extern bool mzToon, mzStaat;
// versie 5.61, staan in Extras2.h
void welkomKijk(bool er);
bool nieuwsLoopt();
int aftelNu();  // 0 = niet, 1 = minuten, 2 = de laatste minuut (5.81)
int aftelTien();  // de laatste 10 seconden: 10..1, anders 0
void tekenTien(int n, uint32_t nu, bool alles);
void yukiFeest(int16_t x0, uint32_t ms, bool alles);
bool nieuwsBeurt(uint32_t nu, bool wisselt);
void nieuwsRegel(int16_t y, uint16_t kleur, int rand, bool strook);
bool nieuwsStap(uint32_t nu);
bool klokKleurStap(uint32_t nu);
void klokOnthoud(const char *tijd, int16_t yTijd, uint8_t sz, const char *datum, int16_t yDatum, uint8_t szDatum, int16_t xDatum);
void herstartMet(const char *reden);
void bewaarReden(const char *reden);
volatile uint32_t lusHartslag = 0;  // laatste ronde van loop(): blijft het beeld 2 minuten hangen, dan herstart de feed-taak (5.55)
// Afstandsbediening via ntfy (versie 5.12): de feed-taak leest opdrachten van het onderwerp "<pushonderwerp>-bed"
// en voert ze uit als gewone aanroep van de eigen web-API (zie voerAfstandUit). Eén lijst met toegestane paden.
String afstandVorigeId = "";
uint32_t afstandVolgende = 0;
uint8_t afstandLaatste = 0;  // 0 = nog niets uitgevoerd, 1 = gelukt, 2 = mislukt (voor /api/status)

Filter filter;
// Geen gedeelde Preferences meer (13 dec, codecontrole): de feed-taak en loop() bewaarden soms tegelijk iets
// en dan ging een van de twee mis. Elke functie die iets bewaart of leest, maakt nu zijn eigen exemplaar.

const char *STANDAARD_PLAATSEN = "'s-Hertogenbosch\nDen Bosch\nRosmalen";
const char *STANDAARD_REGIO =
    "'s-Hertogenbosch, Den Bosch, Rosmalen, Empel, Vught, Cromvoirt, Helvoirt, Haaren, Heusden, Drunen, "
    "Vlijmen, Nieuwkuijk, Sint-Michielsgestel, Berlicum, Middelrode, Oss, Berghem, Ravenstein, Uden, Volkel, "
    "Veghel, Erp, Schijndel, Sint-Oedenrode, Heesch, Nistelrode, Heeswijk-Dinther, Boekel, Cuijk, Haps, Grave, "
    "Boxmeer, Sint Anthonis, Mill";
const char *STANDAARD_LL = "0923993, 1420059, 0120901";

// ---------- Scherm ----------
MatrixPanel_I2S_DMA *dma = nullptr;
Scherm128 *scherm = nullptr;
uint16_t KLEUR[5], WIT, GRIJS, ZWART, ROOD, KLOK, DATUM, GROEN, GEEL;
uint16_t STRIP[3][3];  // striping per dienst: kleur auto, baan boven, baan onder

// ---------- Gedeelde toestand (feed-taak en scherm) ----------
SemaphoreHandle_t slot;
#define MAX_WACHT 8
Melding huidig;
bool heeftHuidig = false;
uint32_t huidigStart = 0;
Melding wacht[MAX_WACHT];
int nWacht = 0;
uint32_t volgnr = 0;
volatile bool schermOpnieuw = true;

uint32_t gezien[64];        // sleutels van meldingen die al verwerkt zijn
int gezienPos = 0;
int tellerVandaag = 0;
int tellerDag = -1;

volatile int bron = 0;                 // 0 = hoofdbron, 1 = reservebron
volatile uint32_t laatsteSucces = 0;
volatile bool ooitSucces = false;
uint32_t opReserveSinds = 0;
int foutenHoofd = 0;

// ---------- Laatste meldingen (voor de instellingenpagina) ----------
#define MAX_LOG 50
// Kleiner dan een hele Melding, zodat er 50 in passen zonder veel werkgeheugen
struct LogRegel {
  uint32_t wanneer;  // tijdstempel (0 = tijd nog onbekend)
  uint8_t dienst;
  char prio[4];
  char tijd[6];
  char plaats[32];
  char eenheden[48];
  char omschrijving[80];
};
WoordLijst<LogRegel, MAX_LOG> logboek;  // 5.55: in het woordgeheugen (Geheugen.h), scheelt 9 kB gewoon geheugen
int logN = 0, logPos = 0;

// ---------- Bewaking (watchdog) ----------
// Spoor voor crashes (5.31): in het RTC-geheugen (overleeft een crash-herstart) staat waar lus en feed-taak waren,
// hoe lang de lichtkrant aan stond en hoe weinig stapelruimte er nog was. Bij het opstarten komt dat in "herstarts".
#define RTC_MAGIE 0x5eed5eedUL
RTC_NOINIT_ATTR uint32_t rtcMagie;
RTC_NOINIT_ATTR volatile uint8_t rtcLus, rtcFeed, rtcPad;  // rtcPad (5.37): welk verzoek de webserver bezig was (100 = in de server zelf)
RTC_NOINIT_ATTR volatile uint32_t rtcMinuten, rtcStapelLus, rtcStapelFeed;
// 5.48: de laatste drie regels die de chip zelf afdrukte (ROM-printf, bv. "CORRUPT HEAP: ..." of de assert-tekst). Overleeft een crash.
RTC_NOINIT_ATTR char rtcRegels[3][80];
RTC_NOINIT_ATTR volatile uint8_t rtcRegelN;
RTC_NOINIT_ATTR char rtcReden[64];  // 5.60: waarom hij zelf herstart; dit lukt ook als het geheugen op is
TaskHandle_t feedHandle = nullptr;
volatile uint32_t feedHartslag = 0;              // feed-taak zet hier de tijd van zijn laatste ronde
const uint32_t FEED_VAST_MS = 5UL * 60 * 1000;   // 5 minuten geen ronde = vastgelopen
const uint32_t WIFI_WEG_MS = 10UL * 60 * 1000;   // 10 minuten geen wifi = opnieuw starten
uint32_t wifiWegSinds = 0;
volatile bool otaBezig = false;
// automatisch bijwerken (versie 5.3)
char herstartLaatste[100] = "";  // reden van de herstart hiervoor (door de firmware zelf gezet)
char herstartLog[160] = "";      // laatste herstarten, nieuwste voorop
HerstartStand herstartStand = {};  // 5.60: wat de app nog moet laten zien, tot je op Begrepen tikt
bool herstartTijdOpen = false;     // deze start staat daarin, maar de klok liep nog niet
char crashInfo[220] = "";        // 5.42: plek van de laatste crash (uit het coredump van de chip), blijft bewaard tot de volgende
char updInfo[72] = "nog niet gekeken";
// Uitslag van de laatste update (5.23): 0 = geen update gezien, 1 = nieuwe versie in proeftijd, 2 = goedgekeurd,
// 3 = teruggedraaid naar de vorige versie. Bewaard in NVS, zodat de app en de lichtkrant het ook na een herstart tonen.
uint8_t updSoort = 0;
char updUitslag[64] = "";
int updVan = 0;                // bouw waar we vandaan kwamen
unsigned long updUitslagMs = 0;  // millis() op het moment dat de uitslag bekend werd
volatile bool updVraag = false;   // knop in de app
volatile bool updBezig = false;
int updDag = -1;                  // dag van het jaar waarop 's nachts al gekeken is

// ---------- Wifi en instelmodus ----------
// WP_ i.p.v. W_: W_OK bestaat al in <unistd.h> (esp32-core 4.0)
enum WifiPoging { WP_GEEN, WP_BEZIG, WP_OK, WP_MISLUKT };
WifiPoging wifiPoging = WP_GEEN;
bool pogingStil = false;         // opnieuw proberen op de achtergrond (niets op het scherm)
String wifiSsid, wifiPw;         // het netwerk dat werkt (bewaard)
String nieuwSsid, nieuwPw;       // het netwerk dat we nu proberen
uint32_t pogingStart = 0;
bool apModus = false;            // eigen wifi "Lichtkrant-xxxx" staat aan
uint32_t apUitOm = 0;            // eigen wifi uitzetten op dit moment (0 = niet)
uint32_t apVolgendePoging = 0;
bool netwerkGestart = false;     // OTA en lichtkrant.local gestart
char apNaam[20];
DNSServer dns;
const IPAddress AP_IP(192, 168, 4, 1);

// Tijdelijk scherm (verbonden / mislukt), gaat voor alles
enum Info { I_GEEN, I_VERBONDEN, I_MISLUKT };
// Typen die in functiekoppen voorkomen staan hier, boven de eerste functie: de Arduino IDE zet de
// automatische prototypes voor de eerste functie, en daar moeten deze typen al bekend zijn.
struct TijdNu { bool ok; int jaar, maand, dag, uur, min, sec, wdag, ydag; };
struct DagTelling { long datum; uint16_t tot, dienst[5], a0, a1; };
struct JaarTelling { int jaar; uint16_t mmt, a1; uint16_t recA1, recMmt; long recA1Dag, recMmtDag; };
struct Vonk { float x, y, vx, vy; uint8_t kleur; int16_t leven; };
struct ThemaDef { uint8_t t1[3], t2[3], dat[3]; uint8_t effect; uint8_t deco; };  // klokthema (versie 5.2), deco = versiering (5.6)
struct RolItem { char huidig[32]; char oud[32]; uint32_t start; };  // rollende letters (versie 5.4)
struct WeerSnap { int code, temp, kans; };  // wat de weerregel toont (kans 0 = niet getoond), voor het rollen (5.23)
Info info = I_GEEN;
uint32_t infoTot = 0;

// ===================================================================== tijd

bool tijdGeldig() { return time(nullptr) > 1700000000; }

bool isNacht() {
  if (!tijdGeldig()) return false;
  time_t nu = time(nullptr);
  struct tm t;
  localtime_r(&nu, &t);
  int u = t.tm_hour;
  if (inst.nachtBegin == inst.nachtEind) return false;
  if (inst.nachtBegin > inst.nachtEind) return u >= inst.nachtBegin || u < inst.nachtEind;
  return u >= inst.nachtBegin && u < inst.nachtEind;
}

// Hoeveel minuten geleden was "hh:mm"? (-1 = onbekend)
int minutenGeleden(const char *hhmm) {  // -1 = onbekend (klok nog niet gezet)
  if (!tijdGeldig()) return -1;
  time_t nu = time(nullptr);
  struct tm t;
  localtime_r(&nu, &t);
  return minutenSinds(t.tm_hour * 60 + t.tm_min, hhmm);
}

// ===================================================================== instellingen

void laadInstellingen() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  prefs.begin("lichtkrant", true);
  diagBits = prefs.getUChar("dg", 0);
  inst.helderMelding = prefs.getUChar("hm", 96);
  inst.helderRust = prefs.getUChar("hr", 15);
  inst.nachtBegin = prefs.getUChar("nb", 23);
  inst.nachtEind = prefs.getUChar("ne", 7);
  inst.geluid = prefs.getBool("gl", true);
  inst.lichtsensor = prefs.getBool("ls", true);
  inst.volume = prefs.getUChar("vo", 8);
  inst.duurLang = prefs.getUShort("dl", 60);
  inst.duurKort = prefs.getUShort("dk", 30);
  inst.klokThema = prefs.getUChar("kt", 0);
  if (inst.klokThema > 31) inst.klokThema = 0;
  inst.klokStijl = prefs.getUChar("ks", 0);
  inst.skylineZwart = prefs.getBool("az", false);
  { String v = prefs.getString("vg", INDELING_GEWOON); kopie(inst.volgorde, indelingGeldig(v.c_str()) ? v.c_str() : INDELING_GEWOON, sizeof(inst.volgorde)); }
  { uint8_t u = prefs.getUChar("ul", 0x55); for (int i = 0; i < 4; i++) inst.uitlijn[i] = min(2, (u >> (2 * i)) & 3); }
  inst.weerPlek = min<int>(2, prefs.getUChar("wp", 0));
  kopie(inst.vrij, prefs.getString("vp", "").c_str(), sizeof(inst.vrij));
  inst.regelAan = prefs.getBool("or", true);
  inst.achterDim = min<int>(2, prefs.getUChar("ab", 0));
  inst.achtergrond = prefs.getUChar("ag", 0);
  inst.stadAan = prefs.getUChar("sd", TA_AAN_ALLES) & TA_AAN_ALLES;
  if (inst.achtergrond > TA_AANTAL) inst.achtergrond = 0;
  inst.weerAnim = prefs.getBool("wn", true);
  inst.autoUpdate = prefs.getBool("au", true);
  inst.noodAmber = prefs.getBool("na", true);
  inst.noodVermist = prefs.getUChar("nv", 1);
  inst.noodNl = prefs.getUChar("nn", 1);
  inst.noodNacht = prefs.getBool("nz", false);
  inst.buiAan = prefs.getBool("br", false);
  inst.buiVooraf = prefs.getUChar("bm", 15);
  inst.buiPiep = prefs.getBool("bp", false);
  inst.codeAan = prefs.getBool("wc", false);
  inst.codeVanaf = prefs.getUChar("wg", 1);
  inst.reaAan = prefs.getBool("rt", true);
  inst.muziekLijn = prefs.getBool("mz", true);
  inst.muziekStijl = prefs.getUChar("mst", MB_KLOK);
  inst.welkomAan = prefs.getBool("wt", true);
  kopie(inst.welkomNaam, prefs.getString("wm", "").c_str(), sizeof(inst.welkomNaam));
  inst.muziekKleur = prefs.getBool("mk", true);
  inst.weekAan = prefs.getBool("mw", true);
  inst.nieuwsAan = prefs.getBool("nk", true);
  inst.wegNa = constrain(prefs.getUChar("wd", 10), 2, 30);
  inst.overgang = constrain(prefs.getUChar("ao", 4), 0, 4);
  inst.rol = prefs.getBool("sf", true);
  inst.schuifStand = constrain(prefs.getUChar("as", 3), 1, 5);
  inst.klokSec = constrain(prefs.getUShort("kd", 60), 10, 300);
  inst.overzichtSec = prefs.getUChar("od", 0);
  if (inst.overzichtSec) inst.overzichtSec = constrain(inst.overzichtSec, 5, 60);
  inst.wisselSec = constrain(prefs.getUChar("rw", 6), 3, 30);
  inst.datumStijl = constrain(prefs.getUChar("df", 0), 0, 2);
  inst.knipper = prefs.getBool("dp", false);
  inst.helderNacht = constrain(prefs.getUChar("nh", 0), 0, 60);
  inst.nachtUit = prefs.getBool("nx", false);
  inst.horror = prefs.getBool("ho", true);
  for (int i = 0; i < 5; i++) { char k[3] = {'c', (char)('0' + i), 0}; kopie(inst.kleurDienst[i], prefs.getString(k, "").c_str(), sizeof(inst.kleurDienst[i])); }
  for (int i = 0; i < 3; i++) { char k[3] = {'r', (char)('1' + i), 0}; kopie(inst.regel[i], prefs.getString(k, "").c_str(), sizeof(inst.regel[i])); }
  if (prefs.getBytesLength("fx") == sizeof(inst.fx)) prefs.getBytes("fx", inst.fx, sizeof(inst.fx));
  telMacBekend = prefs.getBytesLength("tm") == 6 && prefs.getBytes("tm", telMac, 6) == 6;
  if (inst.muziekStijl > MB_OM) inst.muziekStijl = MB_KLOK;
  for (int i = 0; i < 4; i++) {
    char k[3] = {'e', (char)('0' + i), 0};
    kopie(inst.eigenThema[i], prefs.getString(k, "").c_str(), sizeof(inst.eigenThema[i]));
  }
  inst.klokGroot = prefs.getBool("kg", false);
  inst.striping = prefs.getBool("st", false);
  inst.ambuRijdt = prefs.getBool("am", true);
  kopie(inst.klokEigen, prefs.getString("kk", "#ffaa3c").c_str(), sizeof(inst.klokEigen));
  inst.vjAan = prefs.getBool("va", false);
  inst.pushAan = prefs.getBool("pa", false);
  kopie(inst.pushTopic, prefs.getString("pt", "").c_str(), sizeof(inst.pushTopic));
  inst.seizoen = prefs.getBool("sz", true);
  inst.weerAan = prefs.getBool("wa", true);
  inst.jaarAan = prefs.getBool("ja", true);
  inst.nachtRood = prefs.getBool("nr", false);
  inst.cyclus = prefs.getBool("cy", true);
  inst.radar = prefs.getBool("ra", true);
  for (int i = 0; i < 5; i++) { char k[3] = {'x', (char)('0' + i), 0}; inst.stilDienst[i] = prefs.getBool(k, false); }
  inst.overzicht = prefs.getBool("ov", true);
  inst.zonVolgen = prefs.getBool("zv", true);
  inst.opstartAnim = prefs.getBool("oa", true);
  inst.zelftestAan = prefs.getBool("zt", true);
  inst.voertuigen = prefs.getBool("vt", true);
  inst.heli = prefs.getBool("hk", true);
  inst.vuurwerk = prefs.getBool("vw", true);
  inst.stilAfwezig = prefs.getBool("sa", false);
  inst.gasten = prefs.getBool("ga", true);
  kopie(inst.telIp, prefs.getString("ti", "").c_str(), sizeof(inst.telIp));
  kopie(inst.otaPw, prefs.getString("op", OTA_WACHTWOORD).c_str(), sizeof(inst.otaPw));
  char sleutel[6];
  for (int i = 0; i < 4; i++) {
    snprintf(sleutel, sizeof(sleutel), "s%d", i);
    String g = prefs.getString(sleutel, STANDAARD_GELUID[i]);
    kopie(inst.geluidSoort[i], g.c_str(), sizeof(inst.geluidSoort[i]));
  }
  String s = prefs.getString("pl", STANDAARD_PLAATSEN);
  kopie(filter.plaatsen, s.c_str(), sizeof(filter.plaatsen));
  s = prefs.getString("rg", STANDAARD_REGIO);
  kopie(filter.regio, s.c_str(), sizeof(filter.regio));
  s = prefs.getString("ll", STANDAARD_LL);
  kopie(filter.llcaps, s.c_str(), sizeof(filter.llcaps));
  tellerDag = prefs.getInt("td", -1);
  tellerVandaag = prefs.getInt("tl", 0);  // was "tv", maar onder die naam staat ook het tv-adres (13 dec)
  prefs.end();
  if (inst.helderMelding > MAX_HELDER) inst.helderMelding = MAX_HELDER;
  if (inst.volume < 1 || inst.volume > 10) inst.volume = 8;
  if (inst.duurLang < 10 || inst.duurLang > 300) inst.duurLang = 60;
  if (inst.duurKort < 5 || inst.duurKort > inst.duurLang) inst.duurKort = inst.duurLang < 30 ? inst.duurLang : 30;

  prefs.begin("wifi", true);
  wifiSsid = prefs.getString("s", "");
  wifiPw = prefs.getString("p", "");
  prefs.end();
  if (!wifiSsid.length() && strcmp(WIFI_NAAM, "JOUW_WIFI_NAAM") != 0) {  // nog niets via de telefoon: neem die uit de code
    wifiSsid = WIFI_NAAM;
    wifiPw = WIFI_WACHTWOORD;
  }
}

void bewaarWifi() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  prefs.begin("wifi", false);
  prefs.putString("s", wifiSsid);
  prefs.putString("p", wifiPw);
  prefs.end();
}

// Opslag-controle (5.33): lukte het bewaren in het instellingengeheugen (NVS, maar 20 kB)? Een put zonder
// geschreven bytes betekent mislukt, bijvoorbeeld omdat het geheugen vol is. Dan raken instellingen na een herstart kwijt.
int opslagFoutNu = 0;       // aantal mislukte puts in de laatste bewaarronde
uint32_t opslagFoutTotaal = 0;
inline void opslagCheck(size_t n) { if (!n) { opslagFoutNu++; opslagFoutTotaal++; } }
const char *GEHEUGEN_VOL = "opslaan mislukt: het geheugen van de lichtkrant is vol";
// Tekst bewaren en meteen kijken of dat lukte (leeg = wissen, dat geeft altijd 0 terug)
bool bewaarTekst(Preferences &p, const char *sleutel, const String &w) {
  if (p.putString(sleutel, w) || !w.length()) return true;
  opslagFoutTotaal++;
  return false;
}
inline void opslagTekst(Preferences &p, const char *sleutel, const String &w) { if (!bewaarTekst(p, sleutel, w)) opslagFoutNu++; }  // telt mee (5.54)
// Hooguit n bytes, zonder een letter met accent of een emoji doormidden te knippen
String kortUtf8(const String &s, unsigned n) {
  if (s.length() <= n) return s;
  while (n && ((uint8_t)s[n] & 0xC0) == 0x80) n--;
  return s.substring(0, n);
}
void bewaarInstellingen() {
  opslagFoutNu = 0;
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  prefs.begin("lichtkrant", false);
  opslagCheck(prefs.putUChar("hm", inst.helderMelding));
  opslagCheck(prefs.putUChar("hr", inst.helderRust));
  opslagCheck(prefs.putUChar("nb", inst.nachtBegin));
  opslagCheck(prefs.putUChar("ne", inst.nachtEind));
  opslagCheck(prefs.putBool("gl", inst.geluid));
  opslagCheck(prefs.putBool("ls", inst.lichtsensor));
  opslagCheck(prefs.putUChar("vo", inst.volume));
  opslagCheck(prefs.putUShort("dl", inst.duurLang));
  opslagCheck(prefs.putUShort("dk", inst.duurKort));
  opslagCheck(prefs.putUChar("kt", inst.klokThema));
  opslagCheck(prefs.putUChar("ks", inst.klokStijl));
  opslagCheck(prefs.putUChar("ag", inst.achtergrond));
  opslagCheck(prefs.putUChar("sd", inst.stadAan));
  opslagCheck(prefs.putBool("az", inst.skylineZwart));
  opslagCheck(prefs.putString("vg", inst.volgorde));
  opslagCheck(prefs.putUChar("ul", inst.uitlijn[0] | inst.uitlijn[1] << 2 | inst.uitlijn[2] << 4 | inst.uitlijn[3] << 6));
  opslagCheck(prefs.putUChar("wp", inst.weerPlek));
  opslagTekst(prefs, "vp", inst.vrij);
  opslagCheck(prefs.putBool("or", inst.regelAan));
  opslagCheck(prefs.putUChar("ab", inst.achterDim));
  opslagCheck(prefs.putBool("wn", inst.weerAnim));
  opslagCheck(prefs.putBool("au", inst.autoUpdate));
  opslagCheck(prefs.putBool("na", inst.noodAmber));
  opslagCheck(prefs.putUChar("nv", inst.noodVermist));
  opslagCheck(prefs.putUChar("nn", inst.noodNl));
  opslagCheck(prefs.putBool("nz", inst.noodNacht));
  opslagCheck(prefs.putBool("br", inst.buiAan));
  opslagCheck(prefs.putUChar("bm", inst.buiVooraf));
  opslagCheck(prefs.putBool("bp", inst.buiPiep));
  opslagCheck(prefs.putBool("wc", inst.codeAan));
  opslagCheck(prefs.putUChar("wg", inst.codeVanaf));
  opslagCheck(prefs.putBool("rt", inst.reaAan));
  opslagCheck(prefs.putBool("mz", inst.muziekLijn));
  opslagCheck(prefs.putUChar("mst", inst.muziekStijl));
  opslagCheck(prefs.putBool("wt", inst.welkomAan));
  opslagTekst(prefs, "wm", inst.welkomNaam);
  opslagCheck(prefs.putBool("mk", inst.muziekKleur));
  opslagCheck(prefs.putBool("mw", inst.weekAan));
  opslagCheck(prefs.putBool("nk", inst.nieuwsAan));
  opslagCheck(prefs.putUChar("wd", inst.wegNa));
  opslagCheck(prefs.putUChar("ao", inst.overgang));
  opslagCheck(prefs.putBool("sf", inst.rol));
  opslagCheck(prefs.putUChar("as", inst.schuifStand));
  opslagCheck(prefs.putUShort("kd", inst.klokSec));
  opslagCheck(prefs.putUChar("od", inst.overzichtSec));
  opslagCheck(prefs.putUChar("rw", inst.wisselSec));
  opslagCheck(prefs.putUChar("df", inst.datumStijl));
  opslagCheck(prefs.putBool("dp", inst.knipper));
  opslagCheck(prefs.putUChar("nh", inst.helderNacht));
  opslagCheck(prefs.putBool("nx", inst.nachtUit));
  opslagCheck(prefs.putBool("ho", inst.horror));
  for (int i = 0; i < 5; i++) { char k[3] = {'c', (char)('0' + i), 0}; opslagTekst(prefs, k, inst.kleurDienst[i]); }
  for (int i = 0; i < 3; i++) { char k[3] = {'r', (char)('1' + i), 0}; opslagTekst(prefs, k, inst.regel[i]); }
  opslagCheck(prefs.putBytes("fx", inst.fx, sizeof(inst.fx)));
  for (int i = 0; i < 4; i++) {
    char k[3] = {'e', (char)('0' + i), 0};
    opslagTekst(prefs, k, inst.eigenThema[i]);
  }
  opslagCheck(prefs.putBool("kg", inst.klokGroot));
  opslagCheck(prefs.putBool("st", inst.striping));
  opslagCheck(prefs.putBool("am", inst.ambuRijdt));
  opslagTekst(prefs, "kk", inst.klokEigen);
  opslagCheck(prefs.putBool("va", inst.vjAan));
  opslagCheck(prefs.putBool("pa", inst.pushAan));
  opslagTekst(prefs, "pt", inst.pushTopic);
  opslagCheck(prefs.putBool("sz", inst.seizoen));
  opslagCheck(prefs.putBool("wa", inst.weerAan));
  opslagCheck(prefs.putBool("ja", inst.jaarAan));
  opslagCheck(prefs.putBool("nr", inst.nachtRood));
  opslagCheck(prefs.putBool("cy", inst.cyclus));
  opslagCheck(prefs.putBool("ra", inst.radar));
  for (int i = 0; i < 5; i++) { char k[3] = {'x', (char)('0' + i), 0}; opslagCheck(prefs.putBool(k, inst.stilDienst[i])); }
  opslagCheck(prefs.putBool("ov", inst.overzicht));
  opslagCheck(prefs.putBool("zv", inst.zonVolgen));
  opslagCheck(prefs.putBool("oa", inst.opstartAnim));
  opslagCheck(prefs.putBool("zt", inst.zelftestAan));
  opslagCheck(prefs.putBool("vt", inst.voertuigen));
  opslagCheck(prefs.putBool("hk", inst.heli));
  opslagCheck(prefs.putBool("vw", inst.vuurwerk));
  opslagCheck(prefs.putBool("sa", inst.stilAfwezig));
  opslagCheck(prefs.putBool("ga", inst.gasten));
  opslagTekst(prefs, "ti", inst.telIp);
  opslagTekst(prefs, "op", inst.otaPw);
  char sleutel[4];
  for (int i = 0; i < 4; i++) {
    snprintf(sleutel, sizeof(sleutel), "s%d", i);
    opslagTekst(prefs, sleutel, inst.geluidSoort[i]);
  }
  opslagTekst(prefs, "pl", filter.plaatsen);
  opslagTekst(prefs, "rg", filter.regio);
  opslagTekst(prefs, "ll", filter.llcaps);
  prefs.end();
}

void bewaarTeller() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  prefs.begin("lichtkrant", false);
  prefs.putInt("td", tellerDag);
  prefs.putInt("tl", tellerVandaag);  // eigen naam: "tv" is het tv-adres
  prefs.end();
}

// Teller terug naar 0 als het een nieuwe dag is.
void controleerTellerDag() {
  if (!tijdGeldig()) return;
  time_t nu = time(nullptr);
  struct tm t;
  localtime_r(&nu, &t);
  if (t.tm_yday != tellerDag) {
    tellerDag = t.tm_yday;
    tellerVandaag = 0;
    bewaarTeller();
    schermOpnieuw = true;
  }
}

// ===================================================================== wachtrij en voorrang

bool testBezig = false;  // testmelding: telt nergens mee, geen pushbericht
uint32_t laatsteMeldingMs = 0;  // wanneer kwam de laatste echte melding (voor het groene "rustig"-bolletje)
void start(const Melding &m) {
  if (!testBezig) laatsteMeldingMs = millis();
  huidig = m;
  heeftHuidig = true;
  huidigStart = millis();
  schermOpnieuw = true;
}

void inWachtrij(const Melding &m) {
  if (nWacht < MAX_WACHT) { wacht[nWacht++] = m; return; }
  // vol: de minst belangrijke (en daarbij de oudste) eruit, als de nieuwe belangrijker is
  int slechtste = 0;
  for (int i = 1; i < nWacht; i++)
    if (wacht[i].rang > wacht[slechtste].rang ||
        (wacht[i].rang == wacht[slechtste].rang && wacht[i].volgnr < wacht[slechtste].volgnr)) slechtste = i;
  if (m.rang <= wacht[slechtste].rang) wacht[slechtste] = m;
}

// Volgende uit de wachtrij: belangrijkste eerst, daarbinnen de oudste.
void volgende() {
  heeftHuidig = false;
  schermOpnieuw = true;
  if (!nWacht) return;
  int beste = 0;
  for (int i = 1; i < nWacht; i++)
    if (wacht[i].rang < wacht[beste].rang ||
        (wacht[i].rang == wacht[beste].rang && wacht[i].volgnr < wacht[beste].volgnr)) beste = i;
  Melding m = wacht[beste];
  wacht[beste] = wacht[--nWacht];
  start(m);
}

// Welk geluid hoort bij deze melding? 0 = A0/reanimatie, 1 = MMT, 2 = GRIP en A1/P1, 3 = rest
int soortVan(uint8_t rang) {
  if (rang == 0) return 0;
  if (rang == 1) return 1;
  if (rang <= 3) return 2;
  return 3;
}

// De zoemer wordt alleen vanuit loop() bediend (13 dec, codecontrole). piep() komt ook uit de feed-taak; als die
// en loop() tegelijk aan de zoemer zaten, kon een deuntje verminkt raken. Daarom zet piep() alleen een verzoek
// klaar en speelt loop() het af (speelPiep).
volatile int8_t piepSoort = -1;
volatile uint8_t piepVolume = 0;
void piep(const Melding &m) {
  if (!inst.geluid || isNacht()) return;  // 's nachts nooit geluid (ook niet bij A0/MMT)
  if (m.dienst < 5 && inst.stilDienst[m.dienst]) return;  // 5.19: deze dienst alleen tonen, geen zoemer
  if (niemandThuis()) return;             // alleen geluid als je thuis bent
  piepVolume = inst.volume;
  piepSoort = (m.update && m.grip) ? 4 : soortVan(m.rang);  // 4 = opschaling (eigen geluid)
}
void speelPiep() {
  int8_t s = piepSoort;
  if (s < 0) return;
  piepSoort = -1;
  speler.volume(piepVolume);
  if (s == 4) speler.speel("opschaling:d=16,o=6,b=180:c,e,g,c7,p,c,e,g,c7,p,g,c7,e7,g7");
  else speler.speel(inst.geluidSoort[s]);
}

// ---------- zelfde incident samenvoegen (versie 5.1)
// P2000 stuurt bij één incident vaak meerdere berichten: eerst één eenheid, later een tweede, of de prio gaat
// omhoog (A2 -> A1, brand -> GRIP). Zelfde incident = zelfde dienst en
//  - ambulance: zelfde ritnummer ("Rit: 146908"); zonder ritnummer: zelfde plaats + prio + omschrijving binnen 5 min;
//  - brandweer/politie/MMT: zelfde plaats en (zelfde omschrijving of zelfde laatste woord = straat), binnen 60 min.
#define RECENT_N 8
WoordLijst<Melding, RECENT_N> recent;  // net getoonde incidenten (ook als ze niet meer op het scherm staan)
uint8_t recentPos = 0, recentN = 0;

static const char *laatsteWoord(const char *s) {
  const char *e = s + strlen(s);
  while (e > s && e[-1] == ' ') e--;
  const char *b = e;
  while (b > s && b[-1] != ' ') b--;
  return b;
}
bool zelfdeIncident(const Melding &a, const Melding &b) {
  if (a.dienst != b.dienst || a.vws != b.vws) return false;
  if (b.binnen - a.binnen > 60UL * 60 * 1000) return false;
  if (a.rit || b.rit) return a.rit == b.rit;
  if (strcmp(a.plaats, b.plaats)) return false;
  if (a.dienst == D_AMBU)  // zonder ritnummer alleen kort na elkaar (anders zijn het twee ritten)
    return b.binnen - a.binnen < 5UL * 60 * 1000 && !strcmp(a.prio, b.prio) && !strcmp(a.omschrijving, b.omschrijving);
  if (!strcmp(a.omschrijving, b.omschrijving)) return true;
  const char *wa = laatsteWoord(a.omschrijving), *wb = laatsteWoord(b.omschrijving);
  return strlen(wa) >= 5 && !strcmp(wa, wb);
}
// Voeg de eenheden van n toe aan o (alleen die er nog niet in staan). true als er iets bij kwam.
bool voegEenhedenToe(Melding &o, const Melding &n) {
  bool bij = false;
  char w[40];  // "BRANDWEER 's-Hertogenbosch" is langer dan 24
  const char *p = n.eenheden;
  while (*p) {
    while (*p == ' ') p++;
    if (!*p) break;
    // eenheden staan met twee spaties ertussen ("21-116  21-113", "TS 21-2432  21-2051")
    const char *e = strstr(p, "  ");
    size_t l = e ? (size_t)(e - p) : strlen(p);
    if (l < sizeof(w)) {
      memcpy(w, p, l); w[l] = 0;
      if (!strstr(o.eenheden, w) && strlen(o.eenheden) + l + 3 < sizeof(o.eenheden)) {
        if (o.eenheden[0]) strcat(o.eenheden, "  ");
        strcat(o.eenheden, w);
        bij = true;
      }
    }
    p += l;
  }
  return bij;
}
void telOpgeschaald(bool a0, bool a1);  // staat bij telMelding
// n hoort bij incident o: neem de nieuwe gegevens over. true als het een echte UPDATE is (hogere prio of opgeschaald).
bool werkBij(Melding &o, const Melding &n) {
  bool hoger = n.rang < o.rang || n.grip > o.grip;
  bool andersBrw = o.dienst != D_AMBU && strcmp(o.omschrijving, n.omschrijving);  // bv. middelbrand -> grote brand
  bool wasCrit = o.crit, wasA1 = !strcmp(o.prio, "A1");
  voegEenhedenToe(o, n);
  if (hoger || andersBrw) {
    kopie(o.prio, n.prio, sizeof(o.prio));
    kopie(o.omschrijving, n.omschrijving, sizeof(o.omschrijving));
    kopie(o.tijd, n.tijd, sizeof(o.tijd));
    o.crit = o.crit || n.crit;
    if (o.crit && !wasCrit && !testBezig) reaGebeurt();  // opgeschaald naar A0: telt ook als reanimatie (5.52)
    if (!testBezig && !o.vws) telOpgeschaald(o.crit && !wasCrit, o.dienst == D_AMBU && !wasA1 && !strcmp(o.prio, "A1"));  // en in de dagtelling (5.54)
    if (n.grip > o.grip) o.grip = n.grip;
    if (n.rang < o.rang) o.rang = n.rang;
    o.update = true;
    return true;
  }
  return false;
}
void onthoudRecent(const Melding &m) {
  for (int i = 0; i < recentN; i++)
    if (zelfdeIncident(recent.lees(i), m)) { recent.zet(i, m); return; }
  recent.zet(recentPos, m);
  recentPos = (recentPos + 1) % RECENT_N;
  if (recentN < RECENT_N) recentN++;
}
void logUpdate(const Melding &m);
void piep(const Melding &m);
// true = m is verwerkt als deel van een bestaand incident (niet opnieuw tellen)
bool voegSamen(const Melding &m) {
  // 1. staat nu op het scherm
  if (heeftHuidig && zelfdeIncident(huidig, m)) {
    bool upd = werkBij(huidig, m);
    onthoudRecent(huidig);
    if (upd) { huidigStart = millis(); logUpdate(huidig); piep(huidig); }
    schermOpnieuw = true;
    return true;
  }
  // 2. staat in de wachtrij
  for (int i = 0; i < nWacht; i++)
    if (zelfdeIncident(wacht[i], m)) {
      bool upd = werkBij(wacht[i], m);
      onthoudRecent(wacht[i]);
      if (upd) {
        logUpdate(wacht[i]); piep(wacht[i]);
        if (heeftHuidig && gaatVoor(wacht[i].rang, huidig.rang)) {  // nu belangrijker dan wat er staat
          Melding w = wacht[i];
          wacht[i] = huidig;
          start(w);
        }
      }
      return true;
    }
  // 3. was er net (binnen 60 min): alleen terug op het scherm als het een UPDATE is
  for (int i = 0; i < recentN; i++)
    if (Melding o = recent.lees(i); zelfdeIncident(o, m)) {
      bool upd = werkBij(o, m);
      recent.zet(i, o);
      if (!upd) return true;  // alleen een extra eenheid of herhaling: niet opnieuw tonen
      o.volgnr = volgnr++;
      o.binnen = m.binnen;
      logUpdate(o); piep(o);
      if (!heeftHuidig) start(o);
      else if (gaatVoor(o.rang, huidig.rang)) { inWachtrij(huidig); start(o); }
      else inWachtrij(o);
      return true;
    }
  return false;
}

void bewaarLogboek();
void schrijfLog(const Melding &m) {
  LogRegel lr = {};
  lr.wanneer = tijdGeldig() ? (uint32_t)time(nullptr) : 0;
  lr.dienst = m.dienst;
  kopie(lr.prio, m.prio, sizeof(lr.prio));
  kopie(lr.tijd, m.tijd, sizeof(lr.tijd));
  kopie(lr.plaats, m.plaats, sizeof(lr.plaats));
  kopie(lr.eenheden, m.eenheden, sizeof(lr.eenheden));
  if (m.update) {
    char u[sizeof(lr.omschrijving)];
    snprintf(u, sizeof(u), "UPDATE %s", m.omschrijving);
    kopie(lr.omschrijving, u, sizeof(lr.omschrijving));
  } else kopie(lr.omschrijving, m.omschrijving, sizeof(lr.omschrijving));
  logboek.zet(logPos, lr);
  logPos = (logPos + 1) % MAX_LOG;
  if (logN < MAX_LOG) logN++;
  if (!testBezig) bewaarLogboek();
}
extern Melding laatsteMelding;
extern bool heeftLaatste;
void logUpdate(const Melding &m) {
  schrijfLog(m);
  if (!testBezig && heeftLaatste && laatsteMelding.sleutel == m.sleutel) laatsteMelding = m;  // "herhaal" toont dan ook de bijgewerkte melding (5.54)
}

// Een nieuwe melding uit de feed (binnen het slot aanroepen).
void nieuweMelding(Melding m) {
  m.binnen = millis();
  if (voegSamen(m)) return;  // (testmeldingen hebben een eigen ritnummer en worden dus nooit samengevoegd)  // hoort bij een incident dat al op het scherm/in de wachtrij staat of net geweest is

  m.volgnr = volgnr++;
  schrijfLog(m);
  if (!testBezig && !m.vws) {  // een testmelding of VWS-rit telt nergens mee en geeft geen pushbericht
    controleerTellerDag();
    tellerVandaag++;
    bewaarTeller();
    telMelding(m);
    badgesMelding(m);
    laatsteMelding = m;
    heeftLaatste = true;
  }
  if (!testBezig) onthoudRecent(m);
  piep(m);
  Serial.printf("Melding: %s %s %s | %s | %s\n", DIENST_KORT[m.dienst], m.prio, m.plaats, m.eenheden, m.omschrijving);

  if (!heeftHuidig) { start(m); return; }
  if (gaatVoor(m.rang, huidig.rang)) {
    inWachtrij(huidig);  // de verdrongen melding komt terug in de wachtrij
    start(m);
    return;
  }
  inWachtrij(m);
  // staat de huidige al 30 seconden (instelbaar) of langer? Dan meteen door (9 dec)
  if (millis() - huidigStart >= inst.duurKort * 1000UL) volgende();
}

void controleerDuur() {
  if (!heeftHuidig) return;
  uint32_t staat = millis() - huidigStart;
  if (staat >= inst.duurLang * 1000UL || (nWacht > 0 && staat >= inst.duurKort * 1000UL)) volgende();
}

bool alGezien(uint32_t s) {
  for (int i = 0; i < 64; i++) if (gezien[i] == s) return true;
  gezien[gezienPos] = s;
  gezienPos = (gezienPos + 1) % 64;
  return false;
}

// ===================================================================== feed ophalen (eigen taak)

// 5.55: alleen tijdens het ophalen in het geheugen (7 kB samen); hiervoor stonden ze er altijd, ook als dat geheugen ergens anders nodig was
static Verzamelaar *verz = nullptr;
void verzWeg() { free(verz); verz = nullptr; }
static Filter filterKopie;  // kopie, zodat de instellingenpagina het filter tijdens het lezen kan wijzigen
#define REGEL_MAX 2048
static char *regel = nullptr;

// Eén regel van de feed verwerken. true = dit was het einde van de feed.
static bool verwerkRegel(int welke) {
  bool einde = strstr(regel, "</rss>") || strstr(regel, "</channel>") || strstr(regel, "</html>") || strstr(regel, "</body>");
  if (welke == 0) rssRegel(*verz, regel);
  else reserveRegel(*verz, regel);
  vTaskDelay(1);  // na elke regel even ruimte voor de rest van CPU 0 (anders slaat de waakhond aan, 13 dec)
  return einde;
}

// 5.45: de crash van 17 dec (b112, uit het coredump) was een lwIP-controle ("assert") in de tcpip-taak, in dns_recv: het verwerken van
// een DNS-antwoord. De ESP32-core zoekt namen altijd op met AF_UNSPEC (IPv4 én IPv6 samen); dat is de enige weg waarbij lwIP die
// dubbele administratie bijhoudt. Wij gebruiken alleen IPv4. Daarom zoeken we de naam hier eerst op met alleen IPv4: dat komt in de
// DNS-cache van lwIP, en de zoekopdracht van de bibliotheek daarna wordt uit die cache beantwoord zonder nieuw DNS-verkeer.
// (Dit is een maatregel op een sterk vermoeden, geen bewezen oplossing: zie status "crash" na de volgende crash.)
// versie 5.50: diagnose-schakelaars om de crash in te kringen (bits, bewaard in NVS "dg", via /api/diag?set=N, herstart nodig voor bit 8):
// 1 = noodmeldingen (AMBER/NL-Alert) niet ophalen, 2 = telefoon/tv-controle uit, 4 = lege verbindingen niet loslaten,
// 8 = mDNS en OTA uit (app dan via IP-adres), 16 = DNS vooraf (dnsVoor) uit
void dnsVoor(const String &url) {
  if (diagBits & 16) return;
  int a = url.indexOf("://");
  if (a < 0) return;
  a += 3;
  int e = url.length();
  for (int k = a; k < (int)url.length(); k++) { char c = url[k]; if (c == '/' || c == ':' || c == '?') { e = k; break; } }
  String h = url.substring(a, e);
  if (!h.length() || isdigit((unsigned char)h[0])) return;  // al een IP-adres
  struct addrinfo hints;
  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;
  struct addrinfo *res = nullptr;
  if (lwip_getaddrinfo(h.c_str(), "80", &hints, &res) == 0 && res) lwip_freeaddrinfo(res);
}

bool haalOp(int welke) {
  WiFiClient gewoon;
  WiFiClientSecure veilig;
  veilig.setHandshakeTimeout(15);  // seconden; standaard is dat 120, en zo lang hield een haperende server al ons geheugen vast (5.55)
  HTTPClient http;  // na de clients: wordt dan als eerste opgeruimd
  http.useHTTP10(true);  // geen "chunked" antwoord: makkelijker regel voor regel lezen
  http.setTimeout(10000);
  http.setUserAgent("Lichtkrant/1.0");
  bool ok;
  dnsVoor(welke == 0 ? BRON_HOOFD : BRON_RESERVE);
  if (welke == 0) ok = http.begin(gewoon, BRON_HOOFD);
  else {
    veilig.setInsecure();  // certificaat niet controleren: het zijn openbare meldingen
    ok = http.begin(veilig, BRON_RESERVE);
  }
  if (!ok) return false;
  int code = http.GET();
  if (code != 200) {
    Serial.printf("Bron %d: HTTP %d\n", welke, code);
    http.end();
    return false;
  }
  struct Ruim { ~Ruim() { free(regel); regel = nullptr; } } ruim;
  regel = (char *)malloc(REGEL_MAX);
  if (!verz) verz = (Verzamelaar *)malloc(sizeof(Verzamelaar));
  if (!regel || !verz) { http.end(); return false; }
  new (verz) Verzamelaar();
  auto *st = http.getStreamPtr();
  xSemaphoreTake(slot, portMAX_DELAY);
  filterKopie = filter;
  xSemaphoreGive(slot);
  verz->begin(&filterKopie);
  // Eigen regellezer (13 dec, codecontrole). readBytesUntil bleef tot 10 s rondjes draaien als de laatste
  // regel geen regeleinde had (ophalen duurde zo 12 s, terwijl CPU 0 vol bezig was). Nu lezen we alleen wat
  // er al binnen is en zijn we klaar bij het einde van de feed, bij de opgegeven lengte, als de server de
  // verbinding sluit of na 2 s zonder nieuwe tekst.
  uint8_t blok[256];
  int32_t lengte = http.getSize();  // -1 = onbekend
  int32_t binnen = 0;               // precies het aantal gelezen bytes
  size_t rl = 0;                    // tekens in regel[]
  bool klaar = false;               // einde van de feed gezien
  uint32_t t0 = millis(), laatsteData = millis();
  while (!klaar && millis() - t0 < 20000) {
    int a = st->available();
    if (a <= 0) {
      if (!http.connected() || millis() - laatsteData > 2000) break;
      vTaskDelay(pdMS_TO_TICKS(5));
      continue;
    }
    int k = st->read(blok, a < (int)sizeof(blok) ? a : (int)sizeof(blok));
    if (k <= 0) {
      vTaskDelay(pdMS_TO_TICKS(5));
      continue;
    }
    laatsteData = millis();
    binnen += k;
    for (int i = 0; i < k && !klaar; i++) {
      char c = (char)blok[i];
      if (c != '\n' && rl < REGEL_MAX - 1) {
        regel[rl++] = c;
        continue;
      }
      regel[rl] = 0;
      klaar = verwerkRegel(welke);
      rl = 0;
      if (c != '\n') regel[rl++] = c;  // te lange regel: dit teken hoort bij het volgende stuk
    }
    if (lengte > 0 && binnen >= lengte) break;  // alles binnen
  }
  if (!klaar && rl) {  // laatste regel zonder regeleinde
    regel[rl] = 0;
    verwerkRegel(welke);
  }
  Serial.printf("Bron %d: ophalen duurde %lu ms\n", welke, (unsigned long)(millis() - t0));
  verz->klaar();
  http.end();
  Serial.printf("Bron %d: %d meldingen gelezen, %d voor ons\n", welke, verz->gelezen, verz->n);
  return verz->gelezen > 0;  // niets herkend = bron werkt niet (of andere opmaak)
}

// ---------- Noodmeldingen (versie 5.20): AMBER Alert, Vermist Kind Alert (Burgernet) en NL-Alert
// Bronnen en regels staan in Nood.h. De feed-taak haalt elke minuut de Burgernet-feed (AMBER en Vermist Kind) en elke twee minuten
// NL-Alert op en zet nieuwe meldingen in nood[]. loop() toont ze op het hele scherm (voor gewone meldingen), met knipperende balk,
// sirene (niet 's nachts, tenzij je dat aanzet). AMBER en Vermist Kind blijven actief tot het sluitbericht en komen
// elke 10 minuten even terug, en staan in de wisselregel onder de klok.
extern const char *WEER_LAT, *WEER_LON;  // staan verderop bij het weer
const char *NOOD_AMBER_URL = "https://services.burgernet.nl/landactiehost/api/v1/alerts";
const char *NOOD_NL_URL = "https://api.public-warning.app/api/v1/providers/nl-alert/alerts?filter=last-24h";
const char *NOOD_GELUID = "Nood:d=8,o=7,b=225:e,a,e,a,e,a,e,a,e,a,e,a";
#define NOOD_MAX 3  // plek NOOD_MAX zelf is voor tijdelijke berichten (test, sluitbericht, eigen bericht, NL-testbericht)
struct NoodActief {
  bool aan;
  uint8_t soort;
  uint32_t idHash;
  char titel[40];
  char tekst[420];
  uint32_t stopTijd;      // unix-tijd waarop hij vervalt (0 = onbekend)
  uint32_t sinds;         // millis bij binnenkomst
  uint32_t volgendeKeer;  // millis waarop hij opnieuw even getoond wordt (alleen AMBER en Vermist Kind)
  uint8_t leeg;           // aantal keer achter elkaar dat hij niet meer in de feed stond
  bool nog;               // werd verdrongen door een andere melding terwijl hij in beeld stond: straks alsnog laten zien (5.54)
};
NoodActief nood[NOOD_MAX + 1];
int noodToon = -1;
uint32_t noodToonStart = 0, noodToonTot = 0, noodSireneVolgende = 0;
bool noodMetGeluid = false, noodTestGeluid = false;
char noodReg[40][22];
int noodNReg = 0;
uint32_t noodGezien[24];
int noodGezienPos = 0;
int noodFoutAmber = 0, noodFoutNl = 0;  // 0 = goed, anders http-code of -1
uint32_t noodLaatsteAmber = 0, noodLaatsteNl = 0;

uint32_t noodHash(const char *t) {
  uint32_t h = 2166136261u;
  for (; *t; t++) h = (h ^ (uint8_t)*t) * 16777619u;
  return h ? h : 1;
}
int noodAantal() {
  int n = 0;
  for (int i = 0; i < NOOD_MAX; i++) if (nood[i].aan) n++;
  return n;
}
bool noodAlGezien(uint32_t k) {
  for (int i = 0; i < 24; i++) if (noodGezien[i] == k) return true;
  return false;
}
void noodOnthoud(uint32_t k) { noodGezien[noodGezienPos] = k; noodGezienPos = (noodGezienPos + 1) % 24; }

void noodLayout() {  // tekst in regels van 21 tekens
  noodNReg = noodToon >= 0 ? noodRegels(nood[noodToon].tekst, noodReg, 40, 21) : 0;
}

// Een melding laten zien (binnen het slot). Geeft de plek in nood[] terug.
int noodStart(const NoodMelding &m, bool metGeluid) {
  uint32_t h = noodHash(m.id);
  int s = -1;
  uint32_t duur = 120000;
  if (m.intrek) {  // sluitbericht: alleen als we de melding kenden
    bool kende = false;
    for (int i = 0; i < NOOD_MAX; i++) if (nood[i].aan && nood[i].idHash == h) { nood[i].aan = false; kende = true; }
    if (!kende) return -1;
    s = NOOD_MAX;
    duur = 20000;
  } else if (m.test) {
    s = NOOD_MAX;
    duur = 25000;
  } else if (m.soort == N_EXTRA) {
    s = NOOD_MAX;
    duur = 90000;
  } else {
    for (int i = 0; i < NOOD_MAX; i++) if (nood[i].aan && nood[i].idHash == h) s = i;
    for (int i = 0; i < NOOD_MAX && s < 0; i++) if (!nood[i].aan) s = i;
    if (s < 0) {  // vol: de oudste vervangen
      s = 0;
      for (int i = 1; i < NOOD_MAX; i++) if ((int32_t)(nood[i].sinds - nood[s].sinds) < 0) s = i;
    }
    if (m.soort == N_NLALERT) duur = 90000;
  }
  NoodActief &n = nood[s];
  memset(&n, 0, sizeof(n));
  n.aan = !m.intrek && !m.test && m.soort != N_EXTRA;
  n.soort = m.soort;
  n.idHash = h;
  n.stopTijd = m.stop;
  n.sinds = millis();
  n.volgendeKeer = millis() + 600000UL;
  if (m.intrek) {
    n.titel[0] = 0;
    kopie(n.tekst, m.soort == N_VERMIST ? "Het Vermist Kind Alert is beeindigd." : "Het AMBER Alert is beeindigd.", sizeof(n.tekst));
  } else {
    utf8NaarIntern(m.titel, strlen(m.titel), n.titel, sizeof(n.titel));
    utf8NaarIntern(m.tekst, strlen(m.tekst), n.tekst, sizeof(n.tekst));
  }
  // Staat er nog een andere melding in beeld, dan komt die hierna terug. Een NL-Alert die net begon was anders voorgoed weg (5.54).
  if (noodToon >= 0 && noodToon < NOOD_MAX && noodToon != s && nood[noodToon].aan) nood[noodToon].nog = true;
  noodToon = s;
  noodToonStart = millis();
  noodToonTot = millis() + duur;
  noodMetGeluid = metGeluid && !m.intrek;
  noodSireneVolgende = millis();
  noodLayout();
  schermOpnieuw = true;
  Serial.printf("Noodmelding: soort %d, %s %s\n", m.soort, m.titel, m.tekst);
  return s;
}

// Draait in loop(), binnen het slot.
void controleerNood(uint32_t nu) {
  if (noodToon >= 0) {
    if ((int32_t)(nu - noodToonTot) >= 0) {
      noodToon = -1;
      schermOpnieuw = true;
    } else if (noodMetGeluid && inst.geluid && (!isNacht() || inst.noodNacht) && verstreken(nu, noodToonStart) < 70000 &&
               (int32_t)(nu - noodSireneVolgende) >= 0) {
      speler.volume(inst.volume);
      speler.speel(NOOD_GELUID);
      noodSireneVolgende = nu + 10000;
    }
  }
  bool tijd = tijdGeldig();
  time_t nuT = tijd ? time(nullptr) : 0;
  for (int i = 0; i < NOOD_MAX; i++) {
    if (!nood[i].aan) continue;
    // na een dag weg; een NL-Alert alleen als er geen eindtijd bij zat (die bleef anders voor altijd in beeld, 5.54)
    bool weg = (tijd && nood[i].stopTijd && (uint32_t)nuT > nood[i].stopTijd) ||
               ((nood[i].soort <= N_VERMIST || !nood[i].stopTijd) && verstreken(nu, nood[i].sinds) > 86400000UL);
    if (weg) {
      nood[i].aan = false;
      if (noodToon == i) { noodToon = -1; schermOpnieuw = true; }
    }
  }
  if (noodToon < 0)  // AMBER en Vermist Kind: elke 10 minuten opnieuw 30 seconden, zonder geluid. Een verdrongen melding meteen, een minuut
    for (int i = 0; i < NOOD_MAX; i++)
      if (nood[i].aan && (nood[i].nog || (nood[i].soort <= N_VERMIST && (int32_t)(nu - nood[i].volgendeKeer) >= 0))) {
        nood[i].volgendeKeer = nu + 600000UL;
        noodToon = i;
        noodToonStart = nu;
        noodToonTot = nu + (nood[i].nog ? 60000 : 30000);
        nood[i].nog = false;
        noodMetGeluid = false;
        noodLayout();
        schermOpnieuw = true;
        break;
      }
}

// HTTPS-GET naar een kleine JSON; leest hooguit cap-1 tekens. Geeft de lengte terug of -1 (code in fout).
// Met 'woord' komt de tekst in het woordgeheugen in plaats van in buf (zie Geheugen.h): dan is al het gewone geheugen vrij voor TLS.
int noodHaal(const char *url, char *buf, size_t cap, int &fout, uint32_t *woord = nullptr) {
  // 5.62: niet beginnen als het geheugen niet genoeg is voor de beveiligde verbinding (30 tot 34 kB plus de verbinding, zie netMag)
  if (ramVrij() < 38000 || ramBlok() < 17000) { fout = -2; return -1; }
  WiFiClientSecure veilig;
  veilig.setHandshakeTimeout(15);  // seconden; standaard is dat 120, en zo lang hield een haperende server al ons geheugen vast (5.55)
  veilig.setInsecure();
  HTTPClient http;
  http.setTimeout(8000);
  http.useHTTP10(true);  // geen chunked: dan is de stream gewoon de tekst
  http.setUserAgent("Lichtkrant");
  dnsVoor(url);
  if (!http.begin(veilig, url)) { fout = -1; return -1; }
  http.addHeader("Accept", "application/json");
  int code = http.GET();
  if (code != 200) { fout = code ? code : -1; http.end(); return -1; }
  WiFiClient *st = http.getStreamPtr();
  size_t len = 0;
  uint32_t t0 = millis();
  int lang = http.getSize();  // -1 = onbekend. Alles binnen? Dan meteen klaar: sommige servers laten de verbinding open staan (5.55)
  while (len < cap - 1 && (lang < 0 || (int)len < lang) && millis() - t0 < 10000 && (http.connected() || st->available())) {
    int a = st->available();
    if (a <= 0) { vTaskDelay(pdMS_TO_TICKS(10)); continue; }
    if ((size_t)a > cap - 1 - len) a = cap - 1 - len;
    if (!woord) { len += st->readBytes(buf + len, a); continue; }
    char b[256];
    if (a > (int)sizeof(b)) a = sizeof(b);
    a = st->readBytes(b, a);
    for (int i = 0; i < a; i++) woordZet8(woord, len++, b[i]);
  }
  if (!woord) buf[len] = 0;
  http.end();
  fout = 0;
  return (int)len;
}

void noodVerwerk(NoodMelding *l, int n, bool amber) {  // nieuwste staat bovenaan: oudste eerst tonen, dan blijft de nieuwste staan
  xSemaphoreTake(slot, portMAX_DELAY);
  for (int i = n - 1; i >= 0; i--) {
    NoodMelding &m = l[i];
    if (m.soort == N_AMBER && !inst.noodAmber) continue;
    if (m.soort == N_VERMIST && !inst.noodVermist) continue;
    if (m.soort == N_NLALERT && !inst.noodNl) continue;
    char sl[32];
    snprintf(sl, sizeof(sl), "%s/%lu/%d", m.id, (unsigned long)m.sent, m.intrek);
    uint32_t k = noodHash(sl);
    if (noodAlGezien(k)) continue;
    noodOnthoud(k);
    if (m.test && m.soort == N_NLALERT) { noodStart(m, false); continue; }  // het echte testbericht van NL-Alert: laten zien, zonder sirene
    noodStart(m, true);
  }
  if (amber) {  // actieve AMBER/Vermist Kind die niet meer in de feed staan: na 3 keer weg
    for (int i = 0; i < NOOD_MAX; i++) {
      if (!nood[i].aan || nood[i].soort > N_VERMIST) continue;
      bool erin = false;
      for (int j = 0; j < n; j++) if (!l[j].intrek && noodHash(l[j].id) == nood[i].idHash) erin = true;
      if (erin) nood[i].leeg = 0;
      else if (++nood[i].leeg >= 3) { nood[i].aan = false; if (noodToon == i) { noodToon = -1; schermOpnieuw = true; } }
    }
  }
  xSemaphoreGive(slot);
}

const int NOOD_MAX_TEKST = 12000;
void haalNood() {
  static uint32_t volgende = 0;
  static uint8_t ronde = 0;
  if (!isTijd(millis(), volgende)) return;
  if (volgende == 0 && millis() < 20000) return;  // eerst de rest rustig opstarten
  volgende = millis() + 60000UL;
  if (WiFi.status() != WL_CONNECTED) return;
  if (!inst.noodAmber && !inst.noodVermist && !inst.noodNl) return;
  float lat = atof(WEER_LAT), lon = atof(WEER_LON);
  // 5.55: de tekst komt eerst in het woordgeheugen. Pas als de beveiligde verbinding weg is, komt er gewoon geheugen voor het lezen.
  // Hiervoor hield dit 15 kB vast tijdens het verbinden, en dan was er nooit genoeg over: AMBER en NL-Alert kwamen niet binnen.
  uint32_t *woord = woordPak(NOOD_MAX_TEKST, false);
  if (!woord) return;
  char *buf = nullptr;
  NoodMelding *l = nullptr;
  auto uitpakken = [&](int len) {
    buf = (char *)malloc(len + 1);
    l = (NoodMelding *)malloc(sizeof(NoodMelding) * 6);
    if (!buf || !l) { free(buf); free(l); buf = nullptr; l = nullptr; return false; }
    for (int i = 0; i < len; i++) buf[i] = woordLees8(woord, i);
    buf[len] = 0;
    return true;
  };
  if (inst.noodAmber || inst.noodVermist) {
    int len = noodHaal(NOOD_AMBER_URL, nullptr, NOOD_MAX_TEKST, noodFoutAmber, woord);
    if (len >= 0 && uitpakken(len)) {
      noodLaatsteAmber = millis() ? millis() : 1;
      noodVerwerk(l, noodLeesAmber(buf, l, 6, lat, lon, inst.noodVermist), true);
      free(buf);
      free(l);
    }
  }
  if (inst.noodNl && (ronde++ & 1) == 0 && tijdGeldig()) {  // NL-Alert om de twee minuten
    int len = noodHaal(NOOD_NL_URL, nullptr, NOOD_MAX_TEKST, noodFoutNl, woord);
    if (len >= 0 && uitpakken(len)) {
      noodLaatsteNl = millis() ? millis() : 1;
      noodVerwerk(l, noodLeesNl(buf, l, 6, lat, lon, inst.noodNl, 10.0f, (uint32_t)time(nullptr), 12), false);
      free(buf);
      free(l);
    }
  }
  free(woord);
}

void feedTaak(void *) {
  for (;;) {
    uint32_t begin = millis();
    feedHartslag = begin;
    if (WiFi.status() == WL_CONNECTED && !otaBezig) {
      int nu = bron;
      // op de reserve: af en toe de hoofdbron weer proberen
      if (nu == 1 && millis() - opReserveSinds >= HOOFD_OPNIEUW_MS) {
        nu = 0;
        opReserveSinds = millis();
      }
      rtcFeed = 1;
      bool ok = haalOp(nu);
      if (!ok && nu == 0) {
        foutenHoofd++;
        if (foutenHoofd >= 2 || bron == 1) {  // twee keer mis: over op de reserve
          if (bron == 0) Serial.println("Hoofdbron werkt niet: over op de reservebron.");
          bron = 1;
          opReserveSinds = millis();
          ok = haalOp(1);
          nu = 1;
        }
      }
      if (!ok && nu == 1) opReserveSinds = millis() - HOOFD_OPNIEUW_MS;  // de reserve doet het ook niet: volgende ronde eerst weer de hoofdbron (5.54)
      if (ok) {
        if (nu == 0) {
          foutenHoofd = 0;
          if (bron == 1) Serial.println("Hoofdbron werkt weer.");
          bron = 0;
        }
        laatsteSucces = millis();
        ooitSucces = true;
        rtcFeed = 2;
        xSemaphoreTake(slot, portMAX_DELAY);
        // oudste eerst verwerken (de feed staat nieuwste bovenaan)
        for (int i = verz->n - 1; i >= 0; i--) {
          Melding &m = verz->gevonden[i];
          int oud = minutenGeleden(m.tijd);
          if (oud < 0) continue;  // klok nog niet gezet: niet als gezien onthouden, volgende ronde opnieuw kijken (5.54)
          if (alGezien(m.sleutel) || oud > MAX_LEEFTIJD_MIN) continue;  // al gehad of te oud
          nieuweMelding(m);
        }
        xSemaphoreGive(slot);
      }
      verzWeg();
      rtcFeed = 3;
      if (!(diagBits & 1)) haalNood();  // versie 5.20: AMBER Alert, Vermist Kind Alert, NL-Alert
      rtcFeed = 4;
      muziekTussendoor();
      rtcFeed = 5;
      pollAfstand();  // versie 5.10: opdrachten van Seinpost via ntfy
      rtcFeed = 6;
      rtcFeed = 7;
      autoBijwerken();  // versie 5.3: elke nacht (of op verzoek uit de app) kijken of er een nieuwe versie is
      // weer: elke 15 minuten (bij een fout na 2 minuten opnieuw)
      static uint32_t weerVolgende = 0;
      if ((inst.weerAan || inst.weerAnim) && isTijd(millis(), weerVolgende)) {  // ook voor de achtergrond (5.2)
        rtcFeed = 8;
        bool wOk = haalWeer();
        Serial.printf("Weer: %s\n", wOk ? "ok" : "mislukt");
        weerVolgende = millis() + (wOk ? 15UL * 60 * 1000 : 30UL * 1000);
        schermOpnieuw = true;
      }
      // telefoon thuis?
      rtcFeed = 9;
      aanwezigTussendoor();
      extrasNet();  // versie 5.52: buien, weerwaarschuwing en muziek (rtcFeed 11, 12 en 13)
      rtcFeed = 10;
    }
    uint32_t bezig = millis() - begin;
    wachtRonde(bezig < OPHAAL_MS ? OPHAAL_MS - bezig : 1000);
  }
}

// ---------- Wifi-herstel (5.43)
// Zwakke wifi (-76 dBm) valt weleens weg. De wifi-bibliotheek probeert zelf opnieuw, maar blijft dan soms hangen. Daarom: stap 1
// (na 10 s) opnieuw verbinden, stap 2 (40 s) loskoppelen en opnieuw beginnen, stap 3 (90 s en daarna elke 2 min) de wifi-chip
// helemaal uit en aan. Het scherm toont intussen "GEEN WIFI" onderaan; klok en laatste meldingen blijven draaien.
volatile uint32_t wifiVerloren = 0, wifiHersteld = 0, wifiLangsteUitval = 0;  // aantallen en langste uitval (s) sinds opstarten
volatile uint8_t wifiLaatsteReden = 0;                                           // laatste "reden" van de router/chip (esp_wifi_types.h)
volatile uint32_t wifiUit0 = 0;                                                  // sinds wanneer geen wifi (0 = wel wifi)
uint8_t wifiTrap = 0;
bool geenWifiScherm() {
  uint32_t sinds = wifiUit0;
  return sinds && verstreken(millis(), sinds) > 20000;
}
bool geenVerbindingScherm() { return geenVerbinding() || geenWifiScherm(); }

bool geenVerbinding() {
  if (WiFi.status() != WL_CONNECTED) return millis() > GEEN_VERBINDING_MS;
  if (!ooitSucces) return millis() > GEEN_VERBINDING_MS;
  return verstreken(millis(), laatsteSucces) > GEEN_VERBINDING_MS;
}

// ===================================================================== tekenen

// Klokthema's (zelfde als in de telefoon-app). Versie 5.2: elk thema heeft een kleur voor de tijd, een
// tweede kleur (voor een verloop of om en om), een kleur voor de datum en de regels eronder, en een effect:
// 0 effen, 1 verloop van boven naar onder, 2 verloop van links naar rechts, 3 regenboog, 4 cijfers om en om.
// (struct ThemaDef staat bovenaan, voor de Arduino IDE)
void klokTint(ThemaDef &th);  // staat in Extras2.h (5.61)
const ThemaDef THEMA[32] = {
    {{255, 170, 60}, {255, 170, 60}, {200, 130, 50}, 0, 0},    // 0 oranje (zoals eerst)
    {{255, 255, 255}, {255, 255, 255}, {150, 150, 150}, 0, 0}, // 1 wit
    {{70, 150, 255}, {70, 150, 255}, {40, 100, 200}, 0, 0},    // 2 blauw
    {{40, 220, 90}, {40, 220, 90}, {30, 150, 60}, 0, 0},       // 3 groen
    {{255, 40, 30}, {255, 40, 30}, {170, 30, 20}, 0, 0},       // 4 rood
    {{190, 90, 255}, {190, 90, 255}, {120, 60, 180}, 0, 0},    // 5 paars
    {{255, 170, 60}, {255, 170, 60}, {200, 130, 50}, 0, 0},    // 6 eigen kleur (wordt hieronder ingevuld)
    {{255, 0, 0}, {255, 0, 0}, {170, 170, 170}, 3, 0},         // 7 regenboog
    {{255, 210, 0}, {255, 30, 120}, {255, 110, 60}, 1, 0},     // 8 zonsondergang
    {{255, 255, 255}, {40, 150, 255}, {110, 180, 255}, 1, 0},  // 9 ijs
    {{230, 20, 30}, {30, 200, 60}, {255, 190, 60}, 4, 0},      // 10 kerst
    {{255, 50, 200}, {40, 220, 255}, {40, 220, 255}, 2, 0},   // 11 neon
    // 12-15 zijn de eigen thema's (worden uit het geheugen gelezen); 16-23 zijn thema's met versiering (versie 5.6)
    {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, 0, 0}, {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, 0, 0},
    {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, 0, 0}, {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, 0, 0},
    {{230, 20, 30}, {30, 200, 60}, {255, 190, 60}, 4, 1},   // 16 kerstboom
    {{255, 30, 30}, {255, 220, 0}, {255, 255, 255}, 4, 2},  // 17 carnaval: rood, wit en geel
    {{255, 120, 0}, {170, 60, 255}, {170, 60, 255}, 4, 3},  // 18 halloween: pompoenen
    {{255, 40, 110}, {255, 255, 255}, {255, 120, 170}, 2, 4},  // 19 valentijn: hartjes
    {{255, 200, 60}, {255, 255, 255}, {200, 170, 90}, 1, 5},   // 20 oud en nieuw: glinsters
    {{230, 30, 40}, {60, 110, 255}, {255, 255, 255}, 4, 6},    // 21 hollandse vlag: rood, wit en blauw
    {{255, 60, 160}, {255, 210, 0}, {60, 200, 255}, 3, 7},     // 22 verjaardag: ballonnen
    {{255, 230, 0}, {60, 220, 90}, {255, 150, 200}, 1, 8},    // 23 lente: tulpen
    // 24-31 nieuwe kleurthema's (versie 5.64), passend bij de levende achtergronden
    {{150, 240, 255}, {30, 120, 255}, {90, 200, 220}, 1, 0},      // 24 oceaan
    {{255, 255, 255}, {170, 120, 255}, {150, 150, 230}, 1, 0},      // 25 ruimte
    {{200, 255, 200}, {0, 200, 60}, {0, 180, 60}, 1, 0},            // 26 matrix
    {{255, 230, 80}, {255, 60, 0}, {255, 150, 60}, 1, 0},         // 27 vuur
    {{255, 180, 30}, {210, 50, 10}, {210, 140, 60}, 1, 0},          // 28 herfst
    {{80, 255, 170}, {190, 90, 255}, {120, 200, 220}, 2, 0},  // 29 noorderlicht
    {{255, 255, 255}, {60, 130, 255}, {110, 170, 255}, 4, 0},   // 30 politie
    {{230, 255, 120}, {230, 255, 120}, {140, 190, 80}, 0, 0}};   // 31 vuurvliegje
ThemaDef themaNu = THEMA[0];
// "#rrggbb" geldig? (precies 7 tekens, alleen hex-cijfers)
bool isHex(const char *h) {
  if (strlen(h) != 7 || h[0] != '#') return false;
  for (int i = 1; i < 7; i++) if (!isxdigit((unsigned char)h[i])) return false;
  return true;
}
void hexNaarRgb(const char *h, uint8_t *rgb) {
  long v = strtol(h + 1, nullptr, 16);
  rgb[0] = (v >> 16) & 255; rgb[1] = (v >> 8) & 255; rgb[2] = v & 255;
}
// Eigen thema uit de app: "effect,#tijd,#tijd2,#datum,naam" (naam mag leeg). false = ongeldig of leeg.
bool leesEigenThema(const char *s, ThemaDef &t) {
  if (strlen(s) < 25 || s[0] < '0' || s[0] > '4' || s[1] != ',' || s[9] != ',' || s[17] != ',') return false;
  char h[8];
  for (int i = 0; i < 3; i++) {
    memcpy(h, s + 2 + i * 8, 7); h[7] = 0;
    if (!isHex(h)) return false;
    hexNaarRgb(h, i == 0 ? t.t1 : i == 1 ? t.t2 : t.dat);
  }
  if (s[25] != ',' && s[25] != 0) return false;
  t.effect = s[0] - '0';
  t.deco = 0;
  return true;
}
void zetKlokKleuren() {
  uint8_t k = inst.klokThema;
  themaNu = THEMA[(k < 12 || (k >= 16 && k < 32)) ? k : 0];
  if (k == 6 && isHex(inst.klokEigen)) {  // eigen kleur; datum op 70 procent
    hexNaarRgb(inst.klokEigen, themaNu.t1);
    memcpy(themaNu.t2, themaNu.t1, 3);
    for (int i = 0; i < 3; i++) themaNu.dat[i] = themaNu.t1[i] * 7 / 10;
    themaNu.effect = 0;
    themaNu.deco = 0;
  } else if (k >= 12 && k <= 15) {
    ThemaDef t = THEMA[0];
    if (leesEigenThema(inst.eigenThema[k - 12], t)) themaNu = t;
  }
  KLOK = scherm->color565(themaNu.t1[0], themaNu.t1[1], themaNu.t1[2]);
  DATUM = scherm->color565(themaNu.dat[0], themaNu.dat[1], themaNu.dat[2]);
}

// Nederlandse striping, nagetekend naar foto's: schuine banen (/) zo breed als de ruimte
// ertussen, op de kleur van de auto. Elke baan is boven en onder anders van kleur.
//  politie:   wit,  banen blauw boven en rood onder
//  ambulance: geel, banen blauw boven (kort) en rood onder (Lifeliner ook zo)
//  brandweer: rood, banen wit boven en blauw onder, andersom schuin (\) en het blauw iets naar links
//             (naar het voorbeeld van eigenaar, 10 dec: wit is ongeveer 60 procent van de hoogte)
// Kleuren: STRIP in setup(); zelfde als STRIP_NL in de telefoon-app.
// Striping 2019 (nagetekend naar foto's van politieauto's): steile banen "/", boven blauw (brandweer: wit),
// onder rood (brandweer: blauw) een baanbreedte naar voren. Zie tekenStriping().
const int16_t STRIP_X = 66, STRIP_W = 44;  // vaste plek in de bovenbalk
void tekenStriping(uint8_t dienst, int16_t x0, int16_t y0, int16_t w, int16_t h) {
  if (dienst == D_MELD || w < 8) return;
  uint8_t d = dienst == D_POL ? 0 : dienst == D_BRW ? 2 : 1;
  const uint16_t *k = STRIP[d];
  for (int16_t y = y0; y < y0 + h; y++)
    for (int16_t x = x0; x < x0 + w; x++) {
      // Striping 2019 zoals op de politieauto's (foto's, 10 dec: "klopt niet" -> nagetekend), alle drie
      // diensten hetzelfde patroon, alleen andere kleuren: steile banen "/", 3 breed. Bovenin alleen de
      // bovenkleur (blauw), onderin alleen de onderkleur (rood), en in het midden staat de onderkleur
      // direct rechts naast de bovenkleur (een baanbreedte naar voren). Daarna wit (kleur auto) tot de volgende baan.
      int16_t r = y - y0, u = (x - x0) + r / 2;
      bool boven = r < h - 2 && u % 9 < 3;
      bool onder = r >= h - 4 && (u + 6) % 9 < 3;
      scherm->drawPixel(x, y, boven ? k[1] : onder ? k[2] : k[0]);
    }
}

// ---------- Ambulance rechtsonder bij ambulancemeldingen ----------
// Nagetekend naar foto's van Nederlandse ambulances (VW T5 en Mercedes Sprinter met hoog dak),
// van opzij gezien, voorkant rechts, schuine voorruit en korte neus. Middenweg tussen versie 4.5 en 4.6
// (10 dec). Geel, rode baan langs het dak, donkere ramen, blauwe Star of Life,
// blauwe tekst AMBULANCE (stippels), striping voorin (schuin /, blauw boven, rood onder),
// zwaailichtbalk op het dak, flitser achter en in de grille, koplamp, knipperlicht, achterlicht.
// Hij staat stil (geen hobbelen, 10 dec); rijden wordt nagedaan met een weg die onder hem
// door schuift, luchtlijntjes en draaiende wielen (even snel als de weg).
// Groot (34x17) als er 44 punten ruimte is, anders klein (22x12) vanaf 30 punten.
// Y geel, R rood, B blauw, W raam, T achterlicht, F koplamp, O knipperlicht, S treeplank/bumper,
// L/l/m zwaailichten (L en l om en om, m = grille), D band, H velg, C naaf/gat in de velg.
const char *AMBU_GROOT[17] = {
    "l...............LLLHll............",
    ".YYYYYYYYYYYYYYYYYYYYYY...........",
    ".YYYYYYYYYYYYYYYYYYYYYYW..........",
    ".RRRRRRRRRRRRRRRRRRRRRYWW.........",
    ".YWWBWWWWYWWWWWWYWWWWWYWWW........",
    ".YWBBBWWWYWWWWWWYWWWWWYWWWW.......",
    ".YWWBWWWWYWWWWWWYWWWWWYWWWWW......",
    ".YWWWWWWWYWWWWWWYWWWWWYWWWWWW.....",
    ".YYYYYYYYYYYYYYYYYYYYYYYYYYYYYY...",
    ".TYBYBYBYBYYYYYBBYYBBYYBBYYBBYYBB.",
    ".TYYYYYYYYYYYYBBYYBBYYBBYYBBYYBBFF",
    ".TYYYYYYYYYYYYRYYRRYYRRYYRRYYRRYYO",
    ".YY.......YYYYYYRRYYR.......RRYYRm",
    ".YY.......YYYYYRRYYRR.......RYYRRY",
    "..Y.......YYYYRRYYRRY.......YYRRY.",
    "..................................",
    "..................................",
};
const char *AMBU_KLEIN[12] = {
    "l........LLHll........",
    ".YYYYYYYYYYYYY........",
    ".RRRRRRRRRRRRYW.......",
    ".YWBWWYWWWYWWYWW......",
    ".YBBBWYWWWYWWYWWW.....",
    ".YWBWWYWWWYWWYWWWW....",
    ".YYYYYYYYYYYYYYYYYY...",
    ".TYYYYYYYBBYYBBYYBBYFF",
    ".TYBYBBYYRYYRRYYRRYYRO",
    ".Y.....YYYYRRY.....RRm",
    ".......YYYRRYY.....RY.",
    "......................",
};
// wielen: 4 standen, de gaten in de velg draaien met de klok mee (rijdt naar rechts)
const char *WIEL_GROOT[4][5] = {
    {".DDD.", "DHCHD", "DHCHD", "DHCHD", ".DDD."},
    {".DDD.", "DHHCD", "DHCHD", "DCHHD", ".DDD."},
    {".DDD.", "DHHHD", "DCCCD", "DHHHD", ".DDD."},
    {".DDD.", "DCHHD", "DHCHD", "DHHCD", ".DDD."}};
const char *WIEL_KLEIN[4][3] = {
    {"DCD", "DHD", "DCD"},
    {"DDC", "DHD", "CDD"},
    {"DDD", "CHC", "DDD"},
    {"CDD", "DHD", "DDC"}};
#define AMBU_Y0 43                 // vak rechtsonder: y 43 t/m 61 (onder de lijn op y=41)
uint32_t *ambuVak = nullptr;       // 19 rijen van 124, in het woordgeheugen: eerst hier tekenen, dan in één keer naar het scherm (knippert niet)
int16_t ambuX0;

// zwaailichten flitsen dubbel, links en rechts om en om: per 600 ms
bool ambuFlits(uint32_t nu, bool kant) {
  int32_t t = (int32_t)(nu % 600) - (kant ? 300 : 0);
  return (t >= 0 && t < 75) || (t >= 150 && t < 225);
}
uint16_t ambuKleur(char t, bool zwaai, uint32_t nu) {
  switch (t) {
    case 'Y': return scherm->color565(255, 220, 0);
    case 'R': case 'T': return ROOD;
    case 'B': return scherm->color565(0, 60, 255);
    case 'W': return scherm->color565(35, 55, 95);
    case 'F': return WIT;
    case 'O': return scherm->color565(255, 120, 0);
    case 'S': return scherm->color565(110, 110, 110);
    case 'H': return scherm->color565(170, 170, 170);
    case 'D': case 'C': return scherm->color565(60, 60, 60);
    case 'L': return zwaai && ambuFlits(nu, 0) ? scherm->color565(0, 70, 255) : scherm->color565(60, 60, 60);
    case 'l': return zwaai && ambuFlits(nu, 1) ? scherm->color565(0, 70, 255) : scherm->color565(60, 60, 60);
    case 'm': return zwaai && ambuFlits(nu, 1) ? scherm->color565(0, 70, 255) : scherm->color565(25, 25, 25);
  }
  return ZWART;
}
void ambuZet(int16_t x, int16_t y, uint16_t k) {
  if (x >= ambuX0 && x <= 125 && y >= AMBU_Y0 && y <= 61) woordZet16(ambuVak, (y - AMBU_Y0) * 124 + x - ambuX0, k);
}
// Gemaakt met spr.py (zelfde sprites als in de telefoon-app en de monitor).
const char *BRW_GROOT[17] = {
    "...SSSSSSSSSSSSSSSSSSS...LLLHlll..",
    "...S..S..S..S..S..S..S.QQQQQQQQQQ.",
    ".QQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQ",
    ".QAAAAAAQAAAAAAQAAAAAAQQWWWWQWWWWQ",
    ".QaaaaaaQaaaaaaQaaaaaaQQWWWWQWWWWW",
    ".QAAAAAAQAAAAAAQAAAAAAQQWWWWQWWWWW",
    ".QaaaaaaQaaaaaaQaaaaaaQQWWWWQWWWWQ",
    ".QAAAAAAQAAAAAAQAAAAAAQQQQQQQQQQQQ",
    ".QaaaaaaQaaaaaaQaaaaaaQQQQQQQQQQQQ",
    ".QQwwwQQQwwwQQQwwwQQQwwwQQQwwwQQQw",
    "TQQQwwwQQQwwwQQQwwwQQQwwwQQQwwwQQF",
    "TQQbbbQQQbbbQQQbbbQQQbbbQQQbbbQQQO",
    ".QQ.......QQQQQQQQQQQ.........QQQm",
    ".QQ.......SSSSSSSSSSS.........SSSS",
    "..................................",
    "..................................",
    "..................................",
};
const char *BRW_KLEIN[12] = {
    "..SSSSSSSSSSSS..LLHll.",
    ".QQQQQQQQQQQQQQQQQQQQQ",
    ".QAAAAAQAAAAAAQQWWWQWW",
    ".QaaaaaQaaaaaaQQWWWQWW",
    ".QAAAAAQAAAAAAQQWWWQWW",
    ".QaaaaaQaaaaaaQQQQQQQQ",
    "TwwQQQwwwQQQwwwQQQwwwF",
    ".bQQQbbbQQQbbbQQQbbbQO",
    ".QQQQQQQQQQQQQQQQQQQQm",
    ".Q.....SSSSSSS.....QQQ",
    "......................",
    "......................",
};
// Politie (10 dec middag, eigenaar: "klopt niet"): VW Touran van de Nationale Politie, wit, lichtbalk op het dak,
// drie zijruiten, schuine voorruit, wielen in de wielkasten. Striping sinds 2019: schuine banen "/",
// 2 banen op de voordeur en 1 op het voorspatbord: blauw, rood een baan naar voren (eigenaar: rood).
const char *POL_GROOT[17] = {
    "..................................",
    "..................................",
    "..................................",
    "..................................",
    "..................................",
    "............LLLHlll...............",
    ".....PPPPPPPPPPPPPPPPPP...........",
    "....PWWWWPWWWWWWWPWWWWWP..........",
    "...PWWWWWPWWWWWWWPWWWWWWP.........",
    "..PWWWWWWPWWWWWWWPWWWWWWWWPP......",
    ".PPPPPPPPPuuPPPPuuPPPPuuPPPPuuPP..",
    ".TP.......uuooPPuuooP.......uuooPF",
    ".TP.......uooPPuuooPP.......uooPPO",
    ".PP.......PooPPPPooPP.......PooPPm",
    ".KK.......KKKKKKKKKKK.......KKKKKK",
    "..................................",
    "..................................",
};
const char *POL_KLEIN[12] = {
    "......................",
    "......................",
    "........LLHll.........",
    "....PPPPPPPPPP........",
    "...PWWWPWWWWPWWP......",
    "..PWWWWPWWWWPWWWWPP...",
    ".PPPPPPPuuPPPPuuPPPPu.",
    ".TPPPPPPuuooPPuuooPPuF",
    ".P.....PPooPPP.....PPO",
    ".K.....KKKKKKK.....KKK",
    "......................",
    "......................",
};
// Lifeliner (10 dec, opnieuw getekend naar foto's van de echte ANWB-Lifeliner, Airbus/Eurocopter EC135):
// limoengeel, fenestron (staartrotor in een ring) met vin, dunne staartboom met stabilisator, grote donkere
// voorruit tot in de neus, schuifdeur, motorkap met rotormast, blauw/rode schuine banen voorin, landingssleden.
const char *HELI_GROOT[17] = {
    "..................................",
    "..................................",
    "Lg..................SHS...........",
    ".gg...............gDggDg..........",
    ".gg............gggggggggggg.......",
    ".ggg.........gggggggggggggggg.....",
    ".ggg........ggggWWgWWWWgWWWWWgg...",
    "gSSSg.g....gggggWWgWWWWgWWWWWWWg..",
    "gSHSgggggggggggggggWWWWgWWWWWWWWg.",
    "gSSSg.ggggggggggggggggggggWWWWWWWK",
    ".ggg..g.....ggggggbgBBgRRgBBgRKKK.",
    "..g...........ggggggBgRRgBBgRRg...",
    ".................ggggRRgBBgR......",
    ".................D..l......D......",
    ".................D.........D....D.",
    "..............DDDDDDDDDDDDDDDDDD..",
    "..................................",
};
const char *HELI_KLEIN[12] = {
    "......................",
    "L............SSS......",
    "gg.........gggggg.....",
    ".g.......ggWgWWgWWg...",
    "gSg.....gggggWWgWWWW..",
    "gSgggggggggggggggWWWW.",
    ".g...gggggggggBgRgBggK",
    "..........gggBgRgBgKK.",
    "............ggRgBg....",
    "...........D..l...D..D",
    ".........DDDDDDDDDDDD.",
    "......................",
};
// rotor: {rij, x van, x tot} voor vier standen (draait), rond de rotormast
const int8_t ROTOR_GROOT[4][3] = {{1, 8, 33}, {1, 12, 30}, {1, 17, 25}, {1, 12, 30}};
const int8_t ROTOR_KLEIN[4][3] = {{0, 6, 21}, {0, 9, 19}, {0, 12, 16}, {0, 9, 19}};

// ===================================================================== extra's (versie 5.0)
// Verjaardag, dagoverzicht, jaarteller, weer, zon, slimme stilte, pushberichten, animaties, vuurwerk.
// Alles is aan en uit te zetten in de telefoon-app.

void startBericht(const String &tekst, const char *kleur, const char *rtttl, long duur);  // staat verderop

const char *HAPPY_BIRTHDAY =  // publiek domein; zelfde als in de telefoon-app
    "HappyBirthday:d=4,o=6,b=125:8g.,16g,a,g,c7,2b,8g.,16g,a,g,d7,2c7,8g.,16g,g7,e7,c7,b,a,8f7.,16f7,e7,c7,d7,2c7";

TijdNu tijdNu() {
  TijdNu r = {false, 0, 0, 0, 0, 0, 0, 0, 0};
  if (!tijdGeldig()) return r;
  time_t nu = time(nullptr);
  struct tm t;
  localtime_r(&nu, &t);
  r = {true, t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec, t.tm_wday, t.tm_yday};
  return r;
}
long datumGetal(const TijdNu &t) { return t.jaar * 10000L + t.maand * 100 + t.dag; }

// ---------- verjaardagen (5.62: meer dan een)
void zetJarigen(const String &lijst) {
  nJarig = 0;
  int van = 0;
  while (van < (int)lijst.length() && nJarig < MAX_JARIG) {
    int tot = lijst.indexOf('\n', van);
    if (tot < 0) tot = lijst.length();
    Jarige x;
    if (leesJarige(lijst.substring(van, tot).c_str(), x)) {
      char naam[24];
      schoonTekst(naam, x.n, sizeof(naam));
      kopie(x.n, naam, sizeof(x.n));
      jarigen[nJarig++] = x;
    }
    van = tot + 1;
  }
}
bool bewaarJarigen() {
  String l;
  for (int i = 0; i < nJarig; i++) {
    char r[48];
    const Jarige &x = jarigen[i];
    if (x.j) snprintf(r, sizeof(r), "%02d-%02d-%d %s\n", x.d, x.m, x.j, x.n);
    else snprintf(r, sizeof(r), "%02d-%02d %s\n", x.d, x.m, x.n);
    l += r;
  }
  Preferences prefs;
  prefs.begin("lichtkrant", false);
  bool ok = prefs.putString("vjl", l) || !l.length();  // ook een lege lijst bewaren: anders komt de oude verjaardag terug
  prefs.end();
  return ok;
}
void laadJarigen() {
  Preferences prefs;
  prefs.begin("lichtkrant", true);
  bool heeft = prefs.isKey("vjl");
  String l = heeft ? prefs.getString("vjl", "") : String();
  String oudDatum = prefs.getString("vj", ""), oudNaam = prefs.getString("vn", "JARIG");
  prefs.end();
  if (heeft) { zetJarigen(l); return; }
  // de ene verjaardag van voor 5.62 gaat mee
  if (oudNaam != "JARIG" && !inst.welkomNaam[0]) kopie(inst.welkomNaam, oudNaam.c_str(), sizeof(inst.welkomNaam));
  if (oudDatum.length() == 5) zetJarigen(oudDatum + " " + (oudNaam == "JARIG" ? String() : oudNaam));
  bewaarJarigen();
}
int aantalJarig() {
  TijdNu t = tijdNu();
  if (!inst.vjAan || !t.ok) return 0;
  int n = 0;
  for (int i = 0; i < nJarig; i++) n += jarigOp(jarigen[i], t.dag, t.maand, t.jaar);
  return n;
}
bool isJarig() { return aantalJarig() > 0; }
// Een bericht voor nummer i, of (i < 0) voor iedereen die vandaag jarig is
void jarigBericht(int i) {
  TijdNu t = tijdNu();
  char namen[70] = "";
  int leeftijd = 0, n = 0;
  for (int k = 0; k < nJarig; k++) {
    if (i >= 0 ? k != i : !jarigOp(jarigen[k], t.dag, t.maand, t.jaar)) continue;
    if (!jarigen[k].n[0]) continue;
    if (n++) strlcat(namen, " EN ", sizeof(namen));
    strlcat(namen, jarigen[k].n, sizeof(namen));
    if (jarigen[k].j && t.ok) leeftijd = t.jaar - jarigen[k].j;
  }
  char b[104];
  if (n == 1 && leeftijd > 0 && leeftijd < 130) snprintf(b, sizeof(b), "HIEP HIEP HOERA! %s WORDT %d!", namen, leeftijd);
  else snprintf(b, sizeof(b), "HIEP HIEP HOERA! GEFELICITEERD %s!", namen);
  startBericht(b, "regenboog", HAPPY_BIRTHDAY, 90);
  fxStart(3);
}

// ---------- dagoverzicht en jaarteller
// Vandaag: totaal, per dienst, A0 en A1. De laatste 7 dagen staan in het geheugen (voor de app).
DagTelling vandaagT = {0, 0, {0, 0, 0, 0, 0}, 0, 0};
JaarTelling jaarT = {0, 0, 0, 0, 0, 0, 0};
Melding laatsteMelding;  // voor "laatste melding herhalen"
bool heeftLaatste = false;

void laadTellingen() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  prefs.begin("tel", true);
  if (prefs.getBytesLength("v") == sizeof(vandaagT)) prefs.getBytes("v", &vandaagT, sizeof(vandaagT));
  if (prefs.getBytesLength("j") == sizeof(jaarT)) prefs.getBytes("j", &jaarT, sizeof(jaarT));
  prefs.end();
  // 5.81 (op verzoek): het record "RECORD: .. A1 .. MMT" begint een keer opnieuw; de jaartellers blijven staan.
  prefs.begin("tel", false);
  if (!prefs.getBool("rec581", false)) {
    jaarT.recA1 = jaarT.recMmt = 0;
    jaarT.recA1Dag = jaarT.recMmtDag = 0;
    prefs.putBytes("j", &jaarT, sizeof(jaarT));
    prefs.putBool("rec581", true);  // pas daarna: valt de stroom ertussen weg, dan gebeurt het nog een keer
  }
  prefs.end();
}
void bewaarTellingen() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  prefs.begin("tel", false);
  prefs.putBytes("v", &vandaagT, sizeof(vandaagT));
  prefs.putBytes("j", &jaarT, sizeof(jaarT));
  prefs.end();
}
// Geschiedenis bewaren, zodat die een stroomstoring overleeft (versie 5.1). Alleen de laatste 20 meldingen,
// want het instellingengeheugen (NVS) is maar 20 kB. 20 x 160 bytes = 3,2 kB.
#define LOG_BEWAAR 12
void bewaarLogboek() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  LogRegel *b = (LogRegel *)malloc(LOG_BEWAAR * sizeof(LogRegel));
  if (!b) return;  // volgende melding beter
  int n = logN < LOG_BEWAAR ? logN : LOG_BEWAAR;
  for (int i = 0; i < n; i++) b[i] = logboek.lees((logPos - n + i + MAX_LOG) % MAX_LOG);  // oudste eerst
  prefs.begin("log", false);
  prefs.putBytes("b", b, n * sizeof(LogRegel));
  prefs.end();
  free(b);
}
void laadLogboek() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  LogRegel *b = (LogRegel *)malloc(LOG_BEWAAR * sizeof(LogRegel));
  if (!b) return;
  prefs.begin("log", true);
  size_t l = prefs.getBytesLength("b");
  if (l && l % sizeof(LogRegel) == 0 && l <= LOG_BEWAAR * sizeof(LogRegel)) {
    prefs.getBytes("b", b, l);
    int n = l / sizeof(LogRegel);
    for (int i = 0; i < n; i++) logboek.zet(i, b[i]);
    logN = n;
    logPos = n % MAX_LOG;
  }
  prefs.end();
  free(b);
}
// Nieuwe dag (of nieuw jaar)? Dan de oude dag in de geschiedenis (7 dagen) en opnieuw beginnen.
// ---------- statistiek per uur en per weekdag (5.19), bewaard in het geheugen "stat"
uint16_t statUur[24], statWdag[7];
int statMaand = -1;
uint16_t statMaandMax = 0;  // drukste eerdere dag van deze maand
void laadStat() {
  Preferences sp;
  sp.begin("stat", true);
  if (sp.getBytesLength("u") == sizeof(statUur)) sp.getBytes("u", statUur, sizeof(statUur));
  if (sp.getBytesLength("w") == sizeof(statWdag)) sp.getBytes("w", statWdag, sizeof(statWdag));
  statMaand = sp.getInt("m", -1);
  statMaandMax = sp.getUShort("mm", 0);
  sp.end();
}
void bewaarStat() {
  Preferences sp;
  sp.begin("stat", false);
  sp.putBytes("u", statUur, sizeof(statUur));
  sp.putBytes("w", statWdag, sizeof(statWdag));
  sp.putInt("m", statMaand);
  sp.putUShort("mm", statMaandMax);
  sp.end();
}
// "Vandaag de drukste dag van de maand" (minstens 8 meldingen)
// Niet op de eerste dag: dan is er nog niets om mee te vergelijken en stond het er elke 1e van de maand, ook op nieuwjaarsdag (5.56.1).
bool recordVandaag() { return vandaagT.tot >= 8 && statMaandMax && vandaagT.tot > statMaandMax; }

void controleerTellingDag() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  TijdNu t = tijdNu();
  if (!t.ok) return;
  long d = datumGetal(t);
  if (vandaagT.datum == d) return;
  if (vandaagT.datum) {
    DagTelling hist[7];
    memset(hist, 0, sizeof(hist));
    prefs.begin("tel", false);
    if (prefs.getBytesLength("h") == sizeof(hist)) prefs.getBytes("h", hist, sizeof(hist));
    memmove(&hist[1], &hist[0], sizeof(DagTelling) * 6);
    hist[0] = vandaagT;
    if (statMaand != t.maand) { statMaand = t.maand; statMaandMax = 0; }  // nieuwe maand: opnieuw tellen
    else if (vandaagT.tot > statMaandMax) statMaandMax = vandaagT.tot;
    bewaarStat();
    prefs.putBytes("h", hist, sizeof(hist));
    prefs.end();
  }
  memset(&vandaagT, 0, sizeof(vandaagT));
  vandaagT.datum = d;
  if (jaarT.jaar != t.jaar) {  // nieuw jaar: jaartelling opnieuw, het record blijft
    jaarT.jaar = t.jaar;
    jaarT.mmt = jaarT.a1 = 0;
  }
  bewaarTellingen();
}
void werkRecordsBij() {
  if (vandaagT.a1 > jaarT.recA1) { jaarT.recA1 = vandaagT.a1; jaarT.recA1Dag = vandaagT.datum; }
  if (vandaagT.dienst[D_MMT] > jaarT.recMmt) { jaarT.recMmt = vandaagT.dienst[D_MMT]; jaarT.recMmtDag = vandaagT.datum; }
}
void telMelding(const Melding &m) {
  controleerTellingDag();
  if (!vandaagT.datum) return;  // tijd nog onbekend
  vandaagT.tot++;
  {
    TijdNu tn = tijdNu();
    if (tn.ok) { if (statUur[tn.uur] < 65000) statUur[tn.uur]++; if (statWdag[tn.wdag] < 65000) statWdag[tn.wdag]++; bewaarStat(); }
  }
  if (m.dienst < 5) vandaagT.dienst[m.dienst]++;
  if (m.crit || !strcmp(m.prio, "A0")) { vandaagT.a0++; reaGebeurt(); }
  bool a1 = m.dienst == D_AMBU && !strcmp(m.prio, "A1");
  if (a1) { vandaagT.a1++; jaarT.a1++; }
  if (m.dienst == D_MMT) jaarT.mmt++;
  werkRecordsBij();
  bewaarTellingen();
}
// Een rit die al geteld is, kreeg een hogere prioriteit (A2 werd A1, A1 werd A0): die prioriteit ook meetellen, de melding zelf niet nog eens.
void telOpgeschaald(bool a0, bool a1) {
  if (!a0 && !a1) return;
  controleerTellingDag();
  if (!vandaagT.datum) return;
  if (a0) vandaagT.a0++;
  if (a1) { vandaagT.a1++; jaarT.a1++; }
  werkRecordsBij();
  bewaarTellingen();
}
// "VANDAAG 14 MELDINGEN: 10 AMBU, 2 BRW, 1 POL, 1 LIFELINER"
void maakOverzicht(char *b, size_t n) {
  if (!vandaagT.tot) { kopie(b, "VANDAAG GEEN MELDINGEN", n); return; }
  snprintf(b, n, "VANDAAG %u %s:", vandaagT.tot, vandaagT.tot == 1 ? "MELDING" : "MELDINGEN");
  const char *naam[5] = {"AMBU", "BRW", "POL", "LIFELINER", "OVERIG"};
  const uint8_t volg[5] = {D_AMBU, D_BRW, D_POL, D_MMT, D_MELD};
  bool eerste = true;
  for (int i = 0; i < 5; i++) {
    uint16_t c = vandaagT.dienst[volg[i]];
    if (!c) continue;
    char s[24];
    snprintf(s, sizeof(s), "%s %u %s", eerste ? "" : ",", c, naam[i]);
    plak(b, s, n);
    eerste = false;
  }
  if (vandaagT.a0) {
    char s[16];
    snprintf(s, sizeof(s), ", %u A0", vandaagT.a0);
    plak(b, s, n);
  }
}

// ---------- afstand en richting vanaf huis (versie 5.19)
// De feed geeft alleen een plaatsnaam. Voor een ruwe afstand ("7 KM ZO") staan hier de plaatsen in de buurt met hun
// coördinaten (lengte-/breedtegraad, op ongeveer een kilometer nauwkeurig). Onbekende plaats: geen afstand.
extern const char *WEER_LAT;
extern const char *WEER_LON;
struct PlaatsPos { const char *naam; float lat, lon; };
const PlaatsPos PLAATSEN[] = {
    {"DEN BOSCH", 51.699f, 5.304f}, {"HERTOGENBOSCH", 51.699f, 5.304f}, {"ROSMALEN", 51.717f, 5.367f}, {"VUGHT", 51.655f, 5.287f},
    {"HEESWIJK", 51.649f, 5.474f}, {"DINTHER", 51.649f, 5.474f}, {"SCHIJNDEL", 51.617f, 5.433f}, {"GESTEL", 51.640f, 5.352f},
    {"BERLICUM", 51.678f, 5.399f}, {"DEN DUNGEN", 51.666f, 5.371f}, {"ENGELEN", 51.714f, 5.276f}, {"BOKHOVEN", 51.737f, 5.234f},
    {"OIRSCHOT", 51.503f, 5.317f}, {"BOXTEL", 51.590f, 5.325f}, {"ESCH", 51.612f, 5.292f}, {"HAAREN", 51.605f, 5.220f},
    {"UDEN", 51.660f, 5.617f}, {"VEGHEL", 51.617f, 5.542f}, {"OSS", 51.767f, 5.517f}, {"HEUSDEN", 51.733f, 5.133f},
    {"DRUNEN", 51.683f, 5.133f}, {"WAALWIJK", 51.683f, 5.067f}, {"TILBURG", 51.561f, 5.092f}, {"EINDHOVEN", 51.442f, 5.470f},
    {"OEDENRODE", 51.567f, 5.467f}, {"HELMOND", 51.479f, 5.657f}, {"EMPEL", 51.733f, 5.317f}, {"MEERWIJK", 51.717f, 5.317f},
    {"HEESCH", 51.733f, 5.533f}, {"NISTELRODE", 51.700f, 5.567f}, {"LOON OP ZAND", 51.628f, 5.077f}, {"BREDA", 51.572f, 4.768f},
    {"NIJMEGEN", 51.843f, 5.853f}, {"UTRECHT", 52.091f, 5.121f}, {"GELDROP", 51.419f, 5.559f}, {"VELDHOVEN", 51.418f, 5.405f}};
const char *RICHTING8[8] = {"N", "NO", "O", "ZO", "Z", "ZW", "W", "NW"};
// km en kompashoek (graden, 0 = noord) van huis naar de plaats; false als de plaats niet in de lijst staat
int plaatsIndex(const char *plaats) {  // -1 = onbekend (geen struct als resultaat: de prototypegenerator van Arduino struikelt daarover)
  char p[40];
  size_t j = 0;
  for (size_t i = 0; plaats[i] && j + 1 < sizeof(p); i++) {
    char c = plaats[i];
    if (c == '\'' || c == '-' || c == '.') { if (c == '-') p[j++] = ' '; continue; }
    p[j++] = (c >= 'a' && c <= 'z') ? c - 32 : c;
  }
  p[j] = 0;
  for (unsigned i = 0; i < sizeof(PLAATSEN) / sizeof(PLAATSEN[0]); i++) {
    // alleen hele woorden (5.54): anders is HEESCH gelijk aan ESCH en ROSSUM aan OSS. Gestel staat voor Sint-Michielsgestel, niet voor Moergestel.
    if (heelWoord(p, strcmp(PLAATSEN[i].naam, "GESTEL") ? PLAATSEN[i].naam : "MICHIELSGESTEL")) return (int)i;
  }
  return -1;
}
bool plaatsAfstand(const char *plaats, float &km, float &graden) {
  int pi = plaatsIndex(plaats);
  if (pi >= 0) {
    float la0 = atof(WEER_LAT), lo0 = atof(WEER_LON);
    float dy = (PLAATSEN[pi].lat - la0) * 111.2f, dx = (PLAATSEN[pi].lon - lo0) * 111.2f * cosf(la0 * 0.0174533f);
    km = sqrtf(dx * dx + dy * dy);
    graden = atan2f(dx, dy) * 57.2958f;
    if (graden < 0) graden += 360;
    return true;
  }
  return false;
}
// Geschatte aanrijtijd (5.28): uitruktijd + rijtijd met spoed. De rijtijd komt uit Rijtijden.h: vooraf uitgerekend met een echte routedienst
// (OSRM, wegen en snelheden van OpenStreetMap) van de snelste van de 6 dichtstbijzijnde posten naar het midden van de plaats, x 0,75 voor spoed.
// Staat een plaats niet in de tabel, dan valt hij terug op vliegafstand x 1,35 bij 70 km/u (alleen als er een post binnen 8 km is).
// Op de ESP zelf is geen routedienst of adres: een straat uit de melding geeft dus geen nauwkeuriger tijd, de plaats blijft het midden.
// echt = gemiddelde van de regio Brabant-Noord (uitruk + rijden): ambulance A1 8,3 min (RIVM/AZN, 2016), brandweer 9,4 min (CBS, 2019).
#define UITRUK_AMBU_MIN 1.0f
#define UITRUK_BRW_MIN 5.0f
#define SPOED_FACTOR 0.75f
bool aanrijSchatting(const char *plaats, uint8_t dienst, int &schat, int &echt, char *vanuit) {
  if (vanuit) vanuit[0] = 0;
  if (dienst != D_MMT && dienst != D_BRW) return false;  // 5.38: gewone ambulance toont geen ETA meer, alleen MMT (rekent met de ambulancetijden) en brandweer
  int pi = plaatsIndex(plaats);
  if (pi < 0) return false;
  float uitruk = dienst == D_MMT ? UITRUK_AMBU_MIN : UITRUK_BRW_MIN, rij = 0;
  uint16_t sec = dienst == D_MMT ? RIJTIJD_AMBU[pi] : RIJTIJD_BRW[pi];
  if (sec > 0) {
    rij = sec * SPOED_FACTOR / 60.0f;
    if (vanuit) {  // (5.31) naam van de plaats waar de snelste post staat: de dichtstbijzijnde plaats uit de lijst, binnen 3 km
      const PostPos &po = dienst == D_MMT ? POSTEN_AMBU[RIJPOST_AMBU[pi]] : POSTEN_BRW[RIJPOST_BRW[pi]];
      float bk = 3.0f;
      for (unsigned i = 0; i < sizeof(PLAATSEN) / sizeof(PLAATSEN[0]); i++) {
        if (!strcmp(PLAATSEN[i].naam, "HERTOGENBOSCH")) continue;
        float dy = (PLAATSEN[i].lat - po.lat) * 111.2f, dx = (PLAATSEN[i].lon - po.lon) * 111.2f * cosf(po.lat * 0.0174533f);
        float d = sqrtf(dx * dx + dy * dy);
        if (d < bk) { bk = d; kopie(vanuit, PLAATSEN[i].naam, 16); }
      }
    }
  }
  else {
    const PostPos *lijst = dienst == D_MMT ? POSTEN_AMBU : POSTEN_BRW;
    unsigned n = dienst == D_MMT ? sizeof(POSTEN_AMBU) / sizeof(POSTEN_AMBU[0]) : sizeof(POSTEN_BRW) / sizeof(POSTEN_BRW[0]);
    float best = 1e9f, cs = cosf(PLAATSEN[pi].lat * 0.0174533f);
    for (unsigned i = 0; i < n; i++) {
      float dy = (lijst[i].lat - PLAATSEN[pi].lat) * 111.2f, dx = (lijst[i].lon - PLAATSEN[pi].lon) * 111.2f * cs;
      float d = sqrtf(dx * dx + dy * dy);
      if (d < best) best = d;
    }
    if (best > 8) return false;
    rij = best * 1.35f * 60.0f / 70.0f;
  }
  schat = (int)lroundf(uitruk + (rij < 1 ? 1 : rij));
  echt = dienst == D_MMT ? 8 : 9;
  return true;
}
// Teller per soort eenheid (5.20): "3 TS, 2 HV". Het woord voor een nummer ("TS 21-2432") is de soort; zonder woord de dienst.
void maakTeller(const Melding &m, char *uit, size_t n) {
  char soort[4][6];
  int aantal[4] = {0, 0, 0, 0}, ns = 0;
  char laatsteWoord[6] = "";
  const char *c = m.eenheden;
  while (*c) {
    while (*c == ' ') c++;
    const char *b = c;
    while (*c && *c != ' ') c++;
    int len = c - b;
    if (!len) break;
    bool streep = false, cijfer = false, letters = true;
    for (int i = 0; i < len; i++) {
      if (b[i] == '-') streep = true;
      if (b[i] >= '0' && b[i] <= '9') cijfer = true;
      if (!((b[i] >= 'A' && b[i] <= 'Z') || b[i] == '/')) letters = false;
    }
    if (streep && cijfer) {
      const char *w = laatsteWoord[0] ? laatsteWoord : DIENST_KORT[m.dienst < 5 ? m.dienst : 4];
      int k = 0;
      while (k < ns && strcmp(soort[k], w)) k++;
      if (k == ns && ns < 4) { kopie(soort[ns], w, 6); k = ns++; }
      if (k < ns) aantal[k]++;
      laatsteWoord[0] = 0;
    } else if (letters && len <= 4) {
      kopie(laatsteWoord, "", 6);
      for (int i = 0; i < len && i < 5; i++) { laatsteWoord[i] = b[i]; laatsteWoord[i + 1] = 0; }
    }
  }
  uit[0] = 0;
  for (int k = 0; k < ns; k++) {
    char t[16];
    snprintf(t, sizeof(t), "%s%d %s", k ? ", " : "", aantal[k], soort[k]);
    strlcat(uit, t, n);
  }
}

// Aantal eenheden in de eenhedentekst: woorden met een cijfer en een streepje ("21-121", "TS 21-2432")
int telEenheden(const char *e) {
  int n = 0;
  bool streep = false, cijfer = false, woord = false;
  for (const char *c = e;; c++) {
    if (*c == ' ' || !*c) {
      if (woord && streep && cijfer) n++;
      woord = streep = cijfer = false;
      if (!*c) break;
    } else {
      woord = true;
      if (*c == '-') streep = true;
      if (*c >= '0' && *c <= '9') cijfer = true;
    }
  }
  return n;
}

// Elke minuut: verjaardag (08:00, 12:00, 18:00), dagoverzicht (22:00), vuurwerk (1 januari 00:00).
#define VUURWERK_MS 600000UL  // nieuwjaar: 10 minuten (5.81)
extern bool showAan;
extern const char *vuurRegel1, *vuurRegel2;
void stopVuurwerk();
uint32_t feestTot = 0;
bool nieuwjaar = false;  // het vuurwerk van 1 januari loopt, of wacht tot een melding van het scherm is
int laatsteExtraMinuut = -1;
void controleerExtra() {
  TijdNu t = tijdNu();
  if (!t.ok) return;
  int sl = t.ydag * 1440 + t.uur * 60 + t.min;
  if (sl == laatsteExtraMinuut) return;
  laatsteExtraMinuut = sl;
  controleerTellingDag();
  if (t.min == 0 && !isNacht()) fxStart(5);
  if (t.min == 0 && (t.uur == 8 || t.uur == 12 || t.uur == 18) && isJarig() && !isNacht()) jarigBericht(-1);
  if (t.min == 0 && t.uur == 22 && inst.overzicht && !bericht.actief) {
    char b[100];
    maakOverzicht(b, sizeof(b));
    startBericht(b, "#ffaa3c", "", 60);
  }
  if (t.maand == 1 && t.dag == 1 && t.uur == 0 && t.min == 0 && t.sec < 50 && inst.vuurwerk) {
    feestTot = millis() + VUURWERK_MS;
    showAan = false;  // een feestshow die nog liep, maakt plaats
    vuurRegel1 = vuurRegel2 = nullptr;
    stopVuurwerk();
    nieuwjaar = true;
    schermOpnieuw = true;
  }
}

// ---------- weer (Open-Meteo, gratis, zonder account), elke 15 minuten in de feed-taak
// Plek: Den Bosch. Woon je ergens anders, pas dan deze twee getallen aan.
const char *WEER_LAT = "51.69";
const char *WEER_LON = "5.30";
const char *WEER_PROVINCIE = "NL013";  // provinciecode voor de weerwaarschuwingen: NL013 = Noord-Brabant (5.52)
struct Weer { bool geldig; float temp; int code; int kans; uint32_t wanneer; int bft; int windGr; } weer = {false, 0, 0, 0, 0, -1, 0};
volatile uint16_t weerVersie = 0;
int weerFout = 0;  // 0 = ok, anders http-code of -1

// zoek "naam": en lees het getal erachter
bool jsonGetal(const char *s, const char *naam, float &uit) {
  char z[40];
  snprintf(z, sizeof(z), "\"%s\":", naam);
  const char *p = strstr(s, z);
  if (!p) return false;
  p += strlen(z);
  if (*p == '[') p++;
  char *e;
  float v = strtof(p, &e);
  if (e == p) return false;
  uit = v;
  return true;
}
bool haalWeer() {
  WiFiClientSecure veilig;
  veilig.setHandshakeTimeout(15);  // seconden; standaard is dat 120, en zo lang hield een haperende server al ons geheugen vast (5.55)
  veilig.setInsecure();
  char url[260];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%s&longitude=%s&current=temperature_2m,weather_code,wind_speed_10m,wind_direction_10m&wind_speed_unit=ms"
           "&hourly=precipitation_probability&forecast_hours=3&timezone=Europe%%2FAmsterdam",
           WEER_LAT, WEER_LON);
  // Eerst gewoon http (geen TLS: kost veel geheugen, en dat ontbrak waarschijnlijk), dan pas https.
  String s;
  weerFout = 0;
  for (int poging = 0; poging < 2; poging++) {
    // 5.51: "gewoon" MOET voor h2 staan. h2 ruimt als laatste op en spreekt dan zijn verbinding nog aan; stond die
    // verbinding in een kleiner blok, dan was hij al weg en werd er in vrijgegeven geheugen geschreven (crash pbuf_free).
    WiFiClient gewoon;
    HTTPClient h2;
    h2.setTimeout(8000);
    String u = String(url);
    bool ok = false;
    if (poging == 0) {
      u.replace("https://", "http://");
      dnsVoor(u);
      ok = h2.begin(gewoon, u);
      if (ok) { int c2 = h2.GET(); if (c2 == 200) { s = h2.getString(); h2.end(); break; } weerFout = c2; }
      h2.end();
    } else {
      dnsVoor(u);
      ok = h2.begin(veilig, u);
      if (ok) { int c2 = h2.GET(); if (c2 == 200) { s = h2.getString(); h2.end(); break; } weerFout = c2; }
      h2.end();
    }
  }
  if (!s.length()) { if (!weerFout) weerFout = -1; return false; }
  const char *c = strstr(s.c_str(), "\"current\":{");
  const char *h = strstr(s.c_str(), "\"hourly\":{");
  float t, w;
  if (!c || !jsonGetal(c, "temperature_2m", t) || !jsonGetal(c, "weather_code", w)) { weerFout = -4; return false; }  // wel antwoord, maar onleesbaar
  int kans = 0;
  if (h) {  // hoogste regenkans in de komende 3 uur
    const char *p = strstr(h, "\"precipitation_probability\":[");
    if (p) {
      p = strchr(p, '[') + 1;
      for (int i = 0; i < 3 && p && *p && *p != ']'; i++) {
        int v = atoi(p);
        if (v > kans) kans = v;
        p = strchr(p, ',');
        if (p) p++;
      }
    }
  }
  float ws, wd;  // wind (5.19): m/s -> Beaufort, richting waar de wind VANDAAN komt
  if (jsonGetal(c, "wind_speed_10m", ws) && jsonGetal(c, "wind_direction_10m", wd)) {
    weer.bft = (int)lroundf(powf(ws / 0.836f, 2.0f / 3.0f));
    weer.windGr = (int)wd;
  } else weer.bft = -1;
  weer.temp = t;
  weer.code = (int)w;
  weer.kans = kans;
  weer.wanneer = millis();
  weer.geldig = true;
  weerVersie++;
  return true;
}

// Weerplaatje 9x7: 0 zon, 1 maan, 2 half bewolkt, 3 bewolkt, 4 regen, 5 sneeuw, 6 onweer, 7 mist
const char *WEER_ICO[8][7] = {
    {"....Z....", ".Z.....Z.", "...ZZZ...", "Z.ZZZZZ.Z", "...ZZZ...", ".Z.....Z.", "....Z...."},
    {"...MMM...", "..MM.....", ".MM......", ".MM......", ".MM......", "..MM...M.", "...MMMM.."},
    {".Z.......", "..ZZ.....", ".ZZ.WW...", "ZZ.WWWWW.", "..WWWWWWW", "..WWWWWWW", "...WWWWW."},
    {"...WW....", "..WWWWW..", ".WWWWWWW.", "WWWWWWWWW", "WWWWWWWWW", ".WWWWWWW.", "........."},
    {"..WWWW...", ".WWWWWWW.", "WWWWWWWWW", ".WWWWWWW.", ".D..D..D.", "D..D..D..", "........."},
    {"..WWWW...", ".WWWWWWW.", "WWWWWWWWW", ".WWWWWWW.", ".S..S..S.", "...S..S..", ".S......."},
    {"..WWWW...", ".WWWWWWW.", "WWWWWWWWW", ".WWWWWWW.", "....ZZ...", "...ZZ....", "....Z...."},
    {"WWWWWWW..", ".........", "..WWWWWWW", ".........", "WWWWWWW..", ".........", "..WWWWWWW"}};
int weerSoort(int code, bool nacht) {
  if (code <= 1) return nacht ? 1 : 0;
  if (code == 2) return nacht ? 3 : 2;
  if (code == 3) return 3;
  if (code == 45 || code == 48) return 7;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return 5;
  if (code >= 95) return 6;
  if (code >= 51) return 4;
  return 3;
}

// ---------- zonsopkomst en -ondergang (NOAA-benadering), voor de helderheid
int zonOpMin = -1, zonOnderMin = -1, zonUur = -1;
void berekenZon(const TijdNu &t) {
  // Elk uur opnieuw. Dat was een keer per dag, om middernacht: op de dag dat de zomer- of wintertijd ingaat (28 maart en 31 oktober 2027)
  // stonden zonsopkomst en -ondergang daardoor de hele dag een uur verkeerd (5.56.1).
  if (zonUur == t.ydag * 24 + t.uur) return;
  zonUur = t.ydag * 24 + t.uur;
  const float lat = atof(WEER_LAT) * DEG_TO_RAD, lon = atof(WEER_LON);
  float g = 2 * PI / 365.0f * t.ydag;
  float eqt = 229.18f * (0.000075f + 0.001868f * cos(g) - 0.032077f * sin(g) - 0.014615f * cos(2 * g) - 0.040849f * sin(2 * g));
  float decl = 0.006918f - 0.399912f * cos(g) + 0.070257f * sin(g) - 0.006758f * cos(2 * g) + 0.000907f * sin(2 * g) -
               0.002697f * cos(3 * g) + 0.00148f * sin(3 * g);
  float ha = acos(cos(90.833f * DEG_TO_RAD) / (cos(lat) * cos(decl)) - tan(lat) * tan(decl)) * RAD_TO_DEG;
  // tijdzone: verschil tussen lokale tijd en UTC (winter 60, zomer 120 minuten)
  time_t nu = time(nullptr);
  struct tm lt, ut;
  localtime_r(&nu, &lt);
  gmtime_r(&nu, &ut);
  int tz = (lt.tm_hour - ut.tm_hour) * 60 + (lt.tm_min - ut.tm_min);
  if (tz < -720) tz += 1440;
  if (tz > 720) tz -= 1440;
  float midden = 720 - 4 * lon - eqt + tz;
  zonOpMin = (int)(midden - 4 * ha);
  zonOnderMin = (int)(midden + 4 * ha);
}
// Is de zon onder? Voor maan of zon op het weerplaatje en in de lucht. Dit was altijd "voor 7 of na 19 uur": 's winters scheen er om half
// zes 's middags een zon in het donker, en in juni stond er een maan terwijl het nog uren licht was (5.54).
bool zonIsOnder(const TijdNu &t) {
  if (!t.ok) return false;
  berekenZon(t);
  int m = t.uur * 60 + t.min;
  return m < zonOpMin || m >= zonOnderMin;
}
// 1 = dag, 0.3 = nacht; een uur lang geleidelijk rond zonsopkomst en -ondergang
float zonFactor() {
  TijdNu t = tijdNu();
  if (!t.ok) return 1;
  berekenZon(t);
  int m = t.uur * 60 + t.min;
  float d = 1;
  if (m < zonOpMin - 30 || m > zonOnderMin + 30) d = 0;
  else if (m < zonOpMin + 30) d = (m - (zonOpMin - 30)) / 60.0f;
  else if (m > zonOnderMin - 30) d = ((zonOnderMin + 30) - m) / 60.0f;
  return 0.3f + 0.7f * d;
}

// ---------- alleen geluid als je thuis bent (5.62, Aanwezig.h)
void gezienNu() { thuisLaatst = millis(); if (!thuisLaatst) thuisLaatst = 1; }
bool telefoonThuis() { return thuisLaatst && verstreken(millis(), thuisLaatst) <= inst.wegNa * 60000UL; }
bool niemandThuis() { return inst.stilAfwezig && inst.telIp[0] && !telefoonThuis(); }
bool magGeluid() { return !niemandThuis(); }
void bewaarMac() {
  Preferences prefs;
  prefs.begin("lichtkrant", false);
  if (telMacBekend) opslagCheck(prefs.putBytes("tm", telMac, 6)); else prefs.remove("tm");
  prefs.end();
}
// Vraagt de telefoon of hij er is. In de feed-taak (kern 0).
bool telefoonAntwoordt() {
  IPAddress a;
  if (!a.fromString(inst.telIp)) return false;
  ArpWerk w = {};
  w.ip = (uint32_t)a;
  if (telMacBekend) arpLuister(w.ip, telMac);
  w.wat = 1;
  arpDoe(w);
  vTaskDelay(pdMS_TO_TICKS(600));
  if (telMacBekend) return arpGehoord && verstreken(millis(), arpGehoord) < 15000;  // ook wat hij sinds de vorige keer zelf stuurde
  w.wat = 0;
  if (!arpDoe(w) || !w.gevonden) return false;
  memcpy(telMac, w.mac, 6);  // de eerste keer: zijn MAC-adres onthouden
  telMacBekend = true;
  bewaarMac();
  arpLuister(w.ip, telMac);
  return true;
}
// Al een tijdje niets van hem: kijk in het hele netwerk of zijn MAC-adres nu op een ander adres zit, 8 adressen per keer.
void zoekTelefoon() {
  static uint8_t blok = 0;
  if (!telMacBekend) return;
  IPAddress ik = WiFi.localIP();
  ArpWerk w = {};
  w.wat = 1;
  for (int i = 0; i < 8; i++) {
    int n = blok * 8 + i;
    if (n == 0 || n == 255 || n == ik[3]) continue;
    w.ip = (uint32_t)IPAddress(ik[0], ik[1], ik[2], n);
    arpDoe(w);
  }
  blok = (blok + 1) % 32;
  vTaskDelay(pdMS_TO_TICKS(500));
  w.wat = 2;
  memcpy(w.mac, telMac, 6);
  IPAddress oud;
  w.ip = oud.fromString(inst.telIp) ? (uint32_t)oud : 0;
  if (!arpDoe(w) || !w.gevonden) return;
  IPAddress nieuw(w.ip);
  kopie(inst.telIp, nieuw.toString().c_str(), sizeof(inst.telIp));
  Serial.printf("Telefoon mogelijk op %s\n", inst.telIp);  // de volgende controle vraagt het hem daar zelf
}
void controleerAanwezig() {
  if (!(inst.stilAfwezig || inst.welkomAan) || !inst.telIp[0] || WiFi.status() != WL_CONNECTED) return;
  rtcFeed = 14;  // 14 = telefoon controleren
  bool er = telefoonAntwoordt();
  if (!er && (!thuisLaatst || verstreken(millis(), thuisLaatst) > 120000)) zoekTelefoon();
  if (er) gezienNu();
  welkomKijk(er);  // 5.61
}
// Om de 10 seconden, ook tussen de rondes van de feed door
void aanwezigTussendoor() {
  static uint32_t volgende = 0;
  if ((diagBits & 2) || !isTijd(millis(), volgende)) return;
  volgende = millis() + 10000;
  uint8_t was = rtcFeed;
  controleerAanwezig();
  rtcFeed = was;
}

// ---------- afstandsbediening via ntfy (versie 5.12)
// Seinpost (webapp op GitHub Pages) kan niet rechtstreeks met de lichtkrant praten (https -> http wordt geblokkeerd).
// Daarom publiceert hij een opdracht ("p=/api/bericht&q=tekst%3D...&t=tijd", url-gecodeerd) op ntfy.sh/<pushonderwerp>-bed en
// vraagt de lichtkrant elke 30 seconden (na elke keer P2000 ophalen) of er iets staat. Het onderwerp is het wachtwoord: minstens 16 tekens.
String urlOntcijfer(const String &t) {
  String o;
  o.reserve(t.length());
  for (unsigned i = 0; i < t.length(); i++) {
    char c = t[i];
    if (c == '+') o += ' ';
    else if (c == '%' && i + 2 < t.length() + 0 && isxdigit(t[i + 1]) && isxdigit(t[i + 2])) {
      o += (char)strtol(t.substring(i + 1, i + 3).c_str(), nullptr, 16);
      i += 2;
    } else o += c;
  }
  return o;
}
String urlVeld(const String &q, const char *naam) {
  String sl = String("&") + q;
  String zoek = String("&") + naam + "=";
  int a = sl.indexOf(zoek);
  if (a < 0) return "";
  a += zoek.length();
  int e = sl.indexOf('&', a);
  return urlOntcijfer(sl.substring(a, e < 0 ? sl.length() : e));
}
// Haal een tekstveld uit een JSON-regel van ntfy ("key":"waarde") en pak de JSON-escapes uit (ntfy schrijft & soms als \u0026).
String ntfyJsonTekst(const String &r, const char *sleutel) {
  String zoek = String("\"") + sleutel + "\":\"";
  int a = r.indexOf(zoek);
  if (a < 0) return "";
  a += zoek.length();
  String o;
  for (int i = a; i < (int)r.length(); i++) {
    char c = r[i];
    if (c == '"') return o;
    if (c == '\\' && i + 1 < (int)r.length()) {
      char d = r[++i];
      if (d == 'u' && i + 4 < (int)r.length()) {
        long u = strtol(r.substring(i + 1, i + 5).c_str(), nullptr, 16);
        o += u < 128 ? (char)u : '?';
        i += 4;
      } else if (d == 'n') o += '\n';
      else if (d == 't') o += '\t';
      else o += d;  // \" \\ \/
    } else o += c;
  }
  return "";
}
// Wat Seinpost op afstand mag doen: precies de paden uit de telefoon-app, maar niet wifi, herstart, wachtwoord of de .bin-update.
const char *const AFSTAND_PADEN[] = {"/api/bericht", "/api/bericht/stop", "/api/test", "/api/herhaal", "/api/overzicht", "/api/feest", "/api/inst", "/api/speel",
                                     "/api/fav", "/api/plan", "/api/plan/wis", "/api/eigen", "/api/vuurwerk/test", "/api/jarig/test", "/api/jarigen", "/api/welkom/test", "/api/weer/test",
                                     "/api/nood", "/api/nood/test", "/api/nood/stop", "/api/effect", "/api/effect/stop",
                                     "/api/teken/toon", "/api/teken/stop", "/api/bui/test", "/api/code/test", "/api/rea"};  // versie 5.17: update/zoek niet meer op afstand (kon bij een herhaald bericht een herstart-lus geven)
bool afstandPadMag(const String &p) {
  for (unsigned i = 0; i < sizeof(AFSTAND_PADEN) / sizeof(AFSTAND_PADEN[0]); i++)
    if (p == AFSTAND_PADEN[i]) return true;
  return false;
}
// Eén opdracht uitvoeren: "p=/api/bericht&q=<formulier, url-gecodeerd>&t=<tijd>". We sturen hem als POST naar onze eigen web-server,
// dus alle controles en grenzen van de gewone API gelden ook hier. Dit draait in de feed-taak; de web-server draait in loop().
void voerAfstandUit(const String &msg) {
  String pad = urlVeld(msg, "p");
  if (!afstandPadMag(pad)) return;
  long t = urlVeld(msg, "t").toInt();
  if (tijdGeldig() && t > 0 && labs((long)time(nullptr) - t) > 600) return;  // te oud of van de toekomst
  String q = urlVeld(msg, "q");
  if (q.length() > 2000) { afstandLaatste = 2; return; }  // 5.54: was 700, daardoor kwamen een lange melodie en een back-up op afstand stil niet aan (Seinpost houdt dezelfde grens aan)
  Serial.printf("Afstandsbediening: %s\n", pad.c_str());
  int code = -1;
  for (int poging = 0; poging < 2 && code <= 0; poging++) {
    HTTPClient http;
    http.setTimeout(8000);
    String url = String("http://") + (poging ? WiFi.localIP().toString() : String("127.0.0.1")) + pad;
    if (!http.begin(url)) continue;
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    code = http.POST(q);
    http.end();
  }
  afstandLaatste = (code >= 200 && code < 300) ? 1 : 2;
  if (afstandLaatste == 2) Serial.printf("Afstandsbediening mislukt: HTTP %d\n", code);
}
void pollAfstand() {
  if (!inst.pushAan || strlen(inst.pushTopic) < 16 || strlen(inst.pushTopic) > 40 || WiFi.status() != WL_CONNECTED) return;
  if (!isTijd(millis(), afstandVolgende)) return;
  afstandVolgende = millis() + 15000;
  if (ramVrij() < 44000 || ramBlok() < 17000) return;  // te weinig geheugen voor een beveiligde verbinding: overslaan
  String body;
  {
    WiFiClientSecure veilig;
    veilig.setHandshakeTimeout(15);  // seconden; standaard is dat 120, en zo lang hield een haperende server al ons geheugen vast (5.55)
    veilig.setInsecure();
    HTTPClient http;
    http.setTimeout(8000);
    String since = afstandVorigeId.length() ? afstandVorigeId : (tijdGeldig() ? String((long)time(nullptr)) : String("30s"));
    String url = String("https://ntfy.sh/") + inst.pushTopic + "-bed/json?poll=1&since=" + since;
    dnsVoor(url);
    if (!http.begin(veilig, url)) return;
    int code = http.GET();
    if (code == 200 && http.getSize() < 8000) body = http.getString();
    http.end();
  }
  int n = 0, pos = 0;
  while (pos < (int)body.length() && n < 5) {
    int e = body.indexOf('\n', pos);
    String regel = body.substring(pos, e < 0 ? body.length() : e);
    pos = e < 0 ? body.length() : e + 1;
    if (regel.indexOf("\"event\":\"message\"") < 0) continue;
    String id = ntfyJsonTekst(regel, "id");
    if (id.length()) afstandVorigeId = id;
    voerAfstandUit(ntfyJsonTekst(regel, "message"));
    n++;
  }
}


// ---------- tekenhulpjes voor de extra's
uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return scherm->color565(r, g, b); }

// Graden-teken (3x3 rondje) op hoogte van de bovenkant van de cijfers
void gradenTeken(int16_t x, int16_t y, uint16_t k) {
  scherm->drawPixel(x + 1, y, k); scherm->drawPixel(x, y + 1, k); scherm->drawPixel(x + 2, y + 1, k); scherm->drawPixel(x + 1, y + 2, k);
}
// Weerregel in het midden op hoogte y: plaatje, temperatuur, en regenkans als die 20% of meer is
WeerSnap weerNu() { return {weer.code, (int)lroundf(weer.temp), weer.kans >= 20 ? weer.kans : 0}; }
int16_t weerRegelBreedte(const WeerSnap &w) {
  char tmp[8], regen[16] = "";
  snprintf(tmp, sizeof(tmp), "%d", w.temp);
  if (w.kans) snprintf(regen, sizeof(regen), "REGEN %d%%", w.kans);
  return 9 + 4 + tekstBreedte(tmp, 1) + 1 + 3 + 1 + tekstBreedte("C", 1) + (regen[0] ? 6 + tekstBreedte(regen, 1) : 0);
}
void tekenWeerRegelSnap(const WeerSnap &ws, int16_t y, bool rood) {
  TijdNu t = tijdNu();
  char tmp[8], regen[16] = "";
  int temp = ws.temp;
  snprintf(tmp, sizeof(tmp), "%d", temp);
  if (ws.kans) snprintf(regen, sizeof(regen), "REGEN %d%%", ws.kans);
  int16_t w = 9 + 4 + tekstBreedte(tmp, 1) + 1 + 3 + 1 + tekstBreedte("C", 1) + (regen[0] ? 6 + tekstBreedte(regen, 1) : 0);
  int16_t x = uitlijnX(w, inst.uitlijn[2]);
  int soort = weerSoort(ws.code, zonIsOnder(t));
  for (int r = 0; r < 7; r++)
    for (int c = 0; c < 9; c++) {
      char ch = WEER_ICO[soort][r][c];
      if (ch == '.') continue;
      uint16_t k = rood ? rgb(ch == 'W' ? 90 : 160, 0, 0)
                        : ch == 'Z' ? rgb(255, 200, 0) : ch == 'M' ? rgb(230, 230, 180) : ch == 'D' ? rgb(60, 140, 255)
                        : ch == 'S' ? WIT : rgb(150, 150, 160);
      scherm->drawPixel(x + c, y + r, k);
    }
  x += 13;
  tekst(tmp, x, y, 1, DATUM);
  x += tekstBreedte(tmp, 1) + 1;
  gradenTeken(x, y, DATUM);
  x += 4;
  tekst("C", x, y, 1, DATUM);
  x += tekstBreedte("C", 1);
  if (regen[0]) tekst(regen, x + 6, y, 1, rood ? DATUM : rgb(90, 160, 255));
}

// Het weer op een zelf gekozen plek (5.80): als rij of onder elkaar, een of twee keer zo groot. cx = het midden, y = de bovenkant
void tekenWeerVrij(const Vrij &v, bool rood) {
  WeerSnap ws = weerNu();
  int sz = v.ws;
  char tmp[8], regen[16] = "";
  snprintf(tmp, sizeof(tmp), "%d", ws.temp);
  if (v.wr && ws.kans) snprintf(regen, sizeof(regen), v.wv ? "%d%%" : "REGEN %d%%", ws.kans);
  int icoon = 9 * sz, graden = tekstBreedte(tmp, sz) + 5 * sz + tekstBreedte("C", sz);  // getal, gradenteken en C
  int w, h, rij = icoon + 4 * sz + graden;
  if (v.wv) {
    w = max(icoon, max(graden, (int)tekstBreedte(regen, sz)));
    h = 7 * sz + 2 + 7 * sz + (regen[0] ? 2 + 7 * sz : 0);
  } else {
    // past het niet, dan eerst het woord REGEN weg en daarna de kans
    if (regen[0] && rij + 6 * sz + tekstBreedte(regen, sz) > 128) snprintf(regen, sizeof(regen), "%d%%", ws.kans);
    if (regen[0] && rij + 6 * sz + tekstBreedte(regen, sz) > 128) regen[0] = 0;
    w = rij + (regen[0] ? 6 * sz + tekstBreedte(regen, sz) : 0);
    h = 7 * sz;
  }
  int x = vrijX(v.wx, w), y = vrijY(v.wy, h), xi = v.wv ? x + (w - icoon) / 2 : x;
  int soort = weerSoort(ws.code, zonIsOnder(tijdNu()));
  for (int r = 0; r < 7; r++)
    for (int c = 0; c < 9; c++) {
      char ch = WEER_ICO[soort][r][c];
      if (ch == '.') continue;
      uint16_t k = rood ? rgb(ch == 'W' ? 90 : 160, 0, 0)
                        : ch == 'Z' ? rgb(255, 200, 0) : ch == 'M' ? rgb(230, 230, 180) : ch == 'D' ? rgb(60, 140, 255)
                        : ch == 'S' ? WIT : rgb(150, 150, 160);
      scherm->fillRect(xi + c * sz, y + r * sz, sz, sz, k);
    }
  int xt = v.wv ? x + (w - graden) / 2 : x + icoon + 4 * sz, yt = v.wv ? y + 7 * sz + 2 : y;
  tekst(tmp, xt, yt, sz, DATUM);
  xt += tekstBreedte(tmp, sz) + sz;
  scherm->fillRect(xt + sz, yt, sz, sz, DATUM);
  scherm->fillRect(xt, yt + sz, sz, sz, DATUM);
  scherm->fillRect(xt + 2 * sz, yt + sz, sz, sz, DATUM);
  scherm->fillRect(xt + sz, yt + 2 * sz, sz, sz, DATUM);
  tekst("C", xt + 4 * sz, yt, sz, DATUM);
  if (!regen[0]) return;
  int xr = v.wv ? x + (w - tekstBreedte(regen, sz)) / 2 : x + rij + 6 * sz, yr = v.wv ? yt + 7 * sz + 2 : y;
  tekst(regen, xr, yr, sz, rood ? DATUM : rgb(90, 160, 255));
}

// ---------- opstarten: zelftest van alle leds en kleuren, daarna de ambulance die het scherm op rijdt
void zelftest() {
  // Lage helderheid: een heel wit scherm trekt veel stroom (één 4A-adapter).
  scherm->setBrightness8(20);
  const uint8_t K[5][3] = {{255, 0, 0}, {0, 255, 0}, {0, 0, 255}, {255, 255, 255}, {0, 0, 0}};
  for (int i = 0; i < 4; i++) {
    scherm->fillScreen(rgb(K[i][0], K[i][1], K[i][2]));
    delay(450);
  }
  // elk paneel zijn nummer, met een rand: zo zie je meteen welk paneel niet goed zit
  scherm->fillScreen(ZWART);
  scherm->setBrightness8(inst.helderMelding);
  for (int p = 0; p < 4; p++) {
    int16_t x = (p == 1 || p == 2) ? 64 : 0, y = p >= 2 ? 32 : 0;
    scherm->drawRect(x, y, 64, 32, p == 0 ? ROOD : p == 1 ? GROEN : p == 2 ? rgb(0, 80, 255) : GEEL);
    char n[2] = {(char)('1' + p), 0};
    tekst(n, x + 27, y + 9, 2, WIT);
  }
  delay(1200);
  scherm->fillScreen(ZWART);
}

// Zet een sprite op het scherm, elk punt s x s groot; '.' wordt zwart (zo knippert er niets)
uint16_t voertuigKleur(char t, uint8_t dienst, bool zwaai, uint32_t nu);
void spriteGroot(const char *const *pl, int W, int H, int16_t x0, int16_t y0, uint8_t s, bool zwaai, uint32_t nu, uint8_t dienst = D_AMBU) {
  for (int r = 0; r < H; r++)
    for (int c = 0; c < W; c++) {
      int16_t x = x0 + c * s, y = y0 + r * s;
      if (x + s <= 0 || x >= 128) continue;
      char t = pl[r][c];
      scherm->fillRect(x, y, s, s, t == '.' ? ZWART : voertuigKleur(t, dienst, zwaai, nu));
    }
}
void opstartAnimatie() {
  scherm->setBrightness8(inst.helderMelding);
  scherm->fillScreen(ZWART);
  const int S = 2, W = 34, H = 15;  // onderste twee lege rijen niet nodig
  const int16_t y0 = 4, grond = y0 + 16 * S + 1;
  uint32_t begin = millis();
  int16_t vorigeX = -W * S;
  for (;;) {
    uint32_t t = millis() - begin;
    if (t > 3400) break;
    // inrijden in 2 s, afremmen (kwadratisch), dan stilstaan met zwaailichten
    float f = t >= 2000 ? 1.0f : t / 2000.0f;
    float pos = 1 - (1 - f) * (1 - f);
    int16_t x = (int16_t)(-W * S + pos * (W * S + (128 - W * S) / 2));
    if (x > vorigeX) scherm->fillRect(vorigeX < 0 ? 0 : vorigeX, y0, x - vorigeX, H * S + 6, ZWART);
    vorigeX = x;
    spriteGroot(AMBU_GROOT, W, H, x, y0, S, true, t);
    int wiel = (int)(pos * 60) % 4;  // wielen draaien mee met de afstand en staan stil als hij stilstaat
    for (int n = 0; n < 2; n++)
      spriteGroot(WIEL_GROOT[wiel], 5, 5, x + (n ? 22 : 4) * S, y0 + 12 * S, S, true, t);
    for (int16_t gx = 0; gx < 128; gx++) scherm->drawPixel(gx, grond, rgb(60, 60, 60));
    if (t > 2000) inMidden("P2000 LICHTKRANT", 52, 1, GEEL);
    delay(25);
  }
  scherm->fillScreen(ZWART);
}

// ---------- voertuigen in de lege hoek rechtsonder: brandweer, politie, Lifeliner (zie spr.py)
// Q rood brandweer, A/a rolluik, w wit, b blauw (brandweerstriping), P wit (politie), K donkergrijs
uint16_t voertuigKleur(char t, uint8_t dienst, bool zwaai, uint32_t nu) {
  switch (t) {
    case 'Q': return rgb(194, 14, 26);
    case 'A': return rgb(150, 150, 160);
    case 'a': return rgb(110, 110, 120);
    case 'w': return WIT;
    case 'b': return rgb(0, 75, 143);
    case 'P': return rgb(235, 235, 235);
    case 'K': return rgb(60, 60, 60);
    case 'g': return rgb(205, 235, 0);   // limoengeel van de Lifeliner
    case 'u': return rgb(0, 50, 170);    // politieblauw
    case 'o': return rgb(220, 20, 30);   // rood van de politiestriping (10 dec: rood)
  }
  if (dienst == D_MMT && (t == 'L' || t == 'l'))  // flitsers van de helikopter: wit, om en om
    return ambuFlits(nu, t == 'l') ? WIT : (t == 'L' ? ROOD : rgb(60, 60, 60));
  return ambuKleur(t, zwaai, nu);
}

// Voor de optocht en de helikopter in de effecten (Effecten.h): een punt van het voertuig als 0xRRGGBB
void efVoertuigMaat(int wat, int *breed, int *hoog) { *breed = 34; *hoog = 17; }
bool efVoertuig(int wat, int c, int r, uint32_t ms, uint32_t *rgb) {
  static const uint8_t D[4] = {D_AMBU, D_BRW, D_POL, D_MMT};
  const char *const *pl = wat == 1 ? BRW_GROOT : wat == 2 ? POL_GROOT : wat == 3 ? HELI_GROOT : AMBU_GROOT;
  char t = pl[r][c];
  if (wat == 3) {
    const int8_t *ro = ROTOR_GROOT[(ms / 45) % 4];
    if (r == ro[0] && c >= ro[1] && c <= ro[2]) { *rgb = 0x969696; return true; }
  } else if (r >= 12) {  // de wielen
    for (int n = 0; n < 2; n++) {
      int wc = c - (n ? 22 : 4);
      if (wc >= 0 && wc < 5 && WIEL_GROOT[(ms / 60) % 4][r - 12][wc] != '.') t = WIEL_GROOT[(ms / 60) % 4][r - 12][wc];
    }
  }
  if (t == '.') return false;
  uint16_t k = voertuigKleur(t, D[wat], true, ms);
  *rgb = (uint32_t)((k >> 11) << 3) << 16 | (uint32_t)(((k >> 5) & 63) << 2) << 8 | ((k & 31) << 3);
  return true;
}

// Tekent het vak van x0 t/m 125, y 43 t/m 61. Ruimte minder dan 30 punten: niets.
// dienst: D_AMBU ambulance, D_BRW tankautospuit, D_POL politieauto, D_MMT Lifeliner (helikopter, zweeft:
// geen weg en geen wielen, wel een draaiende rotor).
void tekenVoertuig(uint8_t dienst, int16_t x0, bool zwaai, uint32_t nu) {
  int16_t w = 126 - x0;
  if (w < 30) return;
  ambuX0 = x0;
  bool groot = w >= 44;
  bool heli = dienst == D_MMT;
  int W = groot ? 34 : 22, H = groot ? 17 : 12;
  const char **pl = dienst == D_BRW ? (groot ? BRW_GROOT : BRW_KLEIN)
                  : dienst == D_POL ? (groot ? POL_GROOT : POL_KLEIN)
                  : heli ? (groot ? HELI_GROOT : HELI_KLEIN)
                  : (groot ? AMBU_GROOT : AMBU_KLEIN);
  int16_t vx = 126 - W, vy = 62 - H;  // linksboven van het voertuig (rechts onderin het vak)
  // wielen en weg even snel: de weg schuift 1 punt per 30 ms; een wiel draait dan 45 graden per
  // 60 ms (groot, omtrek 16 punten) of per 35 ms (klein, omtrek 9 punten)
  int wiel = (nu / (groot ? 60 : 35)) % 4;
  uint32_t sch = nu / 40;  // een vast veelvoud van de beeldduur: geen haperen (5.62)
  for (int r = 0; r < 19; r++)
    for (int c = 0; c < w; c++) woordZet16(ambuVak, r * 124 + c, ZWART);
  // weg: streepjes op de grond, schuiven naar links
  uint16_t weg = scherm->color565(80, 80, 80);
  if (!heli)
    for (int16_t x = x0; x <= 125; x++)
      if ((x + sch) % 7 < 3) ambuZet(x, vy + H - 1, weg);
  // luchtlijntjes links van het voertuig, even snel als de weg; kop fel, staart donkerder
  const int rijG[2] = {3, 9}, rijK[2] = {2, 6}, lenG[2] = {5, 3}, lenK[2] = {3, 2};
  const int rijH[2] = {6, 10}, rijHK[2] = {4, 7};
  int16_t eind = vx - 2, D = eind - x0;
  if (heli) eind = vx + (groot ? 9 : 6) - 2, D = eind - x0;  // de staart is smal: lijntjes onder/boven de staart
  if (D > 14) D = 14;
  for (int i = 0; i < 2; i++) {
    int len = groot ? lenG[i] : lenK[i];
    if (D < len) continue;
    int o = (sch + i * 7) % (D + len);
    int rij = heli ? (groot ? rijH[i] : rijHK[i]) : (groot ? rijG[i] : rijK[i]);
    for (int k = 0; k < len; k++) {
      int16_t x = eind - o + k;
      uint8_t g = 200 - 110 * k / (len - 1);
      if (x <= eind && x >= eind - D) ambuZet(x, vy + rij, scherm->color565(g, g, g));
    }
  }
  // carrosserie (staat stil)
  for (int r = 0; r < H; r++)
    for (int c = 0; c < W; c++) {
      char t = pl[r][c];
      if (t != '.') ambuZet(vx + c, vy + r, voertuigKleur(t, dienst, zwaai, nu));
    }
  if (heli) {  // rotor: vier standen, het blad lijkt korter als het naar je toe wijst
    const int8_t *ro = groot ? ROTOR_GROOT[(nu / 45) % 4] : ROTOR_KLEIN[(nu / 45) % 4];
    for (int16_t x = ro[1]; x <= ro[2]; x++) ambuZet(vx + x, vy + ro[0], scherm->color565(150, 150, 150));
  } else {
    // wielen (draaien)
    int n5 = groot ? 5 : 3;
    for (int n = 0; n < 2; n++) {
      int16_t wx = vx + (groot ? (n ? 22 : 4) : (n ? 15 : 3));
      int16_t wy = vy + (groot ? 12 : 9);
      for (int r = 0; r < n5; r++)
        for (int c = 0; c < n5; c++) {
          char t = groot ? WIEL_GROOT[wiel][r][c] : WIEL_KLEIN[wiel][r][c];
          if (t != '.') ambuZet(wx + c, wy + r, ambuKleur(t, zwaai, nu));
        }
    }
  }
  for (int r = 0; r < 19; r++)
    for (int c = 0; c < w; c++) scherm->drawPixel(x0 + c, AMBU_Y0 + r, woordLees16(ambuVak, r * 124 + c));
}

// Wat de skyline en het strand van de dag moeten weten. De maan: een ronde duurt 29,53 dagen, gerekend vanaf de nieuwe maan
// van 6 januari 2000 om 18:14 (UTC).
TaHemel taHemelNu(int minuut) {
  TijdNu td = tijdNu();
  time_t nu = time(nullptr);
  uint8_t maan = nu > 947182440 ? (uint8_t)((uint64_t)((nu - 947182440) % 2551443) * 256 / 2551443) : 128;
  return {minuut, zonOpMin, zonOnderMin, td.ok && td.maand == 2, inst.skylineZwart, maan, (uint8_t)(td.ok ? td.maand : 1), inst.stadAan, 0};
}

// ---------- Lifeliner vliegt over de skyline van Den Bosch (begin van een MMT-melding, sinds 5.71 met skyline en zoeklicht)
const uint32_t HELI_VLUCHT_MS = 4000;
int16_t heliVorigeX = -999;  // -999 = er vliegt niets
void tekenHeliVlucht(uint32_t t, uint32_t nu) {
  static uint32_t vorig = 0;
  if (heliVorigeX != -999 && nu - vorig < 40) return;
  vorig = nu;
  int16_t x = (int16_t)(-36 + (long)164 * t / HELI_VLUCHT_MS), y = 9 + taGolf(nu / 5) / 32;
  heliVorigeX = x;
  TijdNu td = tijdNu();
  TaHemel hemel = taHemelNu(td.ok ? td.uur * 60 + td.min : -1);
  auto zet = [&](int px, int py, int r, int g, int b) {  // elk punt een keer: geen geflikker
    uint32_t k;
    if (px >= x && px < x + 34 && py >= y && py < y + 17 && efVoertuig(3, px - x, py - y, nu, &k)) {
      r = k >> 16; g = (k >> 8) & 255; b = k & 255;
    } else {
      int d = py - (y + 16), mid = px - (x + 19) - d / 3;  // zoeklicht schuin naar beneden
      if (d > 0 && mid <= d / 4 + 1 && mid >= -(d / 4 + 1)) { r += (255 - r) / 4; g += (255 - g) / 4; b += (200 - b) / 5; }
    }
    scherm->drawPixel(px, py, scherm->color565(r, g, b));
  };
  taSkyline(nu, hemel, zet);
}

// ---------- vuurwerk (1 januari 00:00, één minuut; ook in de feestshow)
// Versie 5.46: opnieuw gemaakt (Effecten.h): vuurpijlen met staart, ringen, dubbele ringen, treurwilgen, hartjes en knetter.
// Hier boven in het scherm (34 rijen), de tekst staat eronder.
Effect vuurEff;
const char *vuurRegel1 = nullptr, *vuurRegel2 = nullptr;  // andere tekst onder het vuurwerk (feestshow)

// ---------- effecten en overgangen (versie 5.62): beide gebruiken de kopie van het beeld in Scherm128.h
Effect effEff;
Effect *effNu = &effEff;  // wat er nu over het beeld speelt: een effect, of een horrormoment (5.70)
bool effectAan = false;
int8_t effectSoort = -1;
bool schaduwVers = false;   // het beeld is net alleen in de kopie getekend en moet nog op het scherm
uint32_t overgangStart = 0;  // 0 = geen overgang bezig
uint8_t overgangSoort = 0;
int overgangVer = 0;
#define OVERGANG_MS 450
#define ROL_MS 1200   // de draaiende rol bij een melding (5.77)
bool yukiWandelt = false;  // Yuki loopt over het beeld (Yuki.h); zij staat in dezelfde laag als de effecten
bool yukiDroog = false;    // zolang ze met haar paraplu loopt, tekent het weer zelf geen regen
void laagOpruimen() { if (!effectAan && !vuurEff.actief() && !overgangStart && !yukiWandelt) scherm->stopSchaduw(); }
void stopOvergang() {
  if (!overgangStart) return;
  overgangStart = 0;
  scherm->rolKlaar();
  scherm->houdVast(false);
  laagOpruimen();
}
// Er komt iets over het beeld heen: maak de kopie en laat het beeld daar een keer helemaal in tekenen.
bool laagKlaarzetten() {
  if (scherm->schaduw()) return true;
  if (!scherm->startSchaduw()) return false;
  scherm->houdVast(true);
  schaduwVers = true;
  schermOpnieuw = true;
  return true;
}
void stopVuurwerk() {
  if (!vuurEff.actief()) return;
  vuurEff.eind();
  laagOpruimen();
}
void tekenVuurwerk(uint32_t nu, bool alles) {
  const int VH = vuurRegel2 ? 34 : 28;  // nieuwjaar: tekst links, Yuki rechts (5.81)
  if (!vuurEff.actief()) {
    if (!vuurEff.begin(EF_VUURWERK, 255, 0, VH)) return;
    alles = true;
  }
  if (!scherm->schaduw() && scherm->startSchaduw()) alles = true;
  if (alles) {
    scherm->fillScreen(ZWART);
    TijdNu t = tijdNu();
    char j[24];
    if (t.ok) snprintf(j, sizeof(j), "%d", t.jaar + (t.maand == 12)); else j[0] = 0;  // in december: het jaar dat komt (5.81)
     // klok nog niet gezet: liever geen jaar dan een verkeerd jaar (5.56.1)
    if (vuurRegel1) kopie(j, vuurRegel1, sizeof(j));
    if (vuurRegel2) {  // feestshow
      inMidden(j, 37, tekstBreedte(j, 2) <= 124 ? 2 : 1, GEEL);
      inMidden(vuurRegel2, 55, 1, WIT);
    } else {
      tekst(j, (68 - tekstBreedte(j, 2)) / 2, 29, 2, GEEL);
      tekst("GELUKKIG", (68 - tekstBreedte("GELUKKIG", 1)) / 2, 45, 1, WIT);
      tekst("NIEUWJAAR", (68 - tekstBreedte("NIEUWJAAR", 1)) / 2, 55, 1, WIT);
    }
  }
  if (!vuurRegel2) yukiFeest(68, nu, alles);
}

void stopEffect() {
  effNu->eind();
  effNu = &effEff;
  effectAan = false;
  effectSoort = -1;
  laagOpruimen();
}
// Speelt over wat er staat heen, "keer" maal achter elkaar, en is daarna vanzelf weg.
bool startEffect(uint8_t soort, uint8_t emo, uint8_t keer = 1, uint8_t richting = 0, uint8_t snelheid = 2) {
  if (soort >= EF_AANTAL) return false;
  yukiStop();  // een effect gaat voor: ze delen de laag boven het beeld
  effNu->eind();
  effNu = &effEff;
  effEff.richting = richting;
  effEff.snelheid = snelheid;
  effectAan = ramVrij() >= 22000 && effEff.begin(soort, emo, keer ? keer : 1) && laagKlaarzetten();
  effectSoort = effectAan ? soort : -1;
  if (!effectAan) { effEff.eind(); laagOpruimen(); }
  return effectAan;
}
// Elke ronde, nadat het beeld zelf is getekend
void laagStap(uint32_t nu) {
  if (schaduwVers) {  // de kopie is net gevuld: het beeld in een keer op het scherm
    schaduwVers = false;
    scherm->houdVast(false);
    scherm->toonAlles();
  }
  if (overgangStart) {
    float e = verstreken(nu, overgangStart) / (float)(overgangSoort == 5 ? ROL_MS : OVERGANG_MS);
    if (e > 1) e = 1;
    if (overgangSoort != 5) e = e * e * (3 - 2 * e);
    overgangVer = scherm->overgang(overgangSoort, e, overgangVer);
    if (e >= 1) stopOvergang();
    return;
  }
  if (vuurEff.actief()) vuurEff.stap(scherm, nu);
  if (effectAan && !effNu->stap(scherm, nu)) stopEffect();
}

// ---------- feestshow (versie 5.1, knop in de app): optocht van ambulance, brandweer en politie,
// de Lifeliner vliegt over, daarna vuurwerk met een felicitatie. 30 seconden.
bool showAan = false;
uint32_t showStart = 0;
int showFase = -1;
const uint32_t SHOW_AUTO_MS = 3000, SHOW_TOTAAL_MS = 30000;
void tekenVuurwerk(uint32_t nu, bool alles);
void tekenOptocht(uint8_t d, uint32_t tt, bool alles, uint32_t nu) {
  const int S = 2, W = 34, H = 15;
  const int16_t y0 = 4, grond = y0 + 16 * S + 1;
  static int16_t vorigeX = -W * S;
  if (alles) {
    scherm->fillScreen(ZWART);
    for (int16_t gx = 0; gx < 128; gx++) scherm->drawPixel(gx, grond, rgb(60, 60, 60));
    inMidden("FEEST!", 46, 2, GEEL);
    vorigeX = -W * S;
  }
  int16_t x = (int16_t)(-W * S + (long)(128 + W * S) * tt / SHOW_AUTO_MS);
  if (x > vorigeX) {
    int16_t a = vorigeX < 0 ? 0 : vorigeX;
    if (x > a) scherm->fillRect(a, y0, x - a, H * S + 6, ZWART);
  }
  vorigeX = x;
  const char *const *pl = d == D_BRW ? BRW_GROOT : d == D_POL ? POL_GROOT : AMBU_GROOT;
  spriteGroot(pl, W, H, x, y0, S, true, nu, d);
  int wiel = (x / 2 + 64) % 4;
  for (int n = 0; n < 2; n++) spriteGroot(WIEL_GROOT[wiel], 5, 5, x + (n ? 22 : 4) * S, y0 + 12 * S, S, true, nu);
}
void tekenShow(uint32_t nu, bool alles) {
  uint32_t t = millis() - showStart;
  int fase = t < 3 * SHOW_AUTO_MS ? t / SHOW_AUTO_MS : t < 3 * SHOW_AUTO_MS + HELI_VLUCHT_MS ? 3 : 4;
  if (fase != showFase) {
    showFase = fase;
    alles = true;
    if (fase == 3) heliVorigeX = -999;
    if (fase == 4) {
      static char naam[24];
      kopie(naam, nJarig && jarigen[0].n[0] ? jarigen[0].n : "FEEST", sizeof(naam));
      TijdNu td = tijdNu();
      for (int i = 0; i < nJarig; i++)
        if (td.ok && jarigOp(jarigen[i], td.dag, td.maand, td.jaar) && jarigen[i].n[0]) kopie(naam, jarigen[i].n, sizeof(naam));
      vuurRegel1 = naam;
      vuurRegel2 = "HIEP HIEP HOERA!";
      stopVuurwerk();
    }
  }
  const uint8_t volg[3] = {D_AMBU, D_BRW, D_POL};
  if (fase < 3) tekenOptocht(volg[fase], t % SHOW_AUTO_MS, alles, nu);
  else if (fase == 3) tekenHeliVlucht(t - 3 * SHOW_AUTO_MS, nu);
  else tekenVuurwerk(nu, alles);
}
void startShow() {
  stopVuurwerk();
  showAan = true;
  showStart = millis();
  showFase = -1;
  feestTot = millis() + SHOW_TOTAAL_MS;
  schermOpnieuw = true;
  if (inst.geluid && !isNacht()) { speler.volume(inst.volume); speler.speel(HAPPY_BIRTHDAY); }
}

int16_t tekstBreedte(const char *s, uint8_t sz) {
  int l = strlen(s);
  return l ? l * 6 * sz - sz : 0;
}

void tekst(const char *s, int16_t x, int16_t y, uint8_t sz, uint16_t kleur) {
  scherm->setTextSize(sz);
  scherm->setTextColor(kleur);
  scherm->setCursor(x, y);
  scherm->print(s);
}

// Tekst in een vak van breedte wA: staat stil als hij past, schuift anders.
// alleenSchuivend = true: stilstaande tekst niet opnieuw tekenen (die staat er al).
uint32_t schuifMs() { static const uint8_t MS[5] = {80, 60, 40, 30, 20}; return MS[inst.schuifStand - 1]; }
bool schuif(const char *s, int16_t x0, int16_t wA, int16_t y, uint8_t sz, uint16_t kleur, uint32_t nu, bool alleenSchuivend) {
  int16_t w = tekstBreedte(s, sz);
  if (w <= wA) {
    if (!alleenSchuivend) tekst(s, x0, y, sz, kleur);
    return false;
  }
  int16_t o = (nu / schuifMs()) % (w + wA + 16);
  scherm->fillRect(x0, y, wA, 7 * sz, ZWART);
  scherm->klem(x0, y, x0 + wA - 1, y + 7 * sz - 1);
  tekst(s, x0 + wA - o, y, sz, kleur);
  scherm->geenKlem();
  return true;
}

// Woorden verdelen over regels van max 20 tekens.
int verdeel(const char *s, char regels[][21], int maxRegels, bool &tePassen) {
  int n = 0;
  char cur[21] = "";
  tePassen = true;
  char buf[160];
  kopie(buf, s, sizeof(buf));
  for (char *w = strtok(buf, " "); w; w = strtok(nullptr, " ")) {
    if (strlen(w) > 20) tePassen = false;
    if (strlen(cur) + (cur[0] ? 1 : 0) + strlen(w) <= 20) {
      if (cur[0]) strcat(cur, " ");
      strncat(cur, w, 20 - strlen(cur));
    } else {
      if (n < maxRegels) kopie(regels[n], cur, 21);
      n++;
      kopie(cur, w, sizeof(cur));
    }
  }
  if (cur[0]) { if (n < maxRegels) kopie(regels[n], cur, 21); n++; }
  return n;
}

// Omschrijving: twee vaste regels (y=44 en y=53). Past het niet, dan blijft
// regel 1 staan en schuift de rest over regel 2.
char rest[160];
// Geeft terug vanaf welke x beide regels leeg zijn (-1 = er schuift iets).
// *eindRegel2 = vanaf welke x regel 2 leeg is (2 als regel 2 helemaal leeg is).
int16_t tekenOmschrijving(const char *s, uint32_t nu, bool alleenSchuivend, int16_t *eindRegel2) {
  char r[8][21];
  r[0][0] = r[1][0] = 0;  // bij een lege omschrijving vult verdeel() niets in
  bool past;
  int n = verdeel(s, r, 8, past);
  if (n <= 2 && past) {
    if (!alleenSchuivend) for (int i = 0; i < n; i++) tekst(r[i], 2, 44 + i * 9, 1, WIT);
    int16_t e1 = 2 + tekstBreedte(r[0], 1), e2 = n == 2 ? 2 + tekstBreedte(r[1], 1) : 2;
    if (n == 0) e1 = 2;
    *eindRegel2 = e2;
    return e1 > e2 ? e1 : e2;
  }
  if (!alleenSchuivend) tekst(r[0], 2, 44, 1, WIT);
  // rest = alles na de eerste regel
  const char *p = s + strlen(r[0]);
  while (*p == ' ') p++;
  kopie(rest, p, sizeof(rest));
  schuif(rest, 2, 124, 53, 1, WIT, nu, alleenSchuivend);
  *eindRegel2 = -1;
  return -1;
}

// Radar (5.19, Lifeliner): draaiende lijn, de stip is de richting vanaf huis
void tekenRadar(int16_t cx, int16_t cy, int16_t r, float graden, uint16_t k, uint32_t nu) {
  scherm->fillRect(cx - r - 1, cy - r - 1, 2 * r + 3, 2 * r + 3, ZWART);
  uint16_t dim = scherm->color565(0, 70, 0);
  scherm->drawCircle(cx, cy, r, dim);
  scherm->drawCircle(cx, cy, r / 2, dim);
  scherm->drawFastHLine(cx - r, cy, 2 * r + 1, dim);
  scherm->drawFastVLine(cx, cy - r, 2 * r + 1, dim);
  float hoek = (nu % 2400) / 2400.0f * 6.2832f;
  scherm->drawLine(cx, cy, cx + (int)lroundf(sinf(hoek) * r), cy - (int)lroundf(cosf(hoek) * r), scherm->color565(0, 230, 0));
  float bl = graden * 0.0174533f;
  int16_t bx = cx + (int)lroundf(sinf(bl) * r * 0.7f), by = cy - (int)lroundf(cosf(bl) * r * 0.7f);
  float verschil = fabsf(fmodf(hoek - bl + 9.4248f, 6.2832f) - 3.1416f);  // dicht bij de lijn: stip fel
  scherm->fillRect(bx - 1, by - 1, 3, 3, verschil > 2.4f ? k : scherm->color565(150, 60, 0));
}

void tekenMelding(uint32_t nu, bool alles) {
  const Melding &m = huidig;
  uint16_t k = KLEUR[m.dienst];
  // Kleine extra's (5.19): wachtrij, minuten geleden, aantal eenheden, afstand en richting vanaf huis
  char rechts[14] = "";
  {
    uint32_t sinds = (millis() - (m.binnen ? m.binnen : huidigStart)) / 60000;
    char leeftijd[8] = "";
    if (sinds >= 1) snprintf(leeftijd, sizeof(leeftijd), sinds >= 60 ? "%luU" : "%luM", (unsigned long)(sinds >= 60 ? sinds / 60 : sinds));
    snprintf(rechts, sizeof(rechts), "%s%s%s", nWacht ? "+" : "", nWacht ? String(nWacht).c_str() : "", leeftijd[0] ? (nWacht ? " " : "") : "");
    strlcat(rechts, leeftijd, sizeof(rechts));
    static char vorigeRechts[14] = "";
    if (strcmp(rechts, vorigeRechts)) { kopie(vorigeRechts, rechts, sizeof(vorigeRechts)); if (!alles) schermOpnieuw = true; }
  }
  int eh = telEenheden(m.eenheden);
  float afstKm = 0, afstGr = 0;
  bool metAfstand = m.dienst != D_AMBU && plaatsAfstand(m.plaats, afstKm, afstGr);  // 5.56: gewone ambulance toont geen afstand meer, MMT, brandweer en politie wel
  bool groot = m.grip > 0 || eh >= 4;
  // Lifeliner: eerst vliegt de helikopter over het scherm, daarna de melding
  if (inst.heli && m.dienst == D_MMT && millis() - huidigStart < HELI_VLUCHT_MS) {
    if (alles) heliVorigeX = -999;
    tekenHeliVlucht(millis() - huidigStart, nu);
    return;
  }
  if (heliVorigeX != -999) { heliVorigeX = -999; alles = true; }
  // Opschaling (5.20): een update met een hogere GRIP-stand krijgt 6 seconden een eigen scherm
  {
    static bool vorigeOpsch = false;
    bool opsch = m.update && m.grip > 0 && millis() - huidigStart < 6000;
    if (opsch != vorigeOpsch) { vorigeOpsch = opsch; alles = true; }
    if (opsch) {
      scherm->fillScreen(((nu / 400) % 2 == 0) ? ROOD : ZWART);
      inMidden("OPSCHALING", 6, 2, WIT);
      char g[16];
      if (m.grip >= 5) kopie(g, "GRIP", sizeof(g)); else snprintf(g, sizeof(g), "GRIP %d", m.grip);
      inMidden(g, 24, 3, WIT);
      char pl[22];
      kopie(pl, m.plaats, sizeof(pl));
      inMidden(pl, 52, 1, WIT);
      return;
    }
  }
  // Aanrijtijd (5.30): vaste plek rechts op de eenhedenrij, zodat de eenheden niet meer hoeven te schuiven.
  // De afstand (KM + richting) staat vast in de bovenbalk tussen de tijd en de wachtrij; om de 4 seconden wisselt hij met "VAN <plaats van de post>".
  // Staat striping aan, dan is daar geen plek en komt de afstand achter de aanrijtijd op de eenhedenrij (5.31).
  char etaTxt[24] = "", afstTxt[12] = "", vanTxt[24] = "", vanuit[16] = "";
  {
    int schat, echt;
    if (aanrijSchatting(m.plaats, m.dienst, schat, echt, vanuit)) snprintf(etaTxt, sizeof(etaTxt), "ETA: ~%d MIN", schat);
    if (metAfstand) snprintf(afstTxt, sizeof(afstTxt), "%d KM %s", (int)lroundf(afstKm), RICHTING8[((int)((afstGr + 22.5f) / 45.0f)) % 8]);
    if (vanuit[0]) snprintf(vanTxt, sizeof(vanTxt), "VAN %s", vanuit);
    if (inst.striping && afstTxt[0]) {  // 5.34: de afstand erachter alleen als het geheel niet breder wordt dan 66 punten (de eenheden houden ruimte)
      char samen[40];
      snprintf(samen, sizeof(samen), "%s%s%s", etaTxt, etaTxt[0] ? " " : "", afstTxt);
      if (tekstBreedte(samen, 1) <= 66) kopie(etaTxt, samen, sizeof(etaTxt));
    }
  }
  int16_t etaW = etaTxt[0] ? tekstBreedte(etaTxt, 1) : 0;
  int16_t ehBreed = etaW ? 124 - etaW - 4 : 124;
  // de overgang naar een nieuwe melding zit in laagStap() (5.62); A0 en een UPDATE verschijnen meteen
  int phaseVan = (vanTxt[0] && afstTxt[0] && !inst.striping) ? (int)((nu / 4000) % 2) : 0;
  {
    static int vorigeFase = 0;
    if (phaseVan != vorigeFase) { vorigeFase = phaseVan; if (!alles) schermOpnieuw = true; }
  }
  if (alles) {
    scherm->fillScreen(ZWART);
    char kop[24];
    snprintf(kop, sizeof(kop), "%s %s", DIENST_KORT[m.dienst], m.tijd);
    tekst(kop, 2, 2, 1, k);
    // prio rechtsboven in de dienstkleur; bij VWS staat "VWS" ervoor (10 dec): "VWS A2"
    char pr[12];
    snprintf(pr, sizeof(pr), "%s%s%s", m.vws ? "VWS" : "", m.vws && m.prio[0] ? " " : "", m.prio);
    int16_t xPrio = 124 - tekstBreedte(pr, 1);
    if (pr[0]) {  // 5.30: prio als gevuld plaatje in de dienstkleur met zwarte letters, valt meteen op
      scherm->fillRect(xPrio - 2, 1, tekstBreedte(pr, 1) + 4, 9, k);
      tekst(pr, xPrio, 2, 1, ZWART);
    }
    int16_t xRechts = xPrio;
    if (rechts[0]) { xRechts = xPrio - 6 - tekstBreedte(rechts, 1); tekst(rechts, xRechts, 2, 1, GRIJS); }
    scherm->drawFastHLine(2, 11, 124, k);
    scherm->drawFastHLine(2, 41, 124, k);
    if (afstTxt[0] && !inst.striping) {
      const char *bt = phaseVan ? vanTxt : afstTxt;
      int16_t xa = xRechts - 5 - tekstBreedte(bt, 1);
      if (xa >= 2 + tekstBreedte(kop, 1) + 6) tekst(bt, xa, 2, 1, GRIJS);
    }
    // Striping (10 dec): alleen in de bovenbalk, altijd op dezelfde plek en even breed,
    // tussen "AMBU 14:35" (eindigt op x 60) en de prio (begint op x 115). Bij VWS is de prio breder:
    // dan begint de striping op dezelfde plek maar stopt hij 3 punten voor "VWS".
    if (inst.striping) {
      int16_t w = STRIP_W;
      if (pr[0] && STRIP_X + w > xRechts - 3) w = xRechts - 3 - STRIP_X;
      if (w < 0) w = 0;
      tekenStriping(m.dienst, STRIP_X, 2, w, 7);
    }
  }
  static char ehTekst[150];
  if (m.eenheden[0]) {
    kopie(ehTekst, m.eenheden, sizeof(ehTekst));
    if (eh >= 2 && tekstBreedte(ehTekst, 1) > ehBreed) {  // te lang: liever het overzicht "3 TS, 2 HV" dan schuiven
      char tl[24];
      maakTeller(m, tl, sizeof(tl));
      if (tl[0] && tekstBreedte(tl, 1) <= ehBreed) kopie(ehTekst, tl, sizeof(ehTekst));
    }
  } else kopie(ehTekst, "EENHEID ONBEKEND", sizeof(ehTekst));
  schuif(ehTekst, 2, ehBreed, 14, 1, m.eenheden[0] ? WIT : GRIJS, nu, !alles);
  if (etaTxt[0] && alles) {  // aanrijtijd (ETA) in grijs
    scherm->fillRect(126 - etaW, 14, etaW + 1, 8, ZWART);
    tekst(etaTxt, 126 - etaW, 14, 1, GRIJS);
  }
  schuif(m.plaats, 2, 124, 24, 2, WIT, nu, !alles);  // plaats altijd grootte 2
  int16_t eind2;
  // UPDATE (zelfde incident, hogere prio of opgeschaald) staat vooraan in de omschrijving
  static char oms[180];
  snprintf(oms, sizeof(oms), "%s%s", m.update ? "UPDATE: " : "", m.omschrijving);
  // buitenbrand: de wind erbij (5.19)
  if (m.dienst == D_BRW && weer.geldig && weer.bft >= 0 && verstreken(millis(), weer.wanneer) < 3UL * 3600 * 1000 &&
      (strstr(m.omschrijving, "BUITEN") || strstr(m.omschrijving, "NATUUR") || strstr(m.omschrijving, "BERM") || strstr(m.omschrijving, "HEIDE") ||
       strstr(m.omschrijving, "BOS") || strstr(m.omschrijving, "GRAS"))) {
    char w[40];
    snprintf(w, sizeof(w), "  WIND UIT %s %d BFT", RICHTING8[((weer.windGr + 22) / 45) % 8], weer.bft);
    strlcat(oms, w, sizeof(oms));
  }
  int16_t vrij = tekenOmschrijving(oms, nu, !alles, &eind2);
  // Ruimte rechtsonder (naast/onder de omschrijving, minstens 30 punten): voertuig van de dienst, elke beurt
  // opnieuw. Ambulance (instelling "am"), brandweer en politie ("vt"), Lifeliner-helikopter ("hk").
  bool magVoertuig = (m.dienst == D_AMBU && inst.ambuRijdt) || ((m.dienst == D_BRW || m.dienst == D_POL) && inst.voertuigen) ||
                     (m.dienst == D_MMT && inst.heli);
  bool ambu = magVoertuig && vrij >= 0 && 126 - (vrij + 3) >= 30;
  bool zwaai = m.crit || !strcmp(m.prio, "A0") || !strcmp(m.prio, "A1") || !strcmp(m.prio, "P1") || m.dienst == D_MMT ||
              m.dienst == D_POL || m.grip;  // politie: altijd zwaailichten (de feed geeft bij politie bijna nooit een prioriteit)
  if (m.vws) zwaai = false;  // voorwaardenscheppend: geen spoed naar een patiënt
  if (ambu && m.dienst == D_MMT && inst.radar && metAfstand && 126 - (vrij + 3) >= 26) tekenRadar(112, 52, 10, afstGr, k, nu);
  else if (ambu) tekenVoertuig(m.dienst, vrij + 3, zwaai, nu);
  // grote melding (GRIP of 4 eenheden of meer): rood/blauw knipperende rand, de eerste 30 seconden (5.19)
  static bool randStond = false;
  bool randNu = groot && !m.crit && millis() - huidigStart < 30000;
  if (randNu) {
    uint16_t c = ((nu / 300) % 2 == 0) ? ROOD : scherm->color565(0, 60, 255);
    scherm->drawRect(0, 0, 128, 64, c);
    scherm->drawRect(1, 1, 126, 62, c);
  } else if (randStond && !alles) schermOpnieuw = true;  // de rand is klaar: alles één keer opnieuw, dan staat er niets meer van (5.54)
  randStond = randNu;
  // A0/reanimatie: knipperende rode rand
  if (m.crit) {
    uint16_t c = ((nu / 350) % 2 == 0) ? ROOD : ZWART;
    scherm->drawRect(0, 0, 128, 64, c);
    scherm->drawRect(1, 1, 126, 62, c);
  }
}

const char *DAGEN[7] = {"ZO", "MA", "DI", "WO", "DO", "VR", "ZA"};
const char *MAANDEN[12] = {"JAN", "FEB", "MRT", "APR", "MEI", "JUN", "JUL", "AUG", "SEP", "OKT", "NOV", "DEC"};

// Weer in de smalle kolom naast de klok: plaatje, temperatuur en eventueel de regenkans onder elkaar (5.75). x0 = linkerkant.
void tekenWeerNaast(int16_t x0, int16_t yKlok, bool rood) {
  WeerSnap ws = weerNu();
  char tmp[8], regen[8] = "";
  snprintf(tmp, sizeof(tmp), "%d", ws.temp);
  if (ws.kans) snprintf(regen, sizeof(regen), "%d%%", ws.kans);
  int16_t y = yKlok + 10 - (regen[0] ? 12 : 8);
  if (y < 0) y = 0;
  int soort = weerSoort(ws.code, zonIsOnder(tijdNu()));
  for (int r = 0; r < 7; r++)
    for (int c = 0; c < 9; c++) {
      char ch = WEER_ICO[soort][r][c];
      if (ch == '.') continue;
      uint16_t k = rood ? rgb(ch == 'W' ? 90 : 160, 0, 0)
                        : ch == 'Z' ? rgb(255, 200, 0) : ch == 'M' ? rgb(230, 230, 180) : ch == 'D' ? rgb(60, 140, 255)
                        : ch == 'S' ? WIT : rgb(150, 150, 160);
      scherm->drawPixel(x0 + 15 + c, y + r, k);
    }
  int16_t w = tekstBreedte(tmp, 1) + 1 + 3 + 1 + tekstBreedte("C", 1), x = x0 + (39 - w) / 2;
  y += 9;
  tekst(tmp, x, y, 1, DATUM);
  x += tekstBreedte(tmp, 1) + 1;
  gradenTeken(x, y, DATUM);
  tekst("C", x + 4, y, 1, DATUM);
  if (regen[0]) tekst(regen, x0 + (39 - tekstBreedte(regen, 1)) / 2, y + 9, 1, rood ? DATUM : rgb(90, 160, 255));
}
int16_t klokX = 0;  // 5.75: waar de tijd nu begint (links, midden, rechts of naast het weer)
void inMidden(const char *s, int16_t y, uint8_t sz, uint16_t kleur) {
  tekst(s, (128 - tekstBreedte(s, sz)) / 2, y, sz, kleur);
}

// Rust: klok, datum, (weer) en onderaan om de 6 seconden iets anders: meldingen vandaag, de jaarteller,
// het record en op je verjaardag een felicitatie. GEEN VERBINDING blijft altijd staan.
// 's Nachts (als dat aan staat): alles in gedimd rood.
bool nachtRoodNu() { return inst.nachtRood && isNacht(); }
#define RUST_WISSEL_MS (inst.wisselSec * 1000UL)
int verdeel(const char *s, char regels[][21], int maxRegels, bool &tePassen);
int rustRegels(char regels[][24], bool *regenboog) {
  int n = 0;
  if (inst.seizoen) {  // feestdagen in de wisselregel
    TijdNu t = tijdNu();
    const char *f = nullptr;
    if (t.ok && t.maand == 12 && t.dag >= 24 && t.dag <= 26) f = "FIJNE KERSTDAGEN";
    else if (t.ok && t.maand == 12 && t.dag == 31) f = "FIJNE JAARWISSELING";
    if (f) { kopie(regels[n], f, 24); regenboog[n++] = true; }
  }
  for (int i = 0; i < NOOD_MAX; i++)  // een lopende noodmelding blijft in de wisselregel staan (5.20)
    if (nood[i].aan) {
      kopie(regels[n], nood[i].soort == N_AMBER ? "AMBER ALERT ACTIEF" : nood[i].soort == N_VERMIST ? "VERMIST KIND ACTIEF" : "NL-ALERT ACTIEF", 24);
      regenboog[n++] = true;
      break;  // één regel is genoeg
    }
  {  // wie vandaag jarig is (hooguit drie)
    TijdNu t = tijdNu();
    for (int i = 0, k = 0; inst.vjAan && t.ok && i < nJarig && k < 3; i++) {
      if (!jarigOp(jarigen[i], t.dag, t.maand, t.jaar)) continue;
      snprintf(regels[n], 24, "%s IS JARIG!", jarigen[i].n[0] ? jarigen[i].n : "IEMAND");
      if (tekstBreedte(regels[n], 1) > 124) kopie(regels[n], "HIEP HIEP HOERA!", 24);
      regenboog[n++] = true;
      k++;
    }
  }
  if (updSoort && updUitslag[0] && (updSoort == 1 || millis() - updUitslagMs < (updSoort == 3 ? 86400000UL : 3600000UL))) {  // uitslag van de update (5.23)
    snprintf(regels[n], 24, updSoort == 3 ? "TERUG NAAR B%d" : updSoort == 2 ? "UPDATE B%d OK" : "B%d PROEFTIJD", (int)BOUW);
    regenboog[n++] = updSoort == 2;
  }
  snprintf(regels[n], 24, tellerVandaag == 1 ? "%d MELDING VANDAAG" : "%d MELDINGEN VANDAAG", tellerVandaag);
  regenboog[n++] = false;
  if (recordVandaag()) { kopie(regels[n], "RECORDDAG DEZE MAAND", 24); regenboog[n++] = true; }  // 5.19
  {  // aftelklok (5.19): dagen tot de eerstvolgende verjaardag en tot kerst
    TijdNu t = tijdNu();
    int eerst = -1, dgn = 61;
    for (int i = 0; t.ok && inst.vjAan && i < nJarig; i++) {
      int v = dagenTotDatum(jarigen[i].d, jarigen[i].m, t.dag, t.maand, t.jaar);
      if (v > 0 && v < dgn) { dgn = v; eerst = i; }
    }
    if (eerst >= 0) {
      const char *naam = jarigen[eerst].n[0] ? jarigen[eerst].n : "JARIG";
      snprintf(regels[n], 24, "%s OVER %d %s", naam, dgn, dgn == 1 ? "DAG" : "DAGEN");
      if (tekstBreedte(regels[n], 1) > 124) snprintf(regels[n], 24, "%s OVER %dD", naam, dgn);
      if (tekstBreedte(regels[n], 1) > 124) snprintf(regels[n], 24, "JARIG OVER %dD", dgn);
      regenboog[n++] = false;
    }
    if (t.ok && inst.seizoen && t.maand == 12 && t.dag < 24) {
      snprintf(regels[n], 24, "NOG %d DAGEN TOT KERST", 25 - t.dag);
      if (tekstBreedte(regels[n], 1) > 126) snprintf(regels[n], 24, "KERST OVER %d DAGEN", 25 - t.dag);  // 10 dagen of meer paste niet (5.54)
      regenboog[n++] = false;
    }
  }
  if (reaRegel(regels[n], 24)) regenboog[n++] = false;  // dagen zonder reanimatie (5.52)
  {  // eigen regels (5.62); een lange regel wordt over twee beurten verdeeld
    TijdNu t = tijdNu();
    for (int i = 0; i < 3; i++) {
      if (!inst.regel[i][0]) continue;
      char vol[48], deel[2][21];
      vulDagen(inst.regel[i], vol, sizeof(vol), t.dag, t.maand, t.ok ? t.jaar : 0);
      bool past;
      int d = verdeel(vol, deel, 2, past);
      for (int k = 0; k < d && k < 2; k++) { kopie(regels[n], deel[k], 24); regenboog[n++] = false; }
    }
  }
  if (inst.jaarAan && jaarT.jaar) {
    snprintf(regels[n], 24, "%d: %u MMT %u A1", jaarT.jaar, jaarT.mmt, jaarT.a1);
    if (tekstBreedte(regels[n], 1) > 124) snprintf(regels[n], 24, "%u MMT %u A1", jaarT.mmt, jaarT.a1);
    regenboog[n++] = false;
    if (jaarT.recA1 || jaarT.recMmt) {
      snprintf(regels[n], 24, "RECORD: %u A1 %u MMT", jaarT.recA1, jaarT.recMmt);
      regenboog[n++] = false;
    }
  }
  return n;
}
// ---------- achtergrond van het rustscherm (versie 5.2): volgt het weer, anders leeg
// Alles valt achter de tekst langs (niet over de cijfers heen). Zie WeerAnim.h.
WeerAnim anim;
ThemaAnim themaAnim;  // een levende achtergrond komt in plaats van het weer (5.64)
uint8_t weerTestSoort = 0, weerTestSterkte = 2;  // test vanuit de app: 1 minuut een bepaalde soort
uint32_t weerTestTot = 0;
bool rustVrij(int16_t x, int16_t y) { return !scherm->tekstPunt(x, y); }  // achtergrond: overal behalve op de letters zelf
bool weerLigt(int x, int y) { return anim.bezet(x, y); }  // daar staat regen, sneeuw of een wolk voor de levende achtergrond
bool themaVrij(int16_t x, int16_t y) { return !scherm->tekstPunt(x, y) && !anim.bezet(x, y); }
void weerStap(uint32_t nu, bool opnieuw) {  // het weer of de levende achtergrond een stapje verder
  bool laag = themaAnim.soort;  // het weer valt dan over de levende achtergrond heen (5.75)
  scherm->achtergrond(true, false, laag);
  anim.stap(scherm, rustVrij, nu, opnieuw);
  scherm->achtergrond(false);
  themaAnim.herstel(scherm, nu, false, weerLigt);  // wat het weer achterliet
  scherm->achtergrond(true);
  themaAnim.stap(scherm, themaVrij, nu);
  scherm->achtergrond(false);
}
// Welke achtergrond nu? sterkte 1-3 (motregen of plensbui, een paar vlokken of veel).
uint8_t animSoortNu(uint8_t &sterkte, bool &nacht) {
  sterkte = 2;
  nacht = false;
  if (nachtRoodNu() || yukiDroog) return WA_GEEN;
  if (weerTestTot) {
    if ((int32_t)(millis() - weerTestTot) < 0) { sterkte = weerTestSterkte; nacht = weerTestSoort == WA_STERREN; return weerTestSoort; }
    weerTestTot = 0;
  }
  if (inst.weerAnim && weer.geldig && verstreken(millis(), weer.wanneer) < 2UL * 3600 * 1000) {
    nacht = zonIsOnder(tijdNu());  // zelfde als het weerplaatje
    uint8_t s;
    weerAnimVan(weer.code, nacht, s, sterkte);
    return s;
  }
  return WA_GEEN;  // 5.56: nooit meer sneeuw door het seizoen, alleen als het volgens het weer echt sneeuwt
}
void sneeuwGrond() {  // laagje sneeuw op de onderste rijen
  uint16_t k = rgb(170, 170, 190);
  for (int16_t x = 0; x < 128; x++) {
    scherm->drawPixel(x, 63, k);
    if (x % 9 < 4 || x % 13 < 2) scherm->drawPixel(x, 62, k);
  }
}

// ---------- tijd tekenen met het thema (effect) en de cijferstijl (versie 5.2)
uint16_t mengKleur(const uint8_t *a, const uint8_t *b, int i, int n) {
  if (n <= 0) return rgb(a[0], a[1], a[2]);
  return rgb(a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n, a[2] + (b[2] - a[2]) * i / n);
}
uint16_t tintKleur(int h) {  // 0 = rood ... 300 = paars
  h = ((h % 360) + 360) % 360;
  int x = 255 * (60 - abs(h % 120 - 60)) / 60;
  if (h < 60) return rgb(255, x, 0);
  if (h < 120) return rgb(x, 255, 0);
  if (h < 180) return rgb(0, 255, x);
  if (h < 240) return rgb(0, x, 255);
  if (h < 300) return rgb(x, 0, 255);
  return rgb(255, 0, x);
}
// ---------- Rollende letters (versie 5.4)
// Verandert de tijd, de datum of de regel onderaan, dan rollen de oude letters omhoog het scherm uit en komen de
// nieuwe van onderen binnen (zoals een rolcijfer), in plaats van hard te wisselen. Bij de tijd rollen alleen de
// tekens die veranderen. Duurt ROL_MS; daarna staat alles stil, zoals altijd.
#define ROL_MS 450
RolItem rolTijd, rolDatum, rolOnder;
bool rolReset = true;          // true: het rustscherm komt net terug, niet rollen maar meteen tonen
bool rolActief = false;        // er rolt nu iets: loop() tekent dan elke ronde opnieuw
int16_t rolBY0 = 64, rolBY1 = -1;  // de rijen waar iets rolt (voor het tekenen per strook)
bool rolBandAan = false;       // deze ronde alleen de strook met rollende letters opnieuw tekenen
void rolBand(int16_t y0, int16_t y1) { if (y0 < rolBY0) rolBY0 = y0; if (y1 > rolBY1) rolBY1 = y1; }
int16_t rolAf = 0;             // hoeveel pixels de tijd nu is opgerold (0 = klaar)
const char *rolOudTijd = nullptr;
// Vergelijkt met wat er stond; geeft true zolang er gerold wordt. off = 0..8*sz pixels.
bool rolStap(RolItem &r, const char *nieuw, uint8_t sz, int16_t &off) {
  uint32_t nu = millis();
  if (rolReset) { kopie(r.huidig, nieuw, sizeof(r.huidig)); r.oud[0] = 0; r.start = 0; }
  else if (strcmp(r.huidig, nieuw)) {
    kopie(r.oud, r.huidig, sizeof(r.oud));
    kopie(r.huidig, nieuw, sizeof(r.huidig));
    r.start = nu ? nu : 1;
  }
  off = 0;
  if (!r.oud[0] || !r.start || nu - r.start >= ROL_MS) { r.oud[0] = 0; return false; }
  float p = (nu - r.start) / (float)ROL_MS;
  p = p * p * (3 - 2 * p);  // zacht op gang en zacht tot stilstand
  off = (int16_t)(p * 8 * sz + 0.5f);
  if (off < 1) off = 1;
  if (off > 8 * sz) off = 8 * sz;
  return true;
}
// Een regel (datum, onderste regel) in het midden; rolt van oud naar nieuw. regenboog: letter voor letter gekleurd.
void rolRegel(RolItem &r, const char *nieuw, int16_t y, uint16_t kleur, bool regenboog, uint8_t sz = 1, int cx = -1) {
  int16_t off;
  bool rolt = rolStap(r, nieuw, sz, off);
  auto teken = [&](const char *s, int16_t yy) {
    int16_t x = cx >= 0 ? vrijX(cx, tekstBreedte(s, sz)) : uitlijnX(tekstBreedte(s, 1), &r == &rolDatum ? inst.uitlijn[1] : inst.uitlijn[3]);
    if (!regenboog) { tekst(s, x, yy, sz, kleur); return; }
    for (int c = 0; s[c]; c++) {
      char t[2] = {s[c], 0};
      tekst(t, x + c * 6, yy, 1, regenboogKleur(c, 0));
    }
  };
  if (!rolt) { teken(nieuw, y); return; }
  scherm->rolKlem(0, y, 127, y + 7 * sz - 1);
  teken(r.oud, y - off);
  teken(nieuw, y + 8 * sz - off);
  scherm->geenRolKlem();
  rolActief = true;
  rolBand(y, y + 8 * sz - 1);
}

// Weerregel (5.23): verandert de temperatuur, het weertype of de regenkans, dan rolt de hele regel omhoog en komt de nieuwe van onderen.
WeerSnap weerHuidig = {-1, 0, 0}, weerOud = {-1, 0, 0};
uint32_t weerRolStart = 0;
void rolWeerRegel(int16_t y, bool rood) {
  WeerSnap nieuw = weerNu();
  uint32_t nu = millis();
  if (rolReset || weerHuidig.code < 0) { weerHuidig = nieuw; weerRolStart = 0; }
  else if (memcmp(&weerHuidig, &nieuw, sizeof(WeerSnap))) {
    weerOud = weerHuidig;
    weerHuidig = nieuw;
    weerRolStart = nu ? nu : 1;
  }
  if (!weerRolStart || nu - weerRolStart >= ROL_MS) { weerRolStart = 0; tekenWeerRegelSnap(weerHuidig, y, rood); return; }
  float p = (nu - weerRolStart) / (float)ROL_MS;
  p = p * p * (3 - 2 * p);
  int16_t off = (int16_t)(p * 8 + 0.5f);
  if (off < 1) off = 1;
  scherm->rolKlem(0, y, 127, y + 6);
  tekenWeerRegelSnap(weerOud, y - off, rood);
  tekenWeerRegelSnap(weerHuidig, y + 8 - off, rood);
  scherm->geenRolKlem();
  rolActief = true;
  rolBand(y, y + 7);
}

// Digitale cijfers: zeven streepjes in hetzelfde vak als een gewoon cijfer (5x7 keer de grootte).
const uint8_t SEGMENTEN[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};  // a=1 b=2 c=4 d=8 e=16 f=32 g=64
void segmentCijfer(char c, int16_t x, int16_t y, uint8_t sz, uint16_t k) {
  uint8_t m = c == '-' ? 0x40 : (c >= '0' && c <= '9') ? SEGMENTEN[c - '0'] : 0;
  if (!m) { scherm->drawChar(x, y, c, k, k, sz); return; }  // dubbele punt en de rest: gewoon
  int16_t T = sz, W = 5 * sz, H = 7 * sz, ym = (H - T) / 2;
  if (m & 1) scherm->fillRect(x + T, y, W - 2 * T, T, k);
  if (m & 2) scherm->fillRect(x + W - T, y + T, T, ym - T, k);
  if (m & 4) scherm->fillRect(x + W - T, y + ym + T, T, H - 2 * T - ym, k);
  if (m & 8) scherm->fillRect(x + T, y + H - T, W - 2 * T, T, k);
  if (m & 16) scherm->fillRect(x, y + ym + T, T, H - 2 * T - ym, k);
  if (m & 32) scherm->fillRect(x, y + T, T, ym - T, k);
  if (m & 64) scherm->fillRect(x + T, y + ym, W - 2 * T, T, k);
}
void tijdTeken(char c, int16_t x, int16_t y, uint8_t sz, uint16_t k) {
  if (inst.klokStijl == 1) segmentCijfer(c, x, y, sz, k);
  else scherm->drawChar(x, y, c, k, k, sz);
}
bool dpUit = false;
int16_t klokY = 0, klokH = 0;  // waar de tijd nu staat
void tijdTekens(const char *s, int16_t x, int16_t y, uint8_t sz, uint16_t k, int alleen) {  // alleen = -1: alle tekens
  bool rolt = rolAf > 0 && rolOudTijd && strlen(rolOudTijd) == strlen(s);
  for (int i = 0; s[i]; i++, x += 6 * sz) {
    if (alleen >= 0 && i != alleen) continue;
    if (s[i] == ':' && dpUit) continue;  // knipperende dubbele punt (5.62)
    if (rolt && rolOudTijd[i] != s[i]) {  // dit teken rolt: het oude omhoog uit beeld, het nieuwe van onderen erin
      scherm->rolKlem(x, y, x + 5 * sz, y + 7 * sz - 1);
      tijdTeken(rolOudTijd[i], x, y - rolAf, sz, k);
      tijdTeken(s[i], x, y + 8 * sz - rolAf, sz, k);
      scherm->geenRolKlem();
    } else tijdTeken(s[i], x, y, sz, k);
  }
}
void tekenTijd(const char *s, int16_t y, uint8_t sz, const ThemaDef &t) {
  int16_t w = tekstBreedte(s, sz), x = klokX;
  if (t.effect == 1) {  // verloop van boven naar onder: per rij van het lettertype een eigen kleur
    for (int r = 0; r < 7; r++) {
      scherm->klem(0, y + r * sz, 127, y + r * sz + sz - 1);
      tijdTekens(s, x, y, sz, mengKleur(t.t1, t.t2, r, 6), -1);
    }
  } else if (t.effect == 2 || t.effect == 3) {  // verloop of regenboog van links naar rechts
    int n = (w + sz - 1) / sz;
    for (int c = 0; c < n; c++) {
      scherm->klem(x + c * sz, 0, x + c * sz + sz - 1, 63);
      tijdTekens(s, x, y, sz, t.effect == 2 ? mengKleur(t.t1, t.t2, c, n - 1) : tintKleur(c * 300 / (n > 1 ? n - 1 : 1)), -1);
    }
  } else if (t.effect == 4) {  // cijfers om en om in kleur 1 en 2; de dubbele punt in de datumkleur
    int nr = 0;
    for (int i = 0; s[i]; i++) {
      bool cijfer = s[i] >= '0' && s[i] <= '9';
      uint16_t k = !cijfer ? rgb(t.dat[0], t.dat[1], t.dat[2]) : (nr++ % 2) ? rgb(t.t2[0], t.t2[1], t.t2[2]) : rgb(t.t1[0], t.t1[1], t.t1[2]);
      tijdTekens(s, x, y, sz, k, i);
    }
  } else tijdTekens(s, x, y, sz, rgb(t.t1[0], t.t1[1], t.t1[2]), -1);
  scherm->geenKlem();
}

// ---------- versiering bij een thema (versie 5.6): plaatjes links en rechts van de klok of een gekleurde rand
// Het plaatje wordt eerst getekend, de tekst komt erover. De vakken worden doorgegeven, zodat regen en sneeuw
// er niet overheen vallen. De plaatjes passen naast de gewone klok; bij grote cijfers vallen ze weg (de rand blijft).
// Letters in de plaatjes: R rood, G groen, Y geel, B bruin, O oranje, K zwart, W wit, S grijs, H hart-roze,
// P = de kleur die bij het tekenen wordt meegegeven.
uint16_t decoKleur(char c, uint16_t hoofd) {
  switch (c) {
    case 'R': return rgb(225, 30, 40);
    case 'G': return rgb(30, 170, 60);
    case 'Y': return rgb(255, 210, 0);
    case 'B': return rgb(130, 75, 30);
    case 'O': return rgb(255, 120, 0);
    case 'K': return rgb(8, 8, 8);  // net niet zwart, anders schijnt de achtergrond erdoor
    case 'W': return rgb(255, 255, 255);
    case 'S': return rgb(160, 160, 170);
    case 'H': return rgb(255, 40, 110);
    default: return hoofd;
  }
}
void decoPlaatje(const char *const *rij, int h, int w, int16_t x, int16_t y, uint16_t hoofd) {
  for (int r = 0; r < h; r++)
    for (int c = 0; c < w; c++)
      if (rij[r][c] != '.') scherm->drawPixel(x + c, y + r, decoKleur(rij[r][c], hoofd));
}
const char *const DECO_BOOM[17] = {".......Y.......", "......YYY......", ".......G.......", "......GGG......", ".....GGRGG.....", "....GGGGGGG....",
                                   "......GGG......", ".....GGGGG.....", "....GGYGGGG....", "...GGGGGGGGG...", ".....GGGGG.....", "....GGGGGRG....",
                                   "...GGGGGGGGG...", "..GGGGYGGGGGG..", ".GGGGGGGGGGGGG.", "......BBB......", "......BBB......"};
const char *const DECO_POMPOEN[11] = {"......G......", ".....GG......", "...OOOOOOO...", ".OOOOOOOOOOO.", "OOOKOOOOOKOOO", "OOKKKOOOKKKOO",
                                      "OOOOOOKOOOOOO", "OOKOKOKOKOKOO", "OOOKKKKKKKOOO", ".OOOOOOOOOOO.", "...OOOOOOO..."};
const char *const DECO_HART[9] = {".HHH...HHH.", "HHHHH.HHHHH", "HHHHHHHHHHH", "HHHHHHHHHHH", ".HHHHHHHHH.", "..HHHHHHH..", "...HHHHH...", "....HHH....",
                                  ".....H....."};
const char *const DECO_GLINSTER[5] = {"...W...", "...Y...", "WYYYYYW", "...Y...", "...W..."};
const char *const DECO_BALLON[14] = {"..PPPPP..", ".PPWPPPP.", "PPWPPPPPP", "PPPPPPPPP", "PPPPPPPPP", "PPPPPPPPP", ".PPPPPPP.", "..PPPPP..",
                                     "...PPP...", "....P....", "....S....", "...S.....", "....S....", "...S....."};
const char *const DECO_TULP[12] = {"R.RRR.R", "RRRRRRR", "RRRRRRR", ".RRRRR.", "...G...", "...G...", ".G.G...", ".GGG.G.", "...GGG.", "...G...",
                                   "...G...", "...G..."};
// rand van 2 pixels rondom het scherm in herhalende kleuren, stukjes van 4 pixels
void decoRand(const uint16_t *kleuren, int n, int16_t dik) {
  for (int16_t x = 0; x < 128; x++)
    for (int16_t d = 0; d < dik; d++) {
      scherm->drawPixel(x, d, kleuren[(x / 4) % n]);
      scherm->drawPixel(127 - x, 63 - d, kleuren[(x / 4) % n]);
    }
  for (int16_t y = 0; y < 64; y++)
    for (int16_t d = 0; d < dik; d++) {
      scherm->drawPixel(127 - d, y, kleuren[(y / 4 + 32) % n]);
      scherm->drawPixel(d, 63 - y, kleuren[(y / 4 + 32) % n]);
    }
}
// yMidden = de hoogte midden in de tijd; dik = dikte van de rand
void tekenDeco(uint8_t deco, bool groot, int16_t yMidden, int16_t dik) {
  switch (deco) {
    case 2: {  // carnaval: rood, wit en geel
      const uint16_t k[3] = {rgb(255, 30, 30), rgb(255, 255, 255), rgb(255, 210, 0)};
      decoRand(k, 3, dik);
      return;
    }
    case 6: {  // rood, wit en blauw
      const uint16_t k[3] = {rgb(230, 30, 40), rgb(255, 255, 255), rgb(40, 90, 230)};
      decoRand(k, 3, dik);
      return;
    }
  }
  if (groot) return;  // de plaatjes passen niet naast grote cijfers
  switch (deco) {
    case 1: decoPlaatje(DECO_BOOM, 17, 15, 2, yMidden - 8, 0); decoPlaatje(DECO_BOOM, 17, 15, 111, yMidden - 8, 0); break;
    case 3: decoPlaatje(DECO_POMPOEN, 11, 13, 3, yMidden - 5, 0); decoPlaatje(DECO_POMPOEN, 11, 13, 112, yMidden - 5, 0); break;
    case 4: decoPlaatje(DECO_HART, 9, 11, 4, yMidden - 4, 0); decoPlaatje(DECO_HART, 9, 11, 113, yMidden - 4, 0); break;
    case 5:
      decoPlaatje(DECO_GLINSTER, 5, 7, 4, yMidden - 9, 0);
      decoPlaatje(DECO_GLINSTER, 5, 7, 11, yMidden + 3, 0);
      decoPlaatje(DECO_GLINSTER, 5, 7, 116, yMidden - 7, 0);
      decoPlaatje(DECO_GLINSTER, 5, 7, 108, yMidden + 4, 0);
      break;
    case 7: decoPlaatje(DECO_BALLON, 14, 9, 5, yMidden - 9, rgb(255, 60, 160)); decoPlaatje(DECO_BALLON, 14, 9, 114, yMidden - 9, rgb(60, 200, 255)); break;
    case 8: decoPlaatje(DECO_TULP, 12, 7, 6, yMidden - 6, 0); decoPlaatje(DECO_TULP, 12, 7, 115, yMidden - 6, 0); break;
  }
}

// Aftellen naar nieuwjaar (5.81), in plaats van de onderste regel. Alleen loop() gebruikt dit.
char aftelTekst[24];
int16_t onderY = 52;  // waar de onderste regel nu staat
int aftelNu() {
  TijdNu t = tijdNu();
  return t.ok ? aftelNieuwjaar(t.jaar, t.maand, t.dag, t.uur, t.min, t.sec, aftelTekst, sizeof(aftelTekst)) : 0;
}
int aftelTien() {
  if (aftelNu() != 2) return 0;
  TijdNu t = tijdNu();
  int nog = 60 - t.sec;
  return nog >= 1 && nog <= 10 ? nog : 0;
}
// De laatste 10 seconden: het getal zo groot als het past, met Yuki en haar feesthoedje ernaast.
void tekenTien(int n, uint32_t nu, bool alles) {
  static int vorig = 0;
  if (alles) { stopEffect(); stopVuurwerk(); scherm->fillScreen(ZWART); vorig = 0; }
  if (n != vorig) {
    vorig = n;
    char s[4];
    snprintf(s, sizeof(s), "%d", n);
    uint8_t sz = n >= 10 ? 6 : 9;  // "10" is 66 punten breed, een cijfer 45 bij 63
    scherm->fillRect(0, 0, 68, 64, ZWART);
    tekst(s, (68 - (tekstBreedte(s, sz) - sz)) / 2, (64 - 7 * sz) / 2, sz, n <= 3 ? ROOD : GEEL);
  }
  yukiFeest(68, nu, alles);
}
// Alleen de tekens die veranderen rollen, zoals bij de klok.
void aftelRegel(int16_t y, uint16_t kleur) {
  int16_t off;
  bool rolt = rolStap(rolOnder, aftelTekst, 1, off) && strlen(rolOnder.oud) == strlen(aftelTekst);
  int16_t x = uitlijnX(tekstBreedte(aftelTekst, 1), inst.uitlijn[3]);
  for (int i = 0; aftelTekst[i]; i++, x += 6) {
    if (rolt && rolOnder.oud[i] != aftelTekst[i]) {
      scherm->rolKlem(x, y, x + 4, y + 6);
      scherm->drawChar(x, y - off, rolOnder.oud[i], kleur, kleur, 1);
      scherm->drawChar(x, y + 8 - off, aftelTekst[i], kleur, kleur, 1);
      scherm->geenRolKlem();
    } else scherm->drawChar(x, y, aftelTekst[i], kleur, kleur, 1);
  }
  if (rolt) { rolActief = true; rolBand(y, y + 7); }
}

// (5.19-5.23) Elke minuut 20 s de laatste 5 meldingen; sinds 5.24 uit.
int rustFase() {  // 5.62: alleen als je het zelf aanzet (od), standaard staat het uit (5.24)
  if (!inst.overzichtSec || !logN || aftelNu()) return 0;
  return (millis() / 1000) % (inst.klokSec + inst.overzichtSec) >= inst.klokSec;
}
void tekenLaatste() {
  OvRij rij[5];
  LogRegel kop[5];  // de rijen wijzen hiernaar; op de stapel, zodat het alleen geheugen kost zolang dit scherm tekent (5.74)
  int n = 0;
  for (int i = 1; i <= logN && n < 5; i++) {
    LogRegel &lr = kop[n];
    lr = logboek.lees((logPos - i + MAX_LOG) % MAX_LOG);
    if (!strncmp(lr.omschrijving, "UPDATE", 6)) continue;  // een update van hetzelfde incident telt niet apart
    rij[n++] = {lr.dienst, lr.prio, lr.tijd, lr.plaats};
  }
  tekenOverzicht(scherm, rij, n, nachtRoodNu());
}

void tekenRust() {
  if (rustFase() == 1) { rolActief = false; rolBY0 = 64; rolBY1 = -1; tekenLaatste(); scherm->geefBuf(); return; }
  bool strook = rolBandAan && rolBY1 >= rolBY0;
  int16_t bandY0 = rolBY0, bandY1 = rolBY1;
  rolBY0 = 64;
  rolBY1 = -1;
  if (strook) {
    scherm->geenKlem();
    scherm->geenRolKlem();
    strook = scherm->startBuf(bandY0 > 0 ? bandY0 - 1 : 0, bandY1 < 63 ? bandY1 + 1 : 63);
  }
  scherm->voorgrond(true, themaAnim.soort);
  if (!strook) scherm->fillScreen(ZWART);
  char buf[24];
  bool rood = nachtRoodNu();
  ThemaDef th = themaNu;  // 's nachts rood, anders het gekozen thema
  if (rood) {
    const ThemaDef vast = {{200, 0, 0}, {200, 0, 0}, {110, 0, 0}, 0, 0};
    th = vast;
  } else klokTint(th);  // speelt er muziek, dan in de kleur van de hoes (5.61)
  uint16_t kKlok = rgb(th.t1[0], th.t1[1], th.t1[2]);
  uint16_t kDatum = rgb(th.dat[0], th.dat[1], th.dat[2]);
  uint16_t oudDatum = DATUM;
  DATUM = kDatum;  // tekenWeerRegel gebruikt DATUM
  bool metWeer = inst.weerAan && weer.geldig && verstreken(millis(), weer.wanneer) < 2UL * 3600 * 1000;
  bool g = inst.klokGroot;
  Vrij v = vrijLees(inst.vrij);
  int aftel = aftelNu();
  bool blok = mzToon && !geenVerbindingScherm() && !aftel;  // Spotify onder de klok (5.57): de klok staat dan net zo hoog als met weer
  if (blok) v.aan = 0;  // bij het Spotify-blok onder de klok ligt de indeling vast
  if (v.aan) g = v.ks == 4;
  scherm->dimAchter(inst.achterDim);
  // de gewone volgorde zonder weer: precies de indeling van eerst
  uint32_t wisselNr = millis() / RUST_WISSEL_MS;
  int naast = metWeer && !g && !v.aan ? inst.weerPlek : 0;  // bij grote cijfers is er geen plek naast de klok
  bool weerRij = metWeer && !naast;
  // bij het Spotify-blok ligt de indeling vast; anders kiest u hem zelf (5.75)
  Plek pl = indeling(blok ? INDELING_GEWOON : inst.volgorde, g, inst.datumStijl != 2, weerRij, metWeer || blok);
  int16_t yTijd = pl.yK, yDatum = pl.yD, yOnder = pl.yR;
  klokX = naast == 2 ? 1 : naast == 1 ? 40 : uitlijnX(tekstBreedte("00:00", g ? 4 : 3), inst.uitlijn[0]);
  uint8_t szT = v.aan ? v.ks : g ? 4 : 3, szD = v.aan ? v.ds : 1;
  if (v.aan) {
    yTijd = vrijY(v.ky, 7 * szT); yDatum = vrijY(v.dy, 7 * szD); yOnder = v.ry;
    klokX = vrijX(v.kx, tekstBreedte("00:00", szT));
  }
  if (!rood) tekenDeco(th.deco, g, yTijd + (szT * 7) / 2, (g && (metWeer || blok)) ? 1 : 2);
  TijdNu t = tijdNu();
  rolActief = false;
  const char *tijdNieuw = "--:--";
  if (t.ok) {
    snprintf(buf, sizeof(buf), "%02d:%02d", t.uur, t.min);
    tijdNieuw = buf;
  }
  char tijdKopie[8];
  kopie(tijdKopie, tijdNieuw, sizeof(tijdKopie));
  int16_t offT;
  bool roltT = rolStap(rolTijd, tijdKopie, szT, offT) && strlen(rolTijd.oud) == strlen(tijdKopie);
  rolAf = roltT ? offT : 0;
  rolOudTijd = roltT ? rolTijd.oud : nullptr;
  if (roltT) { rolActief = true; rolBand(yTijd, yTijd + 7 * szT); }
  klokY = yTijd;
  klokH = 7 * szT;
  tekenTijd(tijdKopie, yTijd, szT, th);
  rolAf = 0;
  rolOudTijd = nullptr;
  bool datumStaat = false;
  if (blok && weerRij && (wisselNr & 1)) rolWeerRegel(yDatum, rood);  // het weer wisselt dan af met de datum
  else if (t.ok && inst.datumStijl != 2) {
    if (inst.datumStijl == 1) snprintf(buf, sizeof(buf), "%d %s", t.dag, MAANDEN[t.maand - 1]);
    else snprintf(buf, sizeof(buf), "%s %d %s %d", DAGEN[t.wdag], t.dag, MAANDEN[t.maand - 1], t.jaar);
    if (tekstBreedte(buf, szD) > 128) snprintf(buf, sizeof(buf), "%d %s", t.dag, MAANDEN[t.maand - 1]);  // groot past alleen kort
    rolRegel(rolDatum, buf, yDatum, kDatum, false, szD, v.aan ? v.dx : -1);
    datumStaat = true;
  } else rolDatum.huidig[0] = rolDatum.oud[0] = 0;
  klokOnthoud(tijdKopie, yTijd, szT, datumStaat ? buf : "", yDatum, szD, datumStaat && v.aan ? vrijX(v.dx, tekstBreedte(buf, szD)) : -1);
  if (v.aan && metWeer) tekenWeerVrij(v, rood);
  else if (weerRij && !blok) rolWeerRegel(pl.yW, rood);
  if (naast) tekenWeerNaast(naast == 2 ? 89 : 0, yTijd, rood);
  // groen bolletje rechtsboven: het is rustig (al een uur geen melding, en de lichtkrant draait al een uur)  (5.19)
  if (!rood && !geenVerbindingScherm() && millis() > 3600000UL && (!laatsteMeldingMs || millis() - laatsteMeldingMs > 3600000UL)) {
    // rechtsboven, tenzij daar de tijd of het weer staat
    scherm->fillRect(naast == 2 || (!naast && yTijd < 5 && klokX + tekstBreedte("00:00", szT) > 122) ? 1 : 123, 1, 3, 3, rgb(0, 110, 0));
  }
  uint16_t kDring = 0;
  bool dringend = false;
  mzStaat = false;
  onderY = yOnder;
  if (aftel == 2 || (aftel && !geenVerbindingScherm())) aftelRegel(yOnder, aftel == 2 && !rood ? rgb(255, 210, 0) : kDatum);
  else if (geenVerbindingScherm()) rolRegel(rolOnder, geenWifiScherm() ? "GEEN WIFI" : "GEEN VERBINDING", yOnder, rood ? kDatum : ROOD, false);
  else if (blok) {  // het nummer dat op Spotify speelt; iets dringends komt af en toe op de regel van de artiest
    rolOnder.huidig[0] = rolOnder.oud[0] = 0;
    char dr[24];
    bool d = dringendeRegel(wisselNr, dr, sizeof(dr), kDring, dringend);
    muziekRustRegel(g ? 41 : 40, kDatum, rood, d ? dr : nullptr, rood ? kDatum : kDring, strook);
  } else if (nieuwsLoopt()) {  // er loopt een nieuwskop langs (5.61)
    rolOnder.huidig[0] = rolOnder.oud[0] = 0;
    nieuwsRegel(yOnder, kDatum, !rood && (th.deco == 2 || th.deco == 6) ? 3 : 0, strook);
  } else if (char dr[24]; dringendeRegel(wisselNr, dr, sizeof(dr), kDring, dringend)) {  // bui op komst of weercode (5.52)
    rolRegel(rolOnder, dr, yOnder, rood ? kDatum : kDring, false);
  } else if (!inst.regelAan) {
    rolOnder.huidig[0] = rolOnder.oud[0] = 0;
  } else {
    char regels[24][24];
    bool rb[24];
    int n = rustRegels(regels, rb);
    // elke derde beurt is van de dringende regel: die beurt niet meetellen, anders komen bij 3, 6 of 9 regels steeds dezelfde aan bod (5.54)
    if (dringend) wisselNr = wisselNr - wisselNr / 3 - 1;
    int i = wisselNr % n;
    rolRegel(rolOnder, regels[i], yOnder, kDatum, rb[i] && !rood);
  }
  rolReset = false;
  uint8_t st;
  bool nacht;
  if (!themaAnim.soort && animSoortNu(st, nacht) == WA_SNEEUW) sneeuwGrond();  // niet over een levende achtergrond (5.64)
  (void)kKlok;
  DATUM = oudDatum;
  scherm->eindBuf();  // strook in één keer op het scherm
  scherm->voorgrond(false);
}

// ===================================================================== eigen bericht tekenen

// Zelfde opmaak als het voorbeeld in de telefoon-app: zo groot mogelijk (3 of 2), woorden heel
// laten, in het midden. Past het niet: korte tekst (tot 60 tekens) groot laten schuiven, lange
// tekst klein (grootte 1) als dat past, anders ook schuiven.
Opmaak opm;
char berichtEenRegel[104];
bool opmaakLaag = false;  // onderaan 9 rijen vrij laten voor het aftellen (gasttekst, 5.82)

// Versie 5.2: in pixels gerekend, want een emoji is 8 breed en een letter 6. Zonder emoji precies als eerst.
void maakOpmaak(const char *t, Opmaak &o) {
  const uint8_t maten[3] = {3, 2, 1};
  for (uint8_t mi = 0; mi < 3; mi++) {
    uint8_t sz = maten[mi];
    if (sz == 1 && strlen(t) <= 60) break;  // korte tekst niet klein maken, maar groot laten schuiven
    int max = ((opmaakLaag ? 46 : 64) + sz) / (8 * sz);
    int n = 0;
    bool past = true;
    const char *p = t;
    while (past) {
      // één stuk tot de volgende Enter
      const char *eind = strchr(p, '\n');
      if (!eind) eind = p + strlen(p);
      char cur[22] = "";
      const char *w = p;
      while (w < eind && past) {
        while (w < eind && *w == ' ') w++;
        if (w >= eind) break;
        const char *we = w;
        while (we < eind && *we != ' ') we++;
        int wl = we - w, cl = strlen(cur);
        if (berichtBreedte(w, sz, wl) > 128 || wl > 21) { past = false; break; }
        char probeer[44];
        memcpy(probeer, cur, cl);
        probeer[cl] = ' ';
        memcpy(probeer + cl + 1, w, wl);
        probeer[cl + 1 + wl] = 0;
        if (!cl) { memcpy(cur, w, wl); cur[wl] = 0; }
        else if (cl + 1 + wl <= 21 && berichtBreedte(probeer, sz) <= 128) strcpy(cur, probeer);
        else {
          if (n >= max) { past = false; break; }
          strcpy(o.r[n++], cur);
          memcpy(cur, w, wl);
          cur[wl] = 0;
        }
        w = we;
      }
      if (!past) break;
      if (n >= max) { past = false; break; }
      strcpy(o.r[n++], cur);
      if (!*eind) break;
      p = eind + 1;
    }
    while (n > 0 && !o.r[n - 1][0]) n--;  // lege regels aan het eind weg
    if (past && n > 0 && n <= max) {
      o.sz = sz;
      o.n = n;
      o.schuif = false;
      return;
    }
  }
  o.sz = 2;
  o.n = 1;
  o.schuif = true;
  // Enters worden spaties
  int j = 0;
  for (const char *p = t; *p && j < (int)sizeof(berichtEenRegel) - 1; p++) {
    if (*p == '\n') { if (j && berichtEenRegel[j - 1] != ' ') berichtEenRegel[j++] = ' '; }
    else berichtEenRegel[j++] = *p;
  }
  berichtEenRegel[j] = 0;
}

uint16_t regenboogKleur(int i, uint32_t nu) {
  int h = (i * 25 + nu / 10) % 360;
  int x = 255 * (60 - abs(h % 120 - 60)) / 60;  // stijgend/dalend deel
  uint8_t r, g, b;
  if (h < 60) { r = 255; g = x; b = 0; }
  else if (h < 120) { r = x; g = 255; b = 0; }
  else if (h < 180) { r = 0; g = 255; b = x; }
  else if (h < 240) { r = 0; g = x; b = 255; }
  else if (h < 300) { r = x; g = 0; b = 255; }
  else { r = 255; g = 0; b = x; }
  return scherm->color565(r, g, b);
}

// Eén teken van een bericht: een letter in de kleur van het bericht, of een emoji in zijn eigen kleuren.
void berichtTeken(unsigned char c, int16_t x, int16_t y, uint8_t sz, uint16_t k) {
  if (isEmoji(c)) tekenEmoji(scherm, c, x, y, sz);
  else scherm->drawChar(x, y, c, k, k, sz);  // zelfde kleur als achtergrond = doorzichtig
}
// Tekst teken voor teken (voor regenboog). eerste = nummer van het eerste teken (voor de kleur).
void tekstBericht(const char *s, int16_t x, int16_t y, uint8_t sz, int eerste, uint32_t nu) {
  for (int i = 0; s[i]; i++) {
    uint16_t k = bericht.regenboog ? regenboogKleur(eerste + i, nu) : bericht.k565;
    berichtTeken((unsigned char)s[i], x, y, sz, k);
    x += tekenStap((unsigned char)s[i]) * sz;
  }
}

uint32_t vorigeRegenboog = 0;
#include "Stijlen.h"  // versie 5.68: typemachine, golven, branden, uit pixels
void tekenBericht(uint32_t nu, bool alles) {
  if (alles) {
    scherm->fillScreen(ZWART);
    opmaakLaag = gastTekstBezig() && aftelNu() == 1;
    maakOpmaak(bericht.tekst, opm);
    opmaakLaag = false;
  }
  if (bericht.stijl) { tekenStijl(nu, alles); return; }
  uint8_t sz = opm.sz;
  if (opm.schuif) {
    int16_t w = berichtBreedte(berichtEenRegel, sz);
    int16_t o = (nu / (schuifMs() * 3 / 4)) % (w + 128 + 16);
    scherm->fillRect(0, 25, 128, 7 * sz, ZWART);
    scherm->klem(0, 25, 127, 25 + 7 * sz - 1);
    // alleen de tekens die (deels) in beeld zijn
    int16_t x = 128 - o;
    for (int i = 0; berichtEenRegel[i]; i++) {
      unsigned char c = berichtEenRegel[i];
      int16_t stap = tekenStap(c) * sz;
      if (x > 127) break;
      if (x + stap >= 0) berichtTeken(c, x, 25, sz, bericht.regenboog ? regenboogKleur(i, nu) : bericht.k565);
      x += stap;
    }
    scherm->geenKlem();
    return;
  }
  // stilstaande tekst: één keer tekenen; regenboog elke 80 ms opnieuw kleuren
  if (!alles && !(bericht.regenboog && nu - vorigeRegenboog >= 80)) return;
  vorigeRegenboog = nu;
  int16_t h = opm.n * 8 * sz - sz, y0 = (64 - h) / 2;
  int idx = 0;
  for (int i = 0; i < opm.n; i++) {
    int16_t w = berichtBreedte(opm.r[i], sz);
    tekstBericht(opm.r[i], (128 - w) / 2, y0 + i * 8 * sz, sz, idx, nu);
    idx += strlen(opm.r[i]);
  }
}

// ---------- Noodmelding op het scherm (versie 5.20)
void tekenNood(uint32_t nu, bool alles) {
  if (noodToon < 0) return;
  NoodActief &n = nood[noodToon];
  bool fl = (nu / 450) % 2;
  const char *kop = n.soort == N_AMBER ? "! AMBER ALERT !" : n.soort == N_VERMIST ? "! VERMIST KIND !" : n.soort == N_NLALERT ? "NL-ALERT" : "BURGERNET";
  uint8_t sz = tekstBreedte(kop, 2) <= 124 ? 2 : 1;
  int16_t balk = sz == 2 ? 16 : 14, y0 = balk + 2;
  int rijen = (64 - y0) / 8 - (n.titel[0] ? 1 : 0);
  if (rijen < 1) rijen = 1;
  int paginas = (noodNReg + rijen - 1) / rijen;
  if (paginas < 1) paginas = 1;
  int pag = (verstreken(nu, noodToonStart) / 6000) % paginas;
  static bool vorigeFl = false;
  static int vorigePag = -1;
  if (!alles && fl == vorigeFl && pag == vorigePag) return;
  uint16_t c1 = n.soort == N_AMBER ? rgb(230, 0, 0) : n.soort == N_VERMIST ? rgb(230, 0, 0) : n.soort == N_NLALERT ? rgb(255, 110, 0) : rgb(0, 70, 200);
  uint16_t c2 = n.soort == N_VERMIST ? rgb(255, 200, 0) : WIT;
  uint16_t bg = fl ? c1 : c2, fg = fl ? c2 : c1;
  if (n.soort == N_VERMIST) fg = fl ? WIT : ZWART;
  scherm->fillRect(0, 0, 128, balk, bg);
  tekst(kop, (128 - tekstBreedte(kop, sz)) / 2, (balk - 7 * sz) / 2, sz, fg);
  if (alles || pag != vorigePag) scherm->fillRect(0, balk, 128, 64 - balk, ZWART);
  if (alles || pag != vorigePag) {
    int16_t y = y0;
    if (n.titel[0]) { char t[22]; kopie(t, n.titel, sizeof(t)); tekst(t, 0, y, 1, GEEL); y += 8; }
    for (int i = 0; i < rijen; i++) {
      int r = pag * rijen + i;
      if (r >= noodNReg) break;
      tekst(noodReg[r], 0, y + i * 8, 1, WIT);
    }
    if (paginas > 1) {  // paginapuntjes rechtsonder
      for (int i = 0; i < paginas && i < 12; i++) scherm->fillRect(127 - (paginas > 12 ? 12 : paginas) * 4 + i * 4, 62, 2, 2, i == pag ? WIT : GRIJS);
    }
  }
  vorigeFl = fl;
  vorigePag = pag;
}

uint16_t kleurVanHex(const char *h) {
  if (!isHex(h)) return scherm->color565(255, 255, 255);
  long v = strtol(h + 1, nullptr, 16);
  return scherm->color565((v >> 16) & 255, (v >> 8) & 255, v & 255);
}

int berichtRestSeconden() {
  if (!bericht.actief) return 0;
  if (!bericht.duurMs) return -1;
  uint32_t weg = millis() - bericht.start;
  return weg >= bericht.duurMs ? 0 : (bericht.duurMs - weg) / 1000;
}

// ===================================================================== opstart- en wifischermen

void tekenVerbinden(const char *ssid, uint32_t bezig, uint32_t totaal) {
  static bool kop = false;
  if (!kop) {
    scherm->fillScreen(ZWART);
    inMidden("LICHTKRANT", 6, 2, KLOK);
    inMidden("VERBINDEN MET", 28, 1, DATUM);
    char s[22];
    kopie(s, ssid, sizeof(s));
    inMidden(s, 38, 1, WIT);
    scherm->drawRect(13, 52, 102, 6, GRIJS);
    kop = true;
  }
  int w = 100L * (bezig > totaal ? totaal : bezig) / totaal;
  if (w > 0) scherm->fillRect(14, 53, w, 4, KLOK);
}

void tekenVerbonden() {
  scherm->fillScreen(ZWART);
  inMidden("VERBONDEN!", 3, 2, GROEN);
  inMidden("OPEN OP JE TELEFOON:", 24, 1, DATUM);
  inMidden("lichtkrant.local", 36, 1, WIT);
  String ip = WiFi.localIP().toString();
  inMidden(ip.c_str(), 48, 1, WIT);
}

void tekenMislukt() {
  scherm->fillScreen(ZWART);
  inMidden("WIFI LUKT NIET", 6, 1, ROOD);
  inMidden("KLOPT HET", 22, 1, WIT);
  inMidden("WACHTWOORD?", 32, 1, WIT);
  inMidden(apModus ? "PROBEER OPNIEUW" : "OUDE WIFI BLIJFT", 50, 1, GRIJS);
}

void tekenInstelmodus() {
  scherm->fillScreen(ZWART);
  inMidden("WIFI INSTELLEN", 1, 1, GEEL);
  tekst("1 VERBIND MET WIFI:", 2, 13, 1, DATUM);
  tekst(apNaam, 8, 23, 1, WIT);
  tekst("2 OPEN IN BROWSER:", 2, 36, 1, DATUM);
  tekst("192.168.4.1", 8, 46, 1, WIT);
  if (wifiPoging == WP_BEZIG && !pogingStil) inMidden("VERBINDEN...", 56, 1, GEEL);
}

void toonInfo(Info i, uint32_t ms) {
  info = i;
  infoTot = millis() + ms;
  schermOpnieuw = true;
}

void zetDienstKleuren() {
  static const uint8_t STD[5][3] = {{255, 200, 0}, {255, 70, 50}, {70, 150, 255}, {255, 125, 0}, {0, 200, 200}};
  for (int d = 0; d < 5; d++)
    KLEUR[d] = isHex(inst.kleurDienst[d]) ? kleurVanHex(inst.kleurDienst[d]) : scherm->color565(STD[d][0], STD[d][1], STD[d][2]);
}
void fxStart(int welke) {  // effect bij een gebeurtenis, als je dat zo hebt ingesteld
  if (inst.fx[welke] >= 0 && inst.fx[welke] < EF_AANTAL) startEffect(inst.fx[welke], 255);
}
// ===================================================================== helderheid

#define STROOM_BUDGET 50.0f  // "volledig wit scherm x helderheid"; ~3,3 A voor de panelen van de 4A-adapter (schatting, niet gemeten)
float stroomFactor = 1.0f;  // 1 = niet begrensd
uint8_t gezetteHelderheid = 255;
float lichtGemiddeld = -1;
bool felScherm = false;  // melding, bericht of opstart/wifi-scherm: helderheid "melding"
bool muziekGroot = false;  // Spotify staat op het hele scherm (5.57)

void regelHelderheid() {
  uint8_t doel = felScherm ? inst.helderMelding : inst.helderRust;
  if (felScherm && isNacht() && doel > 40) doel = 40;  // 's nachts zachtere meldingen (5.19)
  // plaat of albumhoes op het hele scherm (5.57): donkere kleuren vragen overdag wat meer licht dan de klok
  if (muziekGroot && !isNacht()) doel = max((int)inst.helderRust, min(inst.helderRust * 2, (int)inst.helderMelding));
  if (inst.lichtsensor) {
    int ruw = analogRead(LICHT_PIN);  // 0 = donker, 4095 = heel licht
    lichtGemiddeld = lichtGemiddeld < 0 ? ruw : lichtGemiddeld * 0.95f + ruw * 0.05f;
    float f = 0.2f + 0.8f * (lichtGemiddeld > LICHT_VOL ? 1.0f : lichtGemiddeld / (float)LICHT_VOL);
    if (inst.zonVolgen) f = 0.7f * f + 0.3f * zonFactor();  // lichtsensor 70 procent, zon 30 procent
    doel = (uint8_t)(doel * f + 0.5f);
  } else if (inst.zonVolgen) doel = (uint8_t)(doel * zonFactor() + 0.5f);
  if (!felScherm && nachtRoodNu()) doel = doel / 2;  // rode nachtklok: ook gedimd
  if (inst.helderNacht && !felScherm && isNacht()) doel = inst.helderNacht;  // zelf gekozen (5.62)
  if (effNu != &effEff && doel < 24) doel = 24;  // een horrormoment moet je wel kunnen zien (5.70)
  if (doel < 2) doel = 2;
  if (doel > MAX_HELDER) doel = MAX_HELDER;  // nooit boven 96 met één 4A-adapter
  // Stroombegrenzing (5.18): veel wit op het scherm = veel stroom. Volle witte vlakken x helderheid mogen samen niet boven
  // STROOM_BUDGET komen; daarboven gaat de helderheid vanzelf omlaag (snel omlaag, rustig weer omhoog).
  {
    float vul = scherm->vulling(), tel = vul * doel;
    float doelFactor = tel > STROOM_BUDGET ? STROOM_BUDGET / tel : 1.0f;
    stroomFactor = doelFactor < stroomFactor ? doelFactor : stroomFactor + 0.02f * (doelFactor - stroomFactor) + 0.002f;
    if (stroomFactor > 1.0f) stroomFactor = 1.0f;
    if (stroomFactor < 0.15f) stroomFactor = 0.15f;
    doel = (uint8_t)(doel * stroomFactor + 0.5f);
    if (doel < 2) doel = 2;
  }
  if (inst.nachtUit && !felScherm && !effectAan && isNacht() && !aftelNu()) doel = 0;  // scherm uit 's nachts
  if (doel != gezetteHelderheid) {
    scherm->setBrightness8(doel);
    gezetteHelderheid = doel;
  }
}

// ===================================================================== telefoon-app (webserver)

// Versie 5.27: de WebServer van de core bedient één verbinding tegelijk en wacht tot 5 s op een verbinding die niets
// stuurt. Safari/iPhone opent zulke lege "voorverbindingen" bijna altijd; tijdens die 5 s kreeg de app geen antwoord
// en meldde "de lichtkrant reageert niet". Een verbinding die na 1 s nog niets heeft gestuurd, laten we dus los.
class LichtServer : public WebServer {
 public:
  LichtServer(int poort) : WebServer(poort) {}
  void laatLegeLos() {
    if (_currentStatus == HC_WAIT_READ && millis() - _statusChange > 1000 && !_currentClient.available()) _currentClient.stop();
  }
};
LichtServer server(80);

// JSON-tekst met aanhalingstekens en escapes
void js(String &o, const char *s) {
  o += '"';
  for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
    if (*p == '"' || *p == '\\') { o += '\\'; o += (char)*p; }
    else if (*p == '\n') o += "\\n";
    else if (*p < 32) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", *p); o += b; }
    else o += (char)*p;
  }
  o += '"';
}
void jsVeld(String &o, const char *naam, const char *waarde, bool komma) {
  if (komma) o += ',';
  o += '"'; o += naam; o += "\":";
  js(o, waarde);
}
void jsGetal(String &o, const char *naam, long waarde, bool komma) {
  if (komma) o += ',';
  o += '"'; o += naam; o += "\":";
  o += waarde;
}

// Inhoud naar de telefoon sturen (5.55). De gewone write() van de bibliotheek wacht tot 10 s op een telefoon die weggevallen is, en al
// die tijd staat het beeld stil. Nu: 5 s zonder enige voortgang en we geven het op.
bool stuurRuw(const uint8_t *p, size_t n) {
  WiFiClient &c = server.client();
  uint32_t t0 = millis(), ip = c.remoteIP();
  uint16_t poort = c.remotePort();
  while (n) {
    int fd = c.fd();
    if (fd < 0) return false;
    // 5.61: niet te veel tegelijk onderweg. Een pagina hield tot 5,7 kB vast tot de telefoon hem bevestigde, en van een telefoon die net
    // wegviel nog veel langer. Kwam er dan een beveiligde verbinding bij, dan bleef er in de simulator met alles aan nog 250 bytes over.
    // Hooguit drie stukken van 1,4 kB, twee als het geheugen minder ruim is en één als het krap is.
    size_t vrij = ramVrij();
    bool wacht = webOnderweg(ip, poort) > (vrij < 9000 ? 0 : vrij < 45000 ? 1436 : 2872);
    int w = -1;
    if (wacht) errno = EAGAIN;
    else w = send(fd, p, n > 1436 ? 1436 : n, MSG_DONTWAIT);
    if (w > 0) { p += w; n -= w; t0 = millis(); continue; }
    if (w < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != ENOMEM && errno != ENOBUFS) { c.stop(); return false; }
    if (millis() - t0 > 5000) { c.stop(); ruimDodeVerbindingen(true); return false; }
    delay(wacht ? 2 : 5);
  }
  return true;
}
void stuurPagina(const uint8_t *p, size_t n) {
  server.setContentLength(n);
  server.send(200, "text/html; charset=utf-8", "");
  stuurRuw(p, n);
}

void stuurJson(const String &s) {
  // Is het geheugen te krap om het antwoord op te bouwen, dan blijft de tekst leeg of afgekapt: dat meteen duidelijk
  // melden (5.30) in plaats van een kapot antwoord waar de app "geen verbinding" van maakt.
  if (s.length() < 2 || (s[s.length() - 1] != '}' && s[s.length() - 1] != ']')) {
    server.sendHeader("Cache-Control", "no-store");
    server.send(503, "application/json", "{\"fout\":\"geheugen krap\"}");
    return;
  }
  server.sendHeader("Cache-Control", "no-store");
  // 5.35: WebServer::send laat bij een trage verbinding (zwakke wifi, iPhone) stilletjes een stuk van het antwoord weg;
  // de app kreeg dan een afgekapt antwoord ("antwoord onleesbaar"). Zelf schrijven en op een volle buffer wachten.
  server.setContentLength(s.length());
  server.send(200, "application/json", "");
  stuurRuw((const uint8_t *)s.c_str(), s.length());
}
void stuurOk() { stuurJson("{\"ok\":1}"); }
void stuurFout(const char *waarom) {
  String o = "{\"ok\":0";
  jsVeld(o, "fout", waarom, true);
  o += '}';
  server.send(400, "application/json", o);
}

void paginaHoofd() {
  rtcPad = 4;
  if (server.header("If-None-Match") == PAGINA_ETAG) {  // telefoon heeft hem al: niets opnieuw sturen
    server.sendHeader("ETag", PAGINA_ETAG);
    server.sendHeader("Cache-Control", "max-age=300");
    server.send(304);
    return;
  }
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("ETag", PAGINA_ETAG);
  // 5 minuten in het geheugen van de telefoon: openen kost dan geen verbinding met de lichtkrant (13 dec).
  // Daarna vraagt de telefoon met de ETag of er iets nieuws is (304 = niets opnieuw sturen).
  server.sendHeader("Cache-Control", "max-age=300");
  stuurPagina((const uint8_t *)PAGINA_GZ, PAGINA_GZ_LEN);
}

void zetGeluid(bool aan) {  // uit: ook een sirene die al bezig is stopt meteen (5.60)
  if (inst.geluid && !aan) speler.stop();
  inst.geluid = aan;
}
String bouwStatus() {
  String o;
  o.reserve(5400);
  o += '{';
  jsVeld(o, "v", VERSIE, false);
  jsVeld(o, "modus", apModus ? "ap" : "sta", true);
  jsVeld(o, "ssid", apModus ? apNaam : WiFi.SSID().c_str(), true);
  jsVeld(o, "ip", apModus ? "192.168.4.1" : WiFi.localIP().toString().c_str(), true);
  jsGetal(o, "rssi", WiFi.RSSI(), true);
  o += ",\"wf\":{\"n\":"; o += (unsigned long)wifiVerloren;
  o += ",\"h\":"; o += (unsigned long)wifiHersteld;
  o += ",\"r\":"; o += (unsigned)wifiLaatsteReden;
  o += ",\"max\":"; o += (unsigned long)wifiLangsteUitval;
  o += ",\"uit\":"; o += (unsigned long)(wifiUit0 ? (millis() - wifiUit0) / 1000 : 0);
  o += '}';
  jsGetal(o, "bron", bron, true);
  jsGetal(o, "feed", geenVerbinding() ? 0 : 1, true);
  jsGetal(o, "nacht", isNacht() ? 1 : 0, true);
  jsGetal(o, "teller", tellerVandaag, true);
  jsGetal(o, "licht", (long)lichtGemiddeld, true);
  jsGetal(o, "helder", gezetteHelderheid, true);
  jsGetal(o, "melding", heeftHuidig ? 1 : 0, true);
  jsGetal(o, "uptime", millis() / 1000, true);
  jsGetal(o, "heap", ESP.getFreeHeap(), true);
  jsGetal(o, "heapMin", ESP.getMinFreeHeap(), true);
  jsGetal(o, "heapBlok", ESP.getMaxAllocHeap(), true);
  jsGetal(o, "ram", ramVrij(), true);  // 5.51: alleen bruikbaar geheugen
  jsGetal(o, "ramMin", ramMin(), true);
  jsGetal(o, "ramBlok", ramBlok(), true);
  jsGetal(o, "dood", dodeVerbindingen, true);
  jsGetal(o, "tlsWeg", tlsGeweigerd, true);
  {
    nvs_stats_t ns;
    if (nvs_get_stats(nullptr, &ns) == ESP_OK) {
      jsGetal(o, "nvsGebruikt", ns.used_entries, true);
      jsGetal(o, "nvsVrij", ns.free_entries, true);
      jsGetal(o, "nvsTotaal", ns.total_entries, true);
    }
    jsGetal(o, "opslagFout", opslagFoutTotaal, true);  // mislukte schrijfacties sinds de start
  }
  jsGetal(o, "stkLus", rtcStapelLus, true);   // kleinste stapelruimte (bytes) sinds de start; onder ~600 = gevaar
  jsGetal(o, "stkFeed", rtcStapelFeed, true);
  jsGetal(o, "stroom", (long)(stroomFactor * 100 + 0.5f), true);  // 100 = niet begrensd
  o += ",\"uren\":[";
  for (int i = 0; i < 24; i++) { if (i) o += ','; o += String(statUur[i]); }
  o += "],\"wdagen\":[";
  for (int i = 0; i < 7; i++) { if (i) o += ','; o += String(statWdag[i]); }
  o += ']';
  jsGetal(o, "record", recordVandaag() ? 1 : 0, true);
  jsGetal(o, "terug", Update.canRollBack() ? 1 : 0, true);
  jsVeld(o, "start", herstartLaatste, true);
  jsVeld(o, "herstarts", herstartLog, true);
  jsVeld(o, "crash", crashInfo, true);
  o += ",\"hs\":{";  // 5.60: herstart die je nog niet gezien hebt
  jsGetal(o, "n", herstartStand.n, false);
  if (herstartStand.n) {
    const HerstartUitleg u = herstartUitleg(herstartStand.regel);
    jsGetal(o, "s", u.soort, true);
    jsVeld(o, "t", u.tekst, true);
    jsVeld(o, "r", u.raad, true);
    jsGetal(o, "w", herstartStand.wanneer, true);
    jsGetal(o, "m", herstartMinuten(herstartStand.regel), true);
    jsVeld(o, "k", herstartStand.regel, true);
  }
  o += '}';
  jsGetal(o, "dg", diagBits, true);
  jsGetal(o, "feedGeleden", ooitSucces ? (long)(verstreken(millis(), laatsteSucces) / 1000) : -1, true);
  jsGetal(o, "laatsteMelding", logN ? (long)logboek.lees((logPos - 1 + MAX_LOG) % MAX_LOG).wanneer : 0, true);
  jsGetal(o, "nu", tijdGeldig() ? (long)time(nullptr) : 0, true);
  jsGetal(o, "wacht", nWacht, true);
  jsGetal(o, "weerOk", weer.geldig ? 1 : 0, true);
  jsGetal(o, "weerFout", weerFout, true);
  jsGetal(o, "temp", weer.geldig ? lroundf(weer.temp) : 0, true);
  jsGetal(o, "weerCode", weer.code, true);
  jsGetal(o, "regen", weer.kans, true);
  {
    uint8_t st;
    bool nacht;
    jsVeld(o, "anim", WA_NAAM[animSoortNu(st, nacht)], true);  // achtergrond die nu op de klok staat
  }
  jsGetal(o, "zonOp", zonOpMin, true);
  jsGetal(o, "zonOnder", zonOnderMin, true);
  // Vraagt de app zelf om de stand vanaf de telefoon, dan is die telefoon thuis
  if (inst.telIp[0] && server.client().remoteIP().toString() == inst.telIp) gezienNu();
  jsGetal(o, "thuis", !inst.telIp[0] ? -1 : telefoonThuis() ? 1 : 0, true);
  jsGetal(o, "telz", thuisLaatst ? (long)(verstreken(millis(), thuisLaatst) / 1000) : -1, true);
  jsGetal(o, "jarig", aantalJarig(), true);
  jsGetal(o, "eff", effectAan ? effectSoort : -1, true);
  jsGetal(o, "laatste", heeftLaatste ? 1 : 0, true);
  jsGetal(o, "otaStd", !strcmp(inst.otaPw, "kies-een-wachtwoord") ? 1 : 0, true);
  jsGetal(o, "bouw", BOUW, true);
  jsVeld(o, "upd", updInfo, true);
  jsGetal(o, "uitS", updSoort, true);  // 0 niets, 1 proeftijd, 2 goedgekeurd, 3 teruggedraaid (5.23)
  jsVeld(o, "uitT", updUitslag, true);
  jsGetal(o, "proefRest", (updSoort == 1 && millis() < 180000UL) ? (long)((180000UL - millis()) / 1000) : 0, true);
  jsGetal(o, "updBezig", (updVraag || updBezig) ? 1 : 0, true);
  jsGetal(o, "afstand", (inst.pushAan && strlen(inst.pushTopic) >= 16 && strlen(inst.pushTopic) <= 40) ? 1 : 0, true);  // bediening via ntfy
  jsGetal(o, "afstandUit", afstandLaatste, true);
  o += ",\"inst\":{";
  jsGetal(o, "hm", inst.helderMelding, false);
  jsGetal(o, "hr", inst.helderRust, true);
  jsGetal(o, "ls", inst.lichtsensor, true);
  jsGetal(o, "gl", inst.geluid, true);
  jsGetal(o, "vol", inst.volume, true);
  jsGetal(o, "nb", inst.nachtBegin, true);
  jsGetal(o, "ne", inst.nachtEind, true);
  jsGetal(o, "dl", inst.duurLang, true);
  jsGetal(o, "dk", inst.duurKort, true);
  jsGetal(o, "kt", inst.klokThema, true);
  jsGetal(o, "ks", inst.klokStijl, true);
  jsGetal(o, "ag", inst.achtergrond, true);
  jsGetal(o, "sd", inst.stadAan, true);
  jsGetal(o, "az", inst.skylineZwart, true);
  jsVeld(o, "vg", inst.volgorde, true);
  { const char *k[4] = {"uk", "ud", "uw", "ur"}; for (int i = 0; i < 4; i++) jsGetal(o, k[i], inst.uitlijn[i], true); }
  jsGetal(o, "wp", inst.weerPlek, true);
  jsVeld(o, "vp", inst.vrij, true);
  jsGetal(o, "or", inst.regelAan, true);
  jsGetal(o, "ab", inst.achterDim, true);
  jsGetal(o, "wn", inst.weerAnim, true);
  jsGetal(o, "au", inst.autoUpdate, true);
  jsGetal(o, "na", inst.noodAmber, true);
  jsGetal(o, "nv", inst.noodVermist, true);
  jsGetal(o, "nn", inst.noodNl, true);
  jsGetal(o, "nz", inst.noodNacht, true);
  jsGetal(o, "br", inst.buiAan, true);
  jsGetal(o, "bm", inst.buiVooraf, true);
  jsGetal(o, "bp", inst.buiPiep, true);
  jsGetal(o, "wc", inst.codeAan, true);
  jsGetal(o, "wg", inst.codeVanaf, true);
  jsGetal(o, "rt", inst.reaAan, true);
  jsGetal(o, "mz", inst.muziekLijn, true);
  jsGetal(o, "mst", inst.muziekStijl, true);
  jsGetal(o, "wt", inst.welkomAan, true);
  jsVeld(o, "wm", inst.welkomNaam, true);
  jsGetal(o, "mk", inst.muziekKleur, true);
  jsGetal(o, "mw", inst.weekAan, true);
  jsGetal(o, "nk", inst.nieuwsAan, true);
  for (int i = 0; i < 4; i++) {
    char k[3] = {'e', (char)('0' + i), 0};
    jsVeld(o, k, inst.eigenThema[i], true);
  }
  jsGetal(o, "kg", inst.klokGroot, true);
  jsGetal(o, "st", inst.striping, true);
  jsGetal(o, "am", inst.ambuRijdt, true);
  jsVeld(o, "kk", inst.klokEigen, true);
  jsGetal(o, "va", inst.vjAan, true);
  jsGetal(o, "pa", inst.pushAan, true);
  jsVeld(o, "pt", inst.pushTopic, true);
  jsGetal(o, "sz", inst.seizoen, true);
  jsGetal(o, "wa", inst.weerAan, true);
  jsGetal(o, "ja", inst.jaarAan, true);
  jsGetal(o, "nr", inst.nachtRood, true);
  jsGetal(o, "cy", inst.cyclus, true);
  jsGetal(o, "ra", inst.radar, true);
  for (int i = 0; i < 5; i++) { char k[3] = {'x', (char)('0' + i), 0}; jsGetal(o, k, inst.stilDienst[i], true); }
  jsGetal(o, "ov", inst.overzicht, true);
  jsGetal(o, "zv", inst.zonVolgen, true);
  jsGetal(o, "oa", inst.opstartAnim, true);
  jsGetal(o, "zt", inst.zelftestAan, true);
  jsGetal(o, "vt", inst.voertuigen, true);
  jsGetal(o, "hk", inst.heli, true);
  jsGetal(o, "vw", inst.vuurwerk, true);
  jsGetal(o, "sa", inst.stilAfwezig, true);
  jsGetal(o, "ga", inst.gasten, true);
  jsVeld(o, "ti", inst.telIp, true);
  jsGetal(o, "wd", inst.wegNa, true);
  jsGetal(o, "ao", inst.overgang, true);
  jsGetal(o, "sf", inst.rol, true);
  jsGetal(o, "as", inst.schuifStand, true);
  jsGetal(o, "kd", inst.klokSec, true);
  jsGetal(o, "od", inst.overzichtSec, true);
  jsGetal(o, "rw", inst.wisselSec, true);
  jsGetal(o, "df", inst.datumStijl, true);
  jsGetal(o, "dp", inst.knipper, true);
  jsGetal(o, "nh", inst.helderNacht, true);
  jsGetal(o, "nx", inst.nachtUit, true);
  jsGetal(o, "ho", inst.horror, true);
  for (int i = 0; i < 5; i++) { char k[3] = {'c', (char)('0' + i), 0}; jsVeld(o, k, inst.kleurDienst[i], true); }
  for (int i = 0; i < 3; i++) { char k[3] = {'r', (char)('1' + i), 0}; jsVeld(o, k, inst.regel[i], true); }
  {
    char f[32] = "";
    for (int i = 0; i < 7; i++) snprintf(f + strlen(f), sizeof(f) - strlen(f), i ? ",%d" : "%d", inst.fx[i]);
    jsVeld(o, "fx", f, true);
  }
  char k[4];
  for (int i = 0; i < 4; i++) {
    snprintf(k, sizeof(k), "s%d", i);
    jsVeld(o, k, inst.geluidSoort[i], true);
  }
  xSemaphoreTake(slot, portMAX_DELAY);
  jsVeld(o, "pl", filter.plaatsen, true);
  jsVeld(o, "rg", filter.regio, true);
  jsVeld(o, "ll", filter.llcaps, true);
  xSemaphoreGive(slot);
  o += "},\"bericht\":{";
  jsGetal(o, "actief", bericht.actief, false);
  {
    char t[sizeof(bericht.tekst) * 4];  // emoji terug naar echte emoji voor de telefoon
    internNaarUtf8(bericht.actief ? bericht.tekst : "", t, sizeof(t));
    jsVeld(o, "tekst", t, true);
  }
  jsVeld(o, "kleur", bericht.kleur, true);
  jsGetal(o, "rest", berichtRestSeconden(), true);
  o += "},\"nood\":{";
  jsGetal(o, "toon", noodToon >= 0, false);
  jsGetal(o, "lopend", noodAantal(), true);
  jsGetal(o, "fa", noodFoutAmber, true);
  jsGetal(o, "fn", noodFoutNl, true);
  jsGetal(o, "sa", noodLaatsteAmber ? (long)(verstreken(millis(), noodLaatsteAmber) / 1000) : -1, true);
  jsGetal(o, "sn", noodLaatsteNl ? (long)(verstreken(millis(), noodLaatsteNl) / 1000) : -1, true);
  o += '}';
  extrasStatus(o);  // buien, weercodes, dagen zonder reanimatie, muziek, plaatje (5.52)
  yukiStatus(o);
  o += '}';
  return o;
}
void apiStatus() { rtcPad = 2; stuurJson(bouwStatus()); }

void apiMeldingen() {
  rtcPad = 3;
  String o;
  o.reserve(10000);
  o += '[';
  xSemaphoreTake(slot, portMAX_DELAY);
  for (int i = 0; i < logN; i++) {
    const LogRegel m = logboek.lees((logPos - 1 - i + MAX_LOG) % MAX_LOG);
    if (i) o += ',';
    o += '{';
    jsVeld(o, "t", m.tijd, false);
    jsGetal(o, "w", m.wanneer, true);
    jsVeld(o, "d", DIENST_KORT[m.dienst], true);
    jsVeld(o, "p", m.prio, true);
    jsVeld(o, "pl", m.plaats, true);
    jsVeld(o, "e", m.eenheden, true);
    jsVeld(o, "o", m.omschrijving, true);
    o += '}';
  }
  xSemaphoreGive(slot);
  o += ']';
  stuurJson(o);
}

int argGetal(const char *naam, int min, int max, int oud) {
  if (!server.hasArg(naam)) return oud;
  int v = server.arg(naam).toInt();
  return v < min ? min : (v > max ? max : v);
}

// Alleen de velden die meegestuurd worden, veranderen. Meteen bewaard en meteen in gebruik.
void apiInstellingen() {
  rtcPad = 8;
  inst.helderMelding = argGetal("hm", 5, MAX_HELDER, inst.helderMelding);
  inst.helderRust = argGetal("hr", 1, 60, inst.helderRust);
  inst.nachtBegin = argGetal("nb", 0, 23, inst.nachtBegin);
  inst.nachtEind = argGetal("ne", 0, 23, inst.nachtEind);
  zetGeluid(argGetal("gl", 0, 1, inst.geluid));
  inst.lichtsensor = argGetal("ls", 0, 1, inst.lichtsensor);
  inst.volume = argGetal("vol", 1, 10, inst.volume);
  inst.duurLang = argGetal("dl", 10, 300, inst.duurLang);
  inst.duurKort = argGetal("dk", 5, 120, inst.duurKort);
  inst.klokThema = argGetal("kt", 0, 31, inst.klokThema);
  inst.klokStijl = argGetal("ks", 0, 1, inst.klokStijl);
  inst.achtergrond = argGetal("ag", 0, TA_AANTAL, inst.achtergrond);
  inst.stadAan = argGetal("sd", 0, TA_AAN_ALLES, inst.stadAan);
  inst.skylineZwart = argGetal("az", 0, 1, inst.skylineZwart);
  if (server.hasArg("vg") && indelingGeldig(server.arg("vg").c_str())) kopie(inst.volgorde, server.arg("vg").c_str(), sizeof(inst.volgorde));
  { const char *k[4] = {"uk", "ud", "uw", "ur"}; for (int i = 0; i < 4; i++) inst.uitlijn[i] = argGetal(k[i], 0, 2, inst.uitlijn[i]); }
  inst.weerPlek = argGetal("wp", 0, 2, inst.weerPlek);
  if (server.hasArg("vp") && server.arg("vp").length() < VRIJ_LANG)  // alleen leeg of twaalf getallen
    kopie(inst.vrij, vrijLees(server.arg("vp").c_str()).aan ? server.arg("vp").c_str() : "", sizeof(inst.vrij));
  inst.regelAan = argGetal("or", 0, 1, inst.regelAan);
  inst.achterDim = argGetal("ab", 0, 2, inst.achterDim);
  inst.weerAnim = argGetal("wn", 0, 1, inst.weerAnim);
  inst.autoUpdate = argGetal("au", 0, 1, inst.autoUpdate);
  inst.noodAmber = argGetal("na", 0, 1, inst.noodAmber);
  inst.noodVermist = argGetal("nv", 0, 2, inst.noodVermist);
  inst.noodNl = argGetal("nn", 0, 2, inst.noodNl);
  inst.noodNacht = argGetal("nz", 0, 1, inst.noodNacht);
  inst.buiAan = argGetal("br", 0, 1, inst.buiAan);
  inst.buiVooraf = argGetal("bm", 5, 60, inst.buiVooraf);
  inst.buiPiep = argGetal("bp", 0, 1, inst.buiPiep);
  inst.codeAan = argGetal("wc", 0, 1, inst.codeAan);
  inst.codeVanaf = argGetal("wg", 1, 3, inst.codeVanaf);
  inst.reaAan = argGetal("rt", 0, 1, inst.reaAan);
  inst.muziekLijn = argGetal("mz", 0, 1, inst.muziekLijn);
  inst.muziekStijl = argGetal("mst", 0, 3, inst.muziekStijl);
  inst.welkomAan = argGetal("wt", 0, 1, inst.welkomAan);
  if (server.hasArg("wm")) schoonTekst(inst.welkomNaam, server.arg("wm"), sizeof(inst.welkomNaam));
  inst.muziekKleur = argGetal("mk", 0, 1, inst.muziekKleur);
  inst.weekAan = argGetal("mw", 0, 1, inst.weekAan);
  inst.nieuwsAan = argGetal("nk", 0, 1, inst.nieuwsAan);
  for (int i = 0; i < 4; i++) {
    char k[3] = {'e', (char)('0' + i), 0};
    if (!server.hasArg(k)) continue;
    String v = server.arg(k);
    ThemaDef t;
    if (!v.length() || (v.length() < sizeof(inst.eigenThema[i]) && leesEigenThema(v.c_str(), t))) {
      char naam[40];
      schoonTekst(naam, v, sizeof(naam));  // alleen tekens die de lichtkrant kent (geen emoji in de naam)
      kopie(inst.eigenThema[i], naam, sizeof(inst.eigenThema[i]));
    }
  }
  inst.klokGroot = argGetal("kg", 0, 1, inst.klokGroot);
  inst.striping = argGetal("st", 0, 1, inst.striping);
  inst.ambuRijdt = argGetal("am", 0, 1, inst.ambuRijdt);
  if (server.hasArg("kk") && isHex(server.arg("kk").c_str())) kopie(inst.klokEigen, server.arg("kk").c_str(), sizeof(inst.klokEigen));
  inst.vjAan = argGetal("va", 0, 1, inst.vjAan);
  inst.pushAan = argGetal("pa", 0, 1, inst.pushAan);
  if (server.hasArg("pt")) {  // ntfy-onderwerp: alleen letters, cijfers, - en _
    String t = server.arg("pt");
    bool ok = t.length() >= 6 && t.length() < sizeof(inst.pushTopic);
    for (size_t i = 0; i < t.length() && ok; i++) ok = isalnum((unsigned char)t[i]) || t[i] == '-' || t[i] == '_';
    if (ok) kopie(inst.pushTopic, t.c_str(), sizeof(inst.pushTopic));
  }
  inst.seizoen = argGetal("sz", 0, 1, inst.seizoen);
  inst.weerAan = argGetal("wa", 0, 1, inst.weerAan);
  inst.jaarAan = argGetal("ja", 0, 1, inst.jaarAan);
  inst.nachtRood = argGetal("nr", 0, 1, inst.nachtRood);
  inst.cyclus = argGetal("cy", 0, 1, inst.cyclus);
  inst.radar = argGetal("ra", 0, 1, inst.radar);
  for (int i = 0; i < 5; i++) { char k[3] = {'x', (char)('0' + i), 0}; inst.stilDienst[i] = argGetal(k, 0, 1, inst.stilDienst[i]); }
  inst.overzicht = argGetal("ov", 0, 1, inst.overzicht);
  inst.zonVolgen = argGetal("zv", 0, 1, inst.zonVolgen);
  inst.opstartAnim = argGetal("oa", 0, 1, inst.opstartAnim);
  inst.zelftestAan = argGetal("zt", 0, 1, inst.zelftestAan);
  inst.voertuigen = argGetal("vt", 0, 1, inst.voertuigen);
  inst.heli = argGetal("hk", 0, 1, inst.heli);
  inst.vuurwerk = argGetal("vw", 0, 1, inst.vuurwerk);
  inst.gasten = argGetal("ga", 0, 1, inst.gasten);
  bool stilWas = inst.stilAfwezig;
  inst.stilAfwezig = argGetal("sa", 0, 1, inst.stilAfwezig);
  // Net aangezet: eerst 20 minuten kijken. Alleen dan (5.54): anders zette elke andere instelling het geluid weer aan terwijl je weg bent.
  if (inst.stilAfwezig && !stilWas) gezienNu();
  inst.wegNa = argGetal("wd", 2, 30, inst.wegNa);
  inst.overgang = argGetal("ao", 0, 4, inst.overgang);
  inst.rol = argGetal("sf", 0, 1, inst.rol);
  inst.schuifStand = argGetal("as", 1, 5, inst.schuifStand);
  inst.klokSec = argGetal("kd", 10, 300, inst.klokSec);
  inst.overzichtSec = argGetal("od", 0, 60, inst.overzichtSec);
  if (inst.overzichtSec && inst.overzichtSec < 5) inst.overzichtSec = 5;
  inst.wisselSec = argGetal("rw", 3, 30, inst.wisselSec);
  inst.datumStijl = argGetal("df", 0, 2, inst.datumStijl);
  inst.knipper = argGetal("dp", 0, 1, inst.knipper);
  inst.helderNacht = argGetal("nh", 0, 60, inst.helderNacht);
  inst.nachtUit = argGetal("nx", 0, 1, inst.nachtUit);
  inst.horror = argGetal("ho", 0, 1, inst.horror);
  for (int i = 0; i < 5; i++) {
    char k[3] = {'c', (char)('0' + i), 0};
    if (server.hasArg(k) && (!server.arg(k).length() || isHex(server.arg(k).c_str())))
      kopie(inst.kleurDienst[i], server.arg(k).c_str(), sizeof(inst.kleurDienst[i]));
  }
  for (int i = 0; i < 3; i++) {
    char k[3] = {'r', (char)('1' + i), 0};
    if (server.hasArg(k)) schoonTekst(inst.regel[i], server.arg(k), sizeof(inst.regel[i]));
  }
  if (server.hasArg("fx")) {
    String v = server.arg("fx");
    int van = 0;
    for (int i = 0; i < 7 && van < (int)v.length(); i++) {
      int n = v.substring(van).toInt();
      inst.fx[i] = n >= 0 && n < EF_AANTAL ? n : -1;
      int komma = v.indexOf(',', van);
      van = komma < 0 ? v.length() : komma + 1;
    }
  }
  zetDienstKleuren();
  zetKlokKleuren();
  if (inst.duurKort > inst.duurLang) inst.duurKort = inst.duurLang;
  char k[4];
  for (int i = 0; i < 4; i++) {
    snprintf(k, sizeof(k), "s%d", i);
    if (server.hasArg(k)) kopie(inst.geluidSoort[i], server.arg(k).c_str(), sizeof(inst.geluidSoort[i]));
  }
  xSemaphoreTake(slot, portMAX_DELAY);
  if (server.hasArg("pl")) kopie(filter.plaatsen, server.arg("pl").c_str(), sizeof(filter.plaatsen));
  if (server.hasArg("rg")) kopie(filter.regio, server.arg("rg").c_str(), sizeof(filter.regio));
  if (server.hasArg("ll")) kopie(filter.llcaps, server.arg("ll").c_str(), sizeof(filter.llcaps));
  xSemaphoreGive(slot);
  speler.volume(inst.volume);
  bewaarInstellingen();
  schermOpnieuw = true;
  if (opslagFoutNu) { stuurFout(GEHEUGEN_VOL); return; }
  stuurOk();
}

// Alleen tekens die het 5x7-lettertype heeft (accenten gaan eraf). Emoji vallen hier weg: dit is voor
// tekst die met het gewone lettertype getekend wordt (zoals de naam bij de verjaardag).
void schoonTekst(char *doel, const String &bron, size_t n) {
  utf8NaarIntern(bron.c_str(), bron.length(), doel, n);
  size_t j = 0;
  for (size_t i = 0; doel[i]; i++)
    if (!isEmoji((unsigned char)doel[i])) doel[j++] = doel[i];
  doel[j] = 0;
}

// Zet een eigen bericht op het scherm (van de telefoon of uit de planning).
void startBericht(const String &tekst, const char *kleur, const char *rtttl, long duur) {
  utf8NaarIntern(tekst.c_str(), tekst.length(), bericht.tekst, sizeof(bericht.tekst));  // met emoji (versie 5.2)
  kopie(bericht.kleur, kleur && *kleur ? kleur : "#ffffff", sizeof(bericht.kleur));
  bericht.regenboog = !strcmp(bericht.kleur, "regenboog");
  bericht.k565 = kleurVanHex(bericht.kleur);
  if (duur < 0) duur = 0;  // seconden, 0 = tot je stopt
  if (duur > 86400) duur = 86400;
  bericht.duurMs = duur * 1000;
  bericht.start = millis();
  bericht.stijl = 0;
  bericht.actief = true;
  gastHost();  // een eigen bericht gaat voor op dat van een gast
  schermOpnieuw = true;
  yukiPost();  // Yuki komt het brengen (5.69)
  speler.volume(inst.volume);
  speler.speel(rtttl);  // eigen bericht: altijd het gekozen deuntje (ook 's nachts)
  Serial.printf("Bericht: %s\n", bericht.tekst);
}

void apiBericht() {
  String t = server.arg("tekst");
  t.trim();
  if (!t.length()) { stuurFout("leeg bericht"); return; }
  startBericht(t, server.arg("kleur").c_str(), server.arg("rtttl").c_str(), server.arg("duur").toInt());
  bericht.stijl = argGetal("stijl", 0, BS_AANTAL - 1, 0);
  fxStart(6);
  stuurOk();
}

// Effecten (versie 5.46): soort 0 vuurwerk, 1 confetti, 2 ballonnen, 3 emoji-regen, 4 sterrenhemel, 5 disco, 6 bubbels, 7 sneeuw.
// keer 1-10, emoji 0-34 (bij emoji-regen en eigen; leeg = allerlei), richting 0-7 en snelheid 1-3 (alleen eigen).
void apiEffect() {
  int soort = server.arg("soort").toInt();
  if (!server.hasArg("soort") || soort < 0 || soort >= EF_AANTAL) { stuurFout("onbekend effect"); return; }
  int keer = argGetal("keer", 1, 10, 1);
  int emo = server.hasArg("emoji") && server.arg("emoji").length() ? server.arg("emoji").toInt() : 255;
  if (emo < 0 || emo >= EMOJI_AANTAL) emo = 255;
  if (!startEffect(soort, emo, keer, argGetal("richting", 0, 7, 0), argGetal("snelheid", 1, 3, 2))) { stuurFout("geen geheugen vrij"); return; }
  stuurOk();
}
void apiEffectStop() { stopEffect(); stuurOk(); }

void apiBerichtStop() {
  bericht.actief = false;
  gastHost();
  speler.stop();
  schermOpnieuw = true;
  stuurOk();
}

// Noodmelding uitproberen of zelf sturen (bijv. een Burgernet-melding doorsturen via een iPhone-opdracht of Seinpost)
void apiNoodTest() {
  String soort = server.arg("soort");
  NoodMelding m;
  memset(&m, 0, sizeof(m));
  m.test = true;
  strcpy(m.id, "TEST");
  if (soort == "vermist") { m.soort = N_VERMIST; strcpy(m.titel, "Sam (7)"); strcpy(m.tekst, "Dit is een test van de lichtkrant. Laatst gezien in Den Bosch, Orthenstraat. Blauwe jas, rode rugzak. Kind is verdwenen vanaf het schoolplein. Hij loopt mogelijk richting het station. Zie je hem? Bel 112."); }
  else if (soort == "nl") { m.soort = N_NLALERT; strcpy(m.tekst, "NL-Alert test. Dit is een proefbericht van de lichtkrant. Je hoeft niets te doen. Brand met veel rook in jouw buurt: sluit ramen en deuren, zet ventilatie uit."); }
  else if (soort == "burgernet") { m.soort = N_EXTRA; strcpy(m.titel, "Burgernet"); strcpy(m.tekst, "Dit is een test. Zoekactie naar een vermiste man. Let op een grijze jas en blauwe tas in de omgeving Rosmalen. Bel 112 bij een zichtbare melding."); }
  else { m.soort = N_AMBER; strcpy(m.titel, "Sam (7)"); strcpy(m.tekst, "Dit is een test van de lichtkrant. Laatst gezien in Den Bosch. Blauwe jas, rode rugzak. Vervoermiddel: witte bestelauto, kenteken 12-AB-34."); }
  xSemaphoreTake(slot, portMAX_DELAY);
  noodStart(m, true);
  xSemaphoreGive(slot);
  stuurOk();
}
void apiNood() {  // eigen noodbericht, bijv. doorgestuurd Burgernet-bericht: titel (kort) en tekst
  String t = server.arg("tekst"), k = server.arg("titel");
  t.trim(); k.trim();
  if (!t.length()) { stuurFout("leeg bericht"); return; }
  NoodMelding m;
  memset(&m, 0, sizeof(m));
  m.soort = N_EXTRA;
  strcpy(m.id, "HAND");
  strncpy(m.titel, k.c_str(), sizeof(m.titel) - 1);
  strncpy(m.tekst, t.c_str(), sizeof(m.tekst) - 1);
  xSemaphoreTake(slot, portMAX_DELAY);
  noodStart(m, true);
  xSemaphoreGive(slot);
  stuurOk();
}
void apiNoodStop() {
  xSemaphoreTake(slot, portMAX_DELAY);
  if (noodToon >= 0) nood[noodToon].aan = false;
  noodToon = -1;
  noodMetGeluid = false;
  speler.stop();
  schermOpnieuw = true;
  xSemaphoreGive(slot);
  stuurOk();
}

// Laat een melodie horen op de lichtkrant (altijd, want je drukt er zelf op). Leeg = stil.
void apiSpeel() {
  speler.volume(inst.volume);
  speler.speel(server.arg("rtttl").c_str(), true);
  stuurOk();
}

// ---------- eigen melodieën

String bouwEigen() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  String o = "[";
  char k[4];
  prefs.begin("eigen", true);
  for (int i = 0; i < MAX_EIGEN; i++) {
    if (i) o += ',';
    o += '{';
    snprintf(k, sizeof(k), "n%d", i);
    jsVeld(o, "n", prefs.getString(k, "").c_str(), false);
    snprintf(k, sizeof(k), "r%d", i);
    jsVeld(o, "r", prefs.getString(k, "").c_str(), true);
    o += '}';
  }
  prefs.end();
  o += ']';
  return o;
}
void apiEigenLijst() { rtcPad = 5; stuurJson(bouwEigen()); }

void apiEigen() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  int i = server.arg("i").toInt();
  if (i < 0 || i >= MAX_EIGEN) { stuurFout("onbekende plek"); return; }
  String n = server.arg("n"), r = server.arg("r");
  n = kortUtf8(n, 24);
  if (r.length() > MAX_MELODIE) r = r.substring(0, MAX_MELODIE);
  char k[4];
  prefs.begin("eigen", false);
  snprintf(k, sizeof(k), "r%d", i);
  bool ok = bewaarTekst(prefs, k, r);  // eerst de melodie: past die niet, dan blijft de oude naam ook staan
  snprintf(k, sizeof(k), "n%d", i);
  ok = ok && bewaarTekst(prefs, k, n);
  prefs.end();
  if (!ok) { stuurFout(GEHEUGEN_VOL); return; }
  stuurOk();
}

// ---------- favorieten (de telefoon bepaalt wat erin staat; hier alleen bewaren)

String bouwFav() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  String o = "[";
  char k[4];
  prefs.begin("fav", true);
  bool eerste = true;
  for (int i = 0; i < MAX_FAV; i++) {
    snprintf(k, sizeof(k), "f%d", i);
    String f = prefs.getString(k, "");
    if (!f.length()) continue;
    if (!eerste) o += ',';
    eerste = false;
    o += '{';
    jsGetal(o, "i", i, false);
    jsVeld(o, "d", f.c_str(), true);
    o += '}';
  }
  prefs.end();
  o += ']';
  return o;
}
void apiFavLijst() { rtcPad = 6; stuurJson(bouwFav()); }

void apiFav() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  int i = server.arg("i").toInt();
  char k[4];
  prefs.begin("fav", false);
  if (i < 0) {  // eerste vrije plek
    for (i = 0; i < MAX_FAV; i++) {
      snprintf(k, sizeof(k), "f%d", i);
      if (!prefs.getString(k, "").length()) break;
    }
  }
  if (i >= MAX_FAV) { prefs.end(); stuurFout("vol"); return; }
  snprintf(k, sizeof(k), "f%d", i);
  String d = server.arg("d");
  if (d.length() > 1000) { prefs.end(); stuurFout("te lang"); return; }
  bool ok = bewaarTekst(prefs, k, d);  // leeg = wissen
  prefs.end();
  if (!ok) { stuurFout(GEHEUGEN_VOL); return; }
  stuurOk();
}

// ---------- ingeplande berichten

void laadPlanning() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  char k[5];
  prefs.begin("plan", true);
  for (int i = 0; i < MAX_PLAN; i++) {
    snprintf(k, sizeof(k), "w%d", i);
    String w = prefs.getString(k, "");
    int m = 0, j = 0, ma = 0, d = 0, u = 0, mi = 0;
    if (sscanf(w.c_str(), "%d,%d,%d,%d,%d,%d", &m, &j, &ma, &d, &u, &mi) != 6) m = P_UIT;
    plan[i] = {(uint8_t)m, (uint16_t)j, (uint8_t)ma, (uint8_t)d, (uint8_t)u, (uint8_t)mi};
  }
  prefs.end();
}

bool bewaarPlanModus(int i) {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  char k[5], w[40];
  snprintf(k, sizeof(k), "w%d", i);
  snprintf(w, sizeof(w), "%d,%d,%d,%d,%d,%d", plan[i].modus, plan[i].jaar, plan[i].maand, plan[i].dag, plan[i].uur, plan[i].minuut);
  prefs.begin("plan", false);
  bool ok = bewaarTekst(prefs, k, plan[i].modus ? w : "");
  prefs.end();
  return ok;
}

String bouwPlan() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  String o = "[";
  bool eerste = true;
  char k[5], b[16];
  prefs.begin("plan", true);
  for (int i = 0; i < MAX_PLAN; i++) {
    if (plan[i].modus == P_UIT) continue;
    if (!eerste) o += ',';
    eerste = false;
    o += '{';
    jsGetal(o, "i", i, false);
    jsGetal(o, "modus", plan[i].modus, true);
    snprintf(b, sizeof(b), "%04d-%02d-%02d", plan[i].jaar, plan[i].maand, plan[i].dag);
    jsVeld(o, "datum", b, true);
    snprintf(b, sizeof(b), "%02d:%02d", plan[i].uur, plan[i].minuut);
    jsVeld(o, "tijd", b, true);
    snprintf(k, sizeof(k), "t%d", i);
    jsVeld(o, "tekst", prefs.getString(k, "").c_str(), true);
    snprintf(k, sizeof(k), "k%d", i);
    jsVeld(o, "kleur", prefs.getString(k, "").c_str(), true);
    snprintf(k, sizeof(k), "r%d", i);
    jsVeld(o, "rtttl", prefs.getString(k, "").c_str(), true);
    snprintf(k, sizeof(k), "d%d", i);
    jsGetal(o, "duur", prefs.getInt(k, 60), true);
    snprintf(k, sizeof(k), "x%d", i);
    jsVeld(o, "fx", prefs.getString(k, "").c_str(), true);
    o += '}';
  }
  prefs.end();
  o += ']';
  return o;
}
void apiPlanLijst() { rtcPad = 7; stuurJson(bouwPlan()); }

// Alles wat de app bij het openen nodig heeft in één antwoord (13 dec): de webserver helpt maar één verbinding
// tegelijk, dus vier aparte vragen achter elkaar maakten het laden traag en gevoelig voor haperingen.
void apiStart() {
  rtcPad = 1;
  String o;
  o.reserve(9000);
  o += "{\"s\":";
  o += bouwStatus();
  o += ",\"eigen\":";
  o += bouwEigen();
  o += ",\"fav\":";
  o += bouwFav();
  o += ",\"plan\":";
  o += bouwPlan();
  o += '}';
  stuurJson(o);
}

// Nieuw ingepland bericht: modus (1 eenmalig, 2 elke dag, 3 elk jaar), datum JJJJ-MM-DD, tijd UU:MM,
// tekst, kleur, rtttl, duur (seconden). i = -1: eerste vrije plek.
// fx (5.66, mag leeg): "soort,emoji,richting,snelheid,keer,geheim". soort -1 = geen effect; geheim 1 = de app verbergt de tekst.
void apiPlan() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  int i = server.hasArg("i") ? server.arg("i").toInt() : -1;
  if (i < 0) for (i = 0; i < MAX_PLAN && plan[i].modus != P_UIT; i++) {}
  if (i >= MAX_PLAN) { stuurFout("vol"); return; }
  int m = server.arg("modus").toInt(), j = 0, ma = 0, d = 0, u = 0, mi = 0;
  String tekst = server.arg("tekst");
  tekst.trim();
  if (m < P_EENMALIG || m > P_ELKE_WEEK || !tekst.length() ||
      sscanf(server.arg("datum").c_str(), "%d-%d-%d", &j, &ma, &d) != 3 ||
      sscanf(server.arg("tijd").c_str(), "%d:%d", &u, &mi) != 2 || ma < 1 || ma > 12 || d < 1 || d > 31 || u < 0 || u > 23 || mi < 0 || mi > 59) {
    stuurFout("klopt niet");
    return;
  }
  char k[5];
  prefs.begin("plan", false);
  snprintf(k, sizeof(k), "t%d", i);
  bool ok = bewaarTekst(prefs, k, kortUtf8(tekst, 400));  // 100 tekens; een emoji is 4 bytes
  snprintf(k, sizeof(k), "k%d", i);
  ok = ok && bewaarTekst(prefs, k, server.arg("kleur").substring(0, 11));
  snprintf(k, sizeof(k), "r%d", i);
  ok = ok && bewaarTekst(prefs, k, server.arg("rtttl").substring(0, MAX_MELODIE));
  snprintf(k, sizeof(k), "x%d", i);
  ok = ok && bewaarTekst(prefs, k, server.arg("fx").substring(0, 23));
  snprintf(k, sizeof(k), "d%d", i);
  if (ok && !prefs.putInt(k, server.arg("duur").toInt())) { ok = false; opslagFoutTotaal++; }
  prefs.end();
  if (ok) {
    Plan oud = plan[i];
    plan[i] = {(uint8_t)m, (uint16_t)j, (uint8_t)ma, (uint8_t)d, (uint8_t)u, (uint8_t)mi};
    ok = bewaarPlanModus(i);
    if (!ok) plan[i] = oud;
  }
  if (!ok) { stuurFout(GEHEUGEN_VOL); return; }
  String o = "{\"ok\":1";
  jsGetal(o, "i", i, true);
  o += '}';
  stuurJson(o);
}

void apiPlanWis() {
  int i = server.arg("i").toInt();
  if (i < 0 || i >= MAX_PLAN) { stuurFout("onbekende plek"); return; }
  plan[i].modus = P_UIT;
  bewaarPlanModus(i);
  stuurOk();
}

// Elke minuut: is er een ingepland bericht voor nu? Staat de lichtkrant op dat moment uit, dan wordt hij overgeslagen.
// Behalve een eenmalig bericht met een effect of geheim (een verrassing): dat komt tot 12 uur later alsnog.
void controleerPlanning() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  if (!tijdGeldig()) return;
  time_t nu = time(nullptr);
  struct tm t;
  localtime_r(&nu, &t);
  int sleutel = t.tm_yday * 1440 + t.tm_hour * 60 + t.tm_min;
  if (sleutel == laatstePlanMinuut) return;
  laatstePlanMinuut = sleutel;
  for (int i = 0; i < MAX_PLAN; i++) {
    const Plan &p = plan[i];
    if (p.modus == P_UIT) continue;
    char k[5];
    bool inhalen = false;
    if (p.modus == P_EENMALIG) {
      struct tm g = {};
      g.tm_year = p.jaar - 1900; g.tm_mon = p.maand - 1; g.tm_mday = p.dag; g.tm_hour = p.uur; g.tm_min = p.minuut; g.tm_isdst = -1;
      long teLaat = (long)(nu - mktime(&g));
      if (teLaat >= 60 && teLaat < 12 * 3600) {
        snprintf(k, sizeof(k), "x%d", i);
        prefs.begin("plan", true);
        inhalen = prefs.getString(k, "").length() > 0;
        prefs.end();
      }
    }
    if (!inhalen && (p.uur != t.tm_hour || p.minuut != t.tm_min)) continue;
    bool weekdag = false;
    if (p.modus == P_ELKE_WEEK) {
      struct tm g = {};
      g.tm_year = p.jaar - 1900; g.tm_mon = p.maand - 1; g.tm_mday = p.dag; g.tm_hour = 12;
      mktime(&g);  // vult de weekdag in
      weekdag = g.tm_wday == t.tm_wday;
    }
    bool nuDoen = inhalen || p.modus == P_ELKE_DAG || weekdag ||
                  (p.modus == P_ELK_JAAR && p.maand == t.tm_mon + 1 && p.dag == t.tm_mday) ||
                  (p.modus == P_EENMALIG && p.jaar == t.tm_year + 1900 && p.maand == t.tm_mon + 1 && p.dag == t.tm_mday);
    if (!nuDoen) continue;
    prefs.begin("plan", true);
    snprintf(k, sizeof(k), "t%d", i);
    String tekst = prefs.getString(k, "");
    snprintf(k, sizeof(k), "k%d", i);
    String kleur = prefs.getString(k, "#ffffff");
    snprintf(k, sizeof(k), "r%d", i);
    String rtttl = prefs.getString(k, "");
    snprintf(k, sizeof(k), "d%d", i);
    long duur = prefs.getInt(k, 60);
    snprintf(k, sizeof(k), "x%d", i);
    String fx = prefs.getString(k, "");
    prefs.end();
    Serial.printf("Ingepland bericht %d: %s\n", i, tekst.c_str());
    if (p.modus == P_EENMALIG) { plan[i].modus = P_UIT; bewaarPlanModus(i); }  // eerst wissen: nooit twee keer
    startBericht(tekst, kleur.c_str(), rtttl.c_str(), duur);
    int soort = -1, emo = 255, richting = 0, snelheid = 2, keer = 1;
    sscanf(fx.c_str(), "%d,%d,%d,%d,%d", &soort, &emo, &richting, &snelheid, &keer);
    if (soort >= 0 && soort < EF_AANTAL)
      startEffect(soort, emo >= 0 && emo < EMOJI_AANTAL ? emo : 255, constrain(keer, 1, 10), richting & 7, constrain(snelheid, 1, 3));
  }
}

// Testmelding: soort = a0, mmt, a1, brw, pol (standaard a1). Telt niet mee voor "vandaag".
// Testmelding laten zien (gebruikt door de app en door de afstandsbediening via ntfy)
void doeTest(const String &soort) {
  Melding m;
  memset(&m, 0, sizeof(m));
  Serial.printf("App: test %s ontvangen (%lu s na start)\n", soort.c_str(), (unsigned long)(millis() / 1000));
  m.dienst = D_AMBU;
  strcpy(m.prio, "A1");
  strcpy(m.plaats, "DEN BOSCH");
  strcpy(m.eenheden, "21-102");
  strcpy(m.omschrijving, "TESTMELDING");
  if (soort == "a0") { strcpy(m.prio, "A0"); m.crit = true; strcpy(m.omschrijving, "TEST REANIMATIE"); }
  else if (soort == "mmt") { m.dienst = D_MMT; strcpy(m.eenheden, "LL3"); strcpy(m.plaats, "ROSMALEN"); strcpy(m.omschrijving, "TEST LIFELINER"); }
  else if (soort == "brw") { m.dienst = D_BRW; strcpy(m.prio, "P1"); strcpy(m.eenheden, "TS-101"); strcpy(m.omschrijving, "TEST BRAND WONING"); }
  else if (soort == "pol") { m.dienst = D_POL; strcpy(m.prio, "P1"); strcpy(m.eenheden, "PERSINFORMATIE"); strcpy(m.omschrijving, "TEST POLITIE"); }
  char t[6] = "00:00";
  if (tijdGeldig()) {
    time_t nu = time(nullptr);
    struct tm tt;
    localtime_r(&nu, &tt);
    snprintf(t, sizeof(t), "%02d:%02d", tt.tm_hour, tt.tm_min);
  }
  strcpy(m.tijd, t);
  if (soort == "grip") {
    m.dienst = D_BRW; strcpy(m.prio, "P1"); m.grip = 1; strcpy(m.eenheden, "TS 21-2031");
    strcpy(m.omschrijving, "GRIP 1 TEST ZEER GROTE BRAND");
  }
  m.rang = rangVan(m.dienst, m.prio, m.crit, m.grip);
  m.sleutel = millis();
  m.rit = 900000000UL + (millis() % 99999999UL);  // eigen ritnummer: een test wordt nooit met iets samengevoegd
  xSemaphoreTake(slot, portMAX_DELAY);
  testBezig = true;  // een test telt niet mee en geeft geen pushbericht
  if (soort == "update") {
    // UPDATE-test: eerst een A2, daarna hetzelfde incident als A1 met een tweede eenheid
    strcpy(m.prio, "A2"); strcpy(m.omschrijving, "TEST UPDATE"); m.rang = rangVan(m.dienst, m.prio, false);
    nieuweMelding(m);
    strcpy(m.prio, "A1"); strcpy(m.eenheden, "21-108"); m.rang = rangVan(m.dienst, m.prio, false);
    nieuweMelding(m);
  } else nieuweMelding(m);
  testBezig = false;
  xSemaphoreGive(slot);
}
void apiTest() {
  doeTest(server.arg("soort"));
  stuurOk();
}

// ---------- extra's (versie 5.0)

// Dagoverzicht voor de app: vandaag, de 7 dagen ervoor en de jaarteller met records.
void jsDag(String &o, const DagTelling &d) {
  o += '{';
  jsGetal(o, "d", d.datum, false);
  jsGetal(o, "tot", d.tot, true);
  jsGetal(o, "ambu", d.dienst[D_AMBU], true);
  jsGetal(o, "brw", d.dienst[D_BRW], true);
  jsGetal(o, "pol", d.dienst[D_POL], true);
  jsGetal(o, "mmt", d.dienst[D_MMT], true);
  jsGetal(o, "ov", d.dienst[D_MELD], true);
  jsGetal(o, "a0", d.a0, true);
  jsGetal(o, "a1", d.a1, true);
  o += '}';
}
void apiDag() {
  Preferences prefs;  // eigen exemplaar, zie bij "Filter filter"
  xSemaphoreTake(slot, portMAX_DELAY);
  controleerTellingDag();
  DagTelling v = vandaagT;
  JaarTelling j = jaarT;
  xSemaphoreGive(slot);
  DagTelling hist[7];
  memset(hist, 0, sizeof(hist));
  prefs.begin("tel", true);
  if (prefs.getBytesLength("h") == sizeof(hist)) prefs.getBytes("h", hist, sizeof(hist));
  prefs.end();
  String o = "{\"vandaag\":";
  jsDag(o, v);
  o += ",\"dagen\":[";
  bool eerste = true;
  for (int i = 0; i < 7; i++) {
    if (!hist[i].datum) continue;
    if (!eerste) o += ',';
    jsDag(o, hist[i]);
    eerste = false;
  }
  o += "],\"jaar\":{";
  jsGetal(o, "jaar", j.jaar, false);
  jsGetal(o, "mmt", j.mmt, true);
  jsGetal(o, "a1", j.a1, true);
  jsGetal(o, "recA1", j.recA1, true);
  jsGetal(o, "recA1Dag", j.recA1Dag, true);
  jsGetal(o, "recMmt", j.recMmt, true);
  jsGetal(o, "recMmtDag", j.recMmtDag, true);
  o += "}}";
  stuurJson(o);
}
void apiOverzichtNu() {
  char b[100];
  maakOverzicht(b, sizeof(b));
  startBericht(b, "#ffaa3c", "", 60);
  stuurOk();
}

// Laatste echte melding nog een keer op het scherm (telt niet opnieuw mee).
bool doeHerhaal() {
  if (!heeftLaatste) return false;
  xSemaphoreTake(slot, portMAX_DELAY);
  Melding m = laatsteMelding;
  if (heeftHuidig && huidig.sleutel != m.sleutel) inWachtrij(huidig);  // staat hij er nog, dan begint hij gewoon opnieuw (kwam eerst dubbel, 5.54)
  for (int i = 0; i < nWacht; i++)  // wacht hij nog in de rij, dan kwam hij straks nog een keer (5.54)
    if (wacht[i].sleutel == m.sleutel) { wacht[i--] = wacht[--nWacht]; }
  start(m);
  xSemaphoreGive(slot);
  piep(m);
  return true;
}
void apiHerhaal() {
  if (!doeHerhaal()) { stuurFout("nog geen melding"); return; }
  stuurOk();
}

// Hoofdletters en tekens als spatie/streep negeren bij het vergelijken
// "Dit is mijn telefoon": het adres van de telefoon die deze pagina open heeft, onthouden.
void apiTelefoon() {
  String ip = server.client().remoteIP().toString();
  kopie(inst.telIp, ip.c_str(), sizeof(inst.telIp));
  telMacBekend = false;  // bij de volgende controle het MAC-adres van deze telefoon onthouden
  bewaarMac();
  gezienNu();
  bewaarInstellingen();
  if (opslagFoutNu) { stuurFout(GEHEUGEN_VOL); return; }
  String o = "{\"ok\":1";
  jsVeld(o, "ip", inst.telIp, true);
  o += '}';
  stuurJson(o);
}
void apiJarigTest() {
  int i = argGetal("n", 0, MAX_JARIG - 1, 0);
  if (i >= nJarig) { stuurFout("geen verjaardag op die plek"); return; }
  jarigBericht(i);
  stuurOk();
}
void apiJarigen() {
  if (server.method() == HTTP_POST) {
    if (!server.hasArg("lijst")) { stuurFout("geen lijst"); return; }
    String l = server.arg("lijst");
    if (l.length() > MAX_JARIG * 48) { stuurFout("lijst te lang"); return; }
    zetJarigen(l);
    if (!bewaarJarigen()) { stuurFout(GEHEUGEN_VOL); return; }
    schermOpnieuw = true;
    stuurOk();
    return;
  }
  String o = "[";
  for (int i = 0; i < nJarig; i++) {
    char d[6];
    snprintf(d, sizeof(d), "%02d-%02d", jarigen[i].d, jarigen[i].m);
    o += i ? ",{" : "{";
    jsVeld(o, "d", d, false);
    jsGetal(o, "j", jarigen[i].j, true);
    jsVeld(o, "n", jarigen[i].n, true);
    o += '}';
  }
  o += ']';
  stuurJson(o);
}
// Weeranimatie bekijken zonder op het weer te wachten: soort = regen, sneeuw, onweer, zon, sterren, wolken,
// mist (of uit), sterkte = 1-3. Staat een minuut op de klok (versie 5.2).
void apiWeerTest() {
  String s = server.arg("soort");
  weerTestTot = 0;
  for (int i = 1; i < WA_AANTAL; i++)
    if (s == WA_NAAM[i]) {
      weerTestSoort = i;
      weerTestSterkte = constrain(server.arg("sterkte").toInt(), 1, 3);
      weerTestTot = millis() + 60000;
      if (!weerTestTot) weerTestTot = 1;
    }
  schermOpnieuw = true;
  stuurOk();
}
void apiVuurwerkTest() { feestTot = millis() + 20000; schermOpnieuw = true; stuurOk(); }
void apiFeest() { startShow(); stuurOk(); }

// ---------- software bijwerken vanuit de app (.bin uit de Arduino IDE), met het update-wachtwoord
bool updateMag = false;
String updateFout;
void updateScherm(const char *t, int procent) {
  scherm->setBrightness8(15);
  scherm->fillScreen(ZWART);
  inMidden(t, 20, 1, DATUM);
  if (procent >= 0) {
    scherm->drawRect(14, 34, 100, 8, DATUM);
    scherm->fillRect(15, 35, procent * 98 / 100, 6, GROEN);
  }
}
bool updateEigen = false;  // otaBezig is door deze upload gezet (en niet door een update vanaf GitHub)
void updateDeel() {
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    updateMag = server.arg("pw") == inst.otaPw;
    updateFout = "";
    if (!updateMag) { updateFout = "verkeerd wachtwoord"; return; }
    if (updateEigen) Update.abort();  // een eerdere upload die nooit is afgemaakt: deze mag gewoon
    else if (updBezig || otaBezig) { updateMag = false; updateFout = "de lichtkrant is zelf al aan het bijwerken, probeer het over een paar minuten opnieuw"; return; }
    updateEigen = otaBezig = true;
    speler.stop();
    updateScherm("UPDATE...", 0);
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) updateFout = Update.errorString();
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (!updateMag || updateFout.length()) return;
    if (Update.write(u.buf, u.currentSize) != u.currentSize) updateFout = Update.errorString();
    static int vorig = -1;
    size_t totaal = server.clientContentLength();  // hele upload, iets meer dan het bestand
    int pr = totaal ? (int)(u.totalSize * 100 / totaal) : 0;
    if (pr != vorig) { updateScherm("UPDATE...", pr); vorig = pr; }
  } else if (u.status == UPLOAD_FILE_END) {
    if (!updateMag || updateFout.length()) return;
    if (!Update.end(true)) updateFout = Update.errorString();
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    if (!updateEigen) return;  // deze upload was al geweigerd: van een update vanaf GitHub blijven we af (5.54)
    updateEigen = false;
    Update.abort();
    updateFout = "afgebroken";
    // Na een afgebroken upload komt updateKlaar() niet meer: hier zelf weer verder (13 dec, codecontrole).
    // Anders bleef de lichtkrant op "UPDATE..." staan en deden scherm en app niets meer.
    otaBezig = false;
    schermOpnieuw = true;
  }
}
void updateKlaar() {
  if (!updateMag || updateFout.length()) {
    if (updateEigen) { updateEigen = otaBezig = false; schermOpnieuw = true; }
    stuurFout(updateFout.length() ? updateFout.c_str() : "mislukt");
    return;
  }
  updateScherm("KLAAR, HERSTART", 100);
  stuurOk();
  delay(500);
  herstartMet("update uit app");
}
// ---------- automatisch bijwerken vanaf GitHub (versie 5.3)
// GitHub zet bij elke nieuwe versie twee bestanden neer: bouw.txt (alleen het bouwnummer) en lichtkrant.bin.
// Is het nummer hoger dan BOUW, dan haalt de feed-taak het .bin-bestand op en zet het in de vrije helft van
// het geheugen. Gaat daarbij iets mis (wifi weg, bestand kapot), dan blijft de oude versie gewoon staan.
// Na de herstart heeft de nieuwe versie 3 minuten "proeftijd": start hij in die tijd opnieuw op (vastgelopen,
// crash, geen wifi), dan zet de ESP32 zelf de vorige versie terug (rollback van de bootloader).
// (updInfo, updVraag, updBezig en updDag staan bovenaan, bij otaBezig)

void updZet(const char *t) {
  TijdNu n = tijdNu();
  if (n.ok) snprintf(updInfo, sizeof(updInfo), "%02d-%02d %02d:%02d %s", n.dag, n.maand, n.uur, n.min, t);
  else kopie(updInfo, t, sizeof(updInfo));
  Serial.printf("Update: %s\n", t);
}

// Haalt een adres op en volgt omleidingen zelf, elke stap met een nieuwe verbinding (versie 5.7). GitHub stuurt eerst
// door naar .../releases/download/... en dan naar een downloadserver op een ander adres; dat liep met de ingebouwde
// omleiding niet goed ("kon niet bij GitHub"). Geeft de statuscode van het laatste adres (200 = goed), of een negatief
// getal bij een verbindingsfout. eind = het laatste adres; body = de tekst (alleen bij 200, mag nullptr zijn).
char updDiag[40] = "";  // bij een fout: welke stap, TLS-fout en grootste vrije geheugenblok
// 5.44: omleidingen mogen alleen naar GitHub zelf (github.com en *.githubusercontent.com), via https
bool githubAdres(const String &u) {
  if (!u.startsWith("https://")) return false;
  int e = u.indexOf('/', 8);
  String h = u.substring(8, e < 0 ? u.length() : e);
  h.toLowerCase();
  return h == "github.com" || h.endsWith(".github.com") || h.endsWith(".githubusercontent.com");
}
int haalGithub(String url, String &eind, String *body) {
  struct TlsVol { TlsVol() { tlsAlles = true; } ~TlsVol() { tlsAlles = false; } } vol;  // bijwerken gaat voor
  int mislukt = 0;
  for (int stap = 0; stap < 5; stap++) {
    WiFiClientSecure veilig;
    veilig.setHandshakeTimeout(15);  // seconden; standaard is dat 120, en zo lang hield een haperende server al ons geheugen vast (5.55)
    // 5.44: het certificaat van GitHub wordt nu echt gecontroleerd (ingebouwde lijst met vertrouwde instanties). Zonder dit kon
    // iemand op het thuisnetwerk zich als GitHub voordoen en een eigen programma laten installeren.
    if (!tijdGeldig()) return -104;  // een certificaat controleren kan alleen met de juiste tijd
    veilig.useBuiltinCACertBundle();
    veilig.setTimeout(15);
    HTTPClient http;       // na de verbinding: wordt eerder opgeruimd
    http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    http.setTimeout(15000);
    http.setUserAgent("lichtkrant");
    const char *kop[] = {"Location"};
    http.collectHeaders(kop, 1);
    dnsVoor(url);
    if (!http.begin(veilig, url)) return -100;
    int code = http.GET();
    feedHartslag = millis();
    if (code < 0) {  // verbinding mislukt: dossier bewaren en één keer opnieuw proberen
      char tl[24] = "";
      int te = veilig.lastError(tl, sizeof(tl));
      snprintf(updDiag, sizeof(updDiag), "s%d tls%d b%dk", stap + 1, te, (int)(ESP.getMaxAllocHeap() / 1024));
      Serial.printf("Update: %s %d (%s)\n", updDiag, code, tl);
      http.end();
      if (++mislukt < 2) { vTaskDelay(pdMS_TO_TICKS(1500)); stap--; continue; }
      return code;
    }
    if (code == 301 || code == 302 || code == 303 || code == 307 || code == 308) {
      String l = http.header("Location");
      http.end();
      if (!l.length() || !githubAdres(l)) return -101;
      url = l;
      continue;
    }
    if (code == 200 && body) *body = http.getString();
    http.end();
    eind = url;
    return code;
  }
  return -102;  // te veel omleidingen
}

// Bouwnummer van de nieuwste versie op GitHub, of -1 als dat niet lukt (updCode = wat er mis ging).
int updCode = 0;
int haalBouwnummer() {
  String eind, t;
  updCode = haalGithub(String(UPDATE_ADRES) + "bouw.txt", eind, &t);
  if (updCode != 200) { Serial.printf("Update: bouw.txt gaf %d\n", updCode); return -1; }
  t.trim();
  if (!t.length() || t.length() >= 8 || !isdigit((unsigned char)t[0])) { updCode = -103; return -1; }
  return t.toInt();
}

void updVoortgang(int nu, int totaal) {
  static int vorig = -1;
  int pr = totaal > 0 ? (int)((int64_t)nu * 100 / totaal) : 0;
  feedHartslag = millis();
  if (pr != vorig) { updateScherm("NIEUWE VERSIE...", pr); vorig = pr; }
}

// Onthouden over herstarten heen (versie 5.17), tegen een update-lus: welke dag er al gekeken is (updDag), welke bouw
// we gingen proberen (pog) en welke bouw door de proeftijd is gevallen (slecht). Een bouw die slecht is, probeert hij
// 's nachts niet nog eens; dat kan alleen met de knop in de app.
int updPog = 0, updSlecht = 0, updGezien = 0;  // updGezien: hoogste bouwnummer dat op GitHub gezien is
void updLeesStatus() {
  Preferences up;
  up.begin("upd", false);
  updDag = up.getInt("dag", -1);
  updPog = up.getInt("pog", 0);
  updSlecht = up.getInt("slecht", 0);
  updVan = up.getInt("van", 0);
  if (updPog > 0 && BOUW < updPog) {  // we draaien nog de oude versie: de nieuwe is teruggedraaid (of nooit gestart)
    updSlecht = updPog;
    updPog = 0;
    up.putInt("slecht", updSlecht);
    up.putInt("pog", 0);
    updSoort = 3;
    snprintf(updUitslag, sizeof(updUitslag), "b%d teruggedraaid naar b%d", updSlecht, (int)BOUW);
    up.putUChar("uits", updSoort);
    up.putString("uit", updUitslag);
  } else if (updPog > 0 && BOUW >= updPog) {  // net bijgewerkt en nog in proeftijd
    updSoort = 1;
    snprintf(updUitslag, sizeof(updUitslag), "b%d in proeftijd (van b%d)", (int)BOUW, updVan);
  } else {  // uitslag van eerder, zoals bewaard
    updSoort = up.getUChar("uits", 0);
    kopie(updUitslag, up.getString("uit", "").c_str(), sizeof(updUitslag));
  }
  updUitslagMs = millis();
  up.end();
}
void updBewaar(const char *sleutel, int w) {
  Preferences up;
  up.begin("upd", false);
  up.putInt(sleutel, w);
  up.end();
}

void autoBijwerken() {
  if (otaBezig) return;  // er loopt al een update via de app
  bool vraag = updVraag;
  if (!vraag) {
    if (!inst.autoUpdate) return;
    TijdNu t = tijdNu();
    if (!t.ok || t.uur != 3 || t.ydag == updDag) return;  // alleen tussen 03:00 en 04:00, één keer
    if (heeftHuidig) return;                               // er staat een melding: straks opnieuw
    updDag = t.ydag;
    updBewaar("dag", updDag);  // ook na een herstart: vannacht niet nog eens
  }
  updBezig = true;
  updVraag = false;
  int nr = haalBouwnummer();
  if (nr < 0) {
    char f[60];
    if (updCode == -104) snprintf(f, sizeof(f), "klok nog niet gezet, later opnieuw");
    else if (updCode == -101) snprintf(f, sizeof(f), "omleiding buiten GitHub geweigerd");
    else snprintf(f, sizeof(f), "GitHub fout %d %s", updCode, updDiag);
    updZet(f);
    updBezig = false;
    return;
  }
  char t[48];
  if (nr > updGezien) updGezien = nr;
  if (nr <= BOUW) {
    snprintf(t, sizeof(t), "al de nieuwste (bouw %d)", BOUW);
    updZet(t);
    updBezig = false;
    return;
  }
  if (!vraag && nr <= updSlecht) {  // deze bouw is eerder teruggedraaid: niet nog eens 's nachts
    snprintf(t, sizeof(t), "bouw %d overgeslagen (eerder mislukt)", nr);
    updZet(t);
    updBezig = false;
    return;
  }
  snprintf(t, sizeof(t), "bouw %d gevonden, bezig...", nr);
  updZet(t);
  // Eerst het echte downloadadres opzoeken (de omleidingen), dan pas het scherm overnemen
  String binAdres;
  int bc = haalGithub(String(UPDATE_ADRES) + "lichtkrant.bin", binAdres, nullptr);
  if (bc != 200) {
    snprintf(t, sizeof(t), "download niet gevonden (fout %d)", bc);
    updZet(t);
    updBezig = false;
    return;
  }
  // scherm en geluid overnemen: loop() stopt met tekenen zodra otaBezig aan staat
  if (otaBezig) { updZet("overgeslagen, er liep een update via de app"); updBezig = false; return; }
  otaBezig = true;
  vTaskDelay(pdMS_TO_TICKS(200));
  speler.stop();
  updateScherm("NIEUWE VERSIE...", 0);

  WiFiClientSecure veilig;
  veilig.setHandshakeTimeout(15);  // seconden; standaard is dat 120, en zo lang hield een haperende server al ons geheugen vast (5.55)
  veilig.useBuiltinCACertBundle();  // 5.44: certificaat controleren (tijd is al gecontroleerd door haalGithub hierboven)
  veilig.setTimeout(20);
  httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  httpUpdate.rebootOnUpdate(false);
  httpUpdate.onProgress(updVoortgang);
  dnsVoor(binAdres);
  tlsAlles = true;
  t_httpUpdate_return r = httpUpdate.update(veilig, binAdres);
  tlsAlles = false;
  feedHartslag = millis();
  if (r == HTTP_UPDATE_OK) {
    // Nu pas bewaren welke bouw we proberen (5.54). Dat gebeurde voor het downloaden: viel de stroom dan uit, dan leek de nieuwe versie
    // teruggedraaid en haalde hij hem nooit meer vanzelf op.
    updBewaar("van", BOUW);
    updBewaar("pog", nr);
    snprintf(t, sizeof(t), "bouw %d erop gezet, herstart", nr);
    updZet(t);
    updateScherm("KLAAR, HERSTART", 100);
    vTaskDelay(pdMS_TO_TICKS(800));
    herstartMet("update");
  }
  snprintf(t, sizeof(t), "mislukt (%d), oude versie blijft", httpUpdate.getLastError());
  updZet(t);
  Serial.println(httpUpdate.getLastErrorString());
  updBezig = false;
  otaBezig = false;
  schermOpnieuw = true;
}

// Noodknop (5.18): terug naar de vorige versie, die nog in de andere helft van het geheugen staat.
// Daarna haalt hij de versie die je net verliet 's nachts niet meer vanzelf op.
void apiTerug() {
  if (!Update.canRollBack()) { stuurFout("geen vorige versie beschikbaar"); return; }
  stuurOk();
  delay(300);
  updBewaar("slecht", max(BOUW, updGezien));
  updBewaar("pog", 0);
  if (Update.rollBack()) herstartMet("terug naar vorige versie");
  herstartMet("terug mislukt");
}

void apiUpdateZoek() {
  if (WiFi.status() != WL_CONNECTED) { stuurFout("geen wifi"); return; }
  updVraag = true;
  kopie(updInfo, "bezig met kijken...", sizeof(updInfo));
  stuurOk();
}

// Proeftijd van een nieuwe versie (zie boven). Arduino keurt een nieuwe versie normaal meteen goed;
// met verifyRollbackLater() doen we dat zelf, pas na 3 minuten goed draaien met wifi en een werkende feed-taak.
// (verifyRollbackLater() staat in Proeftijd.cpp, los van deze schets)
void proefperiode() {
  static bool klaar = false;
  if (klaar) return;
  if (millis() < 3UL * 60 * 1000 || WiFi.status() != WL_CONNECTED || verstreken(millis(), feedHartslag) > 60000) return;
  klaar = true;
  if (updPog > 0 && BOUW >= updPog) {  // proeftijd gehaald
    updPog = 0;
    updBewaar("pog", 0);
    updSoort = 2;
    snprintf(updUitslag, sizeof(updUitslag), "b%d goedgekeurd (van b%d)", (int)BOUW, updVan);
    updUitslagMs = millis();
    Preferences up;
    up.begin("upd", false);
    up.putUChar("uits", updSoort);
    up.putString("uit", updUitslag);
    up.end();
  }
  const esp_partition_t *p = esp_ota_get_running_partition();
  esp_ota_img_states_t st;
  if (p && esp_ota_get_state_partition(p, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY) {
    esp_ota_mark_app_valid_cancel_rollback();
    Serial.println("Update: nieuwe versie goedgekeurd (proeftijd voorbij)");
  }
}

// Nieuw update-wachtwoord (het oude is nodig). Geldt meteen voor de app, voor de Arduino IDE na een herstart.
void apiOtaWachtwoord() {
  if (server.arg("oud") != inst.otaPw) { stuurFout("oud wachtwoord klopt niet"); return; }
  String n = server.arg("nieuw");
  if (n.length() < 6 || n.length() >= sizeof(inst.otaPw)) { stuurFout("kies 6 tot 32 tekens"); return; }
  kopie(inst.otaPw, n.c_str(), sizeof(inst.otaPw));
  bewaarInstellingen();
  if (opslagFoutNu) { stuurFout(GEHEUGEN_VOL); return; }
  stuurOk();
}

void apiDiag() {  // GET /api/diag?set=N zet de diagnose-schakelaars (zie diagBits); zonder set: alleen lezen
  if (server.hasArg("set")) {
    diagBits = (uint8_t)(server.arg("set").toInt() & 31);
    Preferences p;
    p.begin("lichtkrant", false);
    p.putUChar("dg", diagBits);
    p.end();
  }
  stuurJson(String("{\"dg\":") + diagBits + "}");
}

void apiHerstart() {
  stuurOk();
  delay(300);
  herstartMet("app");
}
void apiHerstartGezien() {  // 5.60: op Begrepen getikt
  if (herstartStand.n) {
    herstartStand.n = 0;
    herstartTijdOpen = false;
    Preferences hp;
    hp.begin("herstart", false);
    hp.putUShort("nn", 0);
    hp.end();
  }
  stuurOk();
}

// ---------- wifi via de telefoon

void apiWifiScan() {
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_FAILED) {
    WiFi.scanNetworks(true);  // op de achtergrond zoeken; de telefoon vraagt zo nog eens
    stuurJson("{\"bezig\":1}");
    return;
  }
  if (n == WIFI_SCAN_RUNNING) { stuurJson("{\"bezig\":1}"); return; }
  String o = "{\"netwerken\":[";
  int gestuurd = 0;
  for (int i = 0; i < n && gestuurd < 25; i++) {
    String s = WiFi.SSID(i);
    if (!s.length()) continue;
    bool dubbel = false;  // zelfde naam (meerdere zenders): alleen de sterkste
    for (int j = 0; j < n; j++)
      if (j != i && WiFi.SSID(j) == s && (WiFi.RSSI(j) > WiFi.RSSI(i) || (WiFi.RSSI(j) == WiFi.RSSI(i) && j < i))) { dubbel = true; break; }
    if (dubbel) continue;
    if (gestuurd++) o += ',';
    o += '{';
    jsVeld(o, "s", s.c_str(), false);
    jsGetal(o, "r", WiFi.RSSI(i), true);
    jsGetal(o, "o", WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? 1 : 0, true);
    o += '}';
  }
  o += "]}";
  WiFi.scanDelete();
  stuurJson(o);
}

void probeerWifi(const String &ssid, const String &pw, bool stil) {
  nieuwSsid = ssid;
  nieuwPw = pw;
  pogingStil = stil;
  wifiPoging = WP_BEZIG;
  pogingStart = millis();
  if (!stil) Serial.printf("Wifi proberen: %s\n", ssid.c_str());
  if (WiFi.getMode() == WIFI_AP) WiFi.mode(WIFI_AP_STA);  // na de tweede poging stond alleen de eigen wifi aan
  WiFi.disconnect();
  delay(50);
  WiFi.begin(ssid.c_str(), pw.c_str());
  schermOpnieuw = true;
}

void apiWifi() {
  String s = server.arg("ssid");
  s.trim();
  if (!s.length()) { stuurFout("geen netwerknaam"); return; }
  stuurOk();          // eerst antwoorden: de verbinding met de telefoon kan zo even wegvallen
  delay(100);
  probeerWifi(s, server.arg("pw"), false);
}

void apiWifiStatus() {
  String o = "{";
  const char *t = wifiPoging == WP_BEZIG ? "bezig" : wifiPoging == WP_OK ? "ok" : wifiPoging == WP_MISLUKT ? "mislukt" : "geen";
  if (wifiPoging == WP_BEZIG && pogingStil) t = "geen";
  jsVeld(o, "toestand", t, false);
  jsVeld(o, "ssid", wifiSsid.c_str(), true);
  jsVeld(o, "ip", WiFi.localIP().toString().c_str(), true);
  o += '}';
  stuurJson(o);
}

// Onbekend adres. In de instelmodus: alles naar de instelpagina (dan opent die vanzelf op de telefoon).
void nietGevonden() {
  if (apModus && server.hostHeader() != "192.168.4.1") {
    server.sendHeader("Location", "http://192.168.4.1/", true);
    server.send(302, "text/plain", "");
    return;
  }
  server.send(404, "text/plain", "Niet gevonden");
}
void geenIcoon() { server.sendHeader("Cache-Control", "max-age=86400"); server.send(204); }
const Route ROUTES[] = {
  {"/", HTTP_GET, paginaHoofd, nullptr},
  {"/papa", HTTP_GET, paginaHoofd, nullptr},  // dezelfde app; op dit adres laat hij de instellingen weg (5.63)
  {"/api/status", HTTP_GET, apiStatus, nullptr},
  {"/api/start", HTTP_GET, apiStart, nullptr},
  {"/favicon.ico", HTTP_GET, geenIcoon, nullptr},
  {"/api/meldingen", HTTP_GET, apiMeldingen, nullptr},
  {"/api/inst", HTTP_POST, apiInstellingen, nullptr},
  {"/api/bericht", HTTP_POST, apiBericht, nullptr},
  {"/api/bericht/stop", HTTP_POST, apiBerichtStop, nullptr},
  {"/api/badges", HTTP_GET, apiBadges, nullptr},
  {"/api/badges/toon", HTTP_POST, apiBadgeToon, nullptr},
  {"/api/effect", HTTP_POST, apiEffect, nullptr},
  {"/api/effect/stop", HTTP_POST, apiEffectStop, nullptr},
  {"/api/speel", HTTP_POST, apiSpeel, nullptr},
  {"/api/eigen", HTTP_POST, apiEigen, nullptr},
  {"/api/eigen", HTTP_GET, apiEigenLijst, nullptr},
  {"/api/fav", HTTP_GET, apiFavLijst, nullptr},
  {"/api/fav", HTTP_POST, apiFav, nullptr},
  {"/api/plan", HTTP_GET, apiPlanLijst, nullptr},
  {"/api/plan", HTTP_POST, apiPlan, nullptr},
  {"/api/plan/wis", HTTP_POST, apiPlanWis, nullptr},
  {"/api/test", HTTP_POST, apiTest, nullptr},
  {"/api/nood", HTTP_POST, apiNood, nullptr},
  {"/api/nood/test", HTTP_POST, apiNoodTest, nullptr},
  {"/api/nood/stop", HTTP_POST, apiNoodStop, nullptr},
  {"/api/herstart", HTTP_POST, apiHerstart, nullptr},
  {"/api/herstart/gezien", HTTP_POST, apiHerstartGezien, nullptr},
  {"/api/diag", HTTP_GET, apiDiag, nullptr},
  {"/api/wifi/scan", HTTP_GET, apiWifiScan, nullptr},
  {"/api/wifi", HTTP_POST, apiWifi, nullptr},
  {"/api/wifi/status", HTTP_GET, apiWifiStatus, nullptr},
  {"/api/dag", HTTP_GET, apiDag, nullptr},
  {"/api/overzicht", HTTP_POST, apiOverzichtNu, nullptr},
  {"/api/herhaal", HTTP_POST, apiHerhaal, nullptr},
  {"/api/telefoon", HTTP_POST, apiTelefoon, nullptr},
  {"/api/jarig/test", HTTP_POST, apiJarigTest, nullptr},
  {"/api/jarigen", HTTP_ANY, apiJarigen, nullptr},
  {"/api/vuurwerk/test", HTTP_POST, apiVuurwerkTest, nullptr},
  {"/api/weer/test", HTTP_POST, apiWeerTest, nullptr},
  {"/api/feest", HTTP_POST, apiFeest, nullptr},
  {"/api/otapw", HTTP_POST, apiOtaWachtwoord, nullptr},
  {"/api/update", HTTP_POST, updateKlaar, updateDeel},
  {"/api/update/zoek", HTTP_POST, apiUpdateZoek, nullptr},
  {"/api/update/terug", HTTP_POST, apiTerug, nullptr},
};

// ===================================================================== wifi

// Eén keer, zodra er voor het eerst wifi is: draadloos updaten en lichtkrant.local.
void netwerkKlaar() {
  if (netwerkGestart) return;
  netwerkGestart = true;
  ArduinoOTA.setHostname("lichtkrant");
  ArduinoOTA.setPassword(inst.otaPw);  // in de app te veranderen (geldt na herstart)
  ArduinoOTA.onStart([]() {
    otaBezig = true;
    speler.stop();
    scherm->setBrightness8(15);
    scherm->fillScreen(ZWART);
    inMidden("UPDATE...", 28, 1, DATUM);
  });
  ArduinoOTA.onEnd([]() { bewaarReden("update van computer"); inMidden("KLAAR", 40, 1, DATUM); });
  ArduinoOTA.onError([](ota_error_t) { herstartMet("ota-fout"); });
  if (!(diagBits & 8)) {
    ArduinoOTA.begin();  // start ook de naam lichtkrant.local
    MDNS.addService("http", "tcp", 80);
  }
  Serial.print("Telefoon-app: http://lichtkrant.local of http://");
  Serial.println(WiFi.localIP());
}

void startInstelmodus() {
  uint64_t mac = ESP.getEfuseMac();
  snprintf(apNaam, sizeof(apNaam), "Lichtkrant-%02X%02X", (uint8_t)(mac >> 32), (uint8_t)(mac >> 40));
  WiFi.setAutoReconnect(false);  // niet steeds zoeken: dan wordt de eigen wifi onrustig
  WiFi.disconnect();
  WiFi.mode(WIFI_AP_STA);
  delay(100);
  // open netwerk op kanaal 1, alleen zolang er geen wifi is. Eerst starten, dan het adres zetten
  // (zo werkt het ook op esp32-core 4.0; 13 dec: met de oude volgorde was de wifi niet te zien).
  bool apOk = WiFi.softAP(apNaam, nullptr, 1, 0, 4);
  if (!apOk) {  // tweede poging: alleen eigen wifi, zonder het zoeken naar de thuiswifi
    Serial.println("Eigen wifi start niet, tweede poging (alleen AP)");
    WiFi.mode(WIFI_OFF);
    delay(200);
    WiFi.mode(WIFI_AP);
    delay(100);
    apOk = WiFi.softAP(apNaam, nullptr, 1, 0, 4);
  }
  delay(100);
  WiFi.softAPConfig(AP_IP, AP_IP, IPAddress(255, 255, 255, 0));
  Serial.printf("Eigen wifi %s: %s, adres %s, kanaal %d, vrij geheugen %u\n", apNaam, apOk ? "AAN" : "MISLUKT",
                WiFi.softAPIP().toString().c_str(), WiFi.channel(), (unsigned)ESP.getFreeHeap());
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", AP_IP);
  apModus = true;
  apUitOm = 0;
  apVolgendePoging = millis() + 180000;
  schermOpnieuw = true;
  Serial.printf("Instelmodus: verbind met wifi \"%s\" en open http://192.168.4.1\n", apNaam);
}

void stopInstelmodus() {
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  apModus = false;
  apUitOm = 0;
  schermOpnieuw = true;
  Serial.println("Instelmodus uit.");
}

// 5.43: de eigen wifi (instelmodus) staat ook aan als het bewaarde netwerk even weg is (router uit, zwak signaal). Het
// instelscherm vervangt dan de klok; dat is alleen nodig als er nog geen netwerk bewaard is of iemand op de eigen wifi zit.
bool instelschermNodig() { return !wifiSsid.length() || WiFi.softAPgetStationNum() > 0 || (wifiPoging == WP_BEZIG && !pogingStil); }

void wifiStap() {
  uint32_t nu = millis();
  {  // 5.43: bijhouden en stap voor stap herstellen
    bool wel = WiFi.status() == WL_CONNECTED;
    if (wel) {
      if (wifiUit0) {
        uint32_t d = (nu - wifiUit0) / 1000;
        wifiHersteld++;
        if (d > wifiLangsteUitval) wifiLangsteUitval = d;
        wifiUit0 = 0;
        wifiTrap = 0;
      }
    } else {
      if (!wifiUit0) { wifiUit0 = nu ? nu : 1; wifiTrap = 0; }
      uint32_t d = nu - wifiUit0;
      if (!apModus && wifiPoging != WP_BEZIG && wifiSsid.length()) {
        if (wifiTrap == 0 && d > 10000) { wifiTrap = 1; Serial.println("Wifi weg: opnieuw verbinden"); WiFi.reconnect(); }
        else if (wifiTrap == 1 && d > 40000) {
          wifiTrap = 2; Serial.println("Wifi weg: loskoppelen en opnieuw beginnen");
          WiFi.disconnect(false);
          WiFi.begin(wifiSsid.c_str(), wifiPw.c_str());
        } else if (wifiTrap >= 2 && d > 90000UL + (uint32_t)(wifiTrap - 2) * 120000UL) {
          wifiTrap++; Serial.println("Wifi weg: wifi-chip uit en aan");
          WiFi.disconnect(true);
          WiFi.mode(WIFI_OFF);
          delay(300);
          WiFi.mode(WIFI_STA);
          WiFi.setHostname("lichtkrant");
          WiFi.setSleep(false);
          WiFi.setAutoReconnect(true);
          WiFi.begin(wifiSsid.c_str(), wifiPw.c_str());
        }
      }
    }
  }
  if (wifiPoging == WP_BEZIG) {
    // De eerste tel telt niet: dan kan de verbinding met het OUDE netwerk nog 'verbonden' geven, en werd een fout wachtwoord bewaard (5.54)
    if (WiFi.status() == WL_CONNECTED && nu - pogingStart > 1000) {
      wifiSsid = nieuwSsid;
      wifiPw = nieuwPw;
      bewaarWifi();
      wifiPoging = WP_OK;
      WiFi.setAutoReconnect(true);
      netwerkKlaar();
      Serial.printf("Wifi verbonden met %s: %s\n", wifiSsid.c_str(), WiFi.localIP().toString().c_str());
      // in de instelmodus: de eigen wifi nog 2 minuten aan laten (dan kan de telefoon het nog lezen),
      // tenzij er niemand mee verbonden is
      if (apModus) apUitOm = nu + (WiFi.softAPgetStationNum() ? 120000 : 1000);
      toonInfo(I_VERBONDEN, 20000);
    } else if (nu - pogingStart > 20000) {
      wifiPoging = WP_MISLUKT;
      if (pogingStil) {
        wifiPoging = WP_GEEN;
        WiFi.disconnect();
      } else {
        Serial.println("Wifi lukt niet.");
        if (!apModus && wifiSsid.length()) WiFi.begin(wifiSsid.c_str(), wifiPw.c_str());  // terug naar het oude netwerk
        else WiFi.disconnect();
        toonInfo(I_MISLUKT, 10000);
      }
      schermOpnieuw = true;
    }
  }
  if (apModus) {
    if (apUitOm && (int32_t)(nu - apUitOm) >= 0) stopInstelmodus();
    else if (!apUitOm && wifiPoging != WP_BEZIG && wifiSsid.length() && WiFi.softAPgetStationNum() == 0 &&
             (int32_t)(nu - apVolgendePoging) >= 0) {
      // niemand op de eigen wifi: stilletjes het bewaarde netwerk nog eens proberen (router weer aan?)
      apVolgendePoging = nu + 60000;  // 5.43: elke minuut (was 3)
      probeerWifi(wifiSsid, wifiPw, true);
    }
  }
}

// ===================================================================== opstarten

// ===================================================================== buienalarm, weercodes, reanimatieteller, plaatjes en Spotify (5.52)
#include "Extras.h"
#include "Extras2.h"  // foto, welkom thuis, klokkleur, muziekweek en nieuws (5.61)
#include "Yuki.h"     // huisdier Yuki (5.65)
#include "Badges.h"   // versie 5.68: pixelmedailles
#include "Horror.h"   // horrormomenten 's nachts (5.70)
#include "Gast.h"     // gastenportaal (5.82)
#include "SpelHal.h"  // spelletjes (5.84)

// Logfilter (13 dec 02:45): core 4.0 drukt "esp_task_wdt_reset: task not found" af via de ROM-printf,
// BINNEN een kritieke sectie (interrupts uit) en wachtend op de seriële poort: elke regel legt een kern ~5 ms
// stil. Dat gebeurt honderden keren per seconde terwijl de feed wordt opgehaald. Daarom vangen we de
// ROM-uitvoer zelf af: die regels worden alleen geteld (met de taak die ze geeft), al het andere gaat via
// een buffer alsnog naar Serial (vanuit loop()). Alles hier staat in IRAM/DRAM: het kan ook draaien als
// het flashgeheugen even niet leesbaar is.
static DRAM_ATTR char romRij[1024];
static volatile uint16_t romIn = 0, romUit = 0;
static DRAM_ATTR char romRegel[2][100];
static DRAM_ATTR uint8_t romLen[2] = {0, 0};
static DRAM_ATTR const char NIET_GEVONDEN[] = "not found";
static volatile uint32_t wdtRegels = 0;
static volatile TaskHandle_t wdtTaakH = nullptr;
static volatile int wdtKern = -1;
static bool IRAM_ATTR romIsWdt(const char *b, int n) {
  for (int i = 0; i + 9 <= n; i++) {
    int j = 0;
    while (j < 9 && b[i + j] == NIET_GEVONDEN[j]) j++;
    if (j == 9) return true;
  }
  return false;
}
static portMUX_TYPE romSlot = portMUX_INITIALIZER_UNLOCKED;  // beide kernen kunnen tegelijk iets afdrukken
static void IRAM_ATTR romPutc(char c) {
  portENTER_CRITICAL_SAFE(&romSlot);
  int k = xPortGetCoreID() ? 1 : 0;
  if (romLen[k] < sizeof(romRegel[k])) romRegel[k][romLen[k]++] = c;
  if (c == '\n' || romLen[k] >= sizeof(romRegel[k])) {
    if (romIsWdt(romRegel[k], romLen[k])) {
      wdtRegels++;
      wdtTaakH = xTaskGetCurrentTaskHandle();
      wdtKern = k;
    } else {
      {  // 5.48: bewaar de regel ook voor na een crash (alleen leesbare tekens, 79 tekens)
        uint8_t w = rtcRegelN % 3;
        int m = 0;
        for (int i = 0; i < romLen[k] && m < 79; i++) { char c = romRegel[k][i]; if (c >= 32 && c < 127) rtcRegels[w][m++] = c; }
        rtcRegels[w][m] = 0;
        rtcRegelN = rtcRegelN + 1;
      }
      for (int i = 0; i < romLen[k]; i++) {
        uint16_t n = (romIn + 1) % sizeof(romRij);
        if (n == romUit) break;  // buffer vol: rest weggooien
        romRij[romIn] = romRegel[k][i];
        romIn = n;
      }
    }
    romLen[k] = 0;
  }
  portEXIT_CRITICAL_SAFE(&romSlot);
}
void romNaarSerial() {
  while (romUit != romIn) {
    Serial.write(romRij[romUit]);
    romUit = (romUit + 1) % sizeof(romRij);
  }
}

void setup() {
  std::set_new_handler(geheugenVol);  // 5.51
  Serial.begin(115200);
  delay(300);
  Serial.println("\nP2000-lichtkrant start, versie " VERSIE);
  leesHerstart();
  leesCrashDump();
  Serial.printf("Start: %s\n", herstartLaatste);
  if (crashInfo[0]) Serial.printf("Laatste crash: %s\n", crashInfo);
  slot = xSemaphoreCreateMutex();
  logboek.begin();
  koppen.begin();
  recent.begin();
  ambuVak = woordPak(19 * 124 * 2, true);
  laadInstellingen();
  laadJarigen();
  laadPlanning();
  laadTellingen();
  badgesLaad();
  laadLogboek();
  laadSpotify();
  laadStat();
  updLeesStatus();
  if (!inst.pushTopic[0]) {  // eigen, moeilijk te raden onderwerp voor de bediening onderweg
    snprintf(inst.pushTopic, sizeof(inst.pushTopic), "lichtkrant-%08lx%04lx", (unsigned long)esp_random(), (unsigned long)(esp_random() & 0xffff));
    bewaarInstellingen();
  }

  HUB75_I2S_CFG::i2s_pins pins = {R1_PIN, G1_PIN, B1_PIN, R2_PIN, G2_PIN, B2_PIN, A_PIN, B_PIN,
                                  C_PIN,  D_PIN,  E_PIN,  LAT_PIN, OE_PIN, CLK_PIN};
  HUB75_I2S_CFG cfg(PANEEL_BREED, PANEEL_HOOG, PANEEL_KETEN, pins);
  cfg.clkphase = false;
  cfg.setPixelColorDepthBits(5);  // minder kleurdiepte = meer geheugen over voor wifi (genoeg voor tekst)
  dma = new MatrixPanel_I2S_DMA(cfg);
  if (!dma->begin()) Serial.println("FOUT: paneel start niet (geheugen?)");
  scherm = new Scherm128(dma, KETTING_OMGEKEERD, ONDER_GEDRAAID);
  scherm->maakMasker();  // welke punten tekst zijn (5.72): in het woordgeheugen, zo vroeg mogelijk
  scherm->setTextWrap(false);
  zetDienstKleuren();
  WIT = scherm->color565(255, 255, 255);
  GRIJS = scherm->color565(150, 150, 150);
  ZWART = 0;
  ROOD = scherm->color565(255, 0, 0);
  zetKlokKleuren();
  GROEN = scherm->color565(40, 220, 90);
  GEEL = scherm->color565(255, 200, 0);
  // striping: {kleur auto, baan boven, baan onder}; zelfde waarden als STRIP_NL in de telefoon-app
  // kleuren naar de officiële OOV-striping (2019, voorbeeld van 10 dec): politie en ambulance blauw + rood (10 dec: rood)
  const uint8_t SK[3][3][3] = {{{255, 255, 255}, {0, 50, 160}, {220, 20, 30}},   // politie: wit, blauw, rood (10 dec)
                               {{255, 220, 0}, {0, 50, 160}, {220, 20, 30}},    // ambulance: geel, blauw, rood
                               {{194, 14, 26}, {255, 255, 255}, {0, 75, 143}}};  // brandweer: rood, wit, blauw (kleuren uit eigenaars voorbeeld)
  for (int d = 0; d < 3; d++)
    for (int i = 0; i < 3; i++) STRIP[d][i] = scherm->color565(SK[d][i][0], SK[d][i][1], SK[d][i][2]);
  scherm->setBrightness8(inst.helderMelding);  // opstartscherm goed leesbaar
  scherm->fillScreen(ZWART);
  if (inst.zelftestAan) zelftest();
  if (inst.opstartAnim) opstartAnimatie();

  speler.begin(ZOEMER_PIN);
  speler.volume(inst.volume);
  strcpy(bericht.kleur, "#ffc800");

  WiFi.persistent(false);  // wifi-gegevens alleen in onze eigen opslag bewaren
  WiFi.setHostname("lichtkrant");
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t info) {  // loopt in de wifi-taak: alleen getallen zetten
    wifiVerloren++;
    wifiLaatsteReden = info.wifi_sta_disconnected.reason;
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  // bij meerdere routers/versterkers met dezelfde naam: de sterkste kiezen (standaard is de eerst gevonden)
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  WiFi.setSleep(false);  // wifi niet laten dutten: de app laadt dan veel sneller (hij hangt toch aan de stroom)
  bool verbonden = false;
  if (wifiSsid.length()) {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(wifiSsid.c_str(), wifiPw.c_str());
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
      tekenVerbinden(wifiSsid.c_str(), millis() - t0, 20000);
      delay(100);
    }
    verbonden = WiFi.status() == WL_CONNECTED;
  } else {
    Serial.println("Nog geen wifi ingesteld.");
  }
  configTzTime(TIJDZONE, NTP_SERVER);
  if (verbonden) {
    netwerkKlaar();
    toonInfo(I_VERBONDEN, 12000);
  } else {
    if (wifiSsid.length()) Serial.println("Wifi lukt niet: instelmodus.");
    startInstelmodus();
  }

  const char *kopjes[] = {"If-None-Match"};
  server.collectHeaders(kopjes, 1);
  zetRoutes(server, ROUTES);
  zetRoutes(server, ROUTES_GAST);
  zetRoutes(server, ROUTES_SPEL);
  extrasRoutes();  // versie 5.52
  yukiRoutes();    // versie 5.65
  horrorRoutes();  // versie 5.70
  server.onNotFound(nietGevonden);
  server.begin();

  // Waakhonden (13 dec). De loop-waakhond gaat uit: op esp32-core 4.0 herstartte die de lichtkrant als een
  // telefoon de app laadde (loop() wacht dan even op het netwerk). Vastlopers vangt bewaak() op.
  // disableCore0WDT() lukt op core 4.0 niet: de waakhond van CPU 0 blijft daar aan (hooguit een foutregel).
  // Dat is geen probleem, want de feed-taak laat CPU 0 nu steeds even vrij (zie haalOp). Op oudere cores zet
  // hij die waakhond wel uit; de feed-taak heeft dan zijn eigen bewaking (feedHartslag in bewaak()).
  disableCore0WDT();
  disableLoopWDT();
  // Regels "esp_task_wdt_reset: task not found" (13 dec, duizenden) komen via de ROM-printf; esp_log_level_set
  // houdt ze niet tegen. romPutc (hierboven) vangt ze af en telt ze; de "Meting:"-regel laat elke 10 s zien
  // hoeveel en van welke taak. Andere ROM-tekst gaat via een buffer gewoon naar de seriële monitor.
  esp_log_level_set("task_wdt", ESP_LOG_NONE);
  esp_rom_install_channel_putc(1, romPutc);
  xTaskCreatePinnedToCore(feedTaak, "feed", 12288, nullptr, 1, &feedHandle, 0);
}

// ---------- herstartreden bewaren (versie 5.15): na een herstart staat in de app waarom
const char *resetNaam() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "stroom aan";
    case ESP_RST_SW: return "software";
    case ESP_RST_PANIC: return "crash";
    case ESP_RST_INT_WDT: return "waakhond int";
    case ESP_RST_TASK_WDT: return "waakhond taak";
    case ESP_RST_WDT: return "waakhond";
    case ESP_RST_BROWNOUT: return "spanning te laag";
    case ESP_RST_DEEPSLEEP: return "slaap";
    case ESP_RST_EXT: return "reset-knop";
    default: return "onbekend";
  }
}
void bewaarReden(const char *reden) {
  char r[64];
  snprintf(r, sizeof(r), "%s hp%uk min%uk bl%uk up%um", reden, (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMinFreeHeap() / 1024),
           (unsigned)(ESP.getMaxAllocHeap() / 1024), (unsigned)(millis() / 60000));
  kopie(rtcReden, r, sizeof(rtcReden));  // 5.60: eerst hier, want als het geheugen op is, lukt bewaren in NVS niet meer
  Preferences hp;
  hp.begin("herstart", false);
  hp.putString("laatste", r);
  hp.end();
}
void herstartMet(const char *reden) {
  bewaarReden(reden);
  delay(100);
  ESP.restart();
}
// 5.42: de chip schrijft bij een crash een coredump in de eigen partitie (min_spiffs heeft 64 kB "coredump"). Hier lezen we
// daaruit het adres waar het misging (pc), de terugkeeradressen (bt) en de taak. Met lichtkrant.elf van dezelfde bouw
// (staat bij de release) is dat met addr2line om te zetten in regels code: tools/crash-decode.sh.
// 5.51: "new" kreeg geen geheugen. Vroeger brak de chip dan meteen af (crash). Meestal houdt een beveiligde verbinding het
// geheugen maar even bezet: wachten en opnieuw proberen. Lukt het na 8 s nog niet, dan netjes herstarten met een reden.
void geheugenVol() {
  static uint32_t begin = 0, laatst = 0;
  uint32_t nu = millis();
  if (nu - laatst > 1000) begin = nu;
  laatst = nu;
  ruimDodeVerbindingen(true);  // 5.55: vaak zit het geheugen vast in verbindingen van een telefoon die weg is
  if (nu - begin > 20000) {
    static bool al = false;
    if (al) ESP.restart();  // ook het bewaren van de reden lukt niet meer
    al = true;
    herstartMet("geheugen op");
  }
  vTaskDelay(pdMS_TO_TICKS(20));
}
void leesCrashDump() {
  Preferences hp;
  hp.begin("herstart", false);
  if (esp_core_dump_image_check() == ESP_OK) {
    esp_core_dump_summary_t *sm = (esp_core_dump_summary_t *)malloc(sizeof(esp_core_dump_summary_t));
    if (sm) {
      memset(sm, 0, sizeof(*sm));
      if (esp_core_dump_get_summary(sm) == ESP_OK) {
        char b[220];
        int n = snprintf(b, sizeof(b), "b%d %.15s e=%.8s pc=%08x", (int)BOUW, sm->exc_task, (const char *)sm->app_elf_sha256, (unsigned)sm->exc_pc);
#ifdef __XTENSA__
        n += snprintf(b + n, sizeof(b) - n, " c=%u v=%08x", (unsigned)sm->ex_info.exc_cause, (unsigned)sm->ex_info.exc_vaddr);
#endif
        n += snprintf(b + n, sizeof(b) - n, " bt=");
        for (uint32_t i = 0; i < sm->exc_bt_info.depth && i < 12 && n < (int)sizeof(b) - 10; i++)
          n += snprintf(b + n, sizeof(b) - n, "%s%08x", i ? "," : "", (unsigned)sm->exc_bt_info.bt[i]);
        hp.putString("cd", b);
      }
      free(sm);
    }
    esp_core_dump_image_erase();  // gelezen: opruimen, zodat een volgende crash weer ruimte heeft
  }
  for (int i = 0; i < 3; i++) rtcRegels[i][79] = 0;  // het RTC-geheugen is na het inschakelen willekeurig: altijd afsluiten
  if (esp_reset_reason() == ESP_RST_POWERON || esp_reset_reason() == ESP_RST_BROWNOUT) { memset((void *)rtcRegels, 0, sizeof(rtcRegels)); rtcRegelN = 0; }
  if (rtcRegelN > 0 && esp_reset_reason() == ESP_RST_PANIC) {  // laatste regels van de chip zelf (5.48)
    String c0 = hp.getString("cd", "");
    char m[120] = "";
    for (int i = 0; i < 3; i++) {
      int w = (rtcRegelN - 1 - i + 300) % 3;
      if (rtcRegels[w][0] && strlen(m) + strlen(rtcRegels[w]) + 3 < sizeof(m)) { if (m[0]) strcat(m, "|"); strcat(m, rtcRegels[w]); }
    }
    if (m[0]) { c0 += " msg="; c0 += m; if (c0.length() > 210) c0 = c0.substring(0, 210); hp.putString("cd", c0); }  }
  memset((void *)rtcRegels, 0, sizeof(rtcRegels));
  rtcRegelN = 0;
  String c = hp.getString("cd", "");
  hp.end();
  kopie(crashInfo, c.c_str(), sizeof(crashInfo));
}
void leesHerstart() {  // bij het opstarten: wat gebeurde er, en bewaar het in het logboek
  Preferences hp;
  hp.begin("herstart", false);
  String l = hp.getString("laatste", "");
  rtcReden[sizeof(rtcReden) - 1] = 0;
  if (!l.length() && rtcMagie == RTC_MAGIE) l = rtcReden;
  rtcReden[0] = 0;
  String log = hp.getString("log", "");
  char ingang[100];
  snprintf(ingang, sizeof(ingang), "b%d %s%s%s", (int)BOUW, resetNaam(), l.length() ? ": " : "", l.c_str());
  {  // na een crash of waakhond: waar waren lus en feed-taak, hoe lang aan, hoeveel stapel over (RTC-spoor)
    esp_reset_reason_t rr = esp_reset_reason();
    if (rtcMagie == RTC_MAGIE && (rr == ESP_RST_PANIC || rr == ESP_RST_INT_WDT || rr == ESP_RST_TASK_WDT || rr == ESP_RST_WDT)) {
      size_t n = strlen(ingang);
      snprintf(ingang + n, sizeof(ingang) - n, " L%uF%uP%u up%um stk%u/%u", (unsigned)rtcLus, (unsigned)rtcFeed, (unsigned)rtcPad, (unsigned)rtcMinuten,
               (unsigned)rtcStapelLus, (unsigned)rtcStapelFeed);
    }
    rtcMagie = RTC_MAGIE;
    rtcLus = rtcFeed = rtcPad = 0; rtcMinuten = 0; rtcStapelLus = rtcStapelFeed = 99999;
  }
  kopie(herstartLaatste, ingang, sizeof(herstartLaatste));
  String nieuw = String(ingang) + (log.length() ? " | " : "") + log;
  if (nieuw.length() > 150) nieuw = nieuw.substring(0, 150);
  hp.putString("log", nieuw);
  hp.remove("laatste");
  if (log.length()) {  // 5.60: voor de melding in de app; de allereerste start ooit telt niet
    herstartStand.n = hp.getUShort("nn", 0);
    herstartStand.wanneer = hp.getULong("nw", 0);
    kopie(herstartStand.regel, hp.getString("nr", "").c_str(), sizeof(herstartStand.regel));
    uint16_t n = herstartStand.n;
    herstartTijdOpen = herstartErbij(herstartStand, ingang);
    if (herstartStand.n != n) hp.putUShort("nn", herstartStand.n);
    if (herstartTijdOpen) { hp.putString("nr", herstartStand.regel); hp.putULong("nw", 0); }
  }
  hp.end();
  kopie(herstartLog, nieuw.c_str(), sizeof(herstartLog));
}

// Bewaking: opnieuw starten als de feed-taak vastzit, de wifi lang weg is of het geheugen opraakt.
void bewaak() {
  uint32_t nu = millis();
  {  // spoor bijhouden (5.31): minuten aan en kleinste stapelruimte (in bytes) van lus en feed-taak
    static uint32_t vorigeSpoor = 0;
    if (nu - vorigeSpoor >= 10000) {
      vorigeSpoor = nu;
      rtcMinuten = nu / 60000;
      uint32_t a = uxTaskGetStackHighWaterMark(nullptr), b = feedHandle ? uxTaskGetStackHighWaterMark(feedHandle) : 99999;
      if (a < rtcStapelLus) rtcStapelLus = a;
      if (b < rtcStapelFeed) rtcStapelFeed = b;
    }
  }
  if (herstartTijdOpen && tijdGeldig()) {  // 5.60: de klok loopt: nu is bekend wanneer hij opnieuw opstartte
    herstartTijdOpen = false;
    herstartStand.wanneer = time(nullptr) - nu / 1000;
    Preferences hp;
    hp.begin("herstart", false);
    hp.putULong("nw", herstartStand.wanneer);
    hp.end();
  }
  {  // 5.42: is het interne geheugen heel? Een kapotte geheugenlijst (stukje buiten zijn plek geschreven) geeft later een
     // crash op een willekeurige plek, ook in de webserver. Elke 30 s controleren: dan weten we dat dit de oorzaak is,
     // en de herstart gebeurt gecontroleerd met een duidelijke reden in "herstarts".
    static uint32_t vorigeHeap = 0;
    if (nu - vorigeHeap >= 30000) {
      vorigeHeap = nu;
      if (!heap_caps_check_integrity(MALLOC_CAP_INTERNAL, false)) { Serial.println("Geheugenlijst kapot: herstart"); herstartMet("heap kapot"); }
    }
  }
  {
    static uint32_t vorigeRuim = 0;
    if (nu - vorigeRuim >= 1000) { vorigeRuim = nu; ruimDodeVerbindingen(); }
  }
  if (verstreken(nu, feedHartslag) > FEED_VAST_MS) { Serial.println("Feed-taak loopt vast: herstart"); herstartMet("feed-taak vast"); }
  // in de instelmodus of tijdens het wisselen van wifi niet opnieuw starten
  if (WiFi.status() != WL_CONNECTED && !apModus && wifiPoging != WP_BEZIG) {
    if (!wifiWegSinds) wifiWegSinds = nu;
    if (nu - wifiWegSinds > WIFI_WEG_MS) { Serial.println("Wifi al 10 minuten weg: herstart"); herstartMet("wifi 10 min weg"); }
  } else wifiWegSinds = 0;
  static uint32_t krapSinds = 0;  // 5.51: een hele minuut bijna geen bruikbaar geheugen: herstarten
  if (ramVrij() >= 4000) krapSinds = 0;
  else if (!krapSinds) krapSinds = nu | 1;
  else if (nu - krapSinds > 60000) { Serial.println("Geheugen bijna op: herstart"); herstartMet("geheugen op"); }
}

// ===================================================================== hoofdlus

uint32_t vorigeFrame = 0;
int vorigeMinuut = -1;
bool vorigeGeenVerbinding = false;
bool vorigeGeenWifi = false;
Inhoud vorigeInhoud = S_RUST;
WifiPoging vorigePoging = WP_GEEN;

// Meting (13 dec): hoe vaak loopt loop() rond en hoe lang duurt het langst?
// Elke 10 s één regel in de seriële monitor, zodat we zien waarom de app traag is.
// Per onderdeel de langste tijd: 0 ota, 1 app, 2 geluid, 3 wifi, 4 tekenen, 5 wachten op slot
static uint32_t metRondes = 0, metMaxRonde = 0, metStart = 0, metVorige = 0, metDeel[6] = {0};
inline void meetDeel(int i, uint32_t ms) { if (ms > metDeel[i]) metDeel[i] = ms; }
void meetLoop() {
  uint32_t nu = millis();
  if (metVorige) { uint32_t r = nu - metVorige; if (r > metMaxRonde) metMaxRonde = r; }
  metVorige = nu;
  metRondes++;
  if (nu - metStart >= 10000) {
    Serial.printf("Meting: %lu rondes/s, langste ronde %lu ms (ota %lu, app %lu, geluid %lu, wifi %lu, tekenen %lu, slot %lu), "
                  "wdt-regels %lu (taak %s, kern %d), vrij %u\n",
                  (unsigned long)(metRondes * 1000UL / (nu - metStart)), (unsigned long)metMaxRonde,
                  (unsigned long)metDeel[0], (unsigned long)metDeel[1], (unsigned long)metDeel[2],
                  (unsigned long)metDeel[3], (unsigned long)metDeel[4], (unsigned long)metDeel[5],
                  (unsigned long)wdtRegels, wdtTaakH ? pcTaskGetName(wdtTaakH) : "-", wdtKern, ESP.getFreeHeap());
    metStart = nu; metRondes = 0; metMaxRonde = 0; wdtRegels = 0;
    for (int i = 0; i < 6; i++) metDeel[i] = 0;
  }
}

void loop() {
  uint32_t m0 = millis();
  lusHartslag = m0;
  rtcLus = 1;
  if (!(diagBits & 8)) ArduinoOTA.handle();
  if (otaBezig) return;
  uint32_t m1 = millis(); meetDeel(0, m1 - m0);
  rtcLus = 2;
  if (!(diagBits & 4)) server.laatLegeLos();
  rtcPad = 100;
  if (!tlsKrap()) server.handleClient();  // 5.57: een telefoon en een beveiligde verbinding tegelijk haalden het geheugen bijna leeg
  rtcPad = 0;
  spelLus();  // berichten van de telefoons tijdens een spel (5.84)
  uint32_t m2 = millis(); meetDeel(1, m2 - m1);
  rtcLus = 3;
  speelPiep();  // geluid dat de feed-taak heeft aangevraagd
  speler.stap();
  uint32_t m3 = millis(); meetDeel(2, m3 - m2);
  rtcLus = 4;
  wifiStap();
  uint32_t m4 = millis(); meetDeel(3, m4 - m3);
  meetLoop();
  romNaarSerial();
  struct TekenMeter { uint32_t b; ~TekenMeter() { meetDeel(4, millis() - b); } } tekenMeter{m4};

  uint32_t nu = millis();
  if (nu - vorigeFrame < 20u) return;  // 50 beelden per seconde, met een vaste maat zodat schuiven niet hapert (5.62)
  bewaak();
  proefperiode();  // ongeveer 25 keer per seconde tekenen
  vorigeFrame = nu - vorigeFrame < 40u ? vorigeFrame + 20u : nu;

  if (info != I_GEEN && (int32_t)(nu - infoTot) >= 0) { info = I_GEEN; schermOpnieuw = true; }
  if (bericht.actief && bericht.duurMs && verstreken(nu, bericht.start) >= bericht.duurMs) { bericht.actief = false; schermOpnieuw = true; }
  if (tekening.actief && tekening.duurMs && verstreken(nu, tekening.start) >= tekening.duurMs) { tekening.actief = false; schermOpnieuw = true; }
  if (feestTot && (int32_t)(nu - feestTot) >= 0) { feestTot = 0; nieuwjaar = false; showAan = false; vuurRegel1 = vuurRegel2 = nullptr; stopVuurwerk(); schermOpnieuw = true; }

  uint32_t w0 = millis();
  rtcLus = 5;
  xSemaphoreTake(slot, portMAX_DELAY);
  meetDeel(5, millis() - w0);
  // binnen het slot (13 dec, codecontrole): deze passen de dagtellingen aan, en dat doet de feed-taak ook
  nu = millis();  // opnieuw kijken: tijdens het wachten op het slot kan de feed-taak een melding neergezet hebben (5.54)
  controleerPlanning();
  controleerExtra();
  controleerNood(nu);
  controleerDuur();
  // Staat er om middernacht net een melding op het scherm, dan gaat die voor. Het vuurwerk was dan voorbij voor je het zag; nu begint het
  // zodra de meldingen klaar zijn (tot 01:00). Het geheugen van het vuurwerk is zolang vrij (5.56.1).
  if (nieuwjaar && feestTot && !showAan && heeftHuidig && tijdNu().uur == 0) {
    if ((int32_t)(feestTot - millis()) < 60000) feestTot = millis() + 60000;  // na de melding nog minstens een minuut
    stopVuurwerk();
  }
  nu = millis();  // deze kunnen net een bericht of melding gestart hebben
  bool instelNu = apModus && instelschermNodig();
  extrasStap(nu, info == I_GEEN && noodToon < 0 && !heeftHuidig && !instelNu && !feestTot);
  gastStap(nu);  // gasten komen na alles wat hierboven staat (5.82)
  // Wat staat er op het scherm? Volgorde: opstart/wifi-bericht > noodmelding > melding > instelmodus >
  // effect > feest > bui of weercode > plaatje of eigen bericht (het nieuwste) > Spotify op het hele scherm > klok
  Inhoud inhoud = info != I_GEEN ? S_INFO : noodToon >= 0 ? S_NOOD : heeftHuidig ? S_MELDING : instelNu ? S_INSTELMODUS
                : (feestTot || aftelTien()) ? S_FEEST : aftelNu() == 2 ? S_RUST : kaartNu ? S_KAART : gastQr() ? S_QR : spelZichtbaar() ? S_SPEL : gastTekstBezig() ? S_BERICHT : gastFotoBezig() && tekening.actief ? S_TEKENING : gastStem() && gastMag(nu) && !aftelNu() ? S_STEM : tekeningVoor() ? S_TEKENING : bericht.actief ? S_BERICHT : badgeNu(nu) ? S_BADGE
                : muziekVol() ? S_MUZIEK : S_RUST;
  bool alles = schermOpnieuw || inhoud != vorigeInhoud;
  schermOpnieuw = false;
  if (inhoud != vorigeInhoud) rolReset = true;  // rustscherm komt terug: de klok rolt dan niet
  // Een nieuw beeld schuift, lost op of veegt in (5.62). Niet bij alarm of een effect: dat moet meteen zichtbaar zijn.
  if (aftelNu() == 2) yukiStop();  // de laatste minuut staat er niets voor (5.81)
  else yukiStap(nu, inhoud);       // Yuki komt langs, of moet weg (5.77)
  horrorStap(nu, inhoud);  // 5.70: 's nachts af en toe iets engs; een melding gaat altijd voor
  alles = alles || schermOpnieuw;
  schermOpnieuw = false;
  {
    static uint32_t vorigeMelding = 0, vorigBericht = 0;
    static bool eerste = true;
    static int vorigOverzicht = 0;
    bool anderDeel = inhoud == S_RUST && vorigeInhoud == S_RUST && rustFase() != vorigOverzicht;
    vorigOverzicht = rustFase();
    bool verseMelding = heeftHuidig && huidigStart != vorigeMelding;
    bool nieuwBeeld = anderDeel || inhoud != vorigeInhoud || (inhoud == S_MELDING && huidigStart != vorigeMelding) || (inhoud == S_BERICHT && bericht.start != vorigBericht);
    vorigeMelding = huidigStart;
    vorigBericht = bericht.start;
    bool rustig = inhoud == S_RUST || inhoud == S_BERICHT || inhoud == S_MUZIEK || inhoud == S_TEKENING || inhoud == S_KAART ||
                  (inhoud == S_MELDING && !huidig.crit && !huidig.update && !(inst.heli && huidig.dienst == D_MMT));
    // de rol (5.77): een verse gewone melding draait in beeld, ook als de overgangen uit staan
    bool rollen = inst.rol && inhoud == S_MELDING && verseMelding && !huidig.crit && !huidig.update && !(inst.heli && huidig.dienst == D_MMT);
    if (inhoud == S_BERICHT && bericht.stijl) rustig = false;  // de stijl van het bericht is zelf al de overgang
    if (nieuwBeeld) {
      if (inhoud == S_NOOD || (inhoud == S_MELDING && huidig.crit)) stopEffect();
      if (inhoud == S_MELDING && verseMelding) {
        int welke = huidig.crit ? 0 : huidig.dienst == D_MMT ? 1 : huidig.grip ? 2 : -1;
        if (welke >= 0) fxStart(welke);
        if (schaduwVers) alles = true;
      }
      if (rustig && !eerste && (inst.overgang || rollen) && !effectAan && !vuurEff.actief() && !yukiWandelt && vorigeInhoud != S_SPEL && inhoud != S_SPEL && scherm->startSchaduw()) {
        static uint8_t beurt = 0;
        overgangSoort = rollen ? 5 : inst.overgang == 4 ? 1 + beurt++ % 3 : inst.overgang;
        overgangStart = nu | 1;
        overgangVer = 0;
        scherm->houdVast(true);
        alles = true;
      } else stopOvergang();
    }
    eerste = false;
  }
  vorigeInhoud = inhoud;
  felScherm = inhoud != S_RUST && inhoud != S_MUZIEK;
  muziekGroot = inhoud == S_MUZIEK;
  if (inhoud != S_BERICHT && inhoud != S_RUST) scherm->geefBuf();  // strook van een berichtstijl weer vrij (5.68)
  rtcLus = 10 + (uint8_t)inhoud;  // 10 rust, 11 melding, 12 bericht, 13 instelmodus, 14 info, 15 feest, 16 nood, 17 effect, 19 bui/weercode, 20 plaatje, 21 Spotify, 22 Yuki
  if (schaduwVers) alles = true;  // een effect dat net begint: het beeld een keer helemaal in de kopie
  if (!overgangStart || alles) switch (inhoud) {
    case S_INFO:
      if (alles) { if (info == I_VERBONDEN) tekenVerbonden(); else tekenMislukt(); }
      break;
    case S_NOOD:
      tekenNood(nu, alles);
      break;
    case S_MELDING:
      tekenMelding(nu, alles);
      break;
    case S_INSTELMODUS:
      if (alles || wifiPoging != vorigePoging) tekenInstelmodus();
      break;
    case S_BERICHT:
      tekenBericht(nu, alles);
      gastAftelStrook(alles);
      break;
    case S_KAART:
      tekenKaart(nu, alles);
      break;
    case S_TEKENING:
      tekenTekening(alles);
      gastAftelStrook(alles);
      break;
    case S_BADGE:
      tekenBadge(alles);
      break;
    case S_QR:
      tekenGastQr(alles);
      break;
    case S_SPEL:
      tekenSpel(nu, alles);
      break;
    case S_STEM:
      tekenStem(alles);
      break;
    case S_FEEST:
      if (int n = aftelTien()) tekenTien(n, nu, alles || vuurEff.actief() || effectAan);
      else if (showAan) tekenShow(nu, alles);
      else tekenVuurwerk(nu, alles);
      break;
    case S_MUZIEK:
      tekenMuziek(nu, alles);
      break;
    case S_RUST: {
      // rust: alleen opnieuw tekenen als de minuut, de teller of de verbinding verandert
      int minuut = -1;
      if (tijdGeldig()) {
        time_t t = time(nullptr);
        struct tm tt;
        localtime_r(&t, &tt);
        minuut = tt.tm_hour * 60 + tt.tm_min;
      }
      bool gv = geenVerbindingScherm();
      static uint32_t vorigeWissel = 0;
      static uint16_t vorigeWeer = 0;
      static bool vorigeRood = false;
      static int vorigeFase = 0;
      int fase = rustFase();
      uint32_t wissel = millis() / RUST_WISSEL_MS;  // onderste regel wisselt om de 6 seconden
      bool rood = nachtRoodNu();
      // achtergrond (versie 5.2): weer of niets
      static uint8_t vorigeAnim = 255, vorigeSterkte = 0;
      uint8_t sterkte;
      bool nacht;
      uint8_t soort = animSoortNu(sterkte, nacht);
      static uint8_t vorigeThema = 0;
      uint8_t thema = !fase && !rood && inst.achtergrond ? inst.achtergrond + TA_EERSTE - 1 : 0;
      if (thema && (soort == WA_STERREN || soort == WA_ZON)) soort = WA_GEEN;  // regen, sneeuw, wolken en mist gaan eroverheen
      uint8_t wolken = 0;  // bij de skyline en het strand horen de wolken bij de lucht: ze drijven achter de gebouwen langs (5.80)
      if ((thema == TA_SKYLINE || thema == TA_STRAND) && soort == WA_WOLKEN) { wolken = sterkte + 1; soort = WA_GEEN; }
      themaAnim.hemel = taHemelNu(minuut);  // voor de lucht boven de skyline en wat daar leeft
      themaAnim.hemel.wolken = wolken;
      if (mzToon && hoesKleurGoed()) themaAnim.hemel.muziek = (uint32_t)hoesR << 16 | (uint32_t)hoesG << 8 | hoesB;
      bool muziekWissel = muziekBeurt();  // het blok met het nummer komt of gaat, of er speelt iets anders (5.52)
      static bool nieuwsKlaar = false;    // de nieuwskop is voorbij: de gewone regel komt terug (5.61)
      bool nieuwsWissel = nieuwsBeurt(nu, wissel != vorigeWissel) || nieuwsKlaar;
      nieuwsKlaar = false;
      if (nieuwsLoopt() && !alles) wissel = vorigeWissel;  // zolang de kop loopt, wisselt er niets
      if (klokKleurStap(nu)) nieuwsWissel = true;
      static char vorigeAftel[24] = "";
      if (!aftelNu()) aftelTekst[0] = 0;
      bool tik = strcmp(vorigeAftel, aftelTekst);  // het aftellen is een stapje verder (5.81)
      kopie(vorigeAftel, aftelTekst, sizeof(vorigeAftel));
      // in het overzicht (fase 1) staat niets dat om de 6 s of met het weer verandert: dan niet opnieuw tekenen (geen geflikker)
      if (alles || minuut != vorigeMinuut || gv != vorigeGeenVerbinding || geenWifiScherm() != vorigeGeenWifi || (!fase && (wissel != vorigeWissel || weerVersie != vorigeWeer)) ||
          rood != vorigeRood || thema != vorigeThema || soort != vorigeAnim || sterkte != vorigeSterkte || fase != vorigeFase || muziekWissel || nieuwsWissel) {
        controleerTellerDag();
        if (fase != vorigeFase) rolReset = true;  // klok en overzicht wisselen: de letters rollen dan niet
        anim.kies(fase ? WA_GEEN : soort, fase ? 0 : sterkte, nacht);
        vorigeFase = fase;
        themaAnim.kies(thema);
        vorigeThema = thema;
        tekenRust();
        anim.vergeet();
        themaAnim.herstel(scherm, nu, true);
        weerStap(nu, true);
        vorigeMinuut = minuut;
        vorigeGeenVerbinding = gv;
        vorigeGeenWifi = geenWifiScherm();
        vorigeWissel = wissel;
        vorigeWeer = weerVersie;
        vorigeRood = rood;
        vorigeAnim = soort;
        vorigeSterkte = sterkte;
      } else if (bool dp = inst.knipper && (millis() / 500 & 1); !fase && (rolActief || dp != dpUit || tik)) {  // letters rollen: elke ronde alleen de strook opnieuw tekenen tot ze stilstaan
        if (dp != dpUit) { dpUit = dp; rolBand(klokY, klokY + klokH - 1); }
        if (tik) rolBand(onderY, onderY + 6);
        rolBandAan = true;
        tekenRust();
        rolBandAan = false;
        themaAnim.herstel(scherm, nu, false, weerLigt);  // de strook is net opnieuw getekend: de achtergrond er meteen weer achter
        weerStap(nu, false);
      } else { scherm->geefBuf(); weerStap(nu, false); }
      // de lopende regels schrijven ook zwart: daar komt meteen de achtergrond terug
      scherm->voorgrond(true, themaAnim.soort);
      if (mzStaat) muziekRustStap(nu);
      if (nieuwsStap(nu)) nieuwsKlaar = true;
      scherm->voorgrond(false);
      themaAnim.herstel(scherm, nu, false, weerLigt);
      break;
    }
  }
  laagStap(millis());
  yukiTeken(millis());
  vorigePoging = wifiPoging;
  xSemaphoreGive(slot);
  rtcLus = 6;
  regelHelderheid();
}
