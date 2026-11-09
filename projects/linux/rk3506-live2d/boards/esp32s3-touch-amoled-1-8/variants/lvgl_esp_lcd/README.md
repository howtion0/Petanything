# lvgl_esp_lcd variant

Default ESP-IDF variant for Waveshare ESP32-S3-Touch-AMOLED-1.8.

## Selection

```text
port: esp-idf
core: purism
renderer: common/renderers/lvgl
display submit: esp_lcd panel draw
panel: SH8601-class QSPI AMOLED
touch: FT3168
imu: QMI8658
```

## First Implementation Target

Keep the first example narrow:

```text
canvas: 368x448 RGB565
texture: ATRI_lvgl_512 RGB565 + A8
background: room_window_240x320.rgb565 scaled proportionally into the 368x448 RGB565 canvas
present: full 368x448 AMOLED canvas
timer: 300ms
filter: bilinear if timing allows, nearest fallback
edge aa: off for first hardware build
```

## Non-Goals For First Build

- SD card model loading.
- Audio lip sync.
- PMU/battery UI.
- Sharing a frame with another app-level UI.
