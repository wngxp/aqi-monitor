#pragma once

#include <cstdint>

#include "esp_err.h"

namespace plantower {

struct Reading {
    bool valid;
    uint16_t pm1_standard;
    uint16_t pm25_standard;
    uint16_t pm10_standard;
    uint16_t pm1_atmospheric;
    uint16_t pm25_atmospheric;
    uint16_t pm10_atmospheric;
    uint16_t particles_03um;
    uint16_t particles_05um;
    uint16_t particles_10um;
    uint16_t particles_25um;
    int64_t updated_at_us;
};

// Initializes the Plantower control pins and UART. The sensor normally sends
// one active-mode measurement frame per second, so no transmit command is
// required for this bring-up test.
esp_err_t init();

// Drains and validates all currently available UART data without blocking.
void poll();

Reading latest();

}  // namespace plantower
