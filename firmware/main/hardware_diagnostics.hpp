#pragma once

#include "driver/i2c_master.h"
#include "esp_err.h"

namespace diagnostics {

enum class Button {
    kPower,
    kMode,
    kScreen,
    kSensor,
};

// Configures only the four active-low user buttons. External pull-ups are
// already present on the PCB, so internal pulls remain disabled.
esp_err_t init_buttons();

// Polls and debounces the buttons. Call this at least every 20 ms.
void poll_buttons();

// Returns true once for each debounced press transition.
bool consume_button_press(Button button);

// Returns the current debounced state for hold gestures.
bool is_button_pressed(Button button);

// Creates the board I2C bus and performs a non-destructive address scan.
// The bus remains initialized for later sensor drivers.
esp_err_t init_and_scan_i2c();

// Returns the initialized bus for sensor drivers, or nullptr if I2C setup
// failed or has not run yet.
i2c_master_bus_handle_t i2c_bus_handle();

}  // namespace diagnostics
