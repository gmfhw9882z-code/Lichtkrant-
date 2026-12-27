// Nieuws.h - nieuwskoppen onder de klok (versie 5.61). Leest de titels uit een RSS-feed teken voor teken: de feed van de NOS is ruim 60 kB,
// en wij hebben alleen de eerste paar koppen nodig. Daarna mag de verbinding dicht.
// Alleen reken- en tekenwerk, geen Arduino: te testen op de computer (extra-test/test.cpp).
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define NK_MAX 8     // zoveel koppen bewaren
#define NK_LANG 120  // bytes per kop, met de 0 erbij
struct alignas(4) Kop { char t[NK_LANG]; };
static_assert(sizeof(Kop) % 4 == 0, "past in het woordgeheugen");

class KoppenLezer {
 public:
  Kop kop[NK_MAX];
  int n = 0;
  bool klaar() const { return n >= NK_MAX; }
  void begin() { n = 0; stand_ = ZOEK; tl_ = 0; item_ = false; }
  void lees(const uint8_t *p, size_t lang) { for (size_t i = 0; i < lang && !klaar(); i++) teken((char)p[i]); }

 private:
  enum : uint8_t { ZOEK, TAG, TITEL, TITELTAG, CDATA, ENTITEIT } stand_ = ZOEK;
  char tag_[12];       // begin van de tag die nu gelezen wordt
  uint8_t tl_ = 0;
  bool item_ = false;  // we zitten in een <item>
  char w_[NK_LANG];    // de kop die nu gelezen wordt
  size_t wl_ = 0;
  bool vol_ = false;   // kop past niet: de rest overslaan
  uint8_t haak_ = 0;   // aantal ] op een rij, in CDATA
  char ent_[10];
  uint8_t el_ = 0;

  void bij(char c) {
    if (c == '\n' || c == '\r' || c == '\t') c = ' ';
    if (c == ' ' && (!wl_ || w_[wl_ - 1] == ' ')) return;  // geen dubbele spaties
    if (vol_) return;
    if (wl_ >= sizeof(w_) - 4) { vol_ = true; return; }     // plek voor "..." houden
    w_[wl_++] = c;
  }
  void bijCode(uint32_t u) {
    if (u < 0x80) { if (u >= 32) bij((char)u); }
    else if (u < 0x800) { bij((char)(0xC0 | (u >> 6))); bij((char)(0x80 | (u & 63))); }
    else if (u < 0x10000) { bij((char)(0xE0 | (u >> 12))); bij((char)(0x80 | ((u >> 6) & 63))); bij((char)(0x80 | (u & 63))); }
    else if (u < 0x110000) { bij((char)(0xF0 | (u >> 18))); bij((char)(0x80 | ((u >> 12) & 63))); bij((char)(0x80 | ((u >> 6) & 63))); bij((char)(0x80 | (u & 63))); }
  }
  void entiteit() {
    ent_[el_] = 0;
    if (ent_[0] == '#') { bijCode(ent_[1] == 'x' || ent_[1] == 'X' ? strtoul(ent_ + 2, nullptr, 16) : strtoul(ent_ + 1, nullptr, 10)); return; }
    static const struct { const char *n; char c; } E[] = {{"amp", '&'}, {"quot", '"'}, {"apos", '\''}, {"lt", '<'}, {"gt", '>'}, {"nbsp", ' '}};
    for (const auto &e : E) if (!strcmp(ent_, e.n)) { bij(e.c); return; }
  }
  void titelKlaar() {
    if (vol_) {  // afkappen bij een heel woord, met puntjes
      size_t k = wl_;
      while (k && w_[k - 1] != ' ') k--;
      if (k > 20) wl_ = k;
      else {  // één lang woord: het laatste teken weg, dat kan half zijn
        while (wl_ && ((uint8_t)w_[wl_ - 1] & 0xC0) == 0x80) wl_--;
        if (wl_) wl_--;
      }
    }
    while (wl_ && w_[wl_ - 1] == ' ') wl_--;
    if (vol_) { memcpy(w_ + wl_, "...", 3); wl_ += 3; }
    w_[wl_] = 0;
    if (wl_ >= 8) {  // een lege of kapotte titel is geen kop; dezelfde kop niet twee keer
      bool al = false;
      for (int i = 0; i < n && !al; i++) al = !strcmp(kop[i].t, w_);
      if (!al) memcpy(kop[n++].t, w_, sizeof(w_));
    }
  }
  bool tagIs(const char *t) const { return !strcmp(tag_, t); }
  void teken(char c) {
    switch (stand_) {
      case ZOEK:
        if (c == '<') { stand_ = TAG; tl_ = 0; }
        return;
      case TAG:  // alleen de naam telt: tot een spatie of >
        if (c == '>' || c == ' ' || c == '\n' || c == '\t') {
          tag_[tl_] = 0;
          bool dicht = c == '>';
          if (tagIs("item") || tagIs("entry")) item_ = true;
          else if (tagIs("/item") || tagIs("/entry")) item_ = false;
          else if (tagIs("title") && item_ && dicht) { wl_ = 0; vol_ = false; stand_ = TITEL; return; }
          stand_ = ZOEK;
          return;
        }
        if (tl_ < sizeof(tag_) - 1) tag_[tl_++] = c;
        if (tl_ == 8 && !memcmp(tag_, "![CDATA[", 8)) { stand_ = ZOEK; }  // een lap tekst buiten de titel: < en > daarin zijn onschuldig
        return;
      case TITEL:
        if (c == '<') { stand_ = TITELTAG; tl_ = 0; return; }
        if (c == '&') { stand_ = ENTITEIT; el_ = 0; return; }
        bij(c);
        return;
      case ENTITEIT:
        if (c == ';') { entiteit(); stand_ = TITEL; return; }
        if (c == '<' || c == ' ' || el_ >= sizeof(ent_) - 1) {  // geen echte code: gewoon laten staan
          bij('&');
          for (int i = 0; i < el_; i++) bij(ent_[i]);
          stand_ = TITEL;
          teken(c);
          return;
        }
        ent_[el_++] = c;
        return;
      case TITELTAG:
        if (tl_ < sizeof(tag_) - 1) tag_[tl_++] = c;
        if (tl_ == 8 && !memcmp(tag_, "![CDATA[", 8)) { stand_ = CDATA; haak_ = 0; return; }
        if (c == '>') {
          tag_[tl_ - 1] = 0;
          if (tagIs("/title")) { titelKlaar(); stand_ = ZOEK; } else stand_ = TITEL;
        }
        return;
      case CDATA:
        if (c == ']') { haak_++; return; }
        if (c == '>' && haak_ >= 2) { for (; haak_ > 2; haak_--) bij(']'); stand_ = TITEL; return; }
        for (; haak_; haak_--) bij(']');
        bij(c);
        return;
    }
  }
};

// Eén regel die één keer van rechts naar links langsloopt en dan klaar is. Tekent alleen de puntjes die veranderen (knippert niet).
template <class S, int BREED = 128> class LoopBand {
 public:
  void begin(const char *t, int16_t y, uint16_t kleur, uint32_t nu) { t_ = t; y_ = y; k_ = kleur; start_ = nu; r_ = 0; vergeet(); }
  void vergeet() { memset(kol_, 0, sizeof(kol_)); plek_ = -30000; }  // de regel is zojuist zwart gemaakt: alles opnieuw tekenen
  bool loopt() const { return t_ != nullptr; }
  void stop() { t_ = nullptr; }
  void verplaats(int16_t y, uint16_t kleur, int rand) { y_ = y; k_ = kleur; r_ = rand; }  // rand = zoveel puntjes links en rechts vrijlaten
  uint32_t duur() const { return t_ ? ((uint32_t)strlen(t_) * 6 + BREED) * MS : 0; }
  template <class F> bool stap(S *s, F f, uint32_t nu) {  // false = helemaal voorbij
    if (!t_) return false;
    int lang = (int)strlen(t_) * 6, plek = (int)((nu - start_) / MS) - BREED;
    if (plek >= lang) plek = lang;  // nog één keer: alles leeg
    if (plek != plek_) {
      plek_ = plek;
      for (int x = r_; x < BREED - r_; x++) {
        int p = x + plek;
        uint8_t k = p >= 0 && p < lang && p % 6 < 5 ? f(t_[p / 6], p % 6) & 0x7F : 0, v = k ^ kol_[x];
        if (!v) continue;
        for (int r = 0; r < 7; r++) if (v >> r & 1) s->drawPixel(x, y_ + r, (k >> r & 1) ? k_ : 0);
        kol_[x] = k;
      }
    }
    if (plek >= lang) { t_ = nullptr; return false; }
    return true;
  }

 private:
  static const uint32_t MS = 32;
  const char *t_ = nullptr;
  int16_t y_ = 0;
  int plek_ = -30000, r_ = 0;
  uint16_t k_ = 0;
  uint32_t start_ = 0;
  uint8_t kol_[BREED];
};
