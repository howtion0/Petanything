# Renderer 指南

Renderer 后端消费 Framework 计算出的 drawable 数据，并生成像素或硬件绘制命令。

## Renderer 输入

renderer 会收到：

- drawable count
- render order
- texture index
- vertex positions
- UV coordinates
- triangle indices
- opacity
- constant flags
- dynamic flags
- mask lists
- blend mode
- multiply color
- screen color

## Renderer 职责

renderer 负责：

- 绘制排序
- clipping mask 生成
- texture binding 或 sampling
- alpha blending
- culling
- render target 选择

## Renderer 类型

### OpenGL

桌面和嵌入式 Linux 的视觉参考目标。当前已迁移到 `common/renderers/opengl/cubism-native`。

### LVGL Soft

LVGL 接管显示时的路径。可能需要 CPU 纹理三角形 rasterizer 和 mask 实现。

### Software

纯 CPU framebuffer renderer，适合可移植性和测试，但性能需要重点评估。

### Hardware 2D

板级硬件加速 renderer，例如 DMA2D、GPU2D、PXP、RGA 等。

### Null

无输出 renderer，用于 core/framework 测试和早期移植。

## LVGL 策略

LVGL 有两种合理路线：

1. Live2D 渲染到 LVGL canvas 或 image buffer。
2. Live2D 通过硬件/OpenGL 渲染，LVGL 只做 UI overlay。

SDK 应该同时支持这两种路线。MCU 目标优先评估 LVGL soft 或硬件 2D，Linux 上先用 LVGL + SDL 验证。

