# Phase 3: Battery Management & Auxiliary Outputs

Phase 3 adds **real-time 3S Li-ion battery voltage telemetry** to the WebSocket cockpit HUD using an ESP32 ADC voltage divider, along with support for **optional auxiliary outputs** (Horn, Lights, Custom).

## Objectives
- Monitor 3S Li-ion pack voltage (up to 12.6V) safely on an ESP32 `ADC1` pin (`GPIO 34`).
- Display live battery voltage and percentage on the web dashboard.
- Support optional auxiliary outputs (`HORN_PIN`, `LIGHT_PIN`, `CUSTOM_PIN`) toggled from the dashboard or keyboard.

---

## Features
- **All Phase 1 & Phase 2 features** (WebSocket cockpit on port `81`, proportional driving, PWM ramping, 300 ms fail-safe, voice control, HC-SR04 obstacle protection).
- **3S Li-ion battery telemetry** averaged over 50 ADC samples (`BATT_SAMPLES = 50`, `BATT_SAMPLE_MS = 10`) and broadcast every 1000 ms.
- **Calibration support** via `BATT_CAL` in `config.h`.
- **Optional auxiliary outputs** (`H` = Horn, `L` = Lights, `C` = Custom).

---

## Hardware Components
- **All Phase 1 components** (ESP32 DevKit V1, L298N, 4× BO Motors, HC-SR04 + level shifter/divider, 3S Li-ion Battery Pack, separate 5V USB Power Bank for ESP32)
- **1× 100 kΩ Resistor** (`BATT_R_TOP`)
- **1× 22 kΩ Resistor** (`BATT_R_BOTTOM`)
- **Optional Aux:** LEDs, Buzzer, and/or MOSFET/Transistor driver

---

## Circuit & Connections

### 1. Motor Driver & Ultrasonic Sensor (Same as Phase 1)
- **L298N:** `ENA=32`, `IN1=25`, `IN2=26`, `ENB=33`, `IN3=27`, `IN4=14`, common `GND`.
- **HC-SR04:** `TRIG=18`, `ECHO=19` (via 5V → 3.3V divider/level shifter), `VCC=5V`, `GND=GND`.

### 2. Battery Voltage Divider (`GPIO 34`)
- **100 kΩ** resistor (`BATT_R_TOP`): **Battery `+`** → **`GPIO 34`** (`BATT_PIN`)
- **22 kΩ** resistor (`BATT_R_BOTTOM`): **`GPIO 34`** → **`GND`**

> **Why `GPIO 34`?** `GPIO 34` is an `ADC1` input-only pin. `ADC2` pins cannot be used reliably while Wi-Fi is active.
> **Safety Check:** With 12.6V full charge, the 100 kΩ / 22 kΩ divider outputs ~2.27V. Always verify `GPIO 34` with a multimeter (`≤ 3.3V`) before connecting to the ESP32.

### 3. Optional Auxiliary Outputs
- Set `HORN_PIN`, `LIGHT_PIN`, or `CUSTOM_PIN` in `config.h` from `-1` to a free GPIO (e.g., `4`, `16`, `17`).
- Use a transistor or MOSFET driver for high-current loads like buzzers or bright LEDs.

---

## Software Requirements & Arduino IDE Setup
1. Install **Arduino IDE** (2.x recommended).
2. Add **ESP32 by Espressif Systems (version 3.x)** via Boards Manager.
3. Install **`WebSockets`** by **Markus Sattler (`links2004`)** via Library Manager.

---

## Configuration (`config.example.h` → `config.h`)
1. In [`phases/phase-3-battery-aux/`](./), copy `config.example.h` to `config.h`.
2. Configure your local 2.4 GHz Wi-Fi credentials (`USE_HOME_WIFI`, `HOME_SSID`, `HOME_PASS`) — never commit personal credentials to GitHub.
3. *(Optional)* Calibrate `BATT_CAL` using a multimeter:
   `BATT_CAL = multimeter_volts / dashboard_volts`

---

## Firmware Upload & Dashboard Access
1. Open [`phase-3-battery-aux.ino`](phase-3-battery-aux.ino) in Arduino IDE.
2. Select **ESP32 Dev Module** and your COM port, then click **Upload**.
3. Open `http://rc.local` (Home Wi-Fi) or `http://192.168.4.1` (SoftAP `ESP32_RC_CAR`).
4. Check the live battery voltage readout on the HUD and toggle aux outputs with `H`, `L`, or `C`.

---

## Troubleshooting
- **Battery reading shows invalid / `0V`:** Check the 100 kΩ / 22 kΩ divider connections to `GPIO 34` and common `GND`. Readings outside `7.5V–13.2V` (`BATT_VALID_MIN`–`BATT_VALID_MAX`) are reported as invalid.
- **Voltage slightly off from multimeter:** Adjust `BATT_CAL` in `config.h` and re-upload.
- **Aux output not working:** Ensure the pin is changed from `-1` to a valid free GPIO in `config.h`.

---

## Safety Precautions
- **Always measure the divider output with a multimeter** before connecting `GPIO 34` — exceeding `3.3V` will damage the ESP32.
- **Do not over-discharge 3S Li-ion cells**; stop driving when the pack approaches low-voltage limits.
- Always share a **common `GND`** across the battery, L298N, and ESP32.
