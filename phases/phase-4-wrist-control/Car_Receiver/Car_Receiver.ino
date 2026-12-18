/*
  ESP32 RC Car - Real-time WebSocket version v2 (analog + non-blocking + wrist v2)

  Requires:
    - ESP32 Arduino core 3.x (ledcAttach / ledcWrite(pin, duty))
    - Library: "WebSockets" by Markus Sattler (links2004)

  Network behaviour is configured in config.h:
    - Home Wi-Fi first if USE_HOME_WIFI=true
    - Otherwise/fallback: ESP32_RC_CAR at http://192.168.4.1

  HC-SR04:
    TRIG GPIO18; ECHO GPIO19 through 1k/2k voltage divider.
    Forward blocked at <=20 cm; re-enabled at >=25 cm.
    Invalid/stale sensor readings block forward movement.

  Protocol (browser -> car):
    D,<throttle>,<steer>   -100..100 each (analog, proportional)
    V<speed>               100..255 max PWM
    S<pwm>                 0..220 start power (PWM where motors begin to turn)
    A,<H|L|C>,<0|1>        aux: horn / lights / custom
    H                      heartbeat while idle
    P                      ping (car replies "P")

  Protocol (car -> browser):
    S,<cm>,<valid>,<latched>   ultrasonic
    B,<volts>,<valid>          battery pack voltage, once a second
    W,<linked>,<thr>,<steer>   wrist link status (only in wrist mode)
*/

#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <esp_system.h>
#include <ESPmDNS.h>
#include <esp_now.h>
#include <esp_wifi.h>

#include "config.h"
#include "webpage.h"
WebServer server(80);
WebSocketsServer ws(81);

// ---------------- HC-SR04 OBSTACLE SENSOR ----------------
// TRIG -> GPIO18; ECHO -> GPIO19 through a 1k/2k voltage divider.
// Sensor VCC -> regulated 5V; sensor GND -> common GND.
#define TRIG_PIN 18
#define ECHO_PIN 19

const float BRAKE_DISTANCE_CM = 20.0f;
const float RELEASE_DISTANCE_CM = 25.0f;
const unsigned long SENSOR_INTERVAL_MS = 60;
const unsigned long SENSOR_STALE_MS = 250;
const unsigned long SENSOR_TELEMETRY_MS = 150;

volatile unsigned long echoRiseUs = 0;
volatile unsigned long echoPulseUs = 0;
volatile bool echoComplete = false;

float distanceCm = -1.0f;
bool sensorValid = false;
bool obstacleLatched = false;
unsigned long lastEchoMs = 0;
unsigned long lastTriggerMs = 0;
unsigned long lastTelemetryMs = 0;

void IRAM_ATTR echoISR() {
  if (digitalRead(ECHO_PIN) == HIGH) {
    echoRiseUs = micros();
  } else if (echoRiseUs != 0) {
    echoPulseUs = micros() - echoRiseUs;
    echoRiseUs = 0;
    echoComplete = true;
  }
}

void updateUltrasonicSensor() {
  const unsigned long now = millis();

  // Trigger a short measurement pulse without waiting for the echo.
  if (now - lastTriggerMs >= SENSOR_INTERVAL_MS) {
    lastTriggerMs = now;
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
  }

  bool gotEcho = false;
  unsigned long pulse = 0;

  noInterrupts();
  if (echoComplete) {
    pulse = echoPulseUs;
    echoComplete = false;
    gotEcho = true;
  }
  interrupts();

  if (gotEcho && pulse > 0) {
    const float cm = (pulse * 0.0343f) / 2.0f;
    if (cm >= 2.0f && cm <= 400.0f) {
      distanceCm = cm;
      sensorValid = true;
      lastEchoMs = now;

      if (!obstacleLatched && cm <= BRAKE_DISTANCE_CM) {
        obstacleLatched = true;
      } else if (obstacleLatched && cm >= RELEASE_DISTANCE_CM) {
        obstacleLatched = false;
      }
    }
  }

  // Missing or old echoes are treated as unsafe for forward travel.
  if (!sensorValid || now - lastEchoMs > SENSOR_STALE_MS) {
    sensorValid = false;
    distanceCm = -1.0f;
  }
}

void broadcastSensorStatus() {
  const unsigned long now = millis();
  if (now - lastTelemetryMs < SENSOR_TELEMETRY_MS) return;
  lastTelemetryMs = now;

  char message[48];
  if (sensorValid) {
    snprintf(message, sizeof(message), "S,%.1f,1,%d",
             distanceCm, obstacleLatched ? 1 : 0);
  } else {
    snprintf(message, sizeof(message), "S,-1,0,1");
  }
  ws.broadcastTXT(message);
}

// ---------------- BATTERY MONITOR ----------------
// Informational only: nothing here touches the motors.
float batteryVolts = 0.0f;
bool batteryValid = false;

void updateBattery() {
  static unsigned long lastSample = 0, lastSend = 0, lastPrint = 0;
  static uint32_t sumMv = 0;
  static int count = 0;
  const unsigned long now = millis();

  if (now - lastSample >= BATT_SAMPLE_MS) {
    lastSample = now;
    sumMv += analogReadMilliVolts(BATT_PIN);  // uses the chip's factory calibration
    if (++count >= BATT_SAMPLES) {
      const float pinVolts = (sumMv / (float)count) / 1000.0f;
      const float v = pinVolts * (BATT_R_TOP + BATT_R_BOTTOM) / BATT_R_BOTTOM * BATT_CAL;
      sumMv = 0;
      count = 0;
      if (v >= BATT_VALID_MIN && v <= BATT_VALID_MAX) {
        batteryVolts = batteryValid ? batteryVolts * 0.7f + v * 0.3f : v;  // smooth motor sag
        batteryValid = true;
      } else {
        batteryValid = false;
      }
      if (now - lastPrint >= 5000) {
        lastPrint = now;
        if (batteryValid) Serial.printf("[BATT] pin %.3f V -> pack %.2f V\n", pinVolts, batteryVolts);
        else Serial.printf("[BATT] INVALID: pin %.3f V -> %.2f V (check divider)\n", pinVolts, v);
      }
    }
  }

  if (now - lastSend >= BATT_TELEMETRY_MS) {
    lastSend = now;
    char message[24];
    if (batteryValid) snprintf(message, sizeof(message), "B,%.2f,1", batteryVolts);
    else snprintf(message, sizeof(message), "B,-1,0");
    ws.broadcastTXT(message);
  }
}


// ---------------- MOTOR CONTROL ----------------

inline void setLeft(int speed) {
  if (speed > 0) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
  } else if (speed < 0) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
  } else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
  }
  ledcWrite(ENA, abs(speed));
}

inline void setRight(int speed) {
  if (speed > 0) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  } else if (speed < 0) {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
  } else {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
  }
  ledcWrite(ENB, abs(speed));
}

bool movingForward = false;  // true while the last command asked for forward travel

// Hard stop: no ramp, instant
void stopCar() {
  movingForward = false;
  tgtL = tgtR = curL = curR = 0;
  setLeft(0);
  setRight(0);
}

// map -100..100 -> signed PWM with start-threshold compensation
int toPwm(int v) {
  if (v == 0) return 0;
  int base = min(startPwm, motorSpeed);
  int mag = base + (motorSpeed - base) * abs(v) / 100;
  mag = constrain(mag, 0, 255);
  return v > 0 ? mag : -mag;
}

// throttle: -100..100 (+ = forward), steer: -100..100 (+ = right)
void drive(int throttle, int steer) {
  // Safety gate uses the browser's logical forward command before direction inversion.
  // Invalid/stale sensor data and a latched obstacle both block forward travel.
  if (throttle > 0 && (!sensorValid || obstacleLatched)) {
    stopCar();
    return;
  }

  movingForward = throttle > 0;

  if (INVERT_DIRECTION) throttle = -throttle;
  if (throttle == 0 && steer == 0) {
    stopCar();
    return;
  }

  // Arcade mix: handles pivot (throttle 0) and curves smoothly
  int l = throttle + steer;
  int r = throttle - steer;
  int m = max(abs(l), abs(r));
  if (m > 100) {
    l = l * 100 / m;
    r = r * 100 / m;
  }

  tgtL = toPwm(l);
  tgtR = toPwm(r);
}

// Called from loop(): moves current PWM toward target without blocking
void rampMotors() {
  unsigned long now = millis();
  if (now - lastRamp < RAMP_INTERVAL_MS) return;
  lastRamp = now;

  if (curL == tgtL && curR == tgtR) return;

  if (curL < tgtL) curL = min(curL + RAMP_STEP, tgtL);
  else if (curL > tgtL) curL = max(curL - RAMP_STEP, tgtL);
  if (curR < tgtR) curR = min(curR + RAMP_STEP, tgtR);
  else if (curR > tgtR) curR = max(curR - RAMP_STEP, tgtR);

  setLeft(curL);
  setRight(curR);
}

// ---------------- AUX ----------------

void setAux(char which, bool on) {
  int pin = -1;
  if (which == 'H') pin = HORN_PIN;
  else if (which == 'L') pin = LIGHT_PIN;
  else if (which == 'C') pin = CUSTOM_PIN;
  if (pin >= 0) digitalWrite(pin, on ? HIGH : LOW);
}

// ---------------- ESP-NOW WRIST CONTROLLER (protocol v2) ----------------

#define GESTURE_MAGIC 0x52435732UL
#define GESTURE_TIMEOUT_MS 250
#define WRIST_TELEMETRY_MS 250

typedef struct __attribute__((packed)) {
  uint32_t magic;
  uint8_t sequence;
  int8_t throttle;
  int8_t steer;
  uint8_t flags;
  uint8_t checksum;
} GesturePacket;

volatile bool gesturePacketPending = false;
volatile int8_t receivedThrottle = 0;
volatile int8_t receivedSteer = 0;
volatile uint8_t receivedFlags = 0;
volatile uint8_t receivedSequence = 0;
volatile unsigned long lastGesturePacketMs = 0;

portMUX_TYPE gestureMux = portMUX_INITIALIZER_UNLOCKED;

enum ControlMode : uint8_t {
  MODE_DASHBOARD = 0,
  MODE_WRIST = 1
};

ControlMode controlMode = MODE_DASHBOARD;

uint8_t lastAppliedSequence = 0;
bool haveAppliedSequence = false;

int wristThrottle = 0;
int wristSteer = 0;

int filteredWristSteer = 0;
unsigned long lastSteerUpdate = 0;

const int STEER_RELEASE_STEP = 5;
const unsigned long STEER_UPDATE_MS = 10;


// ---------------- ESP-NOW RECEIVE CALLBACK ----------------

void onEspNowReceive(
  const esp_now_recv_info_t *info,
  const uint8_t *data,
  int len
) {
  if (len != (int)sizeof(GesturePacket)) return;

  GesturePacket packet;
  memcpy(&packet, data, sizeof(packet));

  if (packet.magic != GESTURE_MAGIC) return;

  uint8_t c = 0;

  for (size_t i = 0; i < sizeof(packet) - 1; i++) {
    c ^= data[i];
  }

  if (c != packet.checksum) return;

  portENTER_CRITICAL(&gestureMux);

  receivedThrottle = constrain((int)packet.throttle, -100, 100);
  receivedSteer = constrain((int)packet.steer, -100, 100);
  receivedFlags = packet.flags;
  receivedSequence = packet.sequence;

  lastGesturePacketMs = millis();
  gesturePacketPending = true;

  portEXIT_CRITICAL(&gestureMux);
}


// ---------------- WRIST CONTROL SERVICE ----------------

void serviceWristControl() {

  if (controlMode != MODE_WRIST) return;

  bool pending = false;

  int t = 0;
  int s = 0;

  uint8_t flags = 0;
  uint8_t sequence = 0;

  unsigned long packetAge;

  portENTER_CRITICAL(&gestureMux);

  if (gesturePacketPending) {
    pending = true;

    t = receivedThrottle;
    s = receivedSteer;
    flags = receivedFlags;
    sequence = receivedSequence;

    gesturePacketPending = false;
  }

  packetAge = millis() - lastGesturePacketMs;

  portEXIT_CRITICAL(&gestureMux);


  // Process a new wrist packet
  if (pending &&
      (!haveAppliedSequence || sequence != lastAppliedSequence)) {

    lastAppliedSequence = sequence;
    haveAppliedSequence = true;

    // Disarmed wrist means STOP
    if (!(flags & 1)) {
      t = 0;
      s = 0;
    }

    wristThrottle = t;
    wristSteer = s;
  }


  // Communication timeout: stop immediately
  if (packetAge > GESTURE_TIMEOUT_MS) {

    wristThrottle = 0;
    wristSteer = 0;
    filteredWristSteer = 0;

    if (curL != 0 || curR != 0 ||
        tgtL != 0 || tgtR != 0) {

      stopCar();
    }

  } else {

    // Steering response and faster neutral release
    unsigned long now = millis();

    if (now - lastSteerUpdate >= STEER_UPDATE_MS) {

      lastSteerUpdate = now;

      if (wristSteer == 0) {

        // Faster release when wrist returns to neutral
        if (filteredWristSteer > 0) {

          filteredWristSteer =
            max(0, filteredWristSteer - 20);

        } else if (filteredWristSteer < 0) {

          filteredWristSteer =
            min(0, filteredWristSteer + 20);
        }

      } else {

        // Gradual steering activation
        if (filteredWristSteer < wristSteer) {

          filteredWristSteer =
            min(filteredWristSteer + STEER_RELEASE_STEP,
                wristSteer);

        } else if (filteredWristSteer > wristSteer) {

          filteredWristSteer =
            max(filteredWristSteer - STEER_RELEASE_STEP,
                wristSteer);
        }
      }

      // Apply steering and throttle
      drive(wristThrottle, filteredWristSteer);
    }
  }


  // Wrist link telemetry — keep this block inside this function
  static unsigned long lastTele = 0;

  if (millis() - lastTele >= WRIST_TELEMETRY_MS) {

    lastTele = millis();

    char message[32];

    snprintf(
      message,
      sizeof(message),
      "W,%d,%d,%d",
      packetAge <= GESTURE_TIMEOUT_MS ? 1 : 0,
      wristThrottle,
      wristSteer
    );

    ws.broadcastTXT(message);
  }
}


// ---------------- END OF WRIST CONTROL SERVICE ----------------

bool startEspNowReceiver() {
  // Current configuration uses the car's AP on channel 6.
  if (esp_now_init() != ESP_OK) {
    Serial.println("[ESP-NOW] Init failed");
    return false;
  }
  esp_now_register_recv_cb(onEspNowReceive);
  Serial.printf("[ESP-NOW] Wrist receiver ready on channel %d\n", AP_CHANNEL);
  Serial.printf("[ESP-NOW] Car AP MAC (put this in the transmitter): %s\n", WiFi.softAPmacAddress().c_str());
  return true;
}

// ---------------- WEBSOCKET ----------------

void handleMessage(uint8_t num, const char* msg) {

  // Only drive commands keep the motors alive
  if (msg[0] == 'D' && controlMode == MODE_DASHBOARD) lastCommandTime = millis();

  switch (msg[0]) {

    case 'D': {
      int t = 0, s = 0;

      if (controlMode == MODE_DASHBOARD &&
          sscanf(msg, "D,%d,%d", &t, &s) == 2) {
        drive(constrain(t, -100, 100),
              constrain(s, -100, 100));
      }

      break;
    }

    case 'M': {
      // M,W selects wrist control; M,D selects dashboard control.
      if (msg[1] == ',' && msg[2] == 'W') {
        stopCar();
        controlMode = MODE_WRIST;
        haveAppliedSequence = false;
        gesturePacketPending = false;
        wristThrottle = wristSteer = 0;
        lastGesturePacketMs = 0;   // treated as "no signal" until a fresh packet arrives
        Serial.println("[CONTROL] Wrist mode selected");
      } else if (msg[1] == ',' && msg[2] == 'D') {
        stopCar();
        controlMode = MODE_DASHBOARD;
        lastCommandTime = millis();
        Serial.println("[CONTROL] Dashboard mode selected");
      }
      break;
    }

    case 'V':
      motorSpeed = constrain(atoi(msg + 1), MIN_SPEED, MAX_SPEED);
      break;

    case 'S':
      startPwm = constrain(atoi(msg + 1), 0, 220);
      break;

    case 'A': {
      char w = 0;
      int on = 0;

      if (sscanf(msg, "A,%c,%d", &w, &on) == 2) {
        setAux(w, on);
      }

      break;
    }

    case 'P': {
      static unsigned long lastPingLog = 0;

      // Reply to browser ping
      ws.sendTXT(num, "P");

      // Log every 5 seconds
      if (millis() - lastPingLog >= 5000) {
        lastPingLog = millis();
        Serial.println("[WS] Ping received and response sent");
      }

      break;
    }

    case 'H':
      // Idle heartbeat; does not refresh the motor command timeout
      break;

    default:
      break;
  }
}

void onWsEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_DISCONNECTED:
      stopCar();
      setAux('H', false);  // never leave the horn stuck on
      break;
    case WStype_CONNECTED:
      stopCar();
      lastCommandTime = millis();
      break;
    case WStype_TEXT:
      {
        // WebSocket payloads are length-delimited; copy before using C string functions.
        char message[64];
        const size_t n = (length < sizeof(message) - 1) ? length : sizeof(message) - 1;
        memcpy(message, payload, n);
        message[n] = '\0';
        handleMessage(num, message);
        break;
      }
    default:
      break;
  }
}


// ---------------- WI-FI (keep-alive) ----------------

void startAP() {
  WiFi.persistent(false);  // don't wear out flash
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);  // no Wi-Fi power save = lowest latency
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  WiFi.softAP(ssid, password, AP_CHANNEL, 0, 4);  // up to 4 clients (stale ones can't block reconnects)
  WiFi.setTxPower(AP_TX_POWER);
}

// Join the home router. Returns true when connected (waits up to 15 s).
bool startStation() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // no power-save = lowest latency
  WiFi.setAutoReconnect(true);
  WiFi.setHostname(HOSTNAME);
  WiFi.begin(HOME_SSID, HOME_PASS);
  unsigned long t = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t < 15000) delay(200);  // setup only
  if (WiFi.status() != WL_CONNECTED) return false;
  WiFi.setTxPower(AP_TX_POWER);
  return true;
}

// Home Wi-Fi first; if the router can't be reached, fall back to the car's own network
void startNetwork() {
  stationMode = USE_HOME_WIFI && startStation();
  if (!stationMode) {
    if (USE_HOME_WIFI) Serial.println("Home Wi-Fi failed -> starting own network ESP32_RC_CAR");
    startAP();
  }
}

// Phones drop a Wi-Fi network that has "no internet". They test it by requesting
// these URLs; answering them as "internet OK" stops the automatic disconnect.
void setupCaptiveReplies() {
  auto ok204 = []() {
    server.send(204, "text/plain", "");
  };
  server.on("/generate_204", ok204);        // Android
  server.on("/gen_204", ok204);             // Android
  server.on("/hotspot-detect.html", []() {  // iOS / macOS
    server.send(200, "text/html", "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>");
  });
  server.on("/library/test/success.html", []() {
    server.send(200, "text/html", "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>");
  });
  server.on("/connecttest.txt", []() {
    server.send(200, "text/plain", "Microsoft Connect Test");
  });  // Windows
  server.on("/ncsi.txt", []() {
    server.send(200, "text/plain", "Microsoft NCSI");
  });
  server.onNotFound([]() {
    server.send(204, "text/plain", "");
  });
}

// ---------------- SETUP ----------------

void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);
  attachInterrupt(digitalPinToInterrupt(ECHO_PIN), echoISR, CHANGE);
  if (HORN_PIN >= 0) pinMode(HORN_PIN, OUTPUT);
  if (LIGHT_PIN >= 0) pinMode(LIGHT_PIN, OUTPUT);
  if (CUSTOM_PIN >= 0) pinMode(CUSTOM_PIN, OUTPUT);

  analogSetPinAttenuation(BATT_PIN, ADC_11db);  // measures up to about 3.1 V at the pin

  ledcAttach(ENA, PWM_FREQ, PWM_BITS);
  ledcAttach(ENB, PWM_FREQ, PWM_BITS);
  stopCar();

  Serial.print("Reset reason: ");
  Serial.println((int)esp_reset_reason());  // 4=panic 5/6=watchdog 15=BROWNOUT (power dip!)

  // Diagnostics: shows in Serial Monitor (115200) WHY a device left
  WiFi.onEvent([](arduino_event_id_t ev, arduino_event_info_t info) {
    if (ev == ARDUINO_EVENT_WIFI_AP_STACONNECTED)
      Serial.printf("[%lus] client JOINED\n", millis() / 1000);
    else if (ev == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED)
      Serial.printf("[%lus] client LEFT, reason=%d\n", millis() / 1000, info.wifi_ap_stadisconnected.reason);
    else if (ev == ARDUINO_EVENT_WIFI_STA_DISCONNECTED)
      Serial.printf("[%lus] lost home Wi-Fi, reason=%d\n", millis() / 1000, info.wifi_sta_disconnected.reason);
    else if (ev == ARDUINO_EVENT_WIFI_STA_GOT_IP)
      Serial.printf("[%lus] home Wi-Fi OK, IP %s\n", millis() / 1000, WiFi.localIP().toString().c_str());
  });
  startNetwork();
  if (!stationMode) startEspNowReceiver();
  else Serial.println("[ESP-NOW] Disabled in station mode; car AP mode is required for channel-6 wrist link");
  if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);
  else Serial.println("mDNS failed");

  Serial.println("\nESP32 RC CAR STARTED");
  Serial.print("Open Browser: http://");
  Serial.println(stationMode ? WiFi.localIP() : WiFi.softAPIP());
  if (stationMode) Serial.printf("   or http://%s.local\n", HOSTNAME);

  server.on("/", []() {
    server.send_P(200, "text/html", webpage);
  });
  setupCaptiveReplies();
  server.begin();

  ws.begin();
  ws.onEvent(onWsEvent);
  ws.enableHeartbeat(5000, 3000, 3);  // tolerant: a busy moment must not drop the link

  lastCommandTime = millis();
}

// ---------------- MAIN LOOP (fully non-blocking) ----------------

unsigned long lastWifiCheck = 0;
unsigned long lastApDiag = 0;

void loop() {
  ws.loop();
  server.handleClient();

  updateUltrasonicSensor();
  broadcastSensorStatus();
  updateBattery();
  serviceWristControl();

  // Brake as soon as the sensor says so, without waiting for the next command
  if (movingForward && (!sensorValid || obstacleLatched)) stopCar();

  rampMotors();

  // Wi-Fi watchdog: if the access point ever goes down, bring it straight back
  if (millis() - lastWifiCheck > 3000) {
    lastWifiCheck = millis();
    if (stationMode) {
      if (WiFi.status() != WL_CONNECTED) {
        stopCar();
        WiFi.reconnect();
      }  // router dropped us: stop + rejoin
    } else if ((WiFi.getMode() & WIFI_AP) == 0 || WiFi.softAPIP() == IPAddress(0, 0, 0, 0)) {
      stopCar();
      startAP();
    }
  }

  // Fail-safe: no message for 300 ms -> stop
  if (controlMode == MODE_DASHBOARD &&
      (curL != 0 || curR != 0 || tgtL != 0 || tgtR != 0) &&
      (millis() - lastCommandTime > COMMAND_TIMEOUT_MS)) {
    stopCar();
  }
// AP connection diagnostics
if (!stationMode && millis() - lastApDiag >= 10000) {
  lastApDiag = millis();

  Serial.printf(
    "[AP] IP: %s | Connected clients: %u\n",
    WiFi.softAPIP().toString().c_str(),
    WiFi.softAPgetStationNum()
  );
}
}