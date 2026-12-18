# Phase 4: Wrist Control (ESP-NOW)

Adds a wearable ESP32 + MPU6050 wrist gesture transmitter communicating over low-latency ESP-NOW alongside the car receiver.

## Components
- **Car Side:** All Phase 1 + Phase 3 components (ESP32, L298N, Motors, Battery, 100 kΩ + 22 kΩ divider)
- **Wrist Side:**
  - **2nd ESP32 DevKit V1**
  - **MPU6050 6-Axis IMU** (Accelerometer + Gyroscope)
  - **USB Power Bank / LiPo** for the wrist unit

## Circuit & Connections

### 1. Car Receiver (`Car_Receiver/`)
- Same wiring as Phase 1 & Phase 3 (`ENA=32`, `IN1=25`, `IN2=26`, `ENB=33`, `IN3=27`, `IN4=14`, `BATT_PIN=34`, common `GND`).

### 2. Wrist Transmitter (`Wrist_Transmitter/`)
| MPU6050 Pin | Wrist ESP32 Pin | Function |
| --- | --- | --- |
| `VCC` | `3V3` | Power (3.3V) |
| `GND` | `GND` | Ground |
| `SDA` | `GPIO 21` | I2C Data (`SDA_PIN`) |
| `SCL` | `GPIO 22` | I2C Clock (`SCL_PIN`) |

- **Onboard `BOOT` button (`GPIO 0`)**: Press to recalibrate neutral wrist position.
- **Onboard LED (`GPIO 2`)**: Off = disarmed, On = armed, Fast blink = sensor error.

## Procedure

### Setup & Flashing
1. Flash `Car_Receiver/Car_Receiver.ino` to the **Car ESP32** and note its SoftAP MAC address in Serial Monitor (`[ESP-NOW] Car AP MAC: ...`).
2. Update `carApMac[]` in `Wrist_Transmitter/Wrist_Transmitter.ino` (or set `USE_BROADCAST true`) and ensure `ESPNOW_CHANNEL` matches `AP_CHANNEL` (`6`).
3. Flash `Wrist_Transmitter/Wrist_Transmitter.ino` to the **Wrist ESP32**.

### Operating
1. Power on the Car ESP32, then power on the Wrist ESP32 while holding your wrist flat/neutral.
2. Once the Wrist LED turns solid **ON** (armed), tilt forward/backward for throttle and left/right for steering.
3. Press `BOOT` (`GPIO 0`) anytime to recalibrate neutral.
