#pragma once
#include <stddef.h>
#include <stdint.h>
// Zet een kleine JPEG (hooguit 100x100, in het woordgeheugen) om naar 64x64 schermkleuren in het woordgeheugen.
// 0 = gelukt, -2 = te weinig geheugen, anders de foutcode van TJpgDec (1-8).
int hoesOmzetten(const uint32_t *jpg, size_t n, uint32_t *beeld);
