# OpenLive2D SDK 1.2 Handoff

This document records the ESP32-S3 Touch LCD 2 IMU feel update and the local
SDK/documentation cleanup for the 1.2 handoff.

## Release

```text
version: 1.2
date: 2026-06-19
board: Waveshare ESP32-S3-Touch-LCD-2
example: examples/esp32s3_touch_lcd_2_atri
base: v1.1 static room background + QMI8658 IMU service
```

## What Changed

```text
1. kept the accepted 1.1 visual profile:
   - ATRI_lvgl_512
   - upper-body framing
   - pink room / window / grass / wood-floor RGB565 background
   - direct ST7789T3 full-frame submit through esp_lcd_panel_draw_bitmap()
2. fixed the vertical IMU direction:
   - imu_y now negates relative angle_x before mapping into Live2D controls
3. increased visible motion:
   - tilt normalization changed from /28 to /6
   - body X gain increased to 72 degrees
   - body Y gain increased to 45 degrees
   - head X/Y gains increased to 48/36 degrees
   - gyro body impulse gain increased to 0.30
4. kept IMU reads out of the render loop:
   - QMI8658 still samples in a background task
   - render path only reads the cached snapshot
5. expanded performance logs:
   - imu_x / imu_y
   - mapped head target
   - mapped body target
6. refreshed handoff/development documentation for the next developer.
```

## Current Visual Profile

```text
model package: ATRI_lvgl_512
texture format: RGB565 + A8
texture size: 512x512
render canvas: 240x320 RGB565
background: room_window_240x320.rgb565
filter: bilinear
edge AA: none for bitmap background
view: upper body
ATRI_VIEW_SCALE=1.55
ATRI_VIEW_CENTER_Y=0.68
motion: touch look + amplified QMI8658 body sway
```

## IMU Mapping

```text
neutral: first valid QMI8658 angle_x/angle_y sample
relative x: (angle_y - neutral_y) / 6
relative y: -(angle_x - neutral_x) / 6
clamp: -1..1
smoothing: x/y 0.40, gyro_z 0.28
```

Live2D parameter mapping:

```text
ParamAngleX:
  touch_x * 30 + imu_x * 48

ParamAngleY:
  -touch_y * 24 - imu_y * 36

ParamBodyAngleX:
  touch_x * 10 + imu_x * 72 + gyro_z * 0.30 - imu_y * 45

ParamEyeBallX:
  touch_x + imu_x * 0.20

ParamEyeBallY:
  -touch_y - imu_y * 0.16
```

The model clamps parameter values to the range reported by the Cubism Core, so
the large target values are intentional. They make small board movement visible
on a 2-inch screen even when the model's body parameter has limited visible
deformation.

## Data Flow

```text
QMI8658 IMU
  |
  v
I2C bus protected by board I2C mutex
  |
  v
qmi8658 task on CPU0, 20ms period
  |
  |-- read accel/gyro registers
  |-- compute g/dps and tilt angles
  `-- publish OpenLive2DBoardImuState snapshot
  |
  v
render loop
  |
  |-- read touch snapshot
  |-- read cached IMU snapshot
  |-- compute smoothed Live2D parameter targets
  |-- csmUpdateModel()
  |-- CPU0 draws top rows
  |-- CPU1 draws bottom rows
  |-- byte-swap RGB565 frame
  `-- esp_lcd_panel_draw_bitmap()
  |
  v
ST7789T3 LCD over SPI DMA
```

## Resource Use

```text
App binary: 0x1d9250
Factory app partition: 0x400000
Free app partition space: 0x226db0

ATRI.moc3: 492928 bytes
texture_00.rgb565: 524288 bytes
texture_00.a8: 262144 bytes
room_window_240x320.rgb565: 153600 bytes

runtime texture total: 786432 bytes
one 240x320 RGB565 canvas: 153600 bytes
two render canvases: 307200 bytes
one scratch buffer: 153600 bytes
model memory: 138720 bytes
QMI8658 task stack: 3072 bytes
```

## Verified Monitor Log

```text
cpu_start: cpu freq: 240000000 Hz
esp_psram: Found 8MB PSRAM device
esp_psram: Speed: 80MHz
openlive2d_board: initialize SPI LCD bus
openlive2d_board: initialize CST816D/CST816S touch over I2C
CST816S: IC id: 182
openlive2d_board: QMI8658 ready
openlive2d_atri: ATRI assets: moc=492928 rgb565=524288 a8=262144 bg=153600
openlive2d_atri: MOC consistency passed
openlive2d_atri: MOC revived
openlive2d_atri: model memory size=138720
openlive2d_atri: model initialized
openlive2d_atri: canvas buffers allocated
openlive2d_atri: dual-core render worker ready
openlive2d_atri: ATRI runtime ready
openlive2d_atri: imu ready ax=1.01g ay=-0.04g az=-0.26g angle_x=75.13 angle_y=-2.21
openlive2d_atri: initial render complete
openlive2d_atri: perf frames=60 total_avg=212663 us model_avg=16512 us draw_avg=184524 us finish_avg=7 us swap_avg=11606 us submit_avg=3283 us imu_samples=152 imu_x=-0.95 imu_y=0.97 head=(-45.4,-34.9) body=-111.0
```

## Build And Flash

```bash
cd openlive2dsdk
. scripts/esp-idf/export.sh
cd examples/esp32s3_touch_lcd_2_atri
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyACM0 flash
```

Monitor requires a real TTY:

```bash
idf.py -p /dev/ttyACM0 monitor
```

## Next Speed Work

```text
1. reduce full-frame RGB565 byte-swap cost; current swap_avg is about 11.6ms/frame;
2. specialize RGB565+A8 bilinear sampling and alpha blending for Xtensa LX7;
3. avoid repeated drawable scanning for each row-split region;
4. profile per-drawable covered pixels before changing split boundaries again;
5. only add more IMU-driven parameters after measuring model update cost.
```
