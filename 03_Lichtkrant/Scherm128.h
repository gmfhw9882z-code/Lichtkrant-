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
#include "Geheugen.h"

class Scherm128 : public Adafruit_GFX {
 public:
  Scherm128(MatrixPanel_I2S_DMA *dma, bool omgekeerd, bool onderGedraaid)
      : Adafruit_GFX(128, 64), dma_(dma), omgekeerd_(omgekeerd), onderGedraaid_(onderGedraaid) {}

  void drawPixel(int16_t x, int16_t y, uint16_t kleur) override {
    if (x < 0 || y < 0 || x >= 128 || y >= 64) return;
    if (x < kx0_ || x > kx1_ || y < ky0_ || y > ky1_) return;  // buiten het venster (voor schuiftekst)
    if (x < rx0_ || x > rx1_ || y < ry0_ || y > ry1_) return;  // tweede venster (voor rollende letters)
    if (dy_) {  // hele beeld schuift omhoog het scherm in (versie 5.23)
      y += dy_;
      if (y < 0 || y >= 64) return;
    }
    if (naarBuf_) {  // rollende letters: eerst in het geheugen, pas klaar op het scherm (geen flits)
      if (y < by0_ || y > by1_) return;
      woordZet16(buf_, (size_t)(y - by0_) * 128 + x, kleur);
      return;
    }
    zet(x, y, kleur);
  }

  // Een strook (rijen y0..y1) eerst in het geheugen opbouwen en dan in één keer naar het scherm zetten.
  // Zo is er nooit een half getekende strook zichtbaar. Lukt het geheugen niet, dan geeft het false.
  bool startBuf(int16_t y0, int16_t y1) {
    if (y0 < 0 || y1 > 63 || y0 > y1) return false;
    // 5.55: alleen zo groot als de strook is, en in het woordgeheugen (Geheugen.h). Dit pakte om de paar seconden 16 kB van het
    // gewone geheugen, ook voor één rollende regel: meer dan de helft van wat er vrij was.
    int16_t rijen = y1 - y0 + 1;
    if (buf_ && bufRijen_ < rijen) { free(buf_); buf_ = nullptr; }
    if (!buf_) {
      buf_ = woordPak((size_t)rijen * 256, ramVrij() > 30000 + (size_t)rijen * 256);
      bufRijen_ = rijen;
    }
    if (!buf_) return false;
    by0_ = y0;
    by1_ = y1;
    vul(0);
    naarBuf_ = true;
    return true;
  }
  void geefBuf() { if (buf_ && !naarBuf_) { free(buf_); buf_ = nullptr; } }  // na het rollen weer vrijgeven
  void eindBuf() {
    if (!naarBuf_) return;
    naarBuf_ = false;
    for (int16_t y = by0_; y <= by1_; y++)
      for (int16_t x = 0; x < 128; x++) zet(x, y, woordLees16(buf_, (size_t)(y - by0_) * 128 + x));
  }

  void zet(int16_t x, int16_t y, uint16_t kleur) {
    if (telt_) som_ += ((kleur >> 11) & 31) + (((kleur >> 5) & 63) >> 1) + (kleur & 31);  // stroomschatting (versie 5.17)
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

  void fillScreen(uint16_t kleur) override {
    if (naarBuf_) {  // tijdens het opbouwen in het geheugen: ook de achtergrond eerst in het geheugen
      vul(kleur);
      geenKlem();
      geenRolKlem();
      return;
    }
    telt_ = true;
    telFrame(); dma_->fillScreen(kleur); geenKlem(); geenRolKlem(); som_ = (uint32_t)8192 * (((kleur >> 11) & 31) + (((kleur >> 5) & 63) >> 1) + (kleur & 31)); }
  // Voor beelden die daarna stukje bij beetje worden bijgewerkt (Spotify, 5.57): het getekende beeld telt nu, en wat erbij komt niet
  // meer. Anders lijkt het scherm na een halve minuut propvol en zet de stroombegrenzing het bijna uit.
  void beeldKlaar() { telFrame(); telt_ = false; }
  void tellen(bool aan) { telt_ = aan; }
  // Zelf bijhouden hoe vol het scherm is, voor een beeld waarvan delen los van elkaar wisselen (5.59)
  void telBegin() { som_ = 0; telt_ = true; }
  uint32_t telEind() { uint32_t n = som_; som_ = 0; telt_ = false; return n; }
  void zetVul(uint32_t som) { laatste_ = som; som_ = 0; telt_ = false; }
  void clearScreen() { telFrame(); dma_->clearScreen(); }
  // Hoe vol het laatste getekende beeld was: 0 = zwart, 1 = alles wit. Alleen een schatting (overtekenen telt dubbel).
  float vulling() const { return laatste_ / 761856.0f; }
  uint16_t color565(uint8_t r, uint8_t g, uint8_t b) { return dma_->color565(r, g, b); }
  void setBrightness8(uint8_t h) { dma_->setBrightness8(h); }

  // Het hele beeld dy rijen omlaag schuiven (0 = normaal). Voor het inrollen van een melding of bericht.
  void versprong(int16_t dy) { dy_ = dy; }

  // Alleen tekenen binnen dit venster (voor tekst die schuift). geenKlem() = weer overal.
  void klem(int16_t x0, int16_t y0, int16_t x1, int16_t y1) { kx0_ = x0; ky0_ = y0; kx1_ = x1; ky1_ = y1; }
  void geenKlem() { kx0_ = 0; ky0_ = 0; kx1_ = 127; ky1_ = 63; }
  // Tweede venster, los van het eerste: de klok zet het eerste per kleurstrook, de rollende letters dit tweede.
  // Er wordt alleen getekend waar beide vensters het toestaan.
  void rolKlem(int16_t x0, int16_t y0, int16_t x1, int16_t y1) { rx0_ = x0; ry0_ = y0; rx1_ = x1; ry1_ = y1; }
  void geenRolKlem() { rx0_ = 0; ry0_ = 0; rx1_ = 127; ry1_ = 63; }

 private:
  void telFrame() { if (som_ > 2000) { laatste_ = som_; } som_ = 0; }
  uint32_t som_ = 0, laatste_ = 0;
  bool telt_ = true;
  MatrixPanel_I2S_DMA *dma_;
  bool omgekeerd_;
  bool onderGedraaid_;
  int16_t kx0_ = 0, ky0_ = 0, kx1_ = 127, ky1_ = 63;
  int16_t rx0_ = 0, ry0_ = 0, rx1_ = 127, ry1_ = 63;
  void vul(uint16_t k) { for (size_t i = 0, n = (size_t)(by1_ - by0_ + 1) * 64; i < n; i++) ((volatile uint32_t *)buf_)[i] = (uint32_t)k << 16 | k; }
  uint32_t *buf_ = nullptr;
  int16_t bufRijen_ = 0;
  bool naarBuf_ = false;
  int16_t dy_ = 0;
  int16_t by0_ = 0, by1_ = 63;
};
