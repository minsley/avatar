# Firmware

## Platform

**Target:** Seeed XIAO ESP32-S3  
**Framework:** Arduino (via ESP32 Arduino core)  
**IDE:** Arduino IDE or PlatformIO

## Libraries

| Library | Purpose | Notes |
|---|---|---|
| `ESP32Servo` | Servo PWM control | Replaces standard `Servo.h` — required for ESP32 LEDC PWM hardware. API is identical. |
| `NimBLE-Arduino` | Bluetooth LE | Lighter and more reliable than the stock ESP32 BLE stack. Use for NUS implementation. |

Install via Arduino Library Manager or PlatformIO lib.

## Servo Control

### Pulse Width

The JX PDI-6225MG-300 uses 500–2500μs for its full 300° range. Always specify this when attaching:

```cpp
#include <ESP32Servo.h>

Servo thumbServo;
thumbServo.attach(PIN_THUMB, 500, 2500);
```

Drive with `writeMicroseconds()`, not `write()`:

```cpp
thumbServo.writeMicroseconds(1000); // explicit μs, no degree ambiguity
```

### Calibration

Each servo has a safe operating range within the 500–2500μs full range, determined by the mechanical limits of the finger and tendon routing. These must be found empirically and stored per-servo.

```cpp
// Safe ranges — calibrate per physical build
struct ServoConfig {
  int pin;
  int minUs;   // fully open
  int maxUs;   // fully closed
};

ServoConfig servos[] = {
  {2, 700, 1800},  // Thumb
  {3, 650, 1750},  // Index
  {4, 650, 1750},  // Middle
  {5, 650, 1750},  // Ring
  {6, 650, 1750},  // Pinky
  {7, 900, 1600},  // Wrist
};
```

### Constrain on All Writes

Never write a raw incoming value to a servo. Always constrain:

```cpp
void setServo(int idx, int us) {
  int safe = constrain(us, servos[idx].minUs, servos[idx].maxUs);
  servoObjs[idx].writeMicroseconds(safe);
}
```

### Percentage Helper

Working in 0–100% (open → closed) is more intuitive than raw μs:

```cpp
void setFingerPct(int idx, int pct) {
  pct = constrain(pct, 0, 100);
  int us = map(pct, 0, 100, servos[idx].minUs, servos[idx].maxUs);
  servoObjs[idx].writeMicroseconds(us);
}
```

## Porting from Arduino Mega Sketch

Changes required when porting an existing Mega sketch:

1. Replace `#include <Servo.h>` → `#include <ESP32Servo.h>`
2. Update all `servo.attach(pin)` → `servo.attach(pin, 500, 2500)`
3. Replace `servo.write(degrees)` → `servo.writeMicroseconds(us)` with calibrated values
4. Add per-servo min/max arrays and `constrain()` on all writes
5. Verify GPIO assignments avoid strapping pins (0, 45, 46)

## BLE (Phase 2)

To be implemented after servo port is verified working.

**Protocol:** Nordic UART Service (NUS)  
**Library:** NimBLE-Arduino  
**Service UUID:** `6E400001-B5A3-F393-E0A9-E50E24DCCA9E`

### Command Format (ASCII)

```
F<id>:<us>      # Single servo by index, e.g. F0:1000
G:<pct>         # Grasp — all fingers to same percentage, e.g. G:80
W:<us>          # Wrist, e.g. W:1200
```

All incoming values are constrained server-side regardless of source. BLE commands are treated as untrusted input.

### iOS / Android Clients

- **nRF Connect** (Nordic) — raw BLE characteristic access, good for debugging
- **Bluefruit Connect** (Adafruit) — has UART console mode, simpler for manual testing
