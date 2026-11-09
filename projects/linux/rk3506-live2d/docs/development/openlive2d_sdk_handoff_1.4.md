# OpenLive2D SDK 1.4 Handoff

This document records the ESP32-S3 Touch LCD 2 core-split update after the
1.3 touch-priority and gesture-action release.

## Release

```text
version: 1.4
date: 2026-06-20
board: Waveshare ESP32-S3-Touch-LCD-2
example: examples/esp32s3_touch_lcd_2_atri
base: v1.3 touch priority, tap actions, and shake wave action
```

## What Changed

```text
1. preserved current model and interaction behavior:
   - touch has priority over IMU while pressed
   - touch press randomly triggers talk/nod/wave/shy/left hand/right hand/both hands
   - deliberate up/down IMU shake triggers wave
   - IMU tilt reaches full normalized range at about 3.5 degrees from neutral
   - ATRI_lvgl_512, 240x320 RGB565 canvas, room/window background
2. moved peripheral work onto core0:
   - qmi8658 IMU sampling task remains on core0
   - new touch_poll task samples CST816 touch on core0
   - new atri_lcd_cpu0 task submits rendered RGB565 frames to ST7789T3
3. kept model/action/LVGL work on core1:
   - LVGL timer task stays on core1
   - model parameter updates and built-in actions run on core1
   - RGB565 software raster and byte-swap run on core1
4. removed the old CPU0/CPU1 render row split from this example:
   - CPU split did not solve the measured bottleneck
   - core0 is now reserved for peripherals and LCD submit
```

## Current Task Split

```text
core0:
  main_task initialization
  qmi8658 cached IMU sampler
  touch_poll cached CST816 sampler
  atri_lcd_cpu0 queued full-frame LCD submit

core1:
  openlive2d_lvgl task
  render timer callback
  touch/IMU/action parameter mapping
  Cubism model update
  RGB565+A8 software render
  full-frame RGB565 byte-swap
```

Core ownership diagram:

```text
core0 / PRO CPU                         core1 / APP CPU
-------------------------------         ---------------------------------
main_task initialization                 openlive2d_lvgl task
qmi8658 cached IMU sampler               touch/IMU/action parameter mapping
touch_poll cached CST816 sampler         csmUpdateModel
atri_lcd_cpu0 queued LCD submit          RGB565+A8 software raster
SPI DMA transaction owner                full-frame RGB565 byte-swap
```

The SPI DMA setup is unchanged. The app still reaches the board LCD path
through `openlive2d_board_touch_lcd_2_draw_rgb565()`, which calls
`esp_lcd_panel_draw_bitmap()`.

## Timing Notes

The previous 66ms render timer asked for about 15 FPS, but the current
software raster path is around 258ms/frame on the accepted 512 texture profile.
That caused the core1 LVGL task to chase overdue frames and triggered task
watchdog warnings for IDLE1.

The 1.4 hardware example uses:

```text
ATRI_RENDER_PERIOD_MS=300
```

This matches the current measured throughput and leaves core1 idle time between
frames. It is not a renderer optimization by itself; it avoids wasting CPU on
impossible frame scheduling while the renderer hot path remains the real target.

## Validation

Build and flash:

```text
ESP-IDF: v5.5.4 through scripts/esp-idf/export.sh
Build: idf.py -C examples/esp32s3_touch_lcd_2_atri build passed
Flash: idf.py -C examples/esp32s3_touch_lcd_2_atri -p /dev/ttyACM0 flash passed
Target: ESP32-S3 QFN56 rev v0.2
PSRAM: 8MB octal, 80MHz
```

Latest build size:

```text
openlive2d_esp32s3_touch_lcd_2_atri.bin binary size 0x1d9c80 bytes
Smallest app partition is 0x400000 bytes
0x226380 bytes free
```

Runtime monitor evidence:

```text
openlive2d_atri: core0 LCD submit task ready
openlive2d_atri: core1 LVGL render path ready
openlive2d_atri: ATRI runtime ready
openlive2d_atri: imu ready ...
openlive2d_atri: initial render complete
openlive2d_atri: touch press ...
openlive2d_atri: tap action ...
openlive2d_atri: touch release
```

No task-watchdog warning appeared in the accepted 18s monitor sample after
changing the render period to 300ms.

Latest perf sample:

```text
frames=30
total_avg=258264us
model_avg=17358us
draw_avg=229402us
finish_avg=8us
swap_avg=11358us
submit_queue_avg=120us
imu_samples=439
```

Current bottleneck analysis:

```text
model update       about  17.4ms
software raster    about 229.4ms  <-- dominant bottleneck
byte-swap          about  11.4ms
core1 queue submit about   0.12ms
```

The screen transfer path is no longer what blocks the core1 render loop. The
remaining major cost is the RGB565+A8 software triangle rasterization, followed
by full-frame byte-swap.

## Known Limitations

```text
1. The renderer is still CPU-bound; this release primarily fixes task ownership
   and scheduling pressure.
2. LCD submit queue timing is core1 queue overhead, not total SPI DMA transfer
   time.
3. Built-in actions are still direct parameter tracks, not motion3.json
   playback.
4. Full-frame byte-swap is still done on core1 and costs about 11ms/frame.
```

## Next Work

```text
1. Optimize RGB565+A8 software raster hot paths.
2. Move or eliminate the full-frame byte-swap if the panel/color path allows it.
3. Measure core0 LCD submit completion separately if exact DMA transfer timing
   becomes important again.
4. Keep touch/IMU behavior unchanged while optimizing renderer internals.
```
