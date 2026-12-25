# Seinpost: één webapp voor P2000, lichtkrant, pocket en widget

Seinpost is een eigen webapp (PWA, één bestand `index.html`) met:
- **Meldingen**: lijst per dag, eigen filters (plaatsen, regio's, diensten, prioriteit, capcodes, woorden), zoeken, details, delen, Apple Kaarten.
- **Kaart**: meldingen op een OpenStreetMap-kaart (straat uit de tekst, nooit het huisnummer; standaard niet bij ambulance).
- **Melden**: geluid en banner bij een nieuwe melding terwijl de app open staat, systeemmelding via het beginscherm, en ntfy voor de achtergrond.
- **Lichtkrant**: alles wat de lichtkrant-app ook kan, in vijf onderdelen: Bericht (tekst, emoji, kleur, deuntje, duur, inplannen, favorieten), Status (testmeldingen, dagoverzicht, laatste 50 meldingen), Instellingen (helderheid, geluid, geluid per soort, eigen melodieën, plaatsen, striping), Klok (thema's, eigen thema's, weer, verjaardag) en Meer (push, slimme stilte, Siri, back-up, software).
- **Pocket en widget**: widget samenstellen en **naar de widget sturen** (de widget leest zijn instellingen zelf), profiel voor de pocket-lichtkrant.

## 1. Eenmalig: GitHub Pages aanzetten
1. Repo op github.com, tabblad **Actions** > links **Seinpost** > **Run workflow** (dit maakt de branch `gh-pages`).
2. **Settings > Pages** (linkermenu, onder "Code and automation"). Bij **Build and deployment > Source** kies **Deploy from a branch**, daaronder Branch **gh-pages**, map **/ (root)**, **Save**.
3. Na een minuut staat de app op `https://gmfhw9882z-code.github.io/Lichtkrant-/`

## 2. Op de iPhone
Safari > open het adres > Deel > **Zet op beginscherm**. Open Seinpost daarna vanaf het beginscherm: alleen dan kun je (iOS 16.4+) systeemmeldingen toestaan (Meer > Systeemmelding).

## 3. Waar komen de meldingen vandaan?
De feed van de brandweer (`p2000.brandweer-berkel-enschot.nl/rss.asp`) geeft browsers geen toestemming (geen CORS). Seinpost probeert in deze volgorde:
1. **Eigen proxy** (live, 30 s): zie hieronder.
2. **Rechtstreeks** (werkt alleen als de feedbeheerder ooit CORS toevoegt).
3. **Kopie via GitHub** (altijd beschikbaar, elke 5 minuten vernieuwd door `.github/workflows/pages.yml`; in de praktijk 5 tot 15 minuten achter, omdat GitHub geplande taken soms uitstelt). Bovenaan de lijst staat hoe oud de kopie is.

### Live maken met een eigen proxy (gratis, 5 minuten)
1. Maak een gratis account op cloudflare.com, ga naar **Workers & Pages > Create > Worker** en geef hem een naam.
2. **Edit code**, plak de inhoud van `worker/feed-proxy.js`, **Deploy**.
3. Plak de worker-URL bij Seinpost: **Meer > Bron van de meldingen > Eigen proxy-adres**.
De worker haalt de feed hooguit eens per 30 seconden op, ook al verversen meerdere apparaten vaker.

## 4. Lichtkrant bedienen: twee manieren
Een https-pagina (GitHub Pages) mag niet met `http://lichtkrant.local` praten: de browser blokkeert dat. Daarom heeft Seinpost twee wegen, en kiest hij zelf:
- **Thuis, rechtstreeks en live**: open **http://lichtkrant.local/seinpost** (of `http://<ip van de lichtkrant>/seinpost`). Dezelfde Seinpost draait dan op de lichtkrant zelf: je ziet de echte stand, alles werkt meteen. Vereist software **5.12 of nieuwer** op de lichtkrant.
- **Onderweg of vanaf de Pages-versie**: de knoppen sturen een bericht naar het ntfy-onderwerp `<jouw-onderwerp>-bed`. De lichtkrant leest dat ongeveer elke 30 seconden en voert het uit alsof je thuis op een knop tikte (dus met dezelfde grenzen en controles). Dit werkt niet voor: wifi, opnieuw opstarten, wachtwoord of een eigen .bin; dat doe je thuis. Er komt geen live stand terug; Seinpost toont de laatst bekende stand van thuis, met de datum erbij.
- Instellen: zet in de lichtkrant-app *Pushbericht* aan met een **lang, willekeurig onderwerp (16 tot 40 tekens)** en vul hetzelfde onderwerp in bij Seinpost > Lichtkrant > Meer > Verbinding (de knop *Maak er een* verzint er een). Het onderwerp is het wachtwoord: wie het kent kan de lichtkrant bedienen.

## 5. Meldingen als de app dicht is
Een webapp op iOS kan niet op de achtergrond wakker worden. Voor een melding op het vergrendelscherm gebruik je de gratis app **ntfy** (onderwerp van je lichtkrant: A0, Lifeliner, GRIP en A1/P1 als je dat aanzet) of de Scriptable-widget.

## 6. iPhone-widget (ook te sturen vanuit Seinpost)
Tab **Pocket**: kies diensten, stijl, plaatsen en opmaak. Tik op **Stuur naar widget**: Seinpost zet de instellingen op `<jouw-onderwerp>-wcfg` (ntfy). De widget leest ze zelf (hooguit eens per 10 minuten), bewaart ze op de telefoon en gebruikt ze bij elke verversing. Eenmalig: tik op **Kopieer widget-script** (of de lader) en plak het in Scriptable; het script bevat dan je onderwerp, deel het dus niet. Wie ouder script heeft, moet het één keer opnieuw plakken. Zie ook `../iphone-widget/INSTALLEREN.md`.

## 7. Kaart, posten en snelste eenheid
- **Gekoppelde meldingen**: berichten in dezelfde plaats binnen een uur worden één melding met alle tijden, als de straat gelijk is of als het een andere dienst is en een van de berichten geen straat noemt. Uit te zetten bij Meer.
- **Kaart**: iconen per dienst (ambulance, brandweer, politie, Lifeliner), een cijfer bij gekoppelde meldingen. Tik op een pin voor details.
- **Posten tonen**: ambulanceposten, brandweerkazernes en politiebureaus uit OpenStreetMap (Overpass), per gebied geladen terwijl je de kaart verschuift (zoom 11 of dichterbij) en 30 dagen bewaard. Zoek met "Ga naar een plaats" een ander deel van Nederland. De gegevens zijn van vrijwilligers en niet compleet.
- **Snelste ambulance en tankautospuit**: vanaf de gekozen melding zoekt Seinpost de dichtstbijzijnde posten, vraagt de rijtijd aan OSRM (router.project-osrm.org, een openbare demo-server) en tekent de route. Totaal = rijtijd met spoed (standaard 25% sneller dan gewoon verkeer) plus uitruktijd (standaard ambulance 1 min, brandweer 5 min, instelbaar bij Meer). **Echte voertuigposities en gemeten uitruktijden zijn niet openbaar**, dus dit is een schatting vanaf de post.
- **Capcodes en eenheden** (Meer): de capcodes die in de meldingen langskomen, met dienst, regio en laatst gezien. Een complete officiële lijst voor heel Nederland is niet openbaar.

## 8. Actueel, afstand, geluid en uiterlijk
- **Actueel**: nieuws van de regionale 112-sites (met plaats en afstand) en weerwaarschuwingen van MeteoAlarm. De GitHub-actie haalt ze elke 5 minuten op (`haal_extra.py`) en zet ze naast `feed.xml`. Zonder die actie blijft de tab leeg. NL-Alert en AMBER Alert hebben geen openbare bron: die komen via de iPhone zelf.
- **Lifeliner live**: positie van de traumahelikopter uit adsb.lol, tot ongeveer 10 minuten oud, en alleen als hij vliegt. Staat bij Kaart > Lifeliner live.
- **Afstand**: Meer > Mijn locatie. De plaats van elke melding wordt via PDOK of OpenStreetMap opgezocht en blijft alleen op je toestel.
- **Stille modus**, **geluid en volume** en **uiterlijk** (donker, licht, accentkleur) staan bij Meer. Kritieke meldingen (A0, MMT) blijven geluid houden.
- **Statistieken** en **voertuigen en roepnummers** uit de meldingen die op dit toestel bewaard zijn.
- **Beheer van de lichtkrant** (alleen rechtstreeks via het wifi-adres van de lichtkrant): wifi kiezen, eigen `.bin` installeren en het updatewachtwoord wijzigen.
- **Rondleiding** bij het eerste gebruik, opnieuw te starten bij Meer.

## 9. Kaartfilter, regenradar, luchtfoto en gebouwinfo
- **Filter** (knop boven de kaart): periode (alles, 1, 2, 4, 12, 24 uur, vandaag, gisteren, deze week), welk meldingsprofiel de kaart gebruikt (of alle meldingen) en welke diensten zichtbaar zijn. KNRM zit niet apart in de P2000-feed.
- **Clusters**: meldingen dicht bij elkaar worden één ronde knop met aantal en kleur van de meest voorkomende dienst. Tik om in te zoomen.
- **Regenradar** met tijdbalk uit RainViewer (afgelopen 2 uur en een korte verwachting). Zoom 7 is de maximale detaillering van de bron; verder inzoomen rekt het beeld op. **Niet** beschikbaar: bliksem en KNMI-neerslagradar met eigen tijdbalk (geen open bron zonder sleutel gevonden).
- **Luchtfoto** van PDOK (Beeldmateriaal Nederland) als achtergrond.
- **Gebouwinfo**: zoom naar 16 of verder en tik op een gebouw. Seinpost vraagt het pand en de verblijfsobjecten op bij de BAG (Kadaster, via PDOK): bouwjaar, status, gebruiksdoel, oppervlakte, adressen.
- Adressen van meldingen worden eerst bij PDOK Locatieserver opgezocht (op huisnummer nauwkeurig) en alleen als dat mislukt bij OpenStreetMap Nominatim.

## Privacy
- Meldingen en instellingen blijven in `localStorage` op je toestel.
- Plekken zoeken stuurt straat + plaats naar nominatim.openstreetmap.org, posten laden stuurt het zichtbare kaartgebied naar overpass-api.de (of overpass.kumi.systems) en een route stuurt de coördinaten van post en melding naar router.project-osrm.org; kaarttegels komen van tile.openstreetmap.org. Beide zijn uit te zetten (Meer > Kaart en privacy).
- Weer ter plaatse komt van open-meteo.com; afstanden en adressen van api.pdok.nl. Het ntfy-onderwerp staat bij ntfy.sh; kies een lang willekeurig onderwerp.

## Niet getest
Getest met een nagebouwde iPhone-weergave in Chromium, de echte feed, een nagebootste lichtkrant-API (rechtstreeks) en een nagebootste ntfy (afstandsbediening). **Niet** getest: een echte iPhone (Zet op beginscherm, systeemmeldingen, geluid), de echte lichtkrant (firmware alleen gecompileerd door GitHub), de afstandsbediening en widget-synchronisatie tegen het echte ntfy.sh, en de Cloudflare-worker.
