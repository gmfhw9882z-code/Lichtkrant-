# P2000-widget op je iPhone (Scriptable, gratis)

## Installeren
1. Installeer **Scriptable** (App Store, gratis, geen ontwikkelaarsaccount).
2. Tik op **+**, plak de inhoud van `P2000-loader.js` (haalt zelf de nieuwste code uit de repo, hooguit elke 6 uur), noem het script "P2000" en tik op ▶. Liever zonder internet-update: plak `P2000-widget.js`.
3. **Beginscherm**: lang indrukken, **+**, Scriptable. Klein/Middel = 1 melding, Groot = 2 meldingen (bij brandweer/politie/Lifeliner 1 melding met kaartje). Kies Script "P2000".
4. **Vergrendelscherm**: lang indrukken, Aanpassen, widgets, Scriptable:
   - Rechthoek: het ledscherm in wit (met `tekst` als gewone tekst);
   - Regel: `AMBU A1 20:54 DEN BOSCH`; Cirkel: dienst en prio.
5. **Tik op de widget**: scrollbare lijst met de laatste 40 meldingen. Tik op een melding voor een kaartje (nooit bij ambulance).
6. **Doorheen vegen**: widgetstapel met meerdere P2000-widgets, parameter `1`, `2`, `3`...

## Wat de widget laat zien
- Dringende meldingen (A0, A1, P1, Lifeliner, GRIP) hebben een gekleurde balk met zwarte letters.
- Is er een uur niets: de klok met "N MELDINGEN VANDAAG" en "LAATSTE: ...".
- De feed houdt maar ~15 minuten bij; de widget bewaart meldingen een week op je telefoon.
- Bronnen: brandweer-berkel-enschot, met p2000-online.net als reserve. Meerdere widgets delen één ophaalbeurt per minuut.

## Widget-parameter (houd de widget ingedrukt, Widget bewerken)
Delen gescheiden door `;`. Voorbeeld: `2; vlak; brw; mmt`.
- een getal: welke melding (1 = nieuwste);
- `vlak`: hele widget in de kleur van de dienst, zwarte letters; `mono`: wit-op-zwart voor het Helder/Getint-thema;
- `lijst`: overzicht van de laatste meldingen (medium 6, groot 12);
- `oud`: altijd de laatste melding tonen, ook als die ouder is dan een uur;
- `ambu`, `brw`, `pol`, `mmt`: alleen deze diensten; of plaatsen, bijv. `Den Bosch, Rosmalen, Vught`;
- `striping`, `punten`, `voertuigen`: de oude lichtkrantstijl weer aan; `tekst`: vergrendelschermrechthoek als gewone tekst;
- `a1`: ook een melding bij A1 (standaard alleen A0, Lifeliner en GRIP).

## Meldingen op je telefoon
- **Direct**: installeer de app **ntfy**, tik +, vul het onderwerp uit de lichtkrant-app in (server ntfy.sh) en zet Push aan in de lichtkrant-app.
- **Vanuit de widget**: bij elke verversing waarschuwt het script voor een nieuwe A0, Lifeliner of GRIP (alleen niet ouder dan 30 minuten). Tik de eerste keer op "Sta toe" voor meldingen van Scriptable. Dit gebeurt pas als iOS de widget ververst (we vragen elke minuut; iOS beslist), dus niet altijd direct.

## Siri en Opdrachten
Maak in Opdrachten een nieuwe opdracht "Laatste P2000": actie **Voer script uit** (Scriptable, script P2000, invoer `1`), daarna **Lees tekst voor**. Zeg "Hey Siri, laatste P2000". Invoer `3` leest de laatste drie voor.

Werkt iets niet, tik in Scriptable op ▶: bij een fout laat het script de foutmelding zien.

## Instellingen vanuit Seinpost (versie 2)
In Seinpost (tab Pocket) kun je de widget samenstellen en met **Stuur naar widget** versturen: de widget leest zijn instellingen dan zelf (hooguit eens per 10 minuten), je hoeft de parameter niet meer te plakken. Dat werkt als bovenaan het script `const WCFG_TOPIC = "<jouw onderwerp>";` staat; Seinpost zet die regel erbij als je op **Kopieer widget-script** (of de lader) tikt. Plak het script eenmalig opnieuw in Scriptable. Een parameter die je zelf in de widget zet blijft werken; de verstuurde instellingen worden erachter gezet.
