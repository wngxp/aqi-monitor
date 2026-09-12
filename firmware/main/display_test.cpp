#include "display_test.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <sys/lock.h>

#include "board_pins.hpp"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_lcd_gc9a01.h"
#include "esp_lcd_io_spi.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"

#include "air_quality.hpp"

namespace display {
namespace {

constexpr char kTag[] = "display";
constexpr spi_host_device_t kSpiHost = SPI2_HOST;
constexpr int kWidth = 240;
constexpr int kHeight = 240;
constexpr int kPixelClockHz = 10'000'000;
constexpr int kDrawBufferRows = 40;
constexpr int kLvglTickPeriodMs = 2;
constexpr int kLvglTaskStackBytes = 8'192;
constexpr UBaseType_t kLvglTaskPriority = 2;
constexpr int64_t kCo2MessageDurationUs = 2'800'000;

constexpr uint32_t kBackgroundTopHex = 0x0C2038;
constexpr uint32_t kBackgroundBottomHex = 0x02060D;
constexpr uint32_t kSurfaceHex = 0x101D2E;
constexpr uint32_t kTrackHex = 0x293A50;
constexpr uint32_t kPrimaryTextHex = 0xF2F3EE;
constexpr uint32_t kSecondaryTextHex = 0x8FA1B5;
constexpr uint32_t kLightBackgroundTopHex = 0xF8FBFF;
constexpr uint32_t kLightBackgroundBottomHex = 0xDCE8F3;
constexpr uint32_t kLightSurfaceHex = 0xE6EDF4;
constexpr uint32_t kLightTrackHex = 0xB8C7D5;
constexpr uint32_t kLightPrimaryTextHex = 0x102033;
constexpr uint32_t kLightSecondaryTextHex = 0x53687D;
constexpr uint32_t kAccentTextHex = 0x07111F;
constexpr uint32_t kGreenHex = 0x39D98A;
constexpr uint32_t kYellowHex = 0xF6C344;
constexpr uint32_t kOrangeHex = 0xFF8A3D;
constexpr uint32_t kRedHex = 0xFF4D5A;
constexpr uint32_t kCyanHex = 0x32C5FF;
constexpr uint32_t kBlueHex = 0x3B82F6;

struct MetricPage {
    lv_obj_t* page;
    lv_obj_t* heading;
    lv_obj_t* arc;
    lv_obj_t* value;
    lv_obj_t* metric;
    lv_obj_t* pill;
    lv_obj_t* pill_label;
    lv_obj_t* footer;
};

struct EnvironmentPage {
    lv_obj_t* page;
    lv_obj_t* arc;
    lv_obj_t* source;
    lv_obj_t* temperature;
    lv_obj_t* metric;
    lv_obj_t* pill;
    lv_obj_t* pill_label;
    lv_obj_t* footer;
};

esp_lcd_panel_io_handle_t panel_io = nullptr;
esp_lcd_panel_handle_t panel = nullptr;
lv_display_t* lvgl_display = nullptr;
lv_obj_t* root_screen = nullptr;
MetricPage particulate_page{};
MetricPage co2_page{};
EnvironmentPage environment_page{};
esp_timer_handle_t lvgl_tick_timer = nullptr;
_lock_t lvgl_api_lock;

bool initialized = false;
bool enabled = true;
bool light_theme = false;
Screen current_screen = Screen::kParticulates;
EnvironmentSource environment_source = EnvironmentSource::kDht11;
ParticulateMetric particulate_metric = ParticulateMetric::kPm25;
DashboardData dashboard_data{};
int64_t co2_message_until_us = 0;

lv_color_t color(const uint32_t hex) {
    return lv_color_hex(hex);
}

uint32_t background_top_hex() {
    return light_theme ? kLightBackgroundTopHex : kBackgroundTopHex;
}

uint32_t background_bottom_hex() {
    return light_theme ? kLightBackgroundBottomHex
                       : kBackgroundBottomHex;
}

uint32_t surface_hex() {
    return light_theme ? kLightSurfaceHex : kSurfaceHex;
}

uint32_t track_hex() {
    return light_theme ? kLightTrackHex : kTrackHex;
}

uint32_t primary_text_hex() {
    return light_theme ? kLightPrimaryTextHex : kPrimaryTextHex;
}

uint32_t secondary_text_hex() {
    return light_theme ? kLightSecondaryTextHex : kSecondaryTextHex;
}

uint32_t severity_hex(const air_quality::Severity severity) {
    switch (severity) {
        case air_quality::Severity::kGood:
            return kGreenHex;
        case air_quality::Severity::kModerate:
            return kYellowHex;
        case air_quality::Severity::kSensitive:
            return kOrangeHex;
        case air_quality::Severity::kUnhealthy:
            return kRedHex;
    }
    return primary_text_hex();
}

void make_plain(lv_obj_t* object) {
    lv_obj_remove_style_all(object);
    lv_obj_remove_flag(object, LV_OBJ_FLAG_SCROLLABLE);
}

lv_obj_t* create_label(lv_obj_t* parent, const char* text,
                       const lv_font_t* font, const uint32_t color_hex,
                       const lv_align_t alignment, const int x,
                       const int y) {
    lv_obj_t* label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color(color_hex), 0);
    lv_obj_align(label, alignment, x, y);
    return label;
}

lv_obj_t* create_page() {
    lv_obj_t* page = lv_obj_create(root_screen);
    make_plain(page);
    lv_obj_set_size(page, kWidth, kHeight);
    lv_obj_center(page);
    lv_obj_set_style_bg_opa(page, LV_OPA_TRANSP, 0);
    return page;
}

MetricPage create_metric_page(const char* heading,
                              const char* metric_text) {
    MetricPage page{};
    page.page = create_page();

    page.heading =
        create_label(page.page, heading, &lv_font_montserrat_14,
                     secondary_text_hex(), LV_ALIGN_TOP_MID, 0, 15);
    lv_obj_set_style_text_letter_space(page.heading, 2, 0);

    page.arc = lv_arc_create(page.page);
    lv_obj_set_size(page.arc, 174, 174);
    lv_obj_align(page.arc, LV_ALIGN_CENTER, 0, -4);
    lv_arc_set_range(page.arc, 0, 100);
    lv_arc_set_bg_angles(page.arc, 138, 402);
    lv_arc_set_value(page.arc, 0);
    lv_obj_remove_style(page.arc, nullptr, LV_PART_KNOB);
    lv_obj_remove_flag(page.arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(page.arc, 4, LV_PART_MAIN);
    lv_obj_set_style_arc_width(page.arc, 5, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(page.arc, color(track_hex()), LV_PART_MAIN);
    lv_obj_set_style_arc_color(page.arc, color(kGreenHex),
                               LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(page.arc, true, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(page.arc, true, LV_PART_INDICATOR);

    page.value =
        create_label(page.page, "--", &lv_font_montserrat_48,
                     primary_text_hex(), LV_ALIGN_CENTER, 0, -17);
    page.metric =
        create_label(page.page, metric_text, &lv_font_montserrat_14,
                     secondary_text_hex(), LV_ALIGN_CENTER, 0, 25);
    lv_obj_set_style_text_align(page.metric, LV_TEXT_ALIGN_CENTER, 0);

    page.pill = lv_obj_create(page.page);
    make_plain(page.pill);
    lv_obj_set_size(page.pill, 122, 27);
    lv_obj_align(page.pill, LV_ALIGN_CENTER, 0, 66);
    lv_obj_set_style_radius(page.pill, 14, 0);
    lv_obj_set_style_bg_color(page.pill, color(surface_hex()), 0);
    lv_obj_set_style_bg_opa(page.pill, LV_OPA_COVER, 0);

    page.pill_label =
        create_label(page.pill, "WAITING", &lv_font_montserrat_12,
                     secondary_text_hex(), LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_text_letter_space(page.pill_label, 1, 0);

    page.footer =
        create_label(page.page, "", &lv_font_montserrat_12,
                     secondary_text_hex(), LV_ALIGN_BOTTOM_MID, 0, -18);
    return page;
}

EnvironmentPage create_environment_page() {
    EnvironmentPage page{};
    page.page = create_page();

    page.source =
        create_label(page.page, "ENVIRONMENT / DHT11",
                     &lv_font_montserrat_14, secondary_text_hex(),
                     LV_ALIGN_TOP_MID, 0, 15);
    lv_obj_set_style_text_letter_space(page.source, 1, 0);

    page.arc = lv_arc_create(page.page);
    lv_obj_set_size(page.arc, 174, 174);
    lv_obj_align(page.arc, LV_ALIGN_CENTER, 0, -4);
    lv_arc_set_range(page.arc, 0, 400);
    lv_arc_set_bg_angles(page.arc, 138, 402);
    lv_arc_set_value(page.arc, 0);
    lv_obj_remove_style(page.arc, nullptr, LV_PART_KNOB);
    lv_obj_remove_flag(page.arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(page.arc, 4, LV_PART_MAIN);
    lv_obj_set_style_arc_width(page.arc, 5, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(page.arc, color(track_hex()), LV_PART_MAIN);
    lv_obj_set_style_arc_color(page.arc, color(kGreenHex),
                               LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(page.arc, true, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(page.arc, true, LV_PART_INDICATOR);

    page.temperature =
        create_label(page.page, "--.-", &lv_font_montserrat_48,
                     primary_text_hex(), LV_ALIGN_CENTER, 0, -17);
    page.metric =
        create_label(page.page, "TEMPERATURE  C",
                     &lv_font_montserrat_14, secondary_text_hex(),
                     LV_ALIGN_CENTER, 0, 25);

    page.pill = lv_obj_create(page.page);
    make_plain(page.pill);
    lv_obj_set_size(page.pill, 128, 27);
    lv_obj_align(page.pill, LV_ALIGN_CENTER, 0, 66);
    lv_obj_set_style_radius(page.pill, 14, 0);
    lv_obj_set_style_bg_color(page.pill, color(surface_hex()), 0);
    lv_obj_set_style_bg_opa(page.pill, LV_OPA_COVER, 0);
    page.pill_label =
        create_label(page.pill, "WAITING", &lv_font_montserrat_12,
                     secondary_text_hex(), LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_text_letter_space(page.pill_label, 1, 0);

    page.footer =
        create_label(page.page, "HUM -- %      ---- HPA",
                     &lv_font_montserrat_12, secondary_text_hex(),
                     LV_ALIGN_BOTTOM_MID, 0, -18);
    return page;
}

void set_metric_accent(const MetricPage& page, const uint32_t accent_hex,
                       const char* status) {
    lv_obj_set_style_arc_color(page.arc, color(accent_hex),
                               LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(page.pill, color(accent_hex), 0);
    lv_obj_set_style_text_color(page.pill_label, color(kAccentTextHex), 0);
    lv_label_set_text(page.pill_label, status);
}

void set_metric_waiting(const MetricPage& page) {
    lv_arc_set_value(page.arc, 0);
    lv_label_set_text(page.value, "--");
    lv_obj_set_style_bg_color(page.pill, color(surface_hex()), 0);
    lv_obj_set_style_text_color(page.pill_label,
                                color(secondary_text_hex()), 0);
    lv_label_set_text(page.pill_label, "WAITING");
}

void refresh_particulates_locked() {
    uint16_t spotlight_value = dashboard_data.pm25;
    const char* metric_text = "PM2.5  UG/M3\nFINE PARTICLES";
    air_quality::Severity severity =
        air_quality::pm25_severity(dashboard_data.pm25);
    const char* status = air_quality::pm25_label(dashboard_data.pm25);
    int32_t progress =
        static_cast<int32_t>(
            std::min<uint16_t>(dashboard_data.pm25, 100));
    switch (particulate_metric) {
        case ParticulateMetric::kPm25:
            break;
        case ParticulateMetric::kPm1:
            spotlight_value = dashboard_data.pm1;
            metric_text = "PM1.0  UG/M3\nFINE PARTICLES";
            severity = air_quality::pm1_severity(dashboard_data.pm1);
            status = air_quality::pm1_label(dashboard_data.pm1);
            progress = static_cast<int32_t>(
                std::min<uint16_t>(dashboard_data.pm1, 100));
            break;
        case ParticulateMetric::kPm10:
            spotlight_value = dashboard_data.pm10;
            metric_text = "PM10  UG/M3\nCOARSE DUST";
            severity =
                air_quality::pm10_severity(dashboard_data.pm10);
            status = air_quality::pm10_label(dashboard_data.pm10);
            progress = static_cast<int32_t>(
                std::min<uint32_t>(dashboard_data.pm10, 300U) *
                100U / 300U);
            break;
    }
    lv_label_set_text(particulate_page.metric, metric_text);

    if (!dashboard_data.pm_valid) {
        set_metric_waiting(particulate_page);
        lv_label_set_text(particulate_page.footer, "PLANTOWER STARTING");
        return;
    }

    lv_label_set_text_fmt(particulate_page.value, "%u",
                          spotlight_value);
    lv_arc_set_value(particulate_page.arc, progress);
    set_metric_accent(particulate_page, severity_hex(severity), status);

    if (particulate_metric == ParticulateMetric::kPm25) {
        lv_label_set_text_fmt(particulate_page.footer,
                              "PM1  %u      PM10  %u",
                              dashboard_data.pm1,
                              dashboard_data.pm10);
    } else if (particulate_metric == ParticulateMetric::kPm1) {
        lv_label_set_text_fmt(particulate_page.footer,
                              "PM2.5  %u      PM10  %u",
                              dashboard_data.pm25,
                              dashboard_data.pm10);
    } else {
        lv_label_set_text_fmt(particulate_page.footer,
                              "PM1  %u      PM2.5  %u",
                              dashboard_data.pm1,
                              dashboard_data.pm25);
    }
}

bool co2_message_active() {
    return co2_message_until_us > esp_timer_get_time();
}

void refresh_co2_footer_locked() {
    if (co2_message_active()) {
        lv_label_set_text(co2_page.footer,
                          "NO OTHER SENSOR. JUST ME :)");
    } else if (dashboard_data.co2_valid) {
        lv_label_set_text(co2_page.footer, "SCD40  LIVE");
    } else {
        lv_label_set_text(co2_page.footer, "SCD40 STARTING");
    }
}

void refresh_co2_locked() {
    if (!dashboard_data.co2_valid) {
        set_metric_waiting(co2_page);
        refresh_co2_footer_locked();
        return;
    }

    const uint16_t co2 = dashboard_data.co2_ppm;
    const auto severity = air_quality::co2_severity(co2);
    const uint32_t bounded =
        std::clamp<uint32_t>(co2, 400U, 2'000U);
    const int32_t progress =
        static_cast<int32_t>((bounded - 400U) * 100U / 1'600U);
    lv_label_set_text_fmt(co2_page.value, "%u", co2);
    lv_arc_set_value(co2_page.arc, progress);
    set_metric_accent(co2_page, severity_hex(severity),
                      air_quality::co2_label(co2));
    refresh_co2_footer_locked();
}

uint32_t mix_hex(const uint32_t from, const uint32_t to,
                 const double amount) {
    const double bounded = std::clamp(amount, 0.0, 1.0);
    const auto mix_channel = [bounded](const uint32_t first,
                                       const uint32_t second) {
        return static_cast<uint32_t>(
            first + (static_cast<double>(second) - first) * bounded);
    };
    const uint32_t red =
        mix_channel((from >> 16U) & 0xFFU, (to >> 16U) & 0xFFU);
    const uint32_t green =
        mix_channel((from >> 8U) & 0xFFU, (to >> 8U) & 0xFFU);
    const uint32_t blue =
        mix_channel(from & 0xFFU, to & 0xFFU);
    return (red << 16U) | (green << 8U) | blue;
}

uint32_t temperature_accent_hex(const double temperature) {
    if (temperature <= 5.0) {
        return kBlueHex;
    }
    if (temperature < 20.0) {
        return mix_hex(kBlueHex, kGreenHex,
                       (temperature - 5.0) / 15.0);
    }
    if (temperature <= 25.0) {
        return kGreenHex;
    }
    if (temperature < 32.0) {
        return mix_hex(kGreenHex, kOrangeHex,
                       (temperature - 25.0) / 7.0);
    }
    if (temperature < 40.0) {
        return mix_hex(kOrangeHex, kRedHex,
                       (temperature - 32.0) / 8.0);
    }
    return kRedHex;
}

const char* temperature_status(const double temperature) {
    if (temperature < 10.0) {
        return "COLD";
    }
    if (temperature < 20.0) {
        return "COOL";
    }
    if (temperature <= 25.0) {
        return "COMFORTABLE";
    }
    if (temperature < 30.0) {
        return "WARM";
    }
    return "HOT";
}

void refresh_environment_locked() {
    const bool use_dht =
        environment_source == EnvironmentSource::kDht11;
    lv_label_set_text(environment_page.source,
                      use_dht ? "ENVIRONMENT / DHT11"
                              : "ENVIRONMENT / BME280");
    lv_obj_set_style_text_color(environment_page.source,
                                color(use_dht ? kCyanHex : kOrangeHex), 0);

    const bool valid =
        use_dht ? dashboard_data.dht_valid : dashboard_data.bme_valid;
    const double temperature =
        use_dht ? dashboard_data.dht_temperature_c
                : dashboard_data.bme_temperature_c;
    const double humidity =
        use_dht ? dashboard_data.dht_humidity_percent
                : dashboard_data.bme_humidity_percent;

    char text[64];
    if (valid) {
        std::snprintf(text, sizeof(text), "%.1f", temperature);
        lv_label_set_text(environment_page.temperature, text);
        lv_arc_set_value(
            environment_page.arc,
            static_cast<int32_t>(
                std::clamp(temperature, 0.0, 40.0) * 10.0));
        const uint32_t accent = temperature_accent_hex(temperature);
        lv_obj_set_style_arc_color(environment_page.arc, color(accent),
                                   LV_PART_INDICATOR);
        lv_obj_set_style_bg_color(environment_page.pill, color(accent), 0);
        lv_obj_set_style_text_color(environment_page.pill_label,
                                    color(kAccentTextHex), 0);
        lv_label_set_text(environment_page.pill_label,
                          temperature_status(temperature));
    } else {
        lv_label_set_text(environment_page.temperature, "--.-");
        lv_arc_set_value(environment_page.arc, 0);
        lv_obj_set_style_bg_color(environment_page.pill,
                                  color(surface_hex()), 0);
        lv_obj_set_style_text_color(environment_page.pill_label,
                                    color(secondary_text_hex()), 0);
        lv_label_set_text(environment_page.pill_label, "WAITING");
    }

    if (valid && dashboard_data.bme_valid) {
        std::snprintf(text, sizeof(text), "HUM %.0f %%      %.0f HPA",
                      humidity, dashboard_data.pressure_hpa);
    } else if (valid) {
        std::snprintf(text, sizeof(text), "HUM %.0f %%      ---- HPA",
                      humidity);
    } else if (dashboard_data.bme_valid) {
        std::snprintf(text, sizeof(text), "HUM -- %%      %.0f HPA",
                      dashboard_data.pressure_hpa);
    } else {
        std::snprintf(text, sizeof(text), "HUM -- %%      ---- HPA");
    }
    lv_label_set_text(environment_page.footer, text);
}

void refresh_all_locked() {
    refresh_particulates_locked();
    refresh_environment_locked();
    refresh_co2_locked();
}

void apply_metric_theme_locked(const MetricPage& page) {
    lv_obj_set_style_text_color(page.heading,
                                color(secondary_text_hex()), 0);
    lv_obj_set_style_text_color(page.value, color(primary_text_hex()), 0);
    lv_obj_set_style_text_color(page.metric,
                                color(secondary_text_hex()), 0);
    lv_obj_set_style_text_color(page.footer,
                                color(secondary_text_hex()), 0);
    lv_obj_set_style_arc_color(page.arc, color(track_hex()), LV_PART_MAIN);
}

void apply_theme_locked() {
    lv_obj_set_style_bg_color(root_screen, color(background_top_hex()), 0);
    lv_obj_set_style_bg_grad_color(
        root_screen, color(background_bottom_hex()), 0);

    apply_metric_theme_locked(particulate_page);
    apply_metric_theme_locked(co2_page);
    lv_obj_set_style_text_color(environment_page.temperature,
                                color(primary_text_hex()), 0);
    lv_obj_set_style_text_color(environment_page.metric,
                                color(secondary_text_hex()), 0);
    lv_obj_set_style_text_color(environment_page.footer,
                                color(secondary_text_hex()), 0);
    lv_obj_set_style_arc_color(environment_page.arc, color(track_hex()),
                               LV_PART_MAIN);

    refresh_all_locked();
    lv_obj_invalidate(root_screen);
}

void show_current_page_locked() {
    lv_obj_add_flag(particulate_page.page, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(environment_page.page, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(co2_page.page, LV_OBJ_FLAG_HIDDEN);

    switch (current_screen) {
        case Screen::kParticulates:
            lv_obj_remove_flag(particulate_page.page, LV_OBJ_FLAG_HIDDEN);
            break;
        case Screen::kEnvironment:
            lv_obj_remove_flag(environment_page.page, LV_OBJ_FLAG_HIDDEN);
            break;
        case Screen::kCo2:
            lv_obj_remove_flag(co2_page.page, LV_OBJ_FLAG_HIDDEN);
            break;
    }
}

void create_dashboard_locked() {
    root_screen = lv_obj_create(nullptr);
    lv_obj_remove_flag(root_screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(root_screen, color(background_top_hex()), 0);
    lv_obj_set_style_bg_grad_color(root_screen,
                                   color(background_bottom_hex()), 0);
    lv_obj_set_style_bg_grad_dir(root_screen, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(root_screen, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(root_screen, 0, 0);
    lv_obj_set_style_pad_all(root_screen, 0, 0);

    particulate_page =
        create_metric_page("AIR QUALITY", "PM2.5  UG/M3");
    environment_page = create_environment_page();
    co2_page = create_metric_page("INDOOR AIR", "CO2  PPM");
    refresh_all_locked();
    show_current_page_locked();
    lv_screen_load(root_screen);
}

bool notify_lvgl_flush_ready(esp_lcd_panel_io_handle_t,
                             esp_lcd_panel_io_event_data_t*, void* context) {
    lv_display_flush_ready(static_cast<lv_display_t*>(context));
    return false;
}

void flush_lvgl(lv_display_t* display_handle, const lv_area_t* area,
                uint8_t* pixel_map) {
    const int width = area->x2 - area->x1 + 1;
    const int height = area->y2 - area->y1 + 1;
    lv_draw_sw_rgb565_swap(pixel_map,
                           static_cast<uint32_t>(width * height));
    const esp_err_t result = esp_lcd_panel_draw_bitmap(
        static_cast<esp_lcd_panel_handle_t>(
            lv_display_get_user_data(display_handle)),
        area->x1, area->y1, area->x2 + 1, area->y2 + 1, pixel_map);
    if (result != ESP_OK) {
        lv_display_flush_ready(display_handle);
    }
}

void increment_lvgl_tick(void*) {
    lv_tick_inc(kLvglTickPeriodMs);
}

void lvgl_task(void*) {
    ESP_LOGI(kTag, "LVGL rendering task started");
    while (true) {
        _lock_acquire(&lvgl_api_lock);
        uint32_t delay_ms = lv_timer_handler();
        _lock_release(&lvgl_api_lock);
        delay_ms = std::clamp<uint32_t>(delay_ms, 5U, 100U);
        vTaskDelay(pdMS_TO_TICKS(delay_ms));
    }
}

esp_err_t initialize_panel() {
    spi_bus_config_t bus_config{};
    bus_config.sclk_io_num = board::kTftSclk;
    bus_config.mosi_io_num = board::kTftMosi;
    bus_config.miso_io_num = GPIO_NUM_NC;
    bus_config.quadwp_io_num = GPIO_NUM_NC;
    bus_config.quadhd_io_num = GPIO_NUM_NC;
    bus_config.max_transfer_sz =
        kWidth * kDrawBufferRows * sizeof(lv_color16_t);
    ESP_RETURN_ON_ERROR(
        spi_bus_initialize(kSpiHost, &bus_config, SPI_DMA_CH_AUTO), kTag,
        "initialize SPI bus");

    esp_lcd_panel_io_spi_config_t io_config{};
    io_config.cs_gpio_num = board::kTftCs;
    io_config.dc_gpio_num = board::kTftDc;
    io_config.spi_mode = 0;
    io_config.pclk_hz = kPixelClockHz;
    io_config.trans_queue_depth = 10;
    io_config.lcd_cmd_bits = 8;
    io_config.lcd_param_bits = 8;
    ESP_RETURN_ON_ERROR(
        esp_lcd_new_panel_io_spi(
            static_cast<esp_lcd_spi_bus_handle_t>(kSpiHost), &io_config,
            &panel_io),
        kTag, "create GC9A01 panel IO");

    esp_lcd_panel_dev_config_t panel_config{};
    panel_config.reset_gpio_num = board::kTftReset;
    panel_config.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR;
    panel_config.bits_per_pixel = 16;
    ESP_RETURN_ON_ERROR(
        esp_lcd_new_panel_gc9a01(panel_io, &panel_config, &panel), kTag,
        "create GC9A01 panel");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(panel), kTag, "reset GC9A01");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(panel), kTag,
                        "initialize GC9A01");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_invert_color(panel, true), kTag,
                        "enable GC9A01 color inversion");

    // The installed panel is horizontally mirrored, but vertically correct.
    ESP_RETURN_ON_ERROR(esp_lcd_panel_mirror(panel, true, false), kTag,
                        "set horizontal mirror correction");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(panel, true), kTag,
                        "enable GC9A01");
    return ESP_OK;
}

esp_err_t initialize_lvgl() {
    lv_init();
    lvgl_display = lv_display_create(kWidth, kHeight);
    if (lvgl_display == nullptr) {
        return ESP_ERR_NO_MEM;
    }

    const size_t draw_buffer_size =
        static_cast<size_t>(kWidth) * kDrawBufferRows *
        sizeof(lv_color16_t);
    void* buffer_a =
        spi_bus_dma_memory_alloc(kSpiHost, draw_buffer_size, 0);
    void* buffer_b =
        spi_bus_dma_memory_alloc(kSpiHost, draw_buffer_size, 0);
    if (buffer_a == nullptr || buffer_b == nullptr) {
        return ESP_ERR_NO_MEM;
    }

    lv_display_set_buffers(lvgl_display, buffer_a, buffer_b,
                           draw_buffer_size,
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_user_data(lvgl_display, panel);
    lv_display_set_color_format(lvgl_display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_flush_cb(lvgl_display, flush_lvgl);

    const esp_lcd_panel_io_callbacks_t callbacks{
        .on_color_trans_done = notify_lvgl_flush_ready,
    };
    ESP_RETURN_ON_ERROR(
        esp_lcd_panel_io_register_event_callbacks(panel_io, &callbacks,
                                                  lvgl_display),
        kTag, "register LVGL flush callback");

    const esp_timer_create_args_t timer_args{
        .callback = increment_lvgl_tick,
        .arg = nullptr,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "lvgl_tick",
        .skip_unhandled_events = true,
    };
    ESP_RETURN_ON_ERROR(
        esp_timer_create(&timer_args, &lvgl_tick_timer), kTag,
        "create LVGL tick timer");
    ESP_RETURN_ON_ERROR(
        esp_timer_start_periodic(
            lvgl_tick_timer,
            static_cast<uint64_t>(kLvglTickPeriodMs) * 1'000U),
        kTag, "start LVGL tick timer");

    create_dashboard_locked();
    if (xTaskCreate(lvgl_task, "lvgl", kLvglTaskStackBytes, nullptr,
                    kLvglTaskPriority, nullptr) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

}  // namespace

esp_err_t init_gc9a01_dashboard() {
    ESP_RETURN_ON_ERROR(initialize_panel(), kTag,
                        "panel initialization failed");
    ESP_RETURN_ON_ERROR(initialize_lvgl(), kTag,
                        "LVGL initialization failed");
    initialized = true;
    ESP_LOGI(kTag,
             "minimal LVGL dashboard ready: 240x240, horizontal mirror "
             "correction, Montserrat antialiased fonts");
    return ESP_OK;
}

void set_enabled(const bool new_enabled) {
    if (!initialized || enabled == new_enabled) {
        return;
    }
    enabled = new_enabled;
    const esp_err_t result = esp_lcd_panel_disp_on_off(panel, enabled);
    if (result != ESP_OK) {
        ESP_LOGE(kTag, "display %s failed: %s",
                 enabled ? "enable" : "disable", esp_err_to_name(result));
    }
}

void toggle_theme() {
    if (!initialized) {
        return;
    }
    _lock_acquire(&lvgl_api_lock);
    light_theme = !light_theme;
    apply_theme_locked();
    _lock_release(&lvgl_api_lock);
    ESP_LOGI(kTag, "display theme: %s",
             light_theme ? "light" : "dark");
}

void set_screen(const Screen screen) {
    if (!initialized || current_screen == screen) {
        return;
    }
    current_screen = screen;
    _lock_acquire(&lvgl_api_lock);
    show_current_page_locked();
    _lock_release(&lvgl_api_lock);
}

void set_environment_source(const EnvironmentSource source) {
    if (!initialized || environment_source == source) {
        return;
    }
    environment_source = source;
    _lock_acquire(&lvgl_api_lock);
    refresh_environment_locked();
    _lock_release(&lvgl_api_lock);
}

void set_particulate_metric(const ParticulateMetric metric) {
    if (!initialized || particulate_metric == metric) {
        return;
    }
    particulate_metric = metric;
    _lock_acquire(&lvgl_api_lock);
    refresh_particulates_locked();
    _lock_release(&lvgl_api_lock);
}

void show_no_alternate_sensor_message() {
    if (!initialized) {
        return;
    }
    _lock_acquire(&lvgl_api_lock);
    co2_message_until_us =
        esp_timer_get_time() + kCo2MessageDurationUs;
    refresh_co2_footer_locked();
    _lock_release(&lvgl_api_lock);
}

void update_dashboard_data(const DashboardData& data) {
    if (!initialized ||
        (data.pm_updated_at_us == dashboard_data.pm_updated_at_us &&
         data.dht_updated_at_us == dashboard_data.dht_updated_at_us &&
         data.bme_updated_at_us == dashboard_data.bme_updated_at_us &&
         data.co2_updated_at_us == dashboard_data.co2_updated_at_us)) {
        return;
    }

    _lock_acquire(&lvgl_api_lock);
    dashboard_data = data;
    refresh_all_locked();
    _lock_release(&lvgl_api_lock);
}

void poll_dashboard() {
    if (!initialized || co2_message_until_us == 0 ||
        co2_message_active()) {
        return;
    }

    _lock_acquire(&lvgl_api_lock);
    co2_message_until_us = 0;
    refresh_co2_footer_locked();
    _lock_release(&lvgl_api_lock);
}

}  // namespace display
