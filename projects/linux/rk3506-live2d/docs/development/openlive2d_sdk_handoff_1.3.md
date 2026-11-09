# OpenLive2D SDK 1.3 Handoff

This document records the ESP32-S3 Touch LCD 2 interaction update after the
1.2 QMI8658 body-sway baseline.

## Release

```text
version: 1.3
date: 2026-06-20
board: Waveshare ESP32-S3-Touch-LCD-2
example: examples/esp32s3_touch_lcd_2_atri
base: v1.2 QMI8658 amplified body sway
```

## What Changed

```text
1. kept the accepted visual/render profile:
   - ATRI_lvgl_512
   - 240x320 RGB565 canvas
   - bilinear RGB565+A8 texture sampling
   - static room/window RGB565 background
   - direct ST7789T3 submit through esp_lcd_panel_draw_bitmap()
2. changed interaction priority:
   - touch controls the model while pressed
   - IMU state continues updating in the background
   - active touch masks IMU contribution from final Live2D parameters
   - IMU sway resumes immediately after touch release
3. added a lightweight built-in action layer:
   - touch press randomly triggers talk, nod, wave, or shy
   - actions use existing ATRI parameters, not motion3.json playback
4. added a shake gesture:
   - deliberate up/down IMU shake triggers wave
   - active touch disables shake detection
   - current action must finish before shake can trigger another action
   - cooldown reduces accidental repeated triggers
```

## Current Interaction Rules

```text
touch pressed:
  touch gaze/head/body controls are active
  IMU state keeps smoothing
  IMU output weight is 0.0
  shake gesture detection is disabled

touch released:
  touch target decays toward neutral
  IMU output weight is 1.0
  shake gesture detection is enabled after cooldown

new touch press:
  random action from talk/nod/wave/shy

up/down IMU shake:
  wave action only
```

Current shake trigger:

```text
vertical trigger threshold: 0.42 normalized imu_y
reset threshold: 0.18 normalized imu_y
required alternations: 1
window: 2.0s
cooldown: 2.5s
```

This is intentionally easier than the first 1.3 attempt. If it becomes too
sensitive, raise `ATRI_SHAKE_TRIGGER_THRESHOLD` or require 2 alternations.

## Built-In Actions

The app does not embed `motion3.json` files yet. Actions are direct parameter
tracks layered over the existing touch/IMU parameter mapping.

```text
talk:
  ParamMouthOpenY, ParamMouthForm, ParamBrowLY, ParamBrowRY, ParamAngleZ

nod:
  ParamAngleY, ParamBodyAngleY, ParamEyeLOpen, ParamEyeROpen

wave:
  Param13, Param12, ParamBodyAngleZ, ParamMouthOpenY

shy:
  ParamCheek, ParamEyeLOpen, ParamEyeROpen, ParamMouthForm, ParamAngleZ
```

Action parameters reset to model defaults every frame before the current action
is layered on, so a finished action does not leave stale parameter values.

## Resource Use

```text
App binary: 0x1d9af0
Factory app partition: 0x400000
Free app partition space: 0x226510

ATRI.moc3: 492928 bytes
texture_00.rgb565: 524288 bytes
texture_00.a8: 262144 bytes
room_window_240x320.rgb565: 153600 bytes

runtime texture total: 786432 bytes
one 240x320 RGB565 canvas: 153600 bytes
two render canvases: 307200 bytes
one scratch buffer: 153600 bytes
```

## Validation

Host build and flash:

```text
ESP-IDF: v5.5.4 through scripts/esp-idf/export.sh
Build: idf.py build passed
Flash: idf.py -p /dev/ttyACM0 flash passed
Target: ESP32-S3 QFN56 rev v0.2
PSRAM: 8MB detected by previous hardware baseline
```

Latest build size check:

```text
openlive2d_esp32s3_touch_lcd_2_atri.bin binary size 0x1d9af0 bytes
Smallest app partition is 0x400000 bytes
0x226510 bytes free
```

## Known Limitations

```text
1. Built-in actions are parameter tracks, not full Cubism motion playback.
2. Shake detection uses normalized relative tilt, not a dedicated gesture
   classifier.
3. The software renderer remains the main performance bottleneck.
4. The current renderer still lacks full clipping/masking parity.
```

## Next Work

```text
1. Tune shake threshold on hardware after repeated handheld tests.
2. Add optional motion3.json asset packing and lightweight playback.
3. Optimize RGB565+A8 raster hot paths before adding heavier interaction logic.
4. Add serial log examples for tap action and shake action triggers once the
   accepted feel is finalized.
```
