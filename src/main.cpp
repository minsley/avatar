#include <Arduino.h>
#include "config.h"
#include "servo_hw.h"
#include "wifi_udp.h"

#ifndef USE_PCA9685
#include "ble_cmd.h"
#endif

#ifdef USE_TFT
#include "tft_display.h"
#endif

#ifdef WIFI_AP_MODE
#include "web_server.h"
#endif

// ── Runtime servo state ─────────────────────────────────────────────────────

ServoConfig cfg[NUM_SERVOS];
static uint16_t currentUs[NUM_SERVOS];
static uint16_t targetUs[NUM_SERVOS];
static uint32_t lastUdpMs = 0;
static bool watchdogTripped = false;

// ── Servo helpers ───────────────────────────────────────────────────────────

void setServo(uint8_t idx, uint16_t us) {
    if (idx >= NUM_SERVOS) return;
    us = constrain(us, min(cfg[idx].minUs, cfg[idx].maxUs),
                       max(cfg[idx].minUs, cfg[idx].maxUs));
    targetUs[idx] = us;
}

void setServoImmediate(uint8_t idx, uint16_t us) {
    if (idx >= NUM_SERVOS) return;
    us = constrain(us, min(cfg[idx].minUs, cfg[idx].maxUs),
                       max(cfg[idx].minUs, cfg[idx].maxUs));
    targetUs[idx] = us;
    currentUs[idx] = us;
    servoHwWrite(idx, us, cfg);
}

void setFingerPct(uint8_t idx, uint8_t pct) {
    if (idx >= NUM_SERVOS) return;
    pct = constrain(pct, 0, 100);
    uint16_t us = map(pct, 0, 100, cfg[idx].minUs, cfg[idx].maxUs);
    setServo(idx, us);
}

void setFromUint8(uint8_t idx, uint8_t val) {
    if (idx >= NUM_SERVOS) return;
    uint16_t us = map(val, 0, 255, cfg[idx].minUs, cfg[idx].maxUs);
    setServo(idx, us);
}

uint16_t getServoUs(uint8_t idx) {
    if (idx >= NUM_SERVOS) return 0;
    return currentUs[idx];
}

bool isWatchdogTripped() {
    return watchdogTripped;
}

uint32_t getUptime() {
    return millis();
}

// ── Bulk motion helpers ─────────────────────────────────────────────────────

void allToSlack() {
    for (uint8_t i = 0; i < NUM_SERVOS; i++)
        setServoImmediate(i, cfg[i].slackUs);
}

void allToMin() {
    for (uint8_t i = 0; i < NUM_SERVOS; i++)
        setServoImmediate(i, cfg[i].minUs);
}

void allToMax() {
    for (uint8_t i = 0; i < NUM_SERVOS; i++)
        setServoImmediate(i, cfg[i].maxUs);
}

void cycleToMin() {
    for (uint8_t i = 0; i < NUM_SERVOS; i++) {
        setServoImmediate(i, cfg[i].minUs);
        delay(2000);
    }
}

void cycleToMax() {
    for (uint8_t i = 0; i < NUM_SERVOS; i++) {
        setServoImmediate(i, cfg[i].maxUs);
        delay(2000);
    }
}

void cycleToSlack() {
    for (uint8_t i = 0; i < NUM_SERVOS; i++) {
        setServoImmediate(i, cfg[i].slackUs);
        delay(2000);
    }
}

// ── Smoothing update ────────────────────────────────────────────────────────

static uint32_t lastSmoothMs = 0;

void updateSmoothing() {
    uint32_t now = millis();
    if (now - lastSmoothMs < SMOOTHING_INTERVAL_MS) return;
    lastSmoothMs = now;

    for (uint8_t i = 0; i < NUM_SERVOS; i++) {
        if (currentUs[i] == targetUs[i]) continue;

        int16_t diff = (int16_t)targetUs[i] - (int16_t)currentUs[i];
        if (abs(diff) <= MAX_US_PER_TICK) {
            currentUs[i] = targetUs[i];
        } else {
            currentUs[i] += (diff > 0) ? MAX_US_PER_TICK : -MAX_US_PER_TICK;
        }
        servoHwWrite(i, currentUs[i], cfg);
    }
}

// ── Watchdog ────────────────────────────────────────────────────────────────

void feedWatchdog() {
    lastUdpMs = millis();
    watchdogTripped = false;
}

void checkWatchdog() {
    if (watchdogTripped) return;
    if (lastUdpMs == 0) return;
    if (millis() - lastUdpMs > WATCHDOG_TIMEOUT_MS) {
        Serial.println("[watchdog] UDP timeout — servos to slack");
        allToSlack();
        watchdogTripped = true;
    }
}

// ── Setup ───────────────────────────────────────────────────────────────────

void setup() {
    Serial.begin(115200);
    // Wait for USB CDC serial (ESP32-S2 native USB), up to 3s
    uint32_t serialWait = millis();
    while (!Serial && millis() - serialWait < 3000) delay(10);
    delay(200);
    Serial.println("\n=== Avatar Hand ===");

    memcpy(cfg, SERVO_DEFAULTS, sizeof(cfg));

    servoHwInit(cfg, NUM_SERVOS);
    for (uint8_t i = 0; i < NUM_SERVOS; i++) {
        currentUs[i] = cfg[i].slackUs;
        targetUs[i] = cfg[i].slackUs;
        servoHwWrite(i, cfg[i].slackUs, cfg);
        Serial.printf("  %s: ch=%d slack=%d min=%d max=%d\n",
                      cfg[i].name, cfg[i].channel, cfg[i].slackUs,
                      cfg[i].minUs, cfg[i].maxUs);
    }

    wifiUdpSetup();

#ifndef USE_PCA9685
    bleSetup();
#endif

#ifdef WIFI_AP_MODE
    webServerSetup();
#endif

#ifdef USE_TFT
    tftSetup();
#endif

    Serial.println("Ready.");
}

// ── Main loop ───────────────────────────────────────────────────────────────

static uint32_t lastHeartbeat = 0;

void loop() {
    if (millis() - lastHeartbeat >= 5000) {
        lastHeartbeat = millis();
        Serial.printf("[heartbeat] up=%lus udp=%dHz clients=%d\n",
                      millis() / 1000, getUdpHz(), getConnectedClients());
    }

    wifiUdpLoop();

#ifndef USE_PCA9685
    bleLoop();
#endif

#ifdef WIFI_AP_MODE
    webServerLoop();
#endif

#ifdef USE_TFT
    tftLoop();
#endif

    updateSmoothing();
    checkWatchdog();
}
