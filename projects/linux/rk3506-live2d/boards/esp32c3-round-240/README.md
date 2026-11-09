# esp32c3-round-240

ESP32-C3 class 240x240 round LCD profile.

Purpose:

- Track the extreme low-memory LVGL soft-rendering target proven by the Linux
  X11 ESP32 simulation.
- Keep round-screen, small-buffer, and low-refresh defaults out of desktop
  examples.
- Define the first ESP-IDF board constraints before real hardware bring-up.

Expected defaults:

```text
port: esp-idf
core: purism
renderer: lvgl_soft
display: esp_lcd
canvas: 240x240 RGB565
model: ATRI_lvgl_256
texture: RGB565+A8
filter: nearest
edge-aa: none
update-ms: 200
round-mask: enabled
```

Memory direction:

```text
PSRAM: 4MB class
canvas: 115200 bytes
LVGL draw buffer: 240x20 RGB565 stripe, about 9600 bytes
runtime texture: 196608 bytes
```

This profile is an MVP target. It should not enable bilinear filtering,
edge-smooth buffers, large desktop UI panels, or 512/1024 textures by default.
