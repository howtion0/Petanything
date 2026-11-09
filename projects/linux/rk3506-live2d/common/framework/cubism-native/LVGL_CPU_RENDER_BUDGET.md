# LVGL CPU Rendering Budget

Date: 2026-06-17

This document estimates memory and CPU pressure for a pure CPU + LVGL Live2D rendering path.

## Rendering Pipeline

```text
Cubism Core
  CPU updates model parameters and drawable vertices
        |
        v
Cubism Framework
  exposes drawables: vertices, UVs, indices, opacity, render order
        |
        v
Software Live2D Renderer
  rasterizes textured triangles on CPU
        |
        v
LVGL canvas / framebuffer
  presents the rendered pixel buffer
```

The expensive part is usually not Cubism Core. The expensive part is software rendering:

```text
triangle rasterization + texture sampling + alpha blending + mask handling
```

## Texture Memory

Assume decoded texture format is RGBA8888:

```text
texture_memory = width * height * 4 bytes
```

| Texture size | Memory per texture |
| ---: | ---: |
| 512 x 512 | 1 MB |
| 1024 x 1024 | 4 MB |
| 2048 x 2048 | 16 MB |
| 4096 x 4096 | 64 MB |
| 8192 x 8192 | 256 MB |

Current local models:

| Model | Texture | Texture memory |
| --- | ---: | ---: |
| ATRI | 4096 | about 64 MB |
| lian | 8192 | about 256 MB |

For LVGL CPU rendering, 8192 textures are not recommended.

## Framebuffer Memory

ARGB8888:

```text
framebuffer_memory = width * height * 4 bytes
```

| Output resolution | Single buffer | Double buffer |
| ---: | ---: | ---: |
| 320 x 240 | 0.3 MB | 0.6 MB |
| 480 x 272 | 0.5 MB | 1.0 MB |
| 800 x 480 | 1.5 MB | 3.0 MB |
| 1280 x 720 | 3.5 MB | 7.0 MB |
| 1920 x 1080 | 8.3 MB | 16.6 MB |

RGB565 halves the framebuffer size, but alpha blending usually still needs wider intermediate arithmetic.

## Total Memory Estimate

This includes decoded textures, framebuffer, model data, temporary buffers, and possible mask buffers.

| Model class | Texture | Suggested output | Rough total memory |
| --- | ---: | ---: | ---: |
| Low | 512 | 320x240 / 480x272 | 8-20 MB |
| Mid-low | 1024 | 480x272 / 800x480 | 20-50 MB |
| Mid | 2048 | 800x480 | 50-120 MB |
| High | 4096 | 800x480 / 720p | 120-250 MB |
| Ultra | 8192 | 720p+ | 300-600 MB |

## Frame Time Budget

| Target FPS | Max frame time |
| ---: | ---: |
| 60 FPS | 16.7 ms |
| 30 FPS | 33.3 ms |
| 24 FPS | 41.7 ms |
| 15 FPS | 66.7 ms |
| 10 FPS | 100 ms |

For a first pure CPU LVGL renderer, use 15 FPS as the initial target.

## Per-frame Cost Model

```text
frame_time =
  Cubism Core update
  + physics / expression / effect update
  + software triangle rasterization
  + texture sampling
  + alpha blending
  + LVGL flush
```

Approximate pressure:

```text
software_render_cost ~= covered_pixels * overdraw * blend_cost
```

Main cost drivers:

- Output resolution
- Drawable covered area
- Overdraw from transparent layered parts
- Mask count
- Texture size and cache misses
- Blend modes: normal, additive, multiply
- Offscreen rendering
- Memory bandwidth

## ARM CPU Estimate

Assumptions:

- 800x480 output
- normal alpha blend
- no complex masks
- 1024 or 2048 texture target
- software renderer is reasonably optimized

| CPU | Frequency | Rough expectation |
| --- | ---: | --- |
| Cortex-A7 single-core | 800 MHz - 1.2 GHz | Very tight. Use 512/1024 texture, 10-15 FPS. |
| Cortex-A53 single-core | 1.2 - 1.5 GHz | 1024 texture is possible, around 15 FPS. |
| Cortex-A53 quad-core | 1.2 - 1.5 GHz | 1024-2048 texture possible with tiled multithreading, 15-30 FPS. |
| Cortex-A55 quad-core | 1.8 - 2.0 GHz | 2048 texture is realistic, 30 FPS may be possible. |
| Cortex-A72 dual/quad-core | 1.5 - 2.0 GHz | 2048 should be stable; 4096 needs optimization. |
| Cortex-A76/A78 | 2.0 GHz+ | 4096 can be attempted; 8192 still not recommended for CPU rendering. |

## Time Estimate by Model Class

Assumptions:

- Cortex-A53 1.5 GHz single-core
- 800x480 output
- normal alpha blend
- no mask

| Texture/model class | Core update | Software render | Total | FPS |
| --- | ---: | ---: | ---: | ---: |
| 512 low | 1-3 ms | 10-25 ms | 12-30 ms | 30-60 |
| 1024 mid-low | 2-6 ms | 20-50 ms | 25-60 ms | 15-30 |
| 2048 mid | 4-10 ms | 40-100 ms | 50-120 ms | 8-20 |
| 4096 high | 6-15 ms | 80-200 ms | 100-230 ms | 4-10 |
| 8192 ultra | 10-25 ms | 150-400 ms | 180-450 ms | 2-5 |

On Cortex-A72/A76 class CPUs, expect roughly 2-5x better performance depending on cache, memory bandwidth, NEON usage, and thread scaling.

## CPU Core Count Scaling

Ideal scaling:

```text
performance ~= frequency * IPC * core_count * parallel_efficiency
```

Real scaling is lower:

```text
4 cores theoretical: 4x
4 cores practical: 2-3x
```

Reasons:

- LVGL itself is usually main-thread oriented.
- Memory bandwidth becomes the bottleneck.
- Texture sampling creates cache misses.
- Alpha blending writes to the same framebuffer.
- Tiling and synchronization have overhead.

Recommended multithreading method:

```text
split output framebuffer into tiles
render each tile on a worker thread
join workers
submit final buffer to LVGL
```

Example:

```text
800x480 framebuffer
4 worker threads
4 tiles of 800x120
```

## Recommended Quality Tiers

### Low

```text
texture: 1024 or lower
output: 480x272 or 800x480
FPS: 10-15
mask: disabled at first
blend: normal only
physics: optional/off
```

### Mid

```text
texture: 2048
output: 800x480
FPS: 15-30
mask: simple masks
blend: normal first, additive/multiply later
physics: enabled if budget allows
```

### High

```text
texture: 4096
output: 800x480 or 720p
FPS: 15-30
CPU: Cortex-A72/A76 class or better
renderer: NEON optimized, tiled multithreaded
```

### Not Recommended for CPU LVGL

```text
texture: 8192
output: 720p+
mask: many masks
blend: full feature set
CPU: low-end ARM
```

## Optimization Priority

1. Lower output resolution.
2. Lower texture size.
3. Reduce overdraw.
4. Disable or simplify masks.
5. Lower FPS target.
6. Use RGB565 output if acceptable.
7. Add NEON optimized blend/sampling.
8. Add tiled multithreaded rasterization.
9. Re-export a low-poly / low-mask model from Cubism Editor.

## Practical Starting Point

For the local ATRI/lian models, create low-tier exports first:

```text
texture: 1024 or 2048
output: 800x480
target FPS: 15
blend: normal alpha only
mask: disabled in first prototype
physics: disabled initially, enable after render budget is known
```

Then benchmark:

```text
Core update time
software render time
LVGL flush time
total frame time
peak memory
```

Use measured numbers to decide whether to enable masks, physics, higher texture size, or higher FPS.
