#pragma once

#include "esp_err.h"

namespace status_leds {

enum class GaugeSource {
    kPm1,
    kPm25,
    kPm10,
    kCo2,
    kTemperature,
};

// Initializes the nine chained WS2812B-2020 LEDs on the board.
esp_err_t init();

// Maintains the selected gauge or animation without blocking the sensor loop.
void poll();

void set_gauge_source(GaugeSource source);
void cycle_brightness();
void cycle_mode();
void update_readings(bool particulate_valid, uint16_t pm1, uint16_t pm25,
                     uint16_t pm10, bool co2_valid, uint16_t co2_ppm,
                     bool temperature_valid, float temperature_c);

}  // namespace status_leds
