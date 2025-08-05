#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

WebServer server(80);

const char* ap_ssid = "ESP32_AP";
const char* ap_password = "12345678";

String sta_ssid = "";
String sta_password = "";
String connectionStatus = "";

void handleRoot();
void handleConnect();
void handleStatus();

void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(ap_ssid, ap_password);
  Serial.println("Access Point started");
  Serial.println("AP IP address: " + WiFi.softAPIP().toString());

  server.on("/", handleRoot);
  server.on("/connect", handleConnect);
  server.on("/status", handleStatus);  // NEW handler

  server.begin();
}

void loop() {
  server.handleClient();
}

void handleRoot() {
  String html = "<html><body><h2>WiFi Configuration</h2>";
  html += "<form action='/connect' method='GET'>";
  html += "SSID: <input type='text' name='ssid'><br>";
  html += "Password: <input type='password' name='pass'><br>";
  html += "<input type='submit' value='Connect'>";
  html += "</form></body></html>";
  server.send(200, "text/html", html);
}
/*void handleConnect() {
  sta_ssid = server.arg("ssid");
  sta_password = server.arg("pass");

  WiFi.begin(sta_ssid.c_str(), sta_password.c_str());

  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 20) {
    delay(500);
    Serial.print(".");
    tries++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nConnected!");
    connectionStatus = "success";
  } else {
    Serial.println("\nFailed to connect");
    connectionStatus = "fail";
  }

  // Redirect user to the /status page
  server.sendHeader("Location", "/status", true);
  server.send(302, "text/plain", "");
}
*/
void handleConnect() {
  sta_ssid = server.arg("ssid");
  sta_password = server.arg("pass");

  Serial.println("Received SSID: " + sta_ssid);
  Serial.println("Received Password: " + sta_password);

  WiFi.begin(sta_ssid.c_str(), sta_password.c_str());

  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 20) {
    delay(500);
    Serial.print(".");
    tries++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nConnected!");
    connectionStatus = "success";
  } else {
    Serial.println("\nFailed to connect");
    connectionStatus = "fail";
  }

  // Show HTML with delay before redirecting to /status
  String html = "<html><head>";
  html += "<meta http-equiv='refresh' content='2;url=/status'>";
  html += "</head><body>";
  html += "<h3>🔄 Trying to connect to <strong>" + sta_ssid + "</strong>...</h3>";
  html += "<p>Please wait, checking connection status...</p>";
  html += "</body></html>";

  server.send(200, "text/html", html);
}


void handleStatus() {
  if (connectionStatus == "success") {
    String html = "<h3>✅ Connected to " + sta_ssid + " successfully!</h3>";
    html += "<br>Your ESP32 IP is: " + WiFi.localIP().toString();
    server.send(200, "text/html", html);
  } else if (connectionStatus == "fail") {
    server.send(200, "text/html", "<h3>❌ Failed to connect. Try again.</h3>");
  } else {
    server.send(200, "text/html", "<h3>No connection attempt yet.</h3>");
  }
}
