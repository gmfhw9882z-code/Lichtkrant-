# Bedradingsschema lichtkrant (ESP32 + 4 panelen 64x32 P5 in 2x2 = 128x64)

> **Niet fysiek getest.** Opgesteld uit de pinstandaard van de bibliotheek
> ESP32-HUB75-MatrixPanel-DMA (v3.x), het standaard HUB75-stekkerschema, de Tinytronics-pagina
> van de Cailiang 64x32 P5 (SKU 006433) en het standaard 74HCT245-pinschema.
> Controleer de opdruk op jouw panelen en chips voordat je aansluit.

## Panelen ophangen en doorlussen

Vier panelen van 320 x 160 mm in 2x2 = 640 x 320 mm. De **onderste rij hangt 180 graden gedraaid**.
De ketting loopt als een slang, zodat alle kabels tussen de panelen kort zijn:

```
   voorkant gezien:      [ 1 ][ 2 ]     1 en 2 rechtop
                         [ 4 ][ 3 ]     3 en 4 op hun kop (180 graden)

   ESP32 ──► IN 1, UIT 1 ──► IN 2, UIT 2 ──► IN 3, UIT 3 ──► IN 4
```

- Op elk paneel staan pijltjes van IN naar UIT. Volg die, niet links/rechts in deze tekening.
- Bij elk paneel zit een datakabel: daarmee maak je de drie korte verbindingen tussen de panelen. De vierde gebruik je niet (of als reserve).
- Dat de panelen een aparte IN- en UIT-stekker hebben is normaal voor HUB75, maar staat niet op de Tinytronics-pagina. Controleer het als ze binnen zijn.
- Klopt de tafeltest niet (cijfers 1-2-3-4 op de verkeerde plek of op hun kop)? Zet `KETTING_OMGEKEERD` of `ONDER_GEDRAAID` om in de sketch. Bedrading hoeft dan niet anders.
- Schroef de panelen met M3-schroeven op een plaat (MDF of aluminium) van ongeveer 64 x 32 cm.

## Geen E-lijn

Deze panelen zijn 1/16 scan: ze hebben **geen E-lijn**. Op HUB75-panelen is pin 8 vaak **GND**.
Sluit daar dus **niets** van de ESP32 op aan. In de code staat `E_PIN -1`. GPIO 32 blijft vrij (bijvoorbeeld voor de zoemer).

## Twee manieren om aan te sluiten

**Manier 1: rechtstreeks (goedkoopst, eerst proberen).** Tinytronics geeft voor dit paneel een ingangsspanning
van de datapinnen van 3,3 tot 5 V. Dan kan de ESP32 (3,3 V) direct op het paneel. Gebruik de tabel hieronder
maar sla de 74HCT245 over: ESP32-pin rechtstreeks naar de HUB75-pin. Korte draden (onder 20 cm).

**Manier 2: via 2x 74HCT245.** Alleen nodig als manier 1 flikkert, rare kleuren geeft of niet werkt.
De chip maakt van de 3,3 V-signalen nette 5 V-signalen.

## Aansluittabel

| Signaal | ESP32 GPIO | HUB75-pin (IN-stekker paneel 1) |
|---|---|---|
| R1 | 25 | 1 |
| G1 | 26 | 2 |
| B1 | 27 | 3 |
| R2 | 14 | 5 |
| G2 | 12 | 6 |
| B2 | 13 | 7 |
| A | 23 | 9 |
| B | 19 | 10 |
| C | 5 | 11 |
| D | 17 | 12 |
| CLK | 16 | 13 |
| LAT | 4 | 14 |
| OE | 15 | 15 |
| GND | GND (het enige GND-pinnetje van het bordje) | 4 |
| – | niet aansluiten | 8 (E of GND) |

## Op het ESP32-bordje (Tinytronics 003611), in de volgorde van het bordje

Bordje met de antenne naar boven en de USB-aansluiting onder, van voren bekeken (zoals de pinout-tekening).
Dit bordje heeft maar **één GND-pin en één 3V3-pin**; daarom loopt de massa van de sensor en zoemer via het paneel en de klem.

**Linker rij (van boven naar beneden)**

| Pin op het bordje | Draad naar | |
|---|---|---|
| VP (GPIO 36) | – | |
| VN (GPIO 39) | – | |
| EN | – | |
| GP34 | lichtsensor **SIG** | |
| GP35 | – | |
| GP32 | zoemer **rood (+)** | |
| GP33 | – | |
| GP25 | paneel pin **1** (R1) | |
| GP26 | paneel pin **2** (G1) | |
| GP27 | paneel pin **3** (B1) | |
| GP14 | paneel pin **5** (R2) | |
| GP12 | paneel pin **6** (G2) | opstartpin, zie valkuilen |
| GND | paneel pin **4** (GND) | |
| 5.0V | schroefklem **+** | draadje doorknippen, kale kant in de klem |
| GP21 | – | |

**Rechter rij (van boven naar beneden)**

| Pin op het bordje | Draad naar | |
|---|---|---|
| 3V3 | lichtsensor **VCC** | nooit 5V op de sensor |
| GP22 | – | |
| GP19 | paneel pin **10** (B) | |
| GP23 | paneel pin **9** (A) | |
| GP18 | – | |
| GP5 | paneel pin **11** (C) | |
| GP17 | paneel pin **12** (D) | |
| GP16 | paneel pin **13** (CLK) | |
| GP4 | paneel pin **14** (LAT) | |
| GP0 | – | BOOT-pin, vrij laten |
| GP2 | – | |
| GP15 | paneel pin **15** (OE) | |
| GP13 | paneel pin **7** (B2) | |
| TXD | – | |
| RXD | – | |

**Overige massa (GND)**
- Lichtsensor **GND** → paneel pin **16** (GND).
- Zoemer **zwart (-)** → schroefklem **-** (verleng met een doorgeknipt draadje).

Samen 20 draadjes: 13 naar het paneel voor data, 1 GND naar het paneel, 2 voor de stroom, 3 voor de sensor en 2 voor de zoemer (één ervan naar de klem). Paneel pin 8 blijft leeg.

Alleen paneel 1 krijgt draden van de ESP32. De andere panelen krijgen hun signalen via de korte datakabels.

## Zoemer en lichtsensor (voor 03_Lichtkrant)

| Onderdeel | Aansluiting |
|---|---|
| Piëzo-zoemer 35 mm | rode draad (+) naar **GPIO 32**, zwarte draad (-) naar de **schroefklem -** |
| Lichtsensor TEMT6000 | **VCC** naar **3V3**, **GND** naar **paneel pin 16**, **SIG** (of OUT/S) naar **GPIO 34** |

- Gebruik 3V3, **niet** 5V, voor de lichtsensor: GPIO 34 kan maar 3,3 V hebben.
- De sensor moet licht uit de kamer zien, dus niet achter het paneel wegstoppen. Een gaatje in de achterplaat aan de zijkant is genoeg.
- Meer licht = feller scherm. De instellingenpagina toont de sensorwaarde. Geen sensor aangesloten? Zet "Lichtsensor gebruiken" uit.
- De draadjes van de zoemer zijn kort: schuif er een female-female-draad op of soldeer ze vast. Schroef of plak het plaatje van de zoemer (50 mm) tegen de achterplaat; een gaatje erachter maakt hem luider.

## Overzicht voeding (één adapter, besloten 9 dec 13:58)

```
 Adapter (5V 4A) ─► schroefklem ──┬──► paneel 1 (rood +5V, zwart GND)
                                  ├──► paneel 2
                                  ├──► paneel 3
                                  ├──► paneel 4
                                  ├──► ESP32 pin 5.0V (alleen de +)
                                  └──► zoemer zwart (-)
 De GND van de ESP32 gaat naar paneel pin 4; zo is alles via het paneel met de min verbonden.
```

- Elk paneel heeft een eigen voedingskabel (zit in de doos). Draai alle rode draden in elkaar en alle zwarte draden in elkaar, en schroef ze dan vast in de klem (+ en -). Even voorzichtig aan trekken: er mag niets losschieten. Zit het te krap, soldeer de rode draden dan samen aan één dikker draadje (en de zwarte ook).
- Volgens Tinytronics minimaal 2,3 A per paneel bij vol wit; vier panelen op één adapter van 4 A kan alleen omdat de code de helderheid nooit boven **96** van 255 zet en er bijna alleen tekst op zwart staat. Zet `helderMelding` dus nooit hoger.
- Wordt de adapter warm, valt het scherm uit of start de ESP32 steeds opnieuw: dan is de stroom te veel. Zet de helderheid lager op de instellingenpagina en meld het.
- **Tijdens uploaden via USB**: haal de draad van de 5.0V-pin los (GND mag blijven zitten). Na de eerste keer kan uploaden draadloos (OTA), zonder USB.

## Alleen bij manier 2: de 74HCT245

### 74HCT245: vaste aansluitingen (voor BEIDE chips)

```
            ┌────U────┐
   DIR   1 ─┤         ├─ 20  VCC  → 5V
   A1    2 ─┤         ├─ 19  /OE  → GND
   A2    3 ─┤         ├─ 18  B1
   A3    4 ─┤         ├─ 17  B2
   A4    5 ─┤ 74HCT245├─ 16  B3
   A5    6 ─┤         ├─ 15  B4
   A6    7 ─┤         ├─ 14  B5
   A7    8 ─┤         ├─ 13  B6
   A8    9 ─┤         ├─ 12  B7
   GND  10 ─┤         ├─ 11  B8
            └─────────┘
```

| Chip-pin | Naar | Waarom |
|---|---|---|
| 1 (DIR) | 5V | Richting A → B (ESP32 → paneel) |
| 19 (/OE) | GND | Chip altijd aan |
| 20 (VCC) | 5V | Voeding |
| 10 (GND) | GND | Min |
| 100 nF condensator | tussen pin 20 en pin 10, zo dicht mogelijk bij de chip | Ontstoring (aanbevolen, niet in de onderdelenlijst, kost een paar cent) |

De A-kant (pin 2 t/m 9) = ingang vanaf de ESP32. De B-kant (pin 18 t/m 11) = uitgang naar het paneel.
A1 hoort bij B1 (pin 2 → pin 18), A2 bij B2 (pin 3 → pin 17), enzovoort.

### Chip #1: kleuren en klok (snelle signalen)

| Signaal | ESP32 GPIO | 74HCT245 #1 ingang | uitgang | HUB75-pin |
|---|---|---|---|---|
| R1 | 25 | A1 (pin 2) | B1 (pin 18) | 1 |
| G1 | 26 | A2 (pin 3) | B2 (pin 17) | 2 |
| B1 | 27 | A3 (pin 4) | B3 (pin 16) | 3 |
| R2 | 14 | A4 (pin 5) | B4 (pin 15) | 5 |
| G2 | 12 | A5 (pin 6) | B5 (pin 14) | 6 |
| B2 | 13 | A6 (pin 7) | B6 (pin 13) | 7 |
| CLK | 16 | A7 (pin 8) | B7 (pin 12) | 13 |
| LAT | 4 | A8 (pin 9) | B8 (pin 11) | 14 |

### Chip #2: rijselectie en OE

| Signaal | ESP32 GPIO | 74HCT245 #2 ingang | uitgang | HUB75-pin |
|---|---|---|---|---|
| A | 23 | A1 (pin 2) | B1 (pin 18) | 9 |
| B | 19 | A2 (pin 3) | B2 (pin 17) | 10 |
| C | 5 | A3 (pin 4) | B3 (pin 16) | 11 |
| D | 17 | A4 (pin 5) | B4 (pin 15) | 12 |
| OE | 15 | A5 (pin 6) | B5 (pin 14) | 15 |
| (vrij) | – | A6 (pin 7) → GND | B6 niet aansluiten | – |
| (vrij) | – | A7 (pin 8) → GND | B7 niet aansluiten | – |
| (vrij) | – | A8 (pin 9) → GND | B8 niet aansluiten | – |

Ongebruikte ingangen (A6, A7, A8 van chip #2) aan GND, anders kunnen ze gaan "zweven".

## HUB75-stekker van het paneel (2x8, IN-kant)

Pin 1 heeft meestal een driehoekje of vierkant pad.

```
        ┌───────────┐
   R1  1│ ●       ● │2   G1
   B1  3│ ●       ● │4   GND
   R2  5│ ●       ● │6   G2
   B2  7│ ●       ● │8   GND of E: NIET aansluiten
   A   9│ ●       ● │10  B
   C  11│ ●       ● │12  D
  CLK 13│ ●       ● │14  LAT
   OE 15│ ●       ● │16  GND
        └───────────┘
```

## Bekende valkuilen

- **GPIO 12** is een opstartpin van de ESP32: als die bij het opstarten hoog getrokken wordt, start de ESP32 niet. Start hij niet met het paneel aangesloten? Haal de draad van GPIO 12 los, start opnieuw, en meld het.
- **Een of meer panelen blijven donker**: kabel naar dat paneel (UIT van het vorige naar IN) of de voeding van dat paneel.
- **Twee lijnen tegelijk in de lopende-rij-test**: een van de draden A, B, C of D zit los of verkeerd.
- **Pixels verschoven of rafelig**: zet in de code `CLKPHASE` op `true`.
- **Korte draden**: zo kort mogelijk (onder 20 cm), vooral CLK en LAT.
