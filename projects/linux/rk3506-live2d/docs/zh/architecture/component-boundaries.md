# 组件边界

本文档定义各层允许和禁止的依赖关系。

## 允许的依赖

```text
framework -> core
framework -> ports
framework -> modules
renderer  -> framework drawable view
renderer  -> display
display   -> ports
drivers   -> ports
boards    -> selects everything
examples  -> public SDK APIs
tests     -> all testable layers
```

## 禁止的依赖

```text
core      -> framework
core      -> renderer
core      -> display
core      -> boards
framework -> concrete display hardware
renderer  -> motion/physics parser internals
display   -> model3/moc3 parsing
ports     -> application logic
boards    -> runtime logic
```

## 原因

这样拆分可以保证 SDK 可移植。32 位 MCU 目标应该能只编译 Core 和 Framework，而不会被迫引入 OpenGL、SDL、POSIX 或 LVGL。

