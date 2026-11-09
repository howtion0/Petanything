# OpenLive2D SDK 0.4 Handoff

This document records the current SDK state for the next Codex development
session. It focuses on what exists, what was verified, and where to continue.

## Repository

```text
path: /run/media/howtion/thinkplus/live2d/openlive2dsdk
remote: git@github.com:howtio/openlive2dsdk.git
current release tag: v0.4
previous released tag: v0.3
```

`v0.4` is the release that separates ESP32-style x86 simulation from the normal
desktop LVGL viewer.

## Current Worktree State

The x86/Linux ESP32 round-screen simulation example has been split out so the
original Linux LVGL X11 viewer stays clean.

Expected uncommitted changes at the time this document was written:

```text
modified:
  CMakeLists.txt
  CMakePresets.json
  README.md
  CHANGELOG.md
  PROJECT_STATUS.md
  docs/zh/README.md
  examples/README.md

new:
  examples/linux_lvgl_x11_esp32_sim/
  docs/development/openlive2d_sdk_handoff_0.4.md
  docs/development/openlive2d_sdk_handoff_0.4.rtf
```

Important intent: keep `examples/linux_lvgl_x11/` as the normal desktop LVGL
viewer. ESP32-style simulation belongs in `examples/linux_lvgl_x11_esp32_sim/`.

## SDK Layout

```text
common/
  core/include/                 Cubism Core compatibility headers.
  core/purism/                  Open PurismCore-compatible Core backend.
  framework/cubism-native/      Cubism Native Framework layer.
  renderers/opengl/             OpenGL reference renderer.
  renderers/lvgl/               LVGL renderer interface placeholder.
  display/lvgl/                 LVGL display interface.

examples/
  linux_opengl/                 Desktop OpenGL reference viewer.
  linux_lvgl_headless/          LVGL smoke target.
  linux_lvgl_x11/               Normal desktop LVGL X11 viewer.
  linux_lvgl_x11_esp32_sim/     x86/Linux simulator for ESP32-style screens.

tools/
  core_probe/                   Core geometry/drawable probe.
  model_distill/                Runtime resource distillation tool.

assets/resources/
  ATRI_lvgl_256/
  ATRI_lvgl_512/
  ATRI_lvgl_1024/
  ATRI_lvgl_2048/
  lian_lvgl_512/
  lian_lvgl_1024/
  lian_lvgl_2048/
```

## Core Boundary

Core was not changed for texture optimization.

Core owns:

```text
model update
parameters
drawable vertices
UVs
indices
opacity
render order
```

Renderer owns:

```text
texture storage format
texture sampling
alpha blending
RGB565 canvas output
round-screen clipping
display/backend integration
```

Do not put PNG, QOI, RGB565, A8, LVGL, PSRAM, or board-specific logic into Core.

## Released 0.3 Features

`v0.3` includes:

```text
ATRI_lvgl_256 low-memory resource package.
RGB565+A8 raw texture generation in model_distill.
LVGL X11 renderer loading RGB565+A8 first, PNG/RGBA8888 fallback second.
Runtime texture reporting:
  live2d_texture_format
  live2d_texture_runtime_bytes
Tool documentation for raw texture layout and manifest fields.
```

## Release 0.4 Features

`v0.4` includes:

```text
examples/linux_lvgl_x11_esp32_sim/
linux-x86_64-lvgl_x11_esp32_sim CMake preset
OpenLive2DLinuxLVGLX11ESP32Sim binary
esp32c3-round-240 profile
upper-body view crop for 240x240 round-screen readability
Word-readable handoff document
```

## Texture Formats

The model distillation tool supports:

```bash
--texture-format png
--texture-format rgb565a8
--texture-format both
```

`both` is the default.

RGB565+A8 output layout:

```text
textures_<n>_rgb565a8/texture_00.rgb565
  little-endian RGB565
  2 bytes per pixel
  row-major
  no file header

textures_<n>_rgb565a8/texture_00.a8
  alpha plane
  1 byte per pixel
  row-major
  no file header
```

Runtime memory:

```text
256 RGB565+A8:  196608 bytes
512 RGB565+A8:  786432 bytes
1024 RGB565+A8: 3145728 bytes
```

## Current Asset Parameters

```text
ATRI_lvgl_256
  package: 1.8MB
  png texture: 36849 bytes
  rgb565: 131072 bytes
  a8: 65536 bytes
  runtime texture: 196608 bytes
  Linux X11 RSS sample: about 12.5MB in desktop viewer

ATRI_lvgl_512
  package: 2.3MB
  png texture: 102881 bytes
  rgb565: 524288 bytes
  a8: 262144 bytes
  runtime texture: 786432 bytes
  Linux X11 RSS sample: about 12.9MB in desktop viewer

lian_lvgl_512
  package: 2.7MB
  png texture: 92001 bytes
  rgb565: 524288 bytes
  a8: 262144 bytes
  runtime texture: 786432 bytes
  Linux X11 RSS sample: about 13.6MB in desktop viewer
```

## Normal Desktop LVGL Viewer

Target:

```text
examples/linux_lvgl_x11/
binary: OpenLive2DLinuxLVGLX11
```

Build:

```bash
cmake --preset linux-x86_64-lvgl_x11
cmake --build --preset linux-x86_64-lvgl_x11 -j2
```

Run:

```bash
./build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11 \
  --model ATRI_lvgl_512 --action idle
```

Default desktop settings:

```text
window: 1280x720
model canvas: 840x520
filter: bilinear
edge-aa: edge-smooth
update-ms: 33
```

## ESP32-C3 Round 240 Simulation

Target:

```text
examples/linux_lvgl_x11_esp32_sim/
binary: OpenLive2DLinuxLVGLX11ESP32Sim
```

Purpose:

```text
x86/Linux simulation for an ESP32-C3 class target
1.28 inch round LCD
240x240 resolution
4MB PSRAM direction
```

Build preset:

```bash
cmake --preset linux-x86_64-lvgl_x11_esp32_sim
cmake --build --preset linux-x86_64-lvgl_x11_esp32_sim -j2
```

Expected run command:

```bash
./build/linux-x86_64/lvgl_x11_esp32_sim/examples/linux_lvgl_x11_esp32_sim/OpenLive2DLinuxLVGLX11ESP32Sim \
  --profile esp32c3-round-240
```

Profile defaults:

```text
window/canvas: 240x240
model: ATRI_lvgl_256
texture: RGB565+A8
filter: nearest
edge-aa: none
update-ms: 200
round-mask: enabled
view: upper body
view scale: 2.15x
view center-y: 0.70
```

Latest Linux simulation output:

```text
lvgl_x11_frame_bytes 115200
live2d_model ATRI_lvgl_256
live2d_filter nearest
live2d_texture_format rgb565+a8
live2d_texture_width 256
live2d_texture_height 256
live2d_texture_runtime_bytes 196608
live2d_edge_aa none
live2d_update_ms 200
live2d_model_updates 40 / 8s
live2d_render_avg_ms about 2.1-2.4ms
Linux X11 RSS sample about 5.6MB
```

Screenshot:

```text
/tmp/openlive2d_c3_round_240_upper.png
```

## ESP32-C3 Feasibility Notes

ESP32-C3 4MB PSRAM is possible only as an extreme MVP.

Suggested board profile:

```text
canvas: 240x240
model: ATRI_lvgl_256
texture: RGB565+A8
filter: nearest
edge-aa: none
update-ms: 200 or slower
LVGL draw buffer: small stripe buffer, for example 240x20 RGB565
```

Do not use on C3:

```text
bilinear by default
edge-smooth full buffer
512/1024 textures as default
large full-screen draw buffers
desktop UI side panels
```

Estimated ESP32-C3 runtime memory:

```text
texture 256 RGB565+A8: 192KB
canvas 240x240 RGB565: 112.5KB
LVGL stripe buffer 240x20 RGB565: 9.4KB
moc3: about 493KB
Core model buffer: needs board measurement, likely hundreds of KB to 1MB+
target total: roughly 2MB-3.5MB PSRAM if buffers are kept small
```

## Verified Commands

Run before committing future changes:

```bash
cmake --build --preset linux-x86_64-opengl_sdl -j2
cmake --build --preset linux-x86_64-lvgl_headless -j2
cmake --build --preset linux-x86_64-lvgl_x11 -j2
PYTHONPATH=tools/model_distill python3 -m pytest tools/model_distill/tests
git diff --check
```

For ESP32 simulation after the split:

```bash
cmake --build --preset linux-x86_64-lvgl_x11_esp32_sim -j2
./build/linux-x86_64/lvgl_x11_esp32_sim/examples/linux_lvgl_x11_esp32_sim/OpenLive2DLinuxLVGLX11ESP32Sim \
  --profile esp32c3-round-240 --seconds 8
```

## Next Steps

1. Keep `linux_lvgl_x11` as the clean desktop demo.
2. Move shared software renderer code from examples into `common/renderers/lvgl/software`.
3. Add board profiles:
   - `boards/esp32c3-round-240`
   - `boards/esp32p4`
4. Add ESP-IDF port scaffolding:
   - `ports/esp-idf`
   - `drivers/display/esp_lcd`
5. Make canvas size, draw buffer size, AA, filter, and update rate board-selected.
6. Add a render/memory comparison test for:
   - desktop viewer
   - esp32c3 round 240 simulation

## Follow-up Session Notes

Board and ESP-IDF scaffolding has been started after this handoff:

```text
boards/esp32c3-round-240/
boards/esp32p4/
ports/esp-idf/
drivers/display/esp_lcd/
```

`boards/esp32c3-round-240/variants/lvgl_soft/board.config.md` now records the
240x240 simulation defaults as board-selected options. Real ESP-IDF build glue
and shared LVGL/software renderer extraction are still pending.

Shared LVGL/software renderer extraction has now started:

```text
common/renderers/lvgl/include/openlive2d/renderers/lvgl_renderer.h
common/renderers/lvgl/src/lvgl_renderer.c
```

The shared renderer now owns the RGB565 canvas clear/blend path, RGB565+A8 and
RGBA8888 sampling, textured triangle rasterization, edge smoothing, round mask,
render-order sorting, and model-to-canvas fit/crop options. Both
`examples/linux_lvgl_x11/` and `examples/linux_lvgl_x11_esp32_sim/` call
`openlive2d_lvgl_renderer_draw_model_rgb565`.

Remaining cleanup: delete the now-unused example-local static renderer helpers
after another visual comparison pass.
