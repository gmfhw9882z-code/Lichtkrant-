// MuziekWeek.h - welke artiest en welk nummer speelden er deze week het meest (versie 5.61)?
// De lichtkrant kijkt toch al om de paar seconden wat er op Spotify speelt; hier wordt dat opgeteld. Dat kost dus geen extra
// internetverkeer, en Spotify hoeft er geen extra toestemming voor te geven.
//
// Alles staat in het flashgeheugen, zodat het een stroomstoring overleeft en geen werkgeheugen kost. Flash kan maar beperkt gewist worden,
// maar bitjes van 1 naar 0 zetten kan altijd: elke rij heeft daarom twee turflijsten, waarin per keer of per minuut een bitje uitgaat.
// Er wordt alleen gewist als er een nieuwe week begint.
//
// F = het stuk flash: bool lees(size_t plek, void *doel, size_t n), bool zet(size_t plek, const void *bron, size_t n), bool wis(int sector)
// Alleen rekenwerk, geen Arduino: te testen op de computer (extra-test/test.cpp).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "Muziek.h"

#define MW_SECTOREN 9
#define MW_RIJEN (MW_SECTOREN * 32)  // rij 0 is de kop
struct WeekRij {
  uint32_t kenmerk;   // 0xFFFFFFFF = nog leeg, 0 = mislukt (overslaan)
  char titel[44], artiest[40];
  uint8_t keer[8];    // 64 turfjes: zo vaak gespeeld (minstens 30 seconden)
  uint8_t min[32];    // 256 turfjes: minuten geluisterd
};
static_assert(sizeof(WeekRij) == 128, "32 rijen in een sector");
struct WeekTop {
  char titel[44], titelArtiest[40], artiest[40];
  int keer, titelMin, artiestMin, minuten, nummers;
};

template <class F> class MuziekWeek {
 public:
  explicit MuziekWeek(F &f) : f_(f) {}
  // Elke keer dat we van Spotify horen wat er speelt. week = de datum van de maandag (20261221), 0 = de klok staat nog niet goed.
  void kijk(const Muziek &m, long week, uint32_t nu) {
    if (!week || !m.titel[0] || m.podcast) { klaar(); return; }
    uint32_t k = kenmerkVan(m);
    if (k != k_) {
      klaar();
      if (!m.speelt) return;
      if (!naarWeek(week)) return;
      k_ = k;
      nieuweBeurt();
      rij_ = -1;
      over_ = 0;
      tel(m, m.plekMs < 30000 ? m.plekMs : 0);  // net begonnen: wat er al gespeeld is, telt mee
    } else {
      uint32_t echt = nu - toen_;
      if (m.plekMs + 3000 < plek_) {  // teruggesprongen: is het nummer opnieuw begonnen?
        if (m.plekMs < 30000 && plek_ > m.duurMs / 2) nieuweBeurt();
      } else if (m.plekMs > plek_) {
        uint32_t d = m.plekMs - plek_;
        tel(m, d > echt + 2000 ? 0 : d);  // doorgespoeld is niet geluisterd
      }
    }
    plek_ = m.plekMs;
    toen_ = nu;
    if (week_ != week) klaar();  // het nummer liep door tot in de nieuwe week: de volgende keer begint de telling daar
  }
  // Wat er deze week bovenaan staat. werk = ruimte voor MW_RIJEN getallen van 32 bits. false = nog niets geluisterd.
  template <class W> bool top(long week, WeekTop &t, W &werk) {
    memset(&t, 0, sizeof(t));
    if (!week || leesWeek() != week) return false;
    WeekRij r;
    int n = 1, beste = -1, besteK = 0, besteM = 0;
    for (; n < MW_RIJEN && f_.lees(n * sizeof(r), &r, sizeof(r)) && r.kenmerk != LEEG; n++) {
      if (!r.kenmerk) { werk.zet(n, 0); continue; }
      t.nummers++;
      int keer = turf(r.keer, sizeof(r.keer)), min = turf(r.min, sizeof(r.min));
      t.minuten += min;
      werk.zet(n, (kort(r.artiest) & 0xFFFFFE00u) | (uint32_t)min);  // 23 bits kenmerk van de artiest en 9 bits minuten
      if (keer > besteK || (keer == besteK && keer && min > besteM)) { beste = n; besteK = keer; besteM = min; }
    }
    if (beste < 0) return false;
    f_.lees(beste * sizeof(r), &r, sizeof(r));
    netjes(t.titel, r.titel, sizeof(t.titel));
    netjes(t.titelArtiest, r.artiest, sizeof(t.titelArtiest));
    t.keer = besteK;
    t.titelMin = besteM;
    int wie = -1;
    for (int i = 1; i < n; i++) {
      uint32_t a = werk.lees(i);
      if (!(a & 0x1FF)) continue;
      int som = 0;
      bool eerder = false;
      for (int j = 1; j < n; j++) {
        uint32_t b = werk.lees(j);
        if ((a ^ b) & 0xFFFFFE00u) continue;
        if (j < i) { eerder = true; break; }  // deze artiest is al geteld
        som += b & 0x1FF;
      }
      if (!eerder && som > t.artiestMin) { t.artiestMin = som; wie = i; }
    }
    if (wie >= 0) { f_.lees(wie * sizeof(r), &r, sizeof(r)); netjes(t.artiest, r.artiest, sizeof(t.artiest)); }
    else netjes(t.artiest, t.titelArtiest, sizeof(t.artiest));
    return true;
  }

 private:
  static const uint32_t LEEG = 0xFFFFFFFFu;
  F &f_;
  uint32_t k_ = 0;           // kenmerk van het nummer dat nu speelt, 0 = niets
  int rij_ = -1;             // de rij van dat nummer, -1 = nog niet opgezocht, -2 = er is geen plek meer
  uint32_t plek_ = 0, toen_ = 0;
  uint32_t beurt_ = 0, over_ = 0;  // geluisterd sinds het begin van deze beurt, en wat nog geen hele minuut is
  bool geteld_ = false;
  long week_ = 0;            // de week waar de flash nu voor klaarstaat

  static uint32_t meng(uint32_t h, const char *t, size_t n) { for (size_t i = 0; i < n && t[i]; i++) h = (h ^ (uint8_t)t[i]) * 16777619u; return h; }
  static uint32_t kort(const char *t) { uint32_t h = meng(2166136261u, t, sizeof(WeekRij::artiest)); return h ^ h >> 15; }
  static uint32_t kenmerkVan(const Muziek &m) {
    uint32_t h = meng(meng(2166136261u, m.titel, sizeof(m.titel)) * 31, m.artiest, sizeof(m.artiest));
    return h == LEEG || !h ? 1 : h;
  }
  static void netjes(char *doel, const char *bron, size_t n) {  // afkappen zonder half teken
    size_t l = strnlen(bron, n);
    if (l >= n) { l = n - 1; while (l && ((uint8_t)bron[l] & 0xC0) == 0x80) l--; }
    memmove(doel, bron, l);
    memset(doel + l, 0, n - l);
  }
  static int turf(const uint8_t *p, int n) { int u = 0; for (int i = 0; i < n; i++) for (uint8_t b = ~p[i]; b; b &= b - 1) u++; return u; }
  long leesWeek() {
    struct { char m[4]; uint32_t w; } k;
    return f_.lees(0, &k, sizeof(k)) && !memcmp(k.m, "MW01", 4) ? (long)k.w : 0;
  }
  static bool leeg(const WeekRij &r) { for (size_t i = 0; i < sizeof(r); i++) if (((const uint8_t *)&r)[i] != 0xFF) return false; return true; }
  bool naarWeek(long week) {  // nieuwe week: leegmaken. De kop komt als laatste, dus na een stroomstoring halverwege begint het gewoon opnieuw.
    if (week_ == week) return true;
    if (leesWeek() != week) {
      for (int s = 0; s < MW_SECTOREN; s++) {
        WeekRij r;
        if (s && f_.lees((size_t)s * 4096, &r, sizeof(r)) && leeg(r)) continue;  // rijen worden op volgorde gebruikt: is de eerste leeg, dan is alles leeg
        if (!f_.wis(s)) return false;
      }
      struct { char m[4]; uint32_t w; } k = {{'M', 'W', '0', '1'}, (uint32_t)week};
      if (!f_.zet(0, &k, sizeof(k))) return false;
    }
    week_ = week;
    return true;
  }
  void nieuweBeurt() { beurt_ = 0; geteld_ = false; }
  void zoek(const Muziek &m) {
    rij_ = -2;
    for (int i = 1; i < MW_RIJEN; i++) {
      uint32_t k;
      if (!f_.lees(i * sizeof(WeekRij), &k, 4)) return;
      if (k == k_) { rij_ = i; return; }
      if (k != LEEG) continue;
      WeekRij r;
      if (!f_.lees(i * sizeof(r), &r, sizeof(r))) return;
      if (!leeg(r)) {  // hier viel de stroom weg tijdens het schrijven: er staan halve namen, dus deze rij niet meer gebruiken
        k = 0;
        f_.zet(i * sizeof(r), &k, 4);
        continue;
      }
      memset(&r, 0xFF, sizeof(r));
      char eerste[sizeof(m.artiest)];
      netjes(eerste, m.artiest, m.hoofd && m.hoofd < sizeof(eerste) ? m.hoofd + 1u : sizeof(eerste));
      netjes(r.titel, m.titel, sizeof(r.titel));
      netjes(r.artiest, eerste, sizeof(r.artiest));
      // eerst de namen, het kenmerk als laatste: valt de stroom weg, dan telt de rij niet mee
      if (f_.zet(i * sizeof(r) + 4, r.titel, sizeof(r.titel) + sizeof(r.artiest)) && f_.zet(i * sizeof(r), &k_, 4)) rij_ = i;
      return;
    }
  }
  void turfje(size_t plek, int n) {  // het volgende bitje uitzetten
    uint8_t b[32];
    if (rij_ < 1 || !f_.lees(plek, b, n)) return;
    for (int i = 0; i < n; i++) if (b[i]) { b[i] &= b[i] - 1; f_.zet(plek + i, b + i, 1); return; }
  }
  void tel(const Muziek &m, uint32_t ms) {
    beurt_ += ms;
    over_ += ms;
    if (beurt_ < 30000) return;
    if (rij_ == -1) zoek(m);
    if (!geteld_) { geteld_ = true; turfje(rij_ * sizeof(WeekRij) + offsetof(WeekRij, keer), sizeof(WeekRij::keer)); }
    for (; over_ >= 60000; over_ -= 60000) turfje(rij_ * sizeof(WeekRij) + offsetof(WeekRij, min), sizeof(WeekRij::min));
  }
  void klaar() {  // een ander nummer of stil: de laatste halve minuut naar boven afronden
    if (k_ && rij_ > 0 && over_ >= 30000) turfje(rij_ * sizeof(WeekRij) + offsetof(WeekRij, min), sizeof(WeekRij::min));
    k_ = 0;
    rij_ = -1;
    over_ = 0;
  }
};
