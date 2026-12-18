# Phase 3: Battery Management & Aux

Adds real-time 3S Li-ion battery voltage telemetry to the dashboard using an ADC voltage divider, plus optional auxiliary outputs (Horn, Lights, Custom).

## Components
- **All Phase 1 components** (ESP32, L298N, 2x DC Motors, 3S Li-ion Battery Pack)
- **1x 100 kΩ Resistor** (`BATT_R_TOP`)
- **1x 22 kΩ Resistor** (`BATT_R_BOTTOM`)
- **Optional Aux:** LEDs, Buzzer, and/or MOSFET/Transistor driver

## Circuit & Connections

### 1. Motor Driver (Same as Phase 1)
- `ENA=32`, `IN1=25`, `IN2=26`, `ENB=33`, `IN3=27`, `IN4=14`, common `GND`.

### 2. Battery Voltage Divider (3S Li-ion, 12.6V max)
- **100 kΩ** resistor: **Battery `+`** → **`GPIO 34`** (`BATT_PIN`)
- **22 kΩ** resistor: **`GPIO 34`** → **`GND`**
- *(Verify with a multimeter that `GPIO 34` is ≤ 3.3V before connecting to ESP32.)*

### 3. Optional Aux Outputs
- Set `HORN_PIN`, `LIGHT_PIN`, or `CUSTOM_PIN` in `config.h` from `-1` to a free GPIO (e.g., `4`, `16`, `17`).

## Procedure

### Setup & Flashing
1. Wire the 100 kΩ / 22 kΩ voltage divider to `GPIO 34`.
2. Open `phase-3-battery-aux.ino` in **Arduino IDE** and upload to the ESP32.
3. *(Optional)* Calibrate `BATT_CAL` in `config.h` using a multimeter (`multimeter_volts / dashboard_volts`).

### Operating
1. Power on the car and open the web dashboard.
2. Monitor live battery voltage and percentage on the HUD.
3. Toggle aux outputs with `H` (Horn), `L` (Lights), or `C` (Custom).
