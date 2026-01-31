#include <Wire.h>
#include <WiFi.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <HTTPClient.h>
#include <time.h>

//Configure Time
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 7 * 3600;
const int   daylightOffset_sec = 0;

const char* ssid = "Gumaisa1";
const char* password = "yusminahselaim1";

// ===== OLED =====
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET -1
#define OLED_ADDR 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ===== DS18B20 =====
#define ONE_WIRE_BUS 15
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// ===== SOIL MOISTURE =====
#define MOISTURE_PIN 34

// ===== KALIBRASI MOISTURE (SESUAIKAN MILIKMU) =====
#define AIR_VALUE 4095   // nilai saat di udara
#define WET_VALUE 2529    // nilai saat tanah sangat basah

String moistureStatus(int percent) {
  if (percent < 30) return "KERING";
  if (percent < 70) return "LEMBAB";
  return "BASAH";
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  // I2C
  Wire.begin(21, 22);

  // OLED init
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED gagal");
    while (true);
  }

  // Time sync
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

    // WiFi connect
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    display.print(".");
    display.display();
  }

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("WiFi Connected!");
  display.println(WiFi.SSID());
  display.println(WiFi.localIP());
  display.display();

  Serial.println("\nWiFi connected");
  Serial.println(WiFi.localIP());

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Smart Farming");
  display.println("Init...");
  display.display();

  // DS18B20 init
  sensors.begin();
}

void loop() {
  // ===== BACA SUHU =====
  sensors.requestTemperatures();
  float tempC = sensors.getTempCByIndex(0);

  // ===== BACA MOISTURE =====
  int moistureADC = analogRead(MOISTURE_PIN);
  int moisturePercent = map(moistureADC, AIR_VALUE, WET_VALUE, 0, 100);
  moisturePercent = constrain(moisturePercent, 0, 100);
  String status = moistureStatus(moisturePercent);

  String ts = getTimestamp();

  // ===== SERIAL DEBUG =====
  Serial.print("Temp: ");
  Serial.print(tempC);
  Serial.print(" C | ADC: ");
  Serial.print(moistureADC);
  Serial.print(" | Moisture: ");
  Serial.print(moisturePercent);
  Serial.print("% | ");
  Serial.println(status);

  // ===== OLED DISPLAY =====
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);

  // Baris 1: Suhu
  if (tempC == DEVICE_DISCONNECTED_C) {
    display.println("Suhu: ERROR");
  } else {
    display.print("Suhu: ");
    display.print(tempC, 1);
    display.println(" C");
  }

  // Baris 2: Moisture
  display.print("Tanah: ");
  display.print(moisturePercent);
  display.print("% ");
  display.println(status);

  display.print("Last: ");
  display.println(ts);

  display.display();

  sendToCloud(tempC, moisturePercent);

  // === SERIAL DEBUG ===
  Serial.printf("Temp: %.1f C | Moist: %d %% | %s\n",
                tempC, moisturePercent, ts.c_str());

  delay(30000);
}


void sendToCloud(float temp, int moisture) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin("https://sensor-ingest-371110546915.asia-southeast2.run.app/ingest");
    http.addHeader("Content-Type", "application/json");
    time_t now;
    time(&now);   // epoch seconds

    String payload = "{";
    payload += "\"temperature\":" + String(temp, 2) + ",";
    payload += "\"moisture\":" + String(moisture) + ",";
    payload += "\"timestamp\":" + String((long)now);
    payload += "}";

    Serial.println("PAYLOAD:");
    Serial.println(payload);
    int code = http.POST(payload);
    Serial.print("POST status: ");
    Serial.println(code);

    http.end();
  }
}

String getTimestamp() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return "No Time";
  }

  char buffer[20];
  // Format: 31/01 08:45
  strftime(buffer, sizeof(buffer), "%d/%m %H:%M", &timeinfo);
  return String(buffer);
}