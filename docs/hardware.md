# Hardware

## Arm Configuration

InMoov i2 hand and forearm, operating as a standalone detached unit. Not connected to the rest of the InMoov body. No MyRobotLab — all servo control is driven directly from firmware.

**Scope:** wrist + 5 fingers only. Bicep and shoulder servos are not part of this unit.

## Servos

6x **JX PDI-6225MG-300** — one per finger (thumb, index, middle, ring, pinky) plus wrist.

| Parameter | Value |
|---|---|
| Voltage | 4.8–6V |
| Stall torque (6V) | 25.3 kg/cm |
| Speed (6V) | 0.21 sec/60° |
| Max angle | 300° |
| Pulse width (full range) | 500–2500μs = 300° |
| Pulse width (180° range) | 800–2200μs |
| Connector | JR (Futaba-compatible) |

> **Critical:** Standard Arduino `Servo.h` defaults to 544–2400μs mapping 0–180°. This is wrong for these servos. Always use `attach(pin, 500, 2500)` and drive with `writeMicroseconds()`. Do not use `write()` (degrees).

Each finger has a different mechanical travel range due to tendon routing and spring tension. Min/max μs values must be calibrated empirically per servo. Never command outside safe bounds — over-tensioning snaps fishing line or strips gears.

## Microcontroller

**Seeed XIAO ESP32-S3**

- Dimensions: 21 × 17mm — fits inside forearm cavity
- Logic voltage: 3.3V (sufficient for JX servo signal lines — no level shifter needed)
- PWM: via ESP32 LEDC hardware
- Wireless: BLE 5.0 + WiFi 2.4GHz
- Library: `ESP32Servo` (not standard `Servo.h`)

### GPIO Assignment

| GPIO | Servo | Notes |
|---|---|---|
| 2 | Thumb | |
| 3 | Index | |
| 4 | Middle | |
| 5 | Ring | |
| 6 | Pinky | |
| 7 | Wrist | |

**Avoid:** GPIO 0, 45, 46 — strapping pins on ESP32-S3, behaviour unpredictable at boot.

## Previous Controller

Arduino Mega 2560 + InMoov Nervo Board. The Nervo Board is a passive servo power distribution shield — it has no logic of its own. It is not used in this configuration.

## Power

See [power.md](power.md).
