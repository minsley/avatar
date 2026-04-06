#include <Arduino.h>
#include <ESP32Servo.h>
#include "config.h"
#include "wifi_udp.h"
#include "ble_cmd.h"

// ── Runtime servo state ─────────────────────────────────────────────────────

static Servo servos[NUM_SERVOS];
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
    servos[idx].writeMicroseconds(us);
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
        servos[i].writeMicroseconds(currentUs[i]);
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
    delay(500);
    Serial.println("\n=== Avatar Hand ===");

    memcpy(cfg, SERVO_DEFAULTS, sizeof(cfg));

    for (uint8_t i = 0; i < NUM_SERVOS; i++) {
        servos[i].attach(cfg[i].pin, 500, 2500);
        currentUs[i] = cfg[i].slackUs;
        targetUs[i] = cfg[i].slackUs;
        servos[i].writeMicroseconds(cfg[i].slackUs);
        Serial.printf("  %s: pin=%d slack=%d min=%d max=%d\n",
                      cfg[i].name, cfg[i].pin, cfg[i].slackUs,
                      cfg[i].minUs, cfg[i].maxUs);
    }

    wifiUdpSetup();
    bleSetup();

    Serial.println("Ready.");
}

// ── Main loop ───────────────────────────────────────────────────────────────

void loop() {
    wifiUdpLoop();
    bleLoop();
    updateSmoothing();
    checkWatchdog();
}
