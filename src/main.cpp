#include <Arduino.h>

#include <WiFi.h>
#include <WebServer.h>

WebServer server(80);

const char* ap_ssid = "ESP32_AP";
const char* ap_password = "12345678";

// These will be filled after user input
String sta_ssid = "";
String sta_password = "";

void handleRoot() {
  String html = "<html><body><h2>WiFi Configuration</h2>";
  html += "<form action='/connect' method='GET'>";
  html += "SSID: <input type='text' name='ssid'><br>";
  html += "Password: <input type='password' name='pass'><br>";
  html += "<input type='submit' value='Connect'>";
  html += "</form></body></html>";
  server.send(200, "text/html", html);
}

void handleConnect() {
  sta_ssid = server.arg("ssid");
  sta_password = server.arg("pass");

  server.send(200, "text/html", "<h3>Trying to connect to " + sta_ssid + " ...</h3>");

  WiFi.begin(sta_ssid.c_str(), sta_password.c_str());

  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 20) {
    delay(500);
    Serial.print(".");
    tries++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nConnected!");
    String html = "<h3>✅ Connected to " + sta_ssid + " successfully!</h3>";
    html += "<br>Your ESP32 IP is: " + WiFi.localIP().toString();
    server.send(200, "text/html", html);
  } else {
    Serial.println("\nFailed to connect");
    server.send(200, "text/html", "<h3>❌ Failed to connect. Try again.</h3>");
  }
}


void setup() {
  Serial.begin(115200);

  // 1. Start in AP+STA mode
  WiFi.mode(WIFI_AP_STA);

  // 2. Create the Access Point
  WiFi.softAP(ap_ssid, ap_password);
  Serial.println("Access Point started");
  Serial.println("AP IP address: " + WiFi.softAPIP().toString());

  // 3. Setup the HTML web server
  server.on("/", handleRoot);
  server.on("/connect", handleConnect);
  server.begin();
}

void loop() {
  server.handleClient();
}
