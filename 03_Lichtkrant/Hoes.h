#pragma once
#include <stddef.h>
#include <stdint.h>
// Zet een kleine JPEG (hooguit 100x100, in het woordgeheugen) om naar 64x64 schermkleuren in het woordgeheugen.
// top = zoveel licht mag de hoes gemiddeld geven (0-100): een fellere hoes wordt gedimd (5.59). rgb = de kleur die het meest opvalt.
// beeld = nullptr: alleen die kleur bepalen. 0 = gelukt, -2 = te weinig geheugen, anders de foutcode van TJpgDec (1-8).
int hoesOmzetten(const uint32_t *jpg, size_t n, uint32_t *beeld, int top, uint8_t *rgb);
