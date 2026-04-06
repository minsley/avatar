#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>
#include "config.h"

// Defined in main.cpp
extern uint16_t getServoUs(uint8_t idx);
extern bool isWatchdogTripped();
extern uint32_t getUptime();
extern ServoConfig cfg[NUM_SERVOS];

// Defined in wifi_udp.h
extern bool isWifiConnected();
extern String getLocalIP();
extern uint16_t getUdpHz();
extern uint8_t getConnectedClients();

// Board variant defines TFT_CS, TFT_DC, TFT_RST, TFT_BACKLITE, TFT_I2C_POWER

static Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
static uint32_t lastTftMs = 0;

// Cached previous values for partial redraw
static uint16_t prevUs[NUM_SERVOS];
static uint16_t prevUdpHz = 0xFFFF;
static uint8_t  prevClients = 0xFF;
static bool     prevWd = false;

// ── Layout constants ────────────────────────────────────────────────────────

static const uint16_t CLR_BG     = 0x0000;  // black
static const uint16_t CLR_HEADER = 0x07FF;  // cyan
static const uint16_t CLR_LABEL  = 0xC618;  // light grey
static const uint16_t CLR_VALUE  = 0x8410;  // medium grey
static const uint16_t CLR_BAR    = 0x07FF;  // cyan
static const uint16_t CLR_BARBG  = 0x2104;  // dark grey
static const uint16_t CLR_OK     = 0x07E0;  // green
static const uint16_t CLR_WARN   = 0xF800;  // red

static const int16_t HDR_Y      = 2;
static const int16_t NET_Y      = 14;
static const int16_t SERVO_Y0   = 30;
static const int16_t SERVO_H    = 17;
static const int16_t BAR_X      = 42;
static const int16_t BAR_W      = 100;
static const int16_t BAR_H      = 5;
static const int16_t VAL_X      = 148;

static const char* SERVO_LABELS[] = {"THM", "IDX", "MID", "RNG", "PNK", "WRS"};

// ── Helpers ─────────────────────────────────────────────────────────────────

static int servoPct(uint8_t idx) {
    uint16_t us = getServoUs(idx);
    uint16_t lo = min(cfg[idx].minUs, cfg[idx].maxUs);
    uint16_t hi = max(cfg[idx].minUs, cfg[idx].maxUs);
    if (hi == lo) return 0;
    return constrain((int)((us - lo) * 100L / (hi - lo)), 0, 100);
}

static void drawServoBar(uint8_t idx) {
    int16_t y = SERVO_Y0 + idx * SERVO_H;
    uint16_t us = getServoUs(idx);
    int pct = servoPct(idx);
    int filledW = (int)((long)pct * BAR_W / 100);

    // Bar
    tft.fillRect(BAR_X, y, filledW, BAR_H, CLR_BAR);
    tft.fillRect(BAR_X + filledW, y, BAR_W - filledW, BAR_H, CLR_BARBG);

    // Value text
    tft.fillRect(VAL_X, y - 1, 92, 10, CLR_BG);
    tft.setCursor(VAL_X, y);
    tft.setTextColor(CLR_VALUE);
    tft.printf("%4dus %3d%%", us, pct);
}

// ── Setup ───────────────────────────────────────────────────────────────────

void tftSetup() {
    // TFT_I2C_POWER already enabled by servoHwInit() — just turn on backlight
    pinMode(TFT_BACKLITE, OUTPUT);
    digitalWrite(TFT_BACKLITE, HIGH);

    tft.init(135, 240);
    tft.setRotation(1);  // landscape, USB on left
    tft.fillScreen(CLR_BG);
    tft.setTextSize(1);
    tft.setTextWrap(false);

    // Static labels
    tft.setTextColor(CLR_HEADER);
    tft.setCursor(0, HDR_Y);
    tft.print("AvatarHand");

    for (uint8_t i = 0; i < NUM_SERVOS; i++) {
        int16_t y = SERVO_Y0 + i * SERVO_H;
        tft.setTextColor(CLR_LABEL);
        tft.setCursor(0, y);
        tft.print(SERVO_LABELS[i]);
        prevUs[i] = 0xFFFF;  // force first draw
    }

    Serial.println("[tft] Display initialized");
}

// ── Loop (partial redraw) ───────────────────────────────────────────────────

void tftLoop() {
    uint32_t now = millis();
    if (now - lastTftMs < TFT_REFRESH_MS) return;
    lastTftMs = now;

    // Header right side: clients + UDP Hz
    uint8_t clients = getConnectedClients();
    uint16_t hz = getUdpHz();
    bool wd = isWatchdogTripped();

    if (clients != prevClients || hz != prevUdpHz) {
        tft.fillRect(72, HDR_Y, 168, 10, CLR_BG);
        tft.setCursor(72, HDR_Y);
        tft.setTextColor(CLR_HEADER);
        tft.printf("AP:%d  UDP:%dHz", clients, hz);
        prevClients = clients;
        prevUdpHz = hz;
    }

    // Network line
    if (wd != prevWd || clients != prevClients) {
        tft.fillRect(0, NET_Y, 240, 10, CLR_BG);
        tft.setCursor(0, NET_Y);
        tft.setTextColor(CLR_LABEL);
        tft.printf("IP: %s", getLocalIP().c_str());
        tft.setCursor(180, NET_Y);
        tft.setTextColor(wd ? CLR_WARN : CLR_OK);
        tft.printf("WD:%s", wd ? "TRIP" : "OK");
        prevWd = wd;
    }

    // Servo bars — only redraw changed
    for (uint8_t i = 0; i < NUM_SERVOS; i++) {
        uint16_t us = getServoUs(i);
        if (us != prevUs[i]) {
            drawServoBar(i);
            prevUs[i] = us;
        }
    }
}
