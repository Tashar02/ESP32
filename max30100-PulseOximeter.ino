#define BLYNK_TEMPLATE_ID ""
#define BLYNK_TEMPLATE_NAME "MAX30100 Pulse Oximeter"
#define BLYNK_AUTH_TOKEN ""

#include <Wire.h>
#include "MAX30100_PulseOximeter.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

char ssid[] = "ABC";
char pass[] = "123";

#define SDA_PIN 21
#define SCL_PIN 22

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C

#define REPORTING_PERIOD_MS 1000

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
PulseOximeter pox;
BlynkTimer timer;

uint32_t lastBlynkReconnectAttempt = 0;
uint32_t lastReport = 0;

void onBeatDetected() {
  Serial.println("Beat!");
}

void drawScreen(float hr, float spo2) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Pulse Oximeter");

  display.setCursor(0, 20);
  display.print("Heart Rate: ");
  if (hr > 0) {
    display.print((int)hr);
    display.println(" bpm");
  } else {
    display.println("-- bpm");
  }

  display.setCursor(0, 45);
  display.print("SpO2: ");
  if (spo2 > 0) {
    display.print((int)spo2);
    display.println(" %");
  } else {
    display.println("-- %");
  }

  display.display();
}

void sendData() {
  float hr = pox.getHeartRate();
  float spo2 = pox.getSpO2();

  Serial.print("HR: ");
  Serial.print(hr);
  Serial.print(" bpm / SpO2: ");
  Serial.print(spo2);
  Serial.println(" %");

  Blynk.virtualWrite(V0, hr);
  Blynk.virtualWrite(V1, spo2);

  drawScreen(hr, spo2);
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Starting...");
  display.display();

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);

  display.setCursor(0, 20);
  display.println("WiFi connecting...");
  display.display();

  unsigned long wifiStart = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - wifiStart < 15000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi connected");
    display.setCursor(0, 24);
    display.println("WiFi OK");
    display.display();
  } else {
    Serial.println("WiFi failed");
    display.setCursor(0, 24);
    display.println("WiFi FAIL");
    display.display();
  }

  Blynk.config(BLYNK_AUTH_TOKEN);
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.connect(5000);
  }

  display.setCursor(0, 36);
  display.println("Init sensor...");
  display.display();

  if (!pox.begin()) {
    Serial.println("MAX30100 FAILED");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("MAX30100 FAILED");
    display.display();
    while (true) {
      delay(1000);
    }
  }

  Serial.println("MAX30100 SUCCESS");
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("MAX30100 SUCCESS");
  display.display();

  pox.setIRLedCurrent(MAX30100_LED_CURR_7_6MA);
  pox.setOnBeatDetectedCallback(onBeatDetected);

  drawScreen(0, 0);

  timer.setInterval(REPORTING_PERIOD_MS, sendData);
}

void loop() {
  pox.update();

  if (WiFi.status() == WL_CONNECTED) {
    if (!Blynk.connected() && millis() - lastBlynkReconnectAttempt > 5000) {
      lastBlynkReconnectAttempt = millis();
      Blynk.connect(1000);
    }
    Blynk.run();
  }

  timer.run();
}
