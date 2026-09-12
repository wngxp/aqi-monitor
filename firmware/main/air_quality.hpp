#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace air_quality {

enum class Severity {
    kGood,
    kModerate,
    kSensitive,
    kUnhealthy,
};

inline Severity pm25_severity(const uint16_t value) {
    if (value <= 12) {
        return Severity::kGood;
    }
    if (value <= 35) {
        return Severity::kModerate;
    }
    if (value <= 55) {
        return Severity::kSensitive;
    }
    return Severity::kUnhealthy;
}

// There is no standardized ambient PM1 AQI. Use the PM2.5 bands as an
// explicitly indicative on-device status so the PM1 spotlight remains useful.
inline Severity pm1_severity(const uint16_t value) {
    return pm25_severity(value);
}

inline Severity pm10_severity(const uint16_t value) {
    if (value <= 54) {
        return Severity::kGood;
    }
    if (value <= 154) {
        return Severity::kModerate;
    }
    if (value <= 254) {
        return Severity::kSensitive;
    }
    return Severity::kUnhealthy;
}

inline Severity co2_severity(const uint16_t value) {
    if (value <= 800) {
        return Severity::kGood;
    }
    if (value <= 1'000) {
        return Severity::kModerate;
    }
    if (value <= 1'500) {
        return Severity::kSensitive;
    }
    return Severity::kUnhealthy;
}

inline const char* severity_label(const Severity severity) {
    switch (severity) {
        case Severity::kGood:
            return "GOOD";
        case Severity::kModerate:
            return "MODERATE";
        case Severity::kSensitive:
            return "SENSITIVE";
        case Severity::kUnhealthy:
            return "UNHEALTHY";
    }
    return "";
}

inline const char* pm1_label(const uint16_t value) {
    return severity_label(pm1_severity(value));
}

inline const char* pm25_label(const uint16_t value) {
    return severity_label(pm25_severity(value));
}

inline const char* pm10_label(const uint16_t value) {
    return severity_label(pm10_severity(value));
}

inline const char* co2_label(const uint16_t value) {
    switch (co2_severity(value)) {
        case Severity::kGood:
            return "FRESH";
        case Severity::kModerate:
            return "ACCEPTABLE";
        case Severity::kSensitive:
            return "STUFFY";
        case Severity::kUnhealthy:
            return "VENTILATE";
    }
    return "";
}

inline size_t pm25_gauge_segments(const uint16_t value,
                                  const size_t segment_count) {
    if (segment_count == 0) {
        return 0;
    }
    const uint32_t capped = std::min<uint32_t>(value, 100);
    return std::max<size_t>(
        1, (static_cast<size_t>(capped) * segment_count + 99) / 100);
}

inline size_t co2_gauge_segments(const uint16_t value,
                                 const size_t segment_count) {
    if (segment_count == 0) {
        return 0;
    }
    constexpr uint32_t kGaugeMinimumPpm = 400;
    constexpr uint32_t kGaugeMaximumPpm = 2'000;
    const uint32_t capped =
        std::clamp<uint32_t>(value, kGaugeMinimumPpm, kGaugeMaximumPpm);
    const uint32_t range = kGaugeMaximumPpm - kGaugeMinimumPpm;
    const uint32_t position = capped - kGaugeMinimumPpm;
    return std::max<size_t>(
        1, (static_cast<size_t>(position) * (segment_count - 1) + range - 1) /
                   range +
               1);
}

}  // namespace air_quality
