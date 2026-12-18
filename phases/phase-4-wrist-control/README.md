# Phase 4: Wrist Gesture Control (ESP-NOW)

Phase 4 adds a **wearable ESP32 + MPU6050 wrist gesture transmitter** that communicates directly with the car over low-latency **ESP-NOW**, while keeping the WebSocket cockpit UI, battery telemetry, and obstacle protection active on the car.

## Objectives
- Control throttle and steering proportionally by tilting your wrist.
- Use **ESP-NOW** for fast, direct peer-to-peer wireless communication between the wrist ESP32 and car ESP32.
- Include complementary filtering, neutral calibration, arming safety, and automatic sensor recovery.

---

## Features
- **Car Receiver (`Car_Receiver/`):** Runs all Phase 1–3 features (WebSocket cockpit, L298N ramping, 300 ms fail-safe, HC-SR04 obstacle protection, 3S battery telemetry) plus ESP-NOW packet reception.
- **Wrist Transmitter (`Wrist_Transmitter/`):**
  - Proportional tilt-to-drive control (roll = forward/backward, pitch = left/right).
  - Accelerometer + gyroscope complementary filter.
  - Neutral arming safety (output stays `STOP` after boot/recalibration until wrist returns to neutral).
  - `BOOT` button (`GPIO 0`) to recalibrate neutral position anytime.
  - Status LED (`GPIO 2`): Off = disarmed, On = armed, Fast blink = sensor error.
  - 20 Hz packet rate with checksum validation.

---

## Hardware Components
- **Car Side:** All Phase 1–3 components (ESP32 DevKit V1, L298N, 4× BO Motors, HC-SR04 + level shifter/divider, 3S Li-ion Battery, 100 kΩ + 22 kΩ divider, separate 5V USB Power Bank)
- **Wrist Side:**
  - **2nd ESP32 DevKit V1**
  - **MPU6050 6-Axis IMU** (Accelerometer + Gyroscope)
  - **USB Power Bank / Battery** for the wrist unit
  - **Jumper Wires**

---

## Circuit & Connections

### 1. Car Receiver (`Car_Receiver/`)
- Same wiring as Phase 1 & Phase 3:
  - **L298N:** `ENA=32`, `IN1=25`, `IN2=26`, `ENB=33`, `IN3=27`, `IN4=14`, common `GND`.
  - **HC-SR04:** `TRIG=18`, `ECHO=19` (via 5V → 3.3V divider/level shifter), `VCC=5V`, `GND=GND`.
  - **Battery Divider:** `GPIO 34` (`100 kΩ` to Battery `+`, `22 kΩ` to `GND`).

### 2. Wrist Transmitter (`Wrist_Transmitter/`)
| MPU6050 Pin | Wrist ESP32 Pin | Function |
| --- | --- | --- |
| `VCC` | `3V3` | 3.3V power |
| `GND` | `GND` | Ground |
| `SDA` | `GPIO 21` | I2C Data (`SDA_PIN`) |
| `SCL` | `GPIO 22` | I2C Clock (`SCL_PIN`) |

- **Onboard `BOOT` button (`GPIO 0`):** Press to recalibrate neutral wrist position.
- **Onboard LED (`GPIO 2`):** Off = disarmed, On = armed, Fast blink = sensor error.

---

## Software Requirements & Arduino IDE Setup
1. Install **Arduino IDE** (2.x recommended).
2. Add **ESP32 by Espressif Systems (version 3.x)** via Boards Manager.
3. Install **`WebSockets`** by **Markus Sattler (`links2004`)** via Library Manager (required for `Car_Receiver`).

---

## Configuration & Pairing

### 1. Car Receiver (`Car_Receiver/config.h`)
1. Copy `Car_Receiver/config.example.h` to `Car_Receiver/config.h`.
2. Configure your local Wi-Fi settings if using Home Wi-Fi, and note `AP_CHANNEL` (default `6`).
3. Flash [`Car_Receiver/Car_Receiver.ino`](Car_Receiver/Car_Receiver.ino) to the **Car ESP32** and open Serial Monitor (`115200` baud) to note the printed SoftAP MAC address:
   `[ESP-NOW] Car AP MAC: XX:XX:XX:XX:XX:XX`

### 2. Wrist Transmitter (`Wrist_Transmitter/Wrist_Transmitter.ino`)
1. Update `carApMac[]` with your Car ESP32's SoftAP MAC address (or set `USE_BROADCAST true` for testing).
2. Ensure `ESPNOW_CHANNEL` matches `AP_CHANNEL` on the car (`6`).
3. Flash [`Wrist_Transmitter/Wrist_Transmitter.ino`](Wrist_Transmitter/Wrist_Transmitter.ino) to the **Wrist ESP32**.

*(For tuning deadzones and tilt angles, see [`CALIBRATION_V3.md`](CALIBRATION_V3.md).)*

---

## Operating Procedure
1. Power on the **Car ESP32** and motor battery.
2. Power on the **Wrist ESP32** while holding your wrist flat/neutral.
3. Wait for the Wrist LED (`GPIO 2`) to turn solid **ON** (armed).
4. Tilt forward/backward for throttle and left/right for steering.
5. Press `BOOT` (`GPIO 0`) anytime to recalibrate neutral.

---

## Troubleshooting
- **Wrist LED blinking fast:** MPU6050 not detected — check `VCC→3V3`, `GND→GND`, `SDA→21`, `SCL→22`.
- **Car doesn't respond to wrist:** Verify `carApMac[]` matches the Car ESP32's `[ESP-NOW] Car AP MAC` and `ESPNOW_CHANNEL` matches `AP_CHANNEL`.
- **Direction reversed:** Flip `INVERT_THROTTLE` / `INVERT_STEER` in `Wrist_Transmitter.ino`.

---

## Safety Precautions
- Always test with the car's wheels **lifted off the ground** first.
- Keep your wrist flat during boot so neutral calibration is accurate.
- Keep the **300 ms fail-safe** active so the car stops if the wrist transmitter goes out of range or powers off.
