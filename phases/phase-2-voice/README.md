# Phase 2: Voice / Mic Control

Adds browser-based microphone voice commands on top of the Phase 1 RC car WebSocket cockpit.

## Components
- **All Phase 1 components** (ESP32, L298N, 2x DC Motors, Battery Pack, Jumper Wires)
- **Phone or Laptop Microphone** *(no extra ESP32 mic hardware required)*

## Circuit & Connections
- Uses the **exact same wiring as Phase 1** (`ENA=32`, `IN1=25`, `IN2=26`, `ENB=33`, `IN3=27`, `IN4=14`, common `GND`).
- Voice recognition runs in the browser via the Web Speech API and sends drive commands over WebSocket (port `81`).

## Procedure

### Setup & Flashing
1. Open `phase-2-voice.ino` in **Arduino IDE** (ESP32 Core 3.x & `WebSockets` by `links2004`).
2. Configure `USE_HOME_WIFI`, `HOME_SSID`, and `HOME_PASS` in `config.h`.
3. Upload to the ESP32.

### Operating
1. Connect to the dashboard (`http://rc.local` or `http://192.168.4.1`).
2. Allow microphone permissions in your browser when prompted.
3. Use voice commands (e.g., *forward*, *back*, *left*, *right*, *stop*) or manual controls.
