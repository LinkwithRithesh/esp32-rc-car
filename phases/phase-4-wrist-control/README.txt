ESP32 RC CAR + WRIST GESTURE CONTROLLER — VERSION 3

WHAT CHANGED IN V3
- Uses the actual left/right wrist readings supplied for calibration.
- Independent left and right steering curves:
    Right: engage 14 deg, release 10 deg, full 32 deg.
    Left:  engage 12 deg, release 8 deg, full 27 deg.
- Adds hysteresis to reduce chatter around steering thresholds.
- Limits initial steering command to 55% for controlled testing.
- Keeps the existing RCW2 ESP-NOW packet structure. The v3 wrist transmitter
  is compatible with the v2 car receiver in this package.

IMPORTANT UPLOAD NOTE
If your existing v2 car receiver is already working, you only need to upload
Wrist_Transmitter/Wrist_Transmitter.ino to the wrist ESP32 for this steering
update. Keep the existing Car_Receiver firmware, config.h and webpage.h.
The complete car folder is included here for backup/recovery.

ARDUINO IDE
1. Open Wrist_Transmitter/Wrist_Transmitter.ino and upload to the wrist ESP32.
2. Select ESP32 Dev Module and the correct COM port.
3. Keep the MPU6050 connected: VCC 3.3V, GND GND, SDA GPIO21, SCL GPIO22.
4. Open Serial Monitor at 115200 baud.
5. Keep the wrist still and neutral during startup calibration.
6. Test the readings with the car's motor power disconnected first.

STEERING TUNING
If left is still too weak/strong, adjust TURN_LEFT_FULL or MAX_STEER.
If right is still too weak/strong, adjust TURN_RIGHT_FULL or MAX_STEER.
Lower ENGAGE values make steering start with a smaller wrist tilt.
RELEASE must remain lower than ENGAGE to preserve hysteresis.

SAFETY
- First test with the drive wheels clear of the floor and under supervision.
- Then use a clear, flat test area at low speed.
- Keep the emergency stop/dashboard accessible.
- Ultrasonic forward protection remains in the car receiver code.
- The package config uses AP mode. Home Wi-Fi credentials have been replaced
  with placeholders; do not upload real passwords to a public repository.

The firmware has not been compiled against your local Arduino ESP32 Core
installation in this environment. If Arduino IDE reports an error, share the
first complete error and surrounding lines.
