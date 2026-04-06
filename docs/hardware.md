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
| Connector | JR (Futaba-compatible) |

**Connector pinout:** Orange = signal (PWM), Red = V+, Brown = GND.

Each finger has a different mechanical travel range due to tendon routing and spring tension. Min/max μs values must be calibrated empirically per servo. Never command outside safe bounds — over-tensioning snaps fishing line or strips gears.

## Microcontroller (Primary)

**Adafruit ESP32-S2 Reverse TFT Feather**

- ESP32-S2 single-core 240 MHz
- 4 MB Flash, 2 MB PSRAM
- WiFi 2.4 GHz (no Bluetooth)
- 1.14" 240x135 IPS TFT (ST7789, on reverse side)
- 3 tactile buttons
- USB-C native USB (CDC serial)
- STEMMA QT / I2C connector
- LiPo battery charging + MAX17048 battery monitor
- Logic voltage: 3.3V

**Note:** GPIO 7 (`TFT_I2C_POWER`) gates power to both the TFT and I2C bus. Must be set HIGH before initializing the PCA9685 or display.

## Servo Driver

**Adafruit PCA9685 8-Channel PWM/Servo FeatherWing**

- PCA9685 chip, 8 channels (6 used, 2 spare)
- 12-bit PWM resolution (4096 steps per cycle)
- I2C address: 0x40 (default)
- I2C clock: 400 kHz
- Separate servo power input via screw terminals
- Stacks directly on Feather via stacking headers

### Channel Assignment

| Channel | Servo | Direction |
|---|---|---|
| 0 | Thumb | 0%=open, 100%=closed |
| 1 | Index | 0%=open, 100%=closed |
| 2 | Middle | 0%=open, 100%=closed |
| 3 | Ring | 0%=open, 100%=closed |
| 4 | Pinky | 0%=open, 100%=closed |
| 5 | Wrist | 0%=CW, 100%=CCW |

### Capacitors

- **C1 pad** (on FeatherWing, near servo power terminals): 47μF radial electrolytic — high-frequency decoupling close to the PCA9685 IC
- **Servo power terminals**: 470μF radial electrolytic — bulk capacitor for back-EMF absorption from servo motors

Both are needed. C1 alone is too small for 6 servos under load.

### PWM Math

At 50 Hz (20,000μs period) with 12-bit resolution:
- 1 tick = 20,000 / 4096 ≈ 4.88μs
- 500μs → tick 102, 2500μs → tick 512
- ~410 discrete positions across 300° = ~0.73° per step

## Microcontroller (Legacy)

**Seeed XIAO ESP32-S3**

- Dimensions: 21 × 17mm
- Logic voltage: 3.3V
- BLE 5.0 + WiFi 2.4 GHz
- PWM: via ESP32 LEDC hardware (`ESP32Servo` library)

### GPIO Assignment (Legacy)

| GPIO | Servo |
|---|---|
| 2 | Thumb |
| 3 | Index |
| 4 | Middle |
| 5 | Ring |
| 6 | Pinky |
| 7 | Wrist |

**Avoid:** GPIO 0, 45, 46 — strapping pins on ESP32-S3.

## Previous Controller

Arduino Mega 2560 + InMoov Nervo Board. The Nervo Board is a passive servo power distribution shield — it has no logic of its own. It is not used in this configuration.

## Power

See [power.md](power.md).
