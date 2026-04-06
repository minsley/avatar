# Avatar Hand — Communication Protocol

## Overview

The Avatar Hand ESP32-S3 firmware exposes two wireless interfaces:

| Interface | Purpose | Latency | Use Case |
|---|---|---|---|
| **WiFi UDP** | Real-time hand position streaming | ~5-10ms | Quest hand tracking |
| **BLE NUS** | Configuration, status, fallback control | ~20-50ms | Setup, debugging |

Both can run simultaneously. UDP is the primary control path during normal operation.

---

## Service Discovery

### mDNS (primary)

The ESP32 registers itself on the local network:

- **Hostname:** `avatar-hand.local`
- **Service:** `_avatar._udp.local`
- **Port:** `8266`

Quest app flow:
1. Scan for `_avatar._udp.local`
2. Resolve IP and port
3. Begin UDP streaming

### BLE-assisted discovery

1. Scan BLE for device named `Avatar Hand`
2. Connect, send `STATUS` command
3. Read IP from JSON response
4. Switch to UDP streaming

---

## UDP Streaming Protocol

Binary packed, 9 bytes per packet. Designed for 30-60 Hz streaming.

### Packet Format

```
Offset  Field      Type     Description
0       Magic      uint8    0xAA — packet identifier
1       Seq        uint8    Rolling counter 0-255
2       Thumb      uint8    0 (open) → 255 (closed)
3       Index      uint8    0 (open) → 255 (closed)
4       Middle     uint8    0 (open) → 255 (closed)
5       Ring       uint8    0 (open) → 255 (closed)
6       Pinky      uint8    0 (open) → 255 (closed)
7       Wrist      uint8    0 (full CCW) → 128 (center) → 255 (full CW)
8       Checksum   uint8    XOR of bytes 0-7
```

### Building a Packet

```python
def build_packet(seq, thumb, index, middle, ring, pinky, wrist):
    header = bytes([0xAA, seq & 0xFF, thumb, index, middle, ring, pinky, wrist])
    checksum = 0
    for b in header:
        checksum ^= b
    return header + bytes([checksum])
```

### Value Mapping

All channel values are normalized `uint8` (0-255). The ESP32 maps these to each servo's calibrated microsecond range internally. The sender does not need to know servo-specific calibration values.

**Fingers:** `0` = fully open, `255` = fully closed
**Wrist:** `0` = full counter-clockwise, `128` = center, `255` = full clockwise

### Quest Hand Tracking Mapping

```
finger_curl = sum(joint_angles) / max_total_angle   # 0.0 → 1.0
udp_value = int(finger_curl * 255)                   # 0 → 255

wrist_rotation = map_pronation_supination()           # 0.0 → 1.0
udp_wrist = int(wrist_rotation * 255)                 # 0 → 255
```

### Watchdog

If no valid UDP packet is received for 2 seconds, all servos move to their slack (resting) position. The next valid packet resumes normal operation.

### Rate Limiting

Servo movement is smoothed at ~60 Hz with a maximum of 50µs change per tick. This prevents sudden jerky movements. Smoothing is applied firmware-side — the sender can transmit at any rate.

---

## BLE Command Protocol

ASCII commands over Nordic UART Service (NUS).

### Service UUIDs

| UUID | Purpose |
|---|---|
| `6E400001-B5A3-F393-E0A9-E50E24DCCA9E` | NUS Service |
| `6E400002-B5A3-F393-E0A9-E50E24DCCA9E` | RX (write to this) |
| `6E400003-B5A3-F393-E0A9-E50E24DCCA9E` | TX (subscribe for notifications) |

**Device name:** `Avatar Hand`

### Commands

| Command | Description | Example |
|---|---|---|
| `F<id>:<pct>` | Set finger (0=thumb, 1=index, 2=middle, 3=ring, 4=pinky) | `F0:75` |
| `W:<pct>` | Set wrist position (0-100) | `W:50` |
| `G:<pct>` | Set all fingers to same percentage | `G:100` |
| `WIFI:<ssid>:<pass>` | Provision WiFi credentials | `WIFI:MyNetwork:hunter2` |
| `CAL:<id>:<min>:<max>` | Set servo safe range in µs | `CAL:0:700:1800` |
| `STATUS` | Get JSON status | — |
| `PING` | Latency check | — |
| `SLACK` | All servos to slack position | — |

### Responses

All commands return a response on the TX characteristic:

- `OK` — command succeeded
- `PONG` — response to PING
- `ERR:<reason>` — command failed
- JSON object — response to STATUS

### STATUS Response

```json
{
  "wifi": "connected",
  "ip": "192.168.1.42",
  "udp_hz": 58,
  "servos": [1200, 1100, 1033, 1233, 1100, 1500]
}
```

### Value Constraints

All percentage values are clamped to 0-100 server-side. Calibration values are validated against the servo's physical range (500-2500µs). BLE input is treated as untrusted.

---

## Port & Network

| Parameter | Value |
|---|---|
| UDP Port | 8266 |
| mDNS Hostname | avatar-hand |
| mDNS Service | _avatar._udp |
| BLE Device Name | Avatar Hand |
