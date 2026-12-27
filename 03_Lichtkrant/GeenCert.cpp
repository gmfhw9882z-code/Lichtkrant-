// proef: zonder automatisch bijwerken wordt geen certificaat meer gecontroleerd, dus de ingebouwde lijst kan weg
extern "C" int __wrap_esp_crt_bundle_attach(void *) { return -1; }
