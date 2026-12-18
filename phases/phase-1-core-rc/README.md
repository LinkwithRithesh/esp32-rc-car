# Phase 1: Core RC Car & WebSocket Cockpit

Phase 1 establishes the foundational **ESP32 Smart RC Car** platform: a responsive, non-blocking WebSocket-controlled car with smooth motor ramping, fail-safe protection, and ultrasonic obstacle protection.

## Objectives
- Build a reliable 4-wheel differential-drive RC car using an **ESP32** and **L298N** motor driver.
- Host an embedded **WebSocket Cockpit UI** for real-time proportional driving from any phone or computer.
- Add **300 ms communication fail-safe** and **HC-SR04 ultrasonic obstacle protection** for safer indoor testing.

---

## Features
- **ESP32-based RC car** running non-blocking firmware.
- **WebSocket dashboard on port `81`** with live ping readout and settings drawer.
- **Proportional throttle and steering** (`-100..100` each).
- **Non-blocking PWM motor ramping** and `startPwm` deadzone compensation.
- **300 ms communication timeout fail-safe** (auto-stops motors on signal loss or disconnect).
- **Home Wi-Fi (Station) and standalone Access Point (SoftAP)** modes.
- **HC-SR04 ultrasonic obstacle protection** (blocks forward movement when an obstacle is detected).

---

## Hardware Components
- **ESP32 DevKit V1** (ESP32 Arduino Core 3.x)
- **L298N Dual H-Bridge Motor Driver**
- **4× BO DC Gear Motors** (arranged as Left pair and Right pair)
- **HC-SR04 Ultrasonic Distance Sensor**
- **Voltage Divider Resistors or Logic Level Shifter** (for HC-SR04 `ECHO` 5V → 3.3V)
- **Motor Battery Pack** (7V–12V, e.g., 3S Li-ion or 6× AA)
- **Separate 5V USB Power Bank** (recommended for ESP32)
- **Chassis, Wheels, Switch, and Jumper Wires**

---

## Circuit & Connections

### 1. ESP32 ↔ L298N Motor Driver
| L298N Pin | ESP32 GPIO | Function |
| --- | --- | --- |
| `ENA` | `GPIO 32` | Left motor pair PWM *(remove ENA jumper)* |
| `IN1` | `GPIO 25` | Left motor pair direction 1 |
| `IN2` | `GPIO 26` | Left motor pair direction 2 |
| `ENB` | `GPIO 33` | Right motor pair PWM *(remove ENB jumper)* |
| `IN3` | `GPIO 27` | Right motor pair direction 1 |
| `IN4` | `GPIO 14` | Right motor pair direction 2 |
| `GND` | `GND` | **Common ground (required)** |

### 2. Four BO Motors (Left & Right Pairs)
- **Left Pair (`OUT1` / `OUT2`):** Wire the front-left and rear-left BO motors in parallel to L298N `OUT1` and `OUT2` so both left wheels spin together.
- **Right Pair (`OUT3` / `OUT4`):** Wire the front-right and rear-right BO motors in parallel to L298N `OUT3` and `OUT4` so both right wheels spin together.
- *(If one motor spins opposite to its pair, swap that motor's two wires.)*

### 3. HC-SR04 Ultrasonic Sensor ↔ ESP32
| HC-SR04 Pin | ESP32 / Power | Notes |
| --- | --- | --- |
| `VCC` | `5V` | 5V supply |
| `GND` | `GND` | Common ground |
| `TRIG` | `GPIO 18` | Trigger output from ESP32 |
| `ECHO` | `GPIO 19` *(via level shifter / divider)* | **Must be stepped down from 5V to 3.3V** |

> **Important:** ESP32 GPIO pins are **not 5V tolerant**. Always pass `ECHO` through a voltage divider (e.g., 1 kΩ + 2 kΩ) or a 5V-to-3.3V logic level shifter before connecting to `GPIO 19`.

### 4. Safe Power Arrangements
- **Motor Power:** Connect the motor battery (`7V–12V`) positive to L298N `+12V` and negative to L298N `GND`.
- **ESP32 Power:** Power the ESP32 from a **separate 5V USB power bank** to prevent motor current spikes from causing brownout resets, and **keep `GND` connected** between the ESP32 and L298N.
- **L298N 5V Output Warning:** Do **not** connect the L298N `5V` pin to the ESP32 `5V`/`VIN` pin unless you have verified your L298N board's onboard 5V regulator, jumper configuration (`5V_EN`), and input voltage limits.

---

## Obstacle Protection Behavior
- **Obstacle Threshold:** Forward movement is blocked when distance is **≤ 20 cm**.
- **Release Threshold:** Forward movement is allowed again once distance clears **≥ 25 cm** (hysteresis prevents jitter).
- **Invalid or Stale Readings:** If the sensor returns an invalid or stale reading, forward movement is prevented as a precaution.
- *Note: Ultrasonic obstacle protection is a safety assist for basic indoor testing and does **not** guarantee collision avoidance (angled, soft, or fast-approaching objects may not be detected).*

---

## Software Requirements & Arduino IDE Setup
1. Install **Arduino IDE** (2.x recommended).
2. Add **ESP32 by Espressif Systems (version 3.x)** in **Tools → Board → Boards Manager**.
3. Install **`WebSockets`** by **Markus Sattler (`links2004`)** via **Sketch → Include Library → Manage Libraries**.

---

## Configuration Instructions
1. In [`phases/phase-1-core-rc/`](./), copy `config.example.h` to `config.h`.
2. Open `config.h` and configure:
   - `USE_HOME_WIFI`: `true` to join your 2.4 GHz router, or `false` for standalone SoftAP mode.
   - `HOME_SSID` and `HOME_PASS`: Enter your local 2.4 GHz Wi-Fi credentials locally (never commit personal credentials to GitHub).
   - `INVERT_DIRECTION`: Flip `true`/`false` if forward and reverse are swapped.
   - `startPwm`: Adjust the minimum PWM needed for your BO motors to start moving smoothly.

---

## Firmware Upload Procedure
1. Open [`phase-1-core-rc.ino`](phase-1-core-rc.ino) in Arduino IDE.
2. Select **Tools → Board → ESP32 Dev Module**.
3. Select the correct **Port** and click **Upload**.
4. Open **Serial Monitor** at `115200` baud to verify Wi-Fi connection and IP address.

---

## Dashboard Access & Driving Controls
- **Home Wi-Fi Mode:** Connect your phone/PC to the same 2.4 GHz network and open `http://rc.local` (or the IP printed in Serial Monitor).
- **SoftAP Mode:** Connect to the `ESP32_RC_CAR` Wi-Fi network and open `http://192.168.4.1`.
- **Controls:**
  - **Touch / Mouse:** Drag the left **Throttle** lever and right **Steering** wheel.
  - **Keyboard:** `W`/`S` (throttle), `A`/`D` (steer), `SPACE` (hard stop), `SHIFT` (turbo).
  - **Settings Drawer:** Tune `MAX POWER`, `START POWER`, and `STEER RANGE`.

---

## Troubleshooting
- **ESP32 resets when motors start (Brownout reset `15`):** Power the ESP32 from a separate USB power bank instead of sharing the motor battery, and verify common `GND`.
- **Motors hum but don't move:** Increase `START POWER` (`startPwm`) in the dashboard settings drawer.
- **Car won't move forward:** Check the HC-SR04 wiring (`TRIG=18`, `ECHO=19` with level shifter) — invalid or stale sensor readings block forward motion.
- **Can't reach `http://rc.local`:** Use the IP address printed in Serial Monitor (`115200` baud).

---

## Safety Precautions
- Always test with the wheels **lifted off the ground** first.
- Never connect HC-SR04 `ECHO` (5V) directly to `GPIO 19` without a voltage divider or level shifter.
- Always share a **common `GND`** between the ESP32, L298N, and HC-SR04.
- Keep the **300 ms fail-safe** enabled so the car stops if the browser disconnects.
