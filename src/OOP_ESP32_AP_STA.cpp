#include "OOP_ESP32_AP_STA.h"

#include <ESPmDNS.h>
#include <LittleFS.h>

OOP_ESP32_AP_STA::OOP_ESP32_AP_STA(const char* ap_ssid, const char* ap_password) 
    : _ap_ssid(ap_ssid), _ap_password(ap_password), ESP32APserver(80), 
      _wifiState(IDLE), _token("void"), _user("void") {
}

void OOP_ESP32_AP_STA::init() {
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(_ap_ssid, _ap_password);

    Serial.println("Access Point started");
    Serial.println("AP IP address: " + WiFi.softAPIP().toString());

    // Start mDNS responder
    if (MDNS.begin("esp32ap")) {
        Serial.println("mDNS responder started");
        Serial.println("You can now access the web server at http://esp32ap.local/");
    } else {
        Serial.println("Error setting up mDNS responder!");
    }

    // Mount LittleFS
    if (!LittleFS.begin()) {
        Serial.println("An Error has occurred while mounting LittleFS");
    } else {
        Serial.println("LittleFS mounted successfully");
    }

    _setupRoutes();
    ESP32APserver.begin();
}

void OOP_ESP32_AP_STA::_setupRoutes() {
    ESP32APserver.on("/", [this]() { _handleRoot(); });
    ESP32APserver.on("/connect", [this]() { _handleConnect(); });
    ESP32APserver.on("/status", [this]() { _handleStatus(); });
    ESP32APserver.on("/tokenUser", [this]() { _handleTokenUser(); });
    ESP32APserver.on("/done" , [this]() { _handleDone(); });

    // Route to serve the SVG logo
    ESP32APserver.on("/logo.svg", HTTP_GET, [this]() {
        File file = LittleFS.open("/logo_blue.svg", "r");
        if (!file) {
            ESP32APserver.send(404, "text/plain", "SVG not found");
            return;
        }
        ESP32APserver.streamFile(file, "image/svg+xml");
        file.close();
    });
}

void OOP_ESP32_AP_STA::_handleRoot() {
    String html = R"(
        <html>
        <head>
            <title>ESP32 WiFi Configuration</title>
            <style>
                body { font-family: Arial, sans-serif; margin: 40px; }
                .center-svg { display: flex; justify-content: center; margin: 30px 0; }
                form { background: #f0f0f0; padding: 20px; border-radius: 5px; }
                input[type="text"], input[type="password"] { 
                    width: 200px; padding: 8px; margin: 5px 0; 
                }
                input[type="submit"] { 
                    background: #007bff; color: white; padding: 10px 20px; 
                    border: none; border-radius: 3px; cursor: pointer; 
                }
            </style>
        </head>
        <body>
            <div class='center-svg'>
                <img src="/logo.svg" alt="Logo" width="80" height="80" />
            </div>
            <h2>WiFi Configuration</h2>
            <form action='/connect' method='GET'>
                SSID: <input type='text' name='ssid' required><br>
                Password: <input type='password' name='pass'><br>
                <input type='submit' value='Connect'>
            </form>
        </body>
        </html>
    )";
    ESP32APserver.send(200, "text/html", html);
}

void OOP_ESP32_AP_STA::_handleConnect() {
    _sta_ssid = ESP32APserver.arg("ssid");
    _sta_password = ESP32APserver.arg("pass");

    Serial.println("Received SSID: " + _sta_ssid);
    Serial.println("Received Password: " + _sta_password);

    WiFi.begin(_sta_ssid.c_str(), _sta_password.c_str());
    _wifiState = CONNECTING;
    _connectStart = millis();

    String html = R"(
        <html>
        <head>
            <meta http-equiv='refresh' content='2;url=/status'>
            <title>Connecting...</title>
            <style>
                .center-svg { display: flex; justify-content: center; margin: 30px 0; }
            </style>
        </head>
        <body>
            <div class='center-svg'>
                <img src="/logo.svg" alt="Logo" width="80" height="80" />
            </div>
            <h3>Connecting to <strong>)" + _sta_ssid + R"(</strong>...</h3>
            <p style='text-align:center;'>Please wait...</p>
        </body>
        </html>
    )";

    ESP32APserver.send(200, "text/html", html);
}

void OOP_ESP32_AP_STA::_handleStatus() {
    _processWiFiConnection();

    String html = "<html><head>";
    html += "<style>.center-svg { display: flex; justify-content: center; margin: 30px 0; }</style>";
    if (_wifiState == CONNECTED) {
        html += "<meta http-equiv='refresh' content='3;url=/tokenUser'>";
        html += "</head><body>";
        html += "<div class='center-svg'><img src='/logo.svg' alt='Logo' width='80' height='80' /></div>";
        html += "<h3>✅ Connected to " + _sta_ssid + " successfully!</h3>";
        html += "<p>Your ESP32 IP: " + WiFi.localIP().toString() + "</p>";
        html += "<p>Redirecting to token page...</p>";
    } 
    else if (_wifiState == FAILED) {
        html += "</head><body>";
        html += "<div class='center-svg'><img src='/logo.svg' alt='Logo' width='80' height='80' /></div>";
        html += "<h3>❌ Failed to connect. Try again.</h3>";
        html += "<p><a href='/'>Go back</a></p>";
    } 
    else {
        html += "<meta http-equiv='refresh' content='2;url=/status'>";
        html += "</head><body>";
        html += "<div class='center-svg'><img src='/logo.svg' alt='Logo' width='80' height='80' /></div>";
        html += "<h3>⌛ Still trying to connect...</h3>";
    }
    html += "</body></html>";
    ESP32APserver.send(200, "text/html", html);
}

// Declare your global variable
//int tokenGeted = 0;


// Add a new handler in your server setup
void OOP_ESP32_AP_STA::_handleDone() {
    _tokenGeted = "done";
    String html = R"(
        <html>
        <head>
            <title>Done</title>
            <style>
                .center-svg { display: flex; justify-content: center; margin: 30px 0; }
            </style>
        </head>
        <body>
            <div class='center-svg'>
                <img src="/logo.svg" alt="Logo" width="80" height="80" />
            </div>
            <h3>✅ Token received and saved. You can close this page.</h3>
        </body>
        </html>
    )";
    ESP32APserver.send(200, "text/html", html);
    Serial.println("Token received and saved.");
    Serial.println("Token: " + _token);
    Serial.println("User: " + _user);
}


void OOP_ESP32_AP_STA::_handleTokenUser() {
    String html = R"(
        <html>
        <head>
            <title>Token and User Info</title>
            <meta http-equiv="refresh" content="1">
            <style>
                body { font-family: Arial, sans-serif; margin: 40px; }
                .center-svg { display: flex; justify-content: center; margin: 30px 0; }
                .info { background: #e8f5e8; padding: 20px; border-radius: 5px; }
                button { padding: 10px 20px; margin: 5px; border: none; border-radius: 5px; cursor: pointer; }
                .config-btn { background: #2196f3; color: white; }
                .done-btn { background: #4caf50; color: white; }
            </style>
        </head>
        <body>
            <div class='center-svg'>
                <img src="/logo.svg" alt="Logo" width="80" height="80" />
            </div>
            <h2>Token and User Info</h2>
            <div class='info'>
                <p><strong>Token:</strong> )" + _token + R"(</p>
                <p><strong>User:</strong> )" + _user + R"(</p>
            </div>
            <p>✅ Setup Finished</p>
            <form action="/" method="get">
                <button class="config-btn" type="submit">Configure Another Network</button>
            </form>
            <form action="/done" method="get">
                <button class="done-btn" type="submit">Done</button>
            </form>
        </body>
        </html>
    )";
    ESP32APserver.send(200, "text/html", html);
    _tokenGeted = "waiting";
}


void OOP_ESP32_AP_STA::_processWiFiConnection() {
    if (_wifiState == CONNECTING) {
        if (WiFi.status() == WL_CONNECTED) {
            Serial.println("\nConnected!");
            _wifiState = CONNECTED;
        } 
        else if (millis() - _connectStart > 15000) {
            Serial.println("\nFailed to connect");
            _wifiState = FAILED;
        }
    }
}

void OOP_ESP32_AP_STA::handleClient() {
    ESP32APserver.handleClient();
}

void OOP_ESP32_AP_STA::setToken(const String& newToken) {
    _token = newToken;
}


void OOP_ESP32_AP_STA::setUser(const String& newUser) {
    _user = newUser;
}

String OOP_ESP32_AP_STA::getConnectionStatus() const {
    switch (_wifiState) {
        case IDLE: return "IDLE";
        case CONNECTING: return "CONNECTING";
        case CONNECTED: return "CONNECTED";
        case FAILED: return "FAILED";
        default: return "UNKNOWN";
    }
}

String OOP_ESP32_AP_STA::getStaSSID() const {
    return _sta_ssid;
}

IPAddress OOP_ESP32_AP_STA::getLocalIP() const {
    return WiFi.localIP();
}

String OOP_ESP32_AP_STA::getTokenGeted() const {
    return _tokenGeted ;
}

bool OOP_ESP32_AP_STA::isConnected() const {
    return _wifiState == CONNECTED;
}