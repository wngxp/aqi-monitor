#include <TFT_eSPI.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>

// ─── Config ───────────────────────────────────────────────
const char* WIFI_SSID  = "AI_team";
const char* WIFI_PASS  = "1234@aaa";
const char* WAQI_TOKEN = "079e0c15e5e90a95933bed9e3c9dacd8782ee161";

const char* CITIES[]   = { "shanghai", "montreal" };
const int   NUM_CITIES = 2;

// ─── Pins ─────────────────────────────────────────────────
#define SENSOR_RX 16
#define SENSOR_TX 17

// ─── Globals ──────────────────────────────────────────────
TFT_eSPI tft = TFT_eSPI();

uint16_t indoorPM25     = 0;
float    outdoorPM25    = -1;
int      cityIndex      = 0;
uint16_t lastIndoorDraw = 9999;

unsigned long lastApiFetch   = 0;
unsigned long lastCitySwitch = 0;

const unsigned long API_INTERVAL  = 60000UL;
const unsigned long CITY_INTERVAL = 300000UL;

// ─── Helpers ──────────────────────────────────────────────
uint16_t pm25Color(float v) {
  if (v <  0)  return TFT_DARKGREY;
  if (v <= 12) return TFT_GREEN;
  if (v <= 35) return 0xFFE0;      // yellow
  if (v <= 55) return TFT_ORANGE;
  return TFT_RED;
}

const char* pm25Label(float v) {
  if (v <  0)  return "---";
  if (v <= 12) return "Good";
  if (v <= 35) return "Moderate";
  if (v <= 55) return "Sensitive";
  return "Unhealthy";
}

// ─── Sensor ───────────────────────────────────────────────
void readSensor() {
  while (Serial1.available() >= 32) {
    uint8_t b = Serial1.read();
    if (b == 0x42 && Serial1.peek() == 0x4D) {
      Serial1.read();  // consume 0x4D
      uint8_t buf[30];
      Serial1.readBytes(buf, 30);
      // buf[0-1] = frame length, buf[2-3] = PM1
      // buf[4-5] = PM2.5, buf[6-7] = PM10
      indoorPM25 = (buf[4] << 8) | buf[5];
    }
  }
}

// ─── API ──────────────────────────────────────────────────
void fetchOutdoorAQI() {
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  String url = String("https://api.waqi.info/feed/")
               + CITIES[cityIndex] + "/?token=" + WAQI_TOKEN;
  http.begin(client, url);
  int code = http.GET();

  if (code == 200) {
    StaticJsonDocument<2048> doc;
    DeserializationError err = deserializeJson(doc, http.getString());
    if (!err) {
      outdoorPM25 = doc["data"]["iaqi"]["pm25"]["v"].as<float>();
      Serial.print("Outdoor PM2.5 (");
      Serial.print(CITIES[cityIndex]);
      Serial.print("): ");
      Serial.println(outdoorPM25);
    }
  }
  http.end();
}

// ─── Display ──────────────────────────────────────────────
// Draw static elements once at startup
void drawDisplayStatic() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(TC_DATUM);

  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  tft.drawString("Air Quality", 120, 25);
  tft.drawFastHLine(50, 122, 140, TFT_DARKGREY);

  tft.setTextColor(0x7BEF);
  tft.drawString("ug/m3", 120, 210);
}

// Redraw only indoor section
void drawIndoor() {
  tft.fillRect(60, 45, 120, 70, TFT_BLACK);

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(TFT_CYAN);
  tft.setTextSize(1);
  tft.drawString("Indoor", 120, 50);

  tft.setTextColor(pm25Color(indoorPM25));
  tft.setTextSize(3);
  tft.drawString(String(indoorPM25), 120, 72);

  tft.setTextSize(1);
  tft.drawString(pm25Label(indoorPM25), 120, 108);
}

// Redraw only outdoor section
void drawOutdoor() {
  tft.fillRect(40, 128, 160, 75, TFT_BLACK);

  String city = String(CITIES[cityIndex]);
  city[0] = toupper(city[0]);

  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(TFT_ORANGE);
  tft.setTextSize(1);
  tft.drawString(city + " outdoor", 120, 134);

  if (outdoorPM25 >= 0) {
    tft.setTextColor(pm25Color(outdoorPM25));
    tft.setTextSize(3);
    tft.drawString(String((int)outdoorPM25), 120, 155);

    tft.setTextSize(1);
    tft.drawString(pm25Label(outdoorPM25), 120, 191);
  } else {
    tft.setTextColor(TFT_DARKGREY);
    tft.setTextSize(2);
    tft.drawString("---", 120, 160);
  }
}

// ─── Setup ────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  Serial1.begin(9600, SERIAL_8N1, SENSOR_RX, SENSOR_TX);

  tft.init();
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  tft.drawString("Connecting...", 120, 120);

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    attempts++;
  }

  fetchOutdoorAQI();
  lastApiFetch   = millis();
  lastCitySwitch = millis();

  drawDisplayStatic();
  drawIndoor();
  drawOutdoor();
}

// ─── Loop ─────────────────────────────────────────────────
void loop() {
  readSensor();

  unsigned long now = millis();

  // Switch city and refetch
  if (now - lastCitySwitch > CITY_INTERVAL) {
    cityIndex      = (cityIndex + 1) % NUM_CITIES;
    lastCitySwitch = now;
    fetchOutdoorAQI();
    lastApiFetch = now;
    drawOutdoor();
    return;
  }

  // Periodic refresh same city
  if (now - lastApiFetch > API_INTERVAL) {
    fetchOutdoorAQI();
    lastApiFetch = now;
    drawOutdoor();
    return;
  }

  // Redraw indoor only if value changed
  if (indoorPM25 != lastIndoorDraw) {
    lastIndoorDraw = indoorPM25;
    drawIndoor();
  }
}