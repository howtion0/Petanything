# Source Layout

Each SDK layer isolates different implementations in subdirectories. Do not mix unrelated backends in one folder.

## Common

```text
common/
  core/        Core compatibility layer and Core backends.
  framework/   Live2D runtime implementations.
  renderers/   Renderer backends.
  display/     Display output backends.
  assets/       Shared asset access contracts.
  platform/     Shared platform-facing helper contracts.
  rendering/    Renderer-independent drawable and pixel contracts.
  samples/      Shared sample application code.
```

`common/` is SDK-owned shared runtime and contract code. It is not for third-party libraries and not for board-specific drivers.

OpenMV reference: `common/` is used for project-wide infrastructure such as allocation, buffers, mutexes, queues, CRC, profiling, and low-level helper abstractions. OpenLive2D should follow the same idea: common contracts and infrastructure, not concrete renderer or board code.

## Lib

```text
lib/
  cmake/        Lib-layer build fragments.
  hwaccel/      Hardware acceleration abstraction and reusable backend adapters.
  math/         SDK math helpers.
  raster/       Software rasterization, mask, and texture sampling helpers.
  containers/   SDK utility containers.
  memory/       Allocators, pools, arenas, and scratch buffers.
  codecs/       Image and asset decoder wrappers.
  vendor/       Thin SDK wrappers around vendor libraries.
```

`lib/` is for reusable implementation libraries. Hardware-specific setup still belongs in `drivers/` or `ports/`.

OpenMV reference: `lib/` contains reusable libraries such as `imlib`, `cmsis`, `tflm`, model libraries, and vendor libraries. OpenLive2D should use `lib/` for reusable implementation libraries such as `hwaccel`, math, containers, and future rasterization helpers.

Recommended sub-layout:

```text
lib/hwaccel/
  api/
  backends/
    software/
    dma2d/
    pxp/
    rga/
    lvgl_draw/
  tests/

lib/math/
  scalar/
  fixed/
  simd/
  tables/

lib/raster/
  core/
  software/
  mask/
  texture/
```

### Core

```text
common/core/
  include/      Core compatibility headers used by SDK code.
  purism/       Open-source default backend.
  official/     Optional official backend placeholder.
  test/         Deterministic test backend placeholder.
```

### Framework

```text
common/framework/
  cubism-native/      Reference framework imported from Cubism Native Framework.
  openlive2d-lite/    Future SDK-native lightweight runtime.
  adapters/           Compatibility adapters.
  loaders/            File, memory, flash, and packed asset loaders.
  runtime/            SDK-native runtime modules.
```

### Renderers

```text
common/renderers/
  opengl/      OpenGL renderer backend.
  lvgl/        LVGL renderer backend placeholder.
  software/    CPU framebuffer renderer placeholder.
  null/        No-output renderer placeholder.
```

The migrated OpenGL backend lives at:

```text
common/renderers/opengl/cubism-native/Rendering/OpenGL/
```

Framework keeps renderer abstractions only. Concrete rendering backends live under `common/renderers/`.

### Display

```text
common/display/
  sdl/
  fbdev/
  drm/
  lvgl/
  stm32_ltdc/
  esp_lcd/
  custom/
```

## Drivers

```text
drivers/
  touch/
  backlight/
  storage/
  accel2d/
  panel/
```

`drivers/accel2d` should expose concrete hardware setup and low-level access. `lib/hwaccel` should expose reusable acceleration operations above those drivers.

OpenMV reference: `drivers/` contains hardware-specific drivers and conditionally includes them from `drivers.mk` based on board/port feature flags. OpenLive2D should keep concrete DMA2D/RGA/PXP/display/touch access in `drivers/`, selected by board variants.

## Ports

```text
ports/
  linux/
  stm32/
  esp32/
  rtthread/
  zephyr/
  baremetal/
```

## Examples

```text
examples/
  linux_opengl/
  linux_lvgl_sdl/
  linux_fbdev/
  stm32_lcd/
  esp32_lcd/
  baremetal_null/
```

Each example should use public SDK layer targets instead of reaching across directory boundaries.
