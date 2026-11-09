# 通用 FreeRTOS 适配框架

状态：**已接入公共库，尚无非 ESP-IDF 的 FreeRTOS 运行目标**。现有 ESP 工程已使用其 SDK 内的 FreeRTOS，但仍从 [esp-bsp](../esp-bsp/README.md) 构建，不迁入本目录。

## 和 ESP-IDF 的边界

本入口面向后续选定的 MCU、FreeRTOS 内核 port 与厂商 BSP 组合。仅有内核不能替代现有工程需要的显示、存储、网络、音频和电源实现。

现有调用可作为拆分依据：

- [小智显示任务](../../link/xiaozhi/display/pet_live2d_display.cc)同时使用 `xTaskCreatePinnedToCore`、`heap_caps_calloc` 和 `esp_timer_get_time`，不能当作通用 FreeRTOS 示例直接复制。
- [原帧序列体感](../../projects/esp32/frames/main/pet_motion.c)保留 ESP 任务和板级传感器依赖。
- [core](../../core/README.md) 的公共计算优先由宿主传入时间/输入，不要求每个模型都创建任务。

## 待适配职责

| 职责 | 待完成内容 |
|---|---|
| 运行环境 | 确定内核版本/CPU port、tick、任务栈单位、优先级、同步、ISR 调用约束和退出策略 |
| 存储与资源 | 选择板级 Flash/SD/eMMC 驱动及文件系统，接资源读取、配置持久化、所有权与更新恢复 |
| 网络 | 按实际硬件和协议选网络栈与传输，保留无网络渲染路径；不默认拥有 ESP Wi-Fi/BLE |
| 显示与输入 | 由 BSP 接显示、触摸/按键和可选传感器，明确 DMA、缓存、旋转与刷新完成 |
| 音频 | 按板接 codec、采集/播放、缓冲及编解码，确认时间和内存预算 |
| 电源与更新 | 按真实硬件接低功耗、背光、电池和启动恢复；ESP OTA 代码不能直接作为通用 bootloader |

## 开始实现前的条件

登记芯片/板卡、BSP 来源、内核及工具链版本、`FreeRTOSConfig.h`、内存布局和中断限制；保持厂商差异可追溯。不要先写一套返回成功的替代函数来让编译通过。

第一步为单后端的资源加载、渲染及输入验证，有真实构建命令后再登记项目。小智与独立 Agent 分别处理，不因都调用 FreeRTOS 就合并协议和音频路径。

FreeRTOS POSIX/桌面模拟目前未接入；今后如增加，应独立标记为模拟目标，不能代替 Linux 原生适配或 MCU 板端验收。本目录新增 `core.cmake`，供已有 CMake BSP 引入公共库，不含内核、BSP 或运行实现。完整规则见 [ports 总览](../README.md)，依赖证据见 [平台审计](../../docs/design/portable-platform/platform-dependency-audit.md)。


## 已接入的公共库

在已经选择好工具链的 **CMake BSP 工程**里，使用绝对仓库路径包含：

```cmake
include("${PETANYTHING_ROOT}/ports/freertos/core.cmake")
# firmware 是你现有的真实 BSP 应用目标，不由本仓库创建。
target_link_libraries(firmware PRIVATE
    petanything_frames_model OpenLive2D::Core
    petanything_resources petanything_picture)
```

使用前由调用者设置 `PETANYTHING_ROOT`。这些目标引用实际核心源码，主机测试关闭，使用 BSP 的编译器与 C 库；C++ 头文件要求 C++17。Spine 可选 `PA_BUILD_SPINE=ON`，仍需恢复指定运行时。不得重复包含同一 core；已有同名目标时明确报错。

这条接线不调用内核、不配置栈/中断、不提供显示/存储驱动，不代表能生成可启动固件。RT-Thread 的 SCons 构建尚未接入。验证范围见 [平台验证记录](../validation-2026-11-03.md)。
