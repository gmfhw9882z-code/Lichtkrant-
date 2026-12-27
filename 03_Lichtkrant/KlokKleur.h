// KlokKleur.h - de klok kleurt mee met de albumhoes, met een zachte overgang (versie 5.61). Alleen rekenwerk (extra-test/test.cpp).
#pragma once
#include <stdint.h>
#include <string.h>

class KlokKleur {
 public:
  bool aan = false;
  uint8_t nu[3] = {0, 0, 0};
  // Deze kleur hoort er te staan. van = de kleur die er nu staat, voor de eerste keer.
  void zet(const uint8_t *doel, const uint8_t *van, uint32_t t) {
    if (!aan) { aan = true; memcpy(nu, van, 3); memcpy(naar_, nu, 3); klaar_ = true; }
    if (!memcmp(doel, naar_, 3)) return;
    memcpy(van_, nu, 3);
    memcpy(naar_, doel, 3);
    start_ = t;
    klaar_ = false;
  }
  void uit() { aan = false; klaar_ = true; }
  bool stap(uint32_t t) {  // true = de kleur is veranderd
    if (!aan || klaar_) return false;
    uint32_t d = t - start_;
    int p = d >= DUUR ? 256 : (int)(d * 256 / DUUR);
    for (int i = 0; i < 3; i++) nu[i] = van_[i] + ((int)naar_[i] - van_[i]) * p / 256;
    klaar_ = p == 256;
    return true;
  }

 private:
  static const uint32_t DUUR = 1500;
  uint8_t van_[3] = {0, 0, 0}, naar_[3] = {0, 0, 0};
  uint32_t start_ = 0;
  bool klaar_ = true;
};
