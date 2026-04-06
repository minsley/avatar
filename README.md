# Avatar — InMoov i2 Hand

Standalone InMoov i2 hand and forearm with wireless control. Detached from the rest of the InMoov body. No MyRobotLab — servo ranges and sequences are driven directly from firmware.

## Scope

Wrist + 5 fingers (thumb, index, middle, ring, pinky). 6 servos total.
Bicep and shoulder are out of scope for this unit.

## Hardware Summary

| Component | Part |
|---|---|
| Hand | InMoov i2 (standard forearm servo bed) |
| Servos | 6x JX PDI-6225MG-300 |
| MCU (primary) | Adafruit ESP32-S2 Reverse TFT Feather |
| Servo driver | Adafruit PCA9685 8-Channel Servo FeatherWing |
| MCU (legacy) | Seeed XIAO ESP32-S3 |
| Dev power | Regulated 6V DC wall supply |
| Field power | Zeee 2S Li-ion 3000mAh + buck converter to 6V |

## Build Targets

| PlatformIO Env | MCU | Servo Control | WiFi | Display |
|---|---|---|---|---|
| `feather_esp32s2` | ESP32-S2 Feather | PCA9685 (I2C) | AP mode | ST7789 TFT |
| `xiao_esp32s3` | XIAO ESP32-S3 | Direct GPIO PWM | STA mode | None |

## Docs

- [hardware.md](docs/hardware.md) — servos, MCU, servo driver, GPIO/channel mapping
- [firmware.md](docs/firmware.md) — build targets, libraries, servo control patterns
- [power.md](docs/power.md) — wiring rules, current budget, battery, BEC selection
- [protocol.md](docs/protocol.md) — WiFi AP, UDP streaming, HTTP control API

## Status

- [x] Hardware selected
- [x] Power architecture defined
- [x] Wiring rules established
- [x] Servo pulse width constraints documented
- [x] Mega sketch ported to ESP32
- [x] WiFi UDP streaming endpoint (real-time hand tracking)
- [x] WiFi AP mode (headset connects directly)
- [x] HTTP web server (control, debug, status)
- [x] TFT status display
- [x] PCA9685 servo driver support
- [ ] Per-servo min/max calibrated on physical hardware
- [ ] Quest hand tracking app
- [ ] Field battery wiring complete
