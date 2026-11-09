# 源码布局

SDK 的每一层都用子目录隔离不同实现。不要把不同 backend 或平台代码混在一个目录里。

## Common

```text
common/
  core/        Core 兼容层和 Core 后端。
  framework/   Live2D runtime 实现。
  renderers/   renderer 后端。
  display/     display 输出后端。
  assets/       共享资源访问接口。
  platform/     共享平台辅助接口。
  rendering/    renderer 无关的 drawable/pixel/frame target 约定。
  samples/      示例程序共享代码。
```

`common/` 放 SDK 自己的通用运行层和共享契约，不放第三方库，也不放板级硬件驱动。

参考 OpenMV：`common/` 放项目级公共基础设施，例如 allocator、buffer、mutex、queue、CRC、profiler 和低层辅助抽象。OpenLive2D 也应该这样使用 common：放公共契约和基础设施，不放具体 renderer 或板级代码。

## Lib

```text
lib/
  cmake/        lib 层构建片段。
  hwaccel/      硬件加速抽象和可复用 backend adapter。
  math/         SDK 自己的数学工具。
  raster/       软件栅格化、mask、texture sampling 等 helper。
  containers/   SDK 工具容器。
  memory/       allocator、pool、arena、scratch buffer。
  codecs/       图片和资源解码 wrapper。
  vendor/       厂商库的薄 wrapper。
```

`lib/` 放可复用实现库。具体硬件初始化和寄存器/API 访问仍然放在 `drivers/` 或 `ports/`。

参考 OpenMV：`lib/` 放可复用库，例如 `imlib`、`cmsis`、`tflm`、模型库和厂商库。OpenLive2D 的 `lib/` 应该放 `hwaccel`、math、containers，以及未来的可复用 rasterization/helper 实现。

推荐子结构：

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
  include/      Core 兼容头文件。
  purism/       默认开源 Core 后端。
  official/     可选官方 Core 后端占位。
  test/         测试用 Core 后端占位。
```

### Framework

```text
common/framework/
  cubism-native/      从 Cubism Native Framework 迁移的参考运行时。
  openlive2d-lite/    未来 SDK 原生轻量运行时。
  adapters/           兼容适配层。
  loaders/            文件、内存、flash、资源包 loader。
  runtime/            SDK 原生运行时模块。
```

### Renderers

```text
common/renderers/
  opengl/      OpenGL renderer。
  lvgl/        LVGL renderer 占位。
  software/    CPU framebuffer renderer 占位。
  null/        无输出 renderer，占位和测试用。
```

当前迁移后的 OpenGL 后端在：

```text
common/renderers/opengl/cubism-native/Rendering/OpenGL/
```

Framework 只保留通用 renderer 抽象，具体 renderer 实现放在 `common/renderers/` 下。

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

`drivers/accel2d` 负责具体硬件设置和底层访问，`lib/hwaccel` 负责可复用的加速操作抽象。

参考 OpenMV：`drivers/` 放具体硬件驱动，并通过 board/port feature flags 条件加入构建。OpenLive2D 的 DMA2D/RGA/PXP/display/touch 等具体硬件访问都应放在 `drivers/`，由 board variant 选择。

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

每个 example 应尽量使用 SDK 暴露的层级 target，不直接跨目录依赖内部实现。
