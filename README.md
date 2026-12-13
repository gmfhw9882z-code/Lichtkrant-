# P2000-lichtkrant

ESP32 met vier 64x32 HUB75-panelen (128x64) die P2000-meldingen uit de buurt laat zien, met een telefoon-app.

- `03_Lichtkrant/` de schets voor de Arduino IDE (board "ESP32 Dev Module", Partition Scheme "Minimal SPIFFS").
- `telefoon-app/` de app. `maak_pagina.py` pakt `index.html` in tot `03_Lichtkrant/Pagina.h`.
- `BEDRADING.md` hoe de panelen aan de ESP32 zitten.

## Automatisch bijwerken

Bij elke wijziging in `03_Lichtkrant/` bouwt GitHub Actions (`.github/workflows/bouw.yml`) de schets en zet
`lichtkrant.bin` en `bouw.txt` in een nieuwe release. De lichtkrant kijkt elke nacht tussen 03:00 en 04:00 (of
via *Nu op update controleren* in de app) of het bouwnummer hoger is dan het zijne en zet de nieuwe versie er
dan zelf op. Mislukt de download, dan blijft de oude versie staan. Start de nieuwe versie in de eerste
3 minuten opnieuw op, dan zet de ESP32 zelf de vorige versie terug.

`03_Lichtkrant/Bouw.h` bevat `#define BOUW 0`; GitHub vult daar bij het bouwen het nummer in.
