# Board 模型

Board profile 描述一个真实或虚拟目标设备。它只负责选择和配置组件，不应该包含运行时逻辑。

`boards/` 采用 board-first 组织方式，参考 OpenMV。不同板子、不同硬件版本、不同默认构建组合、不同固件产物约定，都应该从对应 board 目录出发管理。

## Board Profile 内容

每个 board 应该说明：

```text
board metadata
toolchain defaults
CPU architecture
memory limits
display resolution
pixel format
default renderer
default display backend
enabled modules
driver choices
asset storage policy
```

## 建议文件

```text
boards/<board>/
  README.md
  board.config.md
  memory-map.md
  display.md
  features.md
  variants/
    default/
    lvgl/
    opengl/
    hwaccel/
  builds/
    README.md
  artifacts/
    README.md
```

## Variants

同一块板子的不同构建组合放进 `variants/`。

示例：

```text
boards/linux-x86_64/variants/opengl_sdl/
boards/linux-x86_64/variants/lvgl_sdl/
boards/stm32h743-disco/variants/lvgl_soft/
boards/stm32h743-disco/variants/dma2d_ltdc/
```

variant 可以选择：

- renderer
- display backend
- 启用模块
- 硬件加速路径
- 内存预算
- 资源存储方式
- debug/release 行为

## 编译产物

编译产物默认输出到 build 目录，不建议提交到 `boards/`。

推荐输出命名：

```text
build-<board>-<variant>/
build/<board>/<variant>/
```

`boards/<board>/artifacts/` 用来记录产物名称、flash layout、打包步骤、烧录/部署命令，不作为二进制产物堆放目录。

## Board 需要回答的问题

- 使用什么 CPU 和编译器？
- 是 32 位还是 64 位？
- 是否有 FPU？
- 是否有 OS？
- Live2D 可用 RAM 有多少？
- 模型资源存放在哪里？
- 显示输出路径是什么？
- 这个硬件适合哪个 renderer？
- 支持哪些 variant？
- 编译产物应该输出到哪里？
