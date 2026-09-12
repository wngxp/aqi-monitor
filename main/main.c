#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "i2cdev.h"
#include "bmp280.h"
#include "scd4x.h"
#include "dht.h"

// ─── Pins ─────────────────────────────────────────────────
#define UART_RX_PIN   17
#define UART_TX_PIN   18
#define SDA_PIN        8
#define SCL_PIN        9
#define DHT_PIN        GPIO_NUM_11
#define DHT_TYPE       DHT_TYPE_DHT11
#define PMSA003_PORT  UART_NUM_2
#define PMSA003_BAUD  9600
#define BUF_SIZE      256

// ─── Globals ──────────────────────────────────────────────
static uint16_t pm1 = 0, pm25 = 0, pm10 = 0;
static float temp_bme = 0, humidity_bme = 0, pressure_hpa = 0;
static uint16_t co2 = 0;
static float temp_dht = 0, humidity_dht = 0;

static bmp280_t bme280_dev;
static i2c_dev_t scd4x_dev;

// ─── UART init ────────────────────────────────────────────
static void pmsa003_uart_init(void)
{
    uart_config_t cfg = {
        .baud_rate = PMSA003_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    };
    uart_param_config(PMSA003_PORT, &cfg);
    uart_set_pin(PMSA003_PORT, UART_TX_PIN, UART_RX_PIN,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_driver_install(PMSA003_PORT, BUF_SIZE * 2, 0, 0, NULL, 0);
}

// ─── BME280 init ──────────────────────────────────────────
static void bme280_sensor_init(void)
{
    i2cdev_init();

    bmp280_params_t params;
    bmp280_init_default_params(&params);
    params.mode = BMP280_MODE_NORMAL;

    bmp280_init_desc(&bme280_dev, BMP280_I2C_ADDRESS_0, I2C_NUM_0,
                     SDA_PIN, SCL_PIN);
    bmp280_init(&bme280_dev, &params);
}

// ─── SCD4x init ──────────────────────────────────────────
static void scd4x_sensor_init(void)
{
    scd4x_init_desc(&scd4x_dev, I2C_NUM_0, SDA_PIN, SCL_PIN);
    scd4x_stop_periodic_measurement(&scd4x_dev); // in case it was running
    vTaskDelay(pdMS_TO_TICKS(500));
    scd4x_start_periodic_measurement(&scd4x_dev);
}

// ─── DHT task ────────────────────────────────────────────
static void dht_task(void *pvParameters)
{
    while (1) {
        float dht_t, dht_h;
        if (dht_read_float_data(DHT_TYPE, DHT_PIN, &dht_h, &dht_t) == ESP_OK) {
            temp_dht     = dht_t;
            humidity_dht = dht_h;
        }
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
// ─── PMSA003 parser ───────────────────────────────────────
static void pmsa003_read(void)
{
    uint8_t byte;
    while (uart_read_bytes(PMSA003_PORT, &byte, 1, 0) == 1) {
        if (byte != 0x42) continue;
        uint8_t next;
        if (uart_read_bytes(PMSA003_PORT, &next, 1, pdMS_TO_TICKS(10)) != 1) continue;
        if (next != 0x4D) continue;
        uint8_t buf[30];
        if (uart_read_bytes(PMSA003_PORT, buf, 30, pdMS_TO_TICKS(100)) < 30) continue;
        pm1  = (buf[2] << 8) | buf[3];
        pm25 = (buf[4] << 8) | buf[5];
        pm10 = (buf[6] << 8) | buf[7];
    }
}


static void sensor_task(void *pvParameters)
{
    while (1) {
        pmsa003_read();
        bmp280_read_float(&bme280_dev, &temp_bme, &pressure_hpa, &humidity_bme);
        pressure_hpa /= 100.0f;

        bool data_ready = false;
        scd4x_get_data_ready_status(&scd4x_dev, &data_ready);
        if (data_ready) {
            float t, h;
            scd4x_read_measurement(&scd4x_dev, &co2, &t, &h);
        }

        printf("PM2.5: %d | BME: %.1fC %.1f%% %.1fhPa | DHT: %.1fC %.1f%% | CO2: %d ppm\n",
               pm25, temp_bme, humidity_bme, pressure_hpa, temp_dht, humidity_dht, co2);

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void app_main(void)
{
    pmsa003_uart_init();
    bme280_sensor_init();
    scd4x_sensor_init();

    xTaskCreate(dht_task,    "dht_task",    2048, NULL, 5, NULL);
    xTaskCreate(sensor_task, "sensor_task", 4096, NULL, 5, NULL);

    printf("Sensors ready\n");
}
