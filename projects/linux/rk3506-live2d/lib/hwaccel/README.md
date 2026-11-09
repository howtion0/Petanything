# hwaccel

Hardware acceleration abstraction layer.

This directory is reserved for reusable acceleration interfaces and fallback implementations. It should make renderer backends able to use DMA2D, PXP, RGA, LVGL draw units, GPU2D, or software fallback without hard-coding a board.

## Proposed Layout

```text
hwaccel/
  api/         Public acceleration interfaces and capability descriptions.
  backends/
    software/   Portable CPU fallback.
    dma2d/      STM32 DMA2D-style reusable adapter.
    pxp/        NXP PXP-style reusable adapter.
    rga/        Rockchip RGA-style reusable adapter.
    lvgl_draw/  LVGL draw-unit-backed reusable adapter.
  tests/       Backend-independent tests and conformance checks.
```

## Boundary

`lib/hwaccel` owns reusable acceleration operations:

- fill rectangle
- blit
- alpha blend
- color convert
- premultiply/unpremultiply alpha
- affine textured triangle, if supported
- mask compose
- cache-friendly tile helpers

`drivers/accel2d` owns board-specific device setup and register/API access.

`renderers/*` choose whether to use `lib/hwaccel` for a given draw operation.
