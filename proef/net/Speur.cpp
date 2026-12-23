// Speurhulp (alleen simulator): houdt bij welk geheugen van lwIP is en meldt wie het ten onrechte vrijgeeft of twee keer krijgt.
// Werkt met de linkeroptie --wrap (zie proef.yml).
#include <Arduino.h>
#include <new>
#include <esp_random.h>
#include <esp_heap_caps.h>
#include <esp_rom_sys.h>
#include <esp_debug_helpers.h>
#include <esp_attr.h>
#include <esp_cpu_utils.h>
volatile int speurFaal = 0; volatile uint32_t speurN = 0;
static const int M = 400;
static void *levend[M];
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
struct Spoor { void *p; uint32_t pc[5]; uint32_t t; char taak[8]; };
static Spoor ring[200]; static uint32_t rn = 0;
struct pbufKop { void *next, *payload; uint16_t tot_len, len; uint8_t type, flags, ref, idx; };
extern "C" {
void *__real_mem_malloc(size_t n); void __real_mem_free(void *p); void __real_heap_caps_free(void *p);
static inline int IRAM_ATTR zoek(void *p) { uint32_t h = ((uint32_t)p >> 2) % M; for (int i = 0; i < M; i++) { int k = (h + i) % M; if (levend[k] == p) return k; } return -1; }
static void IRAM_ATTR meld(const char *wat, void *p) {
  esp_rom_printf("\nSPEUR %s %p taak %s kern %d\n", wat, p, pcTaskGetName(nullptr), xPortGetCoreID());
  for (int i = 0; i < 200; i++) { Spoor &s = ring[(rn + i) % 200]; if (s.p == p) esp_rom_printf("SPEUR eerder vrij t%u %s Backtrace: %08x: %08x: %08x: %08x: %08x:\n", s.t, s.taak, s.pc[0], s.pc[1], s.pc[2], s.pc[3], s.pc[4]); }
  esp_backtrace_print(20);
  abort();
}
static void IRAM_ATTR noteer(void *p) {
  Spoor &s = ring[rn++ % 200]; s.p = p; s.t = xTaskGetTickCount(); strncpy(s.taak, pcTaskGetName(nullptr), 7);
  esp_backtrace_frame_t f; esp_backtrace_get_start(&f.pc, &f.sp, &f.next_pc);
  for (int i = 0; i < 5; i++) { if (!esp_backtrace_get_next_frame(&f)) break; s.pc[i] = esp_cpu_process_stack_pc(f.pc); }
}
  // zoveel op de 1000 aanvragen van lwIP laten mislukken (alsof het geheugen op is)
void *__wrap_mem_malloc(size_t n) {
  if (speurFaal && (int)(esp_random() % 1000) < speurFaal) { speurN = speurN + 1; return nullptr; }
  void *p = __real_mem_malloc(n); if (!p) return p;
  int e; portENTER_CRITICAL(&mux); e = zoek(p);
  if (e < 0) { uint32_t h = ((uint32_t)p >> 2) % M; for (int i = 0; i < M; i++) { int k = (h + i) % M; if (!levend[k]) { levend[k] = p; break; } } }
  portEXIT_CRITICAL(&mux);
  if (e >= 0) meld("dubbel uitgegeven", p);
  return p;
}
void __wrap_mem_free(void *p) {
  int e; portENTER_CRITICAL(&mux); e = zoek(p); if (e >= 0) levend[e] = nullptr; portEXIT_CRITICAL(&mux);
  if (e < 0) meld("lwip geeft vrij wat niet van hem is", p);
  noteer(p);
  __real_mem_free(p);
}
struct pbuf; uint8_t __real_pbuf_free(struct pbuf *p);
uint8_t __wrap_pbuf_free(struct pbuf *p) {
  if (p && ((struct pbufKop *)p)->ref == 0) meld("pbuf al vrij", p);
  return __real_pbuf_free(p);
}
void IRAM_ATTR __wrap_heap_caps_free(void *p) {
  if (p && !xPortInIsrContext() && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
    int e; portENTER_CRITICAL(&mux); e = zoek(p); portEXIT_CRITICAL(&mux);
    if (e >= 0) meld("vreemde vrijgave", p);
  }
  __real_heap_caps_free(p);
}
}
