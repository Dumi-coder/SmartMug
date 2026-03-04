# SmartMug - IoT Smart Mug Holder

A smart mug holder powered by an ESP32 that monitors drink temperature, level, and presence with a real-time dark bento web dashboard.

## Hardware

| Component | Purpose |
|-----------|---------|
| ESP32 | Main MCU, WiFi, web server, sensors, outputs |
| DHT11 | Temperature and humidity sensing |
| HC-SR04 | Ultrasonic distance (drink level) |
| LDR | Light-based mug detection |
| Buzzer | Audio reminders |
| Red LED | Warning indicator |
| Green LED | Status indicator |

## Wiring

All pins configurable in `firmware/esp32/mugServer/config.h`

| ESP32 Pin | Component |
|-----------|-----------|
| GPIO4 | DHT11 data |
| GPIO5 | Ultrasonic trigger |
| GPIO18 | Ultrasonic echo |
| GPIO34 | LDR (ADC input) |
| GPIO25 | Buzzer |
| GPIO26 | Red LED |
| GPIO27 | Green LED |

## Project Structure

```
smartMug/
├── firmware/
│   └── esp32/
│       └── mugServer/
│           ├── config.h          # pins, wifi, default thresholds
│           ├── mugServer.ino     # sensors, logic, web server
│           └── data/             # spiffs web files
│               ├── index.html
│               ├── css/style.css
│               └── js/
│                   ├── config.js
│                   ├── api.js
│                   ├── notifications.js
│                   ├── dashboard.js
│                   ├── settings.js
│                   └── app.js
└── README.md
```

## Dependencies (ESP32)

- DHT sensor library (Adafruit)
- AsyncTCP
- ESPAsyncWebServer
- ArduinoJson (Benoit Blanchon)
- SPIFFS (built-in)
- Preferences (built-in)

Install via Arduino Library Manager or PlatformIO.

## Setup

### 1. Configure WiFi
Edit `firmware/esp32/mugServer/config.h`:
```cpp
#define WIFI_SSID "YourWiFiSSID"
#define WIFI_PASS "YourWiFiPassword"
```

### 2. Upload Sketch
Open `firmware/esp32/mugServer/mugServer.ino` in Arduino IDE, select your ESP32 board, and upload.

### 3. Upload Web Files to SPIFFS
Use the **ESP32 Sketch Data Upload** tool:
- Install the [Arduino ESP32 filesystem uploader](https://github.com/me-no-dev/arduino-esp32fs-plugin)
- The `data/` folder will be uploaded to SPIFFS
- Tools > ESP32 Sketch Data Upload

### 4. Access Dashboard
Open Serial Monitor to find the assigned IP, then navigate to `http://<ESP32_IP>` in a browser.

## Features

### Temperature Monitoring
- Classifies drinks as cold (< 15°C), warm (> 40°C), or water (between)
- Tracks temperature change rate (°C/min)
- Predicts time until drink reaches undesired temperature
- Sends reminders before thresholds are crossed

### Drink Level
- Ultrasonic sensor measures distance to liquid surface
- Calculates fill percentage (0-100%)
- Warns when drink is nearly empty (< 20%)

### Mug Detection
- Dual detection using ultrasonic distance and LDR light level
- Detects mug placement and removal events
- Auto-classifies drink on placement

### Alerts
- Web toast notifications (top-right)
- Buzzer audio alerts (configurable duration)
- Red/Green LED indicators
- All alerts configurable from settings page

### Configurable Thresholds
All values adjustable from the web settings page and persisted in NVS:
- Temperature thresholds (cold/warm classification and warnings)
- Distance thresholds (platform, mug detect, full/empty levels)
- LDR thresholds (covered/uncovered)
- Reminder interval, buzzer duration, enable/disable toggles

## Web API

### REST
- `GET /api/data` - current sensor data and state
- `GET /api/settings` - current threshold settings
- `POST /api/settings` - update thresholds (JSON body)

### WebSocket
Real-time data at `ws://<IP>/ws`. Receives JSON with `type: "data"` for sensor updates and `type: "reminder"` for alerts.
