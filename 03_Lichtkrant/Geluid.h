/*
  Geluid.h - speelt melodieën (RTTTL-tekst) op de piëzozoemer, zonder het
  scherm op te houden. Met volume (1-10).

  RTTTL ziet er zo uit:   Naam:d=4,o=6,b=120:c,d,e,8f,g.,2a,p,c7
    d = standaardlengte (4 = kwart), o = standaardoctaaf, b = tempo
    noot = [lengte]letter[#][.][octaaf]   p = rust   . = anderhalf keer zo lang
  Uitbreiding (versie 5.0, voor de echte sirene): ~375 = een toon van precies 375 Hz,
    en g=0 bij de instellingen = geen stilte tussen de tonen (de tonen gaan direct in elkaar over).
  Dezelfde regels als in de telefoonpagina, zodat het voorbeeld op de
  telefoon klinkt zoals op de lichtkrant (behalve de klank van de zoemer).

  Volume: de zoemer krijgt korter of langer stroom per trilling (PWM).
  Dat maakt hem zachter, maar verandert ook een beetje de klank. Een piëzo
  is het luidst rond 2,5-4 kHz; lage tonen klinken zachter.

  LET OP: niet fysiek getest.
*/
#pragma once
#include <Arduino.h>

bool magGeluid();  // staat in het hoofdbestand: false als "alleen geluid als ik thuis ben" aan staat en je weg bent

class Speler {
 public:
  void begin(uint8_t pin) {
    pin_ = pin;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(pin_, 2000, 10);
    ledcWrite(pin_, 0);
#else
    ledcSetup(KANAAL, 2000, 10);
    ledcAttachPin(pin_, KANAAL);
    ledcWrite(KANAAL, 0);
#endif
  }

  void volume(uint8_t v) { vol_ = v > 10 ? 10 : v; }

  // Begin met spelen (een lege tekst = stoppen). Geeft false als de tekst niet klopt.
  // altijd = true: een proefgeluid uit de app. Al het andere zwijgt als je niet thuis bent (magGeluid, 5.62).
  bool speel(const char *rtttl, bool altijd = false) {
    stop();
    altijd_ = altijd;
    if (!rtttl || !*rtttl || (!altijd && !magGeluid())) return true;
    strncpy(buf_, rtttl, sizeof(buf_) - 1);
    buf_[sizeof(buf_) - 1] = 0;
    // kop lezen: "naam:instellingen:noten", "instellingen:noten" of alleen noten
    char *a = strchr(buf_, ':');
    char *b = a ? strchr(a + 1, ':') : nullptr;
    const char *inst = "";
    pos_ = buf_;
    if (a && b) { *a = 0; *b = 0; inst = a + 1; pos_ = b + 1; }
    else if (a) {
      *a = 0;
      if (strchr(buf_, '=')) inst = buf_;
      pos_ = a + 1;
    }
    d_ = 4; o_ = 6; bpm_ = 63; gat_ = true;
    leesInstellingen(inst);
    if (bpm_ < 10) bpm_ = 10;
    if (bpm_ > 900) bpm_ = 900;
    if (d_ < 1) d_ = 4;
    actief_ = true;
    aan_ = false;
    volgende_ = millis();
    return true;
  }

  void stop() {
    actief_ = false;
    aan_ = false;
    uit();
  }

  bool bezig() const { return actief_; }

  // Elke ronde van loop() aanroepen.
  void stap() {
    if (!actief_) return;
    if (!altijd_ && !magGeluid()) { stop(); return; }
    uint32_t nu = millis();
    if ((int32_t)(nu - volgende_) < 0) return;
    if (aan_) {  // korte stilte tussen twee noten, zodat herhaalde noten los klinken
      aan_ = false;
      if (stilte_) {
        uit();
        volgende_ = nu + stilte_;
        return;
      }  // g=0: meteen de volgende toon (sirene)
    }
    uint32_t hz, ms;
    if (!volgendeNoot(hz, ms)) { stop(); return; }
    // (bij g=0 blijft de toon doorlopen tot de nieuwe frequentie: geen klik ertussen)
    if (hz) {
      toon(hz);
      aan_ = true;
      uint32_t speel = gat_ ? ms * 9 / 10 : ms;
      volgende_ = nu + speel;
      stilte_ = ms - speel;
    } else {
      uit();
      volgende_ = nu + ms;
    }
  }

 private:
  static const uint8_t KANAAL = 7;  // alleen voor esp32-boardpakket 2.x
  uint8_t pin_ = 255;
  uint8_t vol_ = 8;
  char buf_[640];
  char *pos_ = buf_;
  int d_ = 4, o_ = 6, bpm_ = 63;
  bool actief_ = false, aan_ = false, gat_ = true, altijd_ = false;
  uint32_t volgende_ = 0, stilte_ = 0;

  void leesInstellingen(const char *s) {
    while (*s) {
      while (*s == ' ' || *s == ',') s++;
      char k = tolower(*s);
      if (!k) break;
      const char *is = strchr(s, '=');
      if (!is) break;
      int v = atoi(is + 1);
      if (k == 'd' && v > 0) d_ = v;
      else if (k == 'o' && v > 0) o_ = v;
      else if (k == 'b' && v > 0) bpm_ = v;
      else if (k == 'g') gat_ = v != 0;
      s = strchr(is, ',');
      if (!s) break;
    }
  }

  // Leest de volgende noot. false = klaar (of onleesbaar).
  bool volgendeNoot(uint32_t &hz, uint32_t &ms) {
    while (*pos_ == ' ' || *pos_ == ',' || *pos_ == '\r' || *pos_ == '\n') pos_++;
    if (!*pos_) return false;
    int duur = 0;
    while (isdigit((unsigned char)*pos_)) duur = duur * 10 + (*pos_++ - '0');
    if (duur <= 0) duur = d_;
    if (*pos_ == '~') {  // toon in Hz, bijvoorbeeld ~375
      pos_++;
      long f = strtol(pos_, &pos_, 10);
      while (*pos_ && *pos_ != ',') pos_++;
      ms = (240000UL / bpm_) / duur;
      hz = f < 50 ? 50 : (f > 12000 ? 12000 : f);
      return true;
    }
    char n = tolower(*pos_);
    static const int8_t STAP[7] = {9, 11, 0, 2, 4, 5, 7};  // a b c d e f g
    int halve = -1;
    if (n >= 'a' && n <= 'g') halve = STAP[n - 'a'];
    else if (n == 'h') halve = 11;
    else if (n != 'p') return false;
    pos_++;
    if (*pos_ == '#') { if (halve >= 0) halve++; pos_++; }
    bool punt = false;
    if (*pos_ == '.') { punt = true; pos_++; }
    int oct = o_;
    if (isdigit((unsigned char)*pos_)) oct = *pos_++ - '0';
    if (*pos_ == '.') { punt = true; pos_++; }
    // de rest tot de komma overslaan
    while (*pos_ && *pos_ != ',') pos_++;
    ms = (240000UL / bpm_) / duur;
    if (punt) ms += ms / 2;
    if (halve < 0) { hz = 0; return true; }
    // A4 = 440 Hz
    float f = 440.0f * powf(2.0f, (oct - 4) + (halve - 9) / 12.0f);
    if (f < 50) f = 50;
    if (f > 12000) f = 12000;
    hz = (uint32_t)(f + 0.5f);
    return true;
  }

  uint32_t duty() const {
    static const uint16_t T[11] = {0, 4, 8, 16, 30, 55, 95, 150, 230, 340, 511};
    return T[vol_];
  }

  void toon(uint32_t hz) {
    if (pin_ == 255) return;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWriteTone(pin_, hz);  // zet ook de stand op 50%
    ledcWrite(pin_, duty());
#else
    ledcWriteTone(KANAAL, hz);
    ledcWrite(KANAAL, duty());
#endif
  }

  void uit() {
    if (pin_ == 255) return;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(pin_, 0);
#else
    ledcWrite(KANAAL, 0);
#endif
  }
};
