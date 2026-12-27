// Alleen voor de proef in de ESP32-simulator (QEMU). Vervangt de wifi door de netwerkkaart van QEMU (OpenCores MAC), met
// instelbaar pakketverlies en vertraging. Alles erboven (esp_netif, lwIP, sockets, HTTPClient, WebServer, OTA, mDNS) is de echte bibliotheek.
#pragma once
#include <esp_netif.h>
#include <esp_event.h>
#include <esp_eth_netif_glue.h>
#include <soc/soc.h>
#include <esp_random.h>
#include <esp_heap_caps.h>
#include <soc/timer_group_reg.h>
// De simulator zet bij een herstart van binnenuit de esp_timer niet stil; die gaat dan af voor er een functie aan hangt en hij blijft crashen in
// de opstartcode. De echte chip doet dat wel goed. Daarom hier zelf stilzetten, net voor de herstart (5.60).
static void nepTimerUit() {
  portDISABLE_INTERRUPTS();
  REG_WRITE(TIMG_LACTCONFIG_REG(0), 0);
  REG_WRITE(TIMG_INT_ENA_TIMERS_REG(0), 0);
  REG_WRITE(TIMG_INT_CLR_TIMERS_REG(0), 15);
}
#define OE(r) (*(volatile uint32_t *)(0x3ff69000 + (r)))
#define OED(i) ((volatile uint32_t *)(0x3ff69400 + 8 * (i)))
static volatile int nepVerlies = 0;      // procent, beide richtingen
static volatile bool nepOp = false;
static volatile uint32_t nepRx = 0, nepTx = 0, nepWeg = 0;
static uint32_t nepIp = 0;
static esp_netif_t *nepIf = nullptr;
struct NepDrv { esp_netif_driver_base_t base; } nepDrv;
static const int NTX = 4, NRX = 16;
static uint8_t *nepTxB[NTX], *nepRxB[NRX];
static portMUX_TYPE nepMux = portMUX_INITIALIZER_UNLOCKED;
static bool nepDrop() { return nepVerlies && (int)(esp_random() % 100) < nepVerlies; }
// Een telefoon die midden in het laden wegvalt (scherm uit, buiten bereik): zoveel procent van de verbindingen met onze webserver
// krijgt na drie pakketten met inhoud niets meer door, in beide richtingen.
static volatile int nepDoof = 0;
static uint8_t nepTel[1024];
static bool nepDoofIs(const uint8_t *b, size_t l, bool uit) {
  if (!nepDoof || l < 54 || b[12] != 8 || b[13] != 0 || b[23] != 6) return false;
  const uint8_t *t = b + 14 + (b[14] & 15) * 4;
  uint16_t van = t[0] << 8 | t[1], naar = t[2] << 8 | t[3], ver = uit ? naar : van;
  if ((uit ? van : naar) != 80 || (ver * 31u) % 100 >= (unsigned)nepDoof) return false;
  // Een doof geworden verbinding blijft in het netwerk van QEMU bestaan. Gebruikt een nieuwe telefoon daarna hetzelfde poortnummer, dan
  // stuurden QEMU en lwIP elkaar eindeloos hetzelfde afscheid (FIN) en antwoord toe: 2000 pakketten per seconde, en alles werd traag (27 dec).
  // Een echte telefoon hergebruikt een poort niet zolang de oude verbinding nog loopt. Na acht keer hetzelfde afscheid: weg ermee.
  if (!uit && (t[13] & 1)) {
    static uint32_t vorig = 0;
    static uint16_t poort = 0, keer = 0;
    uint32_t nr = (uint32_t)t[4] << 24 | (uint32_t)t[5] << 16 | (uint32_t)t[6] << 8 | t[7];
    if (nr != vorig || poort != ver) { vorig = nr; poort = ver; keer = 0; }
    if (keer >= 8) return true;
    keer++;
  }
  uint8_t &n = nepTel[ver & 1023];
  if (!uit && (t[13] & 2)) n = 0;  // SYN: nieuwe verbinding
  if (n >= 3) return true;
  if (uit && l > 200) n++;
  return false;
}
static esp_err_t nepZend(void *, void *buf, size_t len) {
  static int t = 0;
  if (nepDrop() || nepDoofIs((uint8_t *)buf, len, true)) { nepWeg = nepWeg + 1; return ESP_OK; }
  portENTER_CRITICAL(&nepMux);
  volatile uint32_t *d = OED(t);
  if (!(d[0] & 0x8000)) {
    memcpy(nepTxB[t], buf, len);
    d[1] = (uint32_t)nepTxB[t];
    d[0] = ((uint32_t)len << 16) | 0x8000 | 0x1800 | (t == NTX - 1 ? 0x2000 : 0);
    t = (t + 1) % NTX;
  }
  portEXIT_CRITICAL(&nepMux);
  nepTx = nepTx + 1;
  return ESP_OK;
}
static esp_err_t nepZendWrap(void *h, void *b, size_t l, void *) { return nepZend(h, b, l); }
static void nepVrij(void *, void *b) { free(b); }
static esp_err_t nepAttach(esp_netif_t *n, void *a) {
  NepDrv *d = (NepDrv *)a;
  d->base.netif = n;
  esp_netif_driver_ifconfig_t c = {};
  c.handle = d; c.transmit = nepZend; c.transmit_wrap = nepZendWrap; c.driver_free_rx_buffer = nepVrij;
  return esp_netif_set_driver_config(n, &c);
}
#include <lwip/tcpip.h>
#include <lwip/priv/tcp_priv.h>
// Wie maakt het geheugen op? Bij elk nieuw dieptepunt onder de 14 kB een regel in het logboek: waar de hoofdlus (L), de feed-taak (F) en
// de webserver (P) mee bezig waren, en per verbinding de poorten, wat er nog verstuurd moet worden (u) en wat er nog gelezen moet worden (i).
extern volatile uint8_t rtcLus, rtcFeed, rtcPad;
static void nepLaag() {
  static size_t laagst = 14000;
  size_t v = heap_caps_get_free_size(MALLOC_CAP_8BIT);
  if (v + 400 > laagst) return;
  laagst = v;
  ets_printf("LAAG %u s vrij %u L%u F%u P%u", (unsigned)(millis() / 1000), (unsigned)v, rtcLus, rtcFeed, rtcPad);
  LOCK_TCPIP_CORE();
  for (struct tcp_pcb *p = tcp_active_pcbs; p; p = p->next)
    ets_printf(" %u-%u:u%u i%u n%u", p->local_port, p->remote_port, (unsigned)(TCP_SND_BUF - p->snd_buf), (unsigned)(TCP_WND - p->rcv_wnd), p->nrtx);
  UNLOCK_TCPIP_CORE();
  ets_printf("\n");
}
static void nepLees(void *) {
  int r = 0;
  for (;;) {
    volatile uint32_t *d = OED(NTX + r);
    uint32_t s = d[0];
    if (s & 0x8000) { nepLaag(); vTaskDelay(1); continue; }
    uint32_t l = s >> 16;
    if (l > 4) l -= 4;  // CRC
    if (!nepDrop() && !nepDoofIs(nepRxB[r], l, false)) {
      void *b = heap_caps_malloc(l, MALLOC_CAP_DMA);
      if (b) { memcpy(b, nepRxB[r], l); nepRx = nepRx + 1; esp_netif_receive(nepIf, b, l, b); }
    } else nepWeg = nepWeg + 1;
    d[0] = 0xC000 | (r == NRX - 1 ? 0x2000 : 0);
    r = (r + 1) % NRX;
  }
}
// Geheugenlijst in het logboek. Regels: STREEK begin eind vrij; BLOK adres grootte eerste 8 bytes (alleen in gebruik); TAAK naam stapel over.
#include <freertos/task.h>
void nepLijst(bool blokken) {
  // pas bij het eerste gebruik geheugen nemen: anders had de proefversie altijd 6 kB minder dan de echte
  static uint32_t (*a)[2]; static int n; static uint32_t hb[24], he[24], hv[24], hn[24]; static int h;
  if (!a) a = (uint32_t (*)[2])malloc(600 * 2 * sizeof(uint32_t));
  if (!a) return;
  n = h = 0;
  heap_caps_walk_all([](walker_heap_into_t w, walker_block_info_t b, void *) {
    int i = 0;
    while (i < h && hb[i] != (uint32_t)w.start) i++;
    if (i == h && h < 24) { hb[h] = (uint32_t)w.start; he[h] = (uint32_t)w.end; hv[h] = hn[h] = 0; h++; }
    if (i < 24) { if (b.used) hn[i]++; else hv[i] += b.size; }
    if (b.used && n < 600) { a[n][0] = (uint32_t)b.ptr; a[n][1] = b.size; n++; }
    return true;
  }, nullptr);
  uint32_t som = 0;
  for (int i = 0; i < n; i++) som += a[i][1];
  ets_printf("LIJST begin %u blokken %u bytes\n", n, som);
  for (int i = 0; i < h; i++) ets_printf("STREEK %08x %08x maat %u vrij %u blokken %u\n", hb[i], he[i], he[i] - hb[i], hv[i], hn[i]);
  if (blokken) for (int i = 0; i < n; i++) {
    const volatile uint32_t *p = (const volatile uint32_t *)a[i][0];
    ets_printf("BLOK %08x %u %08x %08x %08x\n", a[i][0], a[i][1], p[0], p[1], a[i][1] > 8 ? p[2] : 0);
    if (i % 8 == 7) vTaskDelay(1);
  }
  static TaskStatus_t *t;
  if (!t) t = (TaskStatus_t *)malloc(32 * sizeof(TaskStatus_t));
  if (!t) return;
  UBaseType_t nt = uxTaskGetSystemState(t, 32, nullptr);
  for (unsigned i = 0; i < nt; i++) ets_printf("TAAK %s over %u prio %u\n", t[i].pcTaskName, (unsigned)t[i].usStackHighWaterMark, (unsigned)t[i].uxCurrentPriority);
  ets_printf("LIJST eind\n");
}
// Hoeveel verbindingen met onze webserver zijn er, en hoeveel bytes houden ze nog vast om te versturen?
static const char *nepTcp() {
  static char r[60];
  int n = 0, dood = 0;
  uint32_t vast = 0;
  LOCK_TCPIP_CORE();
  for (struct tcp_pcb *p = tcp_active_pcbs; p; p = p->next) {
    if (p->local_port != 80) continue;
    n++;
    if (p->nrtx > 1) dood++;
    vast += TCP_SND_BUF - p->snd_buf;
  }
  UNLOCK_TCPIP_CORE();
  snprintf(r, sizeof(r), "web %d dood %d vast %u", n, dood, (unsigned)vast);
  return r;
}
static void nepStart() {
  if (nepIf) return;
  esp_netif_init();
  esp_event_loop_create_default();
  for (int i = 0; i < NTX; i++) { nepTxB[i] = (uint8_t *)heap_caps_malloc(1600, MALLOC_CAP_DMA); OED(i)[0] = 0; }
  for (int i = 0; i < NRX; i++) {
    nepRxB[i] = (uint8_t *)heap_caps_malloc(1600, MALLOC_CAP_DMA);
    OED(NTX + i)[1] = (uint32_t)nepRxB[i];
    OED(NTX + i)[0] = 0xC000 | (i == NRX - 1 ? 0x2000 : 0);
  }
  esp_netif_inherent_config_t ic = ESP_NETIF_INHERENT_DEFAULT_ETH();
  ic.if_key = "WIFI_STA_DEF";
  esp_netif_config_t c = {}; c.base = &ic; c.stack = ESP_NETIF_NETSTACK_DEFAULT_ETH;
  nepIf = esp_netif_new(&c);
  nepDrv.base.post_attach = nepAttach;
  esp_netif_attach(nepIf, &nepDrv);
  uint8_t mac[6] = {0x02, 0, 0, 0x12, 0x34, 0x56};
  esp_netif_set_mac(nepIf, mac);
  OE(0x44) = (mac[0] << 8) | mac[1];
  OE(0x40) = ((uint32_t)mac[2] << 24) | (mac[3] << 16) | (mac[4] << 8) | mac[5];
  OE(0x18) = (64 << 16) | 1536;
  OE(0x20) = NTX;
  OE(0x00) = 0xa000 | 3 | 32;
  esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, [](void *, esp_event_base_t, int32_t id, void *d) {
    if (id == IP_EVENT_STA_GOT_IP || id == IP_EVENT_ETH_GOT_IP) { nepIp = ((ip_event_got_ip_t *)d)->ip_info.ip.addr; nepOp = true; }
  }, nullptr);
  esp_netif_action_start(nepIf, nullptr, 0, nullptr);
  esp_netif_action_connected(nepIf, nullptr, 0, nullptr);
  esp_netif_set_default_netif(nepIf);
  delay(50);
  xTaskCreatePinnedToCore(nepLees, "nepnet", 4096, nullptr, 23, nullptr, 0);
}
class NepWiFi {
 public:
  template <class... A> bool begin(A...) { Network.begin(); nepStart(); return true; }
  int status() { return nepOp ? WL_CONNECTED : WL_DISCONNECTED; }
  IPAddress localIP() { return IPAddress(nepIp); }
  IPAddress softAPIP() { return IPAddress(192, 168, 4, 1); }
  template <class... A> int RSSI(A...) { return -70; }
  template <class... A> String SSID(A...) { return "PROEF"; }
  template <class... A> int encryptionType(A...) { return WIFI_AUTH_WPA2_PSK; }
  int channel() { return 1; }
  int softAPgetStationNum() { return 0; }
  int getMode() { return WIFI_STA; }
  int scanComplete() { return -1; }
  void scanDelete() {}
#define NEP(n) template <class... A> bool n(A...) { return true; }
  NEP(mode) NEP(disconnect) NEP(reconnect) NEP(persistent) NEP(setHostname) NEP(setScanMethod) NEP(setSortMethod) NEP(setSleep) NEP(setAutoReconnect)
  NEP(softAP) NEP(softAPConfig) NEP(softAPdisconnect) NEP(scanNetworks) NEP(setTxPower)
  template <class F, class E> int onEvent(F, E) { return 0; }
} nepWiFi;
#define WiFi nepWiFi
// De lichtsensor bestaat niet in de simulator (de echte analogRead blijft daar eeuwig wachten)
#define analogRead(p) 800
#define analogReadMilliVolts(p) 800
