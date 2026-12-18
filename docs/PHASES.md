# ESP32 RC Car — Phase-Wise Development & Rollback Guide

This document tracks each development phase of the ESP32 RC Car project so we can build incrementally, test safely, and **roll back to any previous working stage** at any time.

---

## Folder Structure (Self-Contained Phases)

Each phase lives in its own folder under `phases/` with its own Arduino sketch (`.ino`), web UI (`webpage.h`), and configuration (`config.h`):

```text
phases/
├── phase-1-core-rc/
│   ├── phase-1-core-rc.ino
│   ├── config.h
│   ├── webpage.h
│   └── README.md
├── phase-2-voice/
│   ├── phase-2-voice.ino
│   ├── config.h
│   ├── webpage.h
│   └── README.md
├── phase-3-battery-aux/
│   ├── phase-3-battery-aux.ino
│   ├── config.h
│   ├── webpage.h
│   └── README.md
└── phase-4-wrist-control/
    ├── Car_Receiver/
    │   ├── Car_Receiver.ino
    │   ├── config.h
    │   └── webpage.h
    ├── Wrist_Transmitter/
    │   └── Wrist_Transmitter.ino
    ├── README.txt
    └── README.md
```

You can open any phase's `.ino` file directly in Arduino IDE and flash it without affecting the other phases.

## How to Go Back to a Previous Stage

Each completed phase is marked with a **Git tag** (and/or branch). To return to any stage:

```bash
# 1. See all saved phase tags
git tag -l

# 2. Switch to a specific phase (read-only / testing)
git checkout phase-1-core-rc

# 3. Or create a new branch from a previous phase to work from there
git checkout -b fix-from-phase-1 phase-1-core-rc

# 4. Return to the latest main branch
git checkout main
```

> **Rule:** Always commit and tag a phase (`git tag phase-X-name`) only after it is tested and working on hardware.

---

## Phase Overview

| Phase | Name | Status | Git Tag | Summary |
| --- | --- | --- | --- | --- |
| **Phase 1** | Core RC Car | Done | `phase-1-core-rc` | L298N motor control, dual Wi-Fi (STA + SoftAP), 300 ms fail-safe, WebSocket cockpit UI |
| **Phase 2** | Voice Control | Done | `phase-2-voice` | Browser Web Speech API voice commands mapped to WebSocket `D,...` / `A,...` |
| **Phase 3** | Battery & Extra Features | Done | `phase-3-battery-aux` | Voltage divider ADC reading, live HUD battery gauge, low-battery alert, Horn/Lights |
| **Phase 4** | Wrist Control (ESP-NOW) | Done | `phase-4-wrist-control` | Wearable ESP32 + MPU6050 wrist gesture transmitter over ESP-NOW |

---

## Phase 1: Core RC Car (Baseline)

- **Firmware:** [phase-1-core-rc.ino](file:///D:/rc/phases/phase-1-core-rc/phase-1-core-rc.ino)
- **Hardware:** ESP32 + L298N Motor Driver + 2× DC Motors + 7V–12V Battery
- **Features:**
  - Dual Wi-Fi: Home Station (`rccar.local`) + SoftAP (`ESP32_RC_CAR` at `192.168.4.1`)
  - WebSocket server on port `81` (`D,<throttle>,<steer>`, `V<speed>`, `S<pwm>`, `A,<H|L|C>,<0|1>`, `H`, `P`)
  - Non-blocking motor ramping & `startPwm` deadzone compensation
  - 300 ms fail-safe auto-stop
- **Verification:** Car drives smoothly via touch/mouse/keyboard and stops within 300 ms if the browser tab is closed.

---

## Phase 2: Voice Control

- **Goal:** Control the car hands-free using spoken commands from the Web Cockpit.
- **Hardware Changes:** None (uses phone/laptop microphone via browser).
- **Software Changes:**
  - Add a **Voice Mode** toggle button in the cockpit HUD.
  - Use the browser **Web Speech API** (`SpeechRecognition`) to listen for commands:
    - `"forward"`, `"back"`, `"left"`, `"right"`, `"stop"`, `"turbo"`
    - `"lights on"`, `"lights off"`, `"horn"`
  - Map recognized phrases to existing WebSocket messages (`D,<throttle>,<steer>`, `A,...`).
- **Safety:** Any unrecognized phrase or `"stop"` immediately sends `D,0,0`.
- **Verification:** Speaking `"forward"` moves the car; speaking `"stop"` halts it immediately.

---

## Phase 3: Battery Monitoring & Additional Features

- **Goal:** Monitor battery health in real time and wire up auxiliary outputs.
- **Hardware Changes:**
  - **Battery Monitor:** 2-resistor voltage divider from Battery `+` to an ESP32 ADC pin (e.g., `GPIO 34`), scaled to `< 3.3V`.
  - **Aux Outputs:** Connect LEDs / buzzer (via transistor/MOSFET) to `HORN_PIN`, `LIGHT_PIN`, `CUSTOM_PIN`.
- **Protocol Additions:**
  - ESP32 → Browser: `B,<voltage>,<percent>` (sent every 1–2 seconds).
- **Software Changes:**
  - Display live battery voltage & percentage in the cockpit HUD.
  - Low-battery warning + optional eco speed limit.
- **Verification:** HUD battery reading matches a multimeter within ±0.2V; horn and lights toggle from HUD.

---

## Phase 4: Gesture Control

- **Goal:** Drive the car using hand gestures or hand tilt.
- **Hardware Options:**
  - **Option A (Camera):** Phone/laptop webcam + **MediaPipe Hands** in the browser cockpit.
  - **Option B (Wearable):** ESP32 + MPU6050 IMU glove streaming tilt over WebSocket.
- **Software Changes:**
  - Map hand position/tilt to proportional `D,<throttle>,<steer>`.
  - Open palm / lost tracking immediately sends `D,0,0`.
- **Verification:** Tilting/moving hand steers and throttles smoothly; removing hand stops the car.
