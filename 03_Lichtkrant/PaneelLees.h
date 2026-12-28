/*
  PaneelLees.h - leest terug welke kleur er op de panelen staat (5.77, voor het roleffect).

  De bibliotheek kan alleen schrijven. Wat er op het scherm staat zit wel in haar geheugen voor de panelen
  (ESP32-HUB75-MatrixPanel-I2S-DMA 3.1.3): per kleurdiepte-bit een laag, met R, G, B van de bovenste helft in
  bit 0-2 en van de onderste helft in bit 3-5. De helderheid (lumConvTab) wordt hier teruggerekend, zodat
  opnieuw tekenen met de gelezen kleur precies hetzelfde punt geeft.
*/
#pragma once
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

#ifdef ARDUINO_ARCH_ESP32
// fb en lumConvTab zijn private. Bij een expliciete instantiatie mag je die wel noemen: zo blijft de bibliotheek zelf ongewijzigd.
template <class Label, typename Label::Type Lid> struct PaneelSleutel {
  friend typename Label::Type paneelLid(Label) { return Lid; }
};
struct PaneelFb {
  typedef frameStruct *MatrixPanel_I2S_DMA::*Type;
  friend Type paneelLid(PaneelFb);
};
struct PaneelLum {
  typedef uint16_t (MatrixPanel_I2S_DMA::*Type)[256];
  friend Type paneelLid(PaneelLum);
};
template struct PaneelSleutel<PaneelFb, &MatrixPanel_I2S_DMA::fb>;
template struct PaneelSleutel<PaneelLum, &MatrixPanel_I2S_DMA::lumConvTab>;

// Van de helderheid op het paneel (0-31 bij 5 bits) terug naar het deel van een 565-kleur
inline uint8_t paneelTerug(const uint16_t *lum, int niveau, int bits) {
  int max = (1 << bits) - 1, laag = 0, hoog = max;
  while (laag < hoog) {  // de tabel loopt op: zoek de eerste kleur die minstens zo fel is
    int m = (laag + hoog) / 2;
    if (lum[(m << (8 - bits)) | (m >> (2 * bits - 8))] < niveau) laag = m + 1;
    else hoog = m;
  }
  return laag;
}

inline uint16_t paneelLees(MatrixPanel_I2S_DMA *dma, int x, int y) {
  frameStruct *fb = dma->*paneelLid(PaneelFb());
  const uint16_t *lum = dma->*paneelLid(PaneelLum());
  int rijen = fb->rowBits.size(), onder = y >= rijen;
  rowBitStruct &rij = *fb->rowBits[onder ? y - rijen : y];
#if defined(ESP32_THE_ORIG)
  x ^= 1;  // de gewone ESP32 stuurt de punten per twee omgewisseld
#endif
  int r = 0, g = 0, b = 0;
  for (int d = 0; d < rij.colour_depth; d++) {
    uint16_t v = rij.getDataPtr(d)[x] >> (onder ? 3 : 0);
    r |= (v & 1) << d;
    g |= ((v >> 1) & 1) << d;
    b |= ((v >> 2) & 1) << d;
  }
  return (uint16_t)(paneelTerug(lum, r, 5) << 11 | paneelTerug(lum, g, 6) << 5 | paneelTerug(lum, b, 5));
}
#else  // testen op een gewone computer: er is geen paneel
inline uint16_t paneelLees(MatrixPanel_I2S_DMA *, int, int) { return 0; }
#endif
