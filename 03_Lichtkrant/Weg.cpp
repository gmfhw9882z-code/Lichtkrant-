// Weg.cpp - onderdelen van de bibliotheken die de lichtkrant nooit gebruikt, vervangen door een leeg stukje.
// Werkt via de linkeropties -Wl,--wrap=... in .github/workflows/bouw.yml. Zonder die opties (Arduino IDE) doet dit
// bestand niets; het programma is dan ongeveer 50 kB groter.
//
// - I2C: Adafruit_GFX neemt Wire mee, en Wire neemt de hele I2C-aansturing mee. Er zit niets met I2C op de lichtkrant.
//   Komt er ooit wel iets met I2C bij, haal dan deze regels en de linkeropties weg.
// - TLS-server: de lichtkrant maakt alleen zelf beveiligde verbindingen, hij neemt er nooit een aan.
// - PPP (internet via een modem) en NAPT (internet doorgeven aan anderen): de lichtkrant gebruikt alleen wifi.
#include <esp32-hal-i2c.h>
#include <esp32-hal-i2c-slave.h>
#include <mbedtls/ssl.h>

extern "C" {
esp_err_t __wrap_i2cInit(uint8_t, int8_t, int8_t, uint32_t) { return ESP_FAIL; }
esp_err_t __wrap_i2cDeinit(uint8_t) { return ESP_FAIL; }
esp_err_t __wrap_i2cSetClock(uint8_t, uint32_t) { return ESP_FAIL; }
esp_err_t __wrap_i2cGetClock(uint8_t, uint32_t *) { return ESP_FAIL; }
esp_err_t __wrap_i2cWrite(uint8_t, uint16_t, const uint8_t *, size_t, uint32_t) { return ESP_FAIL; }
esp_err_t __wrap_i2cRead(uint8_t, uint16_t, uint8_t *, size_t, uint32_t, size_t *) { return ESP_FAIL; }
esp_err_t __wrap_i2cWriteReadNonStop(uint8_t, uint16_t, const uint8_t *, size_t, uint8_t *, size_t, uint32_t, size_t *) { return ESP_FAIL; }
bool __wrap_i2cIsInit(uint8_t) { return false; }
esp_err_t __wrap_i2cSlaveInit(uint8_t, int, int, uint16_t, uint32_t, size_t, size_t) { return ESP_FAIL; }
esp_err_t __wrap_i2cSlaveDeinit(uint8_t) { return ESP_FAIL; }
esp_err_t __wrap_i2cSlaveAttachCallbacks(uint8_t, i2c_slave_request_cb_t, i2c_slave_receive_cb_t, void *) { return ESP_FAIL; }
size_t __wrap_i2cSlaveWrite(uint8_t, const uint8_t *, uint32_t, uint32_t) { return 0; }
int __wrap_mbedtls_ssl_handshake_server_step(mbedtls_ssl_context *) { return MBEDTLS_ERR_SSL_BAD_INPUT_DATA; }

// PPP: ppp_init hoort bij de start van het netwerk; de rest is alleen voor een modem.
int __wrap_ppp_init(void) { return 0; }
void *__wrap_esp_netif_new_ppp(void *, const void *) { return nullptr; }
esp_err_t __wrap_esp_netif_start_ppp(void *) { return ESP_FAIL; }
esp_err_t __wrap_esp_netif_stop_ppp(void *) { return ESP_FAIL; }
void __wrap_esp_netif_destroy_ppp(void *) {}
void __wrap_esp_netif_ppp_set_default_netif(void *) {}
// NAPT staat op geen enkel netwerk aan: de bibliotheek doet dan ook niets en laat het pakket door (0 = ERR_OK).
void __wrap_ip_napt_recv(void *, void *) {}
signed char __wrap_ip_napt_forward(void *, void *, void *, void *) { return 0; }
}
