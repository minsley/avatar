# Power

## Requirements

| Rail | Voltage | Current |
|---|---|---|
| Servo power | 6V regulated | 3A minimum, 5A recommended |
| MCU logic | USB or 3.3V | ~150mA |

The JX PDI-6225MG servos are rated 4.8–6V max. A 2S LiPo outputs 7.4–8.4V — this requires a buck converter before the servo rail. Do not connect servo power directly from a 2S pack.

## Development Power (Wall Supply)

Use a regulated 6V DC wall supply connected directly to the FeatherWing's servo power screw terminals.

- 3A minimum continuous rating
- Must be regulated (switching supply) — not a transformer-based supply whose voltage sags under load
- A bench power supply set to 6.0V with 3A current limit is ideal — current readout shows actual draw
- No buck converter needed with a 6V supply

MCU is powered independently via USB.

## Battery (Field Use)

**Pack:** Zeee 2S Li-ion 3000mAh 7.4V, T connector (Deans)
**Charger:** Use a proper 2S balance charger (e.g. iMax B6) — the included charger is not a balance charger.

**Buck converter (required between pack and servos):**

An LM2596 module (3A max) is marginal for 6 servos. For sustained use under load, use a 5A+ module (XL4015 or similar). Set output to 6.0V.

MCU logic can be powered from:
- USB during development
- The Feather's onboard LiPo charger + JST battery for field use

## Capacitors

1. **C1 pad on FeatherWing** — 47μF radial electrolytic. High-frequency decoupling close to the PCA9685 IC.
2. **Servo power screw terminals** — 470μF radial electrolytic. Bulk cap for back-EMF absorption from servo motors. Positive leg to V+.

Both are needed. C1 alone is too small for 6 servos under load.

## Wiring Rules

1. Servo power and MCU power are **separate supplies**. Do not connect servo VCC to MCU VCC.
2. **Share GND** — connect servo supply GND to MCU GND at one point. The FeatherWing handles this internally when stacked.
3. Signal wires carry no meaningful current — no additional protection needed on GPIO pins.

## Current Budget (6V rail, 6 servos)

| Condition | Estimated current |
|---|---|
| Idle (all servos powered, no movement) | ~600mA |
| Light movement (1–2 servos) | ~1–1.5A |
| Heavy movement (all fingers simultaneously) | ~2.5–3A peak |

A 3000mAh 2S pack at 1A average draw gives ~90 minutes of field use.
