#pragma once

#include <cstdint>

#include "esp_err.h"

namespace dht11 {

struct Reading {
    bool valid;
    float temperature_c;
    float humidity_percent;
    int64_t updated_at_us;
};

esp_err_t init();

// Attempts a read no more often than once every two seconds, as required by
// the DHT11. This call is otherwise a no-op and is safe to call from the main
// loop.
void poll();

Reading latest();

}  // namespace dht11
