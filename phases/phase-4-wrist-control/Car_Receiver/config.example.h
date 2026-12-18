#pragma once
#include <WiFi.h>

// ---------------- CONFIG ----------------
const char* ssid     = "ESP32_RC_CAR";
const char* password = "CHANGE_ME_AP_PASSWORD";

// L298N pins
#define ENA 32
#define ENB 33
#define IN1 25
#define IN2 26
#define IN3 27
#define IN4 14

// Optional aux outputs (-1 = unused)
#define HORN_PIN   -1
#define LIGHT_PIN  -1
#define CUSTOM_PIN -1

// Flip if the car drives backwards when you push "up"
const bool INVERT_DIRECTION = true;

// Lower TX power draws less current = fewer brownout resets on weak supplies.
// Options: WIFI_POWER_19_5dBm (max range) ... WIFI_POWER_15dBm ... WIFI_POWER_11dBm
const wifi_power_t AP_TX_POWER = WIFI_POWER_15dBm;
// ---- Home Wi-Fi mode: car and phone/laptop all join your home router ----
const bool USE_HOME_WIFI = false;               // false = old behaviour (car makes its own Wi-Fi)
const char* HOME_SSID = "YOUR_2_4_GHZ_WIFI_NAME"; // <-- put your router's Wi-Fi name (2.4 GHz only!)
const char* HOME_PASS = "YOUR_WIFI_PASSWORD";
const char* HOSTNAME  = "rc";               // then open http://rccar.local (or the IP in Serial Monitor)
bool stationMode = false;

const int AP_CHANNEL = 6;     // try 1, 6 or 11: pick the least crowded one around you

const int PWM_FREQ = 20000;
const int PWM_BITS = 8;

const int MIN_SPEED = 100;    // lowest allowed max-speed setting
const int MAX_SPEED = 255;
int startPwm = 141;           // PWM at which YOUR motors actually start turning (adjustable from the app)
int motorSpeed = 180;

// Fail-safe
const unsigned long COMMAND_TIMEOUT_MS = 300;
unsigned long lastCommandTime = 0;

// Non-blocking acceleration ramp (PWM units per 10 ms tick)
const int RAMP_STEP = 30;
const unsigned long RAMP_INTERVAL_MS = 10;
unsigned long lastRamp = 0;
int tgtL = 0, tgtR = 0;   // target signed PWM
int curL = 0, curR = 0;   // current signed PWM

// ---------------- BATTERY MONITOR (3S Li-ion, 12.6 V full) ----------------
#define BATT_PIN 34                       // ADC1, input only. ADC2 pins do not work with Wi-Fi.
const float BATT_R_TOP    = 100000.0f;    // battery + to GPIO34
const float BATT_R_BOTTOM = 22000.0f;     // GPIO34 to GND
const float BATT_CAL      = 1.0215f;       // multimeter volts / dashboard volts
const float BATT_VALID_MIN = 7.5f;        // readings outside this range are reported invalid
const float BATT_VALID_MAX = 13.2f;
const unsigned long BATT_SAMPLE_MS = 10;  // one ADC sample per interval
const int   BATT_SAMPLES = 50;            // 50 x 10 ms = 0.5 s average
const unsigned long BATT_TELEMETRY_MS = 1000;
