#pragma once
#include <stddef.h>
#include <stdint.h>
extern volatile bool tlsAlles;
extern volatile uint32_t tlsGeweigerd;
size_t ramVrij();
size_t ramMin();
size_t ramBlok();
