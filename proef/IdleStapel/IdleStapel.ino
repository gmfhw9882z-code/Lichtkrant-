// Proef (geen lichtkrant): meet hoe diep de stapel van de IDLE0-taak gaat met de waakhond-instellingen van de lichtkrant.
// Draait in de ESP32-simulator (QEMU). De romPutc hieronder is letterlijk die van de firmware.
#include <Arduino.h>
#include <esp_task_wdt.h>
#include <esp_heap_caps.h>
#include <esp_rom_serial_output.h>
#include <esp_freertos_hooks.h>
RTC_NOINIT_ATTR char rtcRegels[3][80];
RTC_NOINIT_ATTR volatile uint8_t rtcRegelN;
static DRAM_ATTR char romRij[1024];
static volatile uint16_t romIn = 0, romUit = 0;
static DRAM_ATTR char romRegel[2][100];
static DRAM_ATTR uint8_t romLen[2] = {0, 0};
static DRAM_ATTR const char NIET_GEVONDEN[] = "not found";
static volatile uint32_t wdtRegels = 0;
static volatile TaskHandle_t wdtTaakH = nullptr;
static volatile int wdtKern = -1;
static bool IRAM_ATTR romIsWdt(const char *b, int n) {
  for (int i = 0; i + 9 <= n; i++) {
    int j = 0;
    while (j < 9 && b[i + j] == NIET_GEVONDEN[j]) j++;
    if (j == 9) return true;
  }
  return false;
}
static portMUX_TYPE romSlot = portMUX_INITIALIZER_UNLOCKED;  // beide kernen kunnen tegelijk iets afdrukken
static void IRAM_ATTR romPutc(char c) {
  portENTER_CRITICAL_SAFE(&romSlot);
  int k = xPortGetCoreID() ? 1 : 0;
  if (romLen[k] < sizeof(romRegel[k])) romRegel[k][romLen[k]++] = c;
  if (c == '\n' || romLen[k] >= sizeof(romRegel[k])) {
    if (romIsWdt(romRegel[k], romLen[k])) {
      wdtRegels++;
      wdtTaakH = xTaskGetCurrentTaskHandle();
      wdtKern = k;
    } else {
      {  // 5.48: bewaar de regel ook voor na een crash (alleen leesbare tekens, 79 tekens)
        uint8_t w = rtcRegelN % 3;
        int m = 0;
        for (int i = 0; i < romLen[k] && m < 79; i++) { char c = romRegel[k][i]; if (c >= 32 && c < 127) rtcRegels[w][m++] = c; }
        rtcRegels[w][m] = 0;
        rtcRegelN = rtcRegelN + 1;
      }
      for (int i = 0; i < romLen[k]; i++) {
        uint16_t n = (romIn + 1) % sizeof(romRij);
        if (n == romUit) break;  // buffer vol: rest weggooien
        romRij[romIn] = romRegel[k][i];
        romIn = n;
      }
    }
    romLen[k] = 0;
  }
  portEXIT_CRITICAL_SAFE(&romSlot);
}

#ifndef STAND
#define STAND 1
#endif
static void meet(const char *wat) {
  TaskHandle_t t = xTaskGetIdleTaskHandleForCore(0);
  uint8_t *st = pxTaskGetStackStart(t);
  Serial.printf("[%s] IDLE0 stapelbegin %p, ooit vrij %u bytes, IDLE1 vrij %u, wdt-regels %u, heap %s\n", wat, st, (unsigned)uxTaskGetStackHighWaterMark(t),
                (unsigned)uxTaskGetStackHighWaterMark(xTaskGetIdleTaskHandleForCore(1)), (unsigned)wdtRegels, heap_caps_check_integrity_all(false) ? "goed" : "KAPOT");
}
void setup() {
  Serial.begin(115200);
  delay(500);
  meet("voor");
  delay(1000);
  meet("voor, 1 s later");
  disableCore0WDT();
  disableLoopWDT();
  esp_log_level_set("task_wdt", ESP_LOG_NONE);
#if STAND == 1
  esp_rom_install_channel_putc(1, romPutc);
#endif
}
void loop() {
  static int n = 0;
  delay(1000);
  meet("met");
  if (++n == 8) { Serial.println("PROEF KLAAR"); }
}
