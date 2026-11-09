# OpenLive2D SDK 0.5 Handoff

This document records the current SDK state after the 0.5 development pass.

## Repository

```text
path: /run/media/howtion/thinkplus/live2d/openlive2dsdk
remote: git@github.com:howtio/openlive2dsdk.git
release tag: v0.5
previous documented release: 0.4
```

## Release Focus

`v0.5` keeps the 0.4 host paths and starts moving the LVGL software renderer
out of examples and into `common/renderers/lvgl`.

The release also adds board and platform scaffolds for the first ESP32 targets:

```text
boards/esp32c3-round-240/
boards/esp32p4/
ports/esp-idf/
drivers/display/esp_lcd/
```

## Shared LVGL Renderer

New shared renderer files:

```text
common/renderers/lvgl/include/openlive2d/renderers/lvgl_renderer.h
common/renderers/lvgl/src/lvgl_renderer.c
```

The current shared draw entry point is:

```text
openlive2d_lvgl_renderer_draw_model_rgb565
```

It owns:

```text
RGB565 canvas clear/blend
RGB565+A8 and RGBA8888 texture sampling
nearest and bilinear filtering
textured triangle rasterization
render-order sorting
edge smoothing
round-screen masking
model-to-canvas scale and vertical crop
```

The current users are:

```text
examples/linux_lvgl_x11/
examples/linux_lvgl_x11_esp32_sim/
```

## Verified Commands

```bash
cmake --build --preset linux-x86_64-lvgl_x11 -j2
cmake --build --preset linux-x86_64-lvgl_x11_esp32_sim -j2
./build/linux-x86_64/lvgl_x11/examples/linux_lvgl_x11/OpenLive2DLinuxLVGLX11 \
  --model ATRI_lvgl_512 --action idle --seconds 5
./build/linux-x86_64/lvgl_x11_esp32_sim/examples/linux_lvgl_x11_esp32_sim/OpenLive2DLinuxLVGLX11ESP32Sim \
  --profile esp32c3-round-240 --seconds 5
git diff --check
```

Observed output:

```text
linux_lvgl_x11 ATRI_lvgl_512:
  model updates: 125 / 5s
  render avg: 15.233ms
  render max: 25.673ms

linux_lvgl_x11_esp32_sim esp32c3-round-240:
  model updates: 25 / 5s
  render avg: 9.008ms
  render max: 13.479ms
```

## Known Limits

The shared renderer is still MVP quality. Remaining renderer work:

```text
remove now-unused example-local renderer helper functions
add visual/render comparison tests against OpenGL
implement Cubism clipping/mask parity
implement multiply/screen color parity
support multi-texture models
split reusable raster pieces into lib/raster if they become renderer-neutral
```

Board and platform work still pending:

```text
ESP-IDF CMake/project glue
esp_lcd panel implementation
board-selected draw buffer and asset layout wiring
hardware bring-up on ESP32-C3 round 240 or ESP32-P4
```
