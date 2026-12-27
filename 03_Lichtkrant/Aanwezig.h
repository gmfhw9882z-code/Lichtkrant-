// Aanwezig.h - is de telefoon op de wifi (versie 5.62)? Een iPhone die ligt te slapen laat geen verbinding toe, maar
// antwoordt wel op de vraag "wie heeft dit adres?" (ARP). Daarom vragen we dat, en we luisteren of er iets van hem
// binnenkomt. De adreslijst van lwIP is daarvoor niet genoeg: die bewaart een antwoord nog tot 5 minuten na vertrek.
// We onthouden ook zijn MAC-adres: krijgt hij van de router een ander IP-adres, dan vinden we hem daaraan terug.
#pragma once
#include <lwip/etharp.h>
#include <lwip/netif.h>
#include <esp_netif.h>
#include <string.h>

struct ArpWerk { uint32_t ip; uint8_t mac[6]; uint8_t wat; bool gevonden; };  // wat: 0 kijken, 1 vragen, 2 zoeken op MAC

static volatile uint32_t arpTelIp = 0;   // 0 = niet meeluisteren
static uint8_t arpTelMac[6];
static volatile uint32_t arpGehoord = 0;  // millis van zijn laatste pakketje; 0 = nog niets gehoord
static netif_input_fn arpOud = nullptr;

// Elk pakketje dat binnenkomt gaat hier langs en gaat daarna gewoon door. Van hem als het MAC- en het IP-adres kloppen.
static err_t arpMeeluisteren(struct pbuf *p, struct netif *n) {
  if (arpTelIp && p->len >= 34) {
    const uint8_t *d = (const uint8_t *)p->payload;
    if (!memcmp(d + 6, arpTelMac, 6)) {
      uint16_t soort = d[12] << 8 | d[13];
      uint32_t van = 0;
      if (soort == 0x0806) memcpy(&van, d + 28, 4);       // ARP: adres van de afzender
      else if (soort == 0x0800) memcpy(&van, d + 26, 4);  // IPv4: idem
      if (van == arpTelIp) { uint32_t t = millis(); arpGehoord = t ? t : 1; }
    }
  }
  return arpOud(p, n);
}
// Wie we willen horen. Een ander adres of andere telefoon: wat we hoorden telt niet meer.
inline void arpLuister(uint32_t ip, const uint8_t *mac) {
  if (arpTelIp == ip && !memcmp(arpTelMac, mac, 6)) return;
  arpTelIp = 0;
  memcpy(arpTelMac, mac, 6);
  arpGehoord = 0;
  arpTelIp = ip;
}

static esp_err_t arpInNetwerktaak(void *c) {  // de lijst van lwIP mag alleen vanuit de netwerktaak gelezen worden
  ArpWerk *w = (ArpWerk *)c;
  struct netif *n = netif_default;
  w->gevonden = false;
  if (!n) return ESP_OK;
  if (n->input != arpMeeluisteren) { arpOud = n->input; n->input = arpMeeluisteren; }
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
      // w->ip is het adres dat we al kennen: dat telt niet, het gaat om een ander
      if (etharp_get_entry(i, &ip, &nf, &e) && !memcmp(e->addr, w->mac, 6) && ip->addr != w->ip) { w->ip = ip->addr; w->gevonden = true; break; }
    }
  }
  return ESP_OK;
}
inline bool arpDoe(ArpWerk &w) { return esp_netif_tcpip_exec(arpInNetwerktaak, &w) == ESP_OK; }
