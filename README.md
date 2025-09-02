# ESP32 Smart WiFi Config (AP + STA + Web Portal)

This project provides a robust WiFi configuration and management portal for ESP32 devices. It allows users to connect to the ESP32 as an Access Point (AP), configure WiFi credentials via a web interface, and then connect the ESP32 to a target WiFi network (STA mode). The web portal is accessible via both IP address and mDNS (e.g., http://esp32ap.local/), and features a modern UI with a custom SVG logo served from LittleFS.

## Features
- Dual-mode WiFi: ESP32 acts as both Access Point and Station
- Web server for configuration and status
- mDNS support for easy access via hostname
- LittleFS for serving static assets (SVG logo)
- Responsive, user-friendly HTML interface
- Token and user management for further integration

## Roadmap to Use

### 1. Prerequisites
- PlatformIO installed (VS Code recommended)
- ESP32 board
- USB cable for flashing

### 2. Project Setup
1. **Clone or download this repository.**
2. **Open the project in VS Code with PlatformIO extension.**
3. **Place your SVG logo in the `data/` folder as `logo_blue.svg`.**
4. **Upload the LittleFS filesystem to the ESP32:**
   ```
   pio run --target uploadfs
   ```
5. **Build and upload the firmware:**
   ```
   pio run --target upload
   ```
6. **Open the serial monitor to view debug output:**
   ```
   pio device monitor
   ```

### 3. Usage
1. **Power on the ESP32.**
2. **Connect to the WiFi AP:**
   - SSID: `ESP32_AP`
   - Password: `12345678`
3. **Open a browser and navigate to:**
   - http://192.168.4.1
   - or http://esp32ap.local/ (if your OS supports mDNS)
4. **Configure your target WiFi network via the web portal.**
5. **Monitor connection status and token/user info on the web pages.**
6. **Logo is displayed on all web pages for branding.**

### 4. Customization
- Edit `src/OOP_ESP32_AP_STA.h` and `.cpp` for logic changes.
- Replace `logo_blue.svg` in `data/` for your own branding.
- Adjust HTML/CSS in the handlers for UI tweaks.

### 5. Troubleshooting
- If the logo does not appear, ensure `logo_blue.svg` is in the `data/` folder and re-upload LittleFS.
- Use the serial monitor for debug messages.
- For mDNS, ensure your OS supports `.local` hostnames (install Bonjour on Windows if needed).

---

## Project Structure
- `src/` - Main source code
- `data/` - Filesystem assets (SVG logo)
- `include/` - Header files
- `lib/` - Additional libraries
- `test/` - Test code

## License
MIT
