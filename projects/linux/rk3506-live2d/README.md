# OpenLive2D SDK

English | [中文文档](docs/zh/README.md)

OpenLive2D SDK is an experimental, board-oriented Live2D runtime SDK for desktop, embedded Linux, RTOS, and MCU display products.

The goal is to make Live2D portable outside the normal desktop/mobile stack: a project should be able to choose its Core backend, renderer, display output, input device, board profile, and asset pipeline independently.

> Current release: **2.0 custom action authoring and ESP32 think action**
>
> This release keeps the proven 1.4 ESP32-S3 hardware baseline intact and adds
> the first custom-action authoring workflow:
>
> - Linux OpenGL reference viewer
> - Linux LVGL MVP viewer with bilinear texture filtering, lightweight edge smoothing, and render timing
> - 256/512/1024/2048 distilled LVGL sample resources
> - x86/Linux LVGL X11 simulator for a 240x240 ESP32-C3 round-screen profile
> - shared `common/renderers/lvgl` RGB565 textured mesh draw path
> - ESP-IDF components for the OpenLive2D core, LVGL renderer, and Waveshare board port
> - real ESP32-S3 ATRI touch example using `ATRI_lvgl_512`, full 240x320 RGB565 canvas, CST816 touch, QMI8658 IMU body sway, touch-priority input, tap/shake built-in actions, static room background, core0 peripheral/LCD submit tasks, and core1 LVGL/action/render work
> - browser action editor under `tools/action_editor`
> - native Linux action preview through `tools/action_editor/scripts/render_action_preview.py`
> - visible ESP32-S3 `think` tap action, forced on the first tap after reset and every fourth tap for hardware verification
>
> The SDK layout is intentionally broader than the implemented code so new boards and renderers can be added without reshaping the tree.

## What Works Now

```text
PurismCore-compatible open Core
  -> Cubism Native Framework layer
  -> OpenGL renderer
  -> Linux SDL/OpenGL example

PurismCore-compatible open Core
  -> lightweight software textured mesh path
  -> LVGL canvas
  -> Linux X11 visible LVGL MVP example

PurismCore-compatible open Core
  -> RGB565 software textured mesh path
  -> ESP-IDF board component
  -> ST7789T3 SPI LCD + CST816 touch
  -> Waveshare ESP32-S3-Touch-LCD-2 ATRI example

PurismCore-compatible open Core
  -> RGB565+A8 software textured mesh path
  -> ESP-IDF board component
  -> SH8601 QSPI AMOLED + FT3168 touch + QMI8658 IMU
  -> Waveshare ESP32-S3-Touch-AMOLED-1.8 ATRI example
```

The LVGL MVP currently supports:

- 256/512/1024/2048 distilled sample resources.
- RGB565 LVGL canvas output.
- Bilinear texture filtering.
- Lightweight model silhouette edge smoothing.
- Optimized software raster path for the Linux LVGL X11 target.
- Runtime render statistics for quick profiling.
- Mouse pointer input on X11.
- Simple gaze/head/body follow.
- Built-in action buttons: `idle`, `talk`, `wave`.
- Custom action-file preview with `--action-file`, used by the action editor
  native preview script.

The ESP32-S3 Touch LCD 2 example currently supports:

- ESP-IDF `5.5.4` through `scripts/esp-idf/export.sh`.
- ESP32-S3 at `240 MHz`, 8MB PSRAM at 80MHz, 16MB Flash.
- ST7789T3 240x320 RGB565 display over SPI.
- CST816D/CST816S capacitive touch over I2C.
- QMI8658 six-axis IMU over I2C.
- `ATRI_lvgl_512` embedded assets: `ATRI.moc3`, `texture_00.rgb565`, `texture_00.a8`, and `room_window_240x320.rgb565`.
- Full 240x320 render canvas, bilinear texture filtering, and a static room/window background.
- Queued core0 `esp_lcd_panel_draw_bitmap()` presentation with SPI DMA enabled on the bus.
- Touch-driven `ParamAngleX`, `ParamAngleY`, `ParamBodyAngleX`, `ParamEyeBallX`, and `ParamEyeBallY`.
- Cached 20ms QMI8658 samples with neutral-pose calibration and amplified body/head/eye sway mapping.
- Touch-priority interaction: touch masks IMU contribution while pressed, then IMU sway resumes after release.
- New touch presses trigger random lightweight built-in actions: `talk`, `nod`, `wave`, `shy`, `raise_left_hand`, `raise_right_hand`, `raise_both_hands`, or `think`.
- First tap after reset and every fourth tap force `think` so the action can be verified without waiting for random selection.
- Deliberate up/down IMU shake triggers the built-in `wave` action with a cooldown.
- Core0 handles QMI8658 sampling, CST816 touch polling, and LCD frame submission; core1 handles LVGL, action updates, and software rendering.

The ESP32-S3 Touch AMOLED 1.8 example currently supports:

- Waveshare ESP32-S3-Touch-AMOLED-1.8, 368x448 physical SH8601 QSPI AMOLED.
- Landscape logical display mode at `448x368`, rotated in the board driver.
- FT3168 touch over I2C and QMI8658 IMU over I2C.
- `ATRI_lvgl_512` embedded assets: `ATRI.moc3`, `texture_00.rgb565`, `texture_00.a8`, and `room_window_240x320.rgb565`.
- RGB565+A8 Live2D texture input, half-size internal render canvas, and nearest 2x scale-up to the full logical LCD frame.
- Full-screen cover/crop room background, not a solid fill.
- Upper-body ATRI framing tuned for the 1.8-inch landscape display.
- Core0 handles touch polling, IMU sampling, LVGL tick/task, and queued LCD submission; core1 handles Live2D model update and software rendering.
- IMU no longer drives head/body pose on this board. It drives clamped horizontal view placement, while touch still drives face/eye/body follow and tap actions.
- Runtime profiling logs include frame timing, estimated CPU1 render load, estimated CPU0 LCD-submit load, task stack high-water marks, internal SRAM, and PSRAM.

The action editor currently supports:

- Standalone browser UI at `tools/action_editor/index.html`.
- Shared editor UI files in `tools/action_editor/common/`.
- ATRI-specific parameter config and example actions under `tools/action_editor/models/atri/`.
- Exported `*.openlive2d_action.json` files with parameter tracks and keyframes.
- Native Linux preview through the real LVGL/X11 renderer.

Important limitation: the browser preview is an approximate HTML puppet. The
native renderer is the authoritative preview because it writes exported tracks
to the real `.moc3` parameters before `csmUpdateModel()`.

The OpenGL path is the visual reference. The LVGL software path is now proven on desktop and ESP32-S3 hardware, but still needs renderer work for clipping/masking parity and broader render comparison coverage.

## What This Is Not Yet

This is not a finished replacement for the official Live2D SDK. Version `2.0` is the current custom-action authoring snapshot. Version `1.4` remains the hardware baseline and does not contain the WebUI.

Missing or incomplete areas:

- SDK-native lightweight framework.
- Production-quality LVGL renderer.
- Hardware 2D acceleration backends.
- Additional STM32/RK/RV board builds.
- Motion, physics, expression, and full model setting support in the lightweight path.
- Data-driven ESP32 action playback from exported action JSON. ESP32 still uses
  built-in C action tables.
- Exact WebUI model preview parity with the native renderer.
- Automated render comparison gates.
- Official Core backend packaging.

## Directory Map

```text
openlive2dsdk/
  common/            Shared runtime layers: core, framework, renderers, display, contracts, samples.
  lib/               Reusable SDK libraries: hwaccel, math, raster, containers, memory, codecs.
  drivers/           Hardware helpers: touch, backlight, panel, storage, 2D acceleration.
  boards/            Board profiles and feature selection.
  ports/             OS/CPU/platform adaptation: Linux, STM32, ESP32, RTOS, bare-metal.
  modules/           Optional features: audio lip-sync, tracking, input, network.
  assets/            Example models and packaged/distilled assets.
  examples/          Target-specific example applications.
  tools/             Asset packing, probing, conversion, validation tools.
  tests/             Core, runtime, renderer, and portability tests.
  docs/              Architecture, porting, renderer, board, build, and asset documents.
  scripts/           Build and maintenance scripts.
  third_party/       Vendored dependencies when required.
```

## Build: OpenGL Reference

```bash
cmake --preset linux-x86_64-opengl_sdl
cmake --build --preset linux-x86_64-opengl_sdl
```

Run:

```bash
cd build/linux-x86_64/opengl_sdl/examples/linux_opengl/bin/OpenLive2DLinuxOpenGL
./OpenLive2DLinuxOpenGL ATRI
./OpenLive2DLinuxOpenGL lian
```

## Build: LVGL MVP

Headless smoke target:

```bash
cmake --preset linux-x86_64-lvgl_headless
cmake --build --preset linux-x86_64-lvgl_headless
./build/linux-x86_64/lvgl_headless/examples/linux_lvgl_headless/OpenLive2DLinuxLVGLHeadless
```

Visible X11 target:

```bash
cmake --preset linux-x86_64-lvgl_x11
cmake --build --preset linux-x86_64-lvgl_x11
./build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11 --model lian_lvgl_1024 --action idle
```

Useful LVGL example arguments:

```bash
--model ATRI_lvgl_1024
--model ATRI_lvgl_2048
--model ATRI_lvgl_512
--model ATRI_lvgl_256
--model lian_lvgl_1024
--model lian_lvgl_2048
--model lian_lvgl_512
--action idle
--action talk
--action wave
--filter nearest
--filter bilinear
--aa none
--aa edge-smooth
--update-ms 33
```

Default LVGL X11 quality settings are `--filter bilinear --aa edge-smooth --update-ms 33`.

The Linux LVGL X11 example prints software-renderer timing at exit:

```text
live2d_texture_format
live2d_texture_runtime_bytes
live2d_model_updates
live2d_render_avg_ms
live2d_render_max_ms
```

Use `--update-ms 100` to compare against the original `0.1` redraw cadence, or lower the interval for smoother host-side testing.

Local `0.2` validation on `lian_lvgl_1024`, `bilinear + edge-smooth`, 8 seconds:

```text
0.1 baseline, 100ms update: user CPU 4.456s, about 79 model updates
0.2 optimized, 100ms update: user CPU 1.503s, 79 model updates
0.2 optimized, 33ms update:  user CPU 3.927s, 209 model updates
```

Local `0.3` low-memory checks:

```text
ATRI_lvgl_256: rgb565+a8, 196608 runtime texture bytes, about 12.5MB Linux X11 RSS
ATRI_lvgl_512: rgb565+a8, 786432 runtime texture bytes, about 12.9MB Linux X11 RSS
esp32c3-round-240 profile: 240x240, nearest, no-aa, 200ms update, about 5.6MB Linux X11 RSS
```

ESP32-C3 1.28-inch round-screen simulation is separated into its own example:

```bash
cmake --preset linux-x86_64-lvgl_x11_esp32_sim
cmake --build --preset linux-x86_64-lvgl_x11_esp32_sim
./build/linux-x86_64/lvgl_x11_esp32_sim/examples/linux_lvgl_x11_esp32_sim/OpenLive2DLinuxLVGLX11ESP32Sim \
  --profile esp32c3-round-240
```

Profile defaults:

```text
window/canvas: 240x240
model: ATRI_lvgl_256
texture: RGB565+A8, 196608 runtime bytes
filter: nearest
edge-aa: none
update-ms: 200
round-mask: enabled
view: upper body
```

Linux host validation:

```text
lvgl_x11_frame_bytes: 115200
model updates: 40 / 8s
render avg: about 2.1-2.4ms
RSS sample: about 5.6MB
```

## Build: Waveshare ESP32-S3-Touch-LCD-2

```bash
cd openlive2dsdk
. scripts/esp-idf/export.sh
cd examples/esp32s3_touch_lcd_2_atri
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyACM0 flash monitor
```

Current verified hardware profile:

```text
model: ATRI_lvgl_512
texture: RGB565+A8, 786432 runtime texture bytes
canvas: 240x320 RGB565
filter: bilinear
background: static room/window RGB565 bitmap
edge-aa: disabled for bitmap background
view: upper body
CPU: 240 MHz
LCD submit: core0 queued esp_lcd_panel_draw_bitmap(), SPI DMA bus
IMU: QMI8658, cached 20ms samples, amplified body sway
interaction: touch priority, touch random actions including think, IMU shake wave action
task split: core0 peripherals/LCD submit, core1 LVGL/action/software render
2.0 action-test render period: 120ms
1.4 hardware-baseline render period: 300ms
```

Latest 2.0 build/flash sample on the real board:

```text
openlive2d_esp32s3_touch_lcd_2_atri.bin binary size 0x1da240 bytes
Smallest app partition is 0x400000 bytes
0x225dc0 bytes free
idf.py -p /dev/ttyACM0 flash passed
```

Latest 1.4 hardware-baseline monitor sample: no task watchdog in an 18s run; total average about
`258.3ms`, draw average about `229.4ms`, and core1 submit queue overhead about
`0.12ms`. The SPI DMA transfer still runs through the board LCD driver on
core0.

## Build: Waveshare ESP32-S3-Touch-AMOLED-1.8

```bash
cd openlive2dsdk
. scripts/esp-idf/export.sh
cd examples/esp32s3_touch_amoled_1_8_atri
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyACM0 flash monitor
```

Current verified hardware profile:

```text
model: ATRI_lvgl_512
texture: RGB565+A8, 786432 runtime texture bytes
physical LCD: 368x448 SH8601 QSPI AMOLED
logical LCD: 448x368 landscape, board-driver rotation
internal render canvas: 224x184 RGB565
display canvas: 448x368 RGB565, nearest 2x scale-up
filter: bilinear model sampling
background: room/window RGB565 bitmap, cover/crop to full screen
view: upper body, scale 1.89, center x driven by IMU, center y 0.71
CPU: 240 MHz
LCD submit: core0 queued SH8601 QSPI draw
IMU: QMI8658, cached 20ms samples, horizontal view placement with clamp
interaction: touch random actions including think, IMU shake wave action
task split: core0 peripherals/LCD submit/LVGL task, core1 Live2D model/action/software render
```

Latest monitor sample on the real board:

```text
CPU1 render estimate: 94%
CPU0 LCD submit estimate: 56%
render total average: about 197.7ms/frame
model average: about 23.5ms
draw average: about 160.3ms
scale/swap average: about 13.8ms
LCD submit average: about 117.7ms
SRAM free/min/largest: 244816 / 227596 / 184320 bytes
PSRAM free/min/largest: 6746644 / 6746644 / 6684672 bytes
render task stack high-water mark: 14964 words
LCD task stack high-water mark: 2756 words
```

The CPU percentages are lightweight estimates from task active time and frame
interval. Enable FreeRTOS runtime stats if exact scheduler-level CPU accounting
is required.

## ESP32-S3 Board Porting Rules

Keep the SDK structure stable when moving to another ESP32-S3 board:

- Add a new board under `boards/<board-name>/`; do not rewrite an existing board profile for different panel, touch, or IMU wiring.
- Put board-only ESP-IDF drivers and glue under `boards/<board-name>/esp-idf/components/`.
- Put product demos under `examples/<board-example>/`; examples may tune model framing, render scale, background composition, and interaction policy.
- Keep common renderer changes generic. The `view_center_x` option is renderer-level because horizontal placement is useful across boards; board pin maps and panel rotation are not.
- Keep assets in the example or shared `assets/` tree. Runtime MCU assets should be packed as `RGB565 + A8` where possible: `texture_00.rgb565`, `texture_00.a8`, plus any static background as raw RGB565.
- Keep generated ESP-IDF output out of git: `build/`, `managed_components/`, `sdkconfig`, and component cache files are local products. Commit `sdkconfig.defaults`, `partitions.csv`, `dependencies.lock`, source, docs, and runtime assets.
- Preserve the dual-core contract on ESP32-S3: CPU1 should do Live2D model update and software rasterization; CPU0 should handle touch/IMU polling, LVGL tick/task, and LCD submission.
- Treat resolution and orientation as board-driver concerns. The board driver should expose a logical frame size and hide physical panel rotation from the example.
- When changing display size, first reduce the internal render canvas before optimizing draw code. Full-screen software raster on ESP32-S3 is usually the bottleneck.
- Use runtime logs before guessing: compare `model_avg`, `draw_avg`, `swap_avg`, CPU0 LCD submit time, SRAM, PSRAM, and stack high-water marks.

Detailed Chinese handoff notes are in
[`docs/porting/esp32s3-board-porting-reference.zh.md`](docs/porting/esp32s3-board-porting-reference.zh.md).

## Asset Distillation Sizes

The current LVGL packaged models use the distilled texture resolution in the resource name:

```text
ATRI_lvgl_256    -> textures_256
ATRI_lvgl_512    -> textures_512
ATRI_lvgl_1024   -> textures_1024
ATRI_lvgl_2048   -> textures_2048
lian_lvgl_512    -> textures_512
lian_lvgl_1024   -> textures_1024
lian_lvgl_2048   -> textures_2048
```

Use this naming rule for the Python model distillation tool:

```text
<model>_lvgl_<texture_size>
```

`texture_size` is the maximum distilled texture edge in pixels. The current tested values are `256`, `512`, `1024`, and `2048`.

Current lightweight package checks:

```text
ATRI_lvgl_256 texture: about 37KB PNG, 192KB RGB565+A8 runtime
ATRI_lvgl_512 texture: about 103KB
lian_lvgl_512 texture: about 92KB
```

The 256/512 LVGL packages also include raw runtime textures:

```text
textures_<n>_rgb565a8/texture_00.rgb565
textures_<n>_rgb565a8/texture_00.a8
```

The LVGL X11 renderer loads `RGB565 + A8` first and falls back to PNG/RGBA8888 when raw files are not present. Core is unchanged; texture format conversion belongs to the asset pipeline and renderer.

Runtime texture memory:

```text
256 RGB565 + A8: 0.1875 MB
512 RGBA8888:    1.00 MB
512 RGB565 + A8: 0.75 MB
1024 RGBA8888:   4.00 MB
1024 RGB565+A8:  3.00 MB
```

Current checked low-memory asset parameters:

```text
ATRI_lvgl_256
  package: 1.8MB
  png texture: 36849 bytes
  rgb565: 131072 bytes
  a8: 65536 bytes
  runtime texture: 196608 bytes
  Linux X11 RSS sample: about 12.5MB

ATRI_lvgl_512
  package: 2.3MB
  png texture: 102881 bytes
  rgb565: 524288 bytes
  a8: 262144 bytes
  runtime texture: 786432 bytes
  Linux X11 RSS sample: about 12.9MB

lian_lvgl_512
  package: 2.7MB
  png texture: 92001 bytes
  rgb565: 524288 bytes
  a8: 262144 bytes
  runtime texture: 786432 bytes
  Linux X11 RSS sample: about 13.6MB
```

The visible LVGL X11 example renders the model into an RGB565 canvas of `840x520` pixels inside a `1280x720` X11 window. Board ports may choose a different canvas size, but the model package should still record the texture distillation size explicitly.

## Architecture

```text
Application / Example
  -> Framework Runtime
  -> Core API Compatibility
  -> Renderer Backend
  -> Display / GPU / Hardware Port
  -> Board Profile
```

Layer rules:

- Core does not know about LVGL, OpenGL, filesystems, windows, or boards.
- Framework owns model lifecycle and runtime behavior.
- Renderers own draw translation only.
- Display backends own pixels, panels, windows, and flush/input integration.
- Board profiles select features and memory/peripheral policy.
- Assets should be distilled before MCU or low-memory targets.

## Near-Term Roadmap

1. Split the LVGL MVP renderer out of the X11 example into `common/renderers/lvgl`.
2. Add Linux framebuffer/DRM display targets.
3. Add board profiles for RK3506, RV1106, ESP32-P4, and ESP32-S3.
4. Add an asset distillation pipeline for RGB565 textures and compact model packages.
5. Add render comparison tests against the OpenGL reference path.

## Documentation

- [Architecture Overview](docs/architecture/overview.md)
- [Source Layout](docs/architecture/source-layout.md)
- [Build Matrix](docs/build/build-matrix.md)
- [Board Model](docs/boards/board-model.md)
- [Porting Guide](docs/porting/porting-guide.md)
- [Renderer Guide](docs/renderers/renderer-guide.md)
- [Asset Policy](docs/assets/asset-policy.md)
- [2.0 Handoff](docs/development/openlive2d_sdk_handoff_2.0.md)
- [1.4 Handoff](docs/development/openlive2d_sdk_handoff_1.4.md)
- [1.3 Handoff](docs/development/openlive2d_sdk_handoff_1.3.md)
- [Development Paradigm](docs/development/development_paradigm.md)

Chinese:

- [中文文档入口](docs/zh/README.md)
- [架构总览](docs/zh/architecture/overview.md)
- [源码布局](docs/zh/architecture/source-layout.md)
- [构建矩阵](docs/zh/build/build-matrix.md)

## Version

```text
2.0
```

The `2.0` line adds custom-action authoring, native action preview, and the ESP32-S3 `think` action on top of the proven hardware path. The `v1.4` tag remains the hardware baseline: it has the core split and profiling work, but it does not include the WebUI. APIs and folder contracts can still change.
