#include "dht11.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

#include "board_pins.hpp"
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace dht11 {
namespace {

constexpr char kTag[] = "dht11";
constexpr int64_t kReadPeriodUs = 2'100'000;
constexpr uint32_t kResponseTimeoutUs = 120;
constexpr uint32_t kOneThresholdUs = 50;
constexpr uint32_t kWarningPeriod = 5;

portMUX_TYPE timing_mux = portMUX_INITIALIZER_UNLOCKED;
bool initialized = false;
int64_t next_read_us = 0;
uint32_t consecutive_failures = 0;
Reading reading{};

// Returns how long the line remained at `level`, or -1 on timeout.
int32_t wait_while_level(const int level, const uint32_t timeout_us) {
    const int64_t started_at = esp_timer_get_time();
    while (gpio_get_level(board::kDhtData) == level) {
        const int64_t elapsed = esp_timer_get_time() - started_at;
        if (elapsed >= timeout_us) {
            return -1;
        }
    }
    return static_cast<int32_t>(esp_timer_get_time() - started_at);
}

bool capture(std::array<uint8_t, 5>& data) {
    // DHT11 start signal: host pulls low for at least 18 ms, then releases it.
    gpio_set_level(board::kDhtData, 0);
    vTaskDelay(pdMS_TO_TICKS(20));

    bool valid = true;
    portENTER_CRITICAL(&timing_mux);
    gpio_set_level(board::kDhtData, 1);
    esp_rom_delay_us(30);

    // Sensor acknowledgement: approximately 80 us low, then 80 us high.
    if (wait_while_level(1, kResponseTimeoutUs) < 0 ||
        wait_while_level(0, kResponseTimeoutUs) < 0 ||
        wait_while_level(1, kResponseTimeoutUs) < 0) {
        valid = false;
    }

    for (size_t bit_index = 0; valid && bit_index < 40; ++bit_index) {
        if (wait_while_level(0, kResponseTimeoutUs) < 0) {
            valid = false;
            break;
        }

        const int32_t high_time =
            wait_while_level(1, kResponseTimeoutUs);
        if (high_time < 0) {
            valid = false;
            break;
        }

        data[bit_index / 8] =
            static_cast<uint8_t>(data[bit_index / 8] << 1U);
        if (static_cast<uint32_t>(high_time) > kOneThresholdUs) {
            data[bit_index / 8] =
                static_cast<uint8_t>(data[bit_index / 8] | 1U);
        }
    }

    portEXIT_CRITICAL(&timing_mux);
    gpio_set_level(board::kDhtData, 1);
    return valid;
}

void log_read_failure(const char* reason) {
    ++consecutive_failures;
    if (consecutive_failures == 1 ||
        (consecutive_failures % kWarningPeriod) == 0) {
        ESP_LOGW(kTag, "read failed: %s (consecutive failures=%lu)", reason,
                 static_cast<unsigned long>(consecutive_failures));
    }
}

}  // namespace

esp_err_t init() {
    const gpio_config_t config{
        .pin_bit_mask = 1ULL << board::kDhtData,
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&config), kTag, "configure data pin");
    ESP_RETURN_ON_ERROR(gpio_set_level(board::kDhtData, 1), kTag,
                        "release data line");

    initialized = true;
    next_read_us = esp_timer_get_time() + kReadPeriodUs;
    ESP_LOGI(kTag,
             "DHT11 data line ready on GPIO%d; first read in about 2 seconds",
             board::kDhtData);
    return ESP_OK;
}

void poll() {
    if (!initialized) {
        return;
    }

    const int64_t now = esp_timer_get_time();
    if (now < next_read_us) {
        return;
    }
    next_read_us = now + kReadPeriodUs;

    std::array<uint8_t, 5> data{};
    if (!capture(data)) {
        log_read_failure(
            "no complete response; check 3V3/GND/DATA and the pull-up");
        return;
    }

    const uint8_t calculated_checksum = static_cast<uint8_t>(
        data[0] + data[1] + data[2] + data[3]);
    if (calculated_checksum != data[4]) {
        log_read_failure("checksum mismatch");
        return;
    }

    float humidity =
        static_cast<float>(data[0]) + static_cast<float>(data[1]) / 10.0F;
    float temperature =
        static_cast<float>(data[2] & 0x7fU) +
        static_cast<float>(data[3]) / 10.0F;
    if ((data[2] & 0x80U) != 0) {
        temperature = -temperature;
    }

    consecutive_failures = 0;
    reading = {
        .valid = true,
        .temperature_c = temperature,
        .humidity_percent = humidity,
        .updated_at_us = now,
    };
    ESP_LOGI(kTag, "temperature=%.1f C, humidity=%.1f %%", temperature,
             humidity);
}

Reading latest() {
    return reading;
}

}  // namespace dht11
