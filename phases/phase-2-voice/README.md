# Phase 2: Browser-Based Voice Control

Phase 2 adds hands-free **browser-based voice control** on top of the Phase 1 ESP32 Smart RC Car platform, allowing you to drive using spoken commands from your phone or laptop while keeping full manual dashboard control.

## Objectives
- Add **Web Speech API** voice recognition to the embedded WebSocket cockpit UI.
- Map spoken driving commands directly to WebSocket drive messages on port `81`.
- Keep all Phase 1 driving, PWM ramping, fail-safe, and manual controls intact.

---

## Features
- **All Phase 1 driving features** (proportional throttle/steering, PWM ramping, 300 ms fail-safe, Home Wi-Fi & SoftAP modes).
- **Browser-based voice recognition** powered by the **Web Speech API**.
- **WebSocket communication on port `81`** for low-latency command delivery.
- **Manual dashboard control remains available** at all times (touch, mouse, and keyboard).

---

## Hardware Components (Inherited from Phase 1)
- **ESP32 DevKit V1** (ESP32 Arduino Core 3.x)
- **L298N Dual H-Bridge Motor Driver**
- **4× BO DC Gear Motors** (Left pair & Right pair)
- **HC-SR04 Ultrasonic Sensor** *(with 5V → 3.3V voltage divider or level shifter on `ECHO`)*
- **Motor Battery Pack** (7V–12V) & **Separate 5V USB Power Bank** for ESP32
- **Phone or Laptop Microphone** *(no external ESP32 microphone module is required)*

---

## Circuit & Connections
All **Phase 1 motor-driver and ultrasonic sensor wiring remains unchanged**:

| L298N Pin | ESP32 GPIO | Function |
| --- | --- | --- |
| `ENA` | `GPIO 32` | Left motor pair PWM *(remove ENA jumper)* |
| `IN1` | `GPIO 25` | Left motor pair direction 1 |
| `IN2` | `GPIO 26` | Left motor pair direction 2 |
| `ENB` | `GPIO 33` | Right motor pair PWM *(remove ENB jumper)* |
| `IN3` | `GPIO 27` | Right motor pair direction 1 |
| `IN4` | `GPIO 14` | Right motor pair direction 2 |
| `GND` | `GND` | **Common ground (required)** |

- **No extra ESP32 mic wiring:** Voice audio is captured by your phone or laptop's built-in microphone through the browser.

---

## Browser Microphone Permissions & Support
- When you enable Voice Mode in the dashboard, your browser will prompt for **microphone permission** — click **Allow**.
- **Browser support varies:** Not all browsers support the **Web Speech API** (`SpeechRecognition` / `webkitSpeechRecognition`). Desktop/Android Chrome and Edge typically provide the best support; some mobile or privacy-focused browsers may restrict or disable it.
- Some browsers also require a secure context (`HTTPS` or `localhost`) or explicit site permission settings for microphone access over local network IPs.

---

## Voice Commands & WebSocket Flow

### Supported Voice Commands
- **`forward`** — Drive forward
- **`backward`** / **`back`** — Drive in reverse
- **`left`** — Turn left
- **`right`** — Turn right
- **`stop`** — Stop immediately

### How Voice Commands Reach the ESP32
1. Your phone/laptop microphone captures your voice in the browser.
2. The browser's **Web Speech API** transcribes the spoken phrase locally/via browser speech service.
3. The dashboard JavaScript matches the recognized word (`forward`, `backward`/`back`, `left`, `right`, `stop`) and sends the corresponding `D,<throttle>,<steer>` command over **WebSocket (port `81`)** to the ESP32.
4. The ESP32 updates the L298N motor outputs using the same non-blocking PWM ramp and 300 ms fail-safe.

---

## Software Requirements & Arduino IDE Setup
1. Install **Arduino IDE** (2.x recommended).
2. Add **ESP32 by Espressif Systems (version 3.x)** via Boards Manager.
3. Install **`WebSockets`** by **Markus Sattler (`links2004`)** via Library Manager.

---

## Configuration (`config.example.h` → `config.h`)
1. In [`phases/phase-2-voice/`](./), copy `config.example.h` to `config.h`.
2. Update `USE_HOME_WIFI`, `HOME_SSID`, and `HOME_PASS` with your local 2.4 GHz Wi-Fi details (never commit personal credentials to GitHub).
3. Adjust `INVERT_DIRECTION` or `startPwm` if needed for your motors.

---

## Firmware Upload & Dashboard Access
1. Open [`phase-2-voice.ino`](phase-2-voice.ino) in Arduino IDE.
2. Select **ESP32 Dev Module** and your COM port, then click **Upload**.
3. Connect to your home Wi-Fi (`http://rc.local` or the IP in Serial Monitor) or the `ESP32_RC_CAR` SoftAP (`http://192.168.4.1`).
4. Enable Voice Mode in the dashboard, allow microphone access, and speak commands clearly.

---

## Troubleshooting
- **Microphone permission denied:** Check your browser's site settings (lock/info icon in the address bar) and set Microphone to **Allow**, then reload the page.
- **Speech recognition unavailable:** Your browser may not support the Web Speech API, or it may block microphone access on plain `http://` local IPs. Try Chrome or Edge.
- **Browser does not recognize commands:** Speak clearly in a quiet environment and use the exact keywords (`forward`, `backward`, `back`, `left`, `right`, `stop`).
- **Dashboard disconnected:** Verify you are on the same 2.4 GHz Wi-Fi network (or connected to `ESP32_RC_CAR`) and check Serial Monitor (`115200` baud) for the ESP32 IP.
- **Voice commands not moving the car:** Confirm the WebSocket status shows connected, check `START POWER` (`startPwm`) in the settings drawer, and verify L298N power & common `GND`.

---

## Safety Precautions
- Always test with the wheels **lifted off the ground** before driving on the floor.
- Keep your hand near the manual **STOP (`SPACE`)** button in case voice recognition mishears a word.
- Ensure common `GND` between the ESP32, L298N, and power supplies.
- Keep the **300 ms fail-safe** active so the car stops automatically if the connection drops.
