# 迁移计划

SDK 会从当前可运行的 PurismCore 原型逐步迁移。

## 阶段 1：骨架

- 建立 SDK 目录结构。
- 定义层级边界。
- 定义 board、renderer、display、port 概念。

状态：已完成。

## 阶段 2：Core 导入

- 将 PurismCore 导入 `common/core/purism`。
- 将 Core 兼容头隔离到 `common/core/include`。
- 保留 dynamic drawable flags 兼容修复。
- 加入 core probe 工具。

状态：已完成。

## 阶段 3：桌面参考目标

- 添加 `linux-x86_64` board 方向。
- 添加 Linux + OpenGL 参考路径。
- 将 OpenGL renderer 从 Framework 中拆出到 `common/renderers/opengl`。
- 用 ATRI/lian 验证可启动。

状态：已完成基础构建和 smoke test。

## 阶段 4：LVGL 路径

- 添加 Linux + LVGL + SDL 验证路径。
- 决定第一版 LVGL 是 software canvas 路线，还是 Live2D 硬件渲染 + LVGL UI overlay 路线。

状态：未开始。

## 阶段 5：小设备路径

- 添加 bare-metal/null renderer 构建。
- 添加内存预算文档。
- 添加第一个 MCU board profile。

状态：未开始。
