#include "OOP_ESP32_AP_STA.h"

OOP_ESP32_AP_STA wifiManager;

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    // Initialize WiFi manager
    wifiManager.init();
    
    Serial.println("ESP32 AP+STA Server Started");
    Serial.println("Connect to AP: ESP32_AP with password: 12345678");
    Serial.println("Then navigate to http://192.168.4.1");
}

void loop() {
    String tokenGeted = "Uknown";
    
    do{

    wifiManager.handleClient();
    
    // Your other application code here
    // Example: periodically update token/user if needed
    // static unsigned long lastUpdate = 0;
    // if (millis() - lastUpdate > 60000) { // Every minute
    //     lastUpdate = millis();
        
        // Example: update token from external source
         wifiManager.setToken("new_token_" + String(millis()));
         wifiManager.setUser("user_" + String(millis()));
    // }
    tokenGeted = wifiManager.getTokenGeted();
    delay(10); // Small delay to prevent watchdog issues

    }while(tokenGeted != "done");
 //   if (tokenGeted == "done") {
    Serial.println("Token: " + tokenGeted);
   // }
    delay(10); // Small delay to prevent watchdog issues
}