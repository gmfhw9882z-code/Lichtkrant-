/*
  Scherm128.h - maakt van vier 64x32-panelen (P5) in 2x2
  een scherm van 128x64 pixels (64x32 cm).

  De bibliotheek ziet de vier panelen als een ketting van 256x32.
  Aanbevolen ketting ("slang"), van achteren gezien andersom:

      voorkant:   [ 1 ][ 2 ]      1 en 2 rechtop
                  [ 4 ][ 3 ]      3 en 4 180 graden gedraaid

      ESP32 -> 1 -> 2 -> 3 -> 4

  Zo zijn alle kabels tussen de panelen kort. Deze klasse rekent elke
  pixel van het scherm om naar de juiste plek in de ketting.
  Teken altijd via "scherm->...", nooit rechtstreeks via "dma->...".

  Instellingen in de sketch:
    KETTING_OMGEKEERD  false = paneel 1 is het eerste stuk in de
                               bibliotheek. Staan de vlakken 1-2-3-4
                               in de tafeltest verkeerd om? Zet true.
    ONDER_GEDRAAID     true  = onderste rij hangt 180 graden gedraaid.

  LET OP: niet fysiek getest.
*/
#pragma once
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <Adafruit_GFX.h>

class Scherm128 : public Adafruit_GFX {
 public:
  Scherm128(MatrixPanel_I2S_DMA *dma, bool omgekeerd, bool onderGedraaid)
      : Adafruit_GFX(128, 64), dma_(dma), omgekeerd_(omgekeerd), onderGedraaid_(onderGedraaid) {}

  void drawPixel(int16_t x, int16_t y, uint16_t kleur) override {
    if (x < 0 || y < 0 || x >= 128 || y >= 64) return;
    if (x < kx0_ || x > kx1_ || y < ky0_ || y > ky1_) return;  // buiten het venster (voor schuiftekst)
    if (x < rx0_ || x > rx1_ || y < ry0_ || y > ry1_) return;  // tweede venster (voor rollende letters)
    int16_t kolom = x / 64, rij = y / 32;
    int16_t px = x % 64, py = y % 32;
    // Slang: boven links=0, boven rechts=1, onder rechts=2, onder links=3
    int16_t ketting = (rij == 0) ? kolom : (kolom == 1 ? 2 : 3);
    if (rij == 1 && onderGedraaid_) {
      px = 63 - px;
      py = 31 - py;
    }
    if (omgekeerd_) ketting = 3 - ketting;
    dma_->drawPixel(ketting * 64 + px, py, kleur);
  }

  void fillScreen(uint16_t kleur) override { dma_->fillScreen(kleur); geenKlem(); geenRolKlem(); }
  void clearScreen() { dma_->clearScreen(); }
  uint16_t color565(uint8_t r, uint8_t g, uint8_t b) { return dma_->color565(r, g, b); }
  void setBrightness8(uint8_t h) { dma_->setBrightness8(h); }

  // Alleen tekenen binnen dit venster (voor tekst die schuift). geenKlem() = weer overal.
  void klem(int16_t x0, int16_t y0, int16_t x1, int16_t y1) { kx0_ = x0; ky0_ = y0; kx1_ = x1; ky1_ = y1; }
  void geenKlem() { kx0_ = 0; ky0_ = 0; kx1_ = 127; ky1_ = 63; }
  // Tweede venster, los van het eerste: de klok zet het eerste per kleurstrook, de rollende letters dit tweede.
  // Er wordt alleen getekend waar beide vensters het toestaan.
  void rolKlem(int16_t x0, int16_t y0, int16_t x1, int16_t y1) { rx0_ = x0; ry0_ = y0; rx1_ = x1; ry1_ = y1; }
  void geenRolKlem() { rx0_ = 0; ry0_ = 0; rx1_ = 127; ry1_ = 63; }

 private:
  MatrixPanel_I2S_DMA *dma_;
  bool omgekeerd_;
  bool onderGedraaid_;
  int16_t kx0_ = 0, ky0_ = 0, kx1_ = 127, ky1_ = 63;
  int16_t rx0_ = 0, ry0_ = 0, rx1_ = 127, ry1_ = 63;
};
