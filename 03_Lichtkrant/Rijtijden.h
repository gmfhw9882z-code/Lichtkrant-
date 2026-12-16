// Rijtijd (seconden, gewoon verkeer, OSRM) van de snelste van de 6 dichtstbijzijnde posten naar het midden van elke plaats in PLAATSEN.
// Zelfde volgorde als PLAATSEN; 0 = onbekend. Opnieuw maken: python3 p2000-app/haal_rijtijden.py (versie 5.31)
#pragma once
const uint16_t RIJTIJD_AMBU[] = {86, 86, 551, 552, 405, 961, 636, 626, 580, 327, 507, 667, 0, 118, 468, 372, 206, 213, 414, 574, 656, 248, 431, 520, 511, 397, 628, 340, 398, 511, 531, 0, 596, 0, 547, 592};
const uint16_t RIJTIJD_BRW[] = {68, 68, 164, 320, 309, 688, 205, 104, 563, 310, 427, 502, 185, 126, 233, 185, 239, 103, 173, 71, 153, 207, 182, 192, 116, 246, 475, 303, 192, 289, 177, 0, 586, 0, 48, 126};
// welke post (index in POSTEN_AMBU / POSTEN_BRW) het snelst was
const uint8_t RIJPOST_AMBU[] = {1, 1, 2, 1, 2, 2, 4, 3, 2, 2, 1, 1, 0, 3, 20, 20, 22, 4, 9, 14, 6, 6, 21, 16, 4, 19, 1, 1, 9, 22, 6, 0, 13, 0, 17, 17};
const uint8_t RIJPOST_BRW[] = {21, 21, 98, 28, 26, 109, 109, 26, 25, 25, 65, 65, 45, 36, 97, 32, 105, 41, 75, 63, 64, 104, 9, 12, 2, 1, 98, 98, 16, 7, 52, 0, 103, 0, 57, 92};
