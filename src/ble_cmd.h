#pragma once
#include <Arduino.h>
#include <NimBLEDevice.h>
#include "config.h"

// Defined in main.cpp
extern void setFingerPct(uint8_t idx, uint8_t pct);
extern void setServo(uint8_t idx, uint16_t us);
extern void allToSlack();
extern uint16_t getServoUs(uint8_t idx);
extern ServoConfig cfg[NUM_SERVOS];

// Defined in wifi_udp.h
extern void wifiConnect(const char* ssid, const char* pass);
extern bool isWifiConnected();
extern String getLocalIP();
extern uint16_t getUdpHz();

static NimBLECharacteristic* txChar = nullptr;
static bool bleClientConnected = false;

// ── Send response to BLE client ─────────────────────────────────────────────

void bleSend(const String& msg) {
    if (txChar && bleClientConnected) {
        txChar->setValue(msg.c_str());
        txChar->notify();
    }
    Serial.println("[ble tx] " + msg);
}

// ── Command parser ──────────────────────────────────────────────────────────

void handleBleCommand(const String& cmd) {
    Serial.println("[ble rx] " + cmd);

    if (cmd == "PING") {
        bleSend("PONG");
        return;
    }

    if (cmd == "SLACK") {
        allToSlack();
        bleSend("OK");
        return;
    }

    if (cmd == "STATUS") {
        String json = "{\"wifi\":\"";
        json += isWifiConnected() ? "connected" : "disconnected";
        json += "\",\"ip\":\"";
        json += getLocalIP();
        json += "\",\"udp_hz\":";
        json += String(getUdpHz());
        json += ",\"servos\":[";
        for (uint8_t i = 0; i < NUM_SERVOS; i++) {
            if (i > 0) json += ",";
            json += String(getServoUs(i));
        }
        json += "]}";
        bleSend(json);
        return;
    }

    // F<id>:<pct> — single finger
    if (cmd.startsWith("F") && cmd.indexOf(':') > 0) {
        int colonPos = cmd.indexOf(':');
        int id = cmd.substring(1, colonPos).toInt();
        int pct = cmd.substring(colonPos + 1).toInt();
        if (id >= 0 && id <= 4) {
            setFingerPct(id, pct);
            bleSend("OK");
        } else {
            bleSend("ERR:id 0-4");
        }
        return;
    }

    if (cmd.startsWith("W:")) {
        int pct = cmd.substring(2).toInt();
        setFingerPct(WRIST, pct);
        bleSend("OK");
        return;
    }

    if (cmd.startsWith("G:")) {
        int pct = cmd.substring(2).toInt();
        for (uint8_t i = THUMB; i <= PINKY; i++)
            setFingerPct(i, pct);
        bleSend("OK");
        return;
    }

    if (cmd.startsWith("WIFI:")) {
        int firstColon = cmd.indexOf(':', 5);
        if (firstColon > 5) {
            String ssid = cmd.substring(5, firstColon);
            String pass = cmd.substring(firstColon + 1);
            bleSend("OK:connecting");
            wifiConnect(ssid.c_str(), pass.c_str());
            bleSend(isWifiConnected() ? "OK:connected" : "ERR:wifi_fail");
        } else {
            bleSend("ERR:format WIFI:ssid:pass");
        }
        return;
    }

    // CAL:<id>:<min>:<max> — calibrate servo range
    if (cmd.startsWith("CAL:")) {
        int p1 = cmd.indexOf(':', 4);
        int p2 = cmd.indexOf(':', p1 + 1);
        if (p1 > 0 && p2 > 0) {
            int id = cmd.substring(4, p1).toInt();
            int minUs = cmd.substring(p1 + 1, p2).toInt();
            int maxUs = cmd.substring(p2 + 1).toInt();
            if (id >= 0 && id < NUM_SERVOS && minUs >= 500 && maxUs <= 2500) {
                cfg[id].minUs = minUs;
                cfg[id].maxUs = maxUs;
                bleSend("OK");
            } else {
                bleSend("ERR:range");
            }
        } else {
            bleSend("ERR:format CAL:id:min:max");
        }
        return;
    }

    bleSend("ERR:unknown");
}

// ── NimBLE callbacks ────────────────────────────────────────────────────────

class ServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer* pServer) override {
        bleClientConnected = true;
        Serial.println("[ble] Client connected");
    }
    void onDisconnect(NimBLEServer* pServer) override {
        bleClientConnected = false;
        Serial.println("[ble] Client disconnected");
        NimBLEDevice::startAdvertising();
    }
};

class RxCallbacks : public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic* pChar) override {
        std::string val = pChar->getValue();
        if (val.length() > 0) {
            String cmd = val.c_str();
            cmd.trim();
            handleBleCommand(cmd);
        }
    }
};

// ── Setup & loop ────────────────────────────────────────────────────────────

void bleSetup() {
    NimBLEDevice::init(BLE_DEVICE_NAME);
    NimBLEDevice::setMTU(128);

    NimBLEServer* server = NimBLEDevice::createServer();
    server->setCallbacks(new ServerCallbacks());

    NimBLEService* service = server->createService(NUS_SERVICE_UUID);

    NimBLECharacteristic* rxChar = service->createCharacteristic(
        NUS_RX_UUID,
        NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR
    );
    rxChar->setCallbacks(new RxCallbacks());

    txChar = service->createCharacteristic(
        NUS_TX_UUID,
        NIMBLE_PROPERTY::NOTIFY
    );

    service->start();

    NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
    adv->addServiceUUID(NUS_SERVICE_UUID);
    adv->setName(BLE_DEVICE_NAME);
    adv->start();

    Serial.printf("[ble] Advertising as '%s'\n", BLE_DEVICE_NAME);
}

void bleLoop() {
    // NimBLE handles events via callbacks — nothing to poll
}
