#include <Arduino.h>
#include "ESP32_AP_STA.h"

void setup() {
  Serial.begin(115200);
  initWiFiAPSTA();  // Setup WiFi & web server
}

void loop() {
  // Handle incoming web requests
  handleWiFiServer();
}
