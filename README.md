# ESP32 Smart RC Car

A modular, real-time **ESP32 Smart RC Car** featuring a low-latency WebSocket cockpit UI, browser-based voice control, 3S Li-ion battery telemetry, and an ESP-NOW wearable wrist gesture controller.

## Objectives
- Build a responsive, non-blocking RC car platform powered by **ESP32** and an **L298N** dual H-bridge motor driver.
- Provide a mobile- and desktop-friendly **WebSocket Cockpit HUD** with proportional throttle/steering, smooth PWM ramping, and a 300 ms fail-safe auto-stop.
- Progressively expand the platform across four self-contained development phases: core driving, voice commands, battery monitoring & aux outputs, and wearable IMU wrist control.

---

## Demo Video

- [Watch Demo Video on Google Drive](https://drive.google.com/file/d/1eRxUu9vS8bzzv9SRCmRiv08G5MCAJWAA/view?usp=sharing)

## Project Photos

![RC Car Photo 1](photos/rc-car-1.jpg)
![RC Car Photo 2](photos/rc-car-2.jpg)
![RC Car Photo 3](photos/rc-car-3.jpg)
![RC Car Photo 4](photos/rc-car-4.jpg)

---

## System Architecture

```mermaid
flowchart LR
    Phone["Phone / Browser Cockpit<br/>(Touch, Keyboard, Voice)"] -->|WebSocket :81| Car["Car ESP32<br/>(Wi-Fi + ESP-NOW + PWM)"]
    Wrist["Wrist ESP32 + MPU6050<br/>(Phase 4 Gesture)"] -->|ESP-NOW| Car
    Car -->|GPIO 32,33,25,26,27,14| L298N["L298N Driver<br/>(4x BO Motors)"]
    HC["HC-SR04 Ultrasonic<br/>(TRIG 18 / ECHO 19)"] -->|Distance| Car
    Batt["3S Li-ion Divider<br/>(GPIO 34)"] -->|ADC| Car
```

## Development Phases

Each phase is stored in its own standalone folder under [`phases/`](phases/) with dedicated firmware, configuration, and setup documentation:

| Phase | Folder | Description |
| --- | --- | --- |
| **Phase 1** | [`phases/phase-1-core-rc/`](phases/phase-1-core-rc/README.md) | Core ESP32 RC car with upgraded WebSocket cockpit dashboard, PWM ramping, and 300 ms fail-safe |
| **Phase 2** | [`phases/phase-2-voice/`](phases/phase-2-voice/README.md) | Browser microphone voice control using the Web Speech API |
| **Phase 3** | [`phases/phase-3-battery-aux/`](phases/phase-3-battery-aux/README.md) | 3S Li-ion battery voltage monitoring via ADC divider and optional auxiliary outputs |
| **Phase 4** | [`phases/phase-4-wrist-control/`](phases/phase-4-wrist-control/README.md) | ESP-NOW wearable wrist gesture controller (`Car_Receiver` + `Wrist_Transmitter` with MPU6050) |
| **Phase 5** | [`phases/phase-5-active-braking/`](phases/phase-5-active-braking/README.md) | Active braking support |

---

## Requirements

### Hardware
- **ESP32 DevKit V1** (Car controller; add a **2nd ESP32 DevKit V1** for Phase 4 wrist transmitter)
- **L298N Dual H-Bridge Motor Driver**
- **2× DC Gear Motors** (Left & Right)
- **Battery Pack** (7V–12V, e.g., 3S Li-ion 12.6V max or 6× AA)
- **100 kΩ + 22 kΩ Resistors** (for Phase 3 battery voltage divider)
- **MPU6050 6-Axis IMU** (for Phase 4 wrist gesture transmitter)
- **HC-SR04 Ultrasonic Sensor** *(optional hardware module for distance/obstacle sensing)*
- **Jumper Wires** & optional **USB Power Bank** for logic power

### Software
- **Arduino IDE** (2.x recommended)
- **ESP32 Arduino Core 3.x** (`esp32` by Espressif Systems — uses `ledcAttach` / `ledcWrite`)
- **WebSockets** library by Markus Sattler (`links2004`)

---

## Circuit & Connections

### Circuit Diagram
![Circuit Diagram](docs/circuit-diagram.png)

### 1. L298N Motor Driver ↔ Car ESP32
| L298N Pin | ESP32 GPIO | Function |
| --- | --- | --- |
| `ENA` | `GPIO 32` | Left motor PWM *(remove ENA jumper)* |
| `IN1` | `GPIO 25` | Left motor direction 1 |
| `IN2` | `GPIO 26` | Left motor direction 2 |
| `ENB` | `GPIO 33` | Right motor PWM *(remove ENB jumper)* |
| `IN3` | `GPIO 27` | Right motor direction 1 |
| `IN4` | `GPIO 14` | Right motor direction 2 |
| `GND` | `GND` | **Common ground (required)** |

- **Motors:** Left Motor → `OUT1` / `OUT2`, Right Motor → `OUT3` / `OUT4`.
- **Power:** Battery `+` (7V–12V) → L298N `+12V`, Battery `−` → L298N `GND`. Power the ESP32 via USB power bank or L298N `5V` → `VIN/5V` (if `5V_EN` jumper is installed).

### 2. HC-SR04 Ultrasonic Sensor *(Obstacle Protection)*
| HC-SR04 Pin | Connection | Notes |
| --- | --- | --- |
| `VCC` | `5V` | 5V supply |
| `GND` | `GND` | Common ground |
| `TRIG` | `GPIO 18` | Trigger output from ESP32 |
| `ECHO` | `GPIO 19` *(via 5V→3.3V divider/level shifter)* | **ESP32 GPIOs are not 5V tolerant** |

### 3. MPU6050 Wrist Controller ↔ Wrist ESP32 (Phase 4)
| MPU6050 Pin | Wrist ESP32 Pin | Function |
| --- | --- | --- |
| `VCC` | `3V3` | 3.3V power |
| `GND` | `GND` | Ground |
| `SDA` | `GPIO 21` | I2C Data (`SDA_PIN`) |
| `SCL` | `GPIO 22` | I2C Clock (`SCL_PIN`) |

- **Onboard `BOOT` button (`GPIO 0`):** Press to recalibrate neutral wrist position.
- **Onboard LED (`GPIO 2`):** Off = disarmed, On = armed, Fast blink = sensor error.

### 4. Battery Voltage Monitoring (Phase 3 & 4)
To safely measure a **3S Li-ion pack (up to 12.6V)** on the ESP32's 3.3V ADC (`GPIO 34`, `ADC1` input-only):
- Connect a **100 kΩ** resistor (`BATT_R_TOP`) between **Battery `+`** and **`GPIO 34`**.
- Connect a **22 kΩ** resistor (`BATT_R_BOTTOM`) between **`GPIO 34`** and **`GND`**.
- This scales 12.6V down to ~2.27V, keeping the ADC pin safely below 3.3V. Readings are averaged over 50 samples and calibrated via `BATT_CAL` in `config.h`.

---

## Installation & Configuration

1. **Install Arduino IDE** and add **ESP32 by Espressif Systems (v3.x)** via Boards Manager.
2. **Install Library:** In **Sketch → Include Library → Manage Libraries**, install **`WebSockets`** by **Markus Sattler (`links2004`)**.
3. **Choose a Phase:** Open the `.ino` sketch inside the desired `phases/phase-X-.../` folder.
4. **Configure `config.h`:**
   - Copy `config.example.h` to `config.h` if needed, and set your own 2.4 GHz Wi-Fi credentials (`HOME_SSID`, `HOME_PASS`) and `USE_HOME_WIFI`.
   - Set `AP_CHANNEL` / `ESPNOW_CHANNEL` (for Phase 4) and `INVERT_DIRECTION` if forward/reverse are swapped.
   - Never commit personal Wi-Fi passwords to version control.
5. **Upload:** Select **ESP32 Dev Module** and your COM port, then click **Upload**.

---

## Wi-Fi Operating Modes

- **Home Wi-Fi (Station Mode):** When `USE_HOME_WIFI` is `true`, the ESP32 joins your 2.4 GHz router and is reachable via mDNS (`http://rc.local`) or the IP printed in Serial Monitor.
- **SoftAP Fallback Mode:** When `USE_HOME_WIFI` is `false` (or Station mode fails), the ESP32 creates its own `ESP32_RC_CAR` access point at `http://192.168.4.1` with captive-portal support. Configure your own AP passphrase in `config.h` before flashing.

---

## WebSocket Command Protocol (Port 81)

- `D,<throttle>,<steer>` — Drive command (`-100..100` each)
- `V<speed>` — Max PWM limit (`100..255`)
- `S<pwm>` — Start power PWM (`0..220`) to overcome motor deadzone
- `A,<H|L|C>,<0|1>` — Auxiliary output toggle (Horn / Lights / Custom)
- `H` — Idle heartbeat
- `P` — Ping (car replies `P`)

---

## Safety Precautions
- **Verify Voltage Divider First:** Always check `GPIO 34` with a multimeter before connecting the ESP32 so voltage never exceeds **3.3V**.
- **Common Ground:** Always connect L298N `GND` and ESP32 `GND` together.
- **Power Stability:** If you experience brownout resets (reset reason `15`), power the ESP32 from a separate 5V USB power bank or add a bulk capacitor across `5V`/`GND`.
- **Fail-Safe:** Keep the 300 ms `COMMAND_TIMEOUT_MS` fail-safe enabled so the car stops automatically if Wi-Fi or ESP-NOW signal is lost.
- **Li-ion Safety:** Do not over-discharge 3S Li-ion cells; monitor battery voltage on the HUD.

---

## Troubleshooting
- **ESP32 resets when motors start (Brownout `15`):** Power the ESP32 from a separate 5V USB power bank and keep common `GND`.
- **Car won't move forward:** Check HC-SR04 wiring (`TRIG=18`, `ECHO=19` via divider/level shifter) — invalid or stale readings block forward motion.
- **Motors hum but don't move:** Increase `START POWER` (`startPwm`) in the dashboard settings drawer.
- **Wrist controller not responding (Phase 4):** Verify `carApMac[]` matches the Car ESP32's SoftAP MAC and `ESPNOW_CHANNEL` matches `AP_CHANNEL`.

---

## Repository Structure

```text
esp32-rc-car/
├── docs/
│   ├── circuit-diagram.png
│   ├── PHASES.md
│   └── wiring-details.md
├── phases/
│   ├── phase-1-core-rc/
│   ├── phase-2-voice/
│   ├── phase-3-battery-aux/
│   └── phase-4-wrist-control/
│       ├── Car_Receiver/
│       └── Wrist_Transmitter/
├── photos/
│   ├── rc-car-1.jpg
│   ├── rc-car-2.jpg
│   ├── rc-car-3.jpg
│   └── rc-car-4.jpg
├── .gitignore
└── README.md
```

---

## Author

- **Rithesh** — [@LinkwithRithesh](https://github.com/LinkwithRithesh)
- **Repository:** [https://github.com/LinkwithRithesh/esp32-rc-car](https://github.com/LinkwithRithesh/esp32-rc-car)
