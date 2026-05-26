#include <Wire.h>
#include <TFT_eSPI.h>
#include <Adafruit_BME280.h>
#include <SensirionI2cScd4x.h>
#include <DHT.h>
#include <WiFi.h>
#include <HTTPClient.h>

// ─── Config ───────────────────────────────────────────────
#define WIFI_SSID "AI_team"
#define WIFI_PASS "1234@aaa"
#define SERVER_URL "http://YOUR_SERVER_IP:8000/data"

// ─── Pins ─────────────────────────────────────────────────
#define SDA_PIN    8
#define SCL_PIN    9
#define DHT_PIN    11
#define DHT_TYPE   DHT11
#define UART_RX    17
#define UART_TX    18
#define BUTTON_SCREEN 0
#define BUTTON_SENSOR 1

// ─── Globals ──────────────────────────────────────────────
TFT_eSPI tft = TFT_eSPI();
Adafruit_BME280 bme;
SensirionI2cScd4x scd4x;
DHT dht(DHT_PIN, DHT_TYPE);

uint16_t pm1 = 0, pm25 = 0, pm10 = 0;
float temp_dht = 0, humidity_dht = 0;
float temp_bme = 0, humidity_bme = 0, pressure = 0;
uint16_t co2 = 0;

int  currentScreen       = 0;
bool showDHT             = true;
bool lastScreenBtnState  = HIGH;
bool lastSensorBtnState  = HIGH;

unsigned long lastSensorRead = 0;
unsigned long lastPost       = 0;

const unsigned long SENSOR_INTERVAL = 10000;
const unsigned long POST_INTERVAL   = 60000;

// ─── Colors & Labels ──────────────────────────────────────
uint16_t pm25Color(float v) {
    if (v <= 12) return TFT_GREEN;
    if (v <= 35) return 0xFFE0;
    if (v <= 55) return TFT_ORANGE;
    return TFT_RED;
}

uint16_t co2Color(uint16_t v) {
    if (v <= 800)  return TFT_GREEN;
    if (v <= 1000) return 0xFFE0;
    if (v <= 1500) return TFT_ORANGE;
    return TFT_RED;
}

const char* pm25Label(float v) {
    if (v <= 12) return "Good";
    if (v <= 35) return "Moderate";
    if (v <= 55) return "Sensitive";
    return "Unhealthy";
}

// ─── Sensor Reading ───────────────────────────────────────
void readPMSA003() {
    while (Serial2.available() >= 32) {
        uint8_t b = Serial2.read();
        if (b == 0x42 && Serial2.peek() == 0x4D) {
            Serial2.read();
            uint8_t buf[30];
            Serial2.readBytes(buf, 30);
            pm1  = (buf[2] << 8) | buf[3];
            pm25 = (buf[4] << 8) | buf[5];
            pm10 = (buf[6] << 8) | buf[7];
        }
    }
}

void readSensors() {
    // DHT11
    float dhtT = dht.readTemperature();
    float dhtH = dht.readHumidity();
    if (!isnan(dhtT)) temp_dht = dhtT;
    if (!isnan(dhtH)) humidity_dht = dhtH;

    // BME280
    temp_bme     = bme.readTemperature();
    humidity_bme = bme.readHumidity();
    pressure     = bme.readPressure() / 100.0;

    // SCD40
    bool dataReady = false;
    scd4x.getDataReadyStatus(dataReady);
    if (dataReady) {
        float t, h;
        scd4x.readMeasurement(co2, t, h);
    }

    // PMSA003
    readPMSA003();
}

// ─── Display ──────────────────────────────────────────────
void drawScreen0() {
    tft.fillScreen(TFT_BLACK);
    tft.setTextDatum(TC_DATUM);

    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(1);
    tft.drawString("Particulates", 120, 20);

    tft.setTextColor(0x7BEF);
    tft.drawString("PM2.5", 120, 60);
    tft.setTextColor(pm25Color(pm25));
    tft.setTextSize(3);
    tft.drawString(String(pm25), 120, 78);
    tft.setTextSize(1);
    tft.drawString(pm25Label(pm25), 120, 112);

    tft.drawFastHLine(50, 130, 140, TFT_DARKGREY);

    tft.setTextColor(TFT_CYAN);
    tft.drawString("PM1.0: " + String(pm1) + "  PM10: " + String(pm10), 120, 145);
    tft.drawString("ug/m3", 120, 165);
}

void drawScreen1() {
    tft.fillScreen(TFT_BLACK);
    tft.setTextDatum(TC_DATUM);

    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(1);

    if (showDHT) {
        tft.setTextColor(TFT_CYAN);
        tft.drawString("DHT11", 120, 20);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(3);
        tft.drawString(String(temp_dht, 1) + "C", 120, 50);
        tft.setTextSize(1);
        tft.setTextColor(0x7BEF);
        tft.drawString("Humidity", 120, 95);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(2);
        tft.drawString(String(humidity_dht, 1) + "%", 120, 112);
    } else {
        tft.setTextColor(TFT_ORANGE);
        tft.drawString("BME280", 120, 20);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(3);
        tft.drawString(String(temp_bme, 1) + "C", 120, 50);
        tft.setTextSize(1);
        tft.setTextColor(0x7BEF);
        tft.drawString("Humidity", 120, 95);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(2);
        tft.drawString(String(humidity_bme, 1) + "%", 120, 112);
    }

    tft.drawFastHLine(50, 145, 140, TFT_DARKGREY);

    tft.setTextSize(1);
    tft.setTextColor(TFT_GREEN);
    tft.drawString("Pressure", 120, 158);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.drawString(String(pressure, 0) + " hPa", 120, 175);
}

void drawScreen2() {
    tft.fillScreen(TFT_BLACK);
    tft.setTextDatum(TC_DATUM);

    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(1);
    tft.drawString("CO2", 120, 20);

    tft.setTextColor(co2Color(co2));
    tft.setTextSize(4);
    tft.drawString(String(co2), 120, 85);

    tft.setTextSize(1);
    tft.setTextColor(0x7BEF);
    tft.drawString("ppm", 120, 135);

    tft.drawFastHLine(50, 158, 140, TFT_DARKGREY);

    tft.setTextColor(TFT_WHITE);
    if (co2 <= 800)       tft.drawString("Fresh", 120, 170);
    else if (co2 <= 1000) tft.drawString("Acceptable", 120, 170);
    else if (co2 <= 1500) tft.drawString("Stuffy", 120, 170);
    else                  tft.drawString("Poor - Ventilate!", 120, 170);
}

void updateDisplay() {
    if (currentScreen == 0)      drawScreen0();
    else if (currentScreen == 1) drawScreen1();
    else                         drawScreen2();
}

// ─── WiFi POST ────────────────────────────────────────────
void postData() {
    if (WiFi.status() != WL_CONNECTED) return;
    HTTPClient http;
    http.begin(SERVER_URL);
    http.addHeader("Content-Type", "application/json");
    String payload = "{\"temp_dht\":"     + String(temp_dht, 1) +
                     ",\"humidity_dht\":" + String(humidity_dht, 1) +
                     ",\"temp_bme\":"     + String(temp_bme, 1) +
                     ",\"humidity_bme\":" + String(humidity_bme, 1) +
                     ",\"pressure\":"     + String(pressure, 1) +
                     ",\"co2\":"          + String(co2) +
                     ",\"pm1\":"          + String(pm1) +
                     ",\"pm25\":"         + String(pm25) +
                     ",\"pm10\":"         + String(pm10) + "}";
    http.POST(payload);
    http.end();
}

// ─── Setup ────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    Serial2.begin(9600, SERIAL_8N1, UART_RX, UART_TX);
    delay(3000);

    pinMode(BUTTON_SCREEN, INPUT_PULLUP);
    pinMode(BUTTON_SENSOR, INPUT_PULLUP);

    Wire.begin(SDA_PIN, SCL_PIN);
    bme.begin(0x76);
    scd4x.begin(Wire, 0x62);
    scd4x.startPeriodicMeasurement();
    dht.begin();

    tft.init();
    tft.setRotation(2);
    tft.fillScreen(TFT_BLACK);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(1);
    tft.drawString("Connecting WiFi...", 120, 120);

    WiFi.begin(WIFI_SSID, WIFI_PASS);
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        attempts++;
    }

    tft.fillScreen(TFT_BLACK);
    tft.drawString(WiFi.status() == WL_CONNECTED ? "WiFi OK" : "No WiFi", 120, 120);
    delay(1000);

    readSensors();
    updateDisplay();
}

// ─── Loop ─────────────────────────────────────────────────
void loop() {
    unsigned long now = millis();

    // Screen cycle button (BOOT - GPIO 0)
    bool screenBtnState = digitalRead(BUTTON_SCREEN);
    if (screenBtnState == LOW && lastScreenBtnState == HIGH) {
        delay(50);
        if (digitalRead(BUTTON_SCREEN) == LOW) {
            currentScreen = (currentScreen + 1) % 3;
            updateDisplay();
        }
    }
    lastScreenBtnState = screenBtnState;

    // Sensor toggle button (GPIO 1)
    bool sensorBtnState = digitalRead(BUTTON_SENSOR);
    if (sensorBtnState == LOW && lastSensorBtnState == HIGH) {
        delay(50);
        if (digitalRead(BUTTON_SENSOR) == LOW) {
            showDHT = !showDHT;
            if (currentScreen == 1) updateDisplay();
        }
    }
    lastSensorBtnState = sensorBtnState;

    // Read sensors every 10s
    if (now - lastSensorRead > SENSOR_INTERVAL) {
        readSensors();
        updateDisplay();
        lastSensorRead = now;
        Serial.printf("T_DHT:%.1f T_BME:%.1f H_DHT:%.1f H_BME:%.1f P:%.1f CO2:%d PM25:%d\n",
            temp_dht, temp_bme, humidity_dht, humidity_bme, pressure, co2, pm25);
    }

    // POST every 60s
    if (now - lastPost > POST_INTERVAL) {
        postData();
        lastPost = now;
    }
}