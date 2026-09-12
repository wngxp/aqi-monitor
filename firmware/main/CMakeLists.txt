idf_component_register(
    SRCS
        "bringup_main.cpp"
        "dht11.cpp"
        "display_test.cpp"
        "hardware_diagnostics.cpp"
        "i2c_sensors.cpp"
        "plantower.cpp"
        "status_leds.cpp"
    INCLUDE_DIRS "."
    PRIV_REQUIRES
        esp_driver_gpio
        esp_driver_i2c
        esp_driver_spi
        esp_driver_uart
        esp_lcd
        esp_rom
        esp_timer
        lvgl
        spi_flash
)

target_compile_options(${COMPONENT_LIB} PRIVATE
    -Wall
    -Wextra
    -Werror
)
