// Geheugen (versie 5.51). De crash "abort" in de feed-taak kwam door geheugentekort bij het opzetten van een beveiligde
// (TLS) verbinding. De oude meter (ESP.getFreeHeap) telt ook geheugen mee dat alleen per 4 bytes te gebruiken is en dus
// nergens voor dient; hier wordt alleen het bruikbare geheugen (MALLOC_CAP_8BIT) geteld.
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <lwip/tcpip.h>
#include <lwip/priv/tcp_priv.h>
#define MBEDTLS_ALLOW_PRIVATE_ACCESS  // voor ssl->out_buf, zie hieronder
#include <mbedtls/ssl.h>
#include "Geheugen.h"

volatile bool tlsAlles = false;    // tijdens het bijwerken mag TLS alles gebruiken
volatile uint32_t tlsGeweigerd = 0;

size_t ramVrij() { return heap_caps_get_free_size(MALLOC_CAP_8BIT); }
size_t ramMin() { return heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT); }
size_t ramBlok() { return heap_caps_get_largest_free_block(MALLOC_CAP_8BIT); }

// Beveiligde verbindingen laten altijd een reserve over voor wifi en netwerk; anders mislukt de verbinding netjes.
// Werkt via de linkeroptie -Wl,--wrap=esp_mbedtls_mem_calloc (zie .github/workflows/bouw.yml).
static const size_t TLS_RESERVE = 6000;
extern "C" void *__real_esp_mbedtls_mem_calloc(size_t n, size_t maat) __attribute__((weak));
// Zuinige beveiligde verbinding (5.57). De bibliotheek pakt voor elke verbinding twee buffers van 16,7 kB: één om te ontvangen (die is
// nodig, een server mag zulke grote stukken sturen) en één om te verzenden. Wij verzenden nooit meer dan een kilobyte of twee. Met
// Spotify erbij was er daardoor bijna 60 kB nodig en die is er niet: de verbinding mislukte altijd. Daarom krijgt de verzendbuffer hier
// 2,6 kB. mbedtls_ssl_conf_max_frag_len zorgt dat de bibliotheek er zelf nooit meer dan 2048 bytes tegelijk in zet.
static const size_t TLS_UIT = 2048 + 512;  // inhoud + kop, iv en controlegetal (hooguit 333 bytes)
static volatile TaskHandle_t tlsZetTaak = nullptr;
static volatile uint32_t tlsSinds = 0;     // sinds wanneer er een beveiligde verbinding open is (0 = geen)
static volatile size_t tlsGroot = 0;       // de eerste grote buffer binnen mbedtls_ssl_setup is de ontvangstbuffer, de tweede de verzendbuffer
// Sneller opnieuw verbinden (5.57.1). Bij elke verbinding met Spotify rekende de ESP32 opnieuw alle sleutels en certificaten na. Een server
// geeft na de eerste keer een "kaartje" mee: laat je dat de volgende keer zien, dan mag je meteen door. Dat scheelt het meeste rekenwerk
// en een paar kB. Alleen voor de twee adressen waar we om de paar seconden komen, en hooguit een uur: daarna wordt het certificaat weer
// helemaal nagekeken. Weigert de server het kaartje, dan gaat de bibliotheek vanzelf over op de gewone, volledige controle.
struct TlsBewaard { char host[40]; mbedtls_ssl_session s; uint32_t sinds; bool vol; };
static TlsBewaard tlsBewaard[2];
static const uint32_t TLS_BEWAAR_MS = 3600000UL;
volatile uint32_t tlsHervat = 0;
static bool eindigtOp(const char *s, const char *e) {
  size_t n = strlen(s), m = strlen(e);
  return n > m && !strcmp(s + n - m, e);
}
static TlsBewaard *tlsVak(const mbedtls_ssl_context *ssl) {  // nullptr = van dit adres onthouden we niets
  const char *h = ssl ? ssl->hostname : nullptr;
  if (!h || strlen(h) >= sizeof(tlsBewaard[0].host)) return nullptr;
  if (!strcmp(h, "api.spotify.com")) return &tlsBewaard[0];
  if (eindigtOp(h, ".scdn.co") || eindigtOp(h, ".spotifycdn.com")) return &tlsBewaard[1];
  return nullptr;
}
static void tlsVergeet(TlsBewaard &b) {
  if (b.vol) mbedtls_ssl_session_free(&b.s);
  b.vol = false;
}
extern "C" int __real_mbedtls_ssl_handshake(mbedtls_ssl_context *ssl) __attribute__((weak));
extern "C" int __wrap_mbedtls_ssl_handshake(mbedtls_ssl_context *ssl) {
  int r = __real_mbedtls_ssl_handshake(ssl);
  if (r == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE) return r;  // nog bezig
  TlsBewaard *b = tlsVak(ssl);
  if (!b) return r;
  if (r || mbedtls_ssl_get_verify_result(ssl)) { tlsVergeet(*b); return r; }  // mislukt: de volgende keer weer helemaal van voren af aan
  bool hervat = b->vol && ssl->session && !strcmp(b->host, ssl->hostname) && !memcmp(ssl->session->master, b->s.master, sizeof(b->s.master));
  uint32_t sinds = hervat ? b->sinds : millis();
  if (hervat) tlsHervat = tlsHervat + 1;
  tlsVergeet(*b);
  mbedtls_ssl_session_init(&b->s);
  if (mbedtls_ssl_get_session(ssl, &b->s)) { mbedtls_ssl_session_free(&b->s); return r; }
  strcpy(b->host, ssl->hostname);
  b->sinds = sinds;
  b->vol = true;
  return r;
}
extern "C" int __real_mbedtls_ssl_setup(mbedtls_ssl_context *ssl, const mbedtls_ssl_config *conf) __attribute__((weak));
extern "C" int __wrap_mbedtls_ssl_setup(mbedtls_ssl_context *ssl, const mbedtls_ssl_config *conf) {
  bool zuinig = mbedtls_ssl_conf_max_frag_len(const_cast<mbedtls_ssl_config *>(conf), MBEDTLS_SSL_MAX_FRAG_LEN_2048) == 0;
  tlsGroot = 0;
  tlsZetTaak = zuinig ? xTaskGetCurrentTaskHandle() : nullptr;
  int r = __real_mbedtls_ssl_setup(ssl, conf);
  tlsZetTaak = nullptr;
  tlsSinds = millis() | 1;
  if (!r && heap_caps_get_allocated_size(ssl->in_buf) < MBEDTLS_SSL_IN_CONTENT_LEN) return MBEDTLS_ERR_SSL_ALLOC_FAILED;  // kan niet; dan liever geen verbinding
  TlsBewaard *b = r ? nullptr : tlsVak(ssl);
  if (b && b->vol) {
    if (strcmp(b->host, ssl->hostname) || millis() - b->sinds > TLS_BEWAAR_MS) tlsVergeet(*b);
    else mbedtls_ssl_set_session(ssl, &b->s);  // lukt dit niet, dan wordt het gewoon een volledige verbinding
  }
  return r;
}
extern "C" void __real_mbedtls_ssl_free(mbedtls_ssl_context *ssl) __attribute__((weak));
extern "C" void __wrap_mbedtls_ssl_free(mbedtls_ssl_context *ssl) {
  // de bibliotheek wist de volle 16,7 kB voordat hij hem vrijgeeft: een kleine buffer dus zelf wissen en vrijgeven
  size_t m = ssl && ssl->out_buf ? heap_caps_get_allocated_size(ssl->out_buf) : 0;
  if (m) tlsSinds = 0;
  if (m && m < MBEDTLS_SSL_OUT_CONTENT_LEN) {
    memset(ssl->out_buf, 0, TLS_UIT);
    heap_caps_free(ssl->out_buf);
    ssl->out_buf = nullptr;
  }
  __real_mbedtls_ssl_free(ssl);
}
bool tlsKrap() {
  uint32_t s = tlsSinds;
  return s && ramVrij() < 26000 && millis() - s < 8000;
}
extern "C" void *__wrap_esp_mbedtls_mem_calloc(size_t n, size_t maat) {
  if (n * maat > MBEDTLS_SSL_OUT_CONTENT_LEN && tlsZetTaak && tlsZetTaak == xTaskGetCurrentTaskHandle()) {
    if (tlsGroot) { n = 1; maat = TLS_UIT; }
    tlsGroot = 1;
  }
  if (!tlsAlles && ramVrij() < n * maat + TLS_RESERVE) {
    tlsGeweigerd = tlsGeweigerd + 1;
    return nullptr;
  }
  return __real_esp_mbedtls_mem_calloc(n, maat);
}

uint32_t *woordPak(size_t bytes, bool ookGewoon) {
  bytes = (bytes + 3) & ~(size_t)3;
  uint32_t *p = (uint32_t *)heap_caps_malloc(bytes, MALLOC_CAP_32BIT | MALLOC_CAP_EXEC);
  if (!p && ookGewoon) p = (uint32_t *)heap_caps_malloc(bytes, MALLOC_CAP_32BIT);
  if (p) for (size_t i = 0; i < bytes / 4; i++) ((volatile uint32_t *)p)[i] = 0;
  return p;
}

// Valt een telefoon weg terwijl hij de app laadt (scherm uit, buiten bereik), dan blijft lwIP het laatste stuk minutenlang opnieuw
// versturen en houdt daar per verbinding tot 6 kB voor vast. Een paar van die verbindingen maakten het geheugen op: herstart
// "geheugen op" (26 dec). Hier: na een paar vergeefse pogingen (10 tot 20 s) weg ermee, en bij krap geheugen al eerder.
volatile uint32_t dodeVerbindingen = 0;
void ruimDodeVerbindingen(bool nu) {
  unsigned grens = nu || ramVrij() < 25000 ? 2 : 4;
  LOCK_TCPIP_CORE();
  for (int ronde = 0; ronde < 16; ronde++) {
    struct tcp_pcb *p = tcp_active_pcbs;
    while (p && !((p->local_port == 80 || p->local_port == 81) && (p->nrtx >= grens || p->persist_probe >= grens))) p = p->next;
    if (!p) break;
    tcp_abort(p);
    dodeVerbindingen = dodeVerbindingen + 1;
  }
  UNLOCK_TCPIP_CORE();
}

// Hoeveel bytes staan er voor deze telefoon klaar die hij nog niet heeft bevestigd? Elke verbinding mag er tot 5,7 kB vasthouden. (5.61)
size_t webOnderweg(uint32_t ip, uint16_t poort) {
  size_t n = 0;
  LOCK_TCPIP_CORE();
  for (struct tcp_pcb *p = tcp_active_pcbs; p; p = p->next)
    if (p->local_port == 80 && p->remote_port == poort && ip_2_ip4(&p->remote_ip)->addr == ip) { n = TCP_SND_BUF - p->snd_buf; break; }
  UNLOCK_TCPIP_CORE();
  return n;
}
