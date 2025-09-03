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
            <meta name='viewport' content='width=device-width, initial-scale=1'>
            <style>
                body { font-family: 'Segoe UI', Arial, sans-serif; margin: 0; background: #f7fafd; color: #222; }
                .header { background: #fff; border-bottom: 1px solid #e0e0e0; padding: 16px 0 8px 0; text-align: center; }
                .header img { height: 56px; }
                .container { max-width: 400px; margin: 32px auto 0 auto; background: #fff; border-radius: 10px; box-shadow: 0 2px 8px #0001; padding: 24px 18px 18px 18px; }
                h2 { margin-top: 0; font-size: 1.5em; text-align: center; }
                form { display: flex; flex-direction: column; gap: 12px; }
                input[type="text"], input[type="password"] {
                    padding: 10px; border: 1px solid #b0b0b0; border-radius: 5px; font-size: 1em;
                }
                input[type="submit"] {
                    background: #007bff; color: #fff; padding: 12px; border: none; border-radius: 5px; font-size: 1em; cursor: pointer; transition: background 0.2s;
                }
                input[type="submit"]:hover { background: #0056b3; }
                .footer { text-align: center; color: #888; font-size: 0.95em; margin: 32px 0 12px 0; }
                @media (max-width: 500px) {
                    .container { margin: 16px 4px 0 4px; padding: 14px 4px 10px 4px; }
                    .header img { height: 40px; }
                }
            </style>
        </head>
        <body>
            <div class='header'>
                <img src="/logo.svg" alt="Logo" />
            </div>
            <div class='container'>
                <h2>WiFi Configuration</h2>
                <form action='/connect' method='GET'>
                    <label>SSID:<input type='text' name='ssid' required></label>
                    <label>Password:<input type='password' name='pass'></label>
                    <input type='submit' value='Connect'>
                </form>
            </div>
            <div class='footer'>powered by screenflex <a href="https://screenflex.pro" target="_blank" style="color:#007bff;text-decoration:none;">screenflex.pro</a></div>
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
            <meta name='viewport' content='width=device-width, initial-scale=1'>
            <style>
                body { font-family: 'Segoe UI', Arial, sans-serif; margin: 0; background: #f7fafd; color: #222; }
                .header { background: #fff; border-bottom: 1px solid #e0e0e0; padding: 16px 0 8px 0; text-align: center; }
                .header img { height: 56px; }
                .container { max-width: 400px; margin: 32px auto 0 auto; background: #fff; border-radius: 10px; box-shadow: 0 2px 8px #0001; padding: 24px 18px 18px 18px; text-align: center; }
                h3 { margin-top: 0; font-size: 1.2em; }
                .footer { text-align: center; color: #888; font-size: 0.95em; margin: 32px 0 12px 0; }
                @media (max-width: 500px) {
                    .container { margin: 16px 4px 0 4px; padding: 14px 4px 10px 4px; }
                    .header img { height: 40px; }
                }
            </style>
        </head>
        <body>
            <div class='header'>
                <img src="/logo.svg" alt="Logo" />
            </div>
            <div class='container'>
                <h3>Connecting to <strong>)" + _sta_ssid + R"(</strong>...</h3>
                <p>Please wait...</p>
            </div>
            <div class='footer'>powered by screenflex <a href="https://screenflex.pro" target="_blank" style="color:#007bff;text-decoration:none;">screenflex.pro</a></div>
        </body>
        </html>
    )";

    ESP32APserver.send(200, "text/html", html);
}

void OOP_ESP32_AP_STA::_handleStatus() {
    _processWiFiConnection();

    String html = "<html><head>";
    html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
    html += "<style>body { font-family: 'Segoe UI', Arial, sans-serif; margin: 0; background: #f7fafd; color: #222; } .header { background: #fff; border-bottom: 1px solid #e0e0e0; padding: 16px 0 8px 0; text-align: center; } .header img { height: 56px; } .container { max-width: 400px; margin: 32px auto 0 auto; background: #fff; border-radius: 10px; box-shadow: 0 2px 8px #0001; padding: 24px 18px 18px 18px; text-align: center; } h3 { margin-top: 0; font-size: 1.2em; } .footer { text-align: center; color: #888; font-size: 0.95em; margin: 32px 0 12px 0; } @media (max-width: 500px) { .container { margin: 16px 4px 0 4px; padding: 14px 4px 10px 4px; } .header img { height: 40px; } }</style>";
    if (_wifiState == CONNECTED) {
        html += "<meta http-equiv='refresh' content='3;url=/tokenUser'>";
        html += "</head><body>";
        html += "<div class='header'><img src='/logo.svg' alt='Logo' /></div>";
        html += "<div class='container'>";
        html += "<h3>Connected to " + _sta_ssid + " successfully!</h3>";
        html += "<p>Your ESP32 IP: " + WiFi.localIP().toString() + "</p>";
        html += "<p>Redirecting to token page...</p>";
        html += "</div>";
    } 
    else if (_wifiState == FAILED) {
        html += "</head><body>";
        html += "<div class='header'><img src='/logo.svg' alt='Logo' /></div>";
        html += "<div class='container'>";
        html += "<h3 style='color:#d32f2f;'>Connection Failed</h3>";
        html += "<p style='color:#555;'>Could not connect to the WiFi network. Please check your SSID and password, then try again.</p>";
        html += "<form action='/' method='get' style='margin-top:18px;'>";
        html += "<button type='submit' style='background:#d32f2f;color:#fff;padding:10px 24px;border:none;border-radius:5px;font-size:1em;cursor:pointer;'>Go Back</button>";
        html += "</form>";
        html += "</div>";
    } 
    else {
        html += "<meta http-equiv='refresh' content='2;url=/status'>";
        html += "</head><body>";
        html += "<div class='header'><img src='/logo.svg' alt='Logo' /></div>";
        html += "<div class='container'>";
        html += "<h3>Still trying to connect...</h3>";
        html += "</div>";
    }
    html += "<div class='footer'>powered by screenflex <a href='https://screenflex.pro' target='_blank' style='color:#007bff;text-decoration:none;'>screenflex.pro</a></div>";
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
            <meta name='viewport' content='width=device-width, initial-scale=1'>
            <style>
                body { font-family: 'Segoe UI', Arial, sans-serif; margin: 0; background: #f7fafd; color: #222; }
                .header { background: #fff; border-bottom: 1px solid #e0e0e0; padding: 16px 0 8px 0; text-align: center; }
                .header img { height: 56px; }
                .container { max-width: 400px; margin: 32px auto 0 auto; background: #fff; border-radius: 10px; box-shadow: 0 2px 8px #0001; padding: 24px 18px 18px 18px; text-align: center; }
                h3 { margin-top: 0; font-size: 1.2em; }
                .footer { text-align: center; color: #888; font-size: 0.95em; margin: 32px 0 12px 0; }
                @media (max-width: 500px) {
                    .container { margin: 16px 4px 0 4px; padding: 14px 4px 10px 4px; }
                    .header img { height: 40px; }
                }
            </style>
        </head>
        <body>
            <div class='header'>
                <img src="/logo.svg" alt="Logo" />
            </div>
            <div class='container'>
                <h3>Token received and saved. You can close this page.</h3>
            </div>
            <div class='footer'>powered by screenflex <a href="https://screenflex.pro" target="_blank" style="color:#007bff;text-decoration:none;">screenflex.pro</a></div>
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
            <meta name='viewport' content='width=device-width, initial-scale=1'>
            <style>
                body { font-family: 'Segoe UI', Arial, sans-serif; margin: 0; background: #f7fafd; color: #222; }
                .header { background: #fff; border-bottom: 1px solid #e0e0e0; padding: 16px 0 8px 0; text-align: center; }
                .header img { height: 56px; }
                .container { max-width: 400px; margin: 32px auto 0 auto; background: #fff; border-radius: 10px; box-shadow: 0 2px 8px #0001; padding: 24px 18px 18px 18px; text-align: center; }
                h2 { margin-top: 0; font-size: 1.5em; }
                .info { background: #e8f5e8; padding: 20px; border-radius: 5px; margin-bottom: 18px; }
                button { padding: 10px 20px; margin: 5px; border: none; border-radius: 5px; cursor: pointer; font-size: 1em; }
                .config-btn { background: #2196f3; color: white; }
                .done-btn { background: #4caf50; color: white; }
                .footer { text-align: center; color: #888; font-size: 0.95em; margin: 32px 0 12px 0; }
                @media (max-width: 500px) {
                    .container { margin: 16px 4px 0 4px; padding: 14px 4px 10px 4px; }
                    .header img { height: 40px; }
                }
            </style>
        </head>
        <body>
            <div class='header'>
                <img src="/logo.svg" alt="Logo" />
            </div>
            <div class='container'>
                <h2>Token and User Info</h2>
                <div class='info'>
                    <p><strong>Token:</strong> )" + _token + R"(</p>
                    <p><strong>User:</strong> )" + _user + R"(</p>
                </div>
                <p>Setup Finished</p>
                <form action="/" method="get">
                    <button class="config-btn" type="submit">Configure Another Network</button>
                </form>
                <form action="/done" method="get">
                    <button class="done-btn" type="submit">Done</button>
                </form>
            </div>
            <div class='footer'>powered by screenflex <a href="https://screenflex.pro" target="_blank" style="color:#007bff;text-decoration:none;">screenflex.pro</a></div>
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