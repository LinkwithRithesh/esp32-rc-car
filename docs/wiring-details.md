# Wiring Details — ESP32 + L298N RC Car

## 1. ESP32 ↔ L298N Motor Driver

| L298N Pin | ESP32 GPIO | Wire Color (Suggested) | Function |
| --- | --- | --- | --- |
| `ENA` | `GPIO 32` | Yellow | Left motor PWM speed (remove jumper) |
| `IN1` | `GPIO 25` | Orange | Left motor direction 1 |
| `IN2` | `GPIO 26` | Blue | Left motor direction 2 |
| `ENB` | `GPIO 33` | Green | Right motor PWM speed (remove jumper) |
| `IN3` | `GPIO 27` | Purple | Right motor direction 1 |
| `IN4` | `GPIO 14` | White | Right motor direction 2 |
| `GND` | `GND` | Black | **Common ground (required)** |

---

## 2. Motors ↔ L298N

- **Left Motor**: `OUT1` and `OUT2`
- **Right Motor**: `OUT3` and `OUT4`

*(If a wheel spins backward, swap its two motor wires on `OUT1/OUT2` or `OUT3/OUT4`, or toggle `INVERT_DIRECTION` in `rc/config.h`.)*

---

## 3. Power Supply

- **Motor Battery (`7V–12V`, e.g., 2S/3S LiPo or 6×AA)**:
  - `+` → L298N `12V` (`+12V` screw terminal)
  - `-` → L298N `GND`
- **ESP32 Power**:
  - **Option A (Recommended)**: Separate 5V USB power bank into ESP32 USB port + **common `GND`** wire to L298N `GND`.
  - **Option B**: L298N `5V` output → ESP32 `VIN` / `5V` (only when L298N `5V_EN` jumper is installed and battery `≤ 12V`).

---

## 4. Optional Auxiliary Outputs

Configured in `rc/config.h` (set to `-1` when unused):

- `HORN_PIN` — Buzzer / horn (use a transistor/MOSFET if > 20 mA)
- `LIGHT_PIN` — Headlights / LEDs (with current-limiting resistor)
- `CUSTOM_PIN` — Custom accessory output
