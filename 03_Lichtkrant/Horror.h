// Horror.h - horrormomenten in de nacht (versie 5.70). Tussen 00:00 en 04:00 gebeurt er elk uur 1 tot 3 keer iets engs over het
// beeld heen, op een willekeurig moment. Zonder geluid. Een melding gaat altijd voor. 100 varianten; pas als ze alle 100 geweest
// zijn komt er weer een terug. Aan/uit in de app (instelling "ho").
//
// Tekent met dezelfde laag als de effecten (Effecten.h): wat er stond blijft eronder leven. Er wordt alleen geheugen gepakt
// zolang er iets te zien is. Hoort bij 03_Lichtkrant.ino en wordt daar na Yuki.h ingevoegd.
#pragma once

struct HSpr { uint8_t w, h; const char *const *r; };
#define HSPR(naam, w) static const HSpr naam = {w, (uint8_t)(sizeof(naam##_R) / sizeof(*naam##_R)), naam##_R}

// letters: w wit, r rood, g groen, k zwart, y geel, o oranje, p paars, s bleek, d grijs, n bruin, b bot, . doorzichtig
static const char *const H_SPOOK_R[] = {"...wwwww...", "..wwwwwww..", ".wwwwwwwww.", ".wkkwwwkkw.", "wwkkwwwkkww", "wwwwwwwwwww", "wwwwkkkwwww",
                                        "wwwkkkkkwww", "wwwwkkkwwww", "wwwwwwwwwww", "wwwwwwwwwww", "ww.ww.ww.ww", "w...w...w.."};
HSPR(H_SPOOK, 11);
static const char *const H_SPIN_R[] = {".d.........d.", "d..d.....d..d", "d...ddddd...d", ".ddddddddddd.", "...ddrdrdd...", ".ddddddddddd.", "d...ddddd...d",
                                       "d..d.....d..d", ".d.........d."};
HSPR(H_SPIN, 13);
static const char *const H_SCHEDEL_R[] = {"...bbbbbbb...", ".bbbbbbbbbbb.", ".bbbbbbbbbbb.", "bbbbbbbbbbbbb", "bkkkbbbbbkkkb", "bkkkkbbbkkkkb", "bkkkkbbbkkkkb",
                                          "bbkkbbkbbkkbb", ".bbbbkkkbbbb.", "..bbbbbbbbb..", "..bkbkbkbkb..", "..bbbbbbbbb..", "...bbbbbbb..."};
HSPR(H_SCHEDEL, 13);
static const char *const H_AFDRUK_R[] = {"....r.r....", "..r.r.r....", "..r.r.r.r..", "..r.r.r.r..", "..rrr.r.r..", "..rrrrrrr..", "r.rrrrrrr..",
                                         "rrrrrrrrr..", ".rrrrrrrr..", "..rrrrrrr..", "..rrrrrr...", "...rrrrr..."};
HSPR(H_AFDRUK, 11);
static const char *const H_ZHAND_R[] = {"....g.g....", "..g.g.g....", "..g.g.g.g..", "..g.g.g.g..", "g.ggggggg..", "gg.gggggg..", ".gggggggg..",
                                        "..ggggggg..", "...ggggg...", "...ggggg...", "...gnggg...", "...nnnnn...", "...nnnnn...", "...nnnnn..."};
HSPR(H_ZHAND, 11);
static const char *const H_VLEER_R[] = {"d...............d", "dd.....d.d.....dd", "ddddd..ddd..ddddd", "ddddddddrdrdddddd", ".dddddddddddddddd", "..dd.d.ddd.d.dd..",
                                        "........d........"};
HSPR(H_VLEER, 17);
static const char *const H_VLEER2_R[] = {".......d.d.......", ".......ddd.......", "......drdrd......", "....ddddddddd....", "..dddddddddddd...", ".ddd.d.ddd.d.ddd.",
                                         "dd......d......dd"};
HSPR(H_VLEER2, 17);
static const char *const H_DUIVEL_R[] = {"r.............r", "rr...........rr", "rrr..rrrrr..rrr", ".rrrrrrrrrrrrr.", "..rrrrrrrrrrr..", ".rryyrrrrryyrr.",
                                         ".rrryyrrryyrrr.", ".rrrkyrrrykrrr.", ".rrrrrrrrrrrrr.", ".rrrrrrkrrrrrr.", "..rkwkwkwkwkr..", "..rkkkkkkkkkr..",
                                         "...rkwkwkwkr...", "....rrrrrrr....", "......rrr......"};
HSPR(H_DUIVEL, 15);
static const char *const H_MEISJE_R[] = {"....ddddddd....", "..ddddddddddd..", ".ddddsssssdddd.", ".dddsssssssddd.", "dddssssssssddd.", "ddsskksssskksdd",
                                         "ddsskrsssskrsdd", "ddsssssssssssdd", "ddssssssssssddd", "ddsssskkkssssdd", "dddsskkkkkssddd", "dddssskkksssddd",
                                         "ddd.sssssss.ddd", "ddd..sssss..ddd", "dd....sss....dd"};
HSPR(H_MEISJE, 15);
static const char *const H_CLOWN_R[] = {".ooo.......ooo.", "ooooo.www.ooooo", "ooooowwwwwooooo", "oooowwwwwwwoooo", ".oowwpwwwpwwoo.", "..wwpppwpppww..",
                                        "..wwwkwwwkwww..", "..wwwwwwwwwww..", "..wwwwrrrwwww..", "..wwwwrrrwwww..", "..wrwwwwwwwrw..", "..wrrkykykrrw..",
                                        "...wrrrrrrrw...", "....wwrrrww....", ".....wwwww....."};
HSPR(H_CLOWN, 15);
static const char *const H_ZOMBIE_R[] = {"....ggggggg....", "..ggggggggggg..", ".gggggrgggggg..", ".ggggrrgggggg..", ".gkkkgggggkkkg.", ".gkwkgggggkkkg.",
                                         ".gkkkgggggkkkg.", ".ggggggkggggg..", ".gggggggggggg..", "..ggrrrrrrgg...", "..gkwkkwkkwg...", "..gkkkkkkkkg...",
                                         "...gggggggg....", "....gggggg.....", ".....gggg......"};
HSPR(H_ZOMBIE, 15);
static const char *const H_FIGUUR_R[] = {"....kkk....", "...kkkkk...", "...krkrk...", "...kkkkk...", "....kkk....", "..kkkkkkk..", ".kkkkkkkkk.",
                                         "kkkkkkkkkkk", "kk.kkkkk.kk", "kk.kkkkk.kk", "kk.kkkkk.kk", "k..kkkkk..k", "k..kkkkk..k", "...kkkkk...",
                                         "...kk.kk...", "...kk.kk...", "...kk.kk...", "...kk.kk...", "..kkk.kkk.."};
HSPR(H_FIGUUR, 11);
static const char *const H_HEKS_R[] = {".........p.........", "........pp.........", ".......ppp.........", "......ppppp........", "....ppppppppp......",
                                       ".......gggg........", "......pgggp........", ".....pppppp...n....", "oo..pppppppp.n.....", "ooonnnnnnnnnnnnnnnn",
                                       "oo....pp..pp......."};
HSPR(H_HEKS, 19);
static const char *const H_WOLF_R[] = {"..d.........d..", "..dd.......dd..", "..ddd.....ddd..", "..ddddddddddd..", ".ddddddddddddd.", ".ddyydddddyydd.",
                                       "dddkyydddyykddd", "ddddddddddddddd", ".dddddsssddddd.", "..ddssskksssdd.", "...dsssssssdd..", "...dkwkwkwkd...",
                                       "....kkkkkkk....", "....kwkwkwk....", ".....ddddd....."};
HSPR(H_WOLF, 15);
static const char *const H_HUIL_R[] = {".............kk.", "............kkk.", "..........kkkk..", ".......k.kkkk...", ".......kkkkk....",
                                       ".......kkrkk....", "........kkkk....", ".......kkkkk....", "......kkkkkk....", "....kkkkkkkk....",
                                       "...kkkkkkkkk....", "..kkkkkkk.kk....", "..kkkkkkk.kk....", ".kkkkkkkk.kk....", "kk.kkkkkk.kk....",
                                       "k..kkkkkkkkkkk.."};
HSPR(H_HUIL, 16);
static const char *const H_POMPOEN_R[] = {"......gg.....", ".....gg......", "..ooooooooo..", ".ooooooooooo.", "ooyooooooyooo", "oyyyoooooyyyo", "ooooooyoooooo",
                                          "oyoooooooooyo", "ooyyyyyyyyyoo", ".ooyoyoyoyoo.", "..ooooooooo.."};
HSPR(H_POMPOEN, 13);
static const char *const H_RAAF_R[] = {"......ddd..", ".....ddrdoo", ".....dddd..", "..ddddddd..", ".ddddddd...", "ddddddd....", "d...o.o....", "....o.o...."};
HSPR(H_RAAF, 11);
static const char *const H_MONSTER_R[] = {"..pp.........pp..", "...pp.......pp...", "....ppppppppp....", "..ppppppppppppp..", ".ppwwwpppppwwwpp.",
                                          ".pwwwwwpppwwwwwp.", ".pwwkkwpppwkkwwp.", ".ppwwwpppppwwwpp.", "ppppppppppppppppp", "pppkwkwkwkwkwkppp",
                                          "pppkkkkkkkkkkkppp", "pp.ppppppppppp.pp"};
HSPR(H_MONSTER, 17);
static const char *const H_GRAF_R[] = {"....ddddd....", "..ddddddddd..", ".ddddddddddd.", ".dkkdkkkdkkd.", ".dkdkdkddkdk.", ".dkkddkddkkd.", ".dkdkdkddkdd.",
                                       ".dkdkkkkdkdd.", ".ddddddddddd.", ".ddddddddddd.", "ddddddddddddd"};
HSPR(H_GRAF, 13);
static const char *const H_TOR_R[] = {".n...n.", "..nnn..", "nnnnnnr", "..nnn..", ".n...n."};
HSPR(H_TOR, 7);

enum : uint8_t { HS_OGEN, HS_SPOOK, HS_SPIN, HS_BLOED, HS_AFDRUK, HS_GRAFHAND, HS_KERKHOF, HS_VLEER, HS_GEZICHT, HS_SCHEDEL, HS_TEKST,
                 HS_BARST, HS_KLAUW, HS_FIGUUR, HS_PUT, HS_TENTAKEL, HS_KRUIP, HS_HEKS, HS_WOLF, HS_KIST, HS_POMPOEN, HS_ZAKLAMP, HS_RUIS,
                 HS_OOG, HS_BEK, HS_BALLON, HS_GLUUR, HS_RAAF, HS_AANTAL };
// Per soort: hoeveel varianten en hoe lang (tienden van seconden). De som van de varianten is precies 100.
static const uint8_t H_VARIANTEN[HS_AANTAL] = {6, 6, 6, 4, 4, 4, 3, 4, 5, 3, 9, 3, 3, 4, 2, 3, 3, 2, 2, 2, 2, 4, 3, 3, 2, 2, 4, 2};
static const uint8_t H_DUUR[HS_AANTAL] = {80, 75, 80, 80, 80, 80, 90, 70, 45, 70, 75, 60, 50, 85, 90, 75, 80, 70, 75, 75, 70, 90, 45, 75, 45, 90, 70, 70};
#define H_VAR_TOTAAL 100

static const char *const H_TEKSTEN[9] = {"IK ZIE JE", "ACHTER JE", "NIET ALLEEN", "WAKKER?", "SLAAP LEKKER", "KIJK NIET OM", "HELP ME", "BOE!", "WIE IS DAAR?"};

class Horror : public Effect {
 public:
  uint8_t scene = 0, v = 0;
  bool rood = false;  // nachtrood: alles in rood

  bool start(uint8_t nummer, bool nachtrood) {
    rood = nachtrood;
    scene = 0;
    nummer %= H_VAR_TOTAAL;
    while (nummer >= H_VARIANTEN[scene]) nummer -= H_VARIANTEN[scene++];
    v = nummer;
    zaad_ = EF_RND();
    memset(bits_, 0, sizeof(bits_));
    const char *s = scene == HS_TEKST ? H_TEKSTEN[v] : scene == HS_HEKS && v ? "HIHIHI" : scene == HS_ZAKLAMP && v == 3 ? "BOE" : nullptr;
    if (scene == HS_RUIS && v == 2) s = "GA WEG";
    lengte_ = lengte2_ = 0;
    if (s) {  // de letters een keer in 128x16 puntjes tekenen; te lang voor grote letters = op twee regels
      GFXcanvas1 c(128, 16);
      if (c.getBuffer()) {
        char r[2][21] = {{0}, {0}};
        int n = strlen(s), knip = 0;
        if (n > 10)
          for (int i = 1; i < n; i++)
            if (s[i] == ' ' && (!knip || abs(2 * i - n) < abs(2 * knip - n))) knip = i;
        strncpy(r[0], s, knip ? knip : 20);
        if (knip) strncpy(r[1], s + knip + 1, 20);
        c.setTextWrap(false);
        for (int i = 0; i < 2; i++) { c.setCursor(0, i * 8); c.print(r[i]); }
        memcpy(bits_, c.getBuffer(), sizeof(bits_));
        lengte_ = strlen(r[0]) * 6 - 1;
        lengte2_ = knip ? strlen(r[1]) * 6 - 1 : 0;
      }
    }
    return begin(0, 255, 1);
  }

 protected:
  void herbegin(uint32_t ms) override { start_ = vorige_ = ms_ = ms; t_ = 0; }
  bool beweeg(float) override { return t_ < H_DUUR[scene] / 10.0f; }

 private:
  uint32_t zaad_ = 0;
  uint8_t bits_[256] = {0};
  int lengte_ = 0, lengte2_ = 0;  // breedte van regel 1 en 2 (0 = geen tweede)

  // ---------- hulp
  uint32_t H(int i) const { uint32_t x = (zaad_ ^ (uint32_t)i) * 2654435761u; return x ^ (x >> 15); }
  uint32_t K(uint32_t c) const {
    if (!rood) return c;
    return (uint32_t)((((c >> 16) & 255) * 3 + ((c >> 8) & 255) * 6 + (c & 255)) / 10) << 16;
  }
  static uint32_t letter(char c) {
    switch (c) {
      case 'w': return 0xF0F0F0; case 'r': return 0xFF1E1E; case 'g': return 0x5AC846; case 'k': return 0x000000;
      case 'y': return 0xFFD200; case 'o': return 0xFF7800; case 'p': return 0xA032E6; case 's': return 0xC8D2C8;
      case 'd': return 0x78788C; case 'n': return 0x8C5028; case 'b': return 0xE6DCBE; default: return 0xFF000000u;
    }
  }
  __attribute__((noinline)) void px(int x, int y, uint32_t c, int a = 255) { punt(x, y, K(c), a); }
  __attribute__((noinline)) void rond(float x, float y, float r, uint32_t c, int a = 255) { schijf(x, y, r, K(c), a); }
  __attribute__((noinline)) void vak(int x0, int y0, int x1, int y1, uint32_t c, int a = 255) {
    if (y0 < by_) y0 = by_;
    if (y1 > by_ + BAND - 1) y1 = by_ + BAND - 1;
    for (int y = y0; y <= y1; y++)
      for (int x = x0 < 0 ? 0 : x0; x <= x1 && x < 128; x++) px(x, y, c, a);
  }
  __attribute__((noinline)) void lijn(float x0, float y0, float x1, float y1, uint32_t c, int a = 255, float dik = 0) {
    if ((y0 < by_ - 2 && y1 < by_ - 2) || (y0 > by_ + BAND + 2 && y1 > by_ + BAND + 2)) return;
    float dx = x1 - x0, dy = y1 - y0;
    int n = (int)(fabsf(dx) > fabsf(dy) ? fabsf(dx) : fabsf(dy)) + 1;
    for (int i = 0; i <= n; i++) {
      float x = x0 + dx * i / n, y = y0 + dy * i / n;
      if (dik > 0) rond(x, y, dik, c, a);
      else px((int)(x + 0.5f), (int)(y + 0.5f), c, a);
    }
  }
  // plaatje, s keer zo groot; spiegel = naar links kijken, kop = ondersteboven, tint = alles in een kleur
  __attribute__((noinline)) void spr(const HSpr &p, float x, float y, int s = 1, int a = 255, bool spiegel = false, bool kop = false, uint32_t tint = 0xFF000000u) {
    int x0 = (int)floorf(x), y0 = (int)floorf(y);
    if (a <= 0 || y0 >= by_ + BAND || y0 + p.h * s <= by_) return;
    for (int r = 0; r < p.h; r++) {
      const char *rij = p.r[kop ? p.h - 1 - r : r];
      for (int c = 0; c < p.w; c++) {
        uint32_t k = letter(rij[spiegel ? p.w - 1 - c : c]);
        if (k & 0xFF000000u) continue;
        if (!(tint & 0xFF000000u)) k = tint;
        vak(x0 + c * s, y0 + r * s, x0 + c * s + s - 1, y0 + r * s + s - 1, k, a);
      }
    }
  }
  __attribute__((noinline)) static float zacht01(float a, float b, float t) { return zacht((t - a) / (b - a)); }
  void donker(float deel) {  // het beeld eronder zakt weg
    int a = (int)(deel * env());
    if (a <= 0) return;
    for (int i = 0; i < 128 * BAND; i++) band_[i] = (uint32_t)(a > 255 ? 255 : a) << 24;
  }
  float env() const {  // zacht erin en eruit
    float d = H_DUUR[scene] / 10.0f, a = t_ / 0.5f, b = (d - t_) / 0.6f;
    float e = a < b ? a : b;
    return e < 0 ? 0 : e > 1 ? 1 : e;
  }
  __attribute__((noinline)) int A(int a = 255) const { return (int)(a * env()); }
  bool stuk(int x, int y) const { return x >= 0 && x < 128 && y >= 0 && y < 16 && (bits_[y * 16 + (x >> 3)] & (0x80 >> (x & 7))); }
  // tekst in het midden, letter voor letter, met druipers. y = bovenkant van een enkele regel.
  void schrift(int y, int s, uint32_t c, float zichtbaar, bool druip) {
    int regels = lengte2_ ? 2 : 1, tot = (int)(zichtbaar * (lengte_ + lengte2_));
    if (lengte2_) y -= 4 * s + 1;
    for (int n = 0; n < regels; n++, y += 8 * s + 2) {
      int lang = n ? lengte2_ : lengte_, x0 = 64 - lang * s / 2;
      for (int x = 0; x < lang && x < tot; x++) {
        int onder = -1;
        for (int r = 0; r < 8; r++)
          if (stuk(x, n * 8 + r)) {
            onder = r;
            vak(x0 + x * s, y + r * s, x0 + x * s + s - 1, y + r * s + s - 1, c, A());
          }
        if (druip && n == regels - 1 && onder >= 4 && H(x) % 5 == 0) {
          float l = (t_ - 1.5f) * (2 + H(x + 99) % 5);
          if (l > 0) vak(x0 + x * s, y + (onder + 1) * s, x0 + x * s, y + (onder + 1) * s + (int)(l > 22 ? 22 : l), c, A(220));
        }
      }
      tot -= lang;
    }
  }
  void maan(int x, int y, int r, uint32_t c) {
    rond(x, y, r + 2, c, A(50));
    rond(x, y, r, c, A(240));
    rond(x - r / 3, y - r / 4, r / 5.0f, 0x000000, A(50));
    rond(x + r / 4, y + r / 3, r / 6.0f, 0x000000, A(45));
  }
  // een oog: wit (of gekleurd) met pupil die kijkt, en een ooglid dat open en dicht gaat
  void oog(float x, float y, float r, uint32_t c, float open, float kijk, bool kat) {
    if (open <= 0.05f || y + r < by_ || y - r >= by_ + BAND) return;
    float h = r * 0.62f * open;
    for (int yy = (int)(y - h); yy <= (int)(y + h); yy++) {
      float f = (yy - y) / (h + 0.5f);
      float half = r * (1 - f * f);
      for (int xx = (int)(x - half); xx <= (int)(x + half); xx++) px(xx, yy, c, A());
    }
    if (r < 3) return;
    float ix = x + kijk * r * 0.45f;
    if (kat) {
      for (int yy = (int)(y - h); yy <= (int)(y + h); yy++) vak((int)(ix - r * 0.1f), yy, (int)(ix + r * 0.1f), yy, 0x000000);
    } else {
      float pr = r * 0.34f < h ? r * 0.34f : h;
      rond(ix, y, pr, 0x000000, A());
      px((int)(ix - pr / 2), (int)(y - pr / 2), 0xFFFFFF, A());
    }
  }

  void teken() override {
    float t = t_, d = H_DUUR[scene] / 10.0f;
    switch (scene) {
      case HS_OGEN: {  // 0 rood, 1 een heel nest geel, 2 reuzenkattenogen, 3 wit, 4 reuzenogen rood, 5 een nest rood
        static const uint32_t C[6] = {0xFF1400, 0xFFC800, 0x3CFF3C, 0xE6F0FF, 0xFF1400, 0xFF1400};
        static const uint8_t N[6] = {3, 9, 1, 3, 1, 9};
        donker(235);
        for (int i = 0; i < N[v]; i++) {
          bool groot = N[v] == 1;
          float r = groot ? 15 : N[v] == 3 ? 6 : 4;
          float x = groot ? 64 : 16 + (i % 3) * 46 + (int)(H(i) % 9) - 4, y = groot ? 32 : (N[v] == 3 ? 12 + (H(i + 7) % 40) : 10 + (i / 3) * 21);
          float sinds = t - 0.6f - i * (groot ? 0 : 3.6f / N[v]);
          float open = zacht(sinds * 3);
          if (fmodf(sinds + i * 0.7f, 2.3f) < 0.14f) open = 0.05f;  // knipperen
          if (t > d - 1.0f) open = 0.05f;
          float kijk = sinf(t * 1.3f + (groot ? 0 : i));
          float ver = groot ? 30 : r + 2;
          oog(x - ver, y, r, C[v], open, kijk, v == 1 || v == 2);
          oog(x + ver, y, r, C[v], open, kijk, v == 1 || v == 2);
        }
        break;
      }
      case HS_SPOOK: {
        float u = t / d, zw = sinf(t * 3) * 4;
        donker(v == 2 ? 215 : 120);
        if (v == 0) spr(H_SPOOK, -34 + 170 * u, 10 + zw, 3, A(200));
        else if (v == 1) {  // groen, van rechts, met nagloei
          for (int n = 2; n >= 0; n--) spr(H_SPOOK, 130 - 170 * u + n * 9, 14 + sinf(t * 3 - n * 0.6f) * 8, 3, A(n ? 90 - n * 25 : 225), false, false, n ? 0x32FF78 : 0xFF000000u);
        } else if (v == 2) {  // komt recht op je af
          int s = 1 + (int)(zacht01(0.5f, d - 1.2f, t) * 5);
          spr(H_SPOOK, 64 - 5.5f * s, 32 - 6.5f * s + zw / 2, s, A(235));
        } else if (v == 3) {
          for (int n = 0; n < 5; n++) spr(H_SPOOK, fmodf(n * 29 + t * (14 + n * 3), 150) - 14, 4 + (n * 23) % 46 + sinf(t * 4 + n) * 4, 1 + (n & 1), A(200), n & 1);
        } else if (v == 4) {  // stijgt uit de vloer en blijft staren
          float op = zacht01(0.3f, 3.0f, t) - zacht01(d - 1.4f, d, t);
          spr(H_SPOOK, 45, 64 - op * 56, 4, A(225));
        } else {  // gluurt van opzij, schrikt en is weg
          float in = zacht01(0.4f, 2.0f, t) - zacht01(5.2f, 5.5f, t) + zacht01(5.9f, 6.3f, t) - zacht01(6.6f, 6.8f, t);
          spr(H_SPOOK, 128 - in * 26, 8 + zw / 2, 4, A(230));
        }
        break;
      }
      case HS_SPIN: {
        donker(110);
        if (v == 0 || v == 2) {  // een spin aan een draad; 2 = reuzenspin
          int s = v ? 5 : 2;
          float y = -10.0f * s + zacht01(0.2f, 3.0f, t) * (10 * s + (v ? 8 : 34)) - zacht01(d - 1.5f, d, t) * 90;
          y += sinf(t * 5) * 1.5f;
          lijn(64, 0, 64, y + 1, 0xC8C8C8, A(200));
          spr(H_SPIN, 64 - 6.5f * s, y, s, A(), false, false, v ? 0xC83CFF : 0xFFFFFF);
          rond(64 - 1 * s, y + 4.5f * s, s * 0.6f, 0xFF0000, A());
          rond(64 + 2 * s, y + 4.5f * s, s * 0.6f, 0xFF0000, A());
        } else if (v == 1) {
          for (int n = 0; n < 3; n++) {
            int x = 22 + n * 42;
            float y = -20 + zacht01(n * 0.9f, 2.5f + n * 0.9f, t) * (38 + (H(n) % 20)) - zacht01(d - 1.2f, d, t) * 80 + sinf(t * 4 + n * 2) * 2;
            lijn(x, 0, x, y + 1, 0xC8C8C8, A(180));
            spr(H_SPIN, x - 13, y, 2, A(), false, false, 0xFFFFFF);
          }
        } else if (v == 3) {  // dikke spin kruipt dwars over het beeld
          float x = -40 + t / d * 175, y = 22 + sinf(t * 2.2f) * 12;
          spr(H_SPIN, x, y + (((int)(t * 10)) & 1), 3, A(), (int)(t * 10) & 1, false, 0xFF6400);
        } else if (v == 4) {  // zwerm kleintjes uit een hoek
          for (int n = 0; n < 34; n++) {
            float w = t - (H(n) % 30) / 10.0f;
            if (w < 0) continue;
            float hk = (H(n + 40) % 160) / 100.0f, snel = 14 + H(n + 80) % 26;
            float x = cosf(hk) * snel * w + sinf(w * 9 + n) * 2, y = 63 - sinf(hk) * snel * w + cosf(w * 8 + n) * 2;
            rond(x, y, 1.2f, 0xFFFFFF, A());
            for (int p = -1; p <= 1; p += 2) { px((int)x + p * 2, (int)y - 1 + ((int)(t * 12 + n) & 1), 0xAAAAAA, A()); px((int)x + p * 2, (int)y + 2, 0xAAAAAA, A()); }
          }
        } else {  // een web groeit in de hoek en de spin komt kijken
          float g = zacht01(0, 2.5f, t);
          for (int n = 0; n < 6; n++) lijn(127, 0, 127 - cosf(n * 0.314f) * 62 * g, sinf(n * 0.314f) * 62 * g, 0xC8C8C8, A(170));
          for (int ring = 1; ring <= 5; ring++) {
            float r = ring * 11 * g;
            for (int n = 0; n < 5; n++)
              lijn(127 - cosf(n * 0.314f) * r, sinf(n * 0.314f) * r, 127 - cosf((n + 1) * 0.314f) * r, sinf((n + 1) * 0.314f) * r, 0xC8C8C8, A(130));
          }
          float k = zacht01(2.8f, 5.0f, t);
          if (t > 2.8f) spr(H_SPIN, 116 - 60 * k, -8 + 34 * k, 2, A(), (int)(t * 8) & 1, false, 0xFF2828);
        }
        break;
      }
      case HS_BLOED: {
        if (v == 0 || v == 1) {  // druipt van boven: rood bloed, of groen slijm
          uint32_t k = v ? 0x32E600 : 0xDC0000;
          donker(90);
          float g = zacht01(0, 1.0f, t);
          for (int x = 0; x < 128; x++) {
            int rand_ = (int)((3 + sinf(x * 0.23f) * 2 + sinf(x * 0.09f + (zaad_ & 7))) * g);
            vak(x, 0, x, rand_, k, A(235));
            if (H(x / 3) % 4 == 0 && x % 3 != 2) {
              float l = rand_ + t * (4 + H(x / 3 + 5) % 9);
              vak(x, rand_, x, (int)l, k, A(235));
              rond(x, l, 1.0f, k, A());
            }
          }
        } else if (v == 2) {  // het scherm loopt vol bloed
          float hoog = 66 * (zacht01(0.3f, 5.0f, t) - zacht01(d - 1.5f, d, t));
          for (int x = 0; x < 128; x++) {
            int y = (int)(64 - hoog + sinf(x * 0.16f + t * 4) * 2.5f + sinf(x * 0.07f - t * 3) * 2);
            vak(x, y, x, 63, 0xB40000, A(225));
            vak(x, y, x, y, 0xFF3C3C, A());
          }
        } else {  // spatten: klap, en nog een
          for (int n = 0; n < 5; n++) {
            float w = t - 0.4f - n * 1.1f;
            if (w < 0) continue;
            float x = 16 + H(n) % 96, y = 10 + H(n + 9) % 44, g = zacht(w * 6);
            rond(x, y, 7 * g, 0xC80000, A());
            for (int i = 0; i < 16; i++) {
              float hk = i * 0.3927f + (H(n * 20 + i) % 40) / 100.0f, ver = (8 + H(i + n) % 14) * g;
              lijn(x, y, x + cosf(hk) * ver, y + sinf(hk) * ver, 0xC80000, A(200));
              rond(x + cosf(hk) * ver, y + sinf(hk) * ver, 1.1f, 0xC80000, A());
            }
            float l = (w - 0.3f) * 9;
            if (l > 0) vak((int)x, (int)y, (int)x + 1, (int)(y + (l > 30 ? 30 : l)), 0xC80000, A(210));
          }
        }
        break;
      }
      case HS_AFDRUK: {  // handen tegen het glas: 0 bloed, 1 wit beslagen, 2 kleine kinderhandjes, 3 sleepsporen omlaag
        donker(70);
        if (v == 3) {
          for (int n = 0; n < 3; n++) {
            float w = t - 0.5f - n * 1.3f;
            if (w < 0) continue;
            float x = 12 + n * 44, zak = w * w * 4;
            if (zak > 40) zak = 40;
            for (int f = 0; f < 4; f++) vak((int)x + 4 + f * 4, 8, (int)x + 5 + f * 4, 8 + (int)zak, 0xB40000, A(160));
            spr(H_AFDRUK, x, 2 + zak, 2, A(240));
          }
          break;
        }
        int n_ = v == 2 ? 14 : 6, s = v == 2 ? 1 : 2;
        uint32_t k = v == 1 ? 0xD2E6FF : v == 2 ? 0xFFDCA0 : 0xD20000;
        for (int n = 0; n < n_; n++) {
          float w = t - 0.4f - n * (v == 2 ? 0.3f : 0.75f);
          if (w < 0) continue;
          float x = v == 2 ? 2 + n * 9 : 2 + H(n) % 104, y = v == 2 ? 14 + (n & 1) * 18 + sinf(n * 0.8f) * 10 : H(n + 30) % 40;
          spr(H_AFDRUK, x, y, s, A(w < 0.12f ? 255 : 200), v == 2 ? n & 1 : H(n + 60) & 1, false, k);
        }
        break;
      }
      case HS_GRAFHAND: {  // 0 een grote hand, 1 twee, 2 een heel veld, 3 bij een grafsteen
        donker(150);
        for (int x = 0; x < 128; x++) vak(x, 60 + (int)(H(x / 4) % 3), x, 63, 0x643C1E, A(230));
        int n_ = v == 0 ? 1 : v == 1 ? 2 : v == 2 ? 7 : 1, s = v == 0 ? 4 : v == 2 ? 2 : 3;
        if (v == 3) spr(H_GRAF, 14, 62 - 11 * 4, 4, A());
        for (int n = 0; n < n_; n++) {
          float op = zacht01(0.5f + n * 0.35f, 3.0f + n * 0.35f, t) - zacht01(d - 1.5f, d, t);
          float x = v == 0 ? 42 : v == 1 ? 14 + n * 70 : v == 2 ? 2 + n * 18 : 80;
          float wrik = t > 3.2f ? sinf(t * 9 + n * 2) * 2 : sinf(t * 30) * (op < 0.3f ? 1 : 0);
          float y = 64 - op * (14 * s - 4) + (v == 2 ? (H(n) % 8) : 0);
          spr(H_ZHAND, x + wrik, y, s, A(), n & 1);
        }
        break;
      }
      case HS_KERKHOF: {  // 0 volle maan, 1 bloedmaan, 2 een geest stijgt op uit een graf
        donker(235);
        maan(v == 1 ? 64 : 104, v == 1 ? 22 : 16, v == 1 ? 17 : 11, v == 1 ? 0xFF2800 : 0xFFF0B4);
        float op = zacht01(0.2f, 2.5f, t);
        for (int n = 0; n < 4; n++) spr(H_GRAF, 2 + n * 33, 64 - op * (20 + (n & 1) * 6), 2, A());
        for (int x = 0; x < 128; x++) vak(x, 56 + (int)(sinf(x * 0.11f + t * 1.7f) * 3), x, 63, 0x8CA0AA, A(110));  // mist
        if (v == 2 && t > 3) {
          float u = zacht01(3, 7.5f, t);
          spr(H_SPOOK, 36 + sinf(t * 3) * 6, 44 - u * 44, 2, A(200), false, false, 0x78FFC8);
        }
        break;
      }
      case HS_VLEER: {  // 0 zwerm voorbij, 1 uitbarsting uit het midden, 2 een reuzenvleermuis, 3 ze hangen en vliegen op
        donker(120);
        bool slag = (int)(t * 9) & 1;
        if (v == 2) {
          int s = 2 + (int)(zacht01(0.5f, 4.5f, t) * 5);
          spr((int)(t * 6) & 1 ? H_VLEER2 : H_VLEER, 64 - 8.5f * s, 30 - 3.5f * s + sinf(t * 12) * 3, s, A());
          break;
        }
        for (int n = 0; n < 14; n++) {
          float x, y;
          int s = 1 + (n % 5 == 0);
          if (v == 0) { x = -20 - (int)(H(n) % 110) + t * (38 + n % 4 * 9); y = 4 + H(n + 3) % 48 + sinf(t * 7 + n) * 4; }
          else if (v == 1) {
            float w = t - 0.3f - (n % 7) * 0.18f, hk = n * 0.45f;
            if (w < 0) continue;
            x = 55 + cosf(hk) * w * w * 9; y = 28 + sinf(hk) * w * w * 6;
          } else {
            float w = t - 3.0f - (H(n) % 20) / 10.0f;
            x = 1 + (n % 7) * 18 + (n / 7) * 8;
            y = (n / 7) * 8 + 1;
            if (w < 0) { spr(H_VLEER2, x, y, 1, A(), false, true); continue; }
            x += sinf(n * 2.0f) * w * 30; y += w * w * 14 - w * 8;
          }
          spr((slag ^ (n & 1)) ? H_VLEER2 : H_VLEER, x, y, s, A());
        }
        break;
      }
      case HS_GEZICHT: {  // ineens een gezicht vlak voor je: 0 schedel, 1 duivel, 2 meisje, 3 clown, 4 zombie
        const HSpr &p = v == 0 ? H_SCHEDEL : v == 1 ? H_DUIVEL : v == 2 ? H_MEISJE : v == 3 ? H_CLOWN : H_ZOMBIE;
        donker(255);
        if (t < 1.4f) break;  // eerst even helemaal niets...
        int s = t < 1.5f ? 2 : t < 1.6f ? 3 : 4;
        float tril = t < 2.6f ? sinf(t * 70) * 2 : 0;
        spr(p, 64 - p.w * s / 2.0f + tril, 33 - p.h * s / 2.0f + (t < 2.6f ? cosf(t * 53) * 1.5f : 0), s, A());
        break;
      }
      case HS_SCHEDEL: {  // 0 stuitert rond, 1 brandend, 2 het regent schedels
        donker(160);
        if (v == 0) {
          float x = fabsf(fmodf(t * 52 + 40, 176) - 88), y = fabsf(fmodf(t * 37 + 10, 76) - 38);
          spr(H_SCHEDEL, x, y, 3, A());
        } else if (v == 1) {
          float y = 14 + sinf(t * 2) * 3;
          for (int i = 0; i < 46; i++) {
            float w = fmodf(t * (1.3f + (H(i) % 8) / 10.0f) + i * 0.17f, 1.0f);
            float x = 44 + H(i + 3) % 40 + sinf(t * 6 + i) * 2;
            rond(x, y + 32 - w * 46, 4 * (1 - w), w < 0.3f ? 0xFFE650 : w < 0.6f ? 0xFF7800 : 0xDC1400, A((int)(235 * (1 - w))));
          }
          spr(H_SCHEDEL, 45, y, 3, A());
          if (t > 1.5f) { rond(53, y + 16, 2.5f, 0xFF2800, A()); rond(75, y + 16, 2.5f, 0xFF2800, A()); }
        } else {
          for (int n = 0; n < 16; n++) {
            float w = t - (H(n) % 40) / 10.0f;
            if (w < 0) continue;
            float y = -14 + w * w * 14 + w * 8;
            spr(H_SCHEDEL, (n * 29) % 118, y > 50 ? 50 - (H(n + 2) % 6) : y, 1, A());
          }
        }
        break;
      }
      case HS_TEKST: {  // een boodschap, geschreven in bloed
        static const uint32_t C[9] = {0xE60000, 0xE60000, 0xF0F0F0, 0x46FF46, 0xC846FF, 0xFF7800, 0xF0F0F0, 0xFF0000, 0x50C8FF};
        donker(v == 6 ? 255 : 205);
        int s = 2, y = 20;
        float z = zacht01(0.6f, 3.4f, t);
        if (v == 6) {  // hakkelend, met haperingen
          int x = (int)(sinf(t * 47) * 3);
          if (t > 1 && fmodf(t, 0.9f) < 0.65f) schrift(y + x, s, C[v], 1, true);
        } else if (v == 7) {  // klap: ineens heel groot
          if (t > 2.2f) schrift(16, 4, C[v], 1, true);
        } else schrift(y, s, C[v], z, v != 2 && v != 8);
        if (v == 0 && t > 4) { oog(40, 54, 7, 0xFFFFFF, zacht((t - 4) * 3), sinf(t * 2), false); oog(88, 54, 7, 0xFFFFFF, zacht((t - 4) * 3), sinf(t * 2), false); }
        break;
      }
      case HS_BARST: {  // het glas breekt: 0 uit het midden, 1 uit een hoek, 2 en er kijkt iets doorheen
        float cx = v == 1 ? 8 : 64, cy = v == 1 ? 6 : 32;
        float g = zacht01(0.5f, 0.75f, t) * 0.55f + zacht01(1.8f, 2.0f, t) * 0.45f;
        if (v == 2) {
          donker(100);
          if (t > 3) { rond(cx, cy, 17 * zacht01(3, 3.4f, t), 0x000000, A()); oog(cx, cy, 14, 0xFFDC00, zacht01(3.5f, 4.0f, t), sinf(t * 2.5f), true); }
        }
        if (g <= 0) break;
        for (int i = 0; i < 11; i++) {
          float hk = i * 0.571f + (H(i) % 40) / 100.0f, x = cx, y = cy;
          int stappen = v == 1 ? 9 : 6;
          for (int s = 0; s < stappen * g; s++) {
            float h2 = hk + ((int)(H(i * 13 + s) % 100) - 50) / 90.0f, l = 7 + H(i + s * 7) % 8;
            float nx = x + cosf(h2) * l, ny = y + sinf(h2) * l;
            if (!(v == 2 && s == 0 && t > 3)) lijn(x, y, nx, ny, 0xE6F0FF, A(235));
            if (s == 1 || s == 3) lijn(nx, ny, x + cosf(hk + 0.5f) * l * 1.4f, y + sinf(hk + 0.5f) * l * 1.4f, 0xC8D2E6, A(130));
            x = nx; y = ny;
          }
        }
        break;
      }
      case HS_KLAUW: {  // 0 drie halen schuin, 1 een kruis, 2 vier groene halen van boven
        donker(80);
        for (int haal = 0; haal < 2; haal++) {
          float g = zacht01(0.5f + haal * 1.3f, 0.8f + haal * 1.3f, t);
          if (g <= 0 || (v == 0 && haal)) continue;
          int n_ = v == 2 ? 4 : 3;
          for (int n = 0; n < n_; n++) {
            float x0, y0, x1, y1;
            if (v == 2) { x0 = 14 + haal * 56 + n * 12; y0 = 2; x1 = x0 + 6; y1 = 61; }
            else if (haal) { x0 = 104 - n * 16; y0 = 2 + n * 3; x1 = x0 - 66; y1 = 58 + n * 2; }
            else { x0 = 24 + n * 16; y0 = 2 + n * 3; x1 = x0 + 66; y1 = 58 + n * 2; }
            float ex = x0 + (x1 - x0) * g, ey = y0 + (y1 - y0) * g;
            lijn(x0, y0, ex, ey, v == 2 ? 0x3CFF3C : 0xE60000, A(220), 1.3f);
            lijn(x0, y0, ex, ey, v == 2 ? 0xDCFFDC : 0xFFC8C8, A());
          }
        }
        break;
      }
      case HS_FIGUUR: {  // een zwarte gestalte met rode ogen voor een vaag licht: 0 loopt langs, 1 komt dichterbij, 2 in de deuropening, 3 drie
        donker(225);
        uint32_t licht_ = v == 1 ? 0x781414 : v == 3 ? 0x145078 : 0x8C8250;
        if (v == 2) {
          float open = zacht01(0.4f, 2.5f, t) - zacht01(d - 1.2f, d - 0.4f, t);
          vak(64 - (int)(16 * open), 6, 64 + (int)(16 * open), 63, 0xFFE6A0, A(200));
          if (t > 3) spr(H_FIGUUR, 64 - 16, 6, 3, A((int)(255 * zacht01(3, 3.3f, t))));
          break;
        }
        for (int y = by_; y < by_ + BAND; y++) vak(0, y, 127, y, licht_, A(y * 3));
        if (v == 0) {
          float x = -36 + t / d * 170;
          if (t > 3.5f && t < 5.5f) x = -36 + 3.5f / d * 170;  // staat stil en kijkt
          else if (t >= 5.5f) x -= 2.0f / d * 170;
          spr(H_FIGUUR, x, 7 + (((int)(t * 4)) & 1), 3, A());
        } else if (v == 1) {
          int s = t < 2 ? 1 : t < 3.6f ? 2 : t < 5 ? 3 : t < 6.4f ? 4 : 7;
          if ((t > 1.8f && t < 2) || (t > 3.4f && t < 3.6f) || (t > 4.8f && t < 5) || (t > 6.2f && t < 6.4f)) break;  // even weg, dan dichterbij
          spr(H_FIGUUR, 64 - 5.5f * s, s == 7 ? -8 : 63 - 19 * s, s, A());
          if (s == 7) { rond(55, 9, 3, 0xFF0000, A()); rond(73, 9, 3, 0xFF0000, A()); }
        } else {
          for (int n = 0; n < 3; n++)
            if (t > 1 + n * 1.6f) spr(H_FIGUUR, n == 0 ? 6 : n == 1 ? 92 : 47, n == 2 ? 6 : 25, n == 2 ? 3 : 2, A());
        }
        break;
      }
      case HS_PUT: {  // 0 ze klimt uit de put, 1 ze hangt ineens ondersteboven voor het beeld
        donker(220);
        if (v == 0) {
          float op = zacht01(1.0f, 6.0f, t);
          float ruk = (int)(t * 4) % 3 == 0 ? 3 : 0;  // schokkerig
          spr(H_MEISJE, 49 + ruk, 56 - op * 46, 2, A());
          for (int n = 0; n < 2; n++)
            if (t > 2.5f) spr(H_AFDRUK, 30 + n * 57, 36, 1, A(), n, true, 0xC8D2C8);
          vak(30, 48, 97, 63, 0x646478, A());
          for (int x = 30; x < 98; x += 12) vak(x, 48, x, 55, 0x000000, A());
          for (int x = 36; x < 98; x += 12) vak(x, 56, x, 63, 0x000000, A());
          vak(30, 55, 97, 55, 0x000000, A());
        } else {
          float zak = zacht01(1.0f, 1.3f, t) - zacht01(d - 2.0f, d - 1.0f, t);
          float y = -62 + 62 * zak;
          spr(H_MEISJE, 34 + sinf(t * 1.6f) * 3, y, 4, A(), false, true);
        }
        break;
      }
      case HS_TENTAKEL: {  // 0 van onderen, 1 van beide zijkanten, 2 een reusachtige
        donker(130);
        int n_ = v == 2 ? 1 : 6;
        for (int n = 0; n < n_; n++) {
          float g = zacht01(0.2f + n * 0.2f, 3.0f + n * 0.2f, t) - zacht01(d - 1.6f, d, t);
          float lang = v == 2 ? 84 : 34 + H(n) % 18;
          for (int i = 0; i < (int)(lang * g); i++) {
            float f = i / lang, w = sinf(t * 3 + i * 0.16f + n * 1.7f) * (2 + f * 9);
            float x, y;
            if (v == 0) { x = 10 + n * 22 + w; y = 66 - i; }
            else if (v == 1) { x = n < 3 ? i - 2 : 129 - i; y = 10 + (n % 3) * 22 + w; }
            else { x = 20 + i + w * 0.4f; y = 72 - sinf(f * 2.6f) * 56 + w; }
            float r = (v == 2 ? 9.0f : 4.0f) * (1 - f) + 0.7f;
            uint32_t k = v == 0 ? 0x32B464 : v == 1 ? 0xC83C8C : 0x8C32DC;
            rond(x, y, r, k, A());
            if (i % 6 == 3 && r > 1.8f) px((int)x, (int)y, 0xFFC8DC, A());
          }
        }
        break;
      }
      case HS_KRUIP: {  // 0 kakkerlakken, 1 wormen, 2 een duizendpoot
        donker(70);
        if (v == 0) {
          for (int n = 0; n < 24; n++) {
            float w = t - (H(n) % 25) / 10.0f;
            if (w < 0) continue;
            bool links = H(n + 1) & 1;
            float x = -8 + w * (24 + H(n + 2) % 30) + sinf(w * 6 + n) * 3;
            float y = 2 + H(n + 3) % 56 + sinf(w * 4 + n * 2) * 4;
            spr(H_TOR, links ? 128 - x : x, y, 1 + (n % 7 == 0), A(), links);
          }
        } else if (v == 1) {
          for (int n = 0; n < 12; n++) {
            float x0 = 6 + (n * 31) % 116, g = zacht01(n * 0.2f, 2 + n * 0.2f, t);
            for (int i = 0; i < 12; i++) {
              float f = i + t * 7;
              float x = x0 + sinf(f * 0.55f + n) * 4, y = 66 - g * (8 + (H(n) % 36)) - (t - 2 > 0 ? (t - 2) * 2 : 0) + i * 1.6f;
              rond(x, y, i == 0 ? 2.0f : 1.4f, i % 2 ? 0xFF96A0 : 0xD25A6E, A());
            }
          }
        } else {
          float kop = -10 + t * 30;
          for (int i = 34; i >= 0; i--) {
            float x = kop - i * 3.2f;
            float ronde = x < 140 ? 0 : 1;
            float xx = ronde ? 280 - x : x, y = (ronde ? 46 : 18) + sinf(x * 0.07f) * 12;
            if (xx < -8 || xx > 136) continue;
            float poot = sinf(t * 16 + i * 1.3f) * 2;
            lijn(xx - 1 + poot, y - 6, xx, y, 0xFFB400, A());
            lijn(xx, y, xx + 1 - poot, y + 6, 0xFFB400, A());
            rond(xx, y, i ? 2.4f : 4.0f, i ? 0xC83200 : 0xFF1400, A());
            if (!i) { px((int)xx + 2, (int)y - 2, 0xFFFF00, A()); px((int)xx + 2, (int)y + 1, 0xFFFF00, A()); }
          }
        }
        break;
      }
      case HS_HEKS: {  // 0 langs de maan, 1 lachend en vlak langs
        donker(200);
        if (v == 0) {
          maan(64, 26, 19, 0xFFF0B4);
          spr(H_HEKS, -40 + t / d * 175, 26 - sinf(t / d * 3.14f) * 14, 2, A(), false, false, 0x6E32A0);
        } else {
          float x = 132 - t / d * 200;
          spr(H_HEKS, x, 18 + sinf(t * 4) * 6, 3, A(), true);
          if (t > 2 && fmodf(t, 0.6f) < 0.45f) schrift(2, 2, 0x64FF32, 1, false);
        }
        break;
      }
      case HS_WOLF: {  // 0 huilende wolf op de rots voor de maan, 1 weerwolfkop komt dichterbij
        donker(225);
        if (v == 0) {
          maan(64, 27, 26, 0xFFE6B4);
          for (int x = 20; x < 110; x++) vak(x, 45 + abs(x - 64) / 3, x, 63, 0x46465A, A());  // rots
          spr(H_HUIL, 46, 14 - (t > 3 && t < 6 ? 1 : 0), 2, A());
          for (int n = 0; n < 3; n++) {
            float r = fmodf((t - 3) * 14 + n * 8, 24);
            if (t > 3 && t < 6)
              for (int i = -3; i <= 3; i++) px((int)(78 + cosf(-1.0f + i * 0.2f) * r), (int)(14 + sinf(-1.0f + i * 0.2f) * r), 0xFFFFFF, A((int)(230 - r * 9)));
          }
        } else {
          int s = t < 2.5f ? 2 : t < 4.5f ? 3 : 4;
          spr(H_WOLF, 64 - 7.5f * s + (t > 4.5f ? sinf(t * 60) * 1.5f : 0), 33 - 7.5f * s, s, A((int)(255 * zacht01(0.3f, 2.0f, t))));
        }
        break;
      }
      case HS_KIST: {  // 0 de kist kiert open en er kijkt iets, 1 er komt een hand uit
        donker(230);
        float open = zacht01(1.0f, 3.5f, t) - zacht01(d - 1.2f, d - 0.5f, t);
        int deksel = (int)(open * (v ? 30 : 16));
        for (int y = by_; y < by_ + BAND; y++) {
          if (y < 4 || y > 61) continue;
          int half = y < 20 ? 14 + (y - 4) / 2 : 22 - (y - 20) / 4;
          vak(64 - half, y, 64 + half, y, 0x000000, A());
          vak(64 - half + deksel, y, 64 + half + deksel, y, 0x8C501E, A());
          px(64 - half + deksel, y, 0xC88C46, A());
          px(64 + half + deksel, y, 0xC88C46, A());
        }
        vak(63 + deksel, 12, 65 + deksel, 34, 0xFFD200, A());
        vak(57 + deksel, 18, 71 + deksel, 20, 0xFFD200, A());
        if (deksel > 8 && !v && t > 3) {
          float o = fmodf(t, 1.7f) < 0.15f ? 0.05f : 1;
          if (deksel >= 12) { oog(46, 20, 4, 0xFF2800, o, 0, false); oog(56, 20, 4, 0xFF2800, o, 0, false); }
        }
        if (v && t > 3) spr(H_ZHAND, 42 - 30 * zacht01(3, 5, t), 18 + sinf(t * 7) * 2, 2, A());
        break;
      }
      case HS_POMPOEN: {  // 0 rolt voorbij, 1 een grote die opgloeit
        donker(170);
        if (v == 0) {
          for (int n = 0; n < 3; n++) spr(H_POMPOEN, -30 - n * 38 + t * 34, 40 - fabsf(sinf(t * 5 + n)) * 16, 2, A());
        } else {
          float g = zacht01(0.3f, 2.5f, t);
          rond(64, 36, 30 * g, 0xFF6400, A(60 + (int)(30 * sinf(t * 11))));
          spr(H_POMPOEN, 64 - 6.5f * 5, 66 - g * 58, 5, A());
          if (t > 4 && fmodf(t, 0.5f) < 0.25f) vak(45, 51, 83, 53, 0xFFFFB4, A(180));
        }
        break;
      }
      case HS_ZAKLAMP: {  // alles donker, een zaklamp zoekt... en vindt: 0 een spin, 1 een gezicht, 2 een gestalte, 3 BOE
        float vindt = zacht01(3.0f, 4.5f, t);
        float lx = 64 + (1 - vindt) * sinf(t * 2.1f) * 52 + vindt * 22 * (v & 1 ? -1 : 1), ly = 32 + (1 - vindt) * sinf(t * 3.3f) * 18;
        float r = 15 + vindt * 5;
        bool flits = t > 5.6f && t < 6.0f;
        int donk = A(255);
        for (int y = by_; y < by_ + BAND; y++)
          for (int x = 0; x < 128; x++) {
            float dx = x - lx, dy = y - ly, a = dx * dx + dy * dy;
            int dek = a < r * r ? (int)(90 * a / (r * r)) : 255;
            if (flits) dek = 255;
            band_[(y - by_) * 128 + x] = (uint32_t)(dek * donk / 255) << 24;
            if (a < r * r && !flits) licht(x, y, K(0xFFE6A0), A((int)(70 - 50 * a / (r * r))));
          }
        if (t < 3.6f || flits) break;
        float x = 64 + 22 * (v & 1 ? -1 : 1);
        if (v == 0) spr(H_SPIN, x - 19, 19, 3, A(), (int)(t * 7) & 1, false, 0xFFFFFF);
        else if (v == 1) spr(H_ZOMBIE, x - 15, 17, 2, A());
        else if (v == 2) spr(H_FIGUUR, x - 16, 4, 3, A(), false, false, 0x6E6E8C);
        else schrift(24, 2, 0xFF0000, 1, false);
        break;
      }
      case HS_RUIS: {  // de tv-ruis: 0 met een schedel, 1 met een gestalte, 2 het beeld scheurt en zegt ga weg
        float aan = zacht01(0.2f, 0.4f, t) - zacht01(d - 0.4f, d, t);
        uint32_t tik = (uint32_t)(t * 20);
        if (v < 2) {
          for (int y = by_; y < by_ + BAND; y++)
            for (int x = 0; x < 128; x += 2) {
              uint32_t g = H((int)(tik * 8192 + y * 64 + x / 2)) % 130;
              vak(x, y, x + 1, y, g * 0x010101u, (int)(230 * aan));
            }
          if (fmodf(t, 1.3f) > 0.7f && t > 1) {
            if (v == 0) spr(H_SCHEDEL, 45, 13, 3, A(235));
            else spr(H_FIGUUR, 48, 3, 3, A(245));
          }
        } else {
          donker(150);
          for (int n = 0; n < 7; n++) {
            uint32_t h = H((int)(tik / 2) * 31 + n);
            int y = h % 60, hoog = 1 + (h >> 8) % 5, x = (int)((h >> 12) % 90);
            vak(x, y, x + 20 + (h >> 20) % 60, y + hoog, (h & 1) ? 0x00DCFF : (h & 2) ? 0xFF0050 : 0xFFFFFF, A(150));
          }
          if (t > 1.2f && fmodf(t, 0.8f) < 0.6f) schrift(22 + (int)(H(tik) % 3), 3, 0xFF0000, 1, false);
        }
        break;
      }
      case HS_OOG: {  // 0 een reusachtig oog, 1 een kattenoog, 2 drie ogen
        donker(240);
        float open = zacht01(0.6f, 1.8f, t) - zacht01(d - 1.0f, d - 0.6f, t);
        if (t > 4.2f && t < 4.4f) open = 0.06f;
        float kijk = t < 2.2f ? 0 : t < 3.2f ? -1 : t < 4.2f ? 1 : t < 5.4f ? sinf(t * 17) * 0.4f : 0;
        if (v == 2) {
          oog(64, 16, 18, 0xFFE6E6, open, kijk, false);
          oog(26, 46, 18, 0xFFE6E6, zacht01(2, 2.6f, t) * open, -kijk, false);
          oog(102, 46, 18, 0xFFE6E6, zacht01(3, 3.6f, t) * open, kijk, false);
          break;
        }
        oog(64, 32, 58, v ? 0xC8DC00 : 0xFFF0F0, open, kijk * 0.6f, v == 1);
        if (!v && open > 0.6f) {
          float ix = 64 + kijk * 0.6f * 26;
          rond(ix, 32, 17, 0xB40000, A());
          rond(ix, 32, 8, 0x000000, A());
          rond(ix - 5, 27, 2, 0xFFFFFF, A());
          for (int n = 0; n < 8; n++) lijn(n < 4 ? 8 : 120, 14 + (n % 4) * 12, ix + (n < 4 ? -19 : 19), 26 + (n % 4) * 4, 0xDC1414, A(190));
        }
        break;
      }
      case HS_BEK: {  // een muil vol tanden bijt het beeld dicht: 0 van boven en onder, 1 een happende bek van rechts
        if (v == 0) {
          float toe = zacht01(0.4f, 2.0f, t) * 0.55f + zacht01(2.6f, 2.75f, t) * 0.45f - zacht01(d - 0.8f, d - 0.1f, t);
          int h = (int)(toe * 33);
          for (int x = 0; x < 128; x++) {
            int tand = 10 - abs(x % 16 - 8) * 5 / 4, tand2 = 10 - abs((x + 8) % 16 - 8) * 5 / 4;
            vak(x, 0, x, h - 6, 0x8C0000, 255);
            vak(x, h - 5, x, h - 6 + tand, 0xF0F0DC, 255);
            vak(x, 69 - h, x, 63, 0x8C0000, 255);
            vak(x, 69 - h - tand2, x, 68 - h, 0xF0F0DC, 255);
          }
        } else {
          float x = 132 - zacht01(0.3f, 2.5f, t) * 90 - zacht01(3.0f, 3.2f, t) * 30 + zacht01(3.6f, d, t) * 140;
          float gaap = t < 3.0f ? 24 : 24 * (1 - zacht01(3.0f, 3.2f, t));
          for (int i = 0; i < 100; i++) {
            float xx = x + i;
            if (xx > 127) break;
            int rand_ = (int)(gaap * (i < 50 ? 0.4f + i / 83.0f : 1));
            int tand = 6 - abs(i % 10 - 5);
            vak((int)xx, 32 - rand_ - 14, (int)xx, 32 - rand_, 0x326E28, A());
            vak((int)xx, 33 - rand_, (int)xx, 33 - rand_ + tand, 0xF0F0DC, A());
            vak((int)xx, 32 + rand_, (int)xx, 46 + rand_, 0x326E28, A());
            vak((int)xx, 31 + rand_ - tand, (int)xx, 31 + rand_, 0xF0F0DC, A());
          }
          oog(x + 42, 32 - gaap - 12, 6, 0xFFDC00, 1, -1, true);
        }
        break;
      }
      case HS_BALLON: {  // 0 een rode ballon zweeft langzaam voorbij, 1 en daarachter zit de clown
        donker(175);
        float x = v ? 64 : -10 + t / d * 148, y = v ? 70 - zacht01(0, 2.5f, t) * 48 : 20 + sinf(t * 1.7f) * 6;
        if (v && t > 4.5f) { x = 64 + zacht01(4.5f, 5.3f, t) * 46; }
        if (v && t > 5) spr(H_CLOWN, 34, 64 - zacht01(5, 5.3f, t) * 52, 4, A());
        for (int s = 0; s < 20; s++) px((int)(x + sinf(t * 3 + s * 0.4f) * 2), (int)y + 11 + s, 0xC8C8C8, A());
        rond(x, y, 9, 0xF00000, A());
        rond(x, y - 2, 8, 0xF00000, A());
        rond(x, y + 10, 1.6f, 0xF00000, A());
        rond(x - 3, y - 5, 2, 0xFFDCDC, A());
        break;
      }
      case HS_GLUUR: {  // een monster gluurt over de rand: 0 links, 1 rechts, 2 van boven, 3 van onderen
        donker(100);
        float in = zacht01(0.5f, 2.2f, t) - zacht01(d - 1.0f, d - 0.7f, t);
        float knik = t > 3 && t < 4.6f ? sinf(t * 8) * 2 : 0;
        if (v == 0) spr(H_MONSTER, -51 + in * 37, 12 + knik, 3, A());
        else if (v == 1) spr(H_MONSTER, 128 - in * 37, 14 + knik, 3, A(), true, false, 0xFF000000u);
        else if (v == 2) spr(H_MONSTER, 38 + knik, -36 + in * 33, 3, A(), false, true);
        else {
          spr(H_MONSTER, 38, 64 - in * 33 + knik, 3, A());
          for (int n = 0; n < 2; n++)
            for (int f = 0; f < 3; f++) vak(20 + n * 80 + f * 5, 64 - (int)(in * 12), 22 + n * 80 + f * 5, 63, 0xA032E6, A());
        }
        break;
      }
      case HS_RAAF: {  // 0 een raaf landt en staart je aan, 1 een hele zwerm kraaien
        donker(140);
        if (v == 0) {
          float l = zacht01(0.3f, 2.3f, t), weg = zacht01(d - 1.3f, d, t);
          float x = 130 - l * 80 - weg * 90, y = -16 + l * 44 - weg * 50;
          vak(30, 52, 98, 53, 0x8C5A28, A());
          bool flap = (l < 1 || weg > 0) && ((int)(t * 9) & 1);
          spr(H_RAAF, x, y, 3, A(), !(t > 3.6f && t < 5));
          if (flap) { lijn(x + 14, y + 10, x + 4, y - 4, 0x78788C, A(), 2); lijn(x + 20, y + 10, x + 30, y - 4, 0x78788C, A(), 2); }
        } else {
          for (int n = 0; n < 18; n++) {
            float x = 134 + H(n) % 90 - t * (40 + n % 5 * 7), y = 2 + H(n + 5) % 52 + sinf(t * 5 + n) * 3;
            spr(H_RAAF, x, y, 1 + (n % 6 == 0), A(), true);
            if (((int)(t * 8) + n) & 1) lijn(x + 5, y + 3, x + 2, y - 2, 0x78788C, A());
          }
        }
        break;
      }
    }
  }
};

// ===================================================================== wanneer
// Elk uur van 00:00 tot 04:00 wordt vooraf bepaald: 1, 2 of 3 keer, op willekeurige momenten verspreid over dat uur. Wat al
// geweest is staat in het geheugen, zodat een herstart er niet meer dan drie van maakt.
#define HORROR_TOT_UUR 4
Horror horrorEff;

struct HorrorStand {
  bool geladen = false;
  long uur = -1;                 // datum*100+uur van het plan
  uint8_t aantal = 0, gedaan = 0;
  int volgende = -1;             // seconde binnen het uur, -1 = nog kiezen
  uint8_t plek = 0, stap = 1, begin = 0;  // de volgorde van de 100: (begin + plek*stap) % 100
  uint32_t start = 0;            // millis waarop het lopende moment begon
  bool telt = false;             // het lopende moment hoort bij het plan
} hz;

void horrorLaad() {
  if (hz.geladen) return;
  hz.geladen = true;
  Preferences p;
  if (!p.begin("horror", true)) return;
  hz.uur = p.getInt("uur", -1);
  hz.aantal = p.getUChar("n", 0);
  hz.gedaan = p.getUChar("gd", 0);
  hz.plek = p.getUChar("pl", 0);
  hz.stap = p.getUChar("st", 1);
  hz.begin = p.getUChar("bg", 0);
  p.end();
}
void horrorBewaar() {
  Preferences p;
  if (!p.begin("horror", false)) { opslagCheck(0); return; }
  opslagCheck(p.putInt("uur", hz.uur));
  opslagCheck(p.putUChar("n", hz.aantal));
  opslagCheck(p.putUChar("gd", hz.gedaan));
  opslagCheck(p.putUChar("pl", hz.plek));
  opslagCheck(p.putUChar("st", hz.stap));
  opslagCheck(p.putUChar("bg", hz.begin));
  p.end();
}
uint8_t horrorVolgendeNummer() {
  if (hz.plek >= H_VAR_TOTAAL || (hz.plek == 0 && hz.stap == 1)) {  // nieuwe ronde, nieuwe volgorde
    static const uint8_t STAP[12] = {37, 41, 43, 47, 49, 51, 53, 57, 59, 61, 63, 67};  // geen deler gemeen met 100
    hz.plek = 0;
    hz.stap = STAP[esp_random() % 12];
    hz.begin = esp_random() % H_VAR_TOTAAL;
  }
  return (hz.begin + hz.plek++ * hz.stap) % H_VAR_TOTAAL;
}

bool horrorLoopt() { return effectAan && effNu == &horrorEff; }

bool horrorStart(uint8_t nummer) {
  if (vuurEff.actief() || ramVrij() < 22000) return false;
  stopEffect();
  yukiStop();
  effNu = &horrorEff;
  effectAan = horrorEff.start(nummer, nachtRoodNu()) && laagKlaarzetten();
  if (!effectAan) stopEffect();
  return effectAan;
}

// Mag er nu iets over dit beeld? Nooit over een melding, noodmelding, wifi-scherm of feest.
bool horrorMag(Inhoud in) {
  return in == S_RUST || in == S_BERICHT || in == S_MUZIEK || in == S_TEKENING || in == S_KAART;
}

// Elke ronde van loop(), met wat er op het scherm komt
void horrorStap(uint32_t nu, Inhoud in) {
  if (aftelNu()) { if (horrorLoopt()) stopEffect(); return; }  // niets engs tijdens het aftellen (5.81)
  if (horrorLoopt()) {
    if (!horrorMag(in) || (!inst.horror && hz.telt)) {
      if (hz.telt && hz.gedaan && verstreken(nu, hz.start) < 3000) { hz.gedaan--; horrorBewaar(); }  // bijna niets gezien: telt niet
      stopEffect();
    }
    return;
  }
  static uint32_t vorige = 0;
  if (nu - vorige < 1000) return;
  vorige = nu;
  if (!inst.horror) return;
  TijdNu t = tijdNu();
  if (!t.ok || t.uur >= HORROR_TOT_UUR) return;
  horrorLaad();
  long uur = datumGetal(t) * 100L + t.uur;
  int sec = t.min * 60 + t.sec;
  if (uur != hz.uur) {
    hz.uur = uur;
    hz.aantal = 1 + esp_random() % 3;
    hz.gedaan = 0;
    hz.volgende = -1;
    horrorBewaar();
  }
  if (hz.gedaan >= hz.aantal) return;
  if (hz.volgende < 0) {  // de rest van het uur eerlijk verdelen over wat nog komt
    int vak = (3570 - sec) / (hz.aantal - hz.gedaan);
    hz.volgende = vak > 90 ? sec + 30 + (int)(esp_random() % (vak - 60)) : sec;
  }
  if (sec < hz.volgende || effectAan || !horrorMag(in)) return;
  uint8_t plek = hz.plek, stap = hz.stap, begin = hz.begin;
  if (!horrorStart(horrorVolgendeNummer())) { hz.plek = plek; hz.stap = stap; hz.begin = begin; return; }  // later nog eens
  hz.start = nu;
  hz.telt = true;
  hz.gedaan++;
  hz.volgende = -1;
  horrorBewaar();
}

// ===================================================================== app
// POST /api/horror : laat er nu een zien (knop in de app). n=0..99 kiest welke.
void apiHorror() {
  if (heeftHuidig || noodToon >= 0 || feestTot) { stuurFout("het scherm is nu bezet"); return; }
  horrorLaad();
  bool gekozen = server.hasArg("n");
  int n = gekozen ? argGetal("n", 0, H_VAR_TOTAAL - 1, 0) : horrorVolgendeNummer();
  if (!horrorStart(n)) { stuurFout("geen geheugen vrij"); return; }
  hz.telt = false;
  if (!gekozen) horrorBewaar();
  stuurOk();
}
const Route ROUTES5[] = {
  {"/api/horror", HTTP_POST, apiHorror, nullptr},
};
void horrorRoutes() { zetRoutes(server, ROUTES5); }
