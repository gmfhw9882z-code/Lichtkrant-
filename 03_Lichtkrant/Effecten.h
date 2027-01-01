// Effecten.h - feesteffecten die OVER het beeld heen spelen (versie 5.62): wat er staat (klok, melding, bericht) blijft
// gewoon staan en leeft door. Elk effect speelt een keer, met een begin en een eind, en is daarna vanzelf weg.
//
// Vloeiend: 50 beelden per seconde, plaatsen met stukjes van een punt (randen worden half gekleurd) en staarten die
// uitdoven. Getekend wordt in stroken van 8 rijen (4 kB), daaronder ligt de kopie van het beeld uit Scherm128.h.
// Het vuurwerk van 1 januari en de feestshow gebruiken dezelfde code.
#pragma once
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "Emoji.h"
#include "Geheugen.h"

#ifndef EF_RND
#define EF_RND() esp_random()
#endif

// Volgorde niet veranderen: de nummers staan in de app, op papa's pagina en in bewaarde instellingen.
enum { EF_VUURWERK, EF_CONFETTI, EF_BALLONNEN, EF_EMOJI, EF_STERREN, EF_DISCO, EF_BUBBELS, EF_SNEEUW, EF_PIEMEL,
       EF_HARTJES, EF_REGENBOOG, EF_OPTOCHT, EF_HELI, EF_GLITTER, EF_RAKET, EF_UFO, EF_VISSEN, EF_VLINDERS, EF_KRINGEN, EF_MATRIX,
       EF_VUUR, EF_EIGEN, EF_SPRING,
       EF_AANTAL };  // 5.66: eigen = een emoji met zelf gekozen richting en snelheid, spring = een grote emoji die over het scherm stuitert
static const char *const EF_NAAM[EF_AANTAL] = {"vuurwerk", "confetti", "ballonnen", "emoji-regen", "sterrenhemel", "disco", "bubbels",
                                               "sneeuw", "piemel", "hartjes", "regenboog", "optocht", "helikopter", "glitter",
                                               "raket", "ufo", "vissen", "vlinders", "kringen", "matrix", "vuur", "eigen", "spring"};

// Voertuigen voor de optocht en de helikopter (de tekeningen staan in het hoofdbestand).
// wat: 0 ambulance, 1 brandweer, 2 politie, 3 Lifeliner. Geeft false voor een doorzichtig punt.
bool efVoertuig(int wat, int c, int r, uint32_t ms, uint32_t *rgb);
void efVoertuigMaat(int wat, int *breed, int *hoog);

static const uint32_t EF_KLEUR[8] = {0xFF2828, 0xFFBE00, 0x32DC50, 0x4682FF, 0xC846FF, 0xFFFFFF, 0xFF7800, 0xFF5AB4};  // 0xRRGGBB

class Effect {
 public:
  static const int MAXP = 150;
  static const int BAND = 8;
  struct P { float x, y, vx, vy, t0; uint8_t soort, kleur, a, b; };
  uint8_t soort = 0, emoji = 255;
  // Alleen voor EF_EIGEN: richting 0 = naar rechts, dan steeds een achtste slag met de klok mee; snelheid 1 rustig, 2 gewoon, 3 snel
  uint8_t richting = 0, snelheid = 2;

  bool actief() const { return p_ != nullptr; }
  // keer: zo vaak achter elkaar (0 = doorlopend, voor de jaarwisseling). hoogte: het vuurwerk spat boven deze rij uiteen.
  bool begin(uint8_t s, uint8_t emo, uint8_t keer, int hoogte = 64) {
    eind();
    p_ = (P *)calloc(MAXP, sizeof(P));
    band_ = woordPak(128 * BAND * 4, true);
    if (!p_ || !band_) { eind(); return false; }
    soort = s; emoji = emo; keer_ = keer; H = hoogte;
    gestart_ = false;
    return true;
  }
  void eind() {
    free(p_); free(band_);
    p_ = nullptr; band_ = nullptr;
  }

  // Elke ronde van loop(), na het tekenen van het beeld zelf. De schaduwkopie moet aan staan. Geeft false als het klaar is.
  template <class G>
  bool stap(G *g, uint32_t ms) {
    if (!p_ || !g->schaduw()) return false;
    if (!gestart_) { gestart_ = true; herbegin(ms); }
    float dt = (ms - vorige_) / 1000.0f;
    if (dt > 0.08f) dt = 0.08f;
    if (dt < 0) dt = 0;
    vorige_ = ms;
    ms_ = ms;
    t_ = (ms - start_) / 1000.0f;
    bool bezig = beweeg(dt);
    if (!bezig) {
      if (keer_ == 1) return false;
      if (keer_) keer_--;
      herbegin(ms);
      beweeg(0);
    }
    uint32_t som = 0;
    for (by_ = 0; by_ < 64; by_ += BAND) {
      for (int i = 0; i < 128 * BAND; i++) band_[i] = 0;
      teken();
      for (int r = 0; r < BAND; r++)
        for (int x = 0; x < 128; x++) {
          uint32_t v = band_[r * 128 + x];
          int y = by_ + r;
          if (!v) {
            if (g->bedekt(x, y)) g->herstel(x, y);
            continue;
          }
          uint16_t o = g->onder(x, y);
          int blijft = 255 - (int)(v >> 24);
          int rr = (int)(v & 255) + (((o >> 11) << 3) * blijft) / 255;
          int gg = (int)((v >> 8) & 255) + ((((o >> 5) & 63) << 2) * blijft) / 255;
          int bb = (int)((v >> 16) & 255) + (((o & 31) << 3) * blijft) / 255;
          if (rr > 255) rr = 255;
          if (gg > 255) gg = 255;
          if (bb > 255) bb = 255;
          uint16_t k = (uint16_t)(((rr & 0xF8) << 8) | ((gg & 0xFC) << 3) | (bb >> 3));
          som += (rr >> 3) + (gg >> 3) + (bb >> 3);
          g->bovenop(x, y, k);
        }
    }
    g->zetExtra(som);
    return true;
  }

 protected:  // Horror.h bouwt hierop voort (5.70)
  P *p_ = nullptr;
  uint32_t *band_ = nullptr;
  uint32_t start_ = 0, vorige_ = 0, ms_ = 0;
  float t_ = 0, volgende_ = 0;
  uint8_t keer_ = 1;
  int H = 64, by_ = 0, teller_ = 0;
  bool gestart_ = false;

  // Kleur van een letter uit een emoji-tekening als 0xRRGGBB, 0xFF000000 = doorzichtig
  static uint32_t emojiRgb(char l) {
    const char *pos = strchr(EMOJI_LETTERS, l);
    if (l == '.' || !pos) return 0xFF000000u;
    int n = pos - EMOJI_LETTERS;
    return (uint32_t)EMOJI_RGB[n][0] << 16 | (uint32_t)EMOJI_RGB[n][1] << 8 | EMOJI_RGB[n][2];
  }
  static float rnd(float a, float b) { return a + (EF_RND() % 1000) / 1000.0f * (b - a); }
  static float zacht(float x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }

  // ---------- tekenen in de strook (a = dekking 0..255)
  // Gewoon punt. Twee halve punten van hetzelfde ding tellen op tot een heel punt, zo blijft schuiven vloeiend.
  void punt(int x, int y, uint32_t rgb, int a) {
    y -= by_;
    if (x < 0 || x > 127 || y < 0 || y >= BAND || a <= 0) return;
    if (a > 255) a = 255;
    uint32_t v = band_[y * 128 + x];
    int r = v & 255, g = (v >> 8) & 255, b = (v >> 16) & 255, va = v >> 24;
    int cr = ((rgb >> 16) & 255) * a / 255, cg = ((rgb >> 8) & 255) * a / 255, cb = (rgb & 255) * a / 255;
    if (va + a <= 255) { r += cr; g += cg; b += cb; va += a; }
    else {
      int rest = 255 - a;
      r = cr + r * rest / 255; g = cg + g * rest / 255; b = cb + b * rest / 255; va = a + va * rest / 255;
    }
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    band_[y * 128 + x] = (uint32_t)r | (uint32_t)g << 8 | (uint32_t)b << 16 | (uint32_t)va << 24;
  }
  // Licht: telt op bij wat eronder ligt (vonken, stralen)
  void licht(int x, int y, uint32_t rgb, int a) {
    y -= by_;
    if (x < 0 || x > 127 || y < 0 || y >= BAND || a <= 0) return;
    if (a > 255) a = 255;
    uint32_t v = band_[y * 128 + x];
    int r = (v & 255) + ((rgb >> 16) & 255) * a / 255, g = ((v >> 8) & 255) + ((rgb >> 8) & 255) * a / 255,
        b = ((v >> 16) & 255) + (rgb & 255) * a / 255, va = v >> 24;
    if (va < a / 2) va = a / 2;
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    band_[y * 128 + x] = (uint32_t)r | (uint32_t)g << 8 | (uint32_t)b << 16 | (uint32_t)va << 24;
  }
  // Punt op een plaats met stukjes: verdeeld over 2 x 2 punten
  void stip(float x, float y, uint32_t rgb, int a, bool gloed = false) {
    if (y < by_ - 2 || y > by_ + BAND + 1) return;
    int xi = (int)floorf(x), yi = (int)floorf(y);
    float fx = x - xi, fy = y - yi;
    int w[4] = {(int)(a * (1 - fx) * (1 - fy)), (int)(a * fx * (1 - fy)), (int)(a * (1 - fx) * fy), (int)(a * fx * fy)};
    for (int i = 0; i < 4; i++) {
      if (gloed) licht(xi + (i & 1), yi + (i >> 1), rgb, w[i]);
      else punt(xi + (i & 1), yi + (i >> 1), rgb, w[i]);
    }
  }
  // Rondje met een zachte rand
  void schijf(float cx, float cy, float r, uint32_t rgb, int a, bool gloed = false) {
    if (cy + r + 1 < by_ || cy - r - 1 > by_ + BAND) return;
    for (int y = (int)floorf(cy - r - 1); y <= (int)ceilf(cy + r + 1); y++) {
      if (y < by_ || y >= by_ + BAND) continue;
      for (int x = (int)floorf(cx - r - 1); x <= (int)ceilf(cx + r + 1); x++) {
        float d = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)), dek = r + 0.5f - d;
        if (dek <= 0) continue;
        if (dek > 1) dek = 1;
        if (gloed) licht(x, y, rgb, (int)(a * dek)); else punt(x, y, rgb, (int)(a * dek));
      }
    }
  }
  // Plaatje van letters met een plaats met stukjes; kleur(c) geeft 0xRRGGBB of 0xFF000000 voor doorzichtig
  typedef uint32_t (*Kleurkiezer)(const void *, int, int);
  template <class F>  // het echte werk staat maar één keer in het programma
  void plaatje(int breed, int hoog, float x, float y, F kleur, int a = 255) {
    plaatjeZo(breed, hoog, x, y, [](const void *f, int c, int r) -> uint32_t { return (*(const F *)f)(c, r); }, &kleur, a);
  }
  void plaatjeZo(int breed, int hoog, float x, float y, Kleurkiezer kleur, const void *f, int a) {
    if (y + hoog + 1 < by_ || y - 1 > by_ + BAND) return;
    int xi = (int)floorf(x), yi = (int)floorf(y);
    float fx = x - xi, fy = y - yi;
    for (int r = 0; r < hoog; r++) {
      if (yi + r + 1 < by_ || yi + r >= by_ + BAND) continue;
      for (int c = 0; c < breed; c++) {
        uint32_t k = kleur(f, c, r);
        if (k & 0xFF000000u) continue;
        punt(xi + c, yi + r, k, (int)(a * (1 - fx) * (1 - fy)));
        punt(xi + c + 1, yi + r, k, (int)(a * fx * (1 - fy)));
        punt(xi + c, yi + r + 1, k, (int)(a * (1 - fx) * fy));
        punt(xi + c + 1, yi + r + 1, k, (int)(a * fx * fy));
      }
    }
  }

  P *vrij() { for (int i = 0; i < MAXP; i++) if (!p_[i].soort) return &p_[i]; return nullptr; }
  bool leeft() const { for (int i = 0; i < MAXP; i++) if (p_[i].soort) return true; return false; }
  void nieuw(float x, float y, float vx, float vy, uint8_t srt, uint8_t kleur, uint8_t a = 0, uint8_t b = 0, float wacht = 0) {
    P *q = vrij();
    if (q) *q = {x, y, vx, vy, t_ + wacht, srt, kleur, a, b};
  }

  virtual void herbegin(uint32_t ms) {
    memset(p_, 0, MAXP * sizeof(P));
    start_ = vorige_ = ms_ = ms;
    t_ = 0;
    volgende_ = 0;
    teller_ = 0;
    switch (soort) {
      case EF_CONFETTI:
        for (int i = 0; i < 140; i++) {
          bool links = i % 2 == 0;
          float wacht = i < 90 ? 0 : 1.1f, hoek = rnd(0.9f, 1.45f), v = rnd(90, 215);
          nieuw(links ? -2 : 130, 66, (links ? 1 : -1) * cosf(hoek) * v, -sinf(hoek) * v, 1, EF_RND() % 8, (uint8_t)(EF_RND() % 200), 0, wacht);
        }
        break;
      case EF_BALLONNEN:
        for (int i = 0; i < 11; i++)
          nieuw(6 + (i * 47 % 118), 70 + (i % 3) * 5, rnd(0, 6.28f), -rnd(17, 25), 1, (i * 3) % 8, 0, (uint8_t)(i % 4 == 0), i * 0.22f);
        break;
      case EF_EMOJI:
        for (int i = 0; i < 22; i++)
          nieuw(2 + (i * 53 % 116), -9, rnd(0, 6.28f), rnd(26, 40), 1, 0, 0,
                emoji < EMOJI_AANTAL ? emoji : (uint8_t)(EF_RND() % 32), i * 0.17f);
        break;
      case EF_STERREN:
        for (int i = 0; i < 7; i++)
          nieuw(rnd(-20, 90), rnd(-4, 30), rnd(65, 100), rnd(18, 40), 2, i % 3 ? 5 : 1, 0, 0, i * 0.55f);
        for (int i = 0; i < 40; i++) nieuw(rnd(1, 126), rnd(1, 62), rnd(0.9f, 1.8f), 0, 1, i % 3 ? 5 : 1, (uint8_t)(i < 10), 0, rnd(0, 3.6f));
        break;
      case EF_BUBBELS:
        for (int i = 0; i < 26; i++)
          nieuw(rnd(5, 122), 68, rnd(0, 6.28f), -rnd(18, 32), 1, i % 3 ? 3 : 5, (uint8_t)(2 + EF_RND() % 4), (uint8_t)(2 + EF_RND() % 36), i * 0.16f);
        break;
      case EF_SNEEUW:
        for (int i = 0; i < 130; i++)
          nieuw(rnd(0, 128), -3, rnd(0, 6.28f), rnd(16, 34), 1, 5, (uint8_t)(i % 11 == 0 ? 2 : (i % 3 ? 0 : 1)), 0, rnd(0, 4.0f));
        break;
      case EF_HARTJES:
        for (int i = 0; i < 18; i++)
          nieuw(4 + (i * 41 % 112), 68, rnd(0, 6.28f), -rnd(16, 28), 1, i % 3 == 0 ? 7 : 0, (uint8_t)(i % 4 == 0), 0, i * 0.22f);
        break;
      case EF_GLITTER:
        for (int i = 0; i < 90; i++) nieuw(rnd(1, 126), rnd(1, 62), rnd(0.5f, 0.9f), 0, 1, i % 4 == 0 ? 1 : (i % 4 == 1 ? 3 : 5), (uint8_t)(i % 5 == 0), 0, i * 0.045f);
        break;
      case EF_VISSEN:  // een school vissen van rechts naar links
        for (int i = 0; i < 16; i++)
          nieuw(130 + (i * 29 % 80) + rnd(0, 6), 3 + (i * 23 % 56), -rnd(38, 52), rnd(0, 6.28f), 1, (i * 3) % 8, (uint8_t)(i % 5 == 0));
        break;
      case EF_VLINDERS:
        for (int i = 0; i < 10; i++)
          nieuw(6 + (i * 37 % 112), 68, rnd(0, 6.28f), -rnd(17, 27), 1, (i * 3 + 1) % 8, (uint8_t)(EF_RND() % 100), 0, i * 0.25f);
        break;
      case EF_KRINGEN:  // druppels in het water: b = de rij waar de druppel neerkomt
        for (int i = 0; i < 18; i++)
          nieuw(rnd(8, 120), -3, 0, rnd(70, 95), 1, i % 3 == 0 ? 5 : 3, 0, (uint8_t)rnd(10, 56), i * 0.2f);
        break;
      case EF_MATRIX:  // a = lengte van de staart
        for (int i = 0; i < 56; i++)
          nieuw((i * 37 % 43) * 3, rnd(-12, 0), 0, rnd(42, 80), 1, 0, (uint8_t)rnd(7, 18), 0, rnd(0, 2.6f));
        break;
      case EF_EIGEN: eigenBegin(); break;
      case EF_SPRING:  // drie dezelfde achter elkaar; de eerste meteen
        for (int i = 0; i < 3; i++) nieuw(-10, 0, 0, 0, 1, 0, 0, emoji < EMOJI_AANTAL ? emoji : 0, i * 0.35f);
        break;
      default: break;
    }
  }

  // ---------- bewegen: een keer per beeld. Geeft false als het effect voorbij is.
  virtual bool beweeg(float dt) {
    switch (soort) {
      case EF_VUURWERK: return vuurwerk(dt);
      case EF_CONFETTI:
        for (int i = 0; i < MAXP; i++) {
          P &c = p_[i];
          if (!c.soort || t_ < c.t0) continue;
          float rem = 1 - 2.4f * dt;
          c.vx *= rem;
          c.vy = c.vy * rem + 52 * dt;
          c.x += (c.vx + sinf(t_ * 5 + c.a) * 7) * dt;
          c.y += c.vy * dt;
          if (c.y > 66 && c.vy > 0) c.soort = 0;
        }
        return leeft() && t_ < 9;
      case EF_BALLONNEN: return omhoog(dt, -26);
      case EF_HARTJES: return omhoog(dt, -16);
      case EF_EIGEN: return eigen(dt);
      case EF_SPRING: return t_ < 151 / 48.0f + 0.7f;
      case EF_EMOJI:
      case EF_SNEEUW:
        for (int i = 0; i < MAXP; i++) {
          P &e = p_[i];
          if (!e.soort || t_ < e.t0) continue;
          e.y += e.vy * dt;
          e.vx += 2.2f * dt;
          e.x += sinf(e.vx) * (soort == EF_SNEEUW ? 9 : 3) * dt;
          if (e.y > 66) e.soort = 0;
        }
        return leeft();
      case EF_STERREN:
        for (int i = 0; i < MAXP; i++) {
          P &s = p_[i];
          if (!s.soort || t_ < s.t0) continue;
          if (s.soort == 2) { s.x += s.vx * dt; s.y += s.vy * dt; if (s.x > 160 || s.y > 80) s.soort = 0; }
          else if (t_ - s.t0 > s.vx) s.soort = 0;
        }
        return leeft();
      case EF_GLITTER:
        for (int i = 0; i < MAXP; i++)
          if (p_[i].soort && t_ - p_[i].t0 > p_[i].vx) p_[i].soort = 0;
        return leeft();
      case EF_BUBBELS:
        for (int i = 0; i < MAXP; i++) {
          P &b = p_[i];
          if (!b.soort || t_ < b.t0) continue;
          if (b.soort == 1) {
            b.y += b.vy * dt;
            b.vx += 2.4f * dt;
            if (b.y <= b.b) { b.x += sinf(b.vx) * 3; b.soort = 2; b.t0 = t_; }  // knapt
          } else if (t_ - b.t0 > 0.28f) b.soort = 0;
        }
        return leeft();
      case EF_DISCO: return t_ < 9;
      case EF_REGENBOOG:
        if (t_ > 0.3f && t_ < 3.6f && t_ >= volgende_) {
          volgende_ = t_ + 0.11f;
          float hoek = rnd(3.55f, 5.87f), r = rnd(38, 60);
          nieuw(64 + cosf(hoek) * r, 68 + sinf(hoek) * r, 0.55f, 0, 1, 5);
        }
        for (int i = 0; i < MAXP; i++)
          if (p_[i].soort && t_ - p_[i].t0 > p_[i].vx) p_[i].soort = 0;
        return t_ < 5.4f;
      case EF_OPTOCHT: return t_ < 128 / 34.0f + 3.6f;
      case EF_HELI: return t_ < 5.6f;
      case EF_PIEMEL: return piemel(dt);
      case EF_RAKET: return raket(dt);
      case EF_UFO: return t_ < 7.2f;
      case EF_VISSEN:
        for (int i = 0; i < MAXP; i++) {
          P &v = p_[i];
          if (!v.soort) continue;
          v.x += v.vx * dt;
          v.vy += 4.0f * dt;
          if (v.x < -14) v.soort = 0;
        }
        return leeft();
      case EF_VLINDERS:
        for (int i = 0; i < MAXP; i++) {
          P &v = p_[i];
          if (!v.soort || t_ < v.t0) continue;
          v.y += (v.vy + sinf(v.vx * 2.3f) * 14) * dt;
          v.vx += 2.6f * dt;
          v.x += sinf(v.vx) * 16 * dt;
          if (v.y < -10) v.soort = 0;
        }
        return leeft() && t_ < 10;
      case EF_KRINGEN:
        for (int i = 0; i < MAXP; i++) {
          P &d = p_[i];
          if (!d.soort || t_ < d.t0) continue;
          if (d.soort == 1) {
            d.y += d.vy * dt;
            if (d.y >= d.b) { d.y = d.b; d.soort = 2; d.t0 = t_; }  // raakt het water
          } else if (t_ - d.t0 > 0.9f) d.soort = 0;
        }
        return leeft();
      case EF_MATRIX:
        for (int i = 0; i < MAXP; i++) {
          P &m = p_[i];
          if (!m.soort || t_ < m.t0) continue;
          m.y += m.vy * dt;
          if (m.y - m.a * 1.6f > 64) m.soort = 0;
        }
        return leeft();
      case EF_VUUR: return t_ < 6.0f;
    }
    return false;
  }
  // ---------- eigen effect: een zwerm van een emoji die in een richting over het scherm vliegt, om de vier een grote.
  // x en y zijn het midden van het plaatje, vx en vy de richting met de snelheid erin.
  void eigenBegin() {
    static const int8_t RX[8] = {10, 7, 0, -7, -10, -7, 0, 7}, RY[8] = {0, 7, 10, 7, 0, -7, -10, -7};
    static const uint8_t V[3] = {20, 34, 56};
    float dx = RX[richting & 7] / 10.0f, dy = RY[richting & 7] / 10.0f;
    float v = V[(snelheid < 1 ? 1 : snelheid > 3 ? 3 : snelheid) - 1];
    float ver = fabsf(dx) * 64 + fabsf(dy) * 32 + 8;    // van het midden tot net buiten beeld
    float zij = fabsf(dy) * 64 + fabsf(dx) * 32 - 5;    // halve breedte van de baan, dwars op de richting
    uint8_t e = emoji < EMOJI_AANTAL ? emoji : (uint8_t)(EF_RND() % 32);
    for (int i = 0; i < 16; i++) {
      float d = ((i * 37 + 11) % 101 / 50.0f - 1) * zij;
      nieuw(64 - dx * ver - dy * d, 32 - dy * ver + dx * d, dx * v, dy * v, 1, 0, (uint8_t)(i % 4 == 0), e, i * 6.0f / v);
    }
  }
  bool eigen(float dt) {
    for (int i = 0; i < MAXP; i++) {
      P &e = p_[i];
      if (!e.soort || t_ < e.t0) continue;
      e.x += e.vx * dt;
      e.y += e.vy * dt;
      float lx = fabsf(e.vx), ly = fabsf(e.vy), len = sqrtf(lx * lx + ly * ly);
      if (((e.x - 64) * e.vx + (e.y - 32) * e.vy) / len > (lx * 64 + ly * 32) / len + 9) e.soort = 0;
    }
    return leeft();
  }
  void tekenEigen() {
    for (int i = 0; i < MAXP; i++) {
      P &e = p_[i];
      if (!e.soort || t_ < e.t0) continue;
      const char *const *spr = EMOJI_SPR[e.b];
      int m = e.a ? 2 : 1;
      float deining = sinf(t_ * 5 + i) * 1.5f, len = sqrtf(e.vx * e.vx + e.vy * e.vy);
      plaatje(7 * m, 7 * m, e.x - 3.5f * m - e.vy / len * deining, e.y - 3.5f * m + e.vx / len * deining,
              [spr, m](int c, int r) -> uint32_t { return emojiRgb(spr[r / m][c / m]); });
    }
  }

  // ---------- spring: een emoji van 21 bij 21 die in drie steeds lagere sprongen van links naar rechts stuitert
  void tekenSpring() {
    for (int i = 0; i < 3; i++) {
      P &e = p_[i];
      if (!e.soort || t_ < e.t0) continue;
      float t = t_ - e.t0, x = -21 + t * 48, deel = t / 1.03f;
      if (x > 128) continue;
      int sprong = (int)deel;
      float f = deel - sprong, hoog = sprong == 0 ? 40 : sprong == 1 ? 28 : 18;
      float y = 43 - hoog * 4 * f * (1 - f);
      const char *const *spr = EMOJI_SPR[e.b];
      plaatje(21, 21, x, y, [spr](int c, int r) -> uint32_t { return emojiRgb(spr[r / 3][c / 3]); });
    }
  }

  // ---------- raket: staat te trillen, gaat dan omhoog. soort 1 vuur, 2 rook
  float raketY() const { float u = t_ - 1.3f; return u <= 0 ? 40 : 40 - u * u * 22; }
  bool raket(float dt) {
    float y = raketY();
    if (t_ >= volgende_ && y > -30) {
      volgende_ = t_ + 0.035f;
      nieuw(64 + rnd(-2, 2), y + 21, rnd(-7, 7), rnd(30, 55), 1, 0);
      if (y > 18) nieuw(64 + rnd(-3, 3), 62, (EF_RND() & 1 ? 1 : -1) * rnd(14, 48), rnd(-7, 2), 2, 0);
    }
    for (int i = 0; i < MAXP; i++) {
      P &d = p_[i];
      if (!d.soort) continue;
      d.x += d.vx * dt; d.y += d.vy * dt;
      if (d.soort == 2) d.vx *= 1 - 1.6f * dt;
      if (t_ - d.t0 > (d.soort == 1 ? 0.3f : 1.5f)) d.soort = 0;
    }
    return y > -30 || leeft();
  }
  bool omhoog(float dt, float boven) {
    for (int i = 0; i < MAXP; i++) {
      P &b = p_[i];
      if (!b.soort || t_ < b.t0) continue;
      b.y += b.vy * dt;
      b.vx += 2.0f * dt;
      if (b.y < boven) b.soort = 0;
    }
    return leeft();
  }

  // ---------- vuurwerk: soort 1 raket, 2 vonk, 3 flits. a: 0 gewoon, 1 treurwilg, 2 knetter
  void vonk(float x, float y, float vx, float vy, uint8_t kleur, float leven, uint8_t a) {
    nieuw(x, y, vx, vy, 2, kleur, a, (uint8_t)(leven * 100));
  }
  void ring(float x, float y, int n, float snel, uint8_t kleur, float leven, uint8_t a, float spreid) {
    float draai = rnd(0, 6.28f);
    for (int i = 0; i < n; i++) {
      float hoek = draai + i * (6.2832f / n) + rnd(-0.1f, 0.1f), s = snel * rnd(1 - spreid, 1.05f);
      vonk(x, y, cosf(hoek) * s, sinf(hoek) * s, kleur, leven + rnd(-0.2f, 0.2f), a);
    }
  }
  void barst(float x, float y, uint8_t kleur, uint8_t wat) {
    float sc = H >= 60 ? 1.0f : 0.75f;
    nieuw(x, y, 0, 0, 3, kleur);
    if (wat == 1) { ring(x, y, 24, 38 * sc, kleur, 1.3f, 0, 0.1f); ring(x, y, 14, 18 * sc, (kleur + 3) % 8, 1.2f, 0, 0.3f); }
    else if (wat == 2) ring(x, y, 34, 27 * sc, 1, 2.1f, 1, 0.6f);
    else if (wat == 3) {  // hartje
      for (int i = 0; i < 28; i++) {
        float q = i * (6.2832f / 28), s = sinf(q), hx = s * s * s, hy = (13 * cosf(q) - 5 * cosf(2 * q) - 2 * cosf(3 * q) - cosf(4 * q)) / 16.0f;
        vonk(x, y, hx * 30 * sc, -hy * 30 * sc, i % 2 ? 0 : 7, 1.6f, 0);
      }
    } else if (wat == 4) ring(x, y, 28, 30 * sc, 5, 1.6f, 2, 0.4f);
    else ring(x, y, 40, 34 * sc, kleur, 1.5f, 0, 0.55f);
  }
  bool vuurwerk(float dt) {
    bool nogRaketten = keer_ == 0 || teller_ < 9;
    if (nogRaketten && t_ >= volgende_) {
      volgende_ = t_ + rnd(0.28f, 0.6f);
      teller_++;
      float top = rnd(0.14f, 0.45f) * H, val = 30;
      uint8_t k = 1 + EF_RND() % 7;
      if (k == 5) k = 0;
      nieuw(rnd(14, 114), 65, rnd(-6, 6), -sqrtf(2 * val * (65 - top)), 1, k, (uint8_t)(EF_RND() % 6));
    }
    for (int i = 0; i < MAXP; i++) {
      P &v = p_[i];
      if (!v.soort) continue;
      if (v.soort == 1) {
        v.x += v.vx * dt; v.y += v.vy * dt; v.vy += 30 * dt;
        if (v.vy > -7) { float x = v.x, y = v.y; uint8_t k = v.kleur, w = v.a; v.soort = 0; barst(x, y, k, w); }
      } else if (v.soort == 3) {
        if (t_ - v.t0 > 0.16f) v.soort = 0;
      } else {
        float rem = 1 - (v.a == 1 ? 1.0f : 1.7f) * dt;
        v.vx *= rem;
        v.vy = v.vy * rem + (v.a == 1 ? 13 : 19) * dt;
        v.x += v.vx * dt; v.y += v.vy * dt;
        if (t_ - v.t0 > v.b / 100.0f) v.soort = 0;
      }
    }
    return nogRaketten || leeft();
  }

  // ---------- piemel (alleen via Yents eigen app): vliegt van links in, wordt stijf, spuit wit water en vliegt rechts weg
  bool piemel(float dt) {
    float t = t_;
    if (t > 4.7f && t < 9.5f && t >= volgende_) {
      volgende_ = t + 0.45f;
      float h = -0.5f, tx = 40 + cosf(h) * 24, ty = 40 + sinf(h) * 24;
      for (int k = 0; k < 9; k++) {
        float a = h + rnd(-0.22f, 0.22f), v = 46 * rnd(0.7f, 1.15f);
        nieuw(tx + cosf(h) * 2, ty + sinf(h) * 2, cosf(a) * v, sinf(a) * v, 1, 5);
      }
    }
    for (int i = 0; i < MAXP; i++) {
      P &d = p_[i];
      if (!d.soort) continue;
      d.x += d.vx * dt; d.y += d.vy * dt; d.vy += 48 * dt;
      if (d.y > 66 || d.x > 132 || d.x < -4) d.soort = 0;
    }
    return t < 13.2f;
  }
  void tekenPiemel() {
    float t = t_;
    const uint32_t HUID = 0xEBAA8C, EIND = 0xDC6478, WITJE = 0xFFFFFF;
    float stijf = zacht((t - 3.2f) / 1.5f);
    float bx, by = 40;
    if (t < 3.2f) { bx = -34 + 74 * zacht(t / 3.2f); by = 38 + sinf(t * 5) * 4; }
    else if (t < 9.5f) bx = 40;
    else { float u = t - 9.5f; bx = 40 + u * u * 14 + u * 20; by = 40 - u * 12 - sinf(u * 6) * 3; }
    float L = 18 + 6 * stijf, th0 = -0.5f * stijf;
    float krul = 0.75f * (1 - stijf) + (t < 3.2f ? sinf(t * 9) * 0.15f : 0);
    float wip = (t > 4.7f && t < 9.5f) ? sinf(t * 14) * 0.5f : 0;
    schijf(bx - 2, by + 4, 3.2f, HUID, 255);
    schijf(bx + 3, by + 5, 3.2f, HUID, 255);
    for (float l = 0; l <= L; l += 1.2f) {
      float hoek = th0 + krul * (l / L) * (l / L);
      schijf(bx + cosf(hoek) * l, by + sinf(hoek) * l, l > L - 4.5f ? 3.6f + wip : 3.0f, l > L - 4.5f ? EIND : HUID, 255);
    }
    float l = L * 0.6f, h = th0 + krul * 0.36f, ex = bx + cosf(h) * l, ey = by + sinf(h) * l;
    for (int k = -1; k <= 1; k += 2) {
      float ox = ex - sinf(h) * 1.6f * k, oy = ey + cosf(h) * 1.6f * k;
      schijf(ox, oy, 1.1f, WITJE, 255);
      stip(ox, oy, 0x000000, 255);
    }
    for (int i = 0; i < MAXP; i++)
      if (p_[i].soort) schijf(p_[i].x, p_[i].y, 0.9f, WITJE, 235);
  }

  // ---------- tekenen: per strook, verandert niets aan de toestand
  virtual void teken() {
    switch (soort) {
      case EF_VUURWERK: tekenVuurwerk(); break;
      case EF_CONFETTI:
        for (int i = 0; i < MAXP; i++) {
          P &c = p_[i];
          if (!c.soort || t_ < c.t0) continue;
          float draai = fabsf(cosf(t_ * 7 + c.a));  // fladderen: smal en breed, en donkerder op zijn kant
          int a = 150 + (int)(105 * draai);
          stip(c.x, c.y, EF_KLEUR[c.kleur], 255);
          stip(c.x + draai, c.y, EF_KLEUR[c.kleur], a);
          stip(c.x, c.y + 1, EF_KLEUR[c.kleur], a);
        }
        break;
      case EF_BALLONNEN:
        for (int i = 0; i < MAXP; i++) {
          P &b = p_[i];
          if (!b.soort || t_ < b.t0) continue;
          float x = b.x + sinf(b.vx) * 3, y = b.y, r = b.b ? 6.0f : 4.6f;
          for (int s = 0; s < 12; s++) stip(x + sinf(b.vx * 2 + s * 0.6f) * 1.3f, y + r + 2 + s, 0xAAAAAA, 190);  // touwtje
          schijf(x, y, r, EF_KLEUR[b.kleur], 235);
          schijf(x, y - 1.5f, r - 0.6f, EF_KLEUR[b.kleur], 140);  // iets eivormig
          schijf(x, y + r + 0.6f, 1.0f, EF_KLEUR[b.kleur], 255);  // knoopje
          schijf(x - r * 0.38f, y - r * 0.45f, r * 0.22f, 0xFFFFFF, 230);  // glimlichtje
        }
        break;
      case EF_EMOJI:
        for (int i = 0; i < MAXP; i++) {
          P &e = p_[i];
          if (!e.soort || t_ < e.t0) continue;
          const char *const *spr = EMOJI_SPR[e.b];
          plaatje(7, 7, e.x, e.y, [spr](int c, int r) -> uint32_t { return emojiRgb(spr[r][c]); });
        }
        break;
      case EF_EIGEN: tekenEigen(); break;
      case EF_SPRING: tekenSpring(); break;
      case EF_STERREN:
      case EF_GLITTER:
        for (int i = 0; i < MAXP; i++) {
          P &s = p_[i];
          if (!s.soort || t_ < s.t0) continue;
          uint32_t k = EF_KLEUR[s.kleur];
          if (s.soort == 2) {  // vallende ster met staart
            float len = sqrtf(s.vx * s.vx + s.vy * s.vy);
            for (int n = 0; n < 18; n++) stip(s.x - s.vx / len * n * 1.2f, s.y - s.vy / len * n * 1.2f, k, 255 - n * 13, true);
            schijf(s.x, s.y, 1.3f, 0xFFFFFF, 255);
            continue;
          }
          float f = (t_ - s.t0) / s.vx;  // twinkeling: op en weer weg
          int a = (int)(255 * sinf(3.1416f * (f < 0 ? 0 : f > 1 ? 1 : f)));
          int x = (int)s.x, y = (int)s.y, arm = s.a ? 3 : 2;
          licht(x, y, 0xFFFFFF, a);
          for (int n = 1; n <= arm; n++) {
            int av = a * (arm + 1 - n) / (arm + 1);
            licht(x - n, y, k, av); licht(x + n, y, k, av); licht(x, y - n, k, av); licht(x, y + n, k, av);
          }
        }
        break;
      case EF_DISCO: disco(); break;
      case EF_BUBBELS:
        for (int i = 0; i < MAXP; i++) {
          P &b = p_[i];
          if (!b.soort || t_ < b.t0) continue;
          float r = b.a, x = b.x + (b.soort == 1 ? sinf(b.vx) * 3 : 0), y = b.y;
          if (b.soort == 2) {  // spatjes
            float f = (t_ - b.t0) / 0.28f;
            for (int n = 0; n < 8; n++) stip(x + cosf(n * 0.785f) * r * (1 + f), y + sinf(n * 0.785f) * r * (1 + f), EF_KLEUR[b.kleur], (int)(255 * (1 - f)));
            continue;
          }
          int stappen = (int)(r * 7);
          for (int n = 0; n < stappen; n++) stip(x + cosf(n * 6.2832f / stappen) * r, y + sinf(n * 6.2832f / stappen) * r, EF_KLEUR[b.kleur], 200);
          schijf(x, y, r, EF_KLEUR[b.kleur], 35);
          stip(x - r * 0.45f, y - r * 0.45f, 0xFFFFFF, 255);
        }
        break;
      case EF_SNEEUW:
        for (int i = 0; i < MAXP; i++) {
          P &f = p_[i];
          if (!f.soort || t_ < f.t0) continue;
          if (f.a == 2) schijf(f.x, f.y, 1.4f, 0xFFFFFF, 255);
          else stip(f.x, f.y, 0xFFFFFF, f.a ? 140 : 255);
        }
        break;
      case EF_HARTJES:
        for (int i = 0; i < MAXP; i++) {
          P &h = p_[i];
          if (!h.soort || t_ < h.t0) continue;
          static const char *const KLEIN[6] = {".##.##.", "#######", "#######", ".#####.", "..###..", "...#..."};
          static const char *const GROOT[9] = {".###...###.", "#####.#####", "###########", "###########", ".#########.", "..#######..",
                                               "...#####...", "....###....", ".....#....."};
          const char *const *spr = h.a ? GROOT : KLEIN;
          uint32_t k = EF_KLEUR[h.kleur];
          int a = h.y > 8 ? 255 : (int)(255 * (h.y + 14) / 22);
          plaatje(h.a ? 11 : 7, h.a ? 9 : 6, h.x + sinf(h.vx) * 4, h.y,
                  [spr, k](int c, int r) -> uint32_t { return spr[r][c] != '#' ? 0xFF000000u : (r == 1 && c == 1) ? 0xFFDCE6 : k; }, a);
        }
        break;
      case EF_REGENBOOG: regenboog(); break;
      case EF_OPTOCHT:
        for (int n = 0; n < 3; n++) voertuig(n, -36 + (t_ - n * 1.8f) * 34, 45);
        break;
      case EF_HELI: heli(); break;
      case EF_PIEMEL: tekenPiemel(); break;
      case EF_RAKET: tekenRaket(); break;
      case EF_UFO: ufo(); break;
      case EF_VISSEN:
        for (int i = 0; i < MAXP; i++) {
          P &v = p_[i];
          if (!v.soort) continue;
          static const char *const VIS[5] = {"..###...#", ".#####.##", "#o#######", ".#####.##", "..###...#"};
          uint32_t k = EF_KLEUR[v.kleur];
          float y = v.y + sinf(v.vy) * 2.5f;
          plaatje(9, 5, v.x, y, [k](int c, int r) -> uint32_t { return VIS[r][c] == '#' ? k : VIS[r][c] == 'o' ? 0x101020u : 0xFF000000u; });
          if (v.a) stip(v.x - 2, y - fmodf(t_ * 14 + i, 9), 0x96D2FF, 220);  // belletje
        }
        break;
      case EF_VLINDERS:
        for (int i = 0; i < MAXP; i++) {
          P &v = p_[i];
          if (!v.soort || t_ < v.t0) continue;
          static const char *const OPEN[6] = {"##...##", "#o#.#o#", "###k###", ".##k##.", "#o#k#o#", ".#.k.#."};
          static const char *const DICHT[6] = {"..#.#..", "..#.#..", "..#k#..", "..#k#..", "..#k#..", "...k..."};
          const char *const *spr = ((int)(t_ * 9 + v.a) & 1) ? OPEN : DICHT;
          uint32_t k = EF_KLEUR[v.kleur];
          plaatje(7, 6, v.x + sinf(v.vx) * 3, v.y,
                  [spr, k](int c, int r) -> uint32_t { return spr[r][c] == '#' ? k : spr[r][c] == 'o' ? 0xFFFFFFu : spr[r][c] == 'k' ? 0x5A463Cu : 0xFF000000u; });
        }
        break;
      case EF_KRINGEN:
        for (int i = 0; i < MAXP; i++) {
          P &d = p_[i];
          if (!d.soort || t_ < d.t0) continue;
          uint32_t k = EF_KLEUR[d.kleur];
          if (d.soort == 1) {
            for (int n = 0; n < 5; n++) stip(d.x, d.y - n, k, 255 - n * 48, true);
            continue;
          }
          float f = (t_ - d.t0) / 0.9f;
          for (int ring = 0; ring < 2; ring++) {
            float r = f * 15 - ring * 5;
            if (r <= 0) continue;
            int stappen = 8 + (int)(r * 6), a = (int)((ring ? 150 : 240) * (1 - f));
            for (int n = 0; n < stappen; n++) stip(d.x + cosf(n * 6.2832f / stappen) * r, d.y + sinf(n * 6.2832f / stappen) * r * 0.55f, k, a, true);
          }
        }
        break;
      case EF_MATRIX:
        for (int i = 0; i < MAXP; i++) {
          P &m = p_[i];
          if (!m.soort || t_ < m.t0) continue;
          for (int n = 0; n < m.a; n++) {
            float y = m.y - n * 1.6f;
            int a = n == 0 ? 255 : 230 - n * 220 / m.a;
            uint32_t k = n == 0 ? 0xC8FFC8 : (((int)(y) * 7 + i + (int)(t_ * 12)) % 5 == 0 ? 0x006E28 : 0x00DC46);
            stip(m.x, y, k, a);
            stip(m.x + 1, y, k, a * 2 / 3);
          }
        }
        break;
      case EF_VUUR: vuurzee(); break;
    }
  }

  void tekenRaket() {
    for (int i = 0; i < MAXP; i++) {
      P &d = p_[i];
      if (!d.soort) continue;
      float oud = t_ - d.t0;
      if (d.soort == 2) schijf(d.x, d.y, 1.5f + oud * 3.0f, 0x9696A0, (int)(150 * (1 - oud / 1.5f)));
      else schijf(d.x, d.y, 2.2f - oud * 4, oud < 0.08f ? 0xFFFFC8 : oud < 0.17f ? 0xFFBE00 : 0xFF4600, 255, true);
    }
    static const char *const RAKET[20] = {
        "......r......", ".....rrr.....", "....rrrrr....", "....rrrrr....", "...wwwwwww...", "...wwwwwwg...", "...wwbbbwg...", "...wbbhbbg...",
        "...wbbbbbg...", "...wwbbbwg...", "...wwwwwwg...", "...wwwwwwg...", "...wwwwwwg...", "..rwwwwwwgr..", ".rrwwwwwwgrr.", "rrrwwwwwwgrrr",
        "rrr.wwwwg.rrr", "rr...ggg...rr", "r....ddd....r", "............."};
    float x = 58 + (t_ < 1.3f ? sinf(t_ * 55) * 0.6f * (t_ / 1.3f) : 0);
    plaatje(13, 20, x, raketY(), [](int c, int r) -> uint32_t {
      switch (RAKET[r][c]) {
        case 'r': return 0xE62828u;
        case 'w': return 0xF0F0F0u;
        case 'g': return 0xA0A0AAu;
        case 'b': return 0x3278DCu;
        case 'h': return 0xC8E6FFu;
        case 'd': return 0x50505Au;
        default: return 0xFF000000u;
      }
    });
  }

  // ---------- ufo: komt aanvliegen, straalt een koe omhoog en schiet weg
  void ufo() {
    float x = -24 + 88 * zacht(t_ / 1.6f), y = 4 + sinf(t_ * 3) * 1.5f;
    if (t_ > 5.6f) {
      float u = t_ - 5.6f;
      x = 64 + u * u * 70;
      y -= u * 12;
    }
    float straal = zacht((t_ - 1.6f) / 0.4f) - zacht((t_ - 5.0f) / 0.4f);
    if (straal > 0)
      for (int r = by_; r < by_ + BAND; r++) {
        float dy = r - (y + 9);
        if (dy < 0) continue;
        float half = 5 + dy * 0.22f;
        int golf = (int)(r - t_ * 26) % 7;
        for (int c = (int)(x - half); c <= (int)(x + half); c++) {
          float rand_ = 1 - fabsf(c - x) / (half + 0.5f);
          if (rand_ > 0) licht(c, r, 0x8CFFB4, (int)(straal * (golf == 0 || golf == -6 ? 140 : 70) * (0.4f + rand_)));
        }
      }
    if (t_ > 1.9f && t_ < 5.0f) {  // de koe zweeft omhoog en draait een beetje
      static const char *const KOE[8] = {"ww.........", "rwwwwwwwww.", "wwwkkwwwkwk", "wwwkkkwwwww", ".wwwkwwkkw.", ".wwwwwwkww.", ".k.k...k.k.", ".k.k...k.k."};
      float f = zacht((t_ - 1.9f) / 2.9f), ky = 56 - f * 46, kx = x - 5.5f + sinf(t_ * 4) * 1.5f;
      plaatje(11, 8, kx, ky, [](int c, int r) -> uint32_t {
        return KOE[r][c] == 'w' ? 0xF0F0F0u : KOE[r][c] == 'k' ? 0x3C3C46u : KOE[r][c] == 'r' ? 0xFF8CA0u : 0xFF000000u;
      }, t_ > 4.6f ? (int)(255 * (5.0f - t_) / 0.4f) : 255);
    }
    static const char *const UFO[9] = {"........ccccc........", ".......chhcccc.......", "......chcccccccc.....", "...ggggggggggggggg...", ".gggggggggggggggggggg",
                                       "dd1dddd2dddd1dddd2ddd", ".ddddddddddddddddddd.", "....ddddddddddddd....", "........ddddd........"};
    int knip = (int)(t_ * 6) & 1;
    plaatje(21, 9, x - 10, y, [knip](int c, int r) -> uint32_t {
      switch (UFO[r][c]) {
        case 'c': return 0x50C8F0u;
        case 'h': return 0xE6FAFFu;
        case 'g': return 0xBEBEC8u;
        case 'd': return 0x6E6E82u;
        case '1': return knip ? 0xFFDC00u : 0xFF3C3Cu;
        case '2': return knip ? 0xFF3C3Cu : 0xFFDC00u;
        default: return 0xFF000000u;
      }
    });
  }

  // ---------- vuur: vlammen laaien op over de onderste helft en zakken weer weg
  void vuurzee() {
    float sterk = zacht(t_ / 1.3f) - zacht((t_ - 4.4f) / 1.6f);
    if (sterk <= 0 || by_ + BAND < 16) return;
    for (int x = 0; x < 128; x++) {
      float h = 20 + 9 * sinf(x * 0.21f + t_ * 5.1f) + 7 * sinf(x * 0.47f - t_ * 7.3f) + 5 * sinf(x * 0.11f + t_ * 2.2f) + 3 * sinf(x * 1.3f + t_ * 13);
      h *= sterk;
      if (h < 1) continue;
      for (int y = by_; y < by_ + BAND; y++) {
        float d = 63 - y;
        if (d > h) continue;
        float f = d / h;  // 0 onderin, 1 in de punt
        int g = f < 0.25f ? 200 : f < 0.8f ? (int)(200 - (f - 0.25f) * 300) : 30;
        punt(x, y, 0xFF0000u | (uint32_t)g << 8 | (f < 0.12f ? 80 : 0), (int)(235 * (1 - f * f * 0.75f)));
      }
    }
  }

  void tekenVuurwerk() {
    for (int i = 0; i < MAXP; i++) {
      P &v = p_[i];
      if (!v.soort) continue;
      uint32_t k = EF_KLEUR[v.kleur];
      if (v.soort == 1) {
        for (int n = 0; n < 8; n++) stip(v.x - v.vx * n * 0.02f + (n > 2 ? sinf(n + t_ * 40) * 0.4f : 0), v.y - v.vy * n * 0.02f, 0xFFB450, 230 - n * 28, true);
        stip(v.x, v.y, 0xFFFFFF, 255);
      } else if (v.soort == 3) {
        float f = 1 - (t_ - v.t0) / 0.16f;
        schijf(v.x, v.y, 5.0f - 2 * f, k, (int)(200 * f), true);
        schijf(v.x, v.y, 2.0f, 0xFFFFFF, (int)(255 * f), true);
      } else {
        float f = 1 - (t_ - v.t0) / (v.b / 100.0f);
        if (f <= 0) continue;
        int a = f > 0.6f ? 255 : (int)(255 * f / 0.6f);
        if (v.a == 2 && f < 0.5f && ((i + (int)(t_ * 24)) & 1)) continue;  // knetter
        uint32_t c = v.a == 2 && f < 0.5f ? 0xFFFFFF : (f > 0.85f ? 0xFFFFFF : k);
        stip(v.x, v.y, c, a, true);
        stip(v.x - v.vx * 0.035f, v.y - v.vy * 0.035f, k, a * 6 / 10, true);  // staart
        stip(v.x - v.vx * 0.075f, v.y - v.vy * 0.075f, k, a * 3 / 10, true);
      }
    }
  }

  // ---------- disco: een spiegelbol zakt van boven, drie spots draaien over het beeld en gekleurde vlekjes lopen rond
  void disco() {
    float zak = zacht(t_ / 0.9f) - zacht((t_ - 8.0f) / 0.9f);
    float cy = -10 + 19 * zak;
    static const uint32_t SPOT[3] = {0xFF2878, 0x28C8FF, 0xFFC800};
    for (int n = 0; n < 3; n++) {
      float richting = 1.5708f + sinf(t_ * (0.9f + n * 0.35f) + n * 2.1f) * 1.15f;
      float sr = sinf(richting), cr = cosf(richting);
      for (int y = by_; y < by_ + BAND; y++) {
        float dy = y - cy;
        if (dy <= 6) continue;
        float mid = 64 + dy * cr / (sr > 0.2f ? sr : 0.2f), half = 1.5f + dy * 0.13f;
        for (int x = (int)(mid - half); x <= (int)(mid + half); x++) {
          float rand_ = 1 - fabsf(x - mid) / (half + 0.5f);
          if (rand_ > 0) licht(x, y, SPOT[n], (int)(105 * zak * rand_));
        }
      }
    }
    for (int n = 0; n < 16; n++) {  // lichtvlekjes van de bol
      float x = fmodf(n * 37 + t_ * (18 + (n % 3) * 9), 140) - 6, y = 6 + (n * 23 % 52) + sinf(t_ * 2 + n) * 3;
      schijf(x, y, 1.3f, EF_KLEUR[n % 8], (int)(210 * zak), true);
    }
    if (cy + 9 < by_ || cy - 9 > by_ + BAND) return;
    for (int y = (int)floorf(cy) - 30; y < (int)cy - 7; y++) punt(64, y, 0x888888, 255);  // draad
    schijf(64, cy, 7.5f, 0x505A6E, 255);
    for (int r = -6; r <= 6; r += 2)
      for (int c = -6; c <= 6; c += 2) {
        if (c * c + r * r > 42) continue;
        float v = sinf(c * 0.9f + r * 1.7f + t_ * 7 + c * r * 0.31f);
        if (v > 0.1f) punt(64 + c, (int)cy + r, v > 0.85f ? 0xFFFFFF : 0xB4BED2, (int)(120 + 135 * v));
      }
  }

  // ---------- regenboog: een boog die zich van links naar rechts tekent, even blijft en oplost
  void regenboog() {
    static const uint32_t BAAN[6] = {0xFF2020, 0xFF8200, 0xFFDC00, 0x28DC32, 0x2878FF, 0x963CFF};
    float tot = 3.1416f + 3.1416f * zacht(t_ / 1.7f);  // van pi (links) naar 2 pi (rechts)
    float weg = zacht((t_ - 3.9f) / 1.4f);
    for (int y = by_; y < by_ + BAND; y++)
      for (int x = 0; x < 128; x++) {
        float dx = x - 64, dy = y - 68, d2 = dx * dx + dy * dy;
        if (d2 < 40 * 40 || d2 > 59 * 59 || dy > 0) continue;
        float d = sqrtf(d2), hoek = atan2f(dy, dx) + 6.2832f;
        if (hoek > tot) continue;
        int baan = (int)((58.0f - d) / 3);
        float rand_ = d > 58 ? 59 - d : d < 40.9f ? d - 40 : 1;
        if (baan < 0) baan = 0;
        if (baan > 5) baan = 5;
        float kop = tot < 6.27f && tot - hoek < 0.12f ? 1 : 0;
        punt(x, y, kop ? 0xFFFFFF : BAAN[baan], (int)(165 * rand_ * (1 - weg)));
      }
    for (int i = 0; i < MAXP; i++) {
      P &s = p_[i];
      if (!s.soort) continue;
      int a = (int)(255 * sinf(3.1416f * (t_ - s.t0) / s.vx));
      int x = (int)s.x, y = (int)s.y;
      licht(x, y, 0xFFFFFF, a);
      licht(x - 1, y, 0xFFFFFF, a / 3); licht(x + 1, y, 0xFFFFFF, a / 3); licht(x, y - 1, 0xFFFFFF, a / 3); licht(x, y + 1, 0xFFFFFF, a / 3);
    }
  }

  // ---------- optocht en helikopter
  void voertuig(int wat, float x, float y) {
    int w, h;
    efVoertuigMaat(wat, &w, &h);
    if (x > 128 || x < -w - 1) return;
    uint32_t ms = ms_;
    plaatje(w, h, x, y, [wat, ms](int c, int r) -> uint32_t {
      uint32_t k;
      return efVoertuig(wat, c, r, ms, &k) ? k : 0xFF000000u;
    });
  }
  void heli() {
    float x = -40 + t_ * 34, y = 8 + sinf(t_ * 2.3f) * 3;
    float hx = x + 25, hy = y + 15, zwaai = sinf(t_ * 1.8f) * 0.55f;  // zoeklicht
    for (int r = by_; r < by_ + BAND; r++) {
      float dy = r - hy;
      if (dy <= 0) continue;
      float mid = hx + dy * zwaai, half = 1 + dy * 0.22f;
      for (int c = (int)(mid - half); c <= (int)(mid + half); c++) {
        float rand_ = 1 - fabsf(c - mid) / (half + 0.5f);
        if (rand_ > 0) licht(c, r, 0xFFF5C8, (int)(120 * rand_));
      }
    }
    voertuig(3, x, y);
  }
};
