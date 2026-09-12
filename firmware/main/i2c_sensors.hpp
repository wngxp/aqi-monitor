#pragma once

#include <cstdint>

#include "driver/i2c_master.h"
#include "esp_err.h"

namespace sensors {

struct Scd40Reading {
    bool valid;
    uint16_t co2_ppm;
    double temperature_c;
    double humidity_percent;
    int64_t updated_at_us;
};

struct Bme280Reading {
    bool valid;
    double temperature_c;
    double humidity_percent;
    double pressure_hpa;
    int64_t updated_at_us;
};

// Attaches drivers for any supported sensors already present on the board's
// I2C bus. Missing sensors are reported but are not treated as a fatal error.
esp_err_t init_i2c_sensors(i2c_master_bus_handle_t bus);

// Polls sensors when their conversion interval has elapsed and logs new data.
// This function is non-blocking apart from short I2C command delays.
void poll_i2c_sensors();

Scd40Reading latest_scd40();
Bme280Reading latest_bme280();

}  // namespace sensors
