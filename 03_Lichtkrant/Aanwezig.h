// Aanwezig.h - is de telefoon op de wifi (versie 5.62)? Een iPhone die ligt te slapen laat geen verbinding toe, maar
// antwoordt wel op de vraag "wie heeft dit adres?" (ARP). Daarom vragen we dat, en onthouden we ook zijn MAC-adres:
// krijgt hij van de router een ander IP-adres, dan vinden we hem daaraan terug.
#pragma once
#include <lwip/etharp.h>
#include <lwip/netif.h>
#include <esp_netif.h>
#include <string.h>

struct ArpWerk { uint32_t ip; uint8_t mac[6]; uint8_t wat; bool gevonden; };  // wat: 0 kijken, 1 vragen, 2 zoeken op MAC

static esp_err_t arpInNetwerktaak(void *c) {  // de lijst van lwIP mag alleen vanuit de netwerktaak gelezen worden
  ArpWerk *w = (ArpWerk *)c;
  struct netif *n = netif_default;
  w->gevonden = false;
  if (!n) return ESP_OK;
  ip4_addr_t a;
  a.addr = w->ip;
  if (w->wat == 1) etharp_request(n, &a);
  else if (w->wat == 0) {
    struct eth_addr *e = nullptr;
    const ip4_addr_t *p = nullptr;
    if (etharp_find_addr(n, &a, &e, &p) >= 0 && e) { memcpy(w->mac, e->addr, 6); w->gevonden = true; }
  } else {
    for (size_t i = 0; i < ARP_TABLE_SIZE; i++) {
      ip4_addr_t *ip;
      struct netif *nf;
      struct eth_addr *e;
      if (etharp_get_entry(i, &ip, &nf, &e) && !memcmp(e->addr, w->mac, 6)) { w->ip = ip->addr; w->gevonden = true; break; }
    }
  }
  return ESP_OK;
}
inline bool arpDoe(ArpWerk &w) { return esp_netif_tcpip_exec(arpInNetwerktaak, &w) == ESP_OK; }
