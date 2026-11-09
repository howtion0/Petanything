# esp32p4

ESP32-P4 class LCD profile placeholder.

Purpose:

- Track a larger ESP-IDF target than ESP32-C3.
- Evaluate LVGL soft rendering with more memory and display bandwidth.
- Leave room for future 2D acceleration or panel-specific paths.

Expected defaults:

```text
port: esp-idf
core: purism
renderer: lvgl_soft
display: esp_lcd
canvas: board-selected RGB565
texture: RGB565+A8
filter: bilinear when memory and frame time allow
```

Use `esp32c3-round-240` for the smallest viable profile. Use this board for
less constrained ESP-IDF experiments.
