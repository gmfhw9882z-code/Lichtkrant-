// Effecten.h - feesteffecten op het hele scherm (versie 5.46, 17 dec): vuurwerk, confetti, ballonnen, emoji-regen,
// sterrenhemel, disco, bubbels en sneeuw. Elk effect tekent in een beeldje van 128 x H punten (kleurnummer per punt)
// en stuurt alleen de punten die veranderen naar het scherm (geen geflikker). Zwarte achtergrond.
// Het vuurwerk van 1 januari en de feestshow gebruiken dezelfde code (met H = 34, de tekst staat eronder).
#pragma once
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "Emoji.h"

#ifndef EF_RND
#define EF_RND() esp_random()
#endif

enum { EF_VUURWERK, EF_CONFETTI, EF_BALLONNEN, EF_EMOJI, EF_STERREN, EF_DISCO, EF_BUBBELS, EF_SNEEUW, EF_PIEMEL, EF_AANTAL };
#define EF_PAPA_AANTAL EF_PIEMEL  // papa's pagina mag alleen de effecten t/m sneeuw starten
static const char *const EF_NAAM[EF_AANTAL] = {"vuurwerk", "confetti", "ballonnen", "emoji-regen", "sterrenhemel", "disco", "bubbels", "sneeuw", "piemel"};

// Kleuren: nummer 0-7, elk in 4 helderheden (0 = bijna uit, 3 = vol). Paletnummer = 1 + kleur * 4 + helderheid.
static const uint8_t EF_RGB[8][3] = {{255, 40, 40}, {255, 190, 0}, {50, 220, 80}, {70, 130, 255}, {200, 70, 255}, {255, 255, 255}, {255, 120, 0}, {255, 90, 180}};
static const float EF_HELDER[4] = {0.12f, 0.30f, 0.62f, 1.0f};
#define EF_PAL(k, l) ((uint8_t)(1 + (k) * 4 + (l)))
#define EF_EMOJI_PAL 40  // emoji-kleuren staan vanaf hier in het palet

class Effect {
 public:
  static const int MAXP = 150;
  struct P { float x, y, vx, vy; int16_t leven, duur; uint8_t kleur, soort, a, b; };
  uint8_t soort = 0, emoji = 255;
  int H = 64;

  bool actief() const { return nu_ != nullptr; }
  bool begin(uint8_t s, int hoogte, uint8_t emo) {
    eind();
    soort = s; H = hoogte; emoji = emo;
    nu_ = (uint8_t *)calloc(128 * H, 1);
    vorig_ = (uint8_t *)calloc(128 * H, 1);
    p = (P *)calloc(MAXP, sizeof(P));
    if (!nu_ || !vorig_ || !p) { eind(); return false; }
    klaar = false;
    return true;
  }
  void eind() {
    free(nu_); free(vorig_); free(p);
    nu_ = vorig_ = nullptr; p = nullptr; klaar = false;
  }

  // Elke ronde van loop(). opnieuw = het scherm is net zwart gemaakt (en de rest eromheen staat erop).
  template <class G>
  void stap(G *g, uint32_t ms, bool opnieuw) {
    if (!nu_) return;
    if (!palKlaar) {
      pal565[0] = 0;
      for (int k = 0; k < 8; k++)
        for (int l = 0; l < 4; l++)
          pal565[EF_PAL(k, l)] = g->color565((uint8_t)(EF_RGB[k][0] * EF_HELDER[l]), (uint8_t)(EF_RGB[k][1] * EF_HELDER[l]), (uint8_t)(EF_RGB[k][2] * EF_HELDER[l]));
      for (int i = 0; i < 13; i++) pal565[EF_EMOJI_PAL + i] = g->color565(EMOJI_RGB[i][0], EMOJI_RGB[i][1], EMOJI_RGB[i][2]);
      palKlaar = true;
    }
    if (opnieuw) memset(vorig_, 0, 128 * H);
    if (!klaar) { begin_(ms); klaar = true; laatste = ms; }
    float dt = (ms - laatste) / 1000.0f;
    if (dt > 0.1f) dt = 0.1f;
    if (dt < 0) dt = 0;
    laatste = ms;
    memset(nu_, 0, 128 * H);
    switch (soort) {
      case EF_VUURWERK: vuurwerk(ms, dt); break;
      case EF_CONFETTI: confetti(dt); break;
      case EF_BALLONNEN: ballonnen(dt); break;
      case EF_EMOJI: emojiRegen(dt); break;
      case EF_STERREN: sterren(ms, dt); break;
      case EF_DISCO: disco(ms); break;
      case EF_BUBBELS: bubbels(dt); break;
      case EF_SNEEUW: sneeuw(dt); break;
      case EF_PIEMEL: piemel(ms, dt); break;
    }
    int n = 128 * H;
    for (int i = 0; i < n; i++)
      if (nu_[i] != vorig_[i]) g->drawPixel(i & 127, i >> 7, pal565[nu_[i]]);
    uint8_t *t = vorig_; vorig_ = nu_; nu_ = t;
  }

 private:
  uint8_t *nu_ = nullptr, *vorig_ = nullptr;
  P *p = nullptr;
  uint16_t pal565[64];
  bool palKlaar = false, klaar = false;
  uint32_t laatste = 0, volgende = 0;

  static float rnd(float a, float b) { return a + (EF_RND() % 1000) / 1000.0f * (b - a); }
  void px(int x, int y, uint8_t c) { if (x >= 0 && x < 128 && y >= 0 && y < H) nu_[y * 128 + x] = c; }
  void blok(int x, int y, int w, int h, uint8_t c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) px(x + i, y + j, c); }
  P *vrij() { for (int i = 0; i < MAXP; i++) if (!p[i].soort) return &p[i]; return nullptr; }
  uint8_t mixEmoji() { return (uint8_t)(EF_RND() % 32); }  // zonder de laatste drie (grappen), die kiest Yent zelf

  void begin_(uint32_t ms) {
    memset(p, 0, MAXP * sizeof(P));
    volgende = ms + 200;
    switch (soort) {
      case EF_CONFETTI:
        for (int i = 0; i < 80; i++) p[i] = {rnd(0, 128), rnd(-4, (float)H), rnd(0, 6.28f), rnd(15, 28), 0, 0, (uint8_t)(EF_RND() % 8), 1, 0, 0};
        break;
      case EF_BALLONNEN:
        for (int i = 0; i < 8; i++) p[i] = {8.0f + i * 15 + rnd(-3, 3), (float)H + rnd(0, (float)H + 20), rnd(0, 6.28f), -rnd(9, 17), 0, 0, (uint8_t)((i * 3) % 8), 1, 0, 0};
        break;
      case EF_EMOJI:
        for (int i = 0; i < 9; i++) p[i] = {i * 14.0f + rnd(0, 6), -rnd(0, (float)H + 7), 0, rnd(10, 22), 0, 0, 0, 1, 0, emoji < EMOJI_AANTAL ? emoji : mixEmoji()};
        break;
      case EF_STERREN:
        for (int i = 0; i < 70; i++) p[i] = {rnd(0, 127), rnd(0, (float)H - 1), rnd(0, 6.28f), rnd(0.8f, 2.6f), 0, 0, (uint8_t)(EF_RND() % 5 < 3 ? 5 : (EF_RND() % 2 ? 1 : 3)), 1, (uint8_t)(i < 10), 0};
        break;
      case EF_BUBBELS:
        for (int i = 0; i < 12; i++) p[i] = {rnd(6, 122), (float)H + rnd(0, (float)H), rnd(0, 6.28f), -rnd(8, 18), 0, 0, (uint8_t)(i % 3 ? 3 : 5), 1, (uint8_t)(2 + EF_RND() % 4), 0};
        break;
      case EF_SNEEUW:
        for (int i = 0; i < 110; i++) p[i] = {rnd(0, 128), rnd(0, (float)H), rnd(0, 6.28f), rnd(8, 20), 0, 0, 5, 1, (uint8_t)(i < 9 ? 2 : (i % 3 ? 0 : 1)), 0};
        break;
      case EF_DISCO:
        for (int i = 0; i < 32; i++) p[i].kleur = 0;
        break;
      case EF_PIEMEL: volgende = 0; spuitVolgende = 0; break;
    }
  }

  // ---------- vuurwerk
  // soorten: 1 raket, 2 vonk, 3 flits, 4 staartvonk. p.a bij vonk: 0 gewoon, 1 treurwilg (valt lang), 2 knetter (flikkert wit)
  void vonk(float x, float y, float vx, float vy, uint8_t kleur, int leven, uint8_t a) {
    P *q = vrij();
    if (q) *q = {x, y, vx, vy, (int16_t)leven, (int16_t)leven, kleur, 2, a, 0};
  }
  void ring(float x, float y, int n, float snel, uint8_t kleur, int leven, uint8_t a, float jitter = 0.15f, float spreid = 0.1f) {
    for (int i = 0; i < n; i++) {
      float hoek = i * (6.2832f / n) + rnd(-jitter, jitter), s = snel * rnd(1 - spreid, 1 + spreid * 0.3f);
      vonk(x, y, cosf(hoek) * s, sinf(hoek) * s, kleur, leven + (int)rnd(-150, 150), a);
    }
  }
  void barst(float x, float y, uint8_t kleur, uint8_t soortBarst) {
    float sc = H >= 60 ? 1.0f : 0.7f;
    P *f = vrij();
    if (f) *f = {x, y, 0, 0, 130, 130, 5, 3, 0, 0};
    switch (soortBarst) {
      case 0: ring(x, y, 46, 30 * sc, kleur, 1500, 0, 0.15f, 0.6f); break;
      case 1: ring(x, y, 28, 34 * sc, kleur, 1500, 0); ring(x, y, 18, 16 * sc, (kleur + 3) % 8, 1300, 0, 0.3f); break;
      case 2:  // treurwilg: goud, valt lang
        for (int i = 0; i < 40; i++) {
          float hoek = rnd(0, 6.2832f), s = rnd(8, 26) * sc;
          vonk(x, y, cosf(hoek) * s, sinf(hoek) * s, 1, (int)rnd(2000, 2800), 1);
        }
        break;
      case 3:  // hartje
        for (int i = 0; i < 30; i++) {
          float t = i * (6.2832f / 30), s = sinf(t);
          float hx = s * s * s, hy = (13 * cosf(t) - 5 * cosf(2 * t) - 2 * cosf(3 * t) - cosf(4 * t)) / 16.0f;
          vonk(x, y, hx * 26 * sc, -hy * 26 * sc, (EF_RND() % 2) ? 0 : 7, 1700, 0);
        }
        break;
      default: ring(x, y, 30, 26 * sc, 5, 1700, 2, 0.3f); break;  // knetter: wit en flikkerend
    }
  }
  void vuurwerk(uint32_t ms, float dt) {
    float sc = H >= 60 ? 1.0f : 0.7f;
    if ((int32_t)(ms - volgende) >= 0) {
      volgende = ms + (H >= 60 ? 380 + EF_RND() % 450 : 550 + EF_RND() % 500);
      int nieuw = (EF_RND() % 4 == 0) ? 2 : 1;
      for (int k = 0; k < nieuw; k++) {
        P *r = vrij();
        if (!r) break;
        float top = rnd(0.12f, 0.5f) * H, g = 22;
        *r = {rnd(16, 112), (float)H, rnd(-4, 4), -sqrtf(2 * g * (H - top)), 1, 1, (uint8_t)(1 + EF_RND() % 7), 1, (uint8_t)(EF_RND() % 5), 0};
        if (r->kleur == 5) r->kleur = 3;
      }
    }
    for (int i = 0; i < MAXP; i++) {
      P &v = p[i];
      if (!v.soort) continue;
      if (v.soort == 1) {  // raket
        v.x += v.vx * dt; v.y += v.vy * dt; v.vy += 22 * dt;
        P *s = vrij();
        if (s) *s = {v.x, v.y + 1, 0, 3, 350, 350, 1, 4, 0, 0};
        if (v.vy > -4) { barst(v.x, v.y, v.kleur, v.a); v.soort = 0; continue; }
        px((int)v.x, (int)v.y, EF_PAL(5, 3));
        px((int)v.x, (int)v.y + 1, EF_PAL(1, 2));
      } else if (v.soort == 3) {  // flits bij het uiteenspatten
        v.leven -= (int16_t)(dt * 1000);
        if (v.leven <= 0) { v.soort = 0; continue; }
        int r = v.leven > 70 ? 3 : 2;
        for (int dy = -r; dy <= r; dy++) for (int dx = -r; dx <= r; dx++) if (dx * dx + dy * dy <= r * r) px((int)v.x + dx, (int)v.y + dy, EF_PAL(5, 3));
      } else {  // vonk of staartvonk
        v.leven -= (int16_t)(dt * 1000);
        if (v.leven <= 0) { v.soort = 0; continue; }
        if (v.soort == 2) {
          v.x += v.vx * dt; v.y += v.vy * dt;
          float drag = 1 - (v.a == 1 ? 0.7f : 1.2f) * dt;
          v.vx *= drag; v.vy = v.vy * drag + (v.a == 1 ? 8 : 15) * dt;
        } else { v.y += v.vy * dt; }
        float f = (float)v.leven / v.duur;
        int l = f > 0.55f ? 3 : f > 0.3f ? 2 : f > 0.12f ? 1 : 0;
        if (v.soort == 4) l = f > 0.5f ? 2 : f > 0.25f ? 1 : 0;
        uint8_t c = EF_PAL(v.kleur, l);
        if (v.a == 2 && f < 0.4f) { if (EF_RND() % 2) continue; c = EF_PAL(5, 3); }  // knetter
        int x = (int)v.x, y = (int)v.y;
        if (v.soort == 2 && v.duur - v.leven < 420) blok(x, y, 2, 2, c); else px(x, y, c);
      }
    }
    (void)sc;
  }

  // ---------- confetti
  void confetti(float dt) {
    for (int i = 0; i < 80; i++) {
      P &c = p[i];
      c.y += c.vy * dt; c.vx += 4.5f * dt; c.x += sinf(c.vx) * 9 * dt;
      if (c.y > H) { c.y = -3; c.x = rnd(0, 128); c.kleur = EF_RND() % 8; }
      int w = 1 + (int)(fabsf(cosf(c.vx * 1.7f)) * 2.2f);  // fladderen: smal en breed
      blok((int)c.x, (int)c.y, w, 2, EF_PAL(c.kleur, 3));
    }
  }

  // ---------- ballonnen
  void ballon(int cx, int top, uint8_t k, float fase) {
    static const int8_t HW[11] = {2, 3, 4, 4, 4, 4, 4, 3, 3, 2, 1};
    for (int r = 0; r < 11; r++)
      for (int d = -HW[r]; d <= HW[r]; d++) px(cx + d, top + r, EF_PAL(k, d >= HW[r] - 1 && d > 0 ? 2 : 3));
    px(cx - 2, top + 2, EF_PAL(5, 3)); px(cx - 2, top + 3, EF_PAL(5, 3)); px(cx - 1, top + 2, EF_PAL(5, 2));
    px(cx - 1, top + 11, EF_PAL(k, 2)); px(cx, top + 11, EF_PAL(k, 2)); px(cx + 1, top + 11, EF_PAL(k, 2));
    for (int r = 12; r < 22; r++) px(cx + (int)lroundf(sinf(fase * 1.3f + r * 0.7f) * 1.5f), top + r, EF_PAL(5, 1));
  }
  void ballonnen(float dt) {
    for (int i = 0; i < 8; i++) {
      P &b = p[i];
      b.y += b.vy * dt; b.vx += 1.6f * dt;
      if (b.y < -24) { b.y = H + rnd(2, 24); b.x = rnd(10, 118); b.kleur = EF_RND() % 8; b.vy = -rnd(9, 17); }
      ballon((int)(b.x + sinf(b.vx) * 5), (int)b.y, b.kleur, b.vx);
    }
  }

  // ---------- emoji-regen
  void emojiRegen(float dt) {
    for (int i = 0; i < 9; i++) {
      P &e = p[i];
      e.y += e.vy * dt;
      if (e.y > H) { e.y = -7 - rnd(0, 24); e.x = rnd(0, 121); e.vy = rnd(10, 22); e.b = emoji < EMOJI_AANTAL ? emoji : mixEmoji(); }
      const char *const *spr = EMOJI_SPR[e.b];
      for (int r = 0; r < 7; r++)
        for (int c = 0; c < 7; c++) {
          const char *pos = strchr(EMOJI_LETTERS, spr[r][c]);
          if (spr[r][c] != '.' && pos) px((int)e.x + c, (int)e.y + r, (uint8_t)(EF_EMOJI_PAL + (pos - EMOJI_LETTERS)));
        }
    }
  }

  // ---------- sterrenhemel
  void sterren(uint32_t ms, float dt) {
    float t = ms / 1000.0f;
    for (int i = 0; i < 70; i++) {
      P &s = p[i];
      float v = (sinf(t * s.vy + s.vx) + 1) / 2;
      int l = v > 0.85f ? 3 : v > 0.6f ? 2 : v > 0.35f ? 1 : -1;
      if (l < 0) continue;
      int x = (int)s.x, y = (int)s.y;
      px(x, y, EF_PAL(s.kleur, l));
      if (s.a && l >= 2) {  // grote ster: kruisje
        px(x - 1, y, EF_PAL(s.kleur, 1)); px(x + 1, y, EF_PAL(s.kleur, 1));
        px(x, y - 1, EF_PAL(s.kleur, 1)); px(x, y + 1, EF_PAL(s.kleur, 1));
      }
    }
    if ((int32_t)(ms - volgende) >= 0) {
      volgende = ms + 900 + EF_RND() % 1600;
      for (int i = 70; i < 73; i++)
        if (!p[i].soort) { p[i] = {rnd(0, 90), rnd(0, H / 2.0f), rnd(55, 85), rnd(22, 42), 800, 800, 5, 2, 0, 0}; break; }
    }
    for (int i = 70; i < 73; i++) {
      P &v = p[i];
      if (!v.soort) continue;
      v.leven -= (int16_t)(dt * 1000);
      v.x += v.vx * dt; v.y += v.vy * dt;
      if (v.leven <= 0 || v.x > 130 || v.y > H + 4) { v.soort = 0; continue; }
      float len = sqrtf(v.vx * v.vx + v.vy * v.vy);
      for (int k = 0; k < 9; k++)
        px((int)(v.x - v.vx / len * k), (int)(v.y - v.vy / len * k), EF_PAL(5, k < 2 ? 3 : k < 5 ? 2 : 1));
    }
  }

  // ---------- disco: vakken van 16 x 16 die van kleur wisselen
  void disco(uint32_t ms) {
    int rijen = H / 16;
    if ((int32_t)(ms - volgende) >= 0) {
      volgende = ms + 130;
      for (int k = 0; k < 6; k++) {
        int i = EF_RND() % (8 * rijen);
        p[i].kleur = EF_RND() % 10 < 4 ? 0 : (uint8_t)(1 + (EF_RND() % 7 < 5 ? EF_RND() % 5 : (EF_RND() % 2 ? 6 : 7)) * 4 + 2);  // niet wit, en niet te fel
      }
    }
    for (int i = 0; i < 8 * rijen; i++)
      if (p[i].kleur) blok((i % 8) * 16 + 1, (i / 8) * 16 + 1, 14, 14, p[i].kleur);
  }

  // ---------- bubbels
  void bubbels(float dt) {
    for (int i = 0; i < 12; i++) {
      P &b = p[i];
      b.y += b.vy * dt; b.vx += 1.8f * dt;
      int r = b.a;
      if (b.y < -r * 2 - 2) { b.y = H + rnd(2, 20); b.x = rnd(6, 122); b.a = 2 + EF_RND() % 4; b.vy = -rnd(8, 18); }
      int cx = (int)(b.x + sinf(b.vx) * 3), cy = (int)b.y;
      for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++) {
          float d = sqrtf((float)(dx * dx + dy * dy));
          if (d >= r - 0.5f && d < r + 0.5f) px(cx + dx, cy + dy, EF_PAL(b.kleur, 2));
        }
      px(cx - r / 2, cy - r / 2, EF_PAL(5, 3));
    }
  }

  // ---------- piemel (alleen via Yents eigen app): vliegt van links in, wordt stijf, spuit wit water, krijgt vleugels en vliegt weg. 15 s, dan opnieuw.
  void schijf(float cx, float cy, float r, uint8_t c) {
    for (int dy = (int)floorf(-r); dy <= (int)ceilf(r); dy++)
      for (int dx = (int)floorf(-r); dx <= (int)ceilf(r); dx++)
        if (dx * dx + dy * dy <= r * r) px((int)lroundf(cx) + dx, (int)lroundf(cy) + dy, c);
  }
  void piemel(uint32_t ms, float dt) {
    if (!volgende) volgende = ms;           // starttijd van deze ronde
    float t = (ms - volgende) / 1000.0f;
    if (t > 15) { volgende = ms; t = 0; memset(p, 0, MAXP * sizeof(P)); }
    const uint8_t HUID = EF_EMOJI_PAL + 11, EIND = EF_EMOJI_PAL + 0, WIT = EF_PAL(5, 3);
    // stijfheid 0..1 en positie
    float stijf = t < 3.2f ? 0 : t < 4.7f ? (t - 3.2f) / 1.5f : 1;
    stijf = stijf * stijf * (3 - 2 * stijf);
    float bx, by = 40;
    if (t < 3.2f) { bx = -34 + 74 * (t / 3.2f); by = 38 + sinf(t * 5) * 4; }
    else if (t < 10.2f) bx = 40;
    else { float u = t - 10.2f; bx = 40 + u * u * 14 + u * 20; by = 40 - u * 12 - sinf(u * 6) * 3; }
    float vleugel = t < 9.5f ? 0 : t < 10.2f ? (t - 9.5f) / 0.7f : 1;
    float L = 18 + 6 * stijf;
    float th0 = -0.5f * stijf;                             // omhoog als hij stijf is
    float krul = 0.75f * (1 - stijf) + (t < 3.2f ? sinf(t * 9) * 0.15f : 0);  // slap: buigt naar beneden
    float wip = (t > 4.7f && t < 9.5f) ? sinf(t * 14) * 0.5f : 0;               // klopt mee met het spuiten
    float tx = bx, ty = by, hoek = th0;
    float mx = 0, my = 0;  // punt op 40%, waar de vleugels zitten
    // ballen
    schijf(bx - 2, by + 4, 3.2f, HUID); schijf(bx + 3, by + 5, 3.2f, HUID);
    for (float l = 0; l <= L; l += 0.6f) {
      hoek = th0 + krul * (l / L) * (l / L);
      tx = bx + cosf(hoek) * l; ty = by + sinf(hoek) * l;
      if (!mx && l >= L * 0.4f) { mx = tx; my = ty; }
      schijf(tx, ty, l > L - 4.5f ? 3.6f + wip : 3.0f, l > L - 4.5f ? EIND : HUID);
    }
    // ogen op ongeveer 60%
    { float l = L * 0.6f, h = th0 + krul * 0.36f, ex = bx + cosf(h) * l, ey = by + sinf(h) * l;
      float nx = -sinf(h), ny = cosf(h);
      for (int k = -1; k <= 1; k += 2) {
        int ox = (int)lroundf(ex + nx * 1.5f * k), oy = (int)lroundf(ey + ny * 1.5f * k);
        blok(ox - 1, oy - 1, 2, 2, WIT);
        px(ox, oy, 0);
      } }
    // vleugels
    if (vleugel > 0) {
      float klap = sinf(t * 38) * 0.7f;
      for (int w = 0; w < 2; w++) {
        float ha = (w ? -1.25f - klap : -2.35f + klap);
        float n = 26 * vleugel;
        for (float l = 2; l <= n; l += 0.7f) {
          float r = 1 + 5.0f * sinf(3.14159f * l / (n + 1));
          schijf(mx + cosf(ha) * l, my + sinf(ha) * l, r, l > n - 6 ? EF_EMOJI_PAL + 8 : EF_EMOJI_PAL + 9);
        }
      }
    }
    // spuiten: elke 0,45 s een stoot
    if (t > 4.7f && t < 9.5f && (int32_t)(ms - spuitVolgende) >= 0) {
      spuitVolgende = ms + 450;
      float h = th0, snel = 46;
      for (int k = 0; k < 9; k++) {
        P *q = nullptr;
        for (int i = 1; i < MAXP; i++) if (!p[i].soort) { q = &p[i]; break; }
        if (!q) break;
        float a = h + rnd(-0.22f, 0.22f), v = snel * rnd(0.7f, 1.15f);
        *q = {tx + cosf(h) * 2, ty + sinf(h) * 2, cosf(a) * v, sinf(a) * v, 1500, 1500, 5, 2, 0, 0};
      }
    }
    for (int i = 1; i < MAXP; i++) {
      P &d = p[i];
      if (!d.soort) continue;
      d.x += d.vx * dt; d.y += d.vy * dt; d.vy += 48 * dt;
      if (d.y > H || d.x > 130 || d.x < -4) { d.soort = 0; continue; }
      blok((int)d.x, (int)d.y, 2, 2, WIT);
    }
  }
  uint32_t spuitVolgende = 0;

  // ---------- sneeuw
  void sneeuw(float dt) {
    for (int i = 0; i < 110; i++) {
      P &f = p[i];
      f.y += f.vy * dt; f.vx += 2 * dt; f.x += sinf(f.vx) * 8 * dt;
      if (f.y > H) { f.y = -2; f.x = rnd(0, 128); }
      if (f.x < 0) f.x += 128;
      if (f.x >= 128) f.x -= 128;
      if (f.a == 2) blok((int)f.x, (int)f.y, 2, 2, EF_PAL(5, 3));
      else px((int)f.x, (int)f.y, EF_PAL(5, f.a ? 2 : 3));
    }
  }
};
