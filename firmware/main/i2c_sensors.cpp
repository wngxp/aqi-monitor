#include "i2c_sensors.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace sensors {
namespace {

constexpr char kTag[] = "sensors";
constexpr uint8_t kScd40Address = 0x62;
constexpr std::array<uint8_t, 2> kBme280Addresses{0x76, 0x77};
constexpr uint32_t kI2cClockHz = 100'000;
constexpr int kI2cTimeoutMs = 100;

constexpr int64_t kScd40MeasurementIntervalUs = 5'000'000;
constexpr int64_t kScd40RetryIntervalUs = 1'000'000;
constexpr int64_t kBme280MeasurementIntervalUs = 2'000'000;

i2c_master_bus_handle_t i2c_bus = nullptr;
i2c_master_dev_handle_t scd40 = nullptr;
i2c_master_dev_handle_t bme280 = nullptr;

int64_t next_scd40_poll_us = 0;
int64_t next_bme280_poll_us = 0;
Scd40Reading scd40_reading{};
Bme280Reading bme280_reading{};

struct Bme280Calibration {
    uint16_t t1;
    int16_t t2;
    int16_t t3;

    uint16_t p1;
    int16_t p2;
    int16_t p3;
    int16_t p4;
    int16_t p5;
    int16_t p6;
    int16_t p7;
    int16_t p8;
    int16_t p9;

    uint8_t h1;
    int16_t h2;
    uint8_t h3;
    int16_t h4;
    int16_t h5;
    int8_t h6;

    int32_t t_fine;
};

Bme280Calibration bme_cal{};

uint16_t little_endian_u16(const uint8_t* bytes) {
    return static_cast<uint16_t>(bytes[0]) |
           (static_cast<uint16_t>(bytes[1]) << 8U);
}

int16_t little_endian_i16(const uint8_t* bytes) {
    return static_cast<int16_t>(little_endian_u16(bytes));
}

int16_t sign_extend_12(const uint16_t value) {
    uint16_t extended = value;
    if ((extended & 0x0800U) != 0U) {
        extended |= 0xF000U;
    }
    return static_cast<int16_t>(extended);
}

esp_err_t add_i2c_device(const uint8_t address,
                         i2c_master_dev_handle_t* handle) {
    i2c_device_config_t config{};
    config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    config.device_address = address;
    config.scl_speed_hz = kI2cClockHz;
    config.scl_wait_us = 20'000;
    return i2c_master_bus_add_device(i2c_bus, &config, handle);
}

esp_err_t write_register(const i2c_master_dev_handle_t device,
                         const uint8_t reg, const uint8_t value) {
    const std::array<uint8_t, 2> payload{reg, value};
    return i2c_master_transmit(device, payload.data(), payload.size(),
                               kI2cTimeoutMs);
}

esp_err_t read_registers(const i2c_master_dev_handle_t device,
                         const uint8_t first_register, uint8_t* data,
                         const size_t data_size) {
    return i2c_master_transmit_receive(device, &first_register, 1, data,
                                       data_size, kI2cTimeoutMs);
}

uint8_t sensirion_crc(const uint8_t* bytes, const size_t size) {
    uint8_t crc = 0xFF;
    for (size_t i = 0; i < size; ++i) {
        crc ^= bytes[i];
        for (unsigned bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x80U) != 0U
                      ? static_cast<uint8_t>((crc << 1U) ^ 0x31U)
                      : static_cast<uint8_t>(crc << 1U);
        }
    }
    return crc;
}

bool valid_sensirion_word(const uint8_t* bytes) {
    return sensirion_crc(bytes, 2) == bytes[2];
}

esp_err_t scd40_send_command(const uint16_t command) {
    const std::array<uint8_t, 2> bytes{
        static_cast<uint8_t>(command >> 8U),
        static_cast<uint8_t>(command & 0xFFU),
    };
    return i2c_master_transmit(scd40, bytes.data(), bytes.size(),
                               kI2cTimeoutMs);
}

esp_err_t scd40_command_and_read(const uint16_t command, uint8_t* data,
                                 const size_t data_size) {
    esp_err_t result = scd40_send_command(command);
    if (result != ESP_OK) {
        return result;
    }

    // SCD4x read commands need a command execution delay and a STOP between
    // the write and read phases. One RTOS tick is longer than the required
    // 1 ms delay for these commands on the current configuration.
    vTaskDelay(1);
    return i2c_master_receive(scd40, data, data_size, kI2cTimeoutMs);
}

esp_err_t init_scd40() {
    if (i2c_master_probe(i2c_bus, kScd40Address, 20) != ESP_OK) {
        ESP_LOGW(kTag, "SCD40 not present at 0x%02X", kScd40Address);
        return ESP_OK;
    }

    esp_err_t result = add_i2c_device(kScd40Address, &scd40);
    if (result != ESP_OK) {
        return result;
    }

    // An MCU reset does not necessarily reset the externally powered sensor.
    // Stop any previous periodic session before starting a known new one.
    result = scd40_send_command(0x3F86);
    if (result == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(500));
    } else {
        ESP_LOGW(kTag, "SCD40 stop-periodic command: %s",
                 esp_err_to_name(result));
    }

    result = scd40_send_command(0x21B1);
    if (result != ESP_OK) {
        ESP_LOGE(kTag, "SCD40 start-periodic command failed: %s",
                 esp_err_to_name(result));
        return result;
    }

    next_scd40_poll_us =
        esp_timer_get_time() + kScd40MeasurementIntervalUs;
    ESP_LOGI(kTag, "SCD40 periodic measurements started");
    return ESP_OK;
}

void poll_scd40(const int64_t now) {
    if (scd40 == nullptr || now < next_scd40_poll_us) {
        return;
    }

    std::array<uint8_t, 3> ready{};
    esp_err_t result =
        scd40_command_and_read(0xE4B8, ready.data(), ready.size());
    if (result != ESP_OK || !valid_sensirion_word(ready.data())) {
        ESP_LOGW(kTag, "SCD40 data-ready read failed%s",
                 result == ESP_OK ? " CRC" : "");
        next_scd40_poll_us = now + kScd40RetryIntervalUs;
        return;
    }

    const uint16_t ready_word =
        (static_cast<uint16_t>(ready[0]) << 8U) | ready[1];
    if ((ready_word & 0x07FFU) == 0U) {
        next_scd40_poll_us = now + kScd40RetryIntervalUs;
        return;
    }

    std::array<uint8_t, 9> data{};
    result = scd40_command_and_read(0xEC05, data.data(), data.size());
    if (result != ESP_OK || !valid_sensirion_word(&data[0]) ||
        !valid_sensirion_word(&data[3]) ||
        !valid_sensirion_word(&data[6])) {
        ESP_LOGW(kTag, "SCD40 measurement read failed%s",
                 result == ESP_OK ? " CRC" : "");
        next_scd40_poll_us = now + kScd40RetryIntervalUs;
        return;
    }

    const uint16_t co2 =
        (static_cast<uint16_t>(data[0]) << 8U) | data[1];
    const uint16_t raw_temperature =
        (static_cast<uint16_t>(data[3]) << 8U) | data[4];
    const uint16_t raw_humidity =
        (static_cast<uint16_t>(data[6]) << 8U) | data[7];

    const double temperature_c =
        -45.0 + (175.0 * static_cast<double>(raw_temperature) / 65'535.0);
    const double humidity_percent =
        100.0 * static_cast<double>(raw_humidity) / 65'535.0;

    ESP_LOGI(kTag, "SCD40: CO2=%u ppm, temperature=%.2f C, humidity=%.2f %%",
             static_cast<unsigned>(co2), temperature_c, humidity_percent);
    scd40_reading = {
        .valid = true,
        .co2_ppm = co2,
        .temperature_c = temperature_c,
        .humidity_percent = humidity_percent,
        .updated_at_us = now,
    };
    next_scd40_poll_us = now + kScd40MeasurementIntervalUs;
}

esp_err_t read_bme280_calibration() {
    std::array<uint8_t, 26> first_block{};
    std::array<uint8_t, 7> humidity_block{};

    esp_err_t result =
        read_registers(bme280, 0x88, first_block.data(), first_block.size());
    if (result != ESP_OK) {
        return result;
    }
    result = read_registers(bme280, 0xE1, humidity_block.data(),
                            humidity_block.size());
    if (result != ESP_OK) {
        return result;
    }

    bme_cal.t1 = little_endian_u16(&first_block[0]);
    bme_cal.t2 = little_endian_i16(&first_block[2]);
    bme_cal.t3 = little_endian_i16(&first_block[4]);
    bme_cal.p1 = little_endian_u16(&first_block[6]);
    bme_cal.p2 = little_endian_i16(&first_block[8]);
    bme_cal.p3 = little_endian_i16(&first_block[10]);
    bme_cal.p4 = little_endian_i16(&first_block[12]);
    bme_cal.p5 = little_endian_i16(&first_block[14]);
    bme_cal.p6 = little_endian_i16(&first_block[16]);
    bme_cal.p7 = little_endian_i16(&first_block[18]);
    bme_cal.p8 = little_endian_i16(&first_block[20]);
    bme_cal.p9 = little_endian_i16(&first_block[22]);
    bme_cal.h1 = first_block[25];
    bme_cal.h2 = little_endian_i16(&humidity_block[0]);
    bme_cal.h3 = humidity_block[2];
    bme_cal.h4 = sign_extend_12(
        (static_cast<uint16_t>(humidity_block[3]) << 4U) |
        (humidity_block[4] & 0x0FU));
    bme_cal.h5 = sign_extend_12(
        (static_cast<uint16_t>(humidity_block[5]) << 4U) |
        (humidity_block[4] >> 4U));
    bme_cal.h6 = static_cast<int8_t>(humidity_block[6]);

    if (bme_cal.t1 == 0U || bme_cal.p1 == 0U) {
        return ESP_ERR_INVALID_RESPONSE;
    }
    return ESP_OK;
}

double compensate_bme280_temperature(const int32_t adc_temperature) {
    const double var1 =
        (static_cast<double>(adc_temperature) / 16'384.0 -
         static_cast<double>(bme_cal.t1) / 1'024.0) *
        static_cast<double>(bme_cal.t2);
    const double scaled =
        static_cast<double>(adc_temperature) / 131'072.0 -
        static_cast<double>(bme_cal.t1) / 8'192.0;
    const double var2 =
        scaled * scaled * static_cast<double>(bme_cal.t3);
    bme_cal.t_fine = static_cast<int32_t>(var1 + var2);
    return (var1 + var2) / 5'120.0;
}

double compensate_bme280_pressure(const int32_t adc_pressure) {
    double var1 = static_cast<double>(bme_cal.t_fine) / 2.0 - 64'000.0;
    double var2 = var1 * var1 * static_cast<double>(bme_cal.p6) / 32'768.0;
    var2 += var1 * static_cast<double>(bme_cal.p5) * 2.0;
    var2 = var2 / 4.0 + static_cast<double>(bme_cal.p4) * 65'536.0;
    var1 =
        (static_cast<double>(bme_cal.p3) * var1 * var1 / 524'288.0 +
         static_cast<double>(bme_cal.p2) * var1) /
        524'288.0;
    var1 =
        (1.0 + var1 / 32'768.0) * static_cast<double>(bme_cal.p1);
    if (var1 == 0.0) {
        return 0.0;
    }

    double pressure = 1'048'576.0 - static_cast<double>(adc_pressure);
    pressure = (pressure - var2 / 4'096.0) * 6'250.0 / var1;
    var1 = static_cast<double>(bme_cal.p9) * pressure * pressure /
           2'147'483'648.0;
    var2 = pressure * static_cast<double>(bme_cal.p8) / 32'768.0;
    pressure +=
        (var1 + var2 + static_cast<double>(bme_cal.p7)) / 16.0;
    return pressure;
}

double compensate_bme280_humidity(const int32_t adc_humidity) {
    double humidity = static_cast<double>(bme_cal.t_fine) - 76'800.0;
    humidity =
        (static_cast<double>(adc_humidity) -
         (static_cast<double>(bme_cal.h4) * 64.0 +
          static_cast<double>(bme_cal.h5) / 16'384.0 * humidity)) *
        (static_cast<double>(bme_cal.h2) / 65'536.0 *
         (1.0 + static_cast<double>(bme_cal.h6) / 67'108'864.0 *
                    humidity *
                    (1.0 + static_cast<double>(bme_cal.h3) /
                               67'108'864.0 * humidity)));
    humidity *=
        1.0 - static_cast<double>(bme_cal.h1) * humidity / 524'288.0;
    return std::clamp(humidity, 0.0, 100.0);
}

esp_err_t init_bme280() {
    uint8_t address = 0;
    for (const uint8_t candidate : kBme280Addresses) {
        if (i2c_master_probe(i2c_bus, candidate, 20) == ESP_OK) {
            address = candidate;
            break;
        }
    }

    if (address == 0U) {
        ESP_LOGW(kTag, "BME280 not present at 0x76 or 0x77");
        return ESP_OK;
    }

    esp_err_t result = add_i2c_device(address, &bme280);
    if (result != ESP_OK) {
        return result;
    }

    uint8_t chip_id = 0;
    result = read_registers(bme280, 0xD0, &chip_id, 1);
    if (result != ESP_OK) {
        return result;
    }
    if (chip_id != 0x60U) {
        ESP_LOGE(kTag,
                 "device at 0x%02X has chip ID 0x%02X, expected BME280 0x60",
                 address, chip_id);
        return ESP_ERR_INVALID_RESPONSE;
    }

    result = read_bme280_calibration();
    if (result != ESP_OK) {
        ESP_LOGE(kTag, "BME280 calibration read failed: %s",
                 esp_err_to_name(result));
        return result;
    }

    // Humidity oversampling x1 must be written before ctrl_meas. Temperature
    // and pressure use x1 oversampling in normal mode with a 1000 ms standby.
    result = write_register(bme280, 0xF2, 0x01);
    if (result == ESP_OK) {
        result = write_register(bme280, 0xF5, 0xA0);
    }
    if (result == ESP_OK) {
        result = write_register(bme280, 0xF4, 0x27);
    }
    if (result != ESP_OK) {
        return result;
    }

    next_bme280_poll_us = esp_timer_get_time() + 100'000;
    ESP_LOGI(kTag, "BME280 initialized at 0x%02X", address);
    return ESP_OK;
}

void poll_bme280(const int64_t now) {
    if (bme280 == nullptr || now < next_bme280_poll_us) {
        return;
    }

    std::array<uint8_t, 8> raw{};
    const esp_err_t result =
        read_registers(bme280, 0xF7, raw.data(), raw.size());
    if (result != ESP_OK) {
        ESP_LOGW(kTag, "BME280 measurement read failed: %s",
                 esp_err_to_name(result));
        next_bme280_poll_us = now + kBme280MeasurementIntervalUs;
        return;
    }

    const int32_t adc_pressure =
        (static_cast<int32_t>(raw[0]) << 12) |
        (static_cast<int32_t>(raw[1]) << 4) |
        (static_cast<int32_t>(raw[2]) >> 4);
    const int32_t adc_temperature =
        (static_cast<int32_t>(raw[3]) << 12) |
        (static_cast<int32_t>(raw[4]) << 4) |
        (static_cast<int32_t>(raw[5]) >> 4);
    const int32_t adc_humidity =
        (static_cast<int32_t>(raw[6]) << 8) |
        static_cast<int32_t>(raw[7]);

    const double temperature_c =
        compensate_bme280_temperature(adc_temperature);
    const double pressure_hpa =
        compensate_bme280_pressure(adc_pressure) / 100.0;
    const double humidity_percent =
        compensate_bme280_humidity(adc_humidity);

    ESP_LOGI(kTag,
             "BME280: temperature=%.2f C, humidity=%.2f %%, "
             "pressure=%.2f hPa",
             temperature_c, humidity_percent, pressure_hpa);
    bme280_reading = {
        .valid = true,
        .temperature_c = temperature_c,
        .humidity_percent = humidity_percent,
        .pressure_hpa = pressure_hpa,
        .updated_at_us = now,
    };
    next_bme280_poll_us = now + kBme280MeasurementIntervalUs;
}

}  // namespace

esp_err_t init_i2c_sensors(const i2c_master_bus_handle_t bus) {
    if (bus == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }
    i2c_bus = bus;

    const esp_err_t scd40_result = init_scd40();
    const esp_err_t bme280_result = init_bme280();

    if (scd40_result != ESP_OK && bme280_result != ESP_OK) {
        return scd40_result;
    }
    return ESP_OK;
}

void poll_i2c_sensors() {
    const int64_t now = esp_timer_get_time();
    poll_scd40(now);
    poll_bme280(now);
}

Scd40Reading latest_scd40() {
    return scd40_reading;
}

Bme280Reading latest_bme280() {
    return bme280_reading;
}

}  // namespace sensors
