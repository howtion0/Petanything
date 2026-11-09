# Linux 集成入口

复用已有 SDK、X11/headless 和公共核心，提供独立构建目录；源码迁移与限制见 [平台集成记录](../INTEGRATION.md)。

X11 的真实 `main.c` 迁入本目录，原 SDK 保留兼容链接及 CMake/配置/资源上下文。默认构建 headless；可选 X11 仍需显示依赖和模型。RK 屏幕/触摸基线没有据此自动接入。原始许可与 provenance 保留，Linux 运行状态见 [本轮验证](../validation-2026-11-03.md)。
