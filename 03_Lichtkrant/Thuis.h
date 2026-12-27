// Thuis.h - komt de telefoon net thuis op de wifi (versie 5.61)? Alleen rekenwerk: te testen op de computer (extra-test/test.cpp).
#pragma once
#include <stdint.h>
#include "Tijd.h"

class ThuisWacht {
 public:
  // Na elke controle van de telefoon. true = hij was lang weg en is er nu weer: tijd voor een groet.
  // Een telefoon die slaapt, antwoordt soms een paar minuten niet. Daarom pas na 20 minuten, en 's nachts na een uur.
  bool kijk(bool er, uint32_t nu, bool nacht) {
    if (!begonnen_ || nu - vorige_ > 300000UL) {  // net opgestart, of de lichtkrant had zelf geen wifi: dan weten we niet of je weg was
      begonnen_ = true;
      laatst_ = nu;
    }
    vorige_ = nu;
    if (!er) return false;
    uint32_t weg = nu - laatst_;
    laatst_ = nu;
    return weg >= (nacht ? 3600000UL : 1200000UL);
  }
  bool weg(uint32_t nu) const { return begonnen_ && verstreken(nu, laatst_) > 180000UL; }  // dan vaker kijken: de groet moet snel komen

 private:
  bool begonnen_ = false;
  uint32_t vorige_ = 0, laatst_ = 0;
};
