#include <Wire.h>
#include <TFT_eSPI.h>
#include <Adafruit_BME280.h>
#include <SensirionI2cScd4x.h>
#include <WiFi.h>
#include <HTTPClient.h>

// ─── Config ───────────────────────────────────────────────
#define WIFI_SSID "AI_team"
#define WIFI_PASS "1234@aaa"
#define SERVER_URL "http://YOUR_SERVER_IP:8000/data"

// ─── Pins ─────────────────────────────────────────────────
#define SDA_PIN    8
#define SCL_PIN    9
#define UART_RX    17
#define UART_TX    18
#define BUTTON_PIN 1

// ─── Globals ──────────────────────────────────────────────
TFT_eSPI tft = TFT_eSPI();
Adafruit_BME280 bme;
SensirionI2cScd4x scd4x;

uint16_t pm1 = 0, pm25 = 0, pm10 = 0;
float temp = 0, humidity = 0, pressure = 0;
uint16_t co2 = 0;
int currentScreen = 0;

unsigned long lastSensorRead = 0;
unsigned long lastPost       = 0;
unsigned long lastAutoSwitch = 0;
bool lastButtonState         = HIGH;

const unsigned long SENSOR_INTERVAL = 10000;
const unsigned long POST_INTERVAL   = 60000;
const unsigned long AUTO_SWITCH     = 5000;

// ─── Colors ───────────────────────────────────────────────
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

void readI2C() {
    temp     = bme.readTemperature();
    humidity = bme.readHumidity();
    pressure = bme.readPressure() / 100.0;

    bool dataReady = false;
    scd4x.getDataReadyStatus(dataReady);
    if (dataReady) {
        float t, h;
        scd4x.readMeasurement(co2, t, h);
    }
}

// ─── Display ──────────────────────────────────────────────
void drawScreen0() {
    tft.fillScreen(TFT_BLACK);
    tft.setTextDatum(TC_DATUM);

    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(1);
    tft.drawString("Particulates", 120, 20);

    tft.setTextColor(0x7BEF);
    tft.setTextSize(1);
    tft.drawString("PM2.5", 120, 60);
    tft.setTextColor(pm25Color(pm25));
    tft.setTextSize(3);
    tft.drawString(String(pm25), 120, 78);
    tft.setTextSize(1);
    tft.drawString(pm25Label(pm25), 120, 112);

    tft.drawFastHLine(50, 130, 140, TFT_DARKGREY);

    tft.setTextColor(TFT_CYAN);
    tft.setTextSize(1);
    tft.drawString("PM1.0: " + String(pm1) + "  PM10: " + String(pm10), 120, 145);
    tft.drawString("ug/m3", 120, 165);
}

void drawScreen1() {
    tft.fillScreen(TFT_BLACK);
    tft.setTextDatum(TC_DATUM);

    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(1);
    tft.drawString("Environment", 120, 20);

    tft.setTextColor(TFT_ORANGE);
    tft.drawString("Temp", 120, 55);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(3);
    tft.drawString(String(temp, 1) + "C", 120, 73);

    tft.drawFastHLine(50, 115, 140, TFT_DARKGREY);

    tft.setTextSize(1);
    tft.setTextColor(TFT_CYAN);
    tft.drawString("Humidity", 80, 128);
    tft.setTextColor(TFT_GREEN);
    tft.drawString("Pressure", 175, 128);

    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.drawString(String(humidity, 1) + "%", 80, 148);
    tft.drawString(String(pressure, 0), 175, 148);

    tft.setTextSize(1);
    tft.setTextColor(0x7BEF);
    tft.drawString("hPa", 175, 172);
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
    String payload = "{\"temp\":" + String(temp, 1) +
                     ",\"humidity\":" + String(humidity, 1) +
                     ",\"pressure\":" + String(pressure, 1) +
                     ",\"co2\":" + String(co2) +
                     ",\"pm1\":" + String(pm1) +
                     ",\"pm25\":" + String(pm25) +
                     ",\"pm10\":" + String(pm10) + "}";
    http.POST(payload);
    http.end();
}

// ─── Setup ────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    Serial2.begin(9600, SERIAL_8N1, UART_RX, UART_TX);

    pinMode(BUTTON_PIN, INPUT_PULLUP);

    Wire.begin(SDA_PIN, SCL_PIN);
    bme.begin(0x76);
    scd4x.begin(Wire, 0x62);
    scd4x.startPeriodicMeasurement();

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

    readI2C();
    readPMSA003();
    updateDisplay();
}

// ─── Loop ─────────────────────────────────────────────────
void loop() {
    unsigned long now = millis();

    // Button
    bool buttonState = digitalRead(BUTTON_PIN);
    if (buttonState == LOW && lastButtonState == HIGH) {
        delay(50);  // debounce
        if (digitalRead(BUTTON_PIN) == LOW) {  // confirm still pressed
            currentScreen = (currentScreen + 1) % 3;
            updateDisplay();
            lastAutoSwitch = now;
        }
    }
    lastButtonState = buttonState;

    // // Auto switch screen every 5s
    // if (now - lastAutoSwitch > AUTO_SWITCH) {
    //     currentScreen = (currentScreen + 1) % 3;
    //     updateDisplay();
    //     lastAutoSwitch = now;
    // }

    // Read sensors every 10s
    if (now - lastSensorRead > SENSOR_INTERVAL) {
        readI2C();
        readPMSA003();
        updateDisplay();
        lastSensorRead = now;
        Serial.printf("T:%.1f H:%.1f P:%.1f CO2:%d PM25:%d\n",
            temp, humidity, pressure, co2, pm25);
    }

    // POST every 60s
    if (now - lastPost > POST_INTERVAL) {
        postData();
        lastPost = now;
    }
}