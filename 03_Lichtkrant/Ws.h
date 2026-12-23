// Ws.h - heel kleine WebSocket-server voor de spellen (versie 5.52). Een WebSocket is een verbinding die open blijft: een tik op je
// telefoon is dan binnen een paar honderdsten op de lichtkrant. Via de gewone webserver moet elke tik een nieuwe verbinding maken.
// Draait alleen zolang er een spel aan staat, op poort 81, met hooguit drie verbindingen (twee spelers, en een plek voor een telefoon die net opnieuw verbindt). Berichten zijn korte teksten (tot 125 tekens).
// Alles gebeurt in loop() en wacht nergens op. SERVER en KLANT zijn WiFiServer en WiFiClient; op de computer een namaakversie.
#pragma once
#include <stdint.h>
#include <string.h>
#include <new>

// SHA-1 (alleen nodig voor de begroeting van een WebSocket, niet voor beveiliging)
static void wsSha1(const uint8_t *d, size_t n, uint8_t uit[20]) {
  uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
  uint8_t b[64];
  size_t totaal = n, plek = 0;
  bool een = false, klaar = false;
  while (!klaar) {
    size_t k = n - plek < 64 ? n - plek : 64;
    memcpy(b, d + plek, k);
    plek += k;
    if (k < 64) {
      memset(b + k, 0, 64 - k);
      if (!een) { b[k] = 0x80; een = true; }
      if (k < 56) {
        uint64_t bits = (uint64_t)totaal * 8;
        for (int i = 0; i < 8; i++) b[63 - i] = (uint8_t)(bits >> (8 * i));
        klaar = true;
      }  // anders past de lengte er niet meer bij: die komt in het volgende blok
    }
    uint32_t w[80];
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)b[i * 4] << 24 | (uint32_t)b[i * 4 + 1] << 16 | (uint32_t)b[i * 4 + 2] << 8 | b[i * 4 + 3];
    for (int i = 16; i < 80; i++) { uint32_t x = w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16]; w[i] = x << 1 | x >> 31; }
    uint32_t a = h[0], bb = h[1], c = h[2], dd = h[3], e = h[4];
    for (int i = 0; i < 80; i++) {
      uint32_t f, kk;
      if (i < 20) { f = (bb & c) | (~bb & dd); kk = 0x5A827999; }
      else if (i < 40) { f = bb ^ c ^ dd; kk = 0x6ED9EBA1; }
      else if (i < 60) { f = (bb & c) | (bb & dd) | (c & dd); kk = 0x8F1BBCDC; }
      else { f = bb ^ c ^ dd; kk = 0xCA62C1D6; }
      uint32_t t = (a << 5 | a >> 27) + f + e + kk + w[i];
      e = dd; dd = c; c = bb << 30 | bb >> 2; bb = a; a = t;
    }
    h[0] += a; h[1] += bb; h[2] += c; h[3] += dd; h[4] += e;
  }
  for (int i = 0; i < 20; i++) uit[i] = (uint8_t)(h[i / 4] >> (24 - 8 * (i % 4)));
}
// Antwoord op de sleutel van de telefoon: base64(sha1(sleutel + vaste tekst)); uit is 29 tekens groot
static void wsAntwoord(const char *sleutel, char *uit) {
  char s[96];
  size_t n = strlen(sleutel);
  if (n > 48) n = 48;
  memcpy(s, sleutel, n);
  strcpy(s + n, "258EAFA5-E914-47DA-95CA-C5AB0DC85B11");
  uint8_t h[21];
  wsSha1((const uint8_t *)s, strlen(s), h);
  h[20] = 0;
  static const char A[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  int j = 0;
  for (int i = 0; i < 21; i += 3) {
    uint32_t v = (uint32_t)h[i] << 16 | (uint32_t)h[i + 1] << 8 | h[i + 2];
    uit[j++] = A[v >> 18 & 63]; uit[j++] = A[v >> 12 & 63]; uit[j++] = A[v >> 6 & 63]; uit[j++] = A[v & 63];
  }
  uit[27] = '=';
  uit[28] = 0;
}

#define WS_MAX 3
template <class SERVER, class KLANT> class WsServer {
 public:
  typedef void (*Bericht)(int wie, const char *tekst);  // tekst "" = net verbonden, nullptr = weg
  explicit WsServer(uint16_t poort) : srv_(poort) {}
  ~WsServer() { stop(); }
  void begin(Bericht b, uint32_t nu) { bij_ = b; nu_ = nu; srv_.begin(); srv_.setNoDelay(true); }
  void stop() {
    for (int i = 0; i < WS_MAX; i++) if (k_[i].stand) { if (k_[i].stand == 2) rauw(i, "\x88\x00", 2); k_[i].c.stop(); k_[i].stand = 0; }
    srv_.end();
  }
  bool er(int i) const { return i >= 0 && i < WS_MAX && k_[i].stand == 2; }
  int aantal() const { int n = 0; for (int i = 0; i < WS_MAX; i++) n += er(i); return n; }
  uint32_t laatst(int i) const { return k_[i].laatst; }

  void stap(uint32_t nu) {
    nu_ = nu;
    KLANT nieuw = srv_.accept();
    if (nieuw) {
      int vrij = -1;
      for (int i = 0; i < WS_MAX; i++) if (!k_[i].stand) { vrij = i; break; }
      if (vrij < 0) nieuw.stop();
      else {
        nieuw.setNoDelay(true);
        k_[vrij] = Klant();
        k_[vrij].c = nieuw;
        k_[vrij].stand = 1;
        k_[vrij].laatst = nu;
      }
    }
    for (int i = 0; i < WS_MAX; i++) {
      Klant &k = k_[i];
      if (!k.stand) continue;
      int n = k.c.available();
      if (n <= 0) {
        // telefoon weg of in slaap: de pagina stuurt elke 2 s een teken van leven
        if (!k.c.connected() || nu - k.laatst > (k.stand == 1 ? 3000u : 9000u)) weg(i);
        continue;
      }
      uint8_t b[128];
      if (n > (int)sizeof(b)) n = sizeof(b);
      n = k.c.read(b, n);
      for (int j = 0; j < n && k.stand; j++) {
        if (k.stand == 1) groet(i, (char)b[j]);
        else frame(i, b[j]);
      }
    }
  }
  bool stuur(int i, const char *tekst) {
    if (!er(i)) return false;
    size_t n = strlen(tekst);
    if (n > 125) n = 125;
    char b[128];
    b[0] = (char)0x81;
    b[1] = (char)n;
    memcpy(b + 2, tekst, n);
    return rauw(i, b, n + 2);
  }
  void iedereen(const char *tekst) { for (int i = 0; i < WS_MAX; i++) stuur(i, tekst); }

 private:
  struct Klant {
    KLANT c;
    uint8_t stand = 0;     // 0 vrij, 1 begroeting, 2 open
    uint32_t laatst = 0;
    char r[72];            // regel van de begroeting of inhoud van een bericht
    uint8_t rl = 0;
    char sleutel[32] = "";
    uint16_t gelezen = 0;
    uint8_t fs = 0, op = 0, len = 0, mi = 0;
    uint8_t masker[4];
  } k_[WS_MAX];
  SERVER srv_;
  Bericht bij_ = nullptr;
  uint32_t nu_ = 0;

  // Sturen zonder te wachten: is de wifi zo traag dat de buffer vol zit, dan valt dit bericht weg in plaats van dat het beeld stilstaat
  bool rauw(int i, const char *b, size_t n) {
    int fd = k_[i].c.fd();
    return fd >= 0 && send(fd, b, n, MSG_DONTWAIT) == (int)n;
  }
  void weg(int i) {
    bool was = k_[i].stand == 2;
    k_[i].c.stop();
    k_[i].stand = 0;
    if (was && bij_) bij_(i, nullptr);
  }
  static bool gelijk(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) if ((a[i] | 32) != (b[i] | 32)) return false;
    return true;
  }
  void groet(int i, char c) {
    Klant &k = k_[i];
    if (++k.gelezen > 2500) { weg(i); return; }
    if (c != '\n') { if (c != '\r' && k.rl < sizeof(k.r) - 1) k.r[k.rl++] = c; return; }
    k.r[k.rl] = 0;
    if (k.rl) {
      if (k.rl > 18 && gelijk(k.r, "sec-websocket-key:", 18)) {
        const char *p = k.r + 18;
        while (*p == ' ') p++;
        strncpy(k.sleutel, p, sizeof(k.sleutel) - 1);
      }
      k.rl = 0;
      return;
    }
    if (!k.sleutel[0]) { rauw(i, "HTTP/1.1 400 Bad Request\r\nConnection: close\r\n\r\n", 47); weg(i); return; }
    char a[32], h[160];
    wsAntwoord(k.sleutel, a);
    strcpy(h, "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ");
    strcat(h, a);
    strcat(h, "\r\n\r\n");
    if (!rauw(i, h, strlen(h))) { weg(i); return; }
    k.stand = 2;
    k.fs = 0;
    k.rl = 0;
    k.laatst = nu_;
    if (bij_) bij_(i, "");
  }
  void frame(int i, uint8_t c) {
    Klant &k = k_[i];
    switch (k.fs) {
      case 0: k.op = c & 15; k.fs = (c & 0x80) ? 1 : 9; if (k.fs == 9) weg(i); return;  // stukjes van een lang bericht gebruiken we niet
      case 1:
        k.len = c & 127;
        if (!(c & 128) || k.len >= sizeof(k.r)) { weg(i); return; }  // een telefoon stuurt altijd met masker, en onze berichten zijn kort
        k.fs = 2;
        k.mi = 0;
        return;
      case 2:
        k.masker[k.mi++] = c;
        if (k.mi < 4) return;
        k.fs = 3;
        k.rl = 0;
        if (!k.len) klaar(i);
        return;
      case 3:
        k.r[k.rl] = (char)(c ^ k.masker[k.rl & 3]);
        k.rl++;
        if (k.rl >= k.len) klaar(i);
        return;
    }
  }
  void klaar(int i) {
    Klant &k = k_[i];
    k.r[k.rl] = 0;
    k.fs = 0;
    k.laatst = nu_;
    if (k.op == 8) { rauw(i, "\x88\x00", 2); weg(i); return; }
    if (k.op == 9) { char p[80]; p[0] = (char)0x8A; p[1] = (char)k.rl; memcpy(p + 2, k.r, k.rl); rauw(i, p, k.rl + 2); return; }
    if (k.op == 1 && k.rl && bij_) bij_(i, k.r);
  }
};
