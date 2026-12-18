# Phase 1: Core RC Car & Upgraded Dashboard

Real-time, non-blocking ESP32 RC car firmware with a WebSocket cockpit UI, proportional throttle/steering, smooth PWM ramping, and 300 ms fail-safe.

## Components
- **ESP32 DevKit** (ESP32 Arduino Core 3.x)
- **L298N Dual H-Bridge Motor Driver**
- **2x DC Gear Motors** (Left & Right)
- **Battery Pack** (7V–12V, e.g. 3S Li-ion or 6x AA)
- **Jumper Wires**
- **Optional:** USB Power Bank for ESP32

## Circuit & Connections

### 1. ESP32 ↔ L298N Motor Driver
| L298N Pin | ESP32 GPIO | Function |
| --- | --- | --- |
| `ENA` | `GPIO 32` | Left motor PWM *(remove ENA jumper)* |
| `IN1` | `GPIO 25` | Left motor direction 1 |
| `IN2` | `GPIO 26` | Left motor direction 2 |
| `ENB` | `GPIO 33` | Right motor PWM *(remove ENB jumper)* |
| `IN3` | `GPIO 27` | Right motor direction 1 |
| `IN4` | `GPIO 14` | Right motor direction 2 |
| `GND` | `GND` | **Common ground (required)** |

### 2. Motors & Power
- **Left Motor** → L298N `OUT1` / `OUT2`
- **Right Motor** → L298N `OUT3` / `OUT4`
- **Battery `+`** → L298N `+12V`
- **Battery `−`** → L298N `GND`
- **ESP32 Power**: USB power bank, or L298N `5V` → ESP32 `VIN/5V` *(if `5V_EN` jumper is installed)*

## Procedure

### Setup & Flashing
1. Open `phase-1-core-rc.ino` in **Arduino IDE** (with ESP32 Core 3.x & `WebSockets` by `links2004` installed).
2. In `config.h`, set `USE_HOME_WIFI` (`true` for home 2.4 GHz Wi-Fi, `false` for standalone AP `ESP32_RC_CAR`).
3. Select **ESP32 Dev Module** and your COM port, then click **Upload**.

### Operating
1. Power on the L298N and ESP32.
2. Connect to your home Wi-Fi (`http://rc.local` or IP in Serial Monitor) or AP `ESP32_RC_CAR` (`http://192.168.4.1`).
3. Drive using the touch/mouse throttle & steering controls or keyboard (`W/A/S/D`, `SPACE` stop, `SHIFT` turbo).
