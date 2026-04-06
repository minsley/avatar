#pragma once
#include <Arduino.h>
#include "config.h"

// ── Servo hardware abstraction ──────────────────────────────────────────────
// PCA9685 (I2C) or direct GPIO PWM, selected by build flag.
// All functions take servo index (0..NUM_SERVOS-1), not raw channel/pin.

#ifdef USE_PCA9685

#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

static Adafruit_PWMServoDriver pwmDriver = Adafruit_PWMServoDriver(0x40);

inline uint16_t usToPwm(uint16_t us) {
    return (uint32_t)us * 4096 / 20000;
}

void servoHwInit(ServoConfig cfg[], uint8_t count) {
    // On the Feather ESP32-S2 Rev TFT, GPIO 7 (TFT_I2C_POWER) gates
    // power to both the TFT and the I2C bus. Must be HIGH before I2C init.
#ifdef TFT_I2C_POWER
    pinMode(TFT_I2C_POWER, OUTPUT);
    digitalWrite(TFT_I2C_POWER, HIGH);
    delay(10);
#endif
    Serial.println("[servo] I2C init...");
    Wire.begin();
    Wire.setClock(400000);
    Serial.println("[servo] PCA9685 begin...");
    pwmDriver.begin();
    Serial.println("[servo] PCA9685 config...");
    pwmDriver.setOscillatorFrequency(25000000);
    pwmDriver.setPWMFreq(50);
    delay(10);
    Serial.println("[servo] PCA9685 ready (or absent)");
}

void servoHwWrite(uint8_t idx, uint16_t us, ServoConfig cfg[]) {
    pwmDriver.setPWM(cfg[idx].channel, 0, usToPwm(us));
}

#else

#include <ESP32Servo.h>

static Servo servosHw[NUM_SERVOS];

void servoHwInit(ServoConfig cfg[], uint8_t count) {
    for (uint8_t i = 0; i < count; i++)
        servosHw[i].attach(cfg[i].channel, 500, 2500);
}

void servoHwWrite(uint8_t idx, uint16_t us, ServoConfig cfg[]) {
    servosHw[idx].writeMicroseconds(us);
}

#endif
