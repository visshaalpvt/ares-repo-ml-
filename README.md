# 🤖 PROJECT A.R.E.S.
### Autonomous Reconnaissance & Environmental Sentinel

> A multi-sensor ESP32-based robot with a 4-DOF robotic arm, real-time web dashboard, GPS tracking, black-box data logging, and an integrated ESP8266 fire extinguisher subsystem.

---

## 📋 Table of Contents
- [Overview](#overview)
- [System Architecture](#system-architecture)
- [Hardware Components](#hardware-components)
- [Wiring & Pin Reference](#wiring--pin-reference)
- [Software & Libraries](#software--libraries)
- [File Structure](#file-structure)
- [ESP32 Firmware (`v_1.ino`)](#esp32-firmware-v_1ino)
- [ESP8266 Fire Extinguisher (`esp8266_extinguisher.ino`)](#esp8266-fire-extinguisher-esp8266_extinguisherinopinout)
- [Dashboard (`dashboard.html`)](#dashboard-dashboardhtml)
- [API Endpoints](#api-endpoints)
- [SD Card Black-Box Logging](#sd-card-black-box-logging)
- [Setup & Flashing Guide](#setup--flashing-guide)
- [Network Configuration](#network-configuration)
- [How It All Works Together](#how-it-all-works-together)

---

## Overview

PROJECT A.R.E.S. is a remotely monitored and controlled robot built on the **ESP32** microcontroller. It combines:

- **Environmental sensing** — air quality (MQ135), water level, flame detection, temperature, and barometric pressure (BMP280)
- **Motion & orientation** — 6-axis IMU (MPU6050) providing accelerometer + gyroscope data
- **GPS positioning** — real-time latitude/longitude via a NEO-6M or compatible UART GPS module
- **4-DOF robotic arm** — base, shoulder, and two elbow servos with smooth motion control
- **Fire safety subsystem** — a companion ESP8266 board that polls the ESP32 and autonomously activates a water pump relay when fire is detected
- **Real-time web dashboard** — a browser-based UI (`dashboard.html`) that fetches live sensor data, displays charts, and lets you manually control the arm or trigger alerts
- **Black-box SD logging** — all sensor readings are appended to `/blackbox.csv` on an SD card every 5 seconds

---

## System Architecture

```
┌─────────────────────────────────────────────────────────┐
│                     LOCAL WiFi NETWORK                  │
│                                                         │
│  ┌──────────────┐   HTTP GET /data       ┌───────────┐  │
│  │  dashboard   │ ◄──────────────────── │           │  │
│  │  .html       │ ──GET /move ─────────►│  ESP32    │  │
│  │  (browser)   │ ──GET /set_alert ────►│  (A.R.E.S)│  │
│  └──────────────┘                       │           │  │
│                                         │  Sensors  │  │
│  ┌──────────────┐   HTTP GET            │  GPS      │  │
│  │  ESP8266     │ ──/check_alert──────► │  Servos   │  │
│  │  Extinguisher│ ◄── "FIRE" / "OK" ── │  SD Card  │  │
│  │              │                       └───────────┘  │
│  │  Relay/Pump  │                                       │
│  │  LEDs        │                                       │
│  └──────────────┘                                       │
└─────────────────────────────────────────────────────────┘
```

---

## Hardware Components

| Component | Purpose |
|---|---|
| **ESP32 Dev Board** | Main controller — runs firmware, hosts web server |
| **MQ135 Gas Sensor** | Air quality / gas anomaly detection (analog) |
| **Water Level Sensor** | Detects water presence/level (analog) |
| **Flame Sensor (IR)** | Detects open flame (digital, active LOW) |
| **BMP280** | Temperature (°C) and barometric pressure (hPa) via I²C |
| **MPU6050** | 3-axis accelerometer + 3-axis gyroscope via I²C |
| **GPS Module (NEO-6M)** | Real-time lat/lng via UART (RX=16, TX=17) |
| **4× Servo Motors** | Base, shoulder, elbow1, elbow2 of the robotic arm |
| **SD Card Module** | SPI-based SD card for black-box CSV logging |
| **ESP8266 (NodeMCU)** | Companion board for autonomous fire extinguisher |
| **Relay Module** | Switches water pump ON/OFF (controlled by ESP8266) |
| **Water Pump** | Activated by relay during fire event |
| **Green LED** | Status indicator — All Clear |
| **Red LED** | Status indicator — Fire Detected |

---

## Wiring & Pin Reference

### ESP32 Pin Map

| GPIO | Label | Connected To |
|------|-------|-------------|
| 13 | BASE_PIN | Base servo signal |
| 12 | SHOULDER_PIN | Shoulder servo signal |
| 14 | ELBOW1_PIN | Elbow 1 servo signal |
| 27 | ELBOW2_PIN | Elbow 2 servo signal |
| 34 | MQ135_PIN | MQ135 analog output |
| 35 | WATER_PIN | Water sensor analog output |
| 26 | FLAME_PIN | Flame sensor digital output (LOW = fire) |
| 5 | SD_CS | SD card chip select (SPI) |
| 21 | I²C SDA | BMP280 + MPU6050 data |
| 22 | I²C SCL | BMP280 + MPU6050 clock |
| 16 | GPS RX | GPS TX → ESP32 RX2 |
| 17 | GPS TX | GPS RX ← ESP32 TX2 |

> **Note:** BMP280 I²C address is `0x76`. Modify `bmp.begin(0x76)` in `setup()` if yours is `0x77`.

### ESP8266 Pin Map

| GPIO | NodeMCU Label | Connected To |
|------|--------------|-------------|
| 5 | D1 | Relay IN (pump control, active HIGH) |
| 14 | D5 | Green LED anode → 220Ω → GND |
| 12 | D6 | Red LED anode → 220Ω → GND |

---

## Software & Libraries

### ESP32 Libraries (install via Arduino Library Manager)

| Library | Version | Purpose |
|---------|---------|---------|
| `WiFi.h` | Built-in | WiFi connectivity |
| `WebServer.h` | Built-in | HTTP server |
| `Wire.h` | Built-in | I²C communication |
| `SPI.h` | Built-in | SPI communication |
| `SD.h` | Built-in | SD card read/write |
| `Adafruit BMP280` | ≥2.6 | Temperature & pressure |
| `MPU6050` by Electronic Cats | ≥1.3 | Accelerometer + gyroscope |
| `TinyGPS++` | ≥1.0 | GPS NMEA parsing |
| `ESP32Servo` | ≥0.13 | Servo control on ESP32 |

### ESP8266 Libraries

| Library | Purpose |
|---------|---------|
| `ESP8266WiFi.h` | WiFi for ESP8266 |
| `ESP8266HTTPClient.h` | HTTP GET requests |

---

## File Structure

```
Servalence robot/
│
├── v_1.ino                          ← Main ESP32 firmware
├── dashboard.html                   ← Web dashboard (open in browser)
├── README.md                        ← This file
│
├── esp8266_extinguisher/
│   └── esp8266_extinguisher.ino     ← ESP8266 fire extinguisher firmware
│
└── v_1/                             ← Legacy/backup sketch folder
    └── v_1.ino
```

---

## ESP32 Firmware (`v_1.ino`)

This is the heart of the system. When powered on, the ESP32:

1. **Connects to WiFi** using the configured SSID/password
2. **Initializes all sensors** — I²C (BMP280, MPU6050), GPS UART, flame pin
3. **Attaches all servos** to their respective GPIO pins
4. **Starts an HTTP web server** on port 80 and registers all API routes
5. **Enters the main loop** where it:
   - Handles incoming HTTP client requests
   - Reads the flame sensor every cycle
   - If no fire: runs the **arm sweep sequence** (a repeating 3-step motion pattern)
   - If fire detected: **freezes the arm** immediately (mid-motion safe stop) and sets `alertState = "FIRE"`

### Key Functions

#### `smoothMove(servo, current, target)`
Moves a servo one degree at a time with a 10ms delay between steps. During each step it checks the flame sensor — if fire is detected mid-movement, it stops immediately and returns `false`. Also calls `server.handleClient()` so the web server stays responsive even during long movements.

#### `handleData()`
Reads all sensors, builds a JSON response, sends it to the client, and triggers an SD log every 5 seconds.

#### `runArmSweep()`
A non-blocking 3-step state machine:
- **Step 0:** Move base to 100°
- **Step 1:** Move shoulder to 90°, elbow1 to 40°, elbow2 to 10°
- **Step 2:** Move base back to 0° → repeat from step 0

#### `handleCheckAlert()` / `handleSetAlert()`
Used by the ESP8266 and dashboard respectively to get/set the current fire alert state (`"OK"` or `"FIRE"`).

---

## ESP8266 Fire Extinguisher (`esp8266_extinguisher.ino`) — Pinout

This is the autonomous fire response unit. Once flashed and connected to the same WiFi network as the ESP32:

1. **Connects to WiFi**
2. **Every 2 seconds**, sends an HTTP GET to `http://<ESP32_IP>/check_alert`
3. **If response is `"FIRE"`**: turns relay ON (pump activates), red LED ON, green LED OFF
4. **If response is `"OK"`**: turns relay OFF (pump stops), red LED OFF, green LED ON
5. If the HTTP request fails (e.g., ESP32 not reachable), it **keeps its current state** — if the pump was running during a fire, it stays on until it gets a confirmed OK.

> ⚠️ **Important:** Change `esp32IP` in the sketch to match the IP address shown in the ESP32's Serial Monitor after it connects to WiFi.

---

## Dashboard (`dashboard.html`)

Open this file directly in a web browser on any device connected to the same WiFi network as the ESP32. It connects to the ESP32's IP address and provides:

- **Live sensor cards** — air quality, water level, flame status, temperature, pressure
- **IMU data** — accelerometer (X/Y/Z) and gyroscope (X/Y/Z) values with visualization
- **GPS map** — real-time location display
- **Robotic arm control panel** — sliders for each servo (base, shoulder, elbow1, elbow2)
- **Fire alert controls** — manually trigger or clear the fire alert to activate the ESP8266 extinguisher
- **Cautions / event log** — live feed of alerts with severity levels (Critical, Warning, Advisory)
- **Futuristic Project A.R.E.S. UI** — obsidian dark theme, Mars orange-red accents, cosmos purple gradients, Share Tech Mono typography, CRT scanline effects, pulsing status indicators

> The dashboard fetches `/data` every second and `/check_alert` periodically to display the current extinguisher state.

---

## API Endpoints

All endpoints are served by the ESP32 HTTP server on port 80.

| Method | Endpoint | Description | Response |
|--------|----------|-------------|----------|
| GET | `/` | Health check | `"ESP32 OK - open dashboard.html..."` |
| GET | `/data` | All sensor readings as JSON | JSON object |
| GET | `/move?b=&s=&e1=&e2=` | Move arm to given servo angles (0–180) | `"Moved"` |
| GET | `/check_alert` | Current fire alert state | `"OK"` or `"FIRE"` |
| GET | `/set_alert?state=FIRE` | Set alert to FIRE or OK | `"Alert: FIRE"` |
| OPTIONS | (all above) | CORS preflight response | 204 No Content |

### Example `/data` JSON Response

```json
{
  "air": 1450,
  "water": 300,
  "flame": 1,
  "temp": 28.4,
  "pressure": 1013.25,
  "ax": -120,
  "ay": 340,
  "az": 16500,
  "gx": 5,
  "gy": -12,
  "gz": 3,
  "lat": 12.971599,
  "lng": 77.594566
}
```

> `flame: 1` = No fire (sensor HIGH), `flame: 0` = Fire detected (sensor LOW)

---

## SD Card Black-Box Logging

Every 5 seconds, the ESP32 appends a row to `/blackbox.csv` on the SD card. The CSV format is:

```
millis, air, water, flame, temp(°C), pressure(hPa), ax, ay, az, gx, gy, gz, lat, lng, basePos, shoulderPos, elbow1Pos, elbow2Pos
```

This creates a complete flight-recorder-style log of every sensor reading and arm position over time. You can pull the SD card and open the CSV in Excel or any spreadsheet tool for analysis.

---

## Setup & Flashing Guide

### 1. Install Arduino IDE
Download from [arduino.cc](https://www.arduino.cc/en/software). Install the **ESP32** and **ESP8266** board packages via `File → Preferences → Additional Board Manager URLs`:

```
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
https://arduino.esp8266.com/stable/package_esp8266com_index.json
```

### 2. Install Required Libraries
Go to `Sketch → Include Library → Manage Libraries` and install the libraries listed in the [Software & Libraries](#software--libraries) section.

### 3. Flash ESP32
1. Open `v_1.ino` in Arduino IDE
2. Select board: **ESP32 Dev Module**
3. Set the correct COM port
4. Click Upload
5. Open Serial Monitor (115200 baud) and note the IP address printed after WiFi connects

### 4. Flash ESP8266
1. Open `esp8266_extinguisher/esp8266_extinguisher.ino`
2. Update `esp32IP` with the IP address from step 5 above
3. Select board: **NodeMCU 1.0 (ESP-12E Module)**
4. Click Upload

### 5. Open the Dashboard
1. Make sure your PC is on the same WiFi network
2. Open `dashboard.html` in your browser
3. Enter the ESP32's IP address in the dashboard settings
4. You should see live sensor data immediately

---

## Network Configuration

Both the ESP32 and ESP8266 must be on the **same WiFi network**.

Update the WiFi credentials in both sketches:

```cpp
const char* ssid     = "YourNetworkName";
const char* password = "YourPassword";
```

And update the ESP32 IP in the ESP8266 sketch:

```cpp
const char* esp32IP = "192.168.x.x";  // from ESP32 Serial Monitor
```

---

## How It All Works Together

```
1. Robot powers on → ESP32 connects to WiFi, starts HTTP server
2. Arm begins its sweep sequence autonomously (base 0°↔100°, shoulder/elbows cycle)
3. Browser opens dashboard.html → fetches /data every second → displays live readings
4. Flame sensor detects fire (LOW signal):
     a. ESP32 freezes the arm immediately
     b. Sets alertState = "FIRE"
5. ESP8266 polls /check_alert every 2 seconds → receives "FIRE"
     a. Activates relay → water pump turns on
     b. Red LED turns on, green LED turns off
6. Fire is out:
     a. Flame sensor goes HIGH → ESP32 sets alertState = "OK" (or dashboard sends /set_alert?state=OK)
     b. ESP8266 receives "OK" → pump off, green LED on
     c. Arm resumes sweep from where it stopped
7. SD card logs all events continuously every 5 seconds throughout
```

---

## ⚠️ Safety Notes

- Always test the relay/pump wiring with a low-voltage safe load before connecting to a real water pump
- Ensure servos are powered from an external 5V supply, not directly from the ESP32 3.3V pin
- The flame sensor is an IR-based sensor — it can generate false positives from strong sunlight or very bright incandescent bulbs
- GPS requires an outdoor (or near-window) location for a valid fix — `lat/lng` will read `0.000000` until a fix is acquired

---

*Built with ❤️ by the A.R.E.S. team*
