// Spel.h - de spelletjes op de lichtkrant (5.84): Snake, Tetris, kruisje rondje en kamertje verhuren. Je telefoon is de bediening (/spel).
// Alleen rekenen en tekenen, geen netwerk: te testen op de computer (extra-test/test.cpp). G is het scherm: drawPixel, fillRect,
// drawChar en color565. Snake en Tetris tekenen alleen de vakjes die veranderen, zodat het beeld niet knippert.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum SpelSoort : uint8_t { SP_SNAKE, SP_TETRIS, SP_KRUISJE, SP_KAMER, SP_AANTAL };
enum SpelFase : uint8_t { SF_WACHT, SF_TEL, SF_SPEEL, SF_KLAAR };

#define SNK_B 32
#define SNK_H 14
#define TET_B 10
#define TET_H 20
#define KAMER_LIJNEN 40  // 0..19 liggend (5 rijen van 4), 20..39 staand (4 rijen van 5)
#define SPEL_NAAM 9      // 8 letters en een nul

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

  uint8_t spelers() const { return soort >= SP_KRUISJE ? 2 : 1; }

  void begin(uint8_t s, uint32_t zaad) {
    soort = s < SP_AANTAL ? s : 0;
    rnd_ = zaad ? zaad : 1;
    naam[0][0] = naam[1][0] = 0;
    memset(top, 0, sizeof(top));
    herstel();
    fase = SF_WACHT;
  }
  void start(uint32_t nu) {
    herstel();
    fase = spelers() == 1 ? SF_TEL : SF_SPEEL;
    telMs_ = vorige_ = nu;
    versie++;
  }
  // na een onderbreking (melding): eerst weer aftellen
  void hervat(uint32_t nu) {
    if (spelers() == 1 && (fase == SF_SPEEL || fase == SF_TEL)) { fase = SF_TEL; telMs_ = nu; versie++; }
    vorige_ = nu;
  }

  // Bediening van Snake en Tetris: l, r, u, d, a (a = blok in één keer laten vallen)
  void toets(char c) {
    if (fase != SF_SPEEL && fase != SF_TEL) return;
    if (soort == SP_SNAKE) {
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
    }
  }
  // Een zet bij kruisje rondje (0..8) of kamertje verhuren (0..39). Geeft false als dat niet mag.
  bool zet(uint8_t speler, int n) {
    if (fase != SF_SPEEL || speler != beurt) return false;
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
    } else return false;
    versie++;
    return true;
  }
  // Het bord als tekst voor de telefoon: per plek 0, 1 of 2 (kamertjes: 40 lijnen en 16 hokjes)
  void bordTekst(char *uit) const {
    int n = soort == SP_KRUISJE ? 9 : soort == SP_KAMER ? 56 : 0;
    for (int i = 0; i < n; i++) uit[i] = '0' + bord_[i];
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
    if (fase == SF_TEL && nu - telMs_ >= 2400) { fase = SF_SPEEL; vorige_ = nu; versie++; }
    if (fase == SF_SPEEL && spelers() == 1) {
      if (nu - vorige_ > 2000) vorige_ = nu;
      if (nu - vorige_ >= stapMs()) {
        vorige_ = nu;
        if (soort == SP_SNAKE) kruip(); else zak();
      }
    }
    teken(g, nu, alles);
  }

 private:
  uint32_t rnd_ = 1, vorige_ = 0, telMs_ = 0;
  uint8_t bord_[TET_B * TET_H];       // kruisje: 9, kamertje: 40+16, Tetris: 200 vakjes
  uint8_t oud_[SNK_B * SNK_H];        // wat er op het scherm staat (255 = onbekend)
  // Snake: het lijf als ring van vakjes (y * 32 + x)
  uint16_t lijf_[SNK_B * SNK_H];
  uint16_t kop_ = 0, lang_ = 0, eten_ = 0, groei_ = 0;
  int8_t richting_ = 1, bocht_[3], nBocht_ = 0;
  // Tetris
  uint8_t blok_ = 0, volgend_ = 0;
  int8_t bx_ = 3, by_ = 0, br_ = 0;
  uint16_t regels_ = 0;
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
    static const char *const NAMEN[SP_AANTAL] = {"SNAKE", "TETRIS", "KRUISJE", "KAMERTJE"};
    const uint16_t wit = g->color565(230, 230, 230), grijs = g->color565(110, 110, 110), geel = g->color565(255, 190, 0), groen = g->color565(40, 220, 90);
    int8_t tel = fase == SF_TEL ? 3 - (int)((nu - telMs_) / 800) : 0;
    if (fase == SF_TEL && tel < 1) tel = 1;
    bool opnieuw = alles || fase != getekend_ || tel != telGetekend_;
    getekend_ = fase;
    telGetekend_ = tel;
    char b[40];
    if (fase == SF_WACHT) {
      uint32_t som = 1 + (naam[0][0] ? (uint8_t)naam[0][0] : (uint8_t)naam[1][0]);
      if (!opnieuw && som == tekstSom_) return;
      tekstSom_ = som;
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
        if (soort == SP_KAMER) { snprintf(b, sizeof(b), "%d - %d", punt[0], punt[1]); midden(g, b, 54, 1, wit); }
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
    else tekenBord(g, opnieuw);
  }
  template <class G> void aftellen(G *g, int8_t tel, int x, int y) {
    char t[2] = {(char)('0' + tel), 0};
    woord(g, t, x, y, 3, g->color565(255, 190, 0));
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
      else snprintf(t, sizeof(t), "%c", p ? 'O' : 'X');
      woord(g, t, p ? 102 : 8, 18, 3, spelerKleur(g, p));
      if (beurt == p) { g->fillRect(p ? 98 : 2, 46, 28, 3, spelerKleur(g, p)); woord(g, "beurt", p ? 98 : 0, 54, 1, wit); }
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
