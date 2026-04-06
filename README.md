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

- [hardware.md](hardware.md) — servos, MCU, GPIO mapping, previous controller
- [firmware.md](firmware.md) — ESP32Servo library, pulse width calibration, Mega port notes, BLE protocol
- [power.md](power.md) — wiring rules, current budget, battery, BEC selection

## Status

- [x] Hardware selected
- [x] Power architecture defined
- [x] Wiring rules established
- [x] Servo pulse width constraints documented
- [ ] Mega sketch ported to XIAO ESP32-S3
- [ ] Per-servo min/max calibrated on physical hardware
- [ ] BLE NUS implemented
- [ ] Field battery wiring complete
