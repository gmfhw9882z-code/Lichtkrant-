# Seinpost: één webapp voor P2000, lichtkrant, pocket en widget

Seinpost is een eigen webapp (PWA, één bestand `index.html`) met:
- **Meldingen**: lijst per dag, eigen filters (plaatsen, regio's, diensten, prioriteit, capcodes, woorden), zoeken, details, delen, Apple Kaarten.
- **Kaart**: meldingen op een OpenStreetMap-kaart (straat uit de tekst, nooit het huisnummer; standaard niet bij ambulance).
- **Melden**: geluid en banner bij een nieuwe melding terwijl de app open staat, systeemmelding via het beginscherm, en ntfy voor de achtergrond.
- **Lichtkrant**: bericht, deuntje, testmeldingen, helderheid en volume sturen naar de grote lichtkrant.
- **Pocket en widget**: widget-parameter samenstellen en het widget-script kopiëren; profiel voor de pocket-lichtkrant.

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

## 4. Lichtkrant bedienen (thuis én onderweg)
Een https-pagina mag niet met `http://lichtkrant.local` praten (browser blokkeert dat). Daarom werkt de bediening zo:
- **Thuis, volledige bediening**: knop **Open lichtkrant-app (thuis)** opent de app die op de lichtkrant zelf draait.
- **Afstandsbediening vanuit Seinpost**: de knoppen sturen een bericht naar het ntfy-onderwerp `<jouw-onderwerp>-bed`. Software **5.11 of nieuwer** op de lichtkrant luistert daarnaar (elke 15 s) en voert het uit. Zet in de lichtkrant-app *Push* aan, kies een **lang, willekeurig onderwerp (minstens 16 tekens, anders doet de lichtkrant niet mee)** (het onderwerp is het wachtwoord: wie het kent kan de lichtkrant bedienen) en vul hetzelfde onderwerp in bij Seinpost > Lichtkrant.
- Er komt geen bevestiging terug; de knop meldt alleen dat het bericht is verstuurd.

## 5. Meldingen als de app dicht is
Een webapp op iOS kan niet op de achtergrond wakker worden. Voor een melding op het vergrendelscherm gebruik je de gratis app **ntfy** (onderwerp van je lichtkrant: A0, Lifeliner, GRIP en A1/P1 als je dat aanzet) of de Scriptable-widget.

## 6. iPhone-widget
Tab **Pocket**: kies diensten/stijl, kopieer het widget-script en de parameter, plak ze in Scriptable (zie `../iphone-widget/INSTALLEREN.md`).

## Privacy
- Meldingen en instellingen blijven in `localStorage` op je toestel.
- Plekken zoeken stuurt straat + plaats naar nominatim.openstreetmap.org; kaarttegels komen van tile.openstreetmap.org. Beide zijn uit te zetten (Meer > Kaart en privacy).
- Het ntfy-onderwerp staat bij ntfy.sh; kies een lang willekeurig onderwerp.

## Niet getest
Getest met een nagebouwde iPhone-weergave in Chromium en de echte feed. **Niet** getest op een echte iPhone: Zet op beginscherm, systeemmeldingen, geluid, tikgedrag van de kaart. De Pages-workflow en de Cloudflare-worker zijn nog niet gedraaid.
