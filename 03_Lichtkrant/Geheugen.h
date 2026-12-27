#pragma once
#include <stddef.h>
#include <stdint.h>
extern volatile bool tlsAlles;
extern volatile uint32_t tlsGeweigerd;
size_t ramVrij();
size_t ramMin();
size_t ramBlok();
// Er is nu een beveiligde verbinding open en er is weinig geheugen over (5.57): laat iets anders dat geheugen kost even wachten.
// Duurt hooguit 8 seconden, meestal 1 of 2.
bool tlsKrap();
extern volatile uint32_t tlsHervat;  // zo vaak ging een verbinding met Spotify met een kaartje van de vorige keer (5.57.1)

// ---------- het "woordgeheugen" (versie 5.55)
// De ESP32 heeft ruim 45 kB werkgeheugen dat alleen per 4 bytes te lezen en te schrijven is. Gewone code kan daar niets mee, dus het
// lag ongebruikt terwijl het gewone geheugen opraakte. Onze eigen grote lijsten staan er nu in, via deze hulpjes: nooit rechtstreeks
// met een gewone pointer of memcpy aan zitten (dat geeft een crash).
uint32_t *woordPak(size_t bytes, bool ookGewoon);  // nullptr = geen plek. ookGewoon: mag desnoods in het gewone geheugen
inline void woordZet16(uint32_t *p, size_t i, uint16_t v) {
  volatile uint32_t *w = p + i / 2;
  *w = (i & 1) ? (*w & 0xFFFFu) | (uint32_t)v << 16 : (*w & 0xFFFF0000u) | v;
}
inline uint16_t woordLees16(const uint32_t *p, size_t i) {
  uint32_t w = *(const volatile uint32_t *)(p + i / 2);
  return (i & 1) ? w >> 16 : w & 0xFFFF;
}
inline void woordZet8(uint32_t *p, size_t i, uint8_t v) {
  volatile uint32_t *w = p + i / 4;
  unsigned s = (i & 3) * 8;
  *w = (*w & ~(0xFFu << s)) | (uint32_t)v << s;
}
inline uint8_t woordLees8(const uint32_t *p, size_t i) { return *(const volatile uint32_t *)(p + i / 4) >> ((i & 3) * 8); }

// Een lijst van N stuks T in het woordgeheugen: lezen en schrijven gaat met een kopie van een heel stuk.
template <class T, int N> class WoordLijst {
  static_assert(sizeof(T) % 4 == 0 && alignof(T) == 4, "alleen voor gegevens in stappen van 4 bytes");
  uint32_t *p_ = nullptr;

 public:
  void begin() { if (!p_) p_ = woordPak(N * sizeof(T), true); }  // in setup(), er is dan altijd plek
  T lees(int i) const {
    T t;
    uint32_t *d = (uint32_t *)&t;
    const volatile uint32_t *b = p_ + i * (sizeof(T) / 4);
    for (size_t k = 0; k < sizeof(T) / 4; k++) d[k] = p_ ? b[k] : 0;
    return t;
  }
  void zet(int i, const T &t) {
    if (!p_) return;
    const uint32_t *b = (const uint32_t *)&t;
    volatile uint32_t *d = p_ + i * (sizeof(T) / 4);
    for (size_t k = 0; k < sizeof(T) / 4; k++) d[k] = b[k];
  }
};

// Verbindingen van telefoons die weggevallen zijn afbreken; anders houden ze minutenlang tot 6 kB per stuk vast (5.55)
void ruimDodeVerbindingen(bool nu = false);  // nu = na twee vergeefse pogingen al
size_t webOnderweg(uint32_t ip, uint16_t poort);  // 5.61: bytes die nog niet bij deze telefoon zijn aangekomen
extern volatile uint32_t dodeVerbindingen;
