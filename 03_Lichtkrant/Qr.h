// Qr.h - kleine QR-code voor het gastenportaal: versie 2 (25 x 25), foutcorrectie L, byte-modus, masker 0.
// Past tot 32 tekens: genoeg voor "http://255.255.255.255/gast". Ook op de computer te testen (extra-test).
#pragma once
#include <stdint.h>
#include <string.h>

#define QR_MAAT 25

// GF(256) met x^8+x^4+x^3+x^2+1
static inline uint8_t qrMaal(uint8_t a, uint8_t b) {
  uint8_t r = 0;
  while (b) {
    if (b & 1) r ^= a;
    a = (uint8_t)((a << 1) ^ (a & 0x80 ? 0x1D : 0));
    b >>= 1;
  }
  return r;
}

// uit[y] is een rij; bit x staat voor een zwart vakje. false = tekst te lang.
static bool qrMaak(const char *tekst, uint32_t uit[QR_MAAT]) {
  const int DATA = 34, EC = 10;
  size_t n = strlen(tekst);
  if (n > 32) return false;
  uint8_t w[DATA + EC];
  memset(w, 0, sizeof(w));
  int bit = 0;
  auto zet = [&](uint32_t v, int aantal) {
    for (int i = aantal - 1; i >= 0; i--, bit++)
      if (v >> i & 1) w[bit / 8] |= 0x80 >> (bit % 8);
  };
  zet(4, 4);  // byte-modus
  zet(n, 8);
  for (size_t i = 0; i < n; i++) zet((uint8_t)tekst[i], 8);
  zet(0, 4);  // einde
  for (int i = (bit + 7) / 8, p = 0; i < DATA; i++, p++) w[i] = p & 1 ? 0x11 : 0xEC;

  // Reed-Solomon: eerst de generator van graad 10
  uint8_t gen[EC] = {0};
  gen[EC - 1] = 1;
  uint8_t wortel = 1;
  for (int i = 0; i < EC; i++) {
    for (int j = 0; j < EC; j++) {
      gen[j] = qrMaal(gen[j], wortel);
      if (j + 1 < EC) gen[j] ^= gen[j + 1];
    }
    wortel = qrMaal(wortel, 2);
  }
  uint8_t *ec = w + DATA;
  for (int i = 0; i < DATA; i++) {
    uint8_t f = w[i] ^ ec[0];
    memmove(ec, ec + 1, EC - 1);
    ec[EC - 1] = 0;
    for (int j = 0; j < EC; j++) ec[j] ^= qrMaal(gen[j], f);
  }

  uint32_t vast[QR_MAAT];  // vakjes waar geen gegevens komen
  memset(vast, 0, sizeof(vast));
  memset(uit, 0, QR_MAAT * sizeof(uint32_t));
  auto vak = [&](int x, int y, bool zwart) {
    if (x < 0 || y < 0 || x >= QR_MAAT || y >= QR_MAAT) return;
    vast[y] |= 1u << x;
    if (zwart) uit[y] |= 1u << x;
    else uit[y] &= ~(1u << x);
  };
  // drie zoekblokken met hun witte rand
  const int hoek[3][2] = {{0, 0}, {QR_MAAT - 7, 0}, {0, QR_MAAT - 7}};
  for (int h = 0; h < 3; h++)
    for (int dy = -1; dy <= 7; dy++)
      for (int dx = -1; dx <= 7; dx++) {
        int ax = dx < 3 ? 3 - dx : dx - 3, ay = dy < 3 ? 3 - dy : dy - 3, a = ax > ay ? ax : ay;
        vak(hoek[h][0] + dx, hoek[h][1] + dy, a != 2 && a != 4);
      }
  for (int i = 8; i < QR_MAAT - 8; i++) { vak(i, 6, !(i & 1)); vak(6, i, !(i & 1)); }  // maatlijnen
  for (int dy = -2; dy <= 2; dy++)                                                     // hulpblok
    for (int dx = -2; dx <= 2; dx++) {
      int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
      vak(18 + dx, 18 + dy, (ax > ay ? ax : ay) != 1);
    }
  // formaat: L, masker 0 (vaste reeks van 15 bits), twee keer
  const uint16_t f = 0x77C4;
  auto fb = [&](int i) { return (f >> i & 1) != 0; };
  for (int i = 0; i <= 5; i++) vak(8, i, fb(i));
  vak(8, 7, fb(6)); vak(8, 8, fb(7)); vak(7, 8, fb(8));
  for (int i = 9; i < 15; i++) vak(14 - i, 8, fb(i));
  for (int i = 0; i < 8; i++) vak(QR_MAAT - 1 - i, 8, fb(i));
  for (int i = 8; i < 15; i++) vak(8, QR_MAAT - 15 + i, fb(i));
  vak(8, QR_MAAT - 8, true);

  // gegevens in een zigzag van rechts naar links, met masker 0
  int b = 0;
  for (int rechts = QR_MAAT - 1; rechts >= 1; rechts -= 2) {
    if (rechts == 6) rechts = 5;
    for (int i = 0; i < QR_MAAT; i++)
      for (int j = 0; j < 2; j++) {
        int x = rechts - j, y = (rechts + 1) & 2 ? i : QR_MAAT - 1 - i;
        if (vast[y] >> x & 1) continue;
        bool zwart = b < (DATA + EC) * 8 && (w[b / 8] >> (7 - b % 8) & 1);
        b++;
        if (zwart != (((x + y) & 1) == 0)) uit[y] |= 1u << x;
      }
  }
  return true;
}
