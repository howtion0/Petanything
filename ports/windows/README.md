# Windows 适配框架

状态：**已接入公共库 CMake 构建，原生 Windows 未验证**。本目录真实引用 `core` 的源文件和已有测试，没有新增窗口或系统服务。共同职责见 [ports 总览](../README.md)。

## 可评估的已有代码

- [core](../../core/README.md)：已有模型、渲染和交互代码；已接入公共库目标；编译器、依赖版本、分配/对齐与平台条件分支仍需 Windows 验证。
- [桌面 SDK](../../projects/desktop/README.md)：保留现有示例供参考；当前 Linux preset、X11 和交叉脚本不能原样认作 Windows 构建方案。
- [Agent Tools 集成说明](../../apps/live2d-agent-tools/INTEGRATION.md)与 [Electron 壳](../../apps/live2d-agent-tools/apps/desktop-electron)：可评估上位机复用，现有 TS 构建不等于 Windows 桌面应用或设备连接通过。

## 待适配职责

| 职责 | 待完成内容 |
|---|---|
| 运行环境 | 选定编译器和架构，核对 C/C++、时间、对齐分配、同步及任务退出 |
| 存储与资源 | 接文件/配置/存档路径、中文文件名、映射或缓冲寿命、文件占用时的更新失败恢复 |
| 网络 | 按实际选用的协议接网络、配置和设备发现；Linux BlueZ 不算 Windows BLE 后端 |
| 显示与输入 | 选定窗口/渲染后端，接像素格式、DPI 缩放、鼠标/键盘和逻辑坐标 |
| 音频 | 接设备录放、PCM/编码、缓冲及取消/退出；不复用 Linux 音频设备路径 |
| 电源与更新 | 明确挂起/恢复、程序退出、内容更新与应用更新，不使用 ESP 启动分区逻辑 |

## 接入与验收

先选择公共核心和一个可见示例，验证模型、画面与输入，再添加所需服务。已登记 `port-windows-core`，在 Windows 目标环境运行：

```sh
python tools/petctl.py build port-windows-core
python tools/petctl.py test port-windows-core
```

需要 Python 3、CMake 和可用 C/C++ 工具链。输出 `build/ports-windows/`；命令支持多配置 Release，但尚未在 Windows 执行。入口包含系统检查，不能在 macOS 或 WSL 上假装原生 Windows 通过；是否有编译器兼容问题仍待目标验证。

WSL 下的 Linux 验证和原生 Windows 验证须分开记录；x86_64 与 ARM64 也分别核对。安装包、签名、自动更新和完整三后端应用均待实现，不因目录存在而宣称支持。本次没有下载新依赖或生成 Windows 二进制。
