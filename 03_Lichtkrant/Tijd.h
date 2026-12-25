// Tijd.h - kleine tijdsommen (gewone C++, ook te testen op een computer: extra-test/test.cpp). Versie 5.54.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Hoeveel milliseconden is 'toen' geleden? De feed-taak en loop() draaien tegelijk op twee kernen. Zet de ene een tijd net nadat de
// andere 'nu' las, dan ligt 'toen' een fractie in de toekomst en gaf nu - toen ruim 49 dagen: een valse herstart ("feed-taak vast") of
// een AMBER Alert die meteen verdween. Zo'n tijd telt nu gewoon als 0 ms geleden.
inline uint32_t verstreken(uint32_t nu, uint32_t toen) {
  uint32_t d = nu - toen;
  return d > 0xFFFF0000UL ? 0 : d;  // tot ruim een minuut in de toekomst
}

// Is het moment 'volgende' (hooguit een uur vooruit gezet) aangebroken? Bij een onderdeel dat weken uit stond, werd het verschil zo groot
// dat 'nu - volgende' onder nul uitkwam: na 25 dagen bleef weer, buien of Spotify dan nog eens 25 dagen stil (5.54).
inline bool isTijd(uint32_t nu, uint32_t volgende) {
  uint32_t nog = volgende - nu;
  return !nog || nog > 3600000UL;
}

// Hoeveel minuten is "hh:mm" geleden, als het nu nuMin minuten na middernacht is? Loopt de klok van de feed een paar minuten voor, dan is
// dat 0. Een tijd die verder in de toekomst ligt, is van gisteren. -1 = geen leesbare tijd.
inline int minutenSinds(int nuMin, const char *hhmm) {
  if (!hhmm || strlen(hhmm) < 5 || hhmm[2] != ':') return -1;
  int d = nuMin - (atoi(hhmm) * 60 + atoi(hhmm + 3));
  if (d < -720) d += 1440;
  else if (d >= 720) d -= 1440;
  if (d >= 0) return d;
  return d >= -5 ? 0 : d + 1440;
}
