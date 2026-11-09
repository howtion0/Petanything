# macOS 集成入口

复用已有 SDK 和公共核心的独立 headless 构建，源码迁移与限制见 [平台集成记录](../INTEGRATION.md)。

来源为已整理的 RK/桌面 SDK；原始许可与 provenance 保持原位置。默认测试包含帧时序与 LVGL 缓冲刷新。模型 probe 可通过 `PA_TEST_MODEL` 显式添加。编译运行结果见 [本轮验证](../validation-2026-11-03.md)。这不是原生可见桌宠、语音应用或完整安装器。
