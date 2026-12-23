// Muziek.h - welk nummer speelt er op Spotify (versie 5.52). Leest het antwoord van
// https://api.spotify.com/v1/me/player/currently-playing teken voor teken: dat antwoord kan groot zijn (tientallen kB) en wij hebben
// alleen titel, artiest(en) en de tijd nodig. Zo kost het bijna geen werkgeheugen.
// Alleen rekenwerk, geen Arduino: te testen op de computer (extra-test/test.cpp).
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct Muziek {
  bool speelt = false;
  char titel[96] = "";      // UTF-8
  char artiest[96] = "";    // meer artiesten: met een komma ertussen; bij een podcast de naam van de show
  uint32_t duurMs = 0, plekMs = 0;
};

class MuziekLezer {
 public:
  Muziek m;
  bool klaar = false;  // het hele antwoord gelezen (de haakjes zijn dicht)
  void begin() { m = Muziek(); klaar = false; diep_ = 0; st_ = S_NIETS; wl_ = 0; verwachtSleutel_ = false; sleutel_ = K_ANDER; hoog_ = 0; }
  void lees(const uint8_t *p, size_t n) { for (size_t i = 0; i < n; i++) teken((char)p[i]); }

 private:
  enum Sleutel : uint8_t { K_ANDER, K_ITEM, K_ARTISTS, K_NAME, K_SHOW, K_SPEELT, K_PLEK, K_DUUR };
  enum Stand : uint8_t { S_NIETS, S_TEKST, S_ESC, S_UNI, S_GETAL };
  static const uint8_t MAX_DIEP = 12;
  uint8_t pad_[MAX_DIEP];    // onder welke sleutel staat elke { of [ (0 = de buitenste)
  bool lijst_[MAX_DIEP];
  uint8_t diep_ = 0;         // aantal open haakjes (telt door boven MAX_DIEP)
  uint8_t st_ = S_NIETS;
  bool verwachtSleutel_ = false;
  uint8_t sleutel_ = K_ANDER;
  char w_[96];
  uint8_t wl_ = 0;
  uint32_t uni_ = 0;
  uint8_t uniN_ = 0;
  uint32_t hoog_ = 0;        // eerste helft van een teken dat JSON in twee stukken schrijft

  void bij(char c) { if (wl_ < sizeof(w_) - 1) w_[wl_++] = c; }
  void uniKlaar() {
    if (uni_ >= 0xD800 && uni_ < 0xDC00) { hoog_ = uni_; return; }
    if (uni_ >= 0xDC00 && uni_ < 0xE000 && hoog_) uni_ = 0x10000 + ((hoog_ - 0xD800) << 10) + (uni_ - 0xDC00);
    hoog_ = 0;
    if (uni_ < 0x80) bij((char)uni_);
    else if (uni_ < 0x800) { bij((char)(0xC0 | (uni_ >> 6))); bij((char)(0x80 | (uni_ & 63))); }
    else if (uni_ < 0x10000) { bij((char)(0xE0 | (uni_ >> 12))); bij((char)(0x80 | ((uni_ >> 6) & 63))); bij((char)(0x80 | (uni_ & 63))); }
    else { bij((char)(0xF0 | (uni_ >> 18))); bij((char)(0x80 | ((uni_ >> 12) & 63))); bij((char)(0x80 | ((uni_ >> 6) & 63))); bij((char)(0x80 | (uni_ & 63))); }
  }
  bool in(uint8_t d, uint8_t k) const { return diep_ > d && d < MAX_DIEP && pad_[d] == k; }
  void kap() {  // een teken van meer bytes dat net niet paste, niet half laten staan
    int i = wl_;
    while (i > 0 && ((uint8_t)w_[i - 1] & 0xC0) == 0x80) i--;
    if (i > 0) {
      uint8_t c = w_[i - 1];
      int hoort = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
      if (wl_ - (i - 1) < hoort) wl_ = i - 1;
    }
    w_[wl_] = 0;
  }
  void tekstKlaar() {
    kap();
    if (verwachtSleutel_) {
      const char *s = w_;
      sleutel_ = !strcmp(s, "item") ? K_ITEM : !strcmp(s, "artists") ? K_ARTISTS : !strcmp(s, "name") ? K_NAME : !strcmp(s, "show") ? K_SHOW
               : !strcmp(s, "is_playing") ? K_SPEELT : !strcmp(s, "progress_ms") ? K_PLEK : !strcmp(s, "duration_ms") ? K_DUUR : K_ANDER;
      return;
    }
    if (sleutel_ != K_NAME) return;
    if (diep_ == 2 && in(1, K_ITEM)) strcpy(m.titel, w_);                                             // item.name
    else if ((diep_ == 4 && in(1, K_ITEM) && in(2, K_ARTISTS)) || (diep_ == 3 && in(1, K_ITEM) && in(2, K_SHOW))) {  // item.artists[].name of item.show.name
      size_t a = strlen(m.artiest), b = strlen(w_);
      if (!a) strcpy(m.artiest, w_);
      else if (a + b + 3 <= sizeof(m.artiest)) { strcat(m.artiest, ", "); strcat(m.artiest, w_); }
    }
  }
  void waardeKlaar() {  // getal, true, false of null
    w_[wl_] = 0;
    if (diep_ == 1 && sleutel_ == K_SPEELT) m.speelt = !strcmp(w_, "true");
    else if (diep_ == 1 && sleutel_ == K_PLEK) m.plekMs = strtoul(w_, nullptr, 10);
    else if (diep_ == 2 && in(1, K_ITEM) && sleutel_ == K_DUUR) m.duurMs = strtoul(w_, nullptr, 10);
  }
  void teken(char c) {
    if (st_ == S_TEKST) {
      if (c == '\\') st_ = S_ESC;
      else if (c == '"') { st_ = S_NIETS; tekstKlaar(); }
      else bij(c);
      return;
    }
    if (st_ == S_ESC) {
      st_ = S_TEKST;
      if (c == 'u') { st_ = S_UNI; uni_ = 0; uniN_ = 0; }
      else if (c == 'n' || c == 't' || c == 'r' || c == 'b' || c == 'f') bij(' ');
      else bij(c);
      return;
    }
    if (st_ == S_UNI) {
      uint8_t v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 0;
      uni_ = uni_ * 16 + v;
      if (++uniN_ == 4) { st_ = S_TEKST; uniKlaar(); }
      return;
    }
    if (st_ == S_GETAL) {
      if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || c == '-' || c == '+' || c == '.' || c == 'E') { bij(c); return; }
      st_ = S_NIETS;
      waardeKlaar();
    }
    switch (c) {
      case '"': st_ = S_TEKST; wl_ = 0; hoog_ = 0; return;
      case ':': verwachtSleutel_ = false; return;
      case ',': verwachtSleutel_ = diep_ && diep_ <= MAX_DIEP && !lijst_[diep_ - 1]; if (verwachtSleutel_) sleutel_ = K_ANDER; return;
      case '{': case '[':
        if (diep_ < MAX_DIEP) { pad_[diep_] = sleutel_; lijst_[diep_] = c == '['; }
        if (diep_ < 255) diep_++;
        verwachtSleutel_ = c == '{';
        sleutel_ = K_ANDER;
        return;
      case '}': case ']':
        if (diep_) diep_--;
        verwachtSleutel_ = false;
        sleutel_ = K_ANDER;
        if (!diep_) klaar = true;
        return;
      case ' ': case '\n': case '\r': case '\t': return;
      default: st_ = S_GETAL; wl_ = 0; bij(c);
    }
  }
};
