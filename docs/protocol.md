# Avatar Hand — Communication Protocol

## Overview

The Avatar Hand firmware supports two control interfaces depending on the build target:

| Build | Interface | Purpose |
|---|---|---|
| `feather_esp32s2` | WiFi AP + HTTP + UDP | Direct connection, web control, real-time streaming |
| `xiao_esp32s3` | WiFi STA + BLE NUS + UDP | Network join, BLE config, real-time streaming |

UDP is the primary real-time control path on both targets.

---

## WiFi AP Mode (ESP32-S2 Feather)

The ESP32-S2 creates its own network. The Quest headset connects directly — no router needed.

| Parameter | Value |
|---|---|
| SSID | `AvatarHand` |
| Password | `avatar1234` |
| Channel | 1 |
| IP | `192.168.4.1` |

## Service Discovery

### mDNS

- **Hostname:** `avatar-hand.local`
- **Service:** `_avatar._udp.local`
- **Port:** `8266`

**Note:** mDNS may not resolve on all clients over an AP network. Use `192.168.4.1` as fallback.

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
7       Wrist      uint8    0 (full CW) → 128 (center) → 255 (full CCW)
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

All channel values are normalized `uint8` (0-255). The firmware maps these to each servo's calibrated microsecond range internally. The sender does not need to know servo-specific calibration values.

**Fingers:** `0` = fully open, `255` = fully closed
**Wrist:** `0` = full CW, `128` = center, `255` = full CCW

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

## HTTP Control API (ESP32-S2 Feather)

Web server on port 80. Replaces BLE commands for configuration, control, and debug.

### Endpoints

| Method | Path | Params | Description |
|---|---|---|---|
| GET | `/` | — | HTML control page with sliders and live status |
| GET | `/status` | — | JSON state dump |
| POST | `/servo` | `id` (0-5), `pct` (0-100) | Set individual servo position |
| POST | `/grasp` | `pct` (0-100) | Set all fingers (0-4) to same percentage |
| POST | `/slack` | — | All servos to slack (resting) position |
| POST | `/cal` | `id`, `min`, `max` (µs) | Update servo calibration range |

### GET /status Response

```json
{
  "wifi": "ap",
  "ip": "192.168.4.1",
  "clients": 1,
  "udp_hz": 58,
  "uptime": 12345,
  "watchdog": false,
  "servos": [
    {"name": "thumb", "us": 1200, "pct": 75},
    {"name": "index", "us": 1100, "pct": 60},
    {"name": "middle", "us": 1033, "pct": 50},
    {"name": "ring", "us": 1233, "pct": 62},
    {"name": "pinky", "us": 1100, "pct": 60},
    {"name": "wrist", "us": 1500, "pct": 50}
  ]
}
```

### Servo ID Mapping

| ID | Servo |
|---|---|
| 0 | Thumb |
| 1 | Index |
| 2 | Middle |
| 3 | Ring |
| 4 | Pinky |
| 5 | Wrist |

### Web Control Page

`GET /` serves a self-contained HTML page with:
- 6 range sliders (0-100%) for each servo
- Open / Close / Slack All buttons
- Auto-refreshing status display (500ms polling)
- No external dependencies

---

## BLE Command Protocol (ESP32-S3 Legacy)

ASCII commands over Nordic UART Service (NUS). Only available on the `xiao_esp32s3` build target.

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

---

## Port & Network Summary

| Parameter | ESP32-S2 (AP) | ESP32-S3 (STA) |
|---|---|---|
| UDP Port | 8266 | 8266 |
| HTTP Port | 80 | — |
| mDNS Hostname | avatar-hand | avatar-hand |
| mDNS Service | _avatar._udp | _avatar._udp |
| BLE Device Name | — | Avatar Hand |
