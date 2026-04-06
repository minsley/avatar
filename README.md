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
| Microcontroller | Seeed XIAO ESP32-S3 |
| Dev power | Regulated 6V DC wall supply |
| Field power | Zeee 2S Li-ion 3000mAh + Pololu 6V BEC |

## Docs

- [hardware.md](docs/hardware.md) — servos, MCU, GPIO mapping, previous controller
- [firmware.md](docs/firmware.md) — ESP32Servo library, pulse width calibration, Mega port notes
- [power.md](docs/power.md) — wiring rules, current budget, battery, BEC selection
- [protocol.md](docs/protocol.md) — UDP streaming & BLE command protocol reference

## Status

- [x] Hardware selected
- [x] Power architecture defined
- [x] Wiring rules established
- [x] Servo pulse width constraints documented
- [x] Mega sketch ported to XIAO ESP32-S3
- [x] WiFi UDP streaming endpoint (real-time hand tracking)
- [x] BLE NUS command interface (config, status, fallback control)
- [x] Watchdog timeout + movement smoothing
- [ ] Per-servo min/max calibrated on physical hardware
- [ ] Quest hand tracking app
- [ ] Field battery wiring complete
