#include "hardware_diagnostics.hpp"

#include <array>
#include <cstdint>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "board_pins.hpp"

namespace diagnostics {
namespace {

constexpr char kTag[] = "diagnostics";
constexpr int64_t kDebounceUs = 30'000;

struct ButtonState {
    const char* name;
    gpio_num_t pin;
    int stable_level;
    int candidate_level;
    int64_t candidate_since_us;
    bool press_pending;
};

std::array<ButtonState, 4> buttons{{
    {"BRIGHTNESS", board::kButtonPower, 1, 1, 0, false},
    {"LED MODE", board::kButtonMode, 1, 1, 0, false},
    {"SCREEN", board::kButtonScreen, 1, 1, 0, false},
    {"DETAIL", board::kButtonSensor, 1, 1, 0, false},
}};

i2c_master_bus_handle_t i2c_bus = nullptr;

const char* i2c_device_name(const uint8_t address) {
    switch (address) {
        case 0x62:
            return "SCD40";
        case 0x76:
        case 0x77:
            return "BME280/BMP280";
        default:
            return "unknown";
    }
}

}  // namespace

esp_err_t init_buttons() {
    gpio_config_t config{};
    config.pin_bit_mask = (1ULL << board::kButtonPower) |
                          (1ULL << board::kButtonMode) |
                          (1ULL << board::kButtonScreen) |
                          (1ULL << board::kButtonSensor);
    config.mode = GPIO_MODE_INPUT;
    config.pull_up_en = GPIO_PULLUP_DISABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;
    ESP_RETURN_ON_ERROR(gpio_config(&config), kTag,
                        "button GPIO configuration failed");

    const int64_t now = esp_timer_get_time();
    for (auto& button : buttons) {
        const int level = gpio_get_level(button.pin);
        button.stable_level = level;
        button.candidate_level = level;
        button.candidate_since_us = now;
        ESP_LOGI(kTag, "button %-6s GPIO%02d: %s", button.name, button.pin,
                 level == 0 ? "PRESSED" : "released");
    }

    return ESP_OK;
}

void poll_buttons() {
    const int64_t now = esp_timer_get_time();

    for (auto& button : buttons) {
        const int raw_level = gpio_get_level(button.pin);

        if (raw_level != button.candidate_level) {
            button.candidate_level = raw_level;
            button.candidate_since_us = now;
            continue;
        }

        if (button.stable_level != button.candidate_level &&
            now - button.candidate_since_us >= kDebounceUs) {
            button.stable_level = button.candidate_level;
            if (button.stable_level == 0) {
                button.press_pending = true;
            }
            ESP_LOGI(kTag, "button %-6s: %s", button.name,
                     button.stable_level == 0 ? "PRESSED" : "released");
        }
    }
}

bool consume_button_press(const Button button) {
    const size_t index = static_cast<size_t>(button);
    if (index >= buttons.size() || !buttons[index].press_pending) {
        return false;
    }
    buttons[index].press_pending = false;
    return true;
}

bool is_button_pressed(const Button button) {
    const size_t index = static_cast<size_t>(button);
    return index < buttons.size() && buttons[index].stable_level == 0;
}

esp_err_t init_and_scan_i2c() {
    if (i2c_bus == nullptr) {
        i2c_master_bus_config_t config{};
        config.i2c_port = I2C_NUM_0;
        config.sda_io_num = board::kI2cSda;
        config.scl_io_num = board::kI2cScl;
        config.clk_source = I2C_CLK_SRC_DEFAULT;
        config.glitch_ignore_cnt = 7;
        config.flags.enable_internal_pullup = true;

        ESP_RETURN_ON_ERROR(i2c_new_master_bus(&config, &i2c_bus), kTag,
                            "I2C bus initialization failed");
    }

    ESP_LOGI(kTag, "scanning I2C on SDA=GPIO%d, SCL=GPIO%d",
             board::kI2cSda, board::kI2cScl);

    unsigned found = 0;
    for (uint8_t address = 0x08; address <= 0x77; ++address) {
        if (i2c_master_probe(i2c_bus, address, 20) == ESP_OK) {
            ++found;
            ESP_LOGI(kTag, "I2C device: 0x%02X (%s)", address,
                     i2c_device_name(address));
        }
    }

    if (found == 0) {
        ESP_LOGW(kTag,
                 "no I2C devices found; this is expected if J2/J4 are empty");
        ESP_LOGW(kTag,
                 "sensor modules should provide suitable SDA/SCL pull-ups");
    } else {
        ESP_LOGI(kTag, "I2C scan complete: %u device(s)", found);
    }

    return ESP_OK;
}

i2c_master_bus_handle_t i2c_bus_handle() {
    return i2c_bus;
}

}  // namespace diagnostics
