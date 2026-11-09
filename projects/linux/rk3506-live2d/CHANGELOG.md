# Changelog

## 2.0 - Custom action authoring and ESP32 think action

### Added

- Standalone browser action editor under `tools/action_editor`.
- Shared action-editor UI files in `tools/action_editor/common`.
- ATRI-specific parameter config and example action files under
  `tools/action_editor/models/atri`.
- Native Linux preview helper:
  `tools/action_editor/scripts/render_action_preview.py`.
- Linux LVGL/X11 action-file playback through `--action-file`.
- ESP32-S3 ATRI `think` action in the tap action set.
- Hardware verification shortcut: first tap after reset and every fourth tap
  force `think`.
- `think.openlive2d_action.json` example action.
- 2.0 handoff document for custom-action tooling and the current WebUI/native
  preview mismatch.

### Changed

- The ESP32-S3 ATRI `think` action is intentionally visible: longer duration,
  lowered head, semi-closed eyes, mouth-form change, cheek value, body tilt,
  and hand pose.
- ESP32-S3 ATRI render period is temporarily reduced from `300ms` to `120ms`
  so short taps are easier to capture during action testing.

### Validation Notes

```text
Action preview:
tools/action_editor/scripts/render_action_preview.py \
  tools/action_editor/models/atri/examples/think.openlive2d_action.json \
  --seconds 2 --no-build

Preview evidence:
custom_action_name think
custom_action_duration_ms 2400
custom_action_tracks 8
custom_action_keys 33
live2d_model_updates 38

ESP32 flash target: /dev/ttyACM0
Flash: idf.py -p /dev/ttyACM0 flash passed
Commit: 3f0ec82 Make think action visible on ESP32
```

### Compatibility Notes

`v1.4` remains the ESP32-S3 hardware baseline and does not include the WebUI.
The WebUI and custom-action preview workflow start after `v1.4` and are part of
the 2.0 line.

## 1.4 - ESP32-S3 core0 peripheral split

### Changed

- ESP32-S3 ATRI now keeps peripheral-heavy work on core0:
  QMI8658 sampling, CST816 touch polling, and queued ST7789T3 RGB565 submits.
- LVGL and the ATRI model/action/render path now stay on core1. The old
  CPU0/CPU1 row-split renderer path was removed from this hardware example
  because CPU split did not improve the measured bottleneck and conflicted with
  the desired peripheral/core separation.
- CST816 touch reads now run in a core0 polling task and update a cached touch
  state. LVGL input and the ATRI interaction code read the cached state instead
  of doing I2C work on the LVGL task.
- Full-frame LCD submits are queued from the render path and executed by a
  core0 task. The SPI DMA setup remains unchanged.
- The ESP32-S3 ATRI render timer is now 300ms, matching the current software
  raster throughput and avoiding task-watchdog warnings caused by chasing
  impossible 66ms frames.
- IMU tilt sensitivity is increased: about 3.5 degrees from neutral now reaches
  the normalized tilt range, and the shake trigger threshold is lowered to
  `0.34`.
- Touch-triggered random actions now include explicit left-hand raise,
  right-hand raise, and both-hands raise actions in addition to talk, nod,
  wave, and shy.

### Validation Notes

```text
Board: Waveshare ESP32-S3-Touch-LCD-2
ESP-IDF: v5.5.4 through scripts/esp-idf/export.sh
Core0 tasks: qmi8658, touch_poll, atri_lcd_cpu0
Core1 tasks: openlive2d_lvgl model/action/render path
IMU tilt full scale: 3.5 degrees from neutral
Shake trigger threshold: 0.34 normalized imu_y
LCD DMA: unchanged, SPI bus still uses SPI_DMA_CH_AUTO
App binary: 0x1d9c80
Factory app partition: 0x400000
Free app partition space: 0x226380
Flash target: /dev/ttyACM0
Runtime: initial render complete, touch actions verified, no task WDT in 18s monitor sample
Perf: frames=30 total_avg=258264us, model_avg=17358us,
      draw_avg=229402us, finish_avg=8us, swap_avg=11358us,
      submit_queue_avg=120us, imu_samples=439
```

## 1.3 - ESP32-S3 touch priority and gesture actions

### Changed

- ESP32-S3 ATRI interaction now gives active touch input priority over QMI8658
  IMU sway. The app continues smoothing IMU state while the screen is pressed,
  but masks IMU contribution from the final Live2D parameters until release.
- ESP32-S3 ATRI touch presses now trigger a random lightweight built-in action
  layer: talk, nod, wave, or shy. These actions use existing model parameters
  and do not require embedded `motion3.json` assets.
- ESP32-S3 ATRI now triggers the built-in `wave` action after a deliberate
  up/down IMU shake gesture. The detector requires alternating vertical tilt,
  ignores active touch, and has a cooldown to avoid accidental triggers.

### Validation Notes

```text
Board: Waveshare ESP32-S3-Touch-LCD-2
ESP-IDF: v5.5.4 through scripts/esp-idf/export.sh
Interaction priority: touch masks IMU parameter contribution while pressed
Touch action: random talk/nod/wave/shy on new press
Shake action: wave on 1 up/down alternation within about 2.0s, then 2.5s cooldown
App binary: 0x1d9af0
Factory app partition: 0x400000
Free app partition space: 0x226510
Flash target: /dev/ttyACM0
```

## 1.2 - ESP32-S3 QMI8658 amplified body sway

### Added

- QMI8658 IMU board service for `ESP32-S3-Touch-LCD-2`, using the existing
  I2C bus and a cached background sampling task.
- `openlive2d_board_touch_lcd_2_get_imu()` for reading the latest accelerometer,
  gyroscope, and tilt-angle snapshot without blocking the render loop on I2C.
- IMU-driven body sway in the ESP32-S3 ATRI example. The app calibrates the
  first available IMU pose as neutral, then blends relative tilt and z-axis gyro
  into `ParamBodyAngleX` plus small head/eye offsets.
- I2C mutex protection shared by CST816 touch reads and QMI8658 sampling.
- IMU sample counters in ESP32 performance logs.
- IMU handoff document at
  `docs/development/openlive2d_sdk_handoff_imu.md`.
- 1.2 handoff document at
  `docs/development/openlive2d_sdk_handoff_1.2.md`.
- SDK development paradigm document at
  `docs/development/development_paradigm.md`.

### Changed

- Retuned the ESP32-S3 ATRI IMU mapping for a much more visible handheld
  motion profile.
- Reversed the vertical IMU mapping so up/down board tilt matches the displayed
  model direction.
- Increased tilt sensitivity from a conservative `/28` range to `/6`, so about
  six degrees of relative tilt can reach the clamped input range.
- Increased head/body/eye sway gains and gyro contribution for the accepted
  on-device 1.2 visual feel.
- Refreshed SDK docs to describe the current 1.2 hardware path and the
  handoff/development workflow.

### Validation Notes

```text
Board: Waveshare ESP32-S3-Touch-LCD-2
QMI8658: detected, initialized, and sampled in background
LCD DMA: unchanged, SPI bus still uses SPI_DMA_CH_AUTO
Touch: CST816S press/release logs verified while IMU sampling was active
App binary: 0x1d9250
Factory app partition: 0x400000
Free app partition space: 0x226db0
Perf: frames=60 total_avg=212663us, model_avg=16512us,
      draw_avg=184524us, finish_avg=7us, swap_avg=11606us,
      submit_avg=3283us, imu_samples=152,
      imu_x=-0.95, imu_y=0.97, head=(-45.4,-34.9), body=-111.0
```

## 1.1 - ESP32-S3 static room background and profiling

### Added

- Static `240x320` RGB565 room background for the ESP32-S3 ATRI example:
  pink wall, floor-to-ceiling window, sky/grass outside, and wood floor.
- Renderer support for optional `background_rgb565_pixels` bitmap backgrounds.
- Renderer entry points for drawing row/rectangle regions and running the
  finish pass separately.
- Dual-core row-split render path in `examples/esp32s3_touch_lcd_2_atri`.
- Detailed ESP32 runtime timing log fields: model, draw, finish, RGB565
  byte-swap, and LCD submit.
- 1.1 handoff document at
  `docs/development/openlive2d_sdk_handoff_1.1.md`.

### Changed

- The ESP32-S3 ATRI example now embeds `room_window_240x320.rgb565`.
- Bitmap-background mode disables edge-smooth because that pass assumes a flat
  single-color background.
- The current measured split is 160/160 rows:
  CPU0 draws rows `0..159`; the LVGL/render task draws rows `160..319`.

### Validation Notes

```text
Board: Waveshare ESP32-S3-Touch-LCD-2
ESP-IDF: v5.5.4 through scripts/esp-idf/export.sh
Chip: ESP32-S3 QFN56 rev v0.2
CPU: 240000000 Hz
PSRAM: 8MB octal, 80MHz
Flash: 16MB
Touch: CST816S detected, IC id 182
Asset: ATRI_lvgl_512, moc=492928, rgb565=524288, a8=262144, bg=153600
App binary: 0x1d8690
Factory app partition: 0x400000
Free app partition space: 0x227970
Perf: total_avg=210091us, model_avg=15782us, draw_avg=182698us,
      finish_avg=7us, swap_avg=11591us, submit_avg=3274us
```

## 1.0 - ESP32-S3 Touch LCD 2 hardware bring-up

### Added

- Waveshare `ESP32-S3-Touch-LCD-2` board profile with hardware notes for ESP32-S3R8, 8MB PSRAM, 16MB Flash, ST7789T3 SPI LCD, CST816D/CST816S I2C touch, QMI8658 IMU, Micro SD, battery ADC, camera connector, and backlight.
- ESP-IDF component wrappers for the Purism core and shared LVGL RGB565 renderer.
- ESP-IDF board component for ST7789T3 LCD init, CST816 touch init, LVGL tick/task/input, backlight, and direct RGB565 panel blit.
- Real hardware example `examples/esp32s3_touch_lcd_2_atri`.
- SDK-local ESP-IDF export entry point under `scripts/esp-idf/export.sh`.
- ESP32-ready ATRI binary asset path using distilled `ATRI_lvgl_512` `RGB565 + A8` textures.
- Documentation for model distillation, ESP32 resource sizing, data flow, flashing, monitoring, and runtime performance.

### Changed

- The ESP32-S3 ATRI example now uses the accepted high-quality profile:
  - `ATRI_TEXTURE_EDGE=512`.
  - Full `240x320` RGB565 render canvas.
  - Bilinear texture filtering.
  - Lightweight edge smoothing.
  - Upper-body framing with `ATRI_VIEW_SCALE=1.55` and `ATRI_VIEW_CENTER_Y=0.68`.
  - ESP32-S3 CPU configured at `240 MHz`.
- LCD presentation bypasses LVGL image invalidation and submits the rendered RGB565 frame directly through `esp_lcd_panel_draw_bitmap()`.
- SPI LCD bus is initialized with `SPI_DMA_CH_AUTO`; measured LCD submit time is about `3.27 ms/frame`, so the current bottleneck is CPU software rasterization.

### Validation Notes

```text
Board: Waveshare ESP32-S3-Touch-LCD-2
ESP-IDF: v5.5.4 through scripts/esp-idf/export.sh
Chip: ESP32-S3 QFN56 rev v0.2
CPU: 240000000 Hz
PSRAM: 8MB octal, 80MHz
Flash: 16MB
Touch: CST816S detected, IC id 182
Asset: ATRI_lvgl_512, moc=492928, rgb565=524288, a8=262144
App binary: 0x1b27c0
Factory app partition: 0x400000
Free app partition space: 0x24d840
Runtime: initial render complete, touch press/release coordinates verified
Perf: render_avg about 252 ms/frame, submit_avg about 3.27 ms/frame
```

## 0.5 - Board scaffolds and shared LVGL renderer

### Added

- Board profile scaffolding for `esp32c3-round-240`.
- Board profile scaffolding for `esp32p4`.
- `esp32c3-round-240/lvgl_soft` board config mirroring the 0.4 Linux X11
  simulation defaults.
- `ports/esp-idf` platform port placeholder.
- `drivers/display/esp_lcd` display driver placeholder.
- Shared `common/renderers/lvgl` RGB565 software mesh draw path used by both
  Linux LVGL X11 examples.
- Public LVGL renderer types for RGB565+A8 and RGBA8888 texture input, nearest
  and bilinear sampling, edge smoothing, round masks, and view crop settings.

### Changed

- Documented board-selected LVGL parameters for the ESP32-C3 round-screen path:
  canvas size, texture format, filter mode, edge AA, update interval, round mask,
  view crop, and LVGL draw-buffer stripe size.
- `examples/linux_lvgl_x11` and `examples/linux_lvgl_x11_esp32_sim` now call
  `openlive2d_lvgl_renderer_draw_model_rgb565` instead of carrying separate
  textured mesh draw loops.

### Validation Notes

```text
linux_lvgl_x11 ATRI_lvgl_512, 5s: 125 updates, render avg 15.233ms
linux_lvgl_x11_esp32_sim esp32c3-round-240, 5s: 25 updates, render avg 9.008ms
git diff --check: clean
```

## 0.4 - Separate ESP32 round-screen simulator

### Added

- New `examples/linux_lvgl_x11_esp32_sim` example for x86/Linux simulation of ESP32-style display profiles.
- New CMake option `OPENLIVE2D_BUILD_LINUX_LVGL_X11_ESP32_SIM`.
- New CMake preset `linux-x86_64-lvgl_x11_esp32_sim`.
- ESP32-C3 1.28-inch round-screen simulation profile:
  - `240x240` window/canvas.
  - `ATRI_lvgl_256`.
  - `RGB565+A8` texture.
  - `nearest` sampling.
  - `no-aa`.
  - `200ms` update interval.
  - circular mask.
  - upper-body view crop.
- Development handoff docs:
  - `docs/development/openlive2d_sdk_handoff_0.4.md`
  - `docs/development/openlive2d_sdk_handoff_0.4.rtf`

### Changed

- Kept `examples/linux_lvgl_x11` as the clean desktop LVGL viewer.
- Moved ESP32-style x86 simulation out of the normal desktop viewer path.
- Documented the simulator's memory and render parameters.

### Validation Notes

```text
linux_lvgl_x11 desktop viewer: builds and runs unchanged.
linux_lvgl_x11_esp32_sim: frame bytes 115200, nearest, no-aa, 200ms update.
esp32c3-round-240 upper-body view: render avg about 2.1-2.4ms, about 5.6MB Linux X11 RSS.
```

## 0.3 - RGB565+A8 runtime textures and ATRI 256 profile

### Added

- `ATRI_lvgl_256` low-memory resource package.
- RGB565+A8 raw files for `ATRI_lvgl_256`.
- Expanded tool documentation for raw texture layout, manifest fields, and memory estimates.
- Runtime texture parameters in docs:
  - package size.
  - PNG texture size.
  - RGB565 plane size.
  - A8 plane size.
  - runtime texture bytes.
  - Linux X11 RSS samples.

### Changed

- `model_distill` supports `--texture-format png|rgb565a8|both`.
- LVGL X11 loads RGB565+A8 raw textures first and falls back to PNG/RGBA8888.
- `ATRI_lvgl_512` and `lian_lvgl_512` manifests now include `runtime_textures` metadata.

### Validation Notes

```text
ATRI_lvgl_256: rgb565+a8, 196608 runtime texture bytes, about 12.5MB Linux X11 RSS
ATRI_lvgl_512: rgb565+a8, 786432 runtime texture bytes, about 12.9MB Linux X11 RSS
lian_lvgl_512: rgb565+a8, 786432 runtime texture bytes, about 13.6MB Linux X11 RSS
ATRI_lvgl_1024: rgba8888 fallback, 4194304 runtime texture bytes
```

## 0.2 - LVGL software renderer optimization and 512 model packages

### Added

- LVGL X11 runtime render statistics:
  - `live2d_model_updates`
  - `live2d_render_avg_ms`
  - `live2d_render_max_ms`
- `--update-ms <n>` option for choosing the model redraw interval. The default is now `33ms`.
- Lightweight 512 distilled LVGL sample resources:
  - `ATRI_lvgl_512`
  - `lian_lvgl_512`
- RGB565+A8 raw texture output in the model distillation tool.
- LVGL X11 runtime texture reporting:
  - `live2d_texture_format`
  - `live2d_texture_runtime_bytes`

### Changed

- Optimized the LVGL X11 software raster path:
  - incremental triangle edge evaluation instead of recomputing edge functions for every pixel.
  - integer RGB565 alpha blending instead of per-pixel RGB888 conversion.
  - faster bilinear sampler path.
  - sorted drawable list instead of render-order O(n²) scanning.
  - lower-frequency status label updates to avoid unnecessary LVGL invalidation.
  - `-O3 -ffast-math` for the Linux LVGL X11 host example target.
- Texture directory selection now follows the model name suffix, so `*_lvgl_512`, `*_lvgl_1024`, and `*_lvgl_2048` can run through the same example.
- LVGL X11 now loads `textures_<n>_rgb565a8/*.rgb565` + `*.a8` when present and falls back to PNG/RGBA8888 otherwise.

### Validation Notes

Local 8-second benchmark on `lian_lvgl_1024`, `bilinear + edge-smooth`:

```text
0.1 baseline, 100ms update: user CPU 4.456s, about 79 model updates
optimized, 100ms update:    user CPU 1.503s, 79 model updates
optimized, 33ms update:     user CPU 3.927s, 209 model updates
```

Same update cadence improved by about `2.96x`. The default mode now performs about `2.65x` more model updates than the 0.1 baseline while using less user CPU.

Local 6-second validation for the new 512 packages:

```text
ATRI_lvgl_512: 143 model updates, render avg 8.132ms
lian_lvgl_512: 147 model updates, render avg 10.916ms
ATRI_lvgl_512 RGB565+A8 runtime texture bytes: 786432
lian_lvgl_512 RGB565+A8 runtime texture bytes: 786432
```

## 0.1 - LVGL quality pass and model size metadata

This release keeps the SDK in MVP status, but improves the visible LVGL path enough to be useful for board bring-up comparisons.

### Added

- LVGL X11 software bilinear texture filtering.
- LVGL X11 lightweight model silhouette edge smoothing.
- Runtime switches for LVGL quality testing:
  - `--filter nearest`
  - `--filter bilinear`
  - `--aa none`
  - `--aa edge-smooth`
- Documented distilled model texture sizes for the Python asset pipeline:
  - `ATRI_lvgl_1024`
  - `ATRI_lvgl_2048`
  - `lian_lvgl_1024`
  - `lian_lvgl_2048`
- Documented the current LVGL X11 render canvas size: `840x520` RGB565 inside a `1280x720` window.

### Changed

- Default LVGL X11 quality mode is now `bilinear + edge-smooth`.
- README status now reflects the current LVGL MVP instead of the original `0.0` limitations.

### Validation Notes

Validated locally:

```bash
cmake --build --preset linux-x86_64-lvgl_x11 -j2
./build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11 --model ATRI_lvgl_1024 --action idle --seconds 12
./build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11 --model lian_lvgl_1024 --action idle --seconds 12
```

Observed LVGL X11 runtime output includes:

```text
live2d_filter bilinear
live2d_edge_aa edge-smooth
```

## 0.0 - First SDK MVP

This is the first public OpenLive2D SDK snapshot.

The release is intentionally marked `0.0`: it is a working SDK skeleton with two proven host paths, not a stable API release.

### Running Paths

- Linux OpenGL reference example.
- Linux LVGL headless smoke example.
- Linux LVGL X11 visible MVP example.

### Included

- Open PurismCore-compatible Core backend under `common/core/purism`.
- Cubism Native Framework layer under `common/framework/cubism-native`.
- OpenGL renderer path migrated into the SDK structure.
- LVGL display and renderer scaffolding.
- LVGL X11 MVP with:
  - RGB565 canvas output.
  - distilled `ATRI` and `lian` resources.
  - mouse pointer input.
  - simple gaze/head/body follow.
  - action buttons for `idle`, `talk`, and `wave`.
- Board-oriented SDK folders inspired by embedded SDK layouts:
  - `boards/`
  - `ports/`
  - `drivers/`
  - `common/`
  - `lib/`
  - `modules/`
  - `tools/`
  - `tests/`
  - `docs/`

### Known Limits

- The LVGL renderer is MVP quality and uses simple software textured triangle drawing.
- No bilinear filtering yet.
- No production anti-aliasing yet.
- No full Live2D masking/clipping parity yet in the LVGL path.
- Board targets such as ESP32-P4, ESP32-S3, RK3506, RV1106, STM32 are layout placeholders only.
- Hardware acceleration folders are planned extension points, not implemented drivers.

### Validation Notes

Validated locally:

```bash
cmake --build --preset linux-x86_64-opengl_sdl
cmake --build --preset linux-x86_64-lvgl_headless
cmake --build --preset linux-x86_64-lvgl_x11
```

The LVGL X11 MVP has been run with `lian_lvgl_1024` and action switching through the visible LVGL buttons.
