// Geheugen (versie 5.51). De crash "abort" in de feed-taak kwam door geheugentekort bij het opzetten van een beveiligde
// (TLS) verbinding. De oude meter (ESP.getFreeHeap) telt ook geheugen mee dat alleen per 4 bytes te gebruiken is en dus
// nergens voor dient; hier wordt alleen het bruikbare geheugen (MALLOC_CAP_8BIT) geteld.
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <lwip/tcpip.h>
#include <lwip/priv/tcp_priv.h>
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
extern "C" void *__wrap_esp_mbedtls_mem_calloc(size_t n, size_t maat) {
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
