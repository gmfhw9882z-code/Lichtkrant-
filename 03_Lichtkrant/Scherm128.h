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
    if (direct_) {  // het klapbord tekent zijn letters rechtstreeks op het scherm (5.67)
      if (x >= 0 && y >= 0 && x < 128 && y < 64) rauw(x, y, kleur);
      return;
    }
    if (strooi_) {  // bericht "uit pixels": elk punt komt van een eigen kant aanvliegen (5.67)
      uint32_t h = (uint32_t)(y * 128 + x) * 2654435761u >> 12;
      x += ((int)(h % 81) - 40) * strooi_ / 256;
      y += ((int)((h >> 7) % 61) - 30) * strooi_ / 256;
    }
    if (x < 0 || y < 0 || x >= 128 || y >= 64) return;
    if (x < kx0_ || x > kx1_ || y < ky0_ || y > ky1_) return;  // buiten het venster (voor schuiftekst)
    if (x < rx0_ || x > rx1_ || y < ry0_ || y > ry1_) return;  // tweede venster (voor rollende letters)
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

  void strooi(int hoeveel) { strooi_ = hoeveel; }  // 0 = alles op zijn plek, 256 = helemaal uit elkaar

  // ---------- tekst los voor de achtergrond (5.72)
  // Het rustscherm onthoudt per punt waar tekst of een plaatje staat (tekst_), in plaats van een vak eromheen: de achtergrond loopt
  // zo door tot tegen de letters. vuil_ = punten waar de achtergrond opnieuw moet, gedaan_ = werkruimte daarbij. Samen 3 kB.
  bool maakMasker() {
    if (!tekst_) {
      uint32_t *p = woordPak(3 * 1024, true);
      if (!p) return false;
      tekst_ = p; vuil_ = tekst_ + 256; gedaan_ = vuil_ + 256;
      for (int i = 0; i < 3 * 256; i++) tekst_[i] = 0;
    }
    return true;
  }
  // aan: wat er nu getekend wordt hoort bij de voorgrond. uitstel: achter de voorgrond beweegt een beeld, dus zwart niet echt
  // tekenen maar onthouden; herstel (ThemaAnim.h) zet daar meteen de achtergrond neer, zonder zwarte flits.
  void voorgrond(bool aan, bool uitstel = false) { opname_ = aan && tekst_; uitstel_ = opname_ && uitstel; }
  // aan: wat er nu getekend wordt is de achtergrond: naast de letters veel zwakker (een dun randje, voor de leesbaarheid). tel: meetellen voor de stroombegrenzing
  // laag: er ligt nog een beeld onder (weer over een levende achtergrond): wissen is dan dat beeld terugzetten
  void achtergrond(bool aan, bool tel = false, bool laag = false) { achter_ = aan; achterTel_ = tel; laag_ = aan && laag; }
  void dimAchter(uint8_t stand) { dim_ = stand > 2 ? 2 : stand; }  // 0 vol, 1 half, 2 zacht
  bool tekstPunt(int x, int y) const { return tekst_ && (tekst_[y * 4 + (x >> 5)] >> (x & 31) & 1); }
  bool heeftVuil() const { return vuilIets_; }
  bool isVuil(int x, int y) const { return vuil_[y * 4 + (x >> 5)] >> (x & 31) & 1; }
  void gedaan(int x, int y) { gedaan_[y * 4 + (x >> 5)] |= 1u << (x & 31); }
  // Wat vuil was en door de achtergrond niet is getekend, is daar gewoon zwart
  void vuilKlaar() {
    for (int i = 0; i < 256; i++) {
      uint32_t rest = vuil_[i] & ~gedaan_[i] & ~tekst_[i];
      for (int b = 0; rest; b++, rest >>= 1)
        if (rest & 1) zet((i & 3) * 32 + b, i >> 2, 0);
      vuil_[i] = gedaan_[i] = 0;
    }
    vuilIets_ = false;
  }

  void zet(int16_t x, int16_t y, uint16_t kleur) {
    if (opname_) merk(x, y, kleur != 0);
    else if (achter_ && kleur) {
      int zwak = bijTekst(x, y) ? (dim_ < 2 ? 2 : 3) : dim_;
      if (zwak) kleur = (kleur >> zwak) & (zwak == 1 ? 0x7BEF : zwak == 2 ? 0x39E7 : 0x18E3);
    } else if (laag_ && !kleur) { maakVuil(x, y); return; }
    if (telt_ && (!achter_ || achterTel_)) som_ += ((kleur >> 11) & 31) + (((kleur >> 5) & 63) >> 1) + (kleur & 31);  // stroomschatting (versie 5.17)
    if (sch_) {  // er ligt iets over het beeld, of er loopt een overgang: het beeld zelf ook in de kopie bijhouden
      woordZet16(sch_, (size_t)y * 128 + x, kleur);
    }
    if (uitstel_ && !kleur) { maakVuil(x, y); return; }
    if (sch_ && (vast_ || bedekt(x, y))) return;
    rauw(x, y, kleur);
  }

  // ---------- de kopie van het beeld (versie 5.62)
  // Een effect ligt over het beeld heen en een overgang schuift een nieuw beeld in. Daarvoor is een kopie nodig van wat er
  // eigenlijk hoort te staan (16 kB). Die is er alleen zolang het nodig is, liefst in het woordgeheugen (Geheugen.h).
  bool startSchaduw() {
    if (sch_) return true;
    // In het gewone geheugen alleen als daar heel veel over is: een beveiligde verbinding heeft zelf al bijna 40 kB nodig.
    sch_ = woordPak(128 * 64 * 2 + 64 * 16, ramVrij() > 70000 + 128 * 64 * 2 + 64 * 16);  // beeld + 1 bit per punt
    if (!sch_) return false;
    dek_ = (volatile uint32_t *)sch_ + 128 * 64 / 2;
    for (int i = 0; i < 128 * 64 / 2 + 64 * 4; i++) ((volatile uint32_t *)sch_)[i] = 0;
    vast_ = false;
    return true;
  }
  bool schaduw() const { return sch_ != nullptr; }
  void houdVast(bool aan) { vast_ = aan && sch_; }  // aan: wat er nu getekend wordt komt alleen in de kopie
  bool vast() const { return vast_; }
  void stopSchaduw() {  // alles wat eroverheen lag weghalen en de kopie vrijgeven
    if (!sch_) return;
    if (!vast_)
      for (int y = 0; y < 64; y++)
        for (int x = 0; x < 128; x++)
          if (bedekt(x, y)) rauw(x, y, onder(x, y));
    free(sch_);
    sch_ = nullptr;
    vast_ = false;
    extra_ = 0;
  }
  uint16_t onder(int x, int y) const { return woordLees16(sch_, (size_t)y * 128 + x); }
  bool bedekt(int x, int y) const { return dek_[y * 4 + (x >> 5)] >> (x & 31) & 1; }
  uint32_t dekRij(int y, int deel) const { return dek_[y * 4 + deel]; }
  void bovenop(int x, int y, uint16_t k) { dek_[y * 4 + (x >> 5)] |= 1u << (x & 31); rauw(x, y, k); }
  void herstel(int x, int y) { dek_[y * 4 + (x >> 5)] &= ~(1u << (x & 31)); rauw(x, y, onder(x, y)); }
  void zetExtra(uint32_t som) { extra_ = som; }  // stroomschatting van wat eroverheen ligt
  void toonAlles() {
    for (int y = 0; y < 64; y++)
      for (int x = 0; x < 128; x++) rauw(x, y, onder(x, y));
  }
  // Een stap van de overgang naar het beeld in de kopie. soort 1 schuiven, 2 oplossen, 3 vegen, 5 klapbord; e loopt van 0 naar 1.
  // ver = wat de vorige stap teruggaf.
  int overgang(uint8_t soort, float e, int ver) {
    if (!sch_) return 0;
    if (soort == 5) return klap((int)(e * 1000), ver);
    if (soort == 2) {  // oplossen: de punten in een door elkaar gehusselde volgorde
      int n = (int)(e * 8192);
      for (int i = ver; i < n; i++) {
        int p = (i * 5003) & 8191;
        rauw(p & 127, p >> 7, woordLees16(sch_, p));
      }
      return n;
    }
    if (soort == 3) {  // vegen van links naar rechts, met een lichtende rand
      int n = (int)(e * 128);
      for (int x = ver; x < n; x++)
        for (int y = 0; y < 64; y++) rauw(x, y, onder(x, y));
      if (n < 128)
        for (int y = 0; y < 64; y++) rauw(n, y, 0x5D7F);
      return n;
    }
    int n = (int)(e * 64 + 0.5f);  // schuiven: het nieuwe beeld komt van onderen over het oude heen
    if (n != ver)
      for (int y = 64 - n; y < 64; y++)
        for (int x = 0; x < 128; x++) rauw(x, y, onder(x, y - (64 - n)));
    return n;
  }
  // Klapbord zoals op een oud station (5.67): vakjes van 6 bij 8 ratelen door letters en vallen van links naar rechts op hun plek.
  int klap(int n, int ver) {
    int beeld = n / 55;
    for (int r = 0; r < 8; r++)
      for (int c = 0; c < 21; c++) {
        uint32_t h = (uint32_t)(r * 37 + c * 101 + 7) * 2654435761u >> 16;
        int klaar = 250 + c * 22 + (int)(h % 260), x = 1 + c * 6, y = r * 8;
        if (n >= klaar) {
          if (ver < klaar)
            for (int j = 0; j < 8; j++)
              for (int i = 0; i < 6; i++) rauw(x + i, y + j, onder(x + i, y + j));
          continue;
        }
        direct_ = true;
        drawChar(x, y, (unsigned char)(33 + (h + beeld * 7 + c) % 58), 0xC618, 0x2104, 1);
        direct_ = false;
        for (int i = 0; i < 6; i++) rauw(x + i, y + 4, 0);  // de vouw in het midden
      }
    if (n >= 1000) toonAlles();  // ook de randen naast de vakjes
    return n;
  }
  // Rechtstreeks naar de panelen, zonder kopie, venster of telling
  void rauw(int16_t x, int16_t y, uint16_t kleur) {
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
    telFrame();
    if (opname_) {
      for (int i = 0; i < 256; i++) { tekst_[i] = 0; if (uitstel_ && !kleur) vuil_[i] = 0xFFFFFFFF; }
      if (uitstel_ && !kleur) vuilIets_ = true;
    }
    if (sch_)
      for (int i = 0; i < 128 * 64 / 2; i++) ((volatile uint32_t *)sch_)[i] = (uint32_t)kleur << 16 | kleur;
    if (!vast_ && !(uitstel_ && !kleur)) dma_->fillScreen(kleur);
    geenKlem();
    geenRolKlem();
    som_ = (uint32_t)8192 * (((kleur >> 11) & 31) + (((kleur >> 5) & 63) >> 1) + (kleur & 31));
  }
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
  float vulling() const { return (laatste_ + extra_) / 761856.0f; }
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
  void maakVuil(int x, int y) { vuil_[y * 4 + (x >> 5)] |= 1u << (x & 31); vuilIets_ = true; }
  void merk(int x, int y, bool aan) {
    int i = y * 4 + (x >> 5);
    uint32_t bit = 1u << (x & 31);
    if (((tekst_[i] & bit) != 0) == aan) return;
    if (aan) tekst_[i] |= bit; else tekst_[i] &= ~bit;
    for (int yy = y - 1; yy <= y + 1; yy++)  // ook de rand eromheen verandert van sterkte
      for (int xx = x - 1; xx <= x + 1; xx++)
        if (xx >= 0 && yy >= 0 && xx < 128 && yy < 64) maakVuil(xx, yy);
  }
  bool bijTekst(int x, int y) const {
    if (!tekst_) return false;
    for (int yy = y ? y - 1 : 0; yy <= y + 1 && yy < 64; yy++)
      for (int xx = x ? x - 1 : 0; xx <= x + 1 && xx < 128; xx++)
        if (tekstPunt(xx, yy)) return true;
    return false;
  }
  volatile uint32_t *tekst_ = nullptr, *vuil_ = nullptr, *gedaan_ = nullptr;
  bool opname_ = false, uitstel_ = false, achter_ = false, achterTel_ = false, vuilIets_ = false, laag_ = false;
  uint8_t dim_ = 0;
  void telFrame() { if (som_ > 2000) { laatste_ = som_; } som_ = 0; }
  uint32_t som_ = 0, laatste_ = 0;
  bool telt_ = true;
  MatrixPanel_I2S_DMA *dma_;
  bool omgekeerd_;
  bool onderGedraaid_;
  int16_t kx0_ = 0, ky0_ = 0, kx1_ = 127, ky1_ = 63;
  int16_t rx0_ = 0, ry0_ = 0, rx1_ = 127, ry1_ = 63;
  void vul(uint16_t k) { for (size_t i = 0, n = (size_t)(by1_ - by0_ + 1) * 64; i < n; i++) ((volatile uint32_t *)buf_)[i] = (uint32_t)k << 16 | k; }
  uint32_t *buf_ = nullptr, *sch_ = nullptr;
  volatile uint32_t *dek_ = nullptr;  // per punt of er iets overheen ligt, achter de kopie
  uint32_t extra_ = 0;
  bool vast_ = false;
  bool direct_ = false;
  int strooi_ = 0;
  int16_t bufRijen_ = 0;
  bool naarBuf_ = false;
  int16_t by0_ = 0, by1_ = 63;
};
