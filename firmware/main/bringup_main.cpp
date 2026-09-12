#include <cinttypes>

#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "board_pins.hpp"
#include "dht11.hpp"
#include "display_test.hpp"
#include "hardware_diagnostics.hpp"
#include "i2c_sensors.hpp"
#include "plantower.hpp"
#include "status_leds.hpp"

namespace {

constexpr char kTag[] = "bringup";
constexpr int64_t kThemeHoldDurationUs = 800'000;

display::Screen current_screen = display::Screen::kParticulates;
display::EnvironmentSource environment_source =
    display::EnvironmentSource::kDht11;
display::ParticulateMetric particulate_metric =
    display::ParticulateMetric::kPm25;
bool brightness_press_active = false;
bool theme_hold_handled = false;
int64_t brightness_press_started_us = 0;

static_assert(board::kUsbDn == GPIO_NUM_19);
static_assert(board::kUsbDp == GPIO_NUM_20);
static_assert(board::kUartRx == GPIO_NUM_44);
static_assert(board::kUartTx == GPIO_NUM_43);

const char* reset_reason_name(const esp_reset_reason_t reason) {
    switch (reason) {
        case ESP_RST_UNKNOWN:
            return "unknown";
        case ESP_RST_POWERON:
            return "power-on";
        case ESP_RST_EXT:
            return "external reset";
        case ESP_RST_SW:
            return "software reset";
        case ESP_RST_PANIC:
            return "panic";
        case ESP_RST_INT_WDT:
            return "interrupt watchdog";
        case ESP_RST_TASK_WDT:
            return "task watchdog";
        case ESP_RST_WDT:
            return "other watchdog";
        case ESP_RST_DEEPSLEEP:
            return "deep-sleep wake";
        case ESP_RST_BROWNOUT:
            return "brownout";
        case ESP_RST_SDIO:
            return "SDIO";
        case ESP_RST_USB:
            return "USB";
        case ESP_RST_JTAG:
            return "JTAG";
        case ESP_RST_EFUSE:
            return "eFuse";
        case ESP_RST_PWR_GLITCH:
            return "power glitch";
        case ESP_RST_CPU_LOCKUP:
            return "CPU lockup";
        default:
            return "unrecognized";
    }
}

void handle_ui_buttons() {
    if (diagnostics::consume_button_press(
            diagnostics::Button::kPower)) {
        brightness_press_active = true;
        theme_hold_handled = false;
        brightness_press_started_us = esp_timer_get_time();
    }

    if (brightness_press_active) {
        const int64_t now = esp_timer_get_time();
        const bool still_pressed = diagnostics::is_button_pressed(
            diagnostics::Button::kPower);
        if (still_pressed && !theme_hold_handled &&
            now - brightness_press_started_us >=
                kThemeHoldDurationUs) {
            display::toggle_theme();
            theme_hold_handled = true;
        } else if (!still_pressed) {
            if (!theme_hold_handled) {
                status_leds::cycle_brightness();
            }
            brightness_press_active = false;
        }
    }

    if (diagnostics::consume_button_press(diagnostics::Button::kMode)) {
        status_leds::cycle_mode();
    }

    if (diagnostics::consume_button_press(
            diagnostics::Button::kScreen)) {
        switch (current_screen) {
            case display::Screen::kParticulates:
                current_screen = display::Screen::kEnvironment;
                break;
            case display::Screen::kEnvironment:
                current_screen = display::Screen::kCo2;
                break;
            case display::Screen::kCo2:
                current_screen = display::Screen::kParticulates;
                break;
        }
        display::set_screen(current_screen);
        status_leds::GaugeSource gauge_source =
            status_leds::GaugeSource::kPm25;
        if (current_screen == display::Screen::kCo2) {
            gauge_source = status_leds::GaugeSource::kCo2;
        } else if (current_screen == display::Screen::kEnvironment) {
            gauge_source = status_leds::GaugeSource::kTemperature;
        } else if (current_screen == display::Screen::kParticulates) {
            switch (particulate_metric) {
                case display::ParticulateMetric::kPm25:
                    gauge_source = status_leds::GaugeSource::kPm25;
                    break;
                case display::ParticulateMetric::kPm1:
                    gauge_source = status_leds::GaugeSource::kPm1;
                    break;
                case display::ParticulateMetric::kPm10:
                    gauge_source = status_leds::GaugeSource::kPm10;
                    break;
            }
        }
        status_leds::set_gauge_source(gauge_source);
        const char* screen_name = "particulates";
        if (current_screen == display::Screen::kEnvironment) {
            screen_name = "environment";
        } else if (current_screen == display::Screen::kCo2) {
            screen_name = "CO2";
        }
        ESP_LOGI(kTag, "SCREEN: showing %s", screen_name);
    }

    if (diagnostics::consume_button_press(
            diagnostics::Button::kSensor)) {
        if (current_screen == display::Screen::kParticulates) {
            switch (particulate_metric) {
                case display::ParticulateMetric::kPm25:
                    particulate_metric =
                        display::ParticulateMetric::kPm1;
                    status_leds::set_gauge_source(
                        status_leds::GaugeSource::kPm1);
                    break;
                case display::ParticulateMetric::kPm1:
                    particulate_metric =
                        display::ParticulateMetric::kPm10;
                    status_leds::set_gauge_source(
                        status_leds::GaugeSource::kPm10);
                    break;
                case display::ParticulateMetric::kPm10:
                    particulate_metric =
                        display::ParticulateMetric::kPm25;
                    status_leds::set_gauge_source(
                        status_leds::GaugeSource::kPm25);
                    break;
            }
            display::set_particulate_metric(particulate_metric);
            const char* metric_name = "PM2.5";
            if (particulate_metric ==
                display::ParticulateMetric::kPm1) {
                metric_name = "PM1.0";
            } else if (particulate_metric ==
                       display::ParticulateMetric::kPm10) {
                metric_name = "PM10";
            }
            ESP_LOGI(kTag, "DETAIL: particulate spotlight is now %s",
                     metric_name);
        } else if (current_screen == display::Screen::kEnvironment) {
            environment_source =
                environment_source == display::EnvironmentSource::kDht11
                    ? display::EnvironmentSource::kBme280
                    : display::EnvironmentSource::kDht11;
            display::set_environment_source(environment_source);
            ESP_LOGI(kTag, "DETAIL: environment source is now %s",
                     environment_source ==
                             display::EnvironmentSource::kDht11
                         ? "DHT11"
                         : "BME280");
        } else {
            display::show_no_alternate_sensor_message();
            ESP_LOGI(kTag,
                     "DETAIL: SCD40 has no alternate CO2 sensor");
        }
    }
}

void update_user_interface() {
    const plantower::Reading pm = plantower::latest();
    const dht11::Reading dht = dht11::latest();
    const sensors::Bme280Reading bme = sensors::latest_bme280();
    const sensors::Scd40Reading scd = sensors::latest_scd40();

    const bool temperature_valid =
        environment_source == display::EnvironmentSource::kDht11
            ? dht.valid
            : bme.valid;
    const float temperature_c =
        environment_source == display::EnvironmentSource::kDht11
            ? dht.temperature_c
            : static_cast<float>(bme.temperature_c);

    status_leds::update_readings(
        pm.valid, pm.pm1_atmospheric, pm.pm25_atmospheric,
        pm.pm10_atmospheric, scd.valid, scd.co2_ppm,
        temperature_valid, temperature_c);

    display::update_dashboard_data({
        .pm_valid = pm.valid,
        .pm1 = pm.pm1_atmospheric,
        .pm25 = pm.pm25_atmospheric,
        .pm10 = pm.pm10_atmospheric,
        .pm_updated_at_us = pm.updated_at_us,
        .dht_valid = dht.valid,
        .dht_temperature_c = dht.temperature_c,
        .dht_humidity_percent = dht.humidity_percent,
        .dht_updated_at_us = dht.updated_at_us,
        .bme_valid = bme.valid,
        .bme_temperature_c = bme.temperature_c,
        .bme_humidity_percent = bme.humidity_percent,
        .pressure_hpa = bme.pressure_hpa,
        .bme_updated_at_us = bme.updated_at_us,
        .co2_valid = scd.valid,
        .co2_ppm = scd.co2_ppm,
        .co2_updated_at_us = scd.updated_at_us,
    });
    display::poll_dashboard();
}

}  // namespace

extern "C" void app_main(void) {
    esp_chip_info_t chip_info{};
    esp_chip_info(&chip_info);

    uint32_t flash_size_bytes = 0;
    const esp_err_t flash_result = esp_flash_get_size(nullptr, &flash_size_bytes);
    const esp_reset_reason_t reset_reason = esp_reset_reason();

    ESP_LOGI(kTag, "");
    ESP_LOGI(kTag, "========================================");
    ESP_LOGI(kTag, " AQI monitor: Stage 6 integrated dashboard");
    ESP_LOGI(kTag, " Sensors + GC9A01 UI + WS2812 gauge");
    ESP_LOGI(kTag, "========================================");
    ESP_LOGI(kTag, "ESP32-S3, %d core(s), silicon rev %d.%d",
             chip_info.cores, chip_info.revision / 100, chip_info.revision % 100);
    ESP_LOGI(kTag, "Reset reason: %s (%d)", reset_reason_name(reset_reason),
             static_cast<int>(reset_reason));

    if (flash_result == ESP_OK) {
        ESP_LOGI(kTag, "Detected flash: %" PRIu32 " MiB",
                 flash_size_bytes / (1024U * 1024U));
    } else {
        ESP_LOGE(kTag, "Could not read flash size: %s",
                 esp_err_to_name(flash_result));
    }

    ESP_LOGI(kTag, "Free heap: %zu bytes",
             heap_caps_get_free_size(MALLOC_CAP_8BIT));
    ESP_LOGW(kTag,
             "ADC_BATT is routed to digital-only GPIO%d; battery voltage "
             "cannot be sampled without PCB rework",
             board::kBatterySenseDigitalOnly);
    ESP_LOGW(kTag,
             "TP4056 charge status is LED-only and is not routed to the MCU");

    if (const esp_err_t result = diagnostics::init_buttons();
        result != ESP_OK) {
        ESP_LOGE(kTag, "button diagnostics unavailable: %s",
                 esp_err_to_name(result));
    }

    if (const esp_err_t result = diagnostics::init_and_scan_i2c();
        result != ESP_OK) {
        ESP_LOGE(kTag, "I2C diagnostics unavailable: %s",
                 esp_err_to_name(result));
    } else if (const esp_err_t result =
                   sensors::init_i2c_sensors(diagnostics::i2c_bus_handle());
               result != ESP_OK) {
        ESP_LOGE(kTag, "I2C sensor initialization failed: %s",
                 esp_err_to_name(result));
    }

    if (const esp_err_t result = display::init_gc9a01_dashboard();
        result != ESP_OK) {
        ESP_LOGE(kTag, "display dashboard unavailable: %s",
                 esp_err_to_name(result));
    }

    if (const esp_err_t result = plantower::init(); result != ESP_OK) {
        ESP_LOGE(kTag, "Plantower diagnostics unavailable: %s",
                 esp_err_to_name(result));
    }

    if (const esp_err_t result = dht11::init(); result != ESP_OK) {
        ESP_LOGE(kTag, "DHT11 diagnostics unavailable: %s",
                 esp_err_to_name(result));
    }

    if (const esp_err_t result = status_leds::init(); result != ESP_OK) {
        ESP_LOGE(kTag, "WS2812 diagnostics unavailable: %s",
                 esp_err_to_name(result));
    }

    ESP_LOGI(kTag, "Stage 6 integrated firmware is running.");
    ESP_LOGI(kTag,
             "buttons: BRIGHTNESS=short off/low/medium/high, "
             "hold=light/dark theme, "
             "MODE=LED animation, SCREEN=next page, "
             "DETAIL=context action");

    int64_t next_heartbeat_us = 0;
    while (true) {
        diagnostics::poll_buttons();
        handle_ui_buttons();
        sensors::poll_i2c_sensors();
        plantower::poll();
        dht11::poll();
        update_user_interface();
        status_leds::poll();

        const int64_t now = esp_timer_get_time();
        if (now >= next_heartbeat_us) {
            const uint64_t uptime_seconds =
                static_cast<uint64_t>(now) / 1'000'000ULL;
            ESP_LOGI(kTag, "heartbeat: uptime=%" PRIu64 "s, free_heap=%zu",
                     uptime_seconds,
                     heap_caps_get_free_size(MALLOC_CAP_8BIT));
            next_heartbeat_us = now + 5'000'000;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
