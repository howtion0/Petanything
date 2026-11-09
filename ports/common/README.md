# 平台共享的构建接线与 headless 验证

这里没有新的操作系统抽象层：

- `headless/main.c`：原 SDK 的 LVGL RGB565 缓冲/flush 验证程序，未改字节。原 SDK 路径通过兼容链接继续编译它。
- `desktop.cmake`：Linux/macOS 的 SDK 构建接线，默认沿用原 headless 示例、模型 probe 和帧契约测试；可选模型由 `PA_TEST_MODEL` 指定，不自动下载。
- `core-libraries.cmake`：将已有核心加入调用者的 BSP CMake 工程，不创建任务或模拟设备。

共享机制不证明平台支持。模型素材和第三方依赖继续按各自许可保存在原位置。该目录属于构建复用辅助，不是第七种操作系统。
