#pragma once
#include <Arduino.h>

// ── Servo hardware ──────────────────────────────────────────────────────────
// JX PDI-6225MG-300: 500-2500µs = 0-300°

struct ServoConfig {
    uint8_t pin;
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

// Calibration from the Mega sketch, converted to µs via map(val, 0, 300, 500, 2500)
// These are safe starting points — tune on hardware.
static const ServoConfig SERVO_DEFAULTS[NUM_SERVOS] = {
    // pin  minUs   maxUs   slackUs  name
    {  2,   deg2us(200), deg2us(300), deg2us(40),  "thumb"  },  // D1 / GPIO 2
    {  3,   deg2us(85),  deg2us(300), deg2us(0),   "index"  },  // D2 / GPIO 3
    {  4,   deg2us(100), deg2us(300), deg2us(30),  "middle" },  // D3 / GPIO 4
    {  5,   deg2us(110), deg2us(300), deg2us(0),   "ring"   },  // D4 / GPIO 5
    {  6,   deg2us(90),  deg2us(300), deg2us(0),   "pinky"  },  // D5 / GPIO 6
    {  7,   deg2us(0),   deg2us(300), deg2us(150), "wrist"  },  // D8 / GPIO 7
};

// ── UDP protocol ────────────────────────────────────────────────────────────

static const uint16_t UDP_PORT       = 8266;
static const uint8_t  UDP_MAGIC      = 0xAA;
static const uint8_t  UDP_PACKET_LEN = 9;

// ── WiFi (dev defaults — override via BLE provisioning) ─────────────────────

static const char* WIFI_SSID     = "YOUR_SSID";
static const char* WIFI_PASSWORD = "YOUR_PASS";

// ── BLE ─────────────────────────────────────────────────────────────────────

static const char* BLE_DEVICE_NAME = "Avatar Hand";

// NUS UUIDs
static const char* NUS_SERVICE_UUID = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* NUS_RX_UUID      = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* NUS_TX_UUID      = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";

// ── mDNS ────────────────────────────────────────────────────────────────────

static const char* MDNS_HOSTNAME = "avatar-hand";

// ── Safety ──────────────────────────────────────────────────────────────────

static const uint32_t WATCHDOG_TIMEOUT_MS   = 2000;
static const uint16_t MAX_US_PER_TICK       = 50;   // max µs change per update
static const uint32_t SMOOTHING_INTERVAL_MS = 16;   // ~60 Hz update rate
