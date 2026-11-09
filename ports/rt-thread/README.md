# RT-Thread 适配框架

状态：**已有公共库 CMake 接线，无 PetAnything 运行实现**。尚未选定 RT-Thread 版本、BSP、开发板和工具链；当前没有可执行的 RT-Thread 构建或测试目标。规则见 [ports 总览](../README.md)。

## 接入时要落实的职责

| 职责 | 待完成内容 |
|---|---|
| 运行环境 | 根据选定 BSP 接时间、线程/同步、日志和内存分配；确认 tick 换算、对齐、DMA 与外部 RAM 条件 |
| 存储与资源 | 确认实际 Flash/SD/eMMC 驱动和文件系统，接资源读取、持久化、更新失败恢复及生命周期 |
| 显示与输入 | 确认屏幕刷新、像素格式、旋转、触摸/按键与可选传感器，将输入交给已有交互逻辑 |
| 网络 | 有硬件和依赖时再接选定传输、配置与重连；无网络可先做本地渲染路径 |
| 音频 | 有音频设备时接 PCM 录放、缓冲、编解码及安全退出，不预设小智能直接编译 |
| 电源与更新 | 依据 BSP/板卡接背光、休眠、电池与更新能力；不复用 ESP 的分区或启动代码 |

这些是工作分解，不是统一 API 定义。公共算法优先复用 [core](../../core/README.md)，小智和独立 Agent 则分别按现有依赖审计处理，不整套搬入 FreeRTOS 或 ESP-IDF。

## 开始实现前需登记

- RT-Thread 版本、BSP 来源/许可、芯片与开发板型号、编译器及构建命令。
- Flash/文件系统布局、可用 RAM 及内存属性、显示尺寸和输入设备。
- 实际启用的网络、音频和电源能力；未提供的能力明确标为缺失。
- 选用的宠物后端、运行时版本、模型来源及资源占用。

接通一条真实渲染路径、提供可重复构建命令后，再新增完整项目入口并登记到 `catalog/projects.json`。验收分别记录主机检查、目标编译和实板表现。相关缺口为 [平台依赖审计 G12](../../docs/design/portable-platform/platform-dependency-audit.md)，现有 SDK 中的 RT-Thread 占位目录不代表已经支持。


## 已接入的公共库

在已经选择好工具链的 **CMake BSP 工程**里，使用绝对仓库路径包含：

```cmake
include("${PETANYTHING_ROOT}/ports/rt-thread/core.cmake")
# firmware 是你现有的真实 BSP 应用目标，不由本仓库创建。
target_link_libraries(firmware PRIVATE
    petanything_frames_model OpenLive2D::Core
    petanything_resources petanything_picture)
```

使用前由调用者设置 `PETANYTHING_ROOT`。这些目标引用实际核心源码，主机测试关闭，使用 BSP 的编译器与 C 库；C++ 头文件要求 C++17。Spine 可选 `PA_BUILD_SPINE=ON`，仍需恢复指定运行时。不得重复包含同一 core；已有同名目标时明确报错。

这条接线不调用内核、不配置栈/中断、不提供显示/存储驱动，不代表能生成可启动固件。RT-Thread 的 SCons 构建尚未接入。验证范围见 [平台验证记录](../validation-2026-11-03.md)。
