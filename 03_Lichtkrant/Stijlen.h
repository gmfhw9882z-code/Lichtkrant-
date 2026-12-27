// Stijlen.h - hoe een eigen bericht verschijnt (versie 5.68): typemachine, golven, branden of uit pixels.
// Alles hangt af van de tijd sinds het bericht binnenkwam, er wordt niets onthouden. Om niet te flikkeren wordt de strook met
// tekst eerst in het geheugen opgebouwd (Scherm128::startBuf); lukt dat niet, dan wordt er rechtstreeks getekend.
#pragma once

enum { BS_GEWOON, BS_TYPEN, BS_GOLVEN, BS_BRANDEN, BS_PIXELS, BS_AANTAL };
#define BS_TYP_MS 85     // per letter
#define BS_PIXEL_MS 1800

uint32_t stijlVorige = 0;

void tekenStijl(uint32_t nu, bool alles) {
  uint8_t st = bericht.stijl, sz = opm.sz;
  uint32_t oud = nu - bericht.start;
  int regels = opm.schuif ? 1 : opm.n;
  int16_t h = regels * 8 * sz - sz, y0 = opm.schuif ? 25 : (64 - h) / 2;
  int letters = 0;
  for (int i = 0; i < opm.n; i++) letters += strlen(opm.r[i]);
  // klaar met bewegen? Dan niet steeds opnieuw tekenen
  bool stil = !opm.schuif && !bericht.regenboog &&
              ((st == BS_TYPEN && oud > (uint32_t)letters * BS_TYP_MS + 2000) || (st == BS_PIXELS && oud > BS_PIXEL_MS + 100));
  if (!alles && (stil || nu - stijlVorige < (st == BS_BRANDEN ? 70u : 40u))) return;
  stijlVorige = nu;
  int16_t yA = y0 - 4 < 0 ? 0 : y0 - 4, yB = y0 + h + 3 > 63 ? 63 : y0 + h + 3;
  if (st == BS_BRANDEN || st == BS_PIXELS) { yA = 0; yB = 63; }
  bool buf = scherm->startBuf(yA, yB);
  if (!buf) scherm->fillRect(0, yA, 128, yB - yA + 1, ZWART);
  if (st == BS_BRANDEN) {
    // vlammetjes onderin en vonken die opstijgen
    int hoog = y0 + h <= 52 ? 8 : 3;
    for (int x = 0; x < 128; x++) {
      int v = 1 + hoog * taRuis(x, nu * 3) / 256;
      for (int j = 0; j < v; j++) scherm->drawPixel(x, 63 - j, scherm->color565(255, j * 200 / v > 140 ? 40 : 190 - j * 200 / v, 0));
    }
    for (int i = 0; i < 45; i++) {
      uint32_t r = taHusel(i * 5 + 1);
      int op = (nu / (18 + r % 30) + r) % 60, x = (int)(taHusel(i * 5 + 2) % 128) + taGolf(nu / 5 + i * 40) / 24;
      scherm->drawPixel(x, 63 - op, scherm->color565(255 - op * 2, op < 40 ? 160 - op * 4 : 0, 0));
    }
  }
  if (st == BS_PIXELS && oud < BS_PIXEL_MS) {
    int v = (BS_PIXEL_MS - oud) * 256 / BS_PIXEL_MS;
    scherm->strooi(v * v / 256);
  }
  int toon = st == BS_TYPEN && !opm.schuif ? (int)(oud / BS_TYP_MS) : 1000;
  int idx = 0;
  int16_t cx = -1, cy = 0;  // plek van de cursor van de typemachine
  for (int n = 0; n < regels; n++) {
    const char *s = opm.schuif ? berichtEenRegel : opm.r[n];
    int16_t x, y = y0 + n * 8 * sz;
    if (opm.schuif) x = 128 - (int16_t)((nu / (schuifMs() * 3 / 4)) % (berichtBreedte(s, sz) + 128 + 16));
    else x = (128 - berichtBreedte(s, sz)) / 2;
    if (idx == toon) { cx = x; cy = y; }
    for (int i = 0; s[i] && idx < toon; i++, idx++) {
      unsigned char c = s[i];
      int16_t stap = tekenStap(c) * sz;
      if (x > 127) break;
      if (x + stap >= 0) {
        uint16_t k = bericht.regenboog ? regenboogKleur(idx, nu) : bericht.k565;
        int16_t yy = y;
        if (st == BS_GOLVEN) yy += taGolf(nu / 4 + idx * 30) * 3 / 64;
        if (st == BS_BRANDEN && !isEmoji(c)) {  // van geel onderin naar rood bovenin, met een flakkerende grens
          int g = taHusel(idx * 31 + nu / 90) % 3 - 1;
          int16_t a = y + (2 + g) * sz, b = y + (5 + g) * sz;
          const uint16_t kl[3] = {scherm->color565(255, 40, 0), scherm->color565(255, 120, 0), scherm->color565(255, 220, 40)};
          const int16_t van[4] = {y, a, b, (int16_t)(y + 8 * sz)};
          for (int deel = 0; deel < 3; deel++) {
            scherm->klem(0, van[deel], 127, van[deel + 1] - 1);
            berichtTeken(c, x, y, sz, kl[deel]);
          }
          scherm->geenKlem();
        } else berichtTeken(c, x, yy, sz, k);
      }
      x += stap;
      if (idx + 1 == toon) { cx = x; cy = y; }
    }
  }
  if (cx >= 0 && oud < (uint32_t)letters * BS_TYP_MS + 2000 && (oud / 250) % 2 == 0) scherm->fillRect(cx, cy, sz * 4, sz * 7, WIT);
  scherm->strooi(0);
  if (buf) {
    scherm->telBegin();  // alleen wat echt op het scherm komt telt mee voor de stroombegrenzing
    scherm->eindBuf();
    scherm->zetVul(scherm->telEind());
  }
}
