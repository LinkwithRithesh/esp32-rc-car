/*
  ESP32 Wrist Gesture Transmitter  (v2)
  Board : ESP32 DevKit V1 (ESP32 Arduino core 3.x)
  Sensor: MPU6050  VCC->3V3  GND->GND  SDA->GPIO21  SCL->GPIO22

  What's new in v2
   - Proportional control: tilt further = faster / sharper (not just 5 fixed commands)
   - Accelerometer + gyro complementary filter (stable while the arm is moving)
   - Gyro bias calibration + "hold still" check during neutral calibration
   - Arming: output stays STOP after boot/recalibration until the wrist is back at neutral
   - BOOT button (GPIO0): press to recalibrate neutral at any time
   - Sensor failure -> STOP + automatic sensor recovery (never hangs forever)
   - Packet has a checksum; 20 Hz send rate
   - LED (GPIO2): off = disarmed, on = armed, fast blink = sensor error

  Sign convention (unchanged from v1):
    wrist X angle (roll) : negative = FORWARD, positive = BACKWARD
    wrist Y angle (pitch): positive = RIGHT,   negative = LEFT
  If a direction is reversed on your wrist, flip INVERT_THROTTLE / INVERT_STEER.
*/

#include <WiFi.h>
#include <Wire.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <math.h>

// ---------------- LINK CONFIG ----------------
#define ESPNOW_CHANNEL 6                       // must equal AP_CHANNEL on the car
// Car SoftAP MAC. The car prints it at boot ("[ESP-NOW] Car AP MAC: ...").
uint8_t carApMac[] = {0x70, 0x4B, 0xCA, 0x6E, 0xBC, 0x11};
static const uint8_t broadcastMac[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
#define USE_BROADCAST false                    // true = ignore MAC above, send to everyone on the channel
                                               // (no ACK/retry, but nothing to configure)

// ---------------- PINS ----------------
#define SDA_PIN 21
#define SCL_PIN 22
#define BTN_PIN 0                              // BOOT button
#define LED_PIN 2

// FORWARD / BACKWARD calibration
// Positive dX = user's FORWARD gesture
const float FWD_START = 16.0f;
const float FWD_FULL  = 28.0f;

// Negative dX = user's BACKWARD gesture
const float REV_START = 18.0f;
const float REV_FULL  = 38.0f;

// Physical movement limits
// Note: names refer to the transmitter's signed throttle mapping.
const int MAX_FORWARD = 35;
const int MAX_REVERSE = 45;

// LEFT / RIGHT calibration
const float TURN_RIGHT_ENGAGE = 20.0f;
const float TURN_RIGHT_RELEASE = 12.0f;
const float TURN_RIGHT_FULL = 42.0f;

const float TURN_LEFT_ENGAGE = 18.0f;
const float TURN_LEFT_RELEASE = 11.0f;
const float TURN_LEFT_FULL = 38.0f;

const int MAX_STEER = 40;

const bool INVERT_THROTTLE = false;
const bool INVERT_STEER = false;
const bool ALLOW_COMBINED = true;

// ---------------- TIMING ----------------
const unsigned long SEND_INTERVAL_MS = 50;      // 20 Hz
const unsigned long ARM_HOLD_MS      = 600;     // time near neutral needed to arm
const float ARM_WINDOW_DEG           = 10.0f;

// ---------------- MPU6050 ----------------
#define MPU_ADDR 0x68
#define GESTURE_MAGIC 0x52435732UL   // "RCW2"

typedef struct __attribute__((packed)) {
  uint32_t magic;
  uint8_t  sequence;
  int8_t   throttle;   // -100..100, + = forward
  int8_t   steer;      // -100..100, + = right
  uint8_t  flags;      // bit0 = armed
  uint8_t  checksum;   // XOR of all previous bytes
} GesturePacket;

static uint8_t checksumOf(const GesturePacket &p) {
  const uint8_t *b = (const uint8_t *)&p;
  uint8_t c = 0;
  for (size_t i = 0; i < sizeof(p) - 1; i++) c ^= b[i];
  return c;
}

float neutralX = 0, neutralY = 0;
float angX = 0, angY = 0;              // filtered angles (deg)
float gyroBiasX = 0, gyroBiasY = 0;    // deg/s
bool  armed = false;
unsigned long nearNeutralSince = 0;
unsigned long lastMicros = 0, lastSend = 0, lastPrint = 0, lastLed = 0;
uint8_t sequenceNo = 0;
int8_t outThrottle = 0, outSteer = 0;
int readFailures = 0;
uint32_t sendErrors = 0;

// ---------------- MPU helpers ----------------
bool writeMPU(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool initMPU() {
  if (!writeMPU(0x6B, 0x01)) return false;  // wake, PLL clock (gyro X reference)
  delay(50);
  writeMPU(0x1A, 0x03);                     // DLPF ~44 Hz
  writeMPU(0x1B, 0x00);                     // gyro  +-250 dps (131 LSB/dps)
  writeMPU(0x1C, 0x00);                     // accel +-2 g
  return true;
}

// Reads accel angles (deg) and gyro rates (deg/s). Returns false on I2C failure.
bool readMPU(float &accX, float &accY, float &gX, float &gY) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)14, (uint8_t)true) != 14) return false;

  int16_t ax = (Wire.read() << 8) | Wire.read();
  int16_t ay = (Wire.read() << 8) | Wire.read();
  int16_t az = (Wire.read() << 8) | Wire.read();
  Wire.read(); Wire.read();                 // temperature
  int16_t gx = (Wire.read() << 8) | Wire.read();
  int16_t gy = (Wire.read() << 8) | Wire.read();
  Wire.read(); Wire.read();                 // gyro Z unused

  const float x = ax, y = ay, z = az;
  if (x == 0 && y == 0 && z == 0) return false;   // bus glitch / sensor asleep

  accX = atan2f(y, z) * 180.0f / PI;
  accY = atan2f(-x, sqrtf(y * y + z * z)) * 180.0f / PI;
  gX = gx / 131.0f;
  gY = gy / 131.0f;
  return true;
}

// ---------------- ESP-NOW ----------------
void sendPacket(int8_t thr, int8_t str, bool isArmed) {
  GesturePacket p;
  p.magic = GESTURE_MAGIC;
  p.sequence = ++sequenceNo;
  p.throttle = thr;
  p.steer = str;
  p.flags = isArmed ? 1 : 0;
  p.checksum = checksumOf(p);
  const uint8_t *dest = USE_BROADCAST ? broadcastMac : carApMac;
  if (esp_now_send(dest, (uint8_t *)&p, sizeof(p)) != ESP_OK) sendErrors++;
}

bool setupEspNow() {
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.setSleep(false);
  esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);

  if (esp_now_init() != ESP_OK) return false;

  esp_now_peer_info_t peer = {};
  if (USE_BROADCAST) memset(peer.peer_addr, 0xFF, 6);
  else memcpy(peer.peer_addr, carApMac, 6);
  peer.channel = ESPNOW_CHANNEL;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;
  return esp_now_add_peer(&peer) == ESP_OK;
}

// ---------------- Calibration ----------------
// Blocks ~2 s. Returns true on success. Sends STOP first so the car is safe meanwhile.
bool calibrateNeutral() {
  sendPacket(0, 0, false);
  Serial.println("Calibrating: hold wrist level and STILL...");
  digitalWrite(LED_PIN, LOW);
  delay(1000);

  for (int attempt = 0; attempt < 5; attempt++) {
    float sx = 0, sy = 0, sgx = 0, sgy = 0;
    float minX = 999, maxX = -999, minY = 999, maxY = -999;
    int n = 0;

    for (int i = 0; i < 100; i++) {
      float ax, ay, gx, gy;
      if (readMPU(ax, ay, gx, gy)) {
        sx += ax; sy += ay; sgx += gx; sgy += gy; n++;
        minX = min(minX, ax); maxX = max(maxX, ax);
        minY = min(minY, ay); maxY = max(maxY, ay);
      }
      delay(10);
      if (i % 20 == 0) sendPacket(0, 0, false);   // keep the car's watchdog quiet/safe
    }

    if (n < 70) { Serial.println("  too few sensor samples, retrying"); initMPU(); continue; }
    if ((maxX - minX) > 6.0f || (maxY - minY) > 6.0f) {
      Serial.println("  wrist moved during calibration, retrying - hold still");
      continue;
    }

    neutralX = sx / n;  neutralY = sy / n;
    gyroBiasX = sgx / n; gyroBiasY = sgy / n;
    angX = neutralX;    angY = neutralY;
    lastMicros = micros();
    Serial.printf("Neutral: X=%.1f Y=%.1f  gyro bias: %.2f %.2f\n", neutralX, neutralY, gyroBiasX, gyroBiasY);
    return true;
  }
  return false;
}

void doCalibrationUntilOk() {
  armed = false;
  while (!calibrateNeutral()) {
    Serial.println("Calibration failed; trying again (check wiring / hold still).");
    initMPU();
    delay(500);
  }
  nearNeutralSince = 0;
  Serial.println("Disarmed until wrist is held near neutral...");
}

// ---------------- Gesture mapping ----------------
static int ramp(float v, float start, float full, int maxOut) {
  if (v <= start) return 0;
  float t = (v - start) / (full - start);
  if (t > 1.0f) t = 1.0f;
  return (int)(t * maxOut + 0.5f);
}

void mapGesture(float dx, float dy, int8_t &thr, int8_t &str) {
  int t = 0, s = 0;
  static bool turningRight = false;
  static bool turningLeft = false;

  if (-dx > FWD_START)      t =  ramp(-dx, FWD_START, FWD_FULL, MAX_FORWARD);
  else if (dx > REV_START)  t = -ramp( dx, REV_START, REV_FULL, MAX_REVERSE);

  // Hysteresis: engage at the higher threshold and release at the lower one.
  // This prevents steering chatter when the wrist is close to a threshold.
  if (!turningRight && dy >= TURN_RIGHT_ENGAGE) turningRight = true;
  else if (turningRight && dy <= TURN_RIGHT_RELEASE) turningRight = false;

  if (!turningLeft && -dy >= TURN_LEFT_ENGAGE) turningLeft = true;
  else if (turningLeft && -dy <= TURN_LEFT_RELEASE) turningLeft = false;

  // Never allow both steering directions to be active simultaneously.
  if (turningRight && !turningLeft) {
    s = ramp(dy, TURN_RIGHT_RELEASE, TURN_RIGHT_FULL, MAX_STEER);
  } else if (turningLeft && !turningRight) {
    s = -ramp(-dy, TURN_LEFT_RELEASE, TURN_LEFT_FULL, MAX_STEER);
  } else {
    s = 0;
  }

  if (!ALLOW_COMBINED) {
    if (abs(t) >= abs(s)) s = 0; else t = 0;
  }
  if (INVERT_THROTTLE) t = -t;
  if (INVERT_STEER)    s = -s;
  thr = (int8_t)constrain(t, -100, 100);
  str = (int8_t)constrain(s, -100, 100);
}

// ---------------- Arduino ----------------
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);
  Wire.setTimeOut(20);                        // never let a stuck bus freeze the loop

  while (!setupEspNow()) {
    Serial.println("ESP-NOW setup failed, retrying...");
    delay(1000);
  }
  Serial.printf("ESP-NOW ready on channel %d, target %s\n", ESPNOW_CHANNEL,
                USE_BROADCAST ? "BROADCAST" : "car MAC");

  while (!initMPU()) {
    Serial.println("MPU6050 not responding. Check I2C wiring (SDA21/SCL22, 3V3, GND)...");
    sendPacket(0, 0, false);
    delay(1000);
  }
  Serial.println("MPU6050 detected.");
  doCalibrationUntilOk();
}

void loop() {
  const unsigned long nowMs = millis();

  // ----- recalibrate on BOOT button -----
  if (digitalRead(BTN_PIN) == LOW) {
    delay(30);
    if (digitalRead(BTN_PIN) == LOW) {
      while (digitalRead(BTN_PIN) == LOW) delay(10);
      Serial.println("Recalibrating...");
      doCalibrationUntilOk();
    }
  }

  // ----- read sensor + complementary filter -----
  float accX, accY, gX, gY;
  if (readMPU(accX, accY, gX, gY)) {
    readFailures = 0;
    const unsigned long nowUs = micros();
    float dt = (nowUs - lastMicros) / 1e6f;
    lastMicros = nowUs;
    if (dt <= 0 || dt > 0.1f) dt = 0.01f;

    const float alpha = 0.96f;   // trust gyro short-term, accel long-term
    angX = alpha * (angX + (gX - gyroBiasX) * dt) + (1.0f - alpha) * accX;
    angY = alpha * (angY + (gY - gyroBiasY) * dt) + (1.0f - alpha) * accY;

    const float dx = angX - neutralX;
    const float dy = angY - neutralY;

    // ----- arming: must rest near neutral before output is enabled -----
    const bool nearNeutral = fabsf(dx) < ARM_WINDOW_DEG && fabsf(dy) < ARM_WINDOW_DEG;
    if (!armed) {
      if (nearNeutral) {
        if (nearNeutralSince == 0) nearNeutralSince = nowMs;
        if (nowMs - nearNeutralSince >= ARM_HOLD_MS) {
          armed = true;
          Serial.println("ARMED - gesture control active.");
        }
      } else {
        nearNeutralSince = 0;
      }
    }

    if (armed) mapGesture(dx, dy, outThrottle, outSteer);
    else { outThrottle = 0; outSteer = 0; }
  } else {
    // Sensor failure: STOP, disarm, and try to recover the sensor.
    outThrottle = 0; outSteer = 0;
    if (armed) { armed = false; nearNeutralSince = 0; Serial.println("Sensor read failed -> DISARMED"); }
    if (++readFailures % 20 == 0) {
      Wire.end(); Wire.begin(SDA_PIN, SCL_PIN); Wire.setClock(400000); Wire.setTimeOut(20);
      initMPU();
      lastMicros = micros();
    }
  }

  // ----- send -----
  if (nowMs - lastSend >= SEND_INTERVAL_MS) {
    lastSend = nowMs;
    sendPacket(outThrottle, outSteer, armed);
  }

  // ----- status LED -----
  if (readFailures > 5) {
    if (nowMs - lastLed >= 100) { lastLed = nowMs; digitalWrite(LED_PIN, !digitalRead(LED_PIN)); }
  } else {
    digitalWrite(LED_PIN, armed ? HIGH : LOW);
  }

  // ----- serial status -----
  if (nowMs - lastPrint >= 500) {
    lastPrint = nowMs;
    Serial.printf("dX=%6.1f dY=%6.1f | thr=%4d steer=%4d | %s | sendErr=%lu\n",
                  angX - neutralX, angY - neutralY, outThrottle, outSteer,
                  armed ? "ARMED" : "disarmed", (unsigned long)sendErrors);
  }

  delay(5);
}
