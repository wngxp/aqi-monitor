#pragma once

#include <cstdint>

#include "esp_err.h"

namespace display {

enum class Screen {
    kParticulates,
    kEnvironment,
    kCo2,
};

enum class EnvironmentSource {
    kDht11,
    kBme280,
};

enum class ParticulateMetric {
    kPm25,
    kPm1,
    kPm10,
};

struct DashboardData {
    bool pm_valid;
    uint16_t pm1;
    uint16_t pm25;
    uint16_t pm10;
    int64_t pm_updated_at_us;

    bool dht_valid;
    float dht_temperature_c;
    float dht_humidity_percent;
    int64_t dht_updated_at_us;

    bool bme_valid;
    double bme_temperature_c;
    double bme_humidity_percent;
    double pressure_hpa;
    int64_t bme_updated_at_us;

    bool co2_valid;
    uint16_t co2_ppm;
    int64_t co2_updated_at_us;
};

// Initializes the 240x240 GC9A01 and its antialiased LVGL dashboard.
esp_err_t init_gc9a01_dashboard();

void set_enabled(bool enabled);
void toggle_theme();
void set_screen(Screen screen);
void set_environment_source(EnvironmentSource source);
void set_particulate_metric(ParticulateMetric metric);
void show_no_alternate_sensor_message();
void update_dashboard_data(const DashboardData& data);
void poll_dashboard();

}  // namespace display
