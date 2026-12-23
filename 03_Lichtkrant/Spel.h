// Spel.h - Pong en Snake op de lichtkrant (versie 5.52), met je telefoon als bediening (pagina /spel).
// Tekent alleen wat verandert (geen heel scherm opnieuw), dus het beeld knippert niet. G is het scherm: drawPixel, fillRect, drawChar en
// color565. Alleen rekenen en tekenen, geen netwerk: te testen op de computer (extra-test/test.cpp).
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

enum SpelSoort : uint8_t { SP_PONG = 0, SP_SNAKE = 1 };
enum SpelFase : uint8_t { SF_WACHT, SF_TEL, SF_SPEEL, SF_AF, SF_KLAAR };  // wachten op spelers, aftellen, spelen, net af (knipperen), uitslag
enum SpelGeluid : uint8_t { SG_NIETS, SG_TIK, SG_PUNT, SG_HAP, SG_AF, SG_WIN };
#define PONG_TOT 7          // wie het eerst 7 punten heeft, wint
#define PONG_H 14           // hoogte van een batje
#define SNK_B 32
#define SNK_H 14
#define SNK_Y 8             // het speelveld van Snake begint onder de scorebalk
#define SNK_MAX (SNK_B * SNK_H)

class Spel {
 public:
  uint8_t soort = SP_PONG, spelers = 1, niveau = 1;
  bool doorMuur = false;    // Snake: aan de andere kant weer het scherm in
  SpelFase fase = SF_WACHT;
  uint8_t punt[2] = {0, 0}; // Pong: links en rechts
  uint16_t score = 0, record = 0;
  bool nieuwRecord = false;
  uint8_t winnaar = 0;      // Pong: 1 = links, 2 = rechts
  uint8_t geluid = SG_NIETS;// laatste gebeurtenis; de aanroeper zet hem terug op SG_NIETS
  bool veranderd = true;    // score of fase veranderd: de telefoons een bericht sturen

  void begin(uint8_t srt, uint8_t aantal, uint8_t niv, bool muur, uint16_t rec, uint32_t zaad) {
    soort = srt; spelers = aantal < 2 ? 1 : 2; niveau = niv > 2 ? 2 : niv; doorMuur = muur; record = rec;
    rnd_ = zaad ? zaad : 1;
    fase = SF_WACHT;
    veranderd = true;
    herstel();
  }
  // Iedereen is er (of iemand drukt op 'opnieuw'): aftellen en spelen
  void start(uint32_t nu) {
    herstel();
    fase = SF_TEL;
    faseMs_ = nu;
    veranderd = alles_ = true;
  }
  // Na een onderbreking (belangrijke melding): opnieuw aftellen vanaf dezelfde stand
  void hervat(uint32_t nu) {
    alles_ = true;
    if (fase == SF_SPEEL || fase == SF_TEL) { fase = SF_TEL; faseMs_ = nu; veranderd = true; }
    vorige_ = nu;
  }
  void wacht() { if (fase != SF_WACHT) { fase = SF_WACHT; veranderd = alles_ = true; } }

  void batje(uint8_t speler, int plek) {  // plek 0 (boven) tot 255 (onder)
    if (speler > 1) return;
    if (plek < 0) plek = 0;
    if (plek > 255) plek = 255;
    doel_[speler] = plek * (64 - PONG_H) / 255.0f;
  }
  void richting(char c) {  // u, d, l, r
    int8_t r = c == 'u' ? 0 : c == 'r' ? 1 : c == 'd' ? 2 : c == 'l' ? 3 : -1;
    if (r < 0 || soort != SP_SNAKE || (fase != SF_SPEEL && fase != SF_TEL)) return;
    int8_t laatst = nBocht_ ? bocht_[nBocht_ - 1] : richting_;
    if (r == laatst || r == (laatst + 2) % 4) return;  // zelfde kant op of achteruit: doet niets
    if (nBocht_ < 3) bocht_[nBocht_++] = r;             // snelle bochten achter elkaar onthouden
  }

  // Eén stap: vooruitrekenen tot nu en tekenen wat verandert.
  template <class G> void stap(G *g, uint32_t nu, bool alles) {
    if (alles) alles_ = true;
    uint32_t dt = nu - vorige_;
    if (vorige_ == 0 || dt > 200) { vorige_ = nu; dt = 0; }  // eerste keer of lang niet getekend: niets overslaan
    int n = 0;
    while (nu - vorige_ >= 20 && n++ < 10) { vorige_ += 20; tik(vorige_); }
    teken(g, nu);
  }

 private:
  uint32_t rnd_ = 1, vorige_ = 0, faseMs_ = 0;
  bool alles_ = true;
  SpelFase getekend_ = SF_WACHT;
  int8_t telGetekend_ = -1;
  // Pong
  float doel_[2], bat_[2], bx_, by_, vx_, vy_, snel_, fout_;
  int16_t oBat_[2], oBx_, oBy_;
  uint8_t oPunt_[2];
  int8_t serveer_ = 1;
  uint16_t pauze_ = 0;  // tikken wachten na een punt
  // Snake: het lijf als ring van vakjes (nummer = y * 32 + x)
  uint16_t lijf_[SNK_MAX];
  uint16_t kop_ = 0, lang_ = 0;  // plek van de kop in lijf_, lengte
  uint8_t richting_ = 1, bocht_[3], nBocht_ = 0;
  uint16_t eten_ = 0;
  uint16_t groei_ = 0;
  uint32_t stapOver_ = 0;        // tikken tot de volgende stap (in ms)
  uint16_t oScore_ = 0xFFFF;
  // wat er sinds de vorige keer tekenen veranderde
  uint16_t wisVan_[10], wisNaar_[10];
  uint8_t nWis_ = 0;
  uint16_t erbij_ = 0;           // aantal nieuwe vakjes aan de kop
  bool etenNieuw_ = false;

  uint32_t kans(uint32_t n) { rnd_ ^= rnd_ << 13; rnd_ ^= rnd_ >> 17; rnd_ ^= rnd_ << 5; return n ? rnd_ % n : 0; }

  void herstel() {
    punt[0] = punt[1] = 0;
    score = 0;
    nieuwRecord = false;
    winnaar = 0;
    vorige_ = 0;
    alles_ = true;
    doel_[0] = doel_[1] = bat_[0] = bat_[1] = (64 - PONG_H) / 2.0f;
    serveer_ = kans(2) ? 1 : -1;
    opslag();
    richting_ = 1;
    nBocht_ = 0;
    kop_ = 0;
    lang_ = 0;
    for (int i = 0; i < 4; i++) { lijf_[i] = 7 * SNK_B + 6 + i; }
    kop_ = 3;
    lang_ = 4;
    groei_ = 0;
    stapOver_ = 0;
    nWis_ = 0;
    erbij_ = 0;
    legEten();
  }
  // ---------- Pong
  void opslag() {
    bx_ = 62.5f;
    by_ = 20 + kans(24);
    snel_ = niveau == 0 ? 1.05f : niveau == 1 ? 1.35f : 1.65f;
    vx_ = serveer_ * snel_ * 0.92f;
    vy_ = (kans(2) ? 1 : -1) * snel_ * 0.39f;
    fout_ = 0;
    pauze_ = 40;
  }
  void tikPong() {
    // batjes schuiven vlot naar de plek van de duim; de computer volgt de bal met een vaste snelheid en een foutje
    if (spelers == 1) {
      static const float VLUG[3] = {0.62f, 0.95f, 1.35f};
      float mik = vx_ > 0 ? by_ + 1.5f - PONG_H / 2.0f + fout_ : (64 - PONG_H) / 2.0f;
      float d = mik - bat_[1], m = VLUG[niveau] * (vx_ > 0 ? 1.0f : 0.5f);
      if (d > m) d = m;
      if (d < -m) d = -m;
      doel_[1] = bat_[1] + d;
    }
    schuifBatjes();
    if (pauze_) { pauze_--; return; }
    float ox = bx_;
    bx_ += vx_;
    by_ += vy_;
    if (by_ < 0) { by_ = -by_; vy_ = -vy_; }
    if (by_ > 61) { by_ = 122 - by_; vy_ = -vy_; }
    if (vx_ < 0 && ox >= 5 && bx_ < 5) raak(0, 5);
    else if (vx_ > 0 && ox <= 120 && bx_ > 120) raak(1, 120);
    if (bx_ < -4) erbij(1);
    else if (bx_ > 129) erbij(0);
  }
  void schuifBatjes() {  // ook tijdens het aftellen, zodat je alvast voelt hoe het werkt
    for (int i = 0; i < 2; i++) {
      float d = doel_[i] - bat_[i];
      if (d > 5) d = 5;
      if (d < -5) d = -5;
      bat_[i] += d;
      if (bat_[i] < 0) bat_[i] = 0;
      if (bat_[i] > 64 - PONG_H) bat_[i] = 64 - PONG_H;
    }
  }
  void raak(int i, float x) {
    float d = by_ + 1.5f - bat_[i];
    if (d < -2 || d > PONG_H + 2) return;  // mis
    float h = (d - PONG_H / 2.0f) / (PONG_H / 2.0f + 2);  // -1 boven, 1 onder: daar hangt de hoek van af
    if (h < -1) h = -1;
    if (h > 1) h = 1;
    snel_ *= 1.055f;
    if (snel_ > 3.1f) snel_ = 3.1f;
    float vy = h * 0.72f + (kans(100) / 100.0f - 0.5f) * 0.12f;
    vy_ = vy * snel_;
    vx_ = (i ? -1 : 1) * sqrtf(1 - vy * vy > 0.2f ? 1 - vy * vy : 0.2f) * snel_;
    bx_ = x;
    geluid = SG_TIK;
    // de computer mikt elke keer een beetje naast het midden; op 'makkelijk' vaak zo ver dat hij mist
    if (i == 0) { float f = niveau == 0 ? 9.5f : niveau == 1 ? 7.5f : 5.0f; fout_ = (kans(200) / 100.0f - 1) * f; }
  }
  void erbij(int i) {
    punt[i]++;
    veranderd = true;
    geluid = SG_PUNT;
    serveer_ = i ? 1 : -1;  // wie het punt verloor, krijgt de bal niet meteen naar zich toe
    if (punt[i] >= PONG_TOT) { winnaar = i + 1; fase = SF_AF; geluid = SG_WIN; }
    opslag();
  }
  // ---------- Snake
  uint16_t vakje(uint16_t i) const { return lijf_[(kop_ + SNK_MAX - i) % SNK_MAX]; }  // 0 = kop
  bool bezet(uint16_t v, uint16_t tot) const { for (uint16_t i = 0; i < tot; i++) if (vakje(i) == v) return true; return false; }
  void legEten() {
    if (lang_ >= SNK_MAX) return;
    uint16_t v = kans(SNK_MAX);
    while (bezet(v, lang_)) v = (v + 1) % SNK_MAX;
    eten_ = v;
    etenNieuw_ = true;
  }
  uint16_t stapMs() const {  // steeds iets sneller
    int basis = niveau == 0 ? 190 : niveau == 1 ? 150 : 115;
    int ms = basis - score * 2;
    int min = niveau == 0 ? 110 : niveau == 1 ? 80 : 60;
    return ms < min ? min : ms;
  }
  void tikSnake() {
    stapOver_ += 20;
    if (stapOver_ < stapMs()) return;
    stapOver_ -= stapMs();
    if (nBocht_) { richting_ = bocht_[0]; bocht_[0] = bocht_[1]; bocht_[1] = bocht_[2]; nBocht_--; }
    uint16_t k = vakje(0);
    int x = k % SNK_B, y = k / SNK_B;
    if (richting_ == 0) y--; else if (richting_ == 1) x++; else if (richting_ == 2) y++; else x--;
    if (x < 0 || y < 0 || x >= SNK_B || y >= SNK_H) {
      if (!doorMuur) { af(); return; }
      x = (x + SNK_B) % SNK_B;
      y = (y + SNK_H) % SNK_H;
    }
    uint16_t v = y * SNK_B + x;
    if (bezet(v, groei_ ? lang_ : lang_ - 1)) { af(); return; }  // het laatste vakje van de staart schuift net weg
    if (groei_) { groei_--; lang_++; }
    else if (nWis_ < 10) { wisVan_[nWis_] = vakje(lang_ - 1); wisNaar_[nWis_++] = vakje(lang_ - 2); }
    else alles_ = true;
    kop_ = (kop_ + 1) % SNK_MAX;
    lijf_[kop_] = v;
    erbij_++;
    if (v == eten_) {
      score++;
      groei_ += 2;
      geluid = SG_HAP;
      veranderd = true;
      legEten();
    }
  }
  void af() {
    fase = SF_AF;
    geluid = SG_AF;
    if (score > record) { record = score; nieuwRecord = true; }
    veranderd = true;
  }
  void tik(uint32_t nu) {
    if (fase == SF_TEL && nu - faseMs_ >= 2400) { fase = SF_SPEEL; veranderd = true; }
    if (fase == SF_AF) {
      if (!afMs_) afMs_ = nu;
      if (nu - afMs_ >= 1200) { fase = SF_KLAAR; afMs_ = 0; veranderd = true; }
      return;
    }
    afMs_ = 0;
    if (fase == SF_TEL && soort == SP_PONG) schuifBatjes();
    if (fase != SF_SPEEL) return;
    if (soort == SP_PONG) tikPong(); else tikSnake();
  }
  uint32_t afMs_ = 0;

  // ---------- tekenen
  template <class G> static void woord(G *g, const char *s, int16_t x, int16_t y, uint8_t sz, uint16_t k) {
    for (; *s; s++, x += 6 * sz) g->drawChar(x, y, *s, k, k, sz);
  }
  template <class G> static void midden(G *g, const char *s, int16_t y, uint8_t sz, uint16_t k) { woord(g, s, (128 - ((int)strlen(s) * 6 - 1) * sz) / 2, y, sz, k); }
  template <class G> void teken(G *g, uint32_t nu) {
    const uint16_t zwart = 0, wit = g->color565(255, 255, 255), grijs = g->color565(110, 110, 110), geel = g->color565(255, 200, 0), groen = g->color565(40, 220, 90);
    int8_t tel = fase == SF_TEL ? 3 - (int)((nu - faseMs_) / 800) : -1;
    if (fase == SF_TEL && tel < 1) tel = 1;
    if (fase != getekend_ || tel != telGetekend_) {
      if (fase != SF_AF) alles_ = true;  // andere stand: opnieuw opbouwen (behalve het knipperen aan het eind)
      getekend_ = fase;
      telGetekend_ = tel;
    }
    if (fase == SF_WACHT) {
      if (!alles_) return;
      alles_ = false;
      g->fillRect(0, 0, 128, 64, zwart);
      midden(g, soort == SP_PONG ? "PONG" : "SNAKE", 8, 3, soort == SP_PONG ? geel : groen);
      midden(g, "PAK JE TELEFOON", 38, 1, wit);
      midden(g, spelers == 2 ? "2 SPELERS" : "1 SPELER", 50, 1, grijs);
      return;
    }
    if (fase == SF_KLAAR) {
      if (!alles_) return;
      alles_ = false;
      g->fillRect(0, 0, 128, 64, zwart);
      char b[24];
      if (soort == SP_PONG) {
        midden(g, spelers == 2 ? (winnaar == 1 ? "LINKS WINT" : "RECHTS WINT") : winnaar == 1 ? "GEWONNEN!" : "VERLOREN", 8, spelers == 2 ? 1 : 2, winnaar == 1 || spelers == 2 ? groen : g->color565(255, 60, 40));
        snprintf(b, sizeof(b), "%d-%d", punt[0], punt[1]);
        midden(g, b, 29, 2, wit);
      } else {
        midden(g, nieuwRecord ? "RECORD!" : "AF!", 6, 2, nieuwRecord ? groen : g->color565(255, 60, 40));
        snprintf(b, sizeof(b), "SCORE %d", score);
        midden(g, b, 27, 2, wit);
        if (!nieuwRecord) { snprintf(b, sizeof(b), "RECORD %d", record); midden(g, b, 45, 1, grijs); }
      }
      midden(g, "NOG EEN KEER?", 55, 1, geel);
      return;
    }
    if (soort == SP_PONG) tekenPong(g, nu, tel); else tekenSnake(g, nu, tel);
  }
  // achtergrond van Pong op één plek: middenlijn en de score, om een gewist stukje weer goed te zetten
  static bool cijferPunt(uint8_t c, int16_t x, int16_t y) {  // cijfers van 3x5, dubbel zo groot
    static const uint16_t C[10] = {0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF};
    if (x < 0 || y < 0 || x >= 6 || y >= 10 || c > 9) return false;
    return (C[c] >> (14 - ((y / 2) * 3 + x / 2))) & 1;
  }
  template <class G> void grond(G *g, int16_t x0, int16_t y0, int16_t w, int16_t h) {
    const uint16_t lijn = g->color565(50, 50, 50), cijf = g->color565(120, 120, 120);
    for (int16_t y = y0; y < y0 + h; y++)
      for (int16_t x = x0; x < x0 + w; x++) {
        if (x < 0 || y < 0 || x >= 128 || y >= 64) continue;
        uint16_t k = 0;
        if ((x == 63 || x == 64) && (y % 8) < 4) k = lijn;
        if (y >= 2 && y < 12 && (cijferPunt(punt[0], x - 50, y - 2) || cijferPunt(punt[1], x - 72, y - 2))) k = cijf;
        g->drawPixel(x, y, k);
      }
  }
  template <class G> void tekenPong(G *g, uint32_t nu, int8_t tel) {
    const uint16_t L = g->color565(60, 170, 255), R = g->color565(255, 120, 40), bal = g->color565(255, 255, 255);
    int16_t b0 = (int16_t)(bat_[0] + 0.5f), b1 = (int16_t)(bat_[1] + 0.5f), x = (int16_t)lroundf(bx_), y = (int16_t)lroundf(by_);
    bool knip = fase == SF_AF && ((nu / 150) & 1);
    if (alles_) {
      alles_ = false;
      g->fillRect(0, 0, 128, 64, 0);
      grond(g, 50, 0, 28, 64);
      oPunt_[0] = punt[0]; oPunt_[1] = punt[1];
      oBat_[0] = b0; oBat_[1] = b1;
      oBx_ = x; oBy_ = y;
      if (tel > 0) { char t[2] = {(char)('0' + tel), 0}; g->fillRect(52, 24, 24, 24, 0); midden(g, t, 26, 3, g->color565(255, 200, 0)); }
    } else {
      if (oPunt_[0] != punt[0] || oPunt_[1] != punt[1]) { oPunt_[0] = punt[0]; oPunt_[1] = punt[1]; grond(g, 50, 2, 28, 10); }
      if (oBx_ != x || oBy_ != y) grond(g, oBx_, oBy_, 3, 3);
      oBx_ = x; oBy_ = y;
      for (int i = 0; i < 2; i++) {
        int16_t nu_ = i ? b1 : b0, px = i ? 123 : 3;
        if (oBat_[i] < nu_) g->fillRect(px, oBat_[i], 2, nu_ - oBat_[i] < PONG_H ? nu_ - oBat_[i] : PONG_H, 0);
        else if (oBat_[i] > nu_) { int16_t d = oBat_[i] - nu_ < PONG_H ? oBat_[i] - nu_ : PONG_H; g->fillRect(px, oBat_[i] + PONG_H - d, 2, d, 0); }
        oBat_[i] = nu_;
      }
    }
    g->fillRect(3, b0, 2, PONG_H, knip && winnaar == 1 ? 0 : L);
    g->fillRect(123, b1, 2, PONG_H, knip && winnaar == 2 ? 0 : R);
    if (fase == SF_SPEEL) for (int16_t j = 0; j < 3; j++) for (int16_t i = 0; i < 3; i++) if (x + i >= 0 && x + i < 128) g->drawPixel(x + i, y + j, bal);
  }
  // Snake: elk vakje is 4x4; het lijf is 3 breed met een verbinding naar het volgende vakje, zo zie je de bochten goed
  template <class G> void vak(G *g, uint16_t v, uint16_t k) { g->fillRect((v % SNK_B) * 4, SNK_Y + (v / SNK_B) * 4, 3, 3, k); }
  template <class G> void brug(G *g, uint16_t a, uint16_t b, uint16_t k) {
    int ax = a % SNK_B, ay = a / SNK_B, bx = b % SNK_B, by = b / SNK_B;
    if (ay == by && abs(ax - bx) == 1) g->fillRect((ax < bx ? ax : bx) * 4 + 3, SNK_Y + ay * 4, 1, 3, k);
    else if (ax == bx && abs(ay - by) == 1) g->fillRect(ax * 4, SNK_Y + (ay < by ? ay : by) * 4 + 3, 3, 1, k);
  }
  template <class G> void balk(G *g) {
    char b[24];
    g->fillRect(0, 0, 128, 7, 0);
    snprintf(b, sizeof(b), "%d", score);
    woord(g, b, 1, 0, 1, g->color565(255, 255, 255));
    snprintf(b, sizeof(b), "TOP %d", record > score ? record : score);
    woord(g, b, 128 - (int)strlen(b) * 6, 0, 1, g->color565(110, 110, 110));
    oScore_ = score;
  }
  template <class G> void tekenSnake(G *g, uint32_t nu, int8_t tel) {
    const uint16_t lijf = g->color565(30, 190, 70), kop = g->color565(190, 255, 60), rood = g->color565(255, 40, 30);
    bool knip = fase == SF_AF;
    if (alles_ || knip) {
      if (alles_) {
        g->fillRect(0, 0, 128, 64, 0);
        balk(g);
        for (int16_t x = 0; x < 128; x++) if (!doorMuur || (x & 3) == 0) g->drawPixel(x, 7, g->color565(70, 70, 70));
        alles_ = false;
        etenNieuw_ = true;
      }
      uint16_t k = knip ? (((nu / 150) & 1) ? rood : lijf) : lijf;
      for (uint16_t i = lang_; i-- > 0;) {
        vak(g, vakje(i), i ? k : knip ? rood : kop);
        if (i + 1 < lang_) brug(g, vakje(i), vakje(i + 1), k);
      }
      nWis_ = 0;
      erbij_ = 0;
      if (tel > 0) { char t[2] = {(char)('0' + tel), 0}; midden(g, t, 14, 2, g->color565(255, 200, 0)); }
    } else {
      for (int i = 0; i < nWis_; i++) {
        if (!bezet(wisVan_[i], lang_)) vak(g, wisVan_[i], 0);
        brug(g, wisVan_[i], wisNaar_[i], 0);
      }
      nWis_ = 0;
      if (erbij_) {
        for (int i = erbij_ < lang_ ? erbij_ : lang_ - 1; i-- > 0;) {
          vak(g, vakje(i + 1), lijf);
          brug(g, vakje(i), vakje(i + 1), lijf);
          vak(g, vakje(i), kop);
        }
        erbij_ = 0;
      }
      if (oScore_ != score) balk(g);
    }
    if (etenNieuw_ && !bezet(eten_, lang_)) { vak(g, eten_, rood); etenNieuw_ = false; }
  }
};
