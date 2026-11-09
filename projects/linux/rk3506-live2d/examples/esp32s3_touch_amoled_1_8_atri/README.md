# ESP32-S3 Touch AMOLED 1.8 ATRI

ESP-IDF ATRI example for Waveshare ESP32-S3-Touch-AMOLED-1.8.

This example keeps the SDK's optimized ESP32-S3 Live2D path intact and only
swaps the board layer:

```text
common/core/purism                                  Live2D-compatible core
common/renderers/lvgl                               RGB565 + A8 software renderer
boards/esp32s3-touch-amoled-1-8/esp-idf/components  SH8601, FT3168, QMI8658 board port
examples/esp32s3_touch_amoled_1_8_atri              ATRI app wiring and embedded assets
```

## Hardware Profile

```text
Board: Waveshare ESP32-S3-Touch-AMOLED-1.8
Display: SH8601-class QSPI AMOLED, 368x448
Display submit: RGB565, SH8601 16bpp mode
Touch: FT3168 over I2C
IMU: QMI8658 over I2C
I2C: GPIO14 SCL, GPIO15 SDA
LCD QSPI: CS GPIO12, PCLK GPIO11, DATA0..3 GPIO4..7
Reset/power: IO expander at 0x20
```

## Live2D Profile

```text
texture: ATRI_lvgl_512, texture_00.rgb565 + texture_00.a8
canvas: 368x448 RGB565
background: room_window_240x320.rgb565 scaled proportionally into 368x448
filter: bilinear
edge aa: none
render period: 120ms initial SDK value
view: AMOLED-specific ATRI_VIEW_SCALE / ATRI_VIEW_CENTER_Y
```

The interaction rules are inherited from the SDK's ESP32-S3 ATRI example:

- Touch has priority over IMU while pressed.
- Touch drives `ParamAngleX`, `ParamAngleY`, `ParamBodyAngleX`,
  `ParamEyeBallX`, and `ParamEyeBallY`.
- First tap and every fourth tap force `think`.
- Other taps choose from the built-in lightweight actions.
- QMI8658 runs as a cached background sampler.
- Up/down IMU shake triggers `wave` with cooldown.
- Core 0 handles touch, IMU, and LCD submit.
- Core 1 handles LVGL timer, model update, action update, and software render.

## Build

```bash
cd openlive2dsdk
. scripts/esp-idf/export.sh
cd examples/esp32s3_touch_amoled_1_8_atri
idf.py set-target esp32s3
idf.py build
```

Current local build result:

```text
build success with ESP-IDF 5.5.4
app binary: build/openlive2d_esp32s3_touch_amoled_1_8_atri.bin
binary size: 0x1bfef0
factory partition: 0x400000
free: 0x240110
```

Flash:

```bash
idf.py -p /dev/ttyACM0 flash monitor
```
