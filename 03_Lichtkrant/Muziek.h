// Muziek.h - welk nummer speelt er op Spotify (versie 5.52). Leest het antwoord van
// https://api.spotify.com/v1/me/player/currently-playing teken voor teken: dat antwoord kan groot zijn (tientallen kB) en wij hebben
// alleen titel, artiest(en), de tijd en het adres van de kleine albumhoes (5.57) nodig. Zo kost het bijna geen werkgeheugen.
// Dezelfde lezer leest ook de wachtrij (https://api.spotify.com/v1/me/player/queue, 5.59).
// Alleen rekenwerk, geen Arduino: te testen op de computer (extra-test/test.cpp).
#pragma once
#include <initializer_list>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct Muziek {
  bool speelt = false;
  char titel[96] = "";      // UTF-8
  char artiest[96] = "";    // meer artiesten: met een komma ertussen; bij een podcast de naam van de show
  uint32_t duurMs = 0, plekMs = 0;
  char hoes[100] = "";      // adres van het plaatje van 64x64 (5.57); leeg = geen
  uint8_t hoofd = 0;        // zoveel tekens van artiest zijn de eerste (de hoofdartiest) (5.61)
  bool podcast = false;     // een aflevering van een show, geen muziek (5.61)
};

struct alignas(4) RijNummer { char titel[64], artiest[48]; };  // een nummer uit de wachtrij, afgekapt (5.59)
#define RIJ_MAX 6                                               // zoveel nummers onthouden we

// Alleen plaatjes van Spotify zelf ophalen, en alleen beveiligd (5.57)
inline bool hoesAdresGoed(const char *u) {
  if (strncmp(u, "https://", 8)) return false;
  const char *h = u + 8;
  size_t l = strcspn(h, "/");
  if (h[l] != '/') return false;
  for (const char *p = h; *p; p++)
    if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '-' || *p == '.' || *p == '_' || *p == '/')) return false;
  for (const char *e : {".scdn.co", ".spotifycdn.com"}) {
    size_t n = strlen(e);
    if (l > n && !strncmp(h + l - n, e, n)) return true;
  }
  return false;
}
inline uint32_t hoesNummer(const char *u) {  // kort kenmerk van het adres; 0 = geen hoes
  if (!*u) return 0;
  uint32_t h = 2166136261u;
  for (; *u; u++) h = (h ^ (uint8_t)*u) * 16777619u;
  return h | 1;
}

class MuziekLezer {
 public:
  Muziek m;
  bool klaar = false;  // het hele antwoord gelezen (de haakjes zijn dicht), of genoeg nummers uit de wachtrij
  // opNummer: dan is dit de wachtrij, en komt elk nummer daar binnen (met m erin); hij geeft false als het er genoeg zijn
  typedef bool (*OpNummer)(const Muziek &m);
  void begin(OpNummer opNummer = nullptr) { m = Muziek(); op_ = opNummer; b_ = opNummer ? 2 : 1; klaar = false; diep_ = 0; st_ = S_NIETS; wl_ = 0; verwachtSleutel_ = false; sleutel_ = K_ANDER; hoog_ = 0; hoesBreed_ = 0; plUrl_[0] = 0; plBreed_ = 0; }
  void lees(const uint8_t *p, size_t n) { for (size_t i = 0; i < n && !(klaar && b_ == 2); i++) teken((char)p[i]); }

  static void zet(char *doel, size_t n, const char *bron) {  // afkappen zonder half teken
    size_t l = strlen(bron);
    if (l >= n) { l = n - 1; while (l && ((uint8_t)bron[l] & 0xC0) == 0x80) l--; }
    memcpy(doel, bron, l);
    doel[l] = 0;
  }

 private:
  enum Sleutel : uint8_t { K_ANDER, K_ITEM, K_ARTISTS, K_NAME, K_SHOW, K_SPEELT, K_PLEK, K_DUUR, K_ALBUM, K_IMAGES, K_URL, K_BREED, K_QUEUE };
  enum Stand : uint8_t { S_NIETS, S_TEKST, S_ESC, S_UNI, S_GETAL };
  static const uint8_t MAX_DIEP = 12;
  OpNummer op_ = nullptr;
  uint8_t b_ = 1;            // op deze diepte staan de gegevens van een nummer: {item:{...}} is 1, {queue:[{...}]} is 2
  uint8_t pad_[MAX_DIEP];    // onder welke sleutel staat elke { of [ (0 = de buitenste)
  bool lijst_[MAX_DIEP];
  uint8_t diep_ = 0;         // aantal open haakjes (telt door boven MAX_DIEP)
  uint8_t st_ = S_NIETS;
  bool verwachtSleutel_ = false;
  uint8_t sleutel_ = K_ANDER;
  char w_[128];              // ruimer dan een titel: het adres van een hoes moet er heel in passen
  uint8_t wl_ = 0;
  uint32_t uni_ = 0;
  uint8_t uniN_ = 0;
  char plUrl_[100];          // het plaatje dat nu gelezen wordt
  uint16_t plBreed_ = 0, hoesBreed_ = 0;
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
  bool inNummer() const { return op_ ? in(1, K_QUEUE) && lijst_[1] && diep_ > 2 : in(1, K_ITEM); }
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
  // Zitten we in één plaatje van de hoes? Bij muziek item.album.images[], bij een podcast item.images[] of item.show.images[].
  bool inHoes() const {
    if (op_ || !in(1, K_ITEM)) return false;  // van de wachtrij hebben we de hoezen niet nodig
    if (diep_ == 5) return in(3, K_IMAGES) && (in(2, K_ALBUM) || in(2, K_SHOW));
    return diep_ == 4 && in(2, K_IMAGES);
  }
  void plaatjeKlaar() {  // het kleinste plaatje is genoeg: Spotify heeft hoezen van 640, 300 en 64 breed
    if (plUrl_[0] && plBreed_ && plBreed_ <= 100 && (!hoesBreed_ || plBreed_ < hoesBreed_)) { strcpy(m.hoes, plUrl_); hoesBreed_ = plBreed_; }
  }
  void tekstKlaar() {
    bool heel = wl_ < sizeof(w_) - 1;
    kap();
    if (verwachtSleutel_) {
      const char *s = w_;
      sleutel_ = !strcmp(s, "item") ? K_ITEM : !strcmp(s, "artists") ? K_ARTISTS : !strcmp(s, "name") ? K_NAME : !strcmp(s, "show") ? K_SHOW
               : !strcmp(s, "is_playing") ? K_SPEELT : !strcmp(s, "progress_ms") ? K_PLEK : !strcmp(s, "duration_ms") ? K_DUUR
               : !strcmp(s, "album") ? K_ALBUM : !strcmp(s, "images") ? K_IMAGES : !strcmp(s, "url") ? K_URL : !strcmp(s, "width") ? K_BREED
               : !strcmp(s, "queue") ? K_QUEUE : K_ANDER;
      return;
    }
    if (sleutel_ == K_URL && inHoes()) { if (heel && strlen(w_) < sizeof(plUrl_)) strcpy(plUrl_, w_); return; }
    if (sleutel_ != K_NAME || !inNummer()) return;
    if (diep_ == b_ + 1) zet(m.titel, sizeof(m.titel), w_);                                           // item.name
    else if ((diep_ == b_ + 3 && in(b_ + 1, K_ARTISTS)) || (diep_ == b_ + 2 && in(b_ + 1, K_SHOW))) {  // item.artists[].name of item.show.name
      size_t a = strlen(m.artiest), b = strlen(w_);
      if (diep_ == 3) m.podcast = true;
      if (!a) { zet(m.artiest, sizeof(m.artiest), w_); m.hoofd = strlen(m.artiest); }
      else if (a + b + 3 <= sizeof(m.artiest)) { strcat(m.artiest, ", "); strcat(m.artiest, w_); }
    }
  }
  void waardeKlaar() {  // getal, true, false of null
    w_[wl_] = 0;
    if (diep_ == 1 && sleutel_ == K_SPEELT) m.speelt = !strcmp(w_, "true");
    else if (diep_ == 1 && sleutel_ == K_PLEK) m.plekMs = strtoul(w_, nullptr, 10);
    else if (diep_ == 2 && in(1, K_ITEM) && sleutel_ == K_DUUR) m.duurMs = strtoul(w_, nullptr, 10);
    else if (sleutel_ == K_BREED && inHoes()) { unsigned long b = strtoul(w_, nullptr, 10); plBreed_ = b > 9999 ? 9999 : b; }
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
        if (c == '{' && inHoes()) { plUrl_[0] = 0; plBreed_ = 0; }
        return;
      case '}': case ']':
        if (c == '}' && inHoes()) plaatjeKlaar();
        if (c == '}' && op_ && diep_ == 3 && inNummer()) {  // een nummer uit de wachtrij is compleet
          if (m.titel[0] && !op_(m)) { klaar = true; op_ = nullptr; }
          m.titel[0] = m.artiest[0] = 0;
        }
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

// Hoe lang wachten we voor we Spotify weer vragen wat er speelt (5.57.1)? Dat was 20 seconden tijdens een nummer, 30 op pauze en 2 minuten als
// het lang stil was; een nieuw nummer kwam daardoor veel te laat op het scherm. Spotify telt de vragen per 30 seconden en zegt niet waar de
// grens ligt; 8 per halve minuut is heel gewoon. Vindt Spotify het toch te veel (429), dan vragen we een dag lang vijf keer zo weinig.
// stilMs = hoe lang het al stil is
inline uint32_t muziekWacht(const Muziek &m, uint32_t stilMs, bool nacht, bool rustig) {
  uint32_t w = 4000;
  if (m.speelt) {  // loopt het nummer eerder af, dan kijken we net na het eind
    uint32_t rest = m.duurMs > m.plekMs ? m.duurMs - m.plekMs : 0;
    if (m.duurMs && rest + 600 < w) w = rest + 600 < 1500 ? 1500 : rest + 600;
  } else if (stilMs > 600000UL) w = nacht ? 30000 : 15000;
  else if (stilMs > 120000UL) w = 8000;
  return rustig ? w * 5 : w;
}
