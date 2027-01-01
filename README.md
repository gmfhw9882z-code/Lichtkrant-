# P2000-lichtkrant

ESP32 met vier 64x32 HUB75-panelen (128x64) die P2000-meldingen uit de buurt laat zien, met een telefoon-app.

- `03_Lichtkrant/` de schets voor de Arduino IDE (board "ESP32 Dev Module", Partition Scheme "Minimal SPIFFS").
- `telefoon-app/` de app. `maak_pagina.py` pakt `index.html` in tot `03_Lichtkrant/Pagina.h` (eerst eenmalig: `npm ci --prefix tools` en `pip install zopfli==0.4.3`).
- `gast-app/` de pagina voor gasten. `maak_gast.py` pakt `index.html` in tot `03_Lichtkrant/GastPagina.h`.
- `extra-app/` de pagina voor het tekenen en de foto. `maak_extra.py` pakt `index.html` in tot `03_Lichtkrant/Extra.h`.
- `spel-app/` de spelletjespagina. `maak_spel.py` pakt `index.html` in tot `03_Lichtkrant/SpelPagina.h`.
- `p2000-app/` Seinpost, de webapp voor P2000-meldingen. Zie [p2000-app/INSTALLEREN.md](p2000-app/INSTALLEREN.md).
- `iphone-widget/` de widget voor de iPhone. Zie [iphone-widget/INSTALLEREN.md](iphone-widget/INSTALLEREN.md).
- `extra-test/` test het rekenwerk (buien, waarschuwingen, reanimatieteller, Spotify) op een gewone computer.
- `nood-test/` test de noodmeldingen op een gewone computer.
- `tools/` hulpmiddelen, onder andere om de pagina's in te pakken.
- `BEDRADING.md` hoe de panelen aan de ESP32 zitten.

## Versie 5.89: kleiner programma

- Het programma is ongeveer 95 kB kleiner. De lichtkrant doet hetzelfde als in versie 5.88.
- `Weg.cpp` haalt delen van de bibliotheken weg die de lichtkrant nooit gebruikt. Dit werkt met extra linkeropties in `.github/workflows/bouw.yml`.
- Spelletjes: het wachtscherm toont nu ook een nieuwe naam die met dezelfde letter begint als de vorige naam.
- Flappy Yuki: de bovenste buis raakt nu ook. Vroeger vloog Yuki door de onderkant van die buis.
- Op het scherm past nu alles: de stemvraag, de namen bij de reactietest, een score van 10 of meer bij kamertje verhuren, een lange naam in de feestshow en de puntjes bij een noodmelding.
- De app: een geweigerde instelling blokkeert de volgende instellingen niet meer. Het klokvoorbeeld toont geen weerregel meer. `/papa` toont geen lege pagina meer.
- Seinpost: "'s-Hertogenbosch" staat er als "Den Bosch". Een filter op "Den Bosch" vindt ook 's-Hertogenbosch. De teksten verwijzen niet meer naar `/seinpost` op de lichtkrant.
- Widget: een eenheid stopt niet meer halverwege een plaatsnaam.

## Versie 5.88: foto's van gasten en Snake met twee

- Een gast kiest een foto op `/gast`. De foto staat 15 seconden op de lichtkrant, met de naam van de gast.
- Je eigen bewaarde foto en tekeningen blijven staan.
- Er kan een foto van een gast tegelijk klaarstaan.
- Snake met twee: rood tegen blauw. Wie de muur of een slang raakt, verliest.

## Versie 5.87: zes spelletjes erbij

- Vier op een rij, reactietest, Flappy Yuki, kleurenreeks, galgje en zeeslag.
- Flappy Yuki en de kleurenreeks hebben een toplijst.
- Zeeslag: je eigen schepen zie je alleen op je telefoon.

## Versie 5.86: naam verplicht

- Een gast vult eerst een naam in. Daarna kan de gast iets sturen, stemmen of spelen.
- De telefoon onthoudt de naam.

## Versie 5.85: gasten wachten minder

- Staat er niemand voor een gast, dan verschijnt de tekst of animatie meteen.
- "Je bent de volgende" verschijnt alleen als er echt iets voor de gast staat.

## Versie 5.84: spelletjes

- `http://lichtkrant.local/spel`: Snake, Tetris, kruisje rondje en kamertje verhuren. De telefoon is de bediening.
- Snake en Tetris hebben een toplijst met de drie beste scores.
- Een melding, weerwaarschuwing of de QR-code gaat voor: het spel wacht. Tijdens het aftellen naar nieuwjaar stopt het.
- Open de spelletjes vanaf de gastenpagina of in de app via Bericht > Gasten en stemmen.

## Versie 5.83: gastenpagina beter

- Twee tabbladen: Tekst en Animatie. De verzendknop staat direct onder het tekstveld.
- Het voorbeeld gebruikt de letters, plaatjes en bewegingen van de lichtkrant.
- Alle plaatjes, kleuren en stijlen staan in rijen in beeld.
- Een gast leest waarom hij moet wachten en kan met "Annuleer" zijn wens intrekken.
- Staat het portaal uit, dan ziet de gast alleen de uitleg.

## Versie 5.82: gastenportaal

- Gasten op dezelfde wifi openen `http://lichtkrant.local/gast`. Zij zetten teksten en animaties op het scherm en kunnen stemmen.
- Een melding, noodmelding of weerwaarschuwing gaat altijd voor. Wat een gast liet zien stopt en komt daarna terug.
- Oudjaarsavond: onder een gasttekst blijft het aftellen staan. Van 23:58 tot 00:10 wachten de gasten.
- In de app (Bericht > Gasten): QR-code op het scherm, gasten aan of uit, een stemming starten en het gastenboek lezen.
- Het is geen slot: wie het gewone adres kent, kan de hele app openen.

## Versie 5.77: de draaiende rol

- Een nieuwe melding draait in beeld alsof de lichtkrant een rol is: het oude beeld draait boven uit zicht, het nieuwe komt van onderen en veert op zijn plek.
  Dit vervangt het klapbord (splitflap). Uit te zetten in de app: "Rollen bij een melding". Niet bij A0, Lifeliner en updates.

## Versie 5.64: levende achtergronden en meer effecten

- Scherm > Klok: kies een levende achtergrond (aquarium, ruimte, matrixregen, kampvuur, herfst, noorderlicht, zwaailicht, vuurvliegjes, lavalamp of de skyline van Den Bosch met de Sint-Jan). Hij past bij elk klokthema en komt in plaats van het weer op de achtergrond. Bij de skyline kleurt de lucht mee met de echte zon.
- Acht nieuwe kleurthema's (oceaan, ruimte, matrix, vuur, herfst, noorderlicht, politie, vuurvliegje).
- Zeven nieuwe effecten: raket, ufo, vissen, vlinders, waterkringen, matrix en vuur.

## Extra onderdelen

- **Effecten**: vuurwerk, confetti, ballonnen en meer spelen een keer over wat er al op het scherm staat.
- **Alleen geluid als je thuis bent**: kies in de app "Dit is mijn telefoon". Is die de ingestelde tijd niet op de wifi gezien, dan piept er niets.
  Een iPhone moet voor dit netwerk een vast privé-wifi-adres hebben.
- **Verjaardagen**: tot 20 mensen, met aftellen onder de klok en een felicitatie op de dag zelf.
- **Zelf aanpassen**: overgangen tussen schermen, kleuren per dienst, eigen regels onder de klok (met `{25-12}` voor het aantal dagen tot
  die datum) en welk effect bij welk moment hoort.
- **Buienalarm**: regen op komst onder de klok, en kort van tevoren een groot scherm met een grafiek. Bron: [Buienradar](https://www.buienradar.nl).
- **Weerwaarschuwingen**: code geel, oranje en rood van het KNMI, opgehaald via [MeteoAlarm](https://meteoalarm.org).
- **Dagen zonder reanimatie**: telt sinds de laatste A0 of reanimatie in de gekozen plaatsen.
- **Tekenen**: `http://lichtkrant.local/teken`, met 8 bewaarplekken.
- **Foto**: `http://lichtkrant.local/foto`: kies een foto op je telefoon, schuif en zoom tot hij goed staat, en zet hem op het scherm.
- **Welkom thuis**: komt je telefoon na 20 minuten of langer weer op de wifi, dan staat er kort een groet met je naam.
- **Nieuwskoppen**: om de 5 minuten loopt er een kop van de [NOS](https://nos.nl/feeds) onder de klok langs, niet 's nachts en niet als daar iets anders staat.
- **Klok in de kleur van de muziek** en **Jouw muziekweek**: de klok krijgt de kleur van de albumhoes, en op zondag om 12, 17 en 20 uur
  staan je meest gespeelde artiest en nummer van de week op het scherm (alleen op de lichtkrant zelf geteld).
- **Pagina voor een huisgenoot**: `http://lichtkrant.local/papa` is dezelfde app zonder de instellingen (indeling, kleuren, plaatsen, wifi,
  updates): wel berichten, effecten, tekenen, foto, meldingen bekijken, muziek bedienen en geluid. Het is geen slot: wie het gewone
  adres opent, ziet alles.
- **Huisdier Yuki**: af en toe loopt de hond over het scherm heen (klok, skyline, Spotify of je bericht), kijkt je aan, zwaait, springt of
  snuffelt en loopt weer door. Bij regen met paraplu, bij een eigen bericht met een brief. In de app kies je hoe vaak, haar hoofddeksel en
  de kleur van de paraplu, of zet je haar uit.
- **Herstartmelding**: start de lichtkrant vanzelf opnieuw op, dan staat in de app waarom en wanneer, met een knop om de gegevens te kopiëren.
- **Spotify**: welk nummer er speelt: een draaiende plaat, de albumhoes met een voortgangsbalk, om en om, of onder de klok. Het volgende
  nummer staat erbij, de wachtrij kan op het scherm, en in de app zitten vorige, pauze en volgende.
  Kiezen en koppelen gaat in de app (Scherm > Spotify). Daarvoor is nodig: Spotify Premium, een eigen
  app op [developer.spotify.com/dashboard](https://developer.spotify.com/dashboard) met als Redirect URI
  `https://gmfhw9882z-code.github.io/Lichtkrant-/spotify.html`, en de Client ID daarvan. De koppeling verloopt na 6 maanden;
  dan koppel je opnieuw. Er staat geen geheim in de code: de sleutel staat alleen op de lichtkrant zelf.

## Automatisch bijwerken

Bij elke wijziging in `03_Lichtkrant/` bouwt GitHub Actions (`.github/workflows/bouw.yml`) de schets en zet
`lichtkrant.bin` en `bouw.txt` in een nieuwe release. De lichtkrant kijkt elke nacht tussen 03:00 en 04:00 (of
via *Nu op update controleren* in de app) of het bouwnummer hoger is dan het zijne en zet de nieuwe versie er
dan zelf op. Mislukt de download, dan blijft de oude versie staan. Start de nieuwe versie in de eerste
3 minuten opnieuw op, dan zet de ESP32 zelf de vorige versie terug.

`03_Lichtkrant/Bouw.h` bevat `#define BOUW 0`; GitHub vult daar bij het bouwen het nummer in.
