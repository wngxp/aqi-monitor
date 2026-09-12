#include "status_leds.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

#include "air_quality.hpp"
#include "board_pins.hpp"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "led_strip.h"
#include "led_strip_rmt.h"

namespace status_leds {
namespace {

constexpr char kTag[] = "ws2812";
constexpr size_t kLedCount = 9;
// Physical chain order follows the visible dial: D7 at lower-left, then
// D8..D14 around the left/top/right, ending at D15 at lower-right.
constexpr int64_t kAnimationFrameUs = 40'000;
constexpr int64_t kBreathePeriodUs = 2'400'000;
constexpr int64_t kPulsePeriodUs = 1'200'000;
constexpr int64_t kWaveStepUs = 115'000;

constexpr std::array<uint8_t, 4> kBrightnessLevels{{0, 6, 18, 48}};
constexpr std::array<const char*, 4> kBrightnessNames{{
    "off",
    "low",
    "medium",
    "high",
}};

enum class LedMode {
    kGauge,
    kBreathe,
    kRgb,
    kPulse,
    kWave,
    kSolid,
};

constexpr std::array<LedMode, 6> kModes{{
    LedMode::kGauge,
    LedMode::kBreathe,
    LedMode::kRgb,
    LedMode::kPulse,
    LedMode::kWave,
    LedMode::kSolid,
}};

constexpr std::array<const char*, kModes.size()> kModeNames{{
    "speedometer gauge",
    "breathing",
    "RGB rainbow",
    "pulse",
    "wave",
    "solid severity color",
}};

struct Color {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
};

struct Measurement {
    bool valid;
    int32_t value;
    int32_t minimum;
    int32_t maximum;
    bool neutral_color;
    const char* name;
};

led_strip_handle_t strip = nullptr;
bool initialized = false;
size_t brightness_index = 3;
size_t mode_index = 0;
GaugeSource gauge_source = GaugeSource::kPm25;
bool particulate_valid = false;
uint16_t pm1_value = 0;
uint16_t pm25_value = 0;
uint16_t pm10_value = 0;
bool co2_valid = false;
uint16_t co2_value = 0;
bool temperature_valid = false;
float temperature_value_c = 0.0F;
bool frame_dirty = true;
int64_t next_frame_us = 0;
int64_t animation_epoch_us = 0;

esp_err_t clear_buffer() {
    for (size_t index = 0; index < kLedCount; ++index) {
        ESP_RETURN_ON_ERROR(led_strip_set_pixel(strip, index, 0, 0, 0),
                            kTag, "clear pixel %u",
                            static_cast<unsigned int>(index));
    }
    return ESP_OK;
}

esp_err_t set_pixel(const size_t index, const Color color) {
    return led_strip_set_pixel(strip, index, color.red, color.green,
                               color.blue);
}

Color scale_color(const Color color, const uint16_t scale_256) {
    const auto scale_channel = [scale_256](const uint8_t channel) {
        return static_cast<uint8_t>(
            (static_cast<uint16_t>(channel) * scale_256 + 128U) / 256U);
    };
    return {
        scale_channel(color.red),
        scale_channel(color.green),
        scale_channel(color.blue),
    };
}

Color severity_color(const air_quality::Severity severity,
                     const uint8_t brightness) {
    switch (severity) {
        case air_quality::Severity::kGood:
            return {0, brightness, 0};
        case air_quality::Severity::kModerate:
            return {brightness, brightness, 0};
        case air_quality::Severity::kSensitive:
            return {
                brightness,
                static_cast<uint8_t>(brightness / 4U),
                0,
            };
        case air_quality::Severity::kUnhealthy:
            return {brightness, 0, 0};
    }
    return {};
}

Color neutral_color(const uint8_t brightness) {
    return {
        0,
        static_cast<uint8_t>(
            static_cast<uint16_t>(brightness) * 3U / 4U),
        brightness,
    };
}

Color rgb_color(const uint8_t red, const uint8_t green,
                const uint8_t blue, const uint8_t brightness) {
    const auto scale = [brightness](const uint8_t channel) {
        return static_cast<uint8_t>(
            static_cast<uint16_t>(channel) * brightness / 255U);
    };
    return {scale(red), scale(green), scale(blue)};
}

Color mix_rgb(const std::array<uint8_t, 3>& from,
              const std::array<uint8_t, 3>& to, const float amount,
              const uint8_t brightness) {
    const float bounded = std::clamp(amount, 0.0F, 1.0F);
    const auto mix = [bounded](const uint8_t first,
                               const uint8_t second) {
        return static_cast<uint8_t>(
            static_cast<float>(first) +
            (static_cast<float>(second) - first) * bounded);
    };
    return rgb_color(mix(from[0], to[0]), mix(from[1], to[1]),
                     mix(from[2], to[2]), brightness);
}

Color temperature_color(const float temperature,
                        const uint8_t brightness) {
    constexpr std::array<uint8_t, 3> kBlue{{0x3B, 0x82, 0xF6}};
    constexpr std::array<uint8_t, 3> kGreen{{0x39, 0xD9, 0x8A}};
    constexpr std::array<uint8_t, 3> kOrange{{0xFF, 0x8A, 0x3D}};
    constexpr std::array<uint8_t, 3> kRed{{0xFF, 0x4D, 0x5A}};
    if (temperature <= 5.0F) {
        return rgb_color(kBlue[0], kBlue[1], kBlue[2], brightness);
    }
    if (temperature < 20.0F) {
        return mix_rgb(kBlue, kGreen, (temperature - 5.0F) / 15.0F,
                       brightness);
    }
    if (temperature <= 25.0F) {
        return rgb_color(kGreen[0], kGreen[1], kGreen[2], brightness);
    }
    if (temperature < 32.0F) {
        return mix_rgb(kGreen, kOrange,
                       (temperature - 25.0F) / 7.0F, brightness);
    }
    if (temperature < 40.0F) {
        return mix_rgb(kOrange, kRed,
                       (temperature - 32.0F) / 8.0F, brightness);
    }
    return rgb_color(kRed[0], kRed[1], kRed[2], brightness);
}

Measurement selected_measurement() {
    switch (gauge_source) {
        case GaugeSource::kPm1:
            return {
                particulate_valid, pm1_value, 0, 100, false, "PM1.0",
            };
        case GaugeSource::kPm25:
            return {
                particulate_valid, pm25_value, 0, 100, false, "PM2.5",
            };
        case GaugeSource::kPm10:
            return {
                particulate_valid, pm10_value, 0, 300, false, "PM10",
            };
        case GaugeSource::kCo2:
            return {
                co2_valid, co2_value, 400, 2'000, false, "CO2",
            };
        case GaugeSource::kTemperature:
            return {
                temperature_valid,
                static_cast<int32_t>(temperature_value_c * 10.0F),
                0,
                400,
                false,
                "TEMP",
            };
    }
    return {};
}

Color selected_color(const uint8_t brightness) {
    const Measurement measurement = selected_measurement();
    if (!measurement.valid || measurement.neutral_color) {
        return neutral_color(brightness);
    }
    if (gauge_source == GaugeSource::kTemperature) {
        return temperature_color(temperature_value_c, brightness);
    }
    air_quality::Severity severity = air_quality::Severity::kGood;
    switch (gauge_source) {
        case GaugeSource::kPm1:
            severity = air_quality::pm1_severity(
                static_cast<uint16_t>(measurement.value));
            break;
        case GaugeSource::kPm25:
            severity = air_quality::pm25_severity(
                static_cast<uint16_t>(measurement.value));
            break;
        case GaugeSource::kPm10:
            severity = air_quality::pm10_severity(
                static_cast<uint16_t>(measurement.value));
            break;
        case GaugeSource::kCo2:
            severity = air_quality::co2_severity(
                static_cast<uint16_t>(measurement.value));
            break;
        case GaugeSource::kTemperature:
            break;
    }
    return severity_color(severity, brightness);
}

uint16_t triangle_wave_256(const int64_t elapsed_us,
                           const int64_t period_us) {
    const int64_t position = elapsed_us % period_us;
    const uint32_t doubled =
        static_cast<uint32_t>(position * 512 / period_us);
    return static_cast<uint16_t>(
        doubled <= 256U ? doubled : 512U - doubled);
}

Color rgb_wheel(uint8_t position, const uint8_t brightness) {
    if (position < 85U) {
        return {
            static_cast<uint8_t>(
                static_cast<uint16_t>(brightness) *
                (255U - position * 3U) / 255U),
            static_cast<uint8_t>(
                static_cast<uint16_t>(brightness) *
                position * 3U / 255U),
            0,
        };
    }
    if (position < 170U) {
        position = static_cast<uint8_t>(position - 85U);
        return {
            0,
            static_cast<uint8_t>(
                static_cast<uint16_t>(brightness) *
                (255U - position * 3U) / 255U),
            static_cast<uint8_t>(
                static_cast<uint16_t>(brightness) *
                position * 3U / 255U),
        };
    }
    position = static_cast<uint8_t>(position - 170U);
    return {
        static_cast<uint8_t>(
            static_cast<uint16_t>(brightness) *
            position * 3U / 255U),
        0,
        static_cast<uint8_t>(
            static_cast<uint16_t>(brightness) *
            (255U - position * 3U) / 255U),
    };
}

esp_err_t refresh_cleared_strip() {
    ESP_RETURN_ON_ERROR(clear_buffer(), kTag, "prepare blank frame");
    return led_strip_refresh(strip);
}

esp_err_t show_gauge(const uint8_t brightness) {
    ESP_RETURN_ON_ERROR(clear_buffer(), kTag, "prepare gauge frame");

    const Measurement measurement = selected_measurement();
    if (!measurement.valid) {
        return led_strip_refresh(strip);
    }

    const int32_t bounded =
        std::clamp(measurement.value, measurement.minimum,
                   measurement.maximum);
    const uint32_t numerator =
        static_cast<uint32_t>(bounded - measurement.minimum);
    const uint32_t denominator =
        static_cast<uint32_t>(
            measurement.maximum - measurement.minimum);
    const uint32_t segment_256 =
        numerator * static_cast<uint32_t>(kLedCount) * 256U /
        denominator;
    const size_t full_leds =
        std::min<size_t>(segment_256 / 256U, kLedCount);
    const uint16_t partial =
        full_leds < kLedCount
            ? static_cast<uint16_t>(segment_256 % 256U)
            : 0;
    const Color base_color = selected_color(brightness);

    for (size_t index = 0; index < full_leds; ++index) {
        ESP_RETURN_ON_ERROR(set_pixel(index, base_color), kTag,
                            "set full gauge pixel %u",
                            static_cast<unsigned int>(index));
    }
    if (partial > 0U && full_leds < kLedCount) {
        ESP_RETURN_ON_ERROR(
            set_pixel(full_leds, scale_color(base_color, partial)), kTag,
            "set partial gauge pixel");
    }
    ESP_RETURN_ON_ERROR(led_strip_refresh(strip), kTag,
                        "refresh gauge");
    ESP_LOGI(kTag, "%s gauge: value=%ld, full=%u, partial=%u/256",
             measurement.name,
             static_cast<long>(measurement.value),
             static_cast<unsigned int>(full_leds),
             static_cast<unsigned int>(partial));
    return ESP_OK;
}

esp_err_t show_breathe(const uint8_t brightness,
                       const int64_t elapsed_us) {
    ESP_RETURN_ON_ERROR(clear_buffer(), kTag, "prepare breathing frame");
    const uint16_t wave =
        triangle_wave_256(elapsed_us, kBreathePeriodUs);
    const uint16_t scale =
        static_cast<uint16_t>(32U + wave * 224U / 256U);
    const Color frame_color =
        scale_color(selected_color(brightness), scale);
    for (size_t index = 0; index < kLedCount; ++index) {
        ESP_RETURN_ON_ERROR(set_pixel(index, frame_color), kTag,
                            "set breathing pixel");
    }
    return led_strip_refresh(strip);
}

esp_err_t show_rgb(const uint8_t brightness,
                   const int64_t elapsed_us) {
    ESP_RETURN_ON_ERROR(clear_buffer(), kTag, "prepare RGB frame");
    const uint8_t rotation =
        static_cast<uint8_t>((elapsed_us / 12'000) % 256);
    for (size_t index = 0; index < kLedCount; ++index) {
        const uint8_t position = static_cast<uint8_t>(
            rotation + index * 256U / kLedCount);
        ESP_RETURN_ON_ERROR(
            set_pixel(index, rgb_wheel(position, brightness)), kTag,
            "set RGB pixel");
    }
    return led_strip_refresh(strip);
}

esp_err_t show_pulse(const uint8_t brightness,
                     const int64_t elapsed_us) {
    ESP_RETURN_ON_ERROR(clear_buffer(), kTag, "prepare pulse frame");
    const int64_t position = elapsed_us % kPulsePeriodUs;
    uint16_t scale = 18;
    if (position < 360'000) {
        scale = static_cast<uint16_t>(
            256 - position * 238 / 360'000);
    }
    const Color frame_color =
        scale_color(selected_color(brightness), scale);
    for (size_t index = 0; index < kLedCount; ++index) {
        ESP_RETURN_ON_ERROR(set_pixel(index, frame_color), kTag,
                            "set pulse pixel");
    }
    return led_strip_refresh(strip);
}

esp_err_t show_wave(const uint8_t brightness,
                    const int64_t elapsed_us) {
    ESP_RETURN_ON_ERROR(clear_buffer(), kTag, "prepare wave frame");
    const size_t head =
        static_cast<size_t>(elapsed_us / kWaveStepUs) % kLedCount;
    constexpr std::array<uint16_t, 3> kTailScales{{256, 112, 38}};
    const Color base_color = selected_color(brightness);
    for (size_t tail = 0; tail < kTailScales.size(); ++tail) {
        const size_t index = (head + kLedCount - tail) % kLedCount;
        ESP_RETURN_ON_ERROR(
            set_pixel(index, scale_color(base_color, kTailScales[tail])),
            kTag, "set wave pixel");
    }
    return led_strip_refresh(strip);
}

esp_err_t show_solid(const uint8_t brightness) {
    ESP_RETURN_ON_ERROR(clear_buffer(), kTag, "prepare solid frame");
    const Color frame_color = selected_color(brightness);
    for (size_t index = 0; index < kLedCount; ++index) {
        ESP_RETURN_ON_ERROR(set_pixel(index, frame_color), kTag,
                            "set solid pixel");
    }
    return led_strip_refresh(strip);
}

bool is_animated(const LedMode mode) {
    return mode != LedMode::kGauge && mode != LedMode::kSolid;
}

esp_err_t show_frame(const int64_t now) {
    const uint8_t brightness = kBrightnessLevels[brightness_index];
    if (brightness == 0U) {
        return refresh_cleared_strip();
    }

    const int64_t elapsed_us = now - animation_epoch_us;
    switch (kModes[mode_index]) {
        case LedMode::kGauge:
            return show_gauge(brightness);
        case LedMode::kBreathe:
            return show_breathe(brightness, elapsed_us);
        case LedMode::kRgb:
            return show_rgb(brightness, elapsed_us);
        case LedMode::kPulse:
            return show_pulse(brightness, elapsed_us);
        case LedMode::kWave:
            return show_wave(brightness, elapsed_us);
        case LedMode::kSolid:
            return show_solid(brightness);
    }
    return ESP_OK;
}

}  // namespace

esp_err_t init() {
    const led_strip_config_t strip_config{
        .strip_gpio_num = board::kLedData,
        .max_leds = kLedCount,
        .led_model = LED_MODEL_WS2812,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
        .flags = {
            .invert_out = false,
        },
    };
    const led_strip_rmt_config_t rmt_config{
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 10'000'000,
        .mem_block_symbols = 64,
        .flags = {
            .with_dma = false,
        },
    };

    ESP_RETURN_ON_ERROR(
        led_strip_new_rmt_device(&strip_config, &rmt_config, &strip), kTag,
        "create RMT LED strip");
    ESP_RETURN_ON_ERROR(led_strip_clear(strip), kTag, "clear LED strip");

    initialized = true;
    animation_epoch_us = esp_timer_get_time();
    next_frame_us = animation_epoch_us;
    frame_dirty = true;
    ESP_LOGI(kTag,
             "nine WS2812B LEDs ready on GPIO%d; brightness=high, "
             "mode=speedometer gauge",
             board::kLedData);
    return ESP_OK;
}

void poll() {
    if (!initialized) {
        return;
    }

    const int64_t now = esp_timer_get_time();
    const bool animated =
        kBrightnessLevels[brightness_index] > 0U &&
        is_animated(kModes[mode_index]);
    if (!frame_dirty && (!animated || now < next_frame_us)) {
        return;
    }
    if (animated) {
        next_frame_us = now + kAnimationFrameUs;
    }

    const esp_err_t result = show_frame(now);
    if (result != ESP_OK) {
        ESP_LOGE(kTag, "could not update LEDs: %s",
                 esp_err_to_name(result));
    }
    frame_dirty = false;
}

void set_gauge_source(const GaugeSource source) {
    if (gauge_source == source) {
        return;
    }
    gauge_source = source;
    frame_dirty = true;
}

void cycle_brightness() {
    brightness_index =
        (brightness_index + 1U) % kBrightnessLevels.size();
    frame_dirty = true;
    ESP_LOGI(kTag, "brightness: %s (%u/255)",
             kBrightnessNames[brightness_index],
             static_cast<unsigned int>(
                 kBrightnessLevels[brightness_index]));
}

void cycle_mode() {
    mode_index = (mode_index + 1U) % kModes.size();
    animation_epoch_us = esp_timer_get_time();
    next_frame_us = animation_epoch_us;
    frame_dirty = true;
    ESP_LOGI(kTag, "mode: %s", kModeNames[mode_index]);
}

void update_readings(const bool new_particulate_valid,
                     const uint16_t new_pm1, const uint16_t new_pm25,
                     const uint16_t new_pm10, const bool new_co2_valid,
                     const uint16_t new_co2_ppm,
                     const bool new_temperature_valid,
                     const float new_temperature_c) {
    if (particulate_valid != new_particulate_valid ||
        pm1_value != new_pm1 || pm25_value != new_pm25 ||
        pm10_value != new_pm10 || co2_valid != new_co2_valid ||
        co2_value != new_co2_ppm ||
        temperature_valid != new_temperature_valid ||
        temperature_value_c != new_temperature_c) {
        particulate_valid = new_particulate_valid;
        pm1_value = new_pm1;
        pm25_value = new_pm25;
        pm10_value = new_pm10;
        co2_valid = new_co2_valid;
        co2_value = new_co2_ppm;
        temperature_valid = new_temperature_valid;
        temperature_value_c = new_temperature_c;
        frame_dirty = true;
    }
}

}  // namespace status_leds
