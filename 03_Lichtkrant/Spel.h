// Spel.h - de spelletjes op de lichtkrant (5.84, 5.87): Snake, Tetris, kruisje rondje, kamertje verhuren, vier op een rij, reactietest,
// Flappy Yuki, kleurenreeks, galgje, zeeslag en (5.88) Snake met twee. Je telefoon is de bediening (/spel).
// Alleen rekenen en tekenen, geen netwerk: te testen op de computer (extra-test/test.cpp). G is het scherm: drawPixel, fillRect,
// drawChar en color565. Snake en Tetris tekenen alleen de vakjes die veranderen, zodat het beeld niet knippert.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum SpelSoort : uint8_t { SP_SNAKE, SP_TETRIS, SP_KRUISJE, SP_KAMER, SP_VIER, SP_REACTIE, SP_YUKI, SP_KLEUR, SP_GALG, SP_ZEE, SP_DUEL, SP_AANTAL };
enum SpelFase : uint8_t { SF_WACHT, SF_TEL, SF_SPEEL, SF_KLAAR };

#define SNK_B 32
#define SNK_H 14
#define TET_B 10
#define TET_H 20
#define KAMER_LIJNEN 40  // 0..19 liggend (5 rijen van 4), 20..39 staand (4 rijen van 5)
#define SPEL_NAAM 9      // 8 letters en een nul
#define GALG_MAX 10      // letters in een galgje-woord
#define REACTIE_TOT 3    // wie het eerst 3 rondes wint
#define ZEE_B 8
#define DUEL_MAX 224     // Snake met twee (5.88): zo lang kan elke slang worden

struct SpelTop { char naam[SPEL_NAAM]; uint16_t score; };

class Spel {
 public:
  uint8_t soort = SP_SNAKE;
  SpelFase fase = SF_WACHT;
  uint8_t beurt = 0, winnaar = 0;  // winnaar: 0 nog niet, 1 of 2, 3 = gelijk
  uint16_t score = 0;              // Snake en Tetris
  uint8_t punt[2] = {0, 0};        // kamertjes
  char naam[2][SPEL_NAAM] = {"", ""};
  SpelTop top[3] = {};
  uint16_t versie = 0;             // loopt op bij elke verandering die de telefoons moeten weten
  bool bewaarTop = false;          // de toplijst is veranderd en moet bewaard

  static bool alleen(uint8_t s) { return s == SP_SNAKE || s == SP_TETRIS || s == SP_YUKI || s == SP_KLEUR; }
  uint8_t spelers() const { return alleen(soort) ? 1 : 2; }

  void begin(uint8_t s, uint32_t zaad) {
    soort = s < SP_AANTAL ? s : 0;
    rnd_ = zaad ? zaad : 1;
    naam[0][0] = naam[1][0] = 0;
    memset(top, 0, sizeof(top));
    kiezer_ = 1;
    herstel();
    fase = SF_WACHT;
  }
  void start(uint32_t nu) {
    if (soort == SP_GALG) kiezer_ ^= 1;  // de volgende keer kiest de ander het woord
    herstel();
    fase = spelers() == 1 || soort == SP_DUEL ? SF_TEL : SF_SPEEL;
    if (soort == SP_REACTIE) nieuweRonde(nu);
    telMs_ = vorige_ = nu;
    versie++;
  }
  // na een onderbreking (melding): eerst weer aftellen
  void hervat(uint32_t nu) {
    if ((spelers() == 1 || soort == SP_DUEL) && (fase == SF_SPEEL || fase == SF_TEL)) { fase = SF_TEL; telMs_ = nu; versie++; }
    if (soort == SP_REACTIE && fase == SF_SPEEL) nieuweRonde(nu);
    if (soort == SP_KLEUR) { toonStap_ = -1; volgtMs_ = nu; }  // de reeks opnieuw laten zien
    vorige_ = nu;
  }

  // Bediening van Snake en Tetris: l, r, u, d, a (a = blok in één keer laten vallen)
  void toets(char c, uint8_t speler = 0) {
    if (fase != SF_SPEEL && fase != SF_TEL) return;
    if (soort == SP_DUEL) {
      int8_t r = c == 'u' ? 0 : c == 'r' ? 1 : c == 'd' ? 2 : c == 'l' ? 3 : -1;
      if (r < 0 || speler > 1) return;
      Slang &s = slang_[speler];
      int8_t laatst = s.n ? s.bocht[s.n - 1] : s.richting;
      if (r != laatst && r != (laatst + 2) % 4 && s.n < 2) s.bocht[s.n++] = r;
    } else if (soort == SP_SNAKE) {
      int8_t r = c == 'u' ? 0 : c == 'r' ? 1 : c == 'd' ? 2 : c == 'l' ? 3 : -1;
      if (r < 0) return;
      int8_t laatst = nBocht_ ? bocht_[nBocht_ - 1] : richting_;
      if (r != laatst && r != (laatst + 2) % 4 && nBocht_ < 3) bocht_[nBocht_++] = r;
    } else if (soort == SP_TETRIS && fase == SF_SPEEL) {
      if (c == 'l') schuif(-1);
      else if (c == 'r') schuif(1);
      else if (c == 'u') draai();
      else if (c == 'd') zak();
      else if (c == 'a') { while (past(bx_, by_ + 1, br_)) by_++; zak(); }
    } else if (soort == SP_YUKI && fase == SF_SPEEL) {
      if (c == 'u' || c == 'a') vy_ = -18;
    }
  }
  // Galgje: de kiezer stuurt het woord
  bool woordIn(uint8_t speler, const char *w) {
    if (soort != SP_GALG || fase != SF_SPEEL || speler != kiezer_ || woord_[0]) return false;
    int n = 0;
    for (; *w && n < GALG_MAX; w++) {
      char c = *w;
      if (c >= 'a' && c <= 'z') c -= 32;
      if (c >= 'A' && c <= 'Z') woord_[n++] = c;
    }
    woord_[n] = 0;
    if (n < 2) { woord_[0] = 0; return false; }
    beurt = kiezer_ ^ 1;
    versie++;
    return true;
  }
  // Een zet bij kruisje rondje (0..8) of kamertje verhuren (0..39). Geeft false als dat niet mag.
  bool zet(uint8_t speler, int n, uint32_t nu = 0) {
    if (fase != SF_SPEEL || speler > 1) return false;
    if (soort == SP_REACTIE) return tik(speler, nu);
    if (soort == SP_KLEUR) return kleur(n, nu);
    if (soort == SP_YUKI) { vy_ = -18; return true; }
    if (speler != beurt) return false;
    if (soort == SP_KRUISJE) {
      if (n < 0 || n > 8 || bord_[n]) return false;
      bord_[n] = speler + 1;
      static const uint8_t R[8][3] = {{0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {0, 3, 6}, {1, 4, 7}, {2, 5, 8}, {0, 4, 8}, {2, 4, 6}};
      for (auto &r : R)
        if (bord_[r[0]] == speler + 1 && bord_[r[1]] == speler + 1 && bord_[r[2]] == speler + 1) klaar(speler + 1);
      if (fase == SF_SPEEL && !memchr(bord_, 0, 9)) klaar(3);
      beurt ^= 1;
    } else if (soort == SP_KAMER) {
      if (n < 0 || n >= KAMER_LIJNEN || bord_[n]) return false;
      bord_[n] = speler + 1;
      bool gesloten = false;
      for (int v = 0; v < 16; v++) {
        int x = v % 4, y = v / 4;
        if (!bord_[40 + v] && bord_[y * 4 + x] && bord_[(y + 1) * 4 + x] && bord_[20 + y * 5 + x] && bord_[20 + y * 5 + x + 1]) {
          bord_[40 + v] = speler + 1;
          punt[speler]++;
          gesloten = true;
        }
      }
      if (punt[0] + punt[1] == 16) klaar(punt[0] > punt[1] ? 1 : punt[1] > punt[0] ? 2 : 3);
      if (!gesloten) beurt ^= 1;  // een hokje dicht: nog een keer
    } else if (soort == SP_VIER) {  // n = kolom; de schijf valt naar beneden
      if (n < 0 || n > 6 || bord_[n]) return false;
      int y = 5;
      while (bord_[y * 7 + n]) y--;
      bord_[y * 7 + n] = speler + 1;
      if (vierOpRij(n, y)) klaar(speler + 1);
      else if (!memchr(bord_, 0, 7)) klaar(3);
      beurt ^= 1;
    } else if (soort == SP_GALG) {  // n = letter 0..25
      if (n < 0 || n > 25 || !woord_[0] || (gebruikt_ >> n & 1)) return false;
      gebruikt_ |= 1u << n;
      if (!strchr(woord_, 'A' + n)) fouten_++;
      bool alles = true;
      for (const char *w = woord_; *w; w++) alles = alles && (gebruikt_ >> (*w - 'A') & 1);
      if (alles) klaar(beurt + 1);
      else if (fouten_ >= 6) klaar(kiezer_ + 1);
    } else if (soort == SP_ZEE) {  // n = vakje 0..63 bij de ander
      if (n < 0 || n >= ZEE_B * ZEE_B || bord_[128 + speler * 64 + n]) return false;
      bool raak = bord_[(speler ^ 1) * 64 + n];
      bord_[128 + speler * 64 + n] = raak ? 2 : 1;
      if (raak && ++punt[speler] >= 12) klaar(speler + 1);
      if (!raak) beurt ^= 1;  // raak: nog een keer
    } else return false;
    versie++;
    return true;
  }
  // Het bord als tekst voor de telefoon van speler wie (0 of 1). Hooguit 100 tekens.
  void bordTekst(char *uit, int wie) const {
    int n = 0;
    if (soort == SP_KRUISJE || soort == SP_KAMER || soort == SP_VIER) {
      int m = soort == SP_KRUISJE ? 9 : soort == SP_KAMER ? 56 : 42;
      for (; n < m; n++) uit[n] = '0' + bord_[n];
    } else if (soort == SP_ZEE) {  // per vakje: mijn zee (0 water, 1 schip, 2 mis, 3 raak) + 4x mijn schot (0 niet, 1 mis, 2 raak)
      for (; n < 64; n++) {
        int schot = wie >= 0 ? bord_[128 + (wie ^ 1) * 64 + n] : 0;
        int zee = schot == 2 ? 3 : schot == 1 ? 2 : wie >= 0 && bord_[wie * 64 + n] ? 1 : 0;
        uit[n] = '0' + zee + 4 * (wie >= 0 ? bord_[128 + wie * 64 + n] : 0);
      }
    } else if (soort == SP_GALG && woord_[0]) {  // woord met streepjes, komma, geraden letters
      bool zie = wie == kiezer_ || fase == SF_KLAAR;
      for (const char *w = woord_; *w; w++) uit[n++] = zie || (gebruikt_ >> (*w - 'A') & 1) ? *w : '_';
      uit[n++] = ',';
      for (int c = 0; c < 26; c++)
        if (gebruikt_ >> c & 1) uit[n++] = 'A' + c;
    } else if (soort == SP_GALG) uit[n++] = ',';
    else if (soort == SP_KLEUR && fase == SF_SPEEL) uit[n++] = toonStap_ < KLEUR_KLAAR ? '0' : '1';  // 1 = nu natikken
    uit[n] = 0;
  }
  // Zet een score in de toplijst. Geeft true als hij erin kwam.
  bool inTop() {
    if (spelers() != 1 || !score) return false;
    for (int i = 0; i < 3; i++)
      if (score > top[i].score) {
        for (int j = 2; j > i; j--) top[j] = top[j - 1];
        snprintf(top[i].naam, SPEL_NAAM, "%s", naam[0]);
        top[i].score = score;
        return true;
      }
    return false;
  }

  template <class G> void stap(G *g, uint32_t nu, bool alles) {
    if (fase == SF_TEL && nu - telMs_ >= 2400) { fase = SF_SPEEL; vorige_ = volgtMs_ = nu; versie++; }
    if (fase == SF_SPEEL && soort == SP_REACTIE) stapReactie(nu);
    else if (fase == SF_SPEEL && soort == SP_KLEUR) stapKleur(nu);
    else if (fase == SF_SPEEL && soort == SP_YUKI) stapYuki(nu);
    else if (fase == SF_SPEEL && spelers() == 1) {
      if (nu - vorige_ > 2000) vorige_ = nu;
      if (nu - vorige_ >= stapMs()) {
        vorige_ = nu;
        if (soort == SP_SNAKE) kruip(); else zak();
      }
    } else if (fase == SF_SPEEL && soort == SP_DUEL) {
      if (nu - vorige_ > 2000) vorige_ = nu;
      if (nu - vorige_ >= 160) { vorige_ = nu; kruipDuel(); }
    }
    teken(g, nu, alles);
  }

 private:
  uint32_t rnd_ = 1, vorige_ = 0, telMs_ = 0;
  uint8_t bord_[256];                 // kruisje: 9, kamertje: 40+16, vier: 42, Tetris: 200, zeeslag: 2x64 schepen en 2x64 schoten
  uint8_t oud_[SNK_B * SNK_H];        // wat er op het scherm staat (255 = onbekend)
  // Snake: het lijf als ring van vakjes (y * 32 + x)
  uint16_t lijf_[SNK_B * SNK_H];
  uint16_t kop_ = 0, lang_ = 0, eten_ = 0, groei_ = 0;
  int8_t richting_ = 1, bocht_[3], nBocht_ = 0;
  // Snake met twee: elke slang krijgt een helft van lijf_
  struct Slang { uint16_t kop, lang, groei; int8_t richting, bocht[2], n; } slang_[2];
  // Tetris
  uint8_t blok_ = 0, volgend_ = 0;
  int8_t bx_ = 3, by_ = 0, br_ = 0;
  uint16_t regels_ = 0;
  // reactietest: 0 rood wachten, 1 groen, 2 uitslag van de ronde
  uint8_t ronde_ = 0, rondeWinnaar_ = 0;
  bool teVroeg_ = false;
  uint16_t reactieMs_ = 0;
  uint32_t volgtMs_ = 0;
  // Flappy Yuki: hoogte en snelheid in 1/8 punt, drie buizen
  int16_t yy_ = 0, vy_ = 0, buis_[3], gat_[3];
  bool voorbij_[3];
  // kleurenreeks
  static const int KLEUR_KLAAR = 1000;
  uint8_t reeks_[64];
  uint8_t lengte_ = 0, plek_ = 0;
  int16_t toonStap_ = -1, licht_ = -1;  // toonStap_: welk blokje nu oplicht (KLEUR_KLAAR = de speler is), licht_: kleur die brandt
  // galgje
  char woord_[GALG_MAX + 1] = "";
  uint32_t gebruikt_ = 0;
  uint8_t fouten_ = 0, kiezer_ = 1;
  // wat er het laatst aan tekst getekend is
  uint32_t tekstSom_ = 0;
  uint8_t getekend_ = 255;
  int8_t telGetekend_ = -1;

  uint32_t kans(uint32_t n) { rnd_ ^= rnd_ << 13; rnd_ ^= rnd_ >> 17; rnd_ ^= rnd_ << 5; return rnd_ % n; }
  void klaar(uint8_t w) {
    fase = SF_KLAAR; winnaar = w; versie++;
    if (inTop()) bewaarTop = true;
  }
  uint16_t stapMs() const {
    int ms = soort == SP_SNAKE ? 170 - score * 3 : 600 - regels_ * 18;
    int min = soort == SP_SNAKE ? 85 : 110;
    return ms < min ? min : ms;
  }
  void herstel() {
    memset(bord_, 0, sizeof(bord_));
    memset(oud_, 255, sizeof(oud_));
    score = 0; punt[0] = punt[1] = 0; winnaar = 0;
    beurt = spelers() == 2 ? kans(2) : 0;
    richting_ = 1; nBocht_ = 0; groei_ = 0; kop_ = 3; lang_ = 4;
    for (int i = 0; i < 4; i++) lijf_[i] = 7 * SNK_B + 6 + i;
    legEten();
    regels_ = 0;
    volgend_ = kans(7);
    nieuwBlok();
    getekend_ = 255;
    ronde_ = 0; reactieMs_ = 0; teVroeg_ = false;
    yy_ = 28 * 8; vy_ = 0;
    for (int i = 0; i < 3; i++) { buis_[i] = 128 + i * 48; gat_[i] = 10 + kans(22); voorbij_[i] = false; }
    lengte_ = 0; plek_ = 0; toonStap_ = -1; licht_ = -1;
    woord_[0] = 0; gebruikt_ = 0; fouten_ = 0;
    if (soort == SP_GALG) beurt = kiezer_;
    if (soort == SP_ZEE) legSchepen();
    if (soort == SP_DUEL) legDuel();
  }
  // ---------- Snake met twee: rood begint links, blauw rechts. Muur, eigen lijf of de ander raken = af.
  uint16_t duelVak(int p, uint16_t i) const { return lijf_[p * DUEL_MAX + (slang_[p].kop + DUEL_MAX - i) % DUEL_MAX]; }  // 0 = kop
  bool duelBezet(uint16_t v, int p, uint16_t tot) const {
    for (uint16_t i = 0; i < tot; i++) if (duelVak(p, i) == v) return true;
    return false;
  }
  void legDuel() {
    for (int p = 0; p < 2; p++) {
      slang_[p] = {3, 4, 0, (int8_t)(p ? 3 : 1), {0, 0}, 0};
      for (int i = 0; i < 4; i++) lijf_[p * DUEL_MAX + i] = p ? 10 * SNK_B + 27 - i : 3 * SNK_B + 4 + i;
    }
    legDuelEten();
  }
  void legDuelEten() {
    uint16_t v = kans(SNK_B * SNK_H);
    for (int i = 0; i < SNK_B * SNK_H && (duelBezet(v, 0, slang_[0].lang) || duelBezet(v, 1, slang_[1].lang)); i++) v = (v + 1) % (SNK_B * SNK_H);
    eten_ = v;
  }
  void kruipDuel() {
    uint16_t doel[2];
    bool af[2] = {false, false};
    for (int p = 0; p < 2; p++) {
      Slang &s = slang_[p];
      if (s.n) { s.richting = s.bocht[0]; s.bocht[0] = s.bocht[1]; s.n--; }
      int x = duelVak(p, 0) % SNK_B, y = duelVak(p, 0) / SNK_B;
      if (s.richting == 0) y--; else if (s.richting == 1) x++; else if (s.richting == 2) y++; else x--;
      af[p] = x < 0 || y < 0 || x >= SNK_B || y >= SNK_H;
      doel[p] = af[p] ? 0xFFFF : y * SNK_B + x;
    }
    for (int p = 0; p < 2; p++)
      for (int q = 0; q < 2; q++)  // het laatste vakje van een staart schuift net weg
        if (!af[p] && duelBezet(doel[p], q, slang_[q].groei ? slang_[q].lang : slang_[q].lang - 1)) af[p] = true;
    if (doel[0] == doel[1]) af[0] = af[1] = true;  // kop tegen kop
    if (af[0] || af[1]) { klaar(af[0] && af[1] ? 3 : af[0] ? 2 : 1); return; }
    bool gegeten = false;
    for (int p = 0; p < 2; p++) {
      Slang &s = slang_[p];
      if (s.groei && s.lang < DUEL_MAX) { s.groei--; s.lang++; }
      s.kop = (s.kop + 1) % DUEL_MAX;
      lijf_[p * DUEL_MAX + s.kop] = doel[p];
      if (doel[p] == eten_) { s.groei += 3; punt[p]++; gegeten = true; }
    }
    if (gegeten) { versie++; legDuelEten(); }
  }
  // ---------- vier op een rij
  bool vierOpRij(int x, int y) const {
    static const int8_t R[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
    uint8_t ik = bord_[y * 7 + x];
    for (auto &r : R) {
      int n = 1;
      for (int z = -1; z <= 1; z += 2)
        for (int i = 1; i < 4; i++) {
          int px = x + r[0] * i * z, py = y + r[1] * i * z;
          if (px < 0 || px > 6 || py < 0 || py > 5 || bord_[py * 7 + px] != ik) break;
          n++;
        }
      if (n >= 4) return true;
    }
    return false;
  }
  // ---------- reactietest
  void nieuweRonde(uint32_t nu) { ronde_ = 0; teVroeg_ = false; volgtMs_ = nu + 1500 + kans(3500); versie++; }
  void stapReactie(uint32_t nu) {
    if ((int32_t)(nu - volgtMs_) < 0) return;
    if (ronde_ == 0) { ronde_ = 1; volgtMs_ = nu; versie++; }
    else if (ronde_ == 2) {
      if (punt[0] >= REACTIE_TOT || punt[1] >= REACTIE_TOT) klaar(punt[0] >= REACTIE_TOT ? 1 : 2);
      else nieuweRonde(nu);
    }
  }
  bool tik(uint8_t speler, uint32_t nu) {
    if (ronde_ == 2) return false;
    teVroeg_ = ronde_ == 0;
    rondeWinnaar_ = teVroeg_ ? speler ^ 1 : speler;
    reactieMs_ = teVroeg_ ? 0 : (uint16_t)(nu - volgtMs_ > 9999 ? 9999 : nu - volgtMs_);
    punt[rondeWinnaar_]++;
    ronde_ = 2;
    volgtMs_ = nu + 2500;
    versie++;
    return true;
  }
  // ---------- Flappy Yuki
  void stapYuki(uint32_t nu) {
    if (nu - vorige_ > 1000) vorige_ = nu;
    if (nu - vorige_ < 45) return;
    vorige_ = nu;
    vy_ += 2;
    if (vy_ > 20) vy_ = 20;
    yy_ += vy_;
    int y = yy_ / 8;
    if (y < 8) { y = 8; yy_ = 64; vy_ = 0; }
    if (y > 57) { klaar(1); return; }
    for (int i = 0; i < 3; i++) {
      if (--buis_[i] < -8) {
        int ver = buis_[0] > buis_[1] ? buis_[0] : buis_[1];
        if (buis_[2] > ver) ver = buis_[2];
        buis_[i] = ver + 48;
        gat_[i] = 10 + kans(22);
        voorbij_[i] = false;
      }
      if (buis_[i] < 14 + 9 && buis_[i] + 8 > 14 && (y < gat_[i] + 7 || y + 6 > gat_[i] + 8 + GAT)) { klaar(1); return; }  // de bovenste buis loopt t/m rij gat_ + 7
      if (!voorbij_[i] && buis_[i] + 8 <= 14) { voorbij_[i] = true; score++; versie++; }
    }
  }
  static const int GAT = 20;  // de opening loopt van gat_ + 8 tot gat_ + 8 + GAT
  // ---------- kleurenreeks
  void stapKleur(uint32_t nu) {
    if (toonStap_ >= KLEUR_KLAAR) {
      if (licht_ >= 0 && nu - volgtMs_ >= 250) licht_ = -1;
      if (plek_ >= lengte_ && licht_ < 0) { score = lengte_; toonStap_ = -1; volgtMs_ = nu; versie++; }
      return;
    }
    int ms = lengte_ > 8 ? 300 : 450;
    if (toonStap_ < 0) {  // even rust, dan een kleur erbij
      if (nu - volgtMs_ < 700) return;
      if (plek_ >= lengte_ && lengte_ < sizeof(reeks_)) reeks_[lengte_++] = kans(4);
      plek_ = 0; toonStap_ = 0; volgtMs_ = nu; licht_ = reeks_[0];
      return;
    }
    if (licht_ >= 0) { if (nu - volgtMs_ >= (uint32_t)ms) { licht_ = -1; volgtMs_ = nu; } return; }
    if (nu - volgtMs_ < 150) return;
    volgtMs_ = nu;
    if (++toonStap_ >= lengte_) { toonStap_ = KLEUR_KLAAR; plek_ = 0; versie++; }
    else licht_ = reeks_[toonStap_];
  }
  bool kleur(int n, uint32_t nu) {
    if (toonStap_ < KLEUR_KLAAR || n < 0 || n > 3 || plek_ >= lengte_) return false;
    licht_ = n; volgtMs_ = nu;
    if (reeks_[plek_] != n) { klaar(1); return true; }
    plek_++;
    return true;
  }
  // ---------- zeeslag: elke speler krijgt op een willekeurige plek schepen van 4, 3, 3 en 2
  void legSchepen() {
    static const uint8_t L[4] = {4, 3, 3, 2};
    for (int p = 0; p < 2; p++)
      for (int k = 0; k < 4; k++)
        for (;;) {
          bool staand = kans(2);
          int x = kans(ZEE_B - (staand ? 0 : L[k] - 1)), y = kans(ZEE_B - (staand ? L[k] - 1 : 0)), stap = staand ? ZEE_B : 1, i = 0;
          while (i < L[k] && !bord_[p * 64 + y * ZEE_B + x + i * stap]) i++;
          if (i < L[k]) continue;
          for (i = 0; i < L[k]; i++) bord_[p * 64 + y * ZEE_B + x + i * stap] = k + 1;
          break;
        }
  }
  // ---------- Snake
  uint16_t vakje(uint16_t i) const { return lijf_[(kop_ + SNK_B * SNK_H - i) % (SNK_B * SNK_H)]; }  // 0 = kop
  bool opLijf(uint16_t v, uint16_t tot) const {
    for (uint16_t i = 0; i < tot; i++) if (vakje(i) == v) return true;
    return false;
  }
  void legEten() {
    uint16_t v = kans(SNK_B * SNK_H);
    for (int i = 0; i < SNK_B * SNK_H && opLijf(v, lang_); i++) v = (v + 1) % (SNK_B * SNK_H);
    eten_ = v;
  }
  void kruip() {
    if (nBocht_) { richting_ = bocht_[0]; bocht_[0] = bocht_[1]; bocht_[1] = bocht_[2]; nBocht_--; }
    int x = vakje(0) % SNK_B, y = vakje(0) / SNK_B;
    if (richting_ == 0) y--; else if (richting_ == 1) x++; else if (richting_ == 2) y++; else x--;
    if (x < 0 || y < 0 || x >= SNK_B || y >= SNK_H) { klaar(1); return; }
    uint16_t v = y * SNK_B + x;
    if (opLijf(v, groei_ ? lang_ : lang_ - 1)) { klaar(1); return; }  // het laatste vakje van de staart schuift net weg
    if (groei_ && lang_ < SNK_B * SNK_H) { groei_--; lang_++; }
    kop_ = (kop_ + 1) % (SNK_B * SNK_H);
    lijf_[kop_] = v;
    if (v == eten_) { score++; groei_ += 2; versie++; legEten(); }
  }
  // ---------- Tetris: elk blok in vier standen als 4x4 bits (bit 15 = linksboven)
  static uint16_t vorm(uint8_t blok, uint8_t stand) {
    static const uint16_t V[7][4] = {
      {0x0F00, 0x2222, 0x00F0, 0x4444}, {0x8E00, 0x6440, 0x0E20, 0x44C0}, {0x2E00, 0x4460, 0x0E80, 0xC440}, {0x6600, 0x6600, 0x6600, 0x6600},
      {0x6C00, 0x4620, 0x06C0, 0x8C40}, {0x4E00, 0x4640, 0x0E40, 0x4C40}, {0xC600, 0x2640, 0x0C60, 0x4C80}};
    return V[blok][stand & 3];
  }
  bool past(int x, int y, int stand) const {
    uint16_t v = vorm(blok_, stand);
    for (int i = 0; i < 16; i++)
      if (v & (0x8000 >> i)) {
        int px = x + i % 4, py = y + i / 4;
        if (px < 0 || px >= TET_B || py >= TET_H || (py >= 0 && bord_[py * TET_B + px])) return false;
      }
    return true;
  }
  void nieuwBlok() {
    blok_ = volgend_;
    volgend_ = kans(7);
    bx_ = 3; by_ = 0; br_ = 0;
  }
  void schuif(int d) { if (past(bx_ + d, by_, br_)) bx_ += d; }
  void draai() {
    static const int8_t OPZIJ[5] = {0, -1, 1, -2, 2};  // past het niet tegen de rand, dan een vakje opschuiven
    for (int d : OPZIJ)
      if (past(bx_ + d, by_, br_ + 1)) { bx_ += d; br_ = (br_ + 1) & 3; return; }
  }
  void zak() {
    if (past(bx_, by_ + 1, br_)) { by_++; return; }
    uint16_t v = vorm(blok_, br_);
    for (int i = 0; i < 16; i++)
      if ((v & (0x8000 >> i)) && by_ + i / 4 >= 0) bord_[(by_ + i / 4) * TET_B + bx_ + i % 4] = blok_ + 1;
    int vol = 0;
    for (int y = TET_H - 1; y >= 0; y--) {
      if (memchr(bord_ + y * TET_B, 0, TET_B)) continue;
      memmove(bord_ + TET_B, bord_, y * TET_B);
      memset(bord_, 0, TET_B);
      vol++; y++;
    }
    static const uint16_t P[5] = {0, 100, 300, 500, 800};
    if (vol) { regels_ += vol; score += P[vol > 4 ? 4 : vol]; versie++; }
    nieuwBlok();
    if (!past(bx_, by_, br_)) klaar(1);
  }
  // ---------- tekenen
  template <class G> static void woord(G *g, const char *s, int x, int y, int sz, uint16_t k) {
    for (; *s; s++, x += 6 * sz) g->drawChar(x, y, *s, k, k, sz);
  }
  template <class G> static void midden(G *g, const char *s, int y, int sz, uint16_t k) { woord(g, s, (128 - ((int)strlen(s) * 6 - 1) * sz) / 2, y, sz, k); }
  template <class G> static uint16_t spelerKleur(G *g, int p) { return p ? g->color565(50, 170, 255) : g->color565(255, 60, 60); }
  template <class G> void teken(G *g, uint32_t nu, bool alles) {
    static const char *const NAMEN[SP_AANTAL] = {"SNAKE", "TETRIS", "KRUISJE", "KAMERTJE", "4 OP RIJ", "REACTIE", "YUKI", "KLEUREN", "GALGJE", "ZEESLAG", "SLANGEN"};
    const uint16_t wit = g->color565(230, 230, 230), grijs = g->color565(110, 110, 110), geel = g->color565(255, 190, 0), groen = g->color565(40, 220, 90);
    int8_t tel = fase == SF_TEL ? 3 - (int)((nu - telMs_) / 800) : 0;
    if (fase == SF_TEL && tel < 1) tel = 1;
    bool opnieuw = alles || fase != getekend_ || tel != telGetekend_;
    getekend_ = fase;
    telGetekend_ = tel;
    char b[40];
    if (fase == SF_WACHT) {
      if (!opnieuw && tekstSom_ == versie + 1u) return;  // versie verandert ook als er iemand bij komt
      tekstSom_ = versie + 1u;
      g->fillRect(0, 0, 128, 64, 0);
      midden(g, NAMEN[soort], 3, 2, geel);
      const char *w = naam[0][0] ? naam[0] : naam[1];
      if (spelers() == 2 && w[0]) { snprintf(b, sizeof(b), "%s wacht", w); midden(g, b, 24, 1, groen); }
      else midden(g, "Pak je telefoon", 24, 1, wit);
      midden(g, "doe mee op", 40, 1, grijs);
      midden(g, "lichtkrant.local/spel", 52, 1, wit);
      return;
    }
    if (fase == SF_KLAAR) {
      if (!opnieuw) return;
      g->fillRect(0, 0, 128, 64, 0);
      if (spelers() == 2) {
        if (winnaar == 3) midden(g, "GELIJK", 8, 3, geel);
        else { midden(g, naam[winnaar - 1], 6, 2, spelerKleur(g, winnaar - 1)); midden(g, "WINT!", 26, 3, geel); }
        if (soort == SP_KAMER || soort == SP_REACTIE || soort == SP_DUEL) { snprintf(b, sizeof(b), "%d - %d", punt[0], punt[1]); midden(g, b, 54, 1, wit); }
        if (soort == SP_GALG) { snprintf(b, sizeof(b), "Woord: %s", woord_); midden(g, b, 54, 1, wit); }
        return;
      }
      snprintf(b, sizeof(b), "%s: %d", naam[0], score);
      midden(g, b, 1, 1, groen);
      midden(g, top[0].score ? "TOP 3" : "Nog geen toplijst", 15, 1, geel);
      for (int i = 0; i < 3 && top[i].score; i++) {
        snprintf(b, sizeof(b), "%d %-8s %5d", i + 1, top[i].naam, top[i].score);
        midden(g, b, 28 + i * 12, 1, i ? grijs : wit);
      }
      return;
    }
    if (soort == SP_SNAKE) tekenSnake(g, opnieuw, tel);
    else if (soort == SP_TETRIS) tekenTetris(g, opnieuw, tel);
    else if (soort == SP_YUKI) tekenYuki(g, opnieuw, tel);
    else if (soort == SP_KLEUR) tekenKleur(g, opnieuw, tel);
    else if (soort == SP_REACTIE) tekenReactie(g, opnieuw);
    else if (soort == SP_GALG) tekenGalg(g, opnieuw);
    else if (soort == SP_ZEE) tekenZee(g, opnieuw);
    else if (soort == SP_DUEL) tekenDuel(g, opnieuw, tel);
    else tekenBord(g, opnieuw);
  }
  template <class G> void aftellen(G *g, int8_t tel, int x, int y) {
    char t[2] = {(char)('0' + tel), 0};
    woord(g, t, x, y, 3, g->color565(255, 190, 0));
  }
  template <class G> void tekenDuel(G *g, bool opnieuw, int8_t tel) {
    const uint16_t K[6] = {0, g->color565(200, 35, 30), g->color565(255, 130, 120), g->color565(30, 110, 220), g->color565(140, 210, 255), g->color565(255, 200, 0)};
    if (opnieuw) {
      g->fillRect(0, 0, 128, 64, 0);
      g->fillRect(0, 7, 128, 1, g->color565(70, 70, 70));
      memset(oud_, 0, sizeof(oud_));
      tekstSom_ = 0;
    }
    uint32_t som = 1 + punt[0] + 256u * punt[1];
    if (tekstSom_ != som) {
      tekstSom_ = som;
      char b[24];
      g->fillRect(0, 0, 128, 7, 0);
      snprintf(b, sizeof(b), "%s %d", naam[0], punt[0]);
      woord(g, b, 1, 0, 1, spelerKleur(g, 0));
      snprintf(b, sizeof(b), "%d %s", punt[1], naam[1]);
      woord(g, b, 128 - (int)strlen(b) * 6, 0, 1, spelerKleur(g, 1));
    }
    uint8_t nieuw[SNK_B * SNK_H];
    memset(nieuw, 0, sizeof(nieuw));
    for (int p = 0; p < 2; p++)
      for (uint16_t i = 0; i < slang_[p].lang; i++) nieuw[duelVak(p, i)] = 1 + 2 * p + !i;
    nieuw[eten_] = 5;
    for (int v = 0; v < SNK_B * SNK_H; v++)
      if (nieuw[v] != oud_[v]) {
        oud_[v] = nieuw[v];
        g->fillRect((v % SNK_B) * 4, 8 + (v / SNK_B) * 4, 4, 4, K[nieuw[v]]);
      }
    if (tel > 0 && opnieuw) aftellen(g, tel, 56, 25);  // tussen de twee slangen in; na het aftellen wordt alles opnieuw getekend
  }
  template <class G> void tekenSnake(G *g, bool opnieuw, int8_t tel) {
    const uint16_t K[4] = {0, g->color565(30, 190, 70), g->color565(190, 255, 60), g->color565(255, 40, 30)};
    if (opnieuw) {
      g->fillRect(0, 0, 128, 64, 0);
      g->fillRect(0, 7, 128, 1, g->color565(70, 70, 70));
      memset(oud_, 0, sizeof(oud_));
      tekstSom_ = 0;
    }
    if (tekstSom_ != score + 1u) {
      tekstSom_ = score + 1u;
      char b[24];
      g->fillRect(0, 0, 128, 7, 0);
      snprintf(b, sizeof(b), "%s %d", naam[0], score);
      woord(g, b, 1, 0, 1, g->color565(230, 230, 230));
      if (top[0].score) { snprintf(b, sizeof(b), "TOP %d", top[0].score); woord(g, b, 128 - (int)strlen(b) * 6, 0, 1, g->color565(110, 110, 110)); }
    }
    uint8_t nieuw[SNK_B * SNK_H];
    memset(nieuw, 0, sizeof(nieuw));
    for (uint16_t i = 0; i < lang_; i++) nieuw[vakje(i)] = i ? 1 : 2;
    nieuw[eten_] = 3;
    for (int v = 0; v < SNK_B * SNK_H; v++)
      if (nieuw[v] != oud_[v]) {
        oud_[v] = nieuw[v];
        g->fillRect((v % SNK_B) * 4, 8 + (v / SNK_B) * 4, 4, 4, K[nieuw[v]]);
      }
    if (tel > 0 && opnieuw) aftellen(g, tel, 56, 14);
  }
  template <class G> void tekenTetris(G *g, bool opnieuw, int8_t tel) {
    static const uint8_t RGB[8][3] = {{0, 0, 0}, {0, 220, 220}, {40, 90, 255}, {255, 140, 0}, {255, 220, 0}, {40, 220, 90}, {180, 60, 255}, {255, 40, 40}};
    const uint16_t grijs = g->color565(110, 110, 110), wit = g->color565(230, 230, 230);
    if (opnieuw) {
      g->fillRect(0, 0, 128, 64, 0);
      g->fillRect(48, 2, 1, 61, grijs);
      g->fillRect(79, 2, 1, 61, grijs);
      g->fillRect(48, 62, 32, 1, grijs);
      woord(g, "TETRIS", 4, 2, 1, g->color565(255, 190, 0));
      woord(g, naam[0], 0, 14, 1, wit);
      woord(g, "straks", 84, 2, 1, grijs);
      memset(oud_, 0, sizeof(oud_));
      tekstSom_ = 0;
    }
    uint32_t som = 1u + score * 8u + volgend_;
    if (som != tekstSom_) {
      tekstSom_ = som;
      char b[16];
      g->fillRect(0, 28, 47, 28, 0);
      snprintf(b, sizeof(b), "%d", score);
      woord(g, b, 2, 28, 1, wit);
      snprintf(b, sizeof(b), "rij %d", regels_);
      woord(g, b, 2, 40, 1, grijs);
      g->fillRect(90, 12, 16, 16, 0);
      uint16_t v = vorm(volgend_, 0);
      const uint8_t *c = RGB[volgend_ + 1];
      for (int i = 0; i < 16; i++)
        if (v & (0x8000 >> i)) g->fillRect(90 + (i % 4) * 4, 12 + (i / 4) * 4, 4, 4, g->color565(c[0], c[1], c[2]));
      if (top[0].score) {
        g->fillRect(82, 36, 46, 22, 0);
        woord(g, "top", 84, 36, 1, grijs);
        snprintf(b, sizeof(b), "%d", top[0].score);
        woord(g, b, 84, 48, 1, grijs);
      }
    }
    uint8_t nieuw[TET_B * TET_H];
    memcpy(nieuw, bord_, sizeof(nieuw));
    uint16_t v = vorm(blok_, br_);
    for (int i = 0; i < 16; i++)
      if ((v & (0x8000 >> i)) && by_ + i / 4 >= 0) nieuw[(by_ + i / 4) * TET_B + bx_ + i % 4] = blok_ + 1;
    for (int i = 0; i < TET_B * TET_H; i++)
      if (nieuw[i] != oud_[i]) {
        oud_[i] = nieuw[i];
        const uint8_t *c = RGB[nieuw[i]];
        g->fillRect(49 + (i % TET_B) * 3, 2 + (i / TET_B) * 3, 3, 3, g->color565(c[0], c[1], c[2]));
      }
    if (tel > 0 && opnieuw) aftellen(g, tel, 56, 20);
  }
  // de balk boven Flappy Yuki en de kleurenreeks: naam, score en de beste score
  template <class G> void balk(G *g) {
    char b[24];
    g->fillRect(0, 0, 128, 7, 0);
    snprintf(b, sizeof(b), "%s %d", naam[0], score);
    woord(g, b, 1, 0, 1, g->color565(230, 230, 230));
    if (top[0].score) { snprintf(b, sizeof(b), "TOP %d", top[0].score); woord(g, b, 128 - (int)strlen(b) * 6, 0, 1, g->color565(110, 110, 110)); }
  }
  template <class G> void buisKolom(G *g, int x, int gat, bool aan) {
    if (x < 0 || x > 127) return;
    const uint16_t k = aan ? g->color565(30, 170, 60) : 0;
    g->fillRect(x, 8, 1, gat, k);
    g->fillRect(x, gat + 8 + GAT, 1, 64 - (gat + 8 + GAT), k);
  }
  template <class G> void tekenYuki(G *g, bool opnieuw, int8_t tel) {
    static const char *const YUKI[7] = {"....b..b.", "....bbbb.", "b...bwkbk", "bwwwwwwbb", ".wwwwwww.", ".wwwwww..", ".w.w.w.w."};
    if (opnieuw) {
      g->fillRect(0, 0, 128, 64, 0);
      tekstSom_ = 0;
      oudY_ = -1;
      for (int i = 0; i < 3; i++) { oudBuis_[i] = buis_[i]; for (int x = 0; x < 8; x++) buisKolom(g, buis_[i] + x, gat_[i], true); }
    }
    for (int i = 0; i < 3; i++) {
      if (buis_[i] == oudBuis_[i]) continue;
      if (buis_[i] > oudBuis_[i] + 8) for (int x = 0; x < 8; x++) buisKolom(g, oudBuis_[i] + x, oudGat_[i], false);  // buis weer achteraan
      for (int x = 0; x < 9; x++) buisKolom(g, buis_[i] + x, gat_[i], x < 8);
      oudBuis_[i] = buis_[i];
    }
    for (int i = 0; i < 3; i++) oudGat_[i] = gat_[i];
    int y = yy_ / 8;
    if (y != oudY_) {
      if (oudY_ >= 0) g->fillRect(14, oudY_, 9, 7, 0);
      oudY_ = y;
      for (int j = 0; j < 7; j++)
        for (int i = 0; i < 9; i++)
          if (YUKI[j][i] != '.') g->drawPixel(14 + i, y + j, YUKI[j][i] == 'b' ? g->color565(200, 110, 50) : YUKI[j][i] == 'w' ? g->color565(255, 235, 200) : g->color565(60, 40, 30));
    }
    if (tekstSom_ != score + 1u) { tekstSom_ = score + 1u; balk(g); }
    if (tel > 0 && opnieuw) aftellen(g, tel, 56, 24);
  }
  template <class G> void tekenKleur(G *g, bool opnieuw, int8_t tel) {
    static const uint8_t RGB[4][3] = {{255, 40, 40}, {40, 220, 90}, {40, 100, 255}, {255, 210, 0}};
    if (opnieuw) { g->fillRect(0, 0, 128, 64, 0); tekstSom_ = 0; oudLicht_ = -2; }
    if (tekstSom_ != score + 1u) { tekstSom_ = score + 1u; balk(g); }
    if (licht_ != oudLicht_) {
      oudLicht_ = licht_;
      for (int i = 0; i < 4; i++) {
        int d = i == licht_ ? 1 : 6;  // wat niet brandt is donker
        g->fillRect(34 + (i % 2) * 31, 8 + (i / 2) * 28, 29, 27, g->color565(RGB[i][0] / d, RGB[i][1] / d, RGB[i][2] / d));
      }
    }
    if (tel > 0 && opnieuw) aftellen(g, tel, 4, 24);
  }
  template <class G> void tekenReactie(G *g, bool opnieuw) {
    uint32_t som = versie + 1u;
    if (!opnieuw && som == tekstSom_) return;
    tekstSom_ = som;
    const uint16_t wit = g->color565(255, 255, 255);
    char b[32];
    if (ronde_ == 2) {
      g->fillRect(0, 0, 128, 64, 0);
      midden(g, teVroeg_ ? "TE VROEG!" : naam[rondeWinnaar_], 6, 2, teVroeg_ ? g->color565(255, 60, 40) : spelerKleur(g, rondeWinnaar_));
      if (teVroeg_) snprintf(b, sizeof(b), "punt voor %s", naam[rondeWinnaar_]);
      else snprintf(b, sizeof(b), "%u ms", reactieMs_);
      midden(g, b, 28, 1, wit);
    } else {
      g->fillRect(0, 0, 128, 64, ronde_ ? g->color565(0, 190, 40) : g->color565(150, 0, 0));
      midden(g, ronde_ ? "TIK!" : "WACHT", 16, 3, wit);
    }
    const int l0 = strlen(naam[0]), l1 = strlen(naam[1]);  // samen hooguit 14 letters, dan passen beide namen
    snprintf(b, sizeof(b), "%.*s %d - %d %.*s", 14 - (l1 < 7 ? l1 : 7), naam[0], punt[0], punt[1], 14 - (l0 < 7 ? l0 : 7), naam[1]);
    midden(g, b, 52, 1, wit);
  }
  template <class G> void tekenGalg(G *g, bool opnieuw) {
    uint32_t som = versie + 1u;
    if (!opnieuw && som == tekstSom_) return;
    tekstSom_ = som;
    const uint16_t wit = g->color565(230, 230, 230), grijs = g->color565(120, 120, 120), geel = g->color565(255, 190, 0), rood = g->color565(255, 60, 40);
    g->fillRect(0, 0, 128, 64, 0);
    char b[32];
    if (!woord_[0]) {
      midden(g, "GALGJE", 4, 2, geel);
      snprintf(b, sizeof(b), "%s kiest een", naam[kiezer_]);
      midden(g, b, 28, 1, spelerKleur(g, kiezer_));
      midden(g, "geheim woord", 40, 1, wit);
      return;
    }
    g->fillRect(2, 46, 24, 2, grijs); g->fillRect(6, 2, 2, 44, grijs); g->fillRect(6, 2, 18, 2, grijs); g->fillRect(22, 4, 1, 5, grijs);
    if (fouten_ > 0) { g->fillRect(19, 9, 7, 2, wit); g->fillRect(19, 15, 7, 2, wit); g->fillRect(19, 11, 2, 4, wit); g->fillRect(24, 11, 2, 4, wit); }
    if (fouten_ > 1) g->fillRect(22, 17, 1, 12, wit);
    if (fouten_ > 2) for (int i = 0; i < 6; i++) g->drawPixel(21 - i, 20 + i, wit);
    if (fouten_ > 3) for (int i = 0; i < 6; i++) g->drawPixel(23 + i, 20 + i, wit);
    if (fouten_ > 4) for (int i = 0; i < 8; i++) g->drawPixel(21 - i * 3 / 4, 29 + i, wit);
    if (fouten_ > 5) for (int i = 0; i < 8; i++) g->drawPixel(23 + i * 3 / 4, 29 + i, wit);
    snprintf(b, sizeof(b), "%s raadt", naam[kiezer_ ^ 1]);
    woord(g, b, 34, 2, 1, spelerKleur(g, kiezer_ ^ 1));
    int n = 0;
    for (int c = 0; c < 26; c++)
      if ((gebruikt_ >> c & 1) && !strchr(woord_, 'A' + c)) { char t[2] = {(char)('A' + c), 0}; woord(g, t, 34 + (n % 8) * 11, 16 + (n / 8) * 10, 1, rood); n++; }
    int l = strlen(woord_), x = (128 - (l * 11 - 2)) / 2;
    for (int i = 0; i < l; i++, x += 11) {
      if (gebruikt_ >> (woord_[i] - 'A') & 1) { char t[2] = {woord_[i], 0}; woord(g, t, x + 2, 51, 1, wit); }
      g->fillRect(x, 61, 9, 2, geel);
    }
  }
  template <class G> void tekenZee(G *g, bool opnieuw) {
    uint32_t som = versie + 1u;
    if (!opnieuw && som == tekstSom_) return;
    tekstSom_ = som;
    const uint16_t water = g->color565(10, 30, 70), mis = g->color565(150, 150, 150), raak = g->color565(255, 50, 30);
    g->fillRect(0, 0, 128, 64, 0);
    for (int p = 0; p < 2; p++) {
      int x0 = p ? 68 : 12;  // links de schoten van speler 1, rechts die van speler 2
      char b[24];
      snprintf(b, sizeof(b), "%.6s %d", naam[p], punt[p]);
      woord(g, b, p ? 128 - (int)strlen(b) * 6 : 0, 0, 1, spelerKleur(g, p));
      if (beurt == p) g->fillRect(x0, 62, 47, 2, spelerKleur(g, p));
      for (int i = 0; i < 64; i++) {
        uint8_t s = bord_[128 + p * 64 + i];
        g->fillRect(x0 + (i % 8) * 6, 12 + (i / 8) * 6, 5, 5, water);
        if (s) g->fillRect(x0 + (i % 8) * 6 + (s == 1 ? 2 : 0), 12 + (i / 8) * 6 + (s == 1 ? 2 : 0), s == 1 ? 1 : 5, s == 1 ? 1 : 5, s == 2 ? raak : mis);
      }
    }
  }
  int16_t oudY_ = -1, oudBuis_[3] = {0, 0, 0}, oudGat_[3] = {0, 0, 0}, oudLicht_ = -2;
  // kruisje rondje en kamertje verhuren: bord in het midden, de namen opzij; alleen opnieuw tekenen na een zet
  template <class G> void tekenBord(G *g, bool opnieuw) {
    uint32_t som = versie + 1u;
    if (!opnieuw && som == tekstSom_) return;
    tekstSom_ = som;
    const uint16_t grijs = g->color565(90, 90, 90), wit = g->color565(230, 230, 230);
    g->fillRect(0, 0, 128, 64, 0);
    for (int p = 0; p < 2; p++) {
      char kort[6], t[4];
      snprintf(kort, sizeof(kort), "%.5s", naam[p]);
      int x = p ? 128 - (int)strlen(kort) * 6 : 0;
      woord(g, kort, x, 2, 1, spelerKleur(g, p));
      if (soort == SP_KAMER) snprintf(t, sizeof(t), "%d", punt[p]);
      else if (soort == SP_VIER) t[0] = 0;
      else snprintf(t, sizeof(t), "%c", p ? 'O' : 'X');
      if (soort == SP_VIER) g->fillRect(p ? 106 : 8, 20, 14, 14, spelerKleur(g, p));
      const int breed = t[0] && t[1];  // 10 of meer kamertjes: een maat kleiner, anders valt het van het scherm
      woord(g, t, p ? 102 - breed : 8 - 4 * breed, 18 + 3 * breed, 3 - breed, spelerKleur(g, p));
      if (beurt == p) { g->fillRect(p ? 98 : 2, 46, 28, 3, spelerKleur(g, p)); woord(g, "beurt", p ? 98 : 0, 54, 1, wit); }
    }
    if (soort == SP_VIER) {
      g->fillRect(31, 7, 66, 57, g->color565(20, 30, 110));
      for (int i = 0; i < 42; i++)
        g->fillRect(33 + (i % 7) * 9, 9 + (i / 7) * 9, 8, 8, bord_[i] ? spelerKleur(g, bord_[i] - 1) : 0);
      return;
    }
    if (soort == SP_KRUISJE) {
      for (int i = 1; i < 3; i++) { g->fillRect(34 + i * 20, 2, 1, 60, grijs); g->fillRect(34, 2 + i * 20, 60, 1, grijs); }
      for (int i = 0; i < 9; i++) {
        if (!bord_[i]) continue;
        int x = 34 + (i % 3) * 20 + 4, y = 2 + (i / 3) * 20 + 4;
        uint16_t k = spelerKleur(g, bord_[i] - 1);
        if (bord_[i] == 1)
          for (int d = 0; d < 13; d++) { g->fillRect(x + d, y + d, 2, 1, k); g->fillRect(x + 12 - d, y + d, 2, 1, k); }
        else { g->fillRect(x + 3, y, 7, 2, k); g->fillRect(x + 3, y + 11, 7, 2, k); g->fillRect(x, y + 3, 2, 7, k); g->fillRect(x + 11, y + 3, 2, 7, k);
               g->fillRect(x + 1, y + 1, 2, 2, k); g->fillRect(x + 10, y + 1, 2, 2, k); g->fillRect(x + 1, y + 10, 2, 2, k); g->fillRect(x + 10, y + 10, 2, 2, k); }
      }
      return;
    }
    for (int v = 0; v < 16; v++)
      if (bord_[40 + v]) {
        uint16_t k = bord_[40 + v] == 1 ? g->color565(120, 25, 25) : g->color565(20, 70, 120);
        g->fillRect(37 + (v % 4) * 15, 4 + (v / 4) * 15, 11, 11, k);
      }
    for (int i = 0; i < 20; i++) {
      if (bord_[i]) g->fillRect(36 + (i % 4) * 15, 1 + (i / 4) * 15, 13, 2, spelerKleur(g, bord_[i] - 1));
      if (bord_[20 + i]) g->fillRect(34 + (i % 5) * 15, 3 + (i / 5) * 15, 2, 13, spelerKleur(g, bord_[20 + i] - 1));
    }
    for (int y = 0; y < 5; y++)
      for (int x = 0; x < 5; x++) g->fillRect(34 + x * 15, 1 + y * 15, 2, 2, wit);
  }
};
