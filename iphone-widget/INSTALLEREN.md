# P2000-widget op je iPhone (Scriptable, gratis)

## Installeren (twee manieren)
**A. Automatisch bijwerken (aanrader, nadat de map `iphone-widget` in de repo op `main` staat):**
1. Installeer **Scriptable** (App Store, gratis, geen ontwikkelaarsaccount).
2. Tik op **+**, plak de inhoud van `P2000-loader.js`, noem het script "P2000". Tik op ▶.
   Het script haalt zelf de nieuwste widgetcode uit je GitHub-repo (hooguit elke 6 uur) en gebruikt zonder internet de laatste kopie. Je hoeft nooit meer te plakken.

**B. Handmatig:** plak in plaats daarvan de inhoud van `P2000-widget.js` als script "P2000". Bij elke nieuwe versie moet je opnieuw plakken.

## Op je scherm
3. Beginscherm: lang indrukken, **+**, Scriptable. Kies **Klein/Middel** (1 melding) of **Groot**, kies Script "P2000".
   Groot toont twee meldingen; bij brandweer, politie of Lifeliner toont hij 1 melding met een kaartje eronder, als de straat te vinden is. Bij ambulance nooit een kaartje.
4. Vergrendelscherm: lang indrukken, Aanpassen, widgets, Scriptable (rechthoek, regel of cirkel, gewone tekst).
5. **Tik op de widget**: Scriptable opent een scrollbare lijst met de laatste 40 meldingen. Tik op een melding voor een kaartje (nooit bij ambulance).
6. **Doorheen vegen**: maak een widgetstapel met meerdere P2000-widgets en zet bij Parameter `1`, `2`, `3`... (1 = nieuwste).

## Widget-parameter (houd de widget ingedrukt, Widget bewerken)
Delen gescheiden door `;`:
- een getal: welke melding (1 = nieuwste);
- `mono`: wit-op-zwart voor het Helder/Getint-thema van iOS;
- `oud`: toon altijd de laatste melding, ook als die ouder is dan een uur (anders staat er een klok met "LAATSTE: ...");
- `voertuigen`: de tekeningen van brandweer, politie en helikopter weer aan;
- `striping`: de schuine baantjes in de kop weer aan; `punten`: losse ronde ledpunten in plaats van dichte letters;
- `ambu`, `brw`, `pol`, `mmt`: alleen deze diensten (meer mag, bijv. `brw; mmt`);
- plaatsen, bijv. `Den Bosch, Rosmalen, Vught`.
Voorbeeld: `2; mono; brw; mmt`.

## Bronnen
De feed houdt maar ongeveer 15 minuten bij; de widget bewaart de gevonden meldingen een week op je telefoon (daar komt de lijst vandaan). Hij haalt de feed van brandweer-berkel-enschot op en valt terug op p2000-online.net als die uitvalt. Meerdere widgets delen één ophaalbeurt per minuut.

## Live meldingen (niet via de widget)
Een widget ververst door iOS-keuze elke 5 tot 30 minuten. Voor direct een melding: installeer de app **ntfy**, tik +, vul het onderwerp uit de lichtkrant-app in (server ntfy.sh) en zet Push aan in de lichtkrant-app.

Werkt iets niet, tik in Scriptable op ▶: bij een fout laat het script de foutmelding zien.
