#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <ESPmDNS.h>
#include "config.h"

// Defined in main.cpp
extern void setFromUint8(uint8_t idx, uint8_t val);
extern void feedWatchdog();

static WiFiUDP udp;
static uint32_t udpPacketCount = 0;
static uint32_t udpHzTimer = 0;
static uint16_t udpHz = 0;

// ── WiFi connect ────────────────────────────────────────────────────────────

static bool wifiConnected = false;

void wifiConnect(const char* ssid, const char* pass) {
    Serial.printf("[wifi] Connecting to %s", ssid);
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, pass);

    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
        delay(250);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        wifiConnected = true;
        Serial.printf("[wifi] Connected — IP: %s\n", WiFi.localIP().toString().c_str());

        if (MDNS.begin(MDNS_HOSTNAME)) {
            MDNS.addService("_avatar", "_udp", UDP_PORT);
            Serial.printf("[mdns] %s._avatar._udp.local:%d\n", MDNS_HOSTNAME, UDP_PORT);
        }

        udp.begin(UDP_PORT);
        Serial.printf("[udp] Listening on port %d\n", UDP_PORT);
    } else {
        wifiConnected = false;
        Serial.println("[wifi] Connection failed — BLE-only mode");
    }
}

bool isWifiConnected() {
    return wifiConnected && WiFi.status() == WL_CONNECTED;
}

String getLocalIP() {
    if (!isWifiConnected()) return "none";
    return WiFi.localIP().toString();
}

uint16_t getUdpHz() {
    return udpHz;
}

// ── UDP packet handler ──────────────────────────────────────────────────────

void handleUdpPacket(uint8_t* buf, int len) {
    if (len != UDP_PACKET_LEN) return;
    if (buf[0] != UDP_MAGIC) return;

    uint8_t ck = 0;
    for (int i = 0; i < 8; i++) ck ^= buf[i];
    if (ck != buf[8]) return;

    for (uint8_t i = 0; i < NUM_SERVOS; i++) {
        setFromUint8(i, buf[2 + i]);
    }

    feedWatchdog();
    udpPacketCount++;
}

// ── Setup & loop ────────────────────────────────────────────────────────────

void wifiUdpSetup() {
    wifiConnect(WIFI_SSID, WIFI_PASSWORD);
}

void wifiUdpLoop() {
    if (!wifiConnected) return;

    if (WiFi.status() != WL_CONNECTED) {
        wifiConnected = false;
        Serial.println("[wifi] Disconnected");
        return;
    }

    int packetSize;
    uint8_t buf[UDP_PACKET_LEN];
    while ((packetSize = udp.parsePacket()) > 0) {
        int len = udp.read(buf, UDP_PACKET_LEN);
        handleUdpPacket(buf, len);
    }

    uint32_t now = millis();
    if (now - udpHzTimer >= 1000) {
        udpHz = udpPacketCount;
        udpPacketCount = 0;
        udpHzTimer = now;
    }
}
