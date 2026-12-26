// Hoes.cpp - van de JPEG van een albumhoes 64x64 kleuren maken (versie 5.57).
// Het uitpakken doet TJpgDec, dat vast in de ESP32 zit (ROM): het kost dus geen plek in de firmware en 3 kB werkgeheugen zolang het duurt.
// Los van de schets, want de namen in tjpgd.h (BYTE, UINT) botsen anders met andere bibliotheken.
#include <esp32/rom/tjpgd.h>
#include <new>
#include <stdlib.h>
#include "Geheugen.h"
#include "Hoes.h"
#include "MuziekBeeld.h"

namespace {
struct Klus {
  const uint32_t *jpg;
  size_t n, plek;
  uint32_t *beeld;
  int16_t x0, y0;
  HoesKleur kleur;
};
UINT leesIn(JDEC *d, BYTE *doel, UINT n) {
  Klus *k = (Klus *)d->device;
  if (n > k->n - k->plek) n = k->n - k->plek;
  if (doel) for (UINT i = 0; i < n; i++) doel[i] = woordLees8(k->jpg, k->plek + i);
  k->plek += n;
  return n;
}
UINT zetUit(JDEC *d, void *bron, JRECT *vak) {
  Klus *k = (Klus *)d->device;
  const uint8_t *p = (const uint8_t *)bron;
  for (int y = vak->top; y <= vak->bottom; y++)
    for (int x = vak->left; x <= vak->right; x++, p += 3) {
      int px = x + k->x0, py = y + k->y0;
      if (px >= 0 && py >= 0 && px < 64 && py < 64) woordZet16(k->beeld, py * 64 + px, k->kleur.kleur(p[0], p[1], p[2], px, py));
    }
  return 1;
}
}  // namespace

int hoesOmzetten(const uint32_t *jpg, size_t n, uint32_t *beeld) {
  const size_t WERK = 3100;
  if (ramVrij() < 12000 || ramBlok() < WERK + 1000) return -2;
  void *werk = malloc(WERK);
  Klus *k = new (std::nothrow) Klus;
  int r = -2;
  if (werk && k) {
    k->jpg = jpg; k->n = n; k->plek = 0; k->beeld = beeld;
    JDEC d;
    r = jd_prepare(&d, leesIn, werk, WERK, k);
    if (r == JDR_OK && (d.width < 16 || d.height < 16 || d.width > 100 || d.height > 100)) r = JDR_FMT2;
    if (r == JDR_OK) {
      for (int i = 0; i < 64 * 64 / 2; i++) ((volatile uint32_t *)beeld)[i] = 0;
      k->x0 = (64 - (int)d.width) / 2;  // niet elke hoes is precies 64x64: in het midden zetten
      k->y0 = (64 - (int)d.height) / 2;
      r = jd_decomp(&d, zetUit, 0);
    }
  }
  delete k;
  free(werk);
  return r;
}
