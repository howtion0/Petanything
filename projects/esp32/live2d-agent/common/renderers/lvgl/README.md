# LVGL Renderer

LVGL rendering path.

Two modes should be considered:

1. Live2D renders into an LVGL-owned canvas or image buffer.
2. Live2D renders through hardware/OpenGL while LVGL renders UI overlays.

This backend must document memory usage, pixel format, mask behavior, and blending limitations before MCU targets rely on it.

## Current Interface

The current code provides a small C interface for renderer profile validation,
memory estimation, and RGB565 software mesh drawing:

```text
include/openlive2d/renderers/lvgl_renderer.h
src/lvgl_renderer.c
```

`openlive2d_lvgl_renderer_draw_model_rgb565` consumes a `csmModel`, one
renderer-ready texture, draw options, an RGB565 canvas, and an optional RGB565
scratch buffer. It is used by:

```text
examples/linux_lvgl_x11
examples/linux_lvgl_x11_esp32_sim
```

The first shared draw path supports:

```text
RGB565 canvas output
RGBA8888 texture input
RGB565 + A8 texture input
nearest and bilinear texture sampling
source-over alpha blending into RGB565
lightweight background-edge smoothing
round-screen masking
view scale and vertical crop options
render-order sorting
```

Still missing for production parity:

```text
Cubism clipping/mask parity
multiply/screen color parity
multi-texture models
hardware 2D acceleration backends
automated render comparison against the OpenGL reference
```

For a 480x272 RGB565 target with one mask buffer and 1024 RGBA texture:

```text
texture: 4,194,304 bytes
canvas:    261,120 bytes
mask:      130,560 bytes
working: 4,585,984 bytes
```

For the current ESP32-C3 round-screen simulation profile:

```text
canvas: 240x240 RGB565, 115200 bytes
texture: ATRI_lvgl_256 RGB565+A8, 196608 bytes
filter: nearest
edge-aa: none
round-mask: enabled
```
