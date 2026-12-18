# ESP32 RC Car (WebSocket Cockpit)

Real-time, non-blocking ESP32 RC car firmware with an embedded cyberpunk-style WebSocket cockpit UI.

## Demo Video

- [Watch Demo Video on Google Drive](https://drive.google.com/file/d/1eRxUu9vS8bzzv9SRCmRiv08G5MCAJWAA/view?usp=sharing)

## Photos

![RC Car Photo 1](photos/rc-car-1.jpg)
![RC Car Photo 2](photos/rc-car-2.jpg)
![RC Car Photo 3](photos/rc-car-3.jpg)
![RC Car Photo 4](photos/rc-car-4.jpg)

## Project Phases

Each phase has its own standalone firmware, **Components**, **Circuit & Connections**, and **Procedure** in its folder:

| Phase | Folder | Description |
| --- | --- | --- |
| **Phase 1** | [phases/phase-1-core-rc/](file:///d:/rc/phases/phase-1-core-rc/README.md) | Core ESP32 RC car with upgraded WebSocket cockpit dashboard |
| **Phase 2** | [phases/phase-2-voice/](file:///d:/rc/phases/phase-2-voice/README.md) | Added browser microphone voice control |
| **Phase 3** | [phases/phase-3-battery-aux/](file:///d:/rc/phases/phase-3-battery-aux/README.md) | 3S Li-ion battery voltage telemetry & optional aux outputs |
| **Phase 4** | [phases/phase-4-wrist-control/](file:///d:/rc/phases/phase-4-wrist-control/README.md) | ESP-NOW wearable wrist gesture controller (ESP32 + MPU6050) |

## Features

- **Low-latency WebSocket control** (port `81`) with proportional throttle and steering (`-100..100`).
- **Non-blocking motor ramping** and **start-threshold PWM compensation** (`startPwm`) to overcome motor deadzone smoothly.
- **Dual Wi-Fi mode**:
  - **Home Wi-Fi (Station mode)** with mDNS (`http://rccar.local`).
  - **SoftAP fallback** (`ESP32_RC_CAR` at `http://192.168.4.1`) with captive-portal connectivity responses so phones stay connected.
- **300 ms fail-safe**: Automatically stops the car on signal loss or WebSocket disconnect.
- **Responsive Web HUD**: Touch/mouse throttle lever & steering wheel, keyboard controls (`W/A/S/D`, `SPACE` stop, `SHIFT` turbo, `H`/`L`/`C` aux), live ping readout, and a settings drawer.

## Requirements

- **Board**: ESP32 (ESP32 Arduino Core **3.x** — uses `ledcAttach` / `ledcWrite(pin, duty)`).
- **Library**: `WebSockets` by Markus Sattler (`links2004`).

## Connections (Wiring)

### 1. ESP32 ↔ L298N Motor Driver

| L298N Pin | ESP32 GPIO | Function |
| --- | --- | --- |
| `ENA` | `GPIO 32` | Left motor PWM (remove jumper if using PWM) |
| `IN1` | `GPIO 25` | Left motor direction 1 |
| `IN2` | `GPIO 26` | Left motor direction 2 |
| `ENB` | `GPIO 33` | Right motor PWM (remove jumper if using PWM) |
| `IN3` | `GPIO 27` | Right motor direction 1 |
| `IN4` | `GPIO 14` | Right motor direction 2 |
| `GND` | `GND` | **Common ground (required)** |

### 2. Power & Motors

- **Motors**: Connect Left Motor to `OUT1` / `OUT2` and Right Motor to `OUT3` / `OUT4` on the L298N.
- **Battery → L298N**: Connect your motor battery positive (`7V–12V`, e.g., 2S/3S LiPo or 6×AA) to L298N `12V` (`+12V`) and negative to `GND`.
- **ESP32 Power**:
  - **Option A (USB / Power Bank)**: Power ESP32 via USB, and **keep `GND` connected** between ESP32 and L298N.
  - **Option B (L298N 5V Regulator)**: If the L298N `5V_EN` jumper is installed (and battery is `≤ 12V`), you can wire L298N `5V` → ESP32 `VIN`/`5V`. *(If you experience brownout resets—reset reason `15` in Serial Monitor—use a separate 5V supply or add a bulk capacitor across ESP32 `5V`/`GND`.)*

### 3. Optional Auxiliary Outputs

Set `HORN_PIN`, `LIGHT_PIN`, or `CUSTOM_PIN` in [rc.ino](file:///D:/rc/rc/rc.ino) from `-1` to a free GPIO (e.g., `4`, `16`, `17`) and drive an LED/buzzer (use a transistor/MOSFET for high-current loads).

---

## Setup & Flashing Procedure

1. **Install Arduino IDE** (2.x recommended).
2. **Add ESP32 Board Support**:
   - Open **File → Preferences**, add to *Additional Boards Manager URLs*:
     `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
   - Open **Tools → Board → Boards Manager**, search **esp32** by Espressif Systems, and install **version 3.x**.
3. **Install Required Library**:
   - Open **Sketch → Include Library → Manage Libraries…**
   - Search for **`WebSockets`** by **Markus Sattler (`links2004`)** and install it.
4. **Configure [rc.ino](file:///D:/rc/rc/rc.ino)**:
   - Set `USE_HOME_WIFI` (`true` for your 2.4 GHz router, `false` for standalone AP).
   - If `true`, update `HOME_SSID` and `HOME_PASS`.
   - Adjust `INVERT_DIRECTION` (`true`/`false`) if forward/reverse are swapped.
5. **Upload**:
   - Open `rc/rc.ino` in Arduino IDE.
   - Select your ESP32 board (e.g., **ESP32 Dev Module**) and the correct **Port**.
   - Click **Upload**.

---

## Operating Procedure

1. **Power on** the ESP32 and L298N.
2. *(Optional)* Open **Serial Monitor** at `115200` baud to see the assigned IP address and connection diagnostics.
3. **Connect**:
   - **Home Wi-Fi mode**: Connect your phone/PC to the same Wi-Fi network and open `http://rccar.local` (or the IP printed in Serial Monitor).
   - **AP Fallback mode**: Connect to Wi-Fi `ESP32_RC_CAR` (password `12345678`) and open `http://192.168.4.1`.
4. **Drive**:
   - **Touch / Mouse**: Drag the left **Throttle** lever and right **Steering** wheel.
   - **Keyboard**: `W`/`S` (throttle), `A`/`D` (steer), `SPACE` (hard stop), `SHIFT` (turbo), `H`/`L`/`C` (aux).
   - **Settings Drawer (`>` tab)**: Tune `MAX POWER`, `START POWER` (minimum PWM to overcome motor friction), and `STEER RANGE`.

## WebSocket Protocol (Port 81)

- `D,<throttle>,<steer>` — Drive command (`-100..100` each)
- `V<speed>` — Max PWM (`100..255`)
- `S<pwm>` — Start power PWM (`0..220`)
- `A,<H|L|C>,<0|1>` — Aux toggle (Horn / Lights / Custom)
- `H` — Idle heartbeat
- `P` — Ping (car replies `P`)
