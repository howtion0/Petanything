# OpenLive2D SDK 1.1 Handoff

This document records the ESP32-S3 Touch LCD 2 visual/background and profiling
update built on top of the 1.0 hardware bring-up.

## Release

```text
version: 1.1
date: 2026-06-19
board: Waveshare ESP32-S3-Touch-LCD-2
example: examples/esp32s3_touch_lcd_2_atri
base: v1.0 ESP32-S3 Touch LCD 2 bring-up
```

## What Changed

```text
1. added dual-core software raster split for the ESP32-S3 ATRI example;
2. added renderer APIs for row/rectangle drawing and a separate finish pass;
3. added static RGB565 bitmap backgrounds to the LVGL renderer options;
4. embedded a 240x320 room background:
   - pink wall
   - floor-to-ceiling window
   - sky and grass outside
   - wood floor
5. disabled edge-smooth for bitmap backgrounds because the old smoothing pass
   assumes one flat background color;
6. split runtime performance logging into model, draw, finish, byte-swap, and
   LCD submit costs.
```

## Accepted Visual Profile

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
```

The 512/full-resolution ATRI profile remains the visual baseline. The
background is a static embedded bitmap, not a Live2D drawable.

## Data Flow

```text
Flash app image
  |-- embedded ATRI.moc3
  |-- embedded texture_00.rgb565
  |-- embedded texture_00.a8
  `-- embedded room_window_240x320.rgb565
  |
  v
app_main()
  |
  |-- board init
  |     |-- SPI2 + ST7789T3 panel
  |     |-- I2C + CST816 touch
  |     |-- LVGL tick/task/input
  |     `-- backlight PWM
  |
  |-- copy MOC from flash mapping to aligned PSRAM buffer
  |-- csmHasMocConsistency()
  |-- csmReviveMocInPlace()
  |-- allocate model memory in PSRAM-capable heap
  |-- allocate two 240x320 RGB565 render canvases in PSRAM
  |-- allocate one 240x320 RGB565 scratch buffer in PSRAM
  |-- start atri_render_cpu0 worker on CPU0
  |
  v
render timer loop on LVGL task / CPU1
  |
  |-- read CST816 touch state
  |-- map touch to Live2D parameters
  |-- csmUpdateModel()
  |-- CPU0 draws rows 0..159
  |     |-- memcpy matching background rows into canvas
  |     `-- rasterize ordered Live2D drawables clipped to top half
  |-- CPU1 draws rows 160..319
  |     |-- memcpy matching background rows into canvas
  |     `-- rasterize ordered Live2D drawables clipped to bottom half
  |-- finish pass; currently no edge-smooth and no round mask
  |-- byte-swap RGB565 for LCD bus
  |
  v
esp_lcd_panel_draw_bitmap()
  |
  v
SPI DMA transfer
  |
  v
ST7789T3 LCD
```

## Static Background Cost

The fixed background is not redrawn through Live2D. Each render region copies
its part of the embedded 240x320 RGB565 bitmap into the canvas before alpha
blending the model.

```text
background raw size: 153600 bytes
copy path: row memcpy from flash-mapped app image into PSRAM canvas
compute cost: memory bandwidth, not triangle sampling or alpha math
```

This is not zero cost, but it is small compared with the software rasterizer.
The main bottleneck remains `draw_avg`, which includes texture sampling,
triangle coverage, alpha blending, and repeated drawable traversal per split.

## Resource Use

```text
App binary: 0x1d8690
Factory app partition: 0x400000
Free app partition space: 0x227970

ATRI.moc3: 492928 bytes
texture_00.rgb565: 524288 bytes
texture_00.a8: 262144 bytes
room_window_240x320.rgb565: 153600 bytes

runtime texture total: 786432 bytes
one 240x320 RGB565 canvas: 153600 bytes
two render canvases: 307200 bytes
one scratch buffer: 153600 bytes
model memory: 138720 bytes
render worker stack: 8192 bytes
main task stack: 16384 bytes
```

## Verified Monitor Log

```text
cpu_start: cpu freq: 240000000 Hz
esp_psram: Found 8MB PSRAM device
esp_psram: Speed: 80MHz
openlive2d_board: initialize SPI LCD bus
openlive2d_board: initialize CST816D/CST816S touch over I2C
CST816S: IC id: 182
openlive2d_atri: ATRI assets: moc=492928 rgb565=524288 a8=262144 bg=153600
openlive2d_atri: MOC consistency passed
openlive2d_atri: MOC revived
openlive2d_atri: model memory size=138720
openlive2d_atri: model initialized
openlive2d_atri: canvas buffers allocated
openlive2d_atri: dual-core render worker ready
openlive2d_atri: ATRI runtime ready
openlive2d_atri: initial render complete
openlive2d_atri: perf frames=60 total_avg=210091 us model_avg=15782 us draw_avg=182698 us finish_avg=7 us swap_avg=11591 us submit_avg=3274 us
```

## CPU Split

```text
CPU0: atri_render_cpu0 task, pinned to core 0, draws rows 0..159
CPU1: LVGL/render timer task, draws rows 160..319 and submits LCD frame
single-core tail: finish pass, RGB565 byte swap, LCD submit
```

The renderer preserves drawable order by drawing the full ordered drawable list
inside each row range. This keeps alpha composition correct because the two
cores write disjoint y ranges. The cost is repeated drawable scanning and
sorting on both cores.

Measured before the bitmap-background change on the same board and accepted
512/full-resolution visual profile:

```text
single-core 1.0 baseline: render_avg about 252ms, submit_avg about 3.27ms
dual-core row split 160/160: render_avg about 206.6ms, submit_avg about 3.27ms
dual-core column split 120/120: render_avg about 212.8ms, submit_avg about 3.27ms
dual-core row split 120/200: render_avg about 229.1ms, submit_avg about 3.27ms
```

The 160/160 row split remains the current measured best. The earlier column
split did not win, likely because drawables cross the center line and increase
repeated triangle setup/cache pressure.

## Build

```bash
cd openlive2dsdk
. scripts/esp-idf/export.sh
cd examples/esp32s3_touch_lcd_2_atri
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyACM0 flash monitor
```

`third_party/esp-idf` remains a local ignored ESP-IDF 5.5.4 tree. Do not commit
the full ESP-IDF directory unless the repository is intentionally changed to a
submodule or separate vendor mirror.

## Next Speed Work

```text
1. reduce full-frame byte-swap cost; current swap_avg is about 11.6ms/frame;
2. specialize RGB565+A8 bilinear sampling and alpha blending for Xtensa LX7;
3. avoid repeated drawable scanning/sorting for each split region;
4. consider copying the static background once into PSRAM if flash cache
   bandwidth becomes measurable under heavier assets;
5. profile covered-pixel counts per drawable to choose better split boundaries;
6. evaluate dirty rectangles only after the full-frame path is stable.
```
