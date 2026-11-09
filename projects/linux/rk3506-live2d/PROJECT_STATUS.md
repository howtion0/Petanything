# Project Status

Status: `2.0` custom action authoring snapshot. The `1.4` ESP32-S3 Touch LCD 2 hardware snapshot remains the clean hardware baseline without the WebUI.

This directory contains the first OpenLive2D SDK layout and the first two running host paths: OpenGL reference and LVGL MVP.

## Created

- SDK directory layout.
- Top-level README.
- SDK version marker.
- Architecture documents.
- Build option document.
- Board model document.
- Porting guide.
- Renderer guide.
- Asset policy.
- Directory README files.
- Initial board, renderer, display, port, and example placeholders.
- `common/core/purism`: PurismCore source backend.
- `common/core/include`: Cubism Core compatibility include layer.
- `common/framework/cubism-native`: reference framework runtime.
- `common/renderers/opengl/cubism-native`: OpenGL renderer backend moved out of framework.
- `examples/linux_opengl`: Linux OpenGL reference app.
- `common/display/lvgl`: LVGL display backend interface.
- `common/renderers/lvgl`: LVGL renderer backend interface and shared RGB565 software mesh draw path.
- `examples/linux_lvgl_headless`: LVGL smoke target.
- `examples/linux_lvgl_x11`: visible LVGL MVP with pointer input, action buttons, bilinear texture filtering, lightweight edge smoothing, render statistics, and an optimized software raster path.
- `examples/linux_lvgl_x11_esp32_sim`: x86/Linux LVGL X11 simulator for ESP32-style screen profiles.
- `common/renderers/lvgl`: shared RGB565 software mesh draw path used by both LVGL X11 examples.
- `boards/esp32c3-round-240`: ESP32-C3 class 240x240 round-screen profile scaffold.
- `boards/esp32p4`: ESP32-P4 class profile scaffold.
- `ports/esp-idf`: ESP-IDF platform port scaffold.
- `drivers/display/esp_lcd`: ESP-IDF LCD display driver scaffold.
- `boards/esp32s3-touch-lcd-2`: Waveshare ESP32-S3-Touch-LCD-2 board profile and ESP-IDF board component.
- `examples/esp32s3_touch_lcd_2_atri`: real ESP32-S3 ATRI Live2D + LVGL touch example.
- QMI8658 IMU service and amplified body/head/eye sway mapping for the ESP32-S3 ATRI example.
- Touch-priority interaction in the ESP32-S3 ATRI example: active touch masks IMU contribution while the cached IMU state continues updating.
- Lightweight built-in action layer for ESP32-S3 ATRI: touch-triggered random `talk`/`nod`/`wave`/`shy`/`raise_left_hand`/`raise_right_hand`/`raise_both_hands`, and up/down IMU shake-triggered `wave`.
- Visible `think` touch action for ESP32-S3 ATRI, forced on the first tap after reset and every fourth tap for hardware verification.
- ESP32-S3 peripheral split: QMI8658, CST816 touch polling, and queued ST7789T3 frame submits on core0; LVGL, model parameter updates, actions, and software rendering on core1.
- `tools/action_editor`: standalone browser action editor with shared UI files, ATRI-specific parameter/action folders, and native Linux LVGL/X11 preview helper.
- `scripts/esp-idf/export.sh`: SDK entry point for the verified ESP-IDF 5.5.4 environment.
- `assets/resources`: migrated sample resources.
- `tools/core_probe`: host-side Core probe.
- Top-level CMake presets for OpenGL and LVGL MVP targets.

## Current LVGL Asset Sizes

The current distilled LVGL sample resources use texture-size suffixes:

```text
ATRI_lvgl_256 -> textures_256
ATRI_lvgl_512 -> textures_512
ATRI_lvgl_1024 -> textures_1024
ATRI_lvgl_2048 -> textures_2048
lian_lvgl_512 -> textures_512
lian_lvgl_1024 -> textures_1024
lian_lvgl_2048 -> textures_2048
```

The Python model distillation tool should keep this rule:

```text
<model>_lvgl_<texture_size>
```

`texture_size` is the maximum distilled texture edge in pixels. The current LVGL X11 example canvas is `840x520` RGB565.

The 256/512 packages are intended as the first low-memory profiles for MCU and smaller embedded Linux experiments. They still copy `moc3` unchanged; only the runtime package contents and PNG texture edge are reduced.

The 256/512 packages now include renderer-ready raw textures:

```text
textures_<n>_rgb565a8/texture_00.rgb565
textures_<n>_rgb565a8/texture_00.a8
```

Core remains independent of texture storage. The renderer consumes RGB565 color plus A8 alpha and blends into the RGB565 LVGL canvas.

## Current ESP32-S3 Hardware Baseline

```text
board: Waveshare ESP32-S3-Touch-LCD-2
MCU: ESP32-S3R8, dual-core LX7, 240 MHz
PSRAM: 8MB octal PSRAM, 80MHz
Flash: 16MB
LCD: 2.0 inch ST7789T3 SPI, 240x320 RGB565
Touch: CST816D/CST816S I2C
Example: examples/esp32s3_touch_lcd_2_atri
Asset: ATRI_lvgl_512, RGB565+A8
Canvas: 240x320 RGB565
Quality: bilinear texture filter, static room/window RGB565 background
View: upper body, ATRI_VIEW_SCALE=1.55, ATRI_VIEW_CENTER_Y=0.68
Motion: CST816 touch priority, QMI8658 cached IMU body sway, touch random actions including think, and IMU shake wave action
Task split: core0 peripherals/LCD submit, core1 LVGL/action/software render
Render period: 120ms for 2.0 action testing; 1.4 hardware baseline used 300ms
IMU tilt full scale: about 3.5 degrees from neutral
Shake trigger threshold: 0.34 normalized imu_y
Custom action tooling: browser action editor plus Linux native action preview
```

Latest real-board validation:

```text
ESP-IDF: v5.5.4 through scripts/esp-idf/export.sh
App binary: 0x1da240
Factory app partition: 0x400000
Free app partition space: 0x225dc0
CPU log: 240000000 Hz
Touch log: CST816S IC id 182, press/release coordinates verified
IMU log: QMI8658 ready, cached samples verified
Asset log: moc=492928 rgb565=524288 a8=262144 bg=153600
Runtime log: initial render complete
Task validation: qmi8658/touch_poll/atri_lcd_cpu0 on core0, openlive2d_lvgl model/action/render path on core1
Stability validation: no task watchdog in 18s monitor sample
Perf baseline: 1.4 total_avg about 258.3ms, draw_avg about 229.4ms, submit_queue_avg about 0.12ms
Interaction validation: touch priority, touch random actions, forced think verification taps, and IMU shake wave action flashed to /dev/ttyACM0
```

The LCD submit path is now decoupled from the LVGL/render task through a core0
queue. The board SPI bus still uses `SPI_DMA_CH_AUTO`, and the remaining cost
is CPU software rasterization plus full-frame RGB565 byte swapping.

Current core use and bottleneck:

```text
                  ESP32-S3 dual core

core0 / PRO CPU                         core1 / APP CPU
-------------------------------         ---------------------------------
app_main initialization                  openlive2d_lvgl task
qmi8658 IMU sample every 20ms            touch/IMU/action parameter mapping
touch_poll CST816 sample every 16ms      csmUpdateModel
atri_lcd_cpu0 LCD submit queue           RGB565+A8 software raster
SPI DMA transaction owner                full-frame RGB565 byte-swap

Measured frame cost:
model update       about  17.4ms
software raster    about 229.4ms  <-- dominant bottleneck
byte-swap          about  11.4ms
core1 queue submit about   0.12ms
```

## Not Yet Added

- SDK-native lightweight framework implementation.
- Production-quality LVGL renderer implementation.
- Shared software renderer cleanup beyond the first LVGL RGB565 mesh draw path.
- Display backend implementations.
- Board build fragments.
- More ESP-IDF board integrations beyond the verified Waveshare ESP32-S3 path.
- Exact browser action-preview parity with the native Live2D renderer.
- Build-time converter from `*.openlive2d_action.json` to ESP32 C action tables.
- Automated tests beyond the migrated Core probe and LVGL smoke path.
- Hardware acceleration drivers.
- MCU/embedded Linux board bring-up.

## Next Decision

Current proven targets:

```text
linux-x86_64 + purism + opengl + sdl
linux-x86_64 + purism + lvgl + x11/headless
linux-x86_64 + purism + lvgl + x11_esp32_sim esp32c3-round-240
esp32c3-round-240 + purism + lvgl_soft + esp_lcd + esp-idf (profile scaffold)
esp32p4 + purism + lvgl_soft + esp_lcd + esp-idf (profile scaffold)
esp32s3-touch-lcd-2 + purism + lvgl + esp_lcd + esp-idf (verified hardware)
```

Current LVGL X11 optimization evidence:

```text
lian_lvgl_1024 0.1 baseline at 100ms update: user CPU 4.456s / 8s
lian_lvgl_1024 optimized at 100ms update:    user CPU 1.503s / 8s
lian_lvgl_1024 optimized at 33ms update:     209 model updates / 8s
ATRI_lvgl_512 optimized at 33ms update:      143 model updates / 6s
lian_lvgl_512 optimized at 33ms update:      147 model updates / 6s
ATRI_lvgl_512 RGB565+A8 runtime bytes:       786432
lian_lvgl_512 RGB565+A8 runtime bytes:       786432
ATRI_lvgl_256 RGB565+A8 runtime bytes:       196608
ATRI_lvgl_256 Linux X11 RSS sample:          about 12.5MB
esp32c3-round-240 frame bytes:               115200
esp32c3-round-240 Linux X11 RSS sample:      about 5.6MB
esp32c3-round-240 render avg:                about 2.1-2.4ms
0.5 desktop LVGL 5s run:                     125 updates, render avg 15.233ms
0.5 esp32c3 round 5s run:                    25 updates, render avg 9.008ms
1.2 esp32s3 touch lcd 2 run:                 total avg 212.7ms, submit avg 3.28ms
1.4 esp32s3 core split run:                  total avg 258.3ms, submit_queue avg 0.12ms
```

Next implementation decisions:

```text
optimize shared LVGL/software renderer hot paths for ESP32-S3
linux framebuffer/DRM display backend
next hardware targets: ESP32-P4, STM32, RK3506, or RV1106
```

The OpenGL path remains the visual reference. The LVGL path is the portability MVP.
