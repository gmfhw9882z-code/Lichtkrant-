// Tijd.h - kleine tijdsommen (gewone C++, ook te testen op een computer: extra-test/test.cpp). Versie 5.54.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Getallen lezen zonder kommagetallen: siscanf zit er al in; sscanf nam daarnaast nog 9 kB mee.
#ifndef __NEWLIB__  // testen op een gewone computer
#define siscanf sscanf
#endif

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

// Aftellen naar nieuwjaar (5.81): op 31 december vanaf 23:00 in minuten, de laatste minuut in seconden.
// Geeft 0 = niet aftellen, 1 = minuten, 2 = seconden; de regel staat dan in 'uit' (minstens 24 tekens).
inline int aftelNieuwjaar(int jaar, int maand, int dag, int uur, int min, int sec, char *uit, size_t n) {
  if (maand != 12 || dag != 31 || uur != 23) return 0;
  int nog = 3600 - min * 60 - sec;
  if (nog < 1) nog = 1;  // schrikkelseconde
  if (nog > 60) snprintf(uit, n, "%d OVER %d MIN", jaar + 1, (nog + 59) / 60);
  else snprintf(uit, n, "%d OVER %d SEC", jaar + 1, nog);
  return nog > 60 ? 1 : 2;
}
