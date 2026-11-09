# Windows 公共库构建入口

本入口仅调用已有 `core/CMakeLists.txt`，编译公共库和原帧契约测试。没有新增 Windows 平台函数、窗口、音频或网络后端；原生编译尚未验证。

保留目标系统检查，避免将 macOS/WSL 的成功标记成原生 Windows。完整源码关系见 [平台集成记录](../INTEGRATION.md)，使用 `cmake --build ... --config Release` 与 `ctest -C Release` 兼容多配置生成器。
