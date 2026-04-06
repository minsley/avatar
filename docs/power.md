# Power

## Requirements

| Rail | Voltage | Current |
|---|---|---|
| Servo power | 6V regulated | 3A minimum, 5A recommended |
| MCU logic | USB or 3.3V | ~150mA |

The JX PDI-6225MG servos are rated 4.8–6V max. A 2S LiPo outputs 7.4–8.4V — this requires a BEC/step-down regulator before the servo rail. Do not connect servo power directly from a 2S pack.

## Development Power (Wall Supply)

Use a regulated 6V DC wall wart with barrel jack connector (center positive).

- 3A minimum continuous rating
- Must be regulated (switching supply) — not a transformer-based "wall wart" whose voltage sags under load
- A bench power supply set to 6.0V with 3A current limit is ideal for development — current readout shows actual draw

MCU is powered independently via USB.

## Battery (Field Use)

**Pack:** Zeee 2S Li-ion 3000mAh 7.4V, T connector (Deans)  
**Charger:** Use a proper 2S balance charger (e.g. iMax B6) for long-term cell health — the included charger is not a balance charger.

**BEC (required between pack and servos):**

| Load | Recommended regulator |
|---|---|
| Light use / demo | Pololu D24V22F6 (6V, 2.2A) |
| Heavy / sustained grip | Pololu D24V50F6 (6V, 5A) |

The Pololu BECs have bare wire leads. Solder a female Deans (T) connector to the input to mate with the pack.

MCU logic can be powered from:
- USB during development
- A separate 1S LiPo into the XIAO's JST connector for field use (keeps servo and logic power fully isolated)

## Wiring Rules

1. Servo power and MCU power are **separate supplies**. Do not connect servo VCC to MCU VCC.
2. **Share GND** — connect servo supply GND to MCU GND at one point. This is required for PWM signal reference.
3. Place a **470μF–1000μF electrolytic capacitor** across the servo VCC/GND rail, as close to the power entry point as possible. Positive leg to VCC. This absorbs back-EMF switching spikes from servo motors.
4. Signal wires carry no meaningful current — no additional protection needed on GPIO pins.

## Current Budget (6V rail, 6 servos)

| Condition | Estimated current |
|---|---|
| Idle (all servos powered, no movement) | ~600mA |
| Light movement (1–2 servos) | ~1–1.5A |
| Heavy movement (all fingers simultaneously) | ~2.5–3A peak |

A 3000mAh 2S pack at 1A average draw gives ~90 minutes of field use.
