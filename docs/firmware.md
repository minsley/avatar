# Firmware

## Build Targets

| PlatformIO Env | MCU | Servo Control | WiFi Mode | Features |
|---|---|---|---|---|
| `feather_esp32s2` | Adafruit ESP32-S2 Rev TFT Feather | PCA9685 I2C | AP | TFT display, HTTP server, UDP |
| `xiao_esp32s3` | Seeed XIAO ESP32-S3 | Direct GPIO PWM | STA | BLE NUS, UDP |

Build flags for the Feather target: `USE_PCA9685`, `USE_TFT`, `WIFI_AP_MODE`.

## Libraries

### ESP32-S2 Feather (`feather_esp32s2`)

| Library | Purpose |
|---|---|
| `Adafruit PWM Servo Driver Library` | PCA9685 I2C servo control |
| `Adafruit ST7735 and ST7789 Library` | TFT display driver |
| `Adafruit GFX Library` | Graphics primitives for TFT |
| `WebServer` (built-in) | HTTP control interface |

### XIAO ESP32-S3 (`xiao_esp32s3`)

| Library | Purpose |
|---|---|
| `ESP32Servo` | Direct GPIO PWM servo control via LEDC hardware |
| `NimBLE-Arduino` | BLE NUS command interface |

## Source Files

| File | Purpose |
|---|---|
| `src/main.cpp` | Setup, loop, servo state, smoothing, watchdog |
| `src/config.h` | Servo config struct, defaults, protocol constants |
| `src/servo_hw.h` | Hardware abstraction: PCA9685 or GPIO PWM (build flag) |
| `src/wifi_udp.h` | WiFi init (AP or STA), mDNS, UDP packet handler |
| `src/web_server.h` | HTTP endpoints + embedded HTML control page |
| `src/tft_display.h` | TFT status screen with partial redraw |
| `src/ble_cmd.h` | BLE NUS commands (ESP32-S3 only) |

## Servo Control

### PCA9685 (Feather)

The PCA9685 generates PWM over I2C at 50 Hz. Pulse widths are converted to 12-bit tick values:

```cpp
uint16_t usToPwm(uint16_t us) {
    return (uint32_t)us * 4096 / 20000;
}
```

I2C runs at 400 kHz. Updating all 6 channels takes <1ms, leaving plenty of headroom in the 16.7ms smoothing loop.

### Direct GPIO (XIAO)

Uses `ESP32Servo` library with `attach(pin, 500, 2500)` and `writeMicroseconds()`.

### Pulse Width

The JX PDI-6225MG-300 uses 500–2500μs for its full 300° range. Each finger has a different mechanical travel range. Min/max μs values are set per-servo in `config.h` and can be updated at runtime via the HTTP `/cal` endpoint or BLE `CAL` command.

### Safety

- All incoming values are constrained to the servo's calibrated min/max range
- Movement is smoothed at ~60 Hz with max 50μs change per tick
- UDP watchdog: 2s timeout → all servos to slack position

## Calibration

Each servo's min/max μs values must be found empirically on the physical build:

1. Connect to `AvatarHand` WiFi, open `http://192.168.4.1/`
2. Use the web sliders to find the safe endpoints for each finger
3. Update via `POST /cal?id=N&min=N&max=N`
4. Save final values to `config.h` for persistence across reboots
