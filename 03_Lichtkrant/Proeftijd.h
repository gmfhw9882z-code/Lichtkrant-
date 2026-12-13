// Proeftijd na een update (versie 5.3).
// Normaal keurt Arduino een nieuwe versie meteen bij het opstarten goed. Deze functie zegt: "dat doe ik zelf
// later". De lichtkrant keurt hem pas goed na 3 minuten goed draaien (proefperiode() in 03_Lichtkrant.ino).
// Start hij in die tijd opnieuw op, dan zet de ESP32 zelf de vorige versie terug.
#pragma once
extern "C" bool verifyRollbackLater() { return true; }
