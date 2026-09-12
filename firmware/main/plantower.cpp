#include "plantower.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

#include "board_pins.hpp"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace plantower {
namespace {

constexpr char kTag[] = "plantower";
constexpr uart_port_t kUartPort = UART_NUM_1;
constexpr int kBaudRate = 9'600;
constexpr size_t kFrameSize = 32;
constexpr uint16_t kExpectedPayloadLength = 28;
constexpr int64_t kFirstFrameWarningUs = 5'000'000;
constexpr int64_t kRepeatedWarningUs = 10'000'000;
constexpr int64_t kMeasurementLogPeriodUs = 5'000'000;

std::array<uint8_t, kFrameSize> frame{};
size_t frame_index = 0;
bool initialized = false;
bool received_valid_frame = false;
int64_t initialized_at_us = 0;
int64_t next_missing_frame_warning_us = 0;
int64_t next_measurement_log_us = 0;
uint32_t checksum_error_count = 0;
Reading reading{};

uint16_t read_be16(const size_t offset) {
    return static_cast<uint16_t>(
        (static_cast<uint16_t>(frame[offset]) << 8U) |
        static_cast<uint16_t>(frame[offset + 1]));
}

void process_frame() {
    uint16_t calculated_checksum = 0;
    for (size_t index = 0; index < kFrameSize - 2; ++index) {
        calculated_checksum =
            static_cast<uint16_t>(calculated_checksum + frame[index]);
    }

    const uint16_t received_checksum = read_be16(30);
    if (calculated_checksum != received_checksum) {
        ++checksum_error_count;
        ESP_LOGW(kTag,
                 "discarded frame with bad checksum (calculated=0x%04x, "
                 "received=0x%04x, total_errors=%lu)",
                 calculated_checksum, received_checksum,
                 static_cast<unsigned long>(checksum_error_count));
        return;
    }

    received_valid_frame = true;
    const int64_t now = esp_timer_get_time();
    reading = {
        .valid = true,
        .pm1_standard = read_be16(4),
        .pm25_standard = read_be16(6),
        .pm10_standard = read_be16(8),
        .pm1_atmospheric = read_be16(10),
        .pm25_atmospheric = read_be16(12),
        .pm10_atmospheric = read_be16(14),
        .particles_03um = read_be16(16),
        .particles_05um = read_be16(18),
        .particles_10um = read_be16(20),
        .particles_25um = read_be16(22),
        .updated_at_us = now,
    };
    if (next_measurement_log_us == 0 || now >= next_measurement_log_us) {
        ESP_LOGI(kTag,
                 "PM1.0=%u, PM2.5=%u, PM10=%u ug/m3 (atmospheric); "
                 "particles/0.1L: >0.3=%u, >0.5=%u, >1.0=%u, >2.5=%u",
                 read_be16(10), read_be16(12), read_be16(14), read_be16(16),
                 read_be16(18), read_be16(20), read_be16(22));
        next_measurement_log_us = now + kMeasurementLogPeriodUs;
    }

    const uint8_t sensor_error = frame[29];
    if (sensor_error != 0) {
        ESP_LOGW(kTag, "sensor reports error code 0x%02x (version=0x%02x)",
                 sensor_error, frame[28]);
    }
}

void consume_byte(const uint8_t byte) {
    if (frame_index == 0) {
        if (byte == 0x42) {
            frame[frame_index++] = byte;
        }
        return;
    }

    if (frame_index == 1) {
        if (byte == 0x4d) {
            frame[frame_index++] = byte;
        } else if (byte != 0x42) {
            frame_index = 0;
        }
        return;
    }

    frame[frame_index++] = byte;

    if (frame_index == 4 && read_be16(2) != kExpectedPayloadLength) {
        ESP_LOGW(kTag, "discarded frame with unexpected payload length %u",
                 read_be16(2));
        frame_index = 0;
        return;
    }

    if (frame_index == kFrameSize) {
        process_frame();
        frame_index = 0;
    }
}

}  // namespace

esp_err_t init() {
    const gpio_config_t control_pin_config{
        .pin_bit_mask = (1ULL << board::kParticulateSet) |
                        (1ULL << board::kParticulateReset),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&control_pin_config), kTag,
                        "configure SET/RESET pins");

    // Both inputs are active-low. Keep the sensor awake and out of reset.
    ESP_RETURN_ON_ERROR(gpio_set_level(board::kParticulateSet, 1), kTag,
                        "set Plantower SET high");
    ESP_RETURN_ON_ERROR(gpio_set_level(board::kParticulateReset, 1), kTag,
                        "set Plantower RESET high");

    const uart_config_t uart_config{
        .baud_rate = kBaudRate,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .rx_flow_ctrl_thresh = 0,
        .source_clk = UART_SCLK_DEFAULT,
        .flags = {},
    };
    ESP_RETURN_ON_ERROR(uart_param_config(kUartPort, &uart_config), kTag,
                        "configure UART");
    ESP_RETURN_ON_ERROR(
        uart_set_pin(kUartPort, board::kParticulateSensorRxMcuTx,
                     board::kParticulateSensorTxMcuRx, UART_PIN_NO_CHANGE,
                     UART_PIN_NO_CHANGE),
        kTag, "route UART pins");
    ESP_RETURN_ON_ERROR(
        uart_driver_install(kUartPort, 1024, 0, 0, nullptr, 0), kTag,
        "install UART driver");

    initialized = true;
    initialized_at_us = esp_timer_get_time();
    next_missing_frame_warning_us =
        initialized_at_us + kFirstFrameWarningUs;
    ESP_LOGI(kTag,
             "UART1 ready at 9600 8N1 (sensor TX -> GPIO%d, sensor RX <- "
             "GPIO%d, SET GPIO%d high, RESET GPIO%d high)",
             board::kParticulateSensorTxMcuRx,
             board::kParticulateSensorRxMcuTx, board::kParticulateSet,
             board::kParticulateReset);
    ESP_LOGI(kTag, "waiting for active-mode Plantower frames");
    return ESP_OK;
}

void poll() {
    if (!initialized) {
        return;
    }

    std::array<uint8_t, 128> bytes{};
    int received = 0;
    do {
        received = uart_read_bytes(kUartPort, bytes.data(), bytes.size(), 0);
        if (received < 0) {
            ESP_LOGE(kTag, "UART read failed");
            return;
        }
        for (int index = 0; index < received; ++index) {
            consume_byte(bytes[static_cast<size_t>(index)]);
        }
    } while (received == static_cast<int>(bytes.size()));

    const int64_t now = esp_timer_get_time();
    if (!received_valid_frame && now >= next_missing_frame_warning_us) {
        ESP_LOGW(kTag,
                 "no valid Plantower frame yet; check +5V/GND, crossed "
                 "TX/RX, and that SET/RESET are high");
        next_missing_frame_warning_us = now + kRepeatedWarningUs;
    }
}

Reading latest() {
    return reading;
}

}  // namespace plantower
