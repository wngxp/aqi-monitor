#pragma once

#include "driver/gpio.h"

namespace board {

// These assignments come from the routed PCB/netlist, not from a generic
// ESP32-S3 development-board pinout.
inline constexpr gpio_num_t kTftSclk = GPIO_NUM_15;
inline constexpr gpio_num_t kTftMosi = GPIO_NUM_16;
inline constexpr gpio_num_t kTftDc = GPIO_NUM_17;
inline constexpr gpio_num_t kTftCs = GPIO_NUM_18;
inline constexpr gpio_num_t kTftReset = GPIO_NUM_8;

inline constexpr gpio_num_t kUsbDn = GPIO_NUM_19;
inline constexpr gpio_num_t kUsbDp = GPIO_NUM_20;

inline constexpr gpio_num_t kDhtData = GPIO_NUM_9;
inline constexpr gpio_num_t kLedData = GPIO_NUM_10;
inline constexpr gpio_num_t kParticulateSet = GPIO_NUM_11;
// Connector names are from the particulate sensor's point of view:
// J3 TX_IN is sensor TX -> MCU RX, and RX_IN is sensor RX <- MCU TX.
inline constexpr gpio_num_t kParticulateSensorTxMcuRx = GPIO_NUM_12;
inline constexpr gpio_num_t kParticulateSensorRxMcuTx = GPIO_NUM_13;
inline constexpr gpio_num_t kParticulateReset = GPIO_NUM_14;

inline constexpr gpio_num_t kBoot = GPIO_NUM_0;
inline constexpr gpio_num_t kButtonPower = GPIO_NUM_38;
inline constexpr gpio_num_t kButtonMode = GPIO_NUM_39;
inline constexpr gpio_num_t kButtonScreen = GPIO_NUM_40;
inline constexpr gpio_num_t kButtonSensor = GPIO_NUM_41;

// The PCB net ADC_BATT is connected here, but GPIO42 has no ADC function on
// ESP32-S3. Keep the pin high-impedance; battery voltage needs a board rework
// to one of GPIO1..GPIO20 before firmware can sample it.
inline constexpr gpio_num_t kBatterySenseDigitalOnly = GPIO_NUM_42;

inline constexpr gpio_num_t kUartRx = GPIO_NUM_44;
inline constexpr gpio_num_t kUartTx = GPIO_NUM_43;
inline constexpr gpio_num_t kI2cSda = GPIO_NUM_2;
inline constexpr gpio_num_t kI2cScl = GPIO_NUM_1;

}  // namespace board
