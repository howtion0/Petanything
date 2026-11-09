# OpenLive2D SDK 1.0 Handoff

This document records the accepted ESP32-S3 Touch LCD 2 hardware build.

## Release

```text
version: 1.0
date: 2026-06-19
board: Waveshare ESP32-S3-Touch-LCD-2
example: examples/esp32s3_touch_lcd_2_atri
```

## Hardware

```text
MCU: ESP32-S3R8, dual-core Xtensa LX7, 240 MHz
SRAM: 512 KB
PSRAM: 8 MB octal PSRAM, 80 MHz
Flash: 16 MB external Flash
LCD: 2.0 inch IPS, ST7789T3, SPI, 240x320, RGB565
Touch: CST816D/CST816S, I2C
USB: Type-C USB-Serial/JTAG
Other board devices: QMI8658 IMU, Micro SD, battery connector/ADC, camera connector
```

## Accepted Visual Profile

```text
model package: ATRI_lvgl_512
texture format: RGB565 + A8
texture size: 512x512
render canvas: 240x320 RGB565
filter: bilinear
edge AA: edge-smooth
view: upper body
ATRI_VIEW_SCALE=1.55
ATRI_VIEW_CENTER_Y=0.68
```

The previous low-resolution/256-texture attempt was faster but too blurry on
the real display. Keep this 512/full-resolution profile as the visual baseline.

## Data Flow

```text
Flash app image
  |-- embedded ATRI.moc3
  |-- embedded texture_00.rgb565
  |-- embedded texture_00.a8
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
  |
  v
render timer loop
  |
  |-- read CST816 touch state
  |-- map touch to Live2D parameters
  |-- update Live2D model
  |-- software rasterize drawables into RGB565 canvas
  |     |-- sample RGB565 + A8 texture
  |     |-- blend into RGB565 canvas
  |     `-- edge-smooth pass uses scratch buffer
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

## Flash, PSRAM, SRAM

The app image lives in external Flash and is memory-mapped by ESP-IDF. Code is
normally executed through the ESP32-S3 instruction cache from Flash. The MOC
binary is embedded in the app image, then copied into an aligned PSRAM-capable
buffer before `csmHasMocConsistency()` and `csmReviveMocInPlace()`, because the
core requires proper MOC alignment and mutates the revived MOC in place.

The textures stay as embedded app-image data and are read by the renderer as
raw `RGB565 + A8` arrays. They are not converted to RGBA8888 at runtime. Model
memory, canvases, and scratch are allocated from PSRAM-capable heaps to avoid
exhausting internal SRAM.

Internal SRAM remains important for stacks, ESP-IDF driver state, DMA
descriptors, caches, and small runtime allocations. The current example keeps
large Live2D buffers out of internal SRAM.

## DMA Status

LCD SPI DMA is enabled at the bus level:

```text
spi_bus_initialize(..., SPI_DMA_CH_AUTO)
```

The application submits full RGB565 frames directly through:

```text
esp_lcd_panel_draw_bitmap()
```

The measured submit cost is about `3.27 ms/frame`, so LCD transfer is not the
dominant bottleneck. Current speed work should focus on the CPU software
rasterizer, texture sampling, blending, and edge-smooth pass.

## Resource Use

```text
App binary: 0x1b27c0
Factory app partition: 0x400000
Free app partition space: 0x24d840

ATRI.moc3: 492928 bytes
texture_00.rgb565: 524288 bytes
texture_00.a8: 262144 bytes
runtime texture total: 786432 bytes

one 240x320 RGB565 canvas: 153600 bytes
two render canvases: 307200 bytes
one scratch buffer: 153600 bytes
model memory: 138720 bytes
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
openlive2d_atri: ATRI assets: moc=492928 rgb565=524288 a8=262144
openlive2d_atri: MOC consistency passed
openlive2d_atri: MOC revived
openlive2d_atri: model memory size=138720
openlive2d_atri: model initialized
openlive2d_atri: canvas buffers allocated
openlive2d_atri: ATRI runtime ready
openlive2d_atri: initial render complete
openlive2d_atri: touch press x=...
openlive2d_atri: touch release
openlive2d_atri: perf frames=150 render_avg=252054 us submit_avg=3267 us
```

## Build

```bash
cd openlive2dsdk
. scripts/esp-idf/export.sh
cd examples/esp32s3_touch_lcd_2_atri
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyACM0 flash monitor
```

`third_party/esp-idf` is a local ignored copy of the verified ESP-IDF 5.5.4
source. Do not commit the full ESP-IDF tree to the main SDK repository unless
the repository is intentionally converted to use a submodule or a separate
vendor mirror.

## Next Speed Work

Keep the accepted visual profile as the baseline while optimizing:

```text
1. specialize RGB565+A8 nearest/bilinear sampling paths;
2. reduce RGB565 unpack/pack and per-pixel function-call overhead;
3. optimize alpha blend math for Xtensa LX7;
4. reduce or make optional the edge-smooth pass;
5. avoid unnecessary full-frame byte-swap work if the LCD path can consume the renderer's native byte order;
6. profile dirty-rectangle rendering only after correctness is stable.
```
