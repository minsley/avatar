#pragma once
#include <Arduino.h>

// ── Servo hardware ──────────────────────────────────────────────────────────
// JX PDI-6225MG-300: 500-2500µs = 0-300°

struct ServoConfig {
    uint8_t channel;  // PCA9685 channel (0-7) or GPIO pin number
    uint16_t minUs;   // mechanical limit – closed / full CW
    uint16_t maxUs;   // mechanical limit – open / full CCW
    uint16_t slackUs; // resting position (no tendon tension)
    const char* name;
};

// Degree-to-µs conversion for the 300° servos
inline uint16_t deg2us(int deg) {
    return map(deg, 0, 300, 500, 2500);
}

// Index constants for readability
enum ServoIdx : uint8_t {
    THUMB  = 0,
    INDEX  = 1,
    MIDDLE = 2,
    RING   = 3,
    PINKY  = 4,
    WRIST  = 5,
    NUM_SERVOS = 6
};

// Calibration converted to µs via map(val, 0, 300, 500, 2500)
// These are safe starting points — tune on hardware.
#ifdef USE_PCA9685
static const ServoConfig SERVO_DEFAULTS[NUM_SERVOS] = {
    // channel  minUs          maxUs          slackUs        name
    {  0,       deg2us(200),   deg2us(300),   deg2us(40),    "thumb"  },
    {  1,       deg2us(85),    deg2us(300),   deg2us(0),     "index"  },
    {  2,       deg2us(100),   deg2us(300),   deg2us(30),    "middle" },
    {  3,       deg2us(110),   deg2us(300),   deg2us(0),     "ring"   },
    {  4,       deg2us(90),    deg2us(300),   deg2us(0),     "pinky"  },
    {  5,       deg2us(0),     deg2us(300),   deg2us(150),   "wrist"  },
};
#else
static const ServoConfig SERVO_DEFAULTS[NUM_SERVOS] = {
    // channel(GPIO)  minUs          maxUs          slackUs        name
    {  2,             deg2us(200),   deg2us(300),   deg2us(40),    "thumb"  },
    {  3,             deg2us(85),    deg2us(300),   deg2us(0),     "index"  },
    {  4,             deg2us(100),   deg2us(300),   deg2us(30),    "middle" },
    {  5,             deg2us(110),   deg2us(300),   deg2us(0),     "ring"   },
    {  6,             deg2us(90),    deg2us(300),   deg2us(0),     "pinky"  },
    {  7,             deg2us(0),     deg2us(300),   deg2us(150),   "wrist"  },
};
#endif

// ── UDP protocol ────────────────────────────────────────────────────────────

static const uint16_t UDP_PORT       = 8266;
static const uint8_t  UDP_MAGIC      = 0xAA;
static const uint8_t  UDP_PACKET_LEN = 9;

// ── WiFi ────────────────────────────────────────────────────────────────────

#ifdef WIFI_AP_MODE
static const char* AP_SSID     = "AvatarHand";
static const char* AP_PASSWORD = "avatar1234";
static const uint8_t AP_CHANNEL = 1;
#else
static const char* WIFI_SSID     = "YOUR_SSID";
static const char* WIFI_PASSWORD = "YOUR_PASS";
#endif

// ── BLE (ESP32-S3 only) ────────────────────────────────────────────────────

#ifndef USE_PCA9685
static const char* BLE_DEVICE_NAME = "Avatar Hand";
static const char* NUS_SERVICE_UUID = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* NUS_RX_UUID      = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* NUS_TX_UUID      = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";
#endif

// ── mDNS ────────────────────────────────────────────────────────────────────

static const char* MDNS_HOSTNAME = "avatar-hand";

// ── Web server ──────────────────────────────────────────────────────────────

static const uint16_t WEB_PORT = 80;

// ── TFT display ─────────────────────────────────────────────────────────────

#ifdef USE_TFT
static const uint32_t TFT_REFRESH_MS = 333;  // ~3 Hz
#endif

// ── Safety ──────────────────────────────────────────────────────────────────

static const uint32_t WATCHDOG_TIMEOUT_MS   = 2000;
static const uint16_t MAX_US_PER_TICK       = 50;   // max µs change per update
static const uint32_t SMOOTHING_INTERVAL_MS = 16;   // ~60 Hz update rate
