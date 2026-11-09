# 平台移植适配

`ports` 表示把 PetAnything 接到目标操作系统或 SDK 的适配层，不是网络端口。这里按环境组织；芯片型号、屏幕、触摸、引脚和 PMIC 差异仍由具体板级工程管理。

## 六个平台入口

```text
ports/
├── README.md
├── common/           已有 headless 源码及共享 CMake 接线
├── esp-bsp/
│   ├── README.md
│   ├── wifi/          已有 ESP-IDF 配网组件
│   └── pet_assets/    已有 BOX3 资源更新与装载实现
├── linux/
│   ├── CMakeLists.txt  复用 SDK 的 headless/X11 构建入口
│   └── x11/main.c     从原 SDK 迁入的真实显示/输入示例
├── macos/
│   └── CMakeLists.txt  复用 SDK 的独立 headless 构建入口
├── windows/
│   └── CMakeLists.txt  现有公共库构建入口，原生编译待验
├── rt-thread/
│   └── core.cmake     向 CMake BSP 接入已有公共库
└── freertos/
    └── core.cmake     向非 ESP-IDF 的 CMake BSP 接入公共库
```

| 入口 | 当前状态 | 实际构建入口 |
|---|---|---|
| [ESP BSP](esp-bsp/README.md) | 基于 ESP-IDF 的已有实现；仍有业务与平台调用混合 | `esp32-box3-pets` 等已登记 ESP32 工程 |
| [Linux](linux/README.md) | 已接现有 headless/X11，目标运行待验 | `port-linux`；旧 RK/桌面入口保留 |
| [macOS](macos/README.md) | 已接现有 headless、模型 probe 与帧契约 | `port-macos`，不是可见桌宠 |
| [Windows](windows/README.md) | 已接公共库 CMake，原生编译/运行待验 | `port-windows-core`，没有窗口/设备后端 |
| [RT-Thread](rt-thread/README.md) | 可接公共库，内核/BSP/驱动未接 | `core.cmake` 供现有 CMake BSP 包含，没有完整固件目标 |
| [FreeRTOS](freertos/README.md) | 可接公共库，非 ESP 平台驱动未接 | `core.cmake`；ESP 工程仍走 `esp-bsp` |

目录名统一使用 `esp-bsp`、`linux`、`macos`、`windows`、`rt-thread`、`freertos`。用户指定根 ESP 适配区命名为 `esp-bsp`，底层继续使用 ESP-IDF；原 SDK 内部的 `ports/esp-idf` 目录和第三方名称不改。FreeRTOS 是内核，不能等同完整设备 SDK。macOS/Windows 的原生应用与上位机壳、Linux/WSL、FreeRTOS 桌面模拟分别记录，不交叉认定支持。

机器可读状态见 [platform-ports.json](../catalog/platform-ports.json)。它描述源码与接入状态，**不是构建注册表**；可执行入口始终以 [projects.json](../catalog/projects.json) 为准。具体迁移见 [INTEGRATION.md](INTEGRATION.md)，实际验证与缺口见 [验证记录](validation-2026-11-03.md)。

## 各平台共同要回答的问题

这些是适配职责，不是已经存在的统一 API。仅在有真实实现需要归位时再增加对应源码子目录。

| 职责 | 必须明确的边界 |
|---|---|
| 运行环境 | 单调时间与单位、任务退出、同步、日志；内存容量、对齐、DMA 和可访问性要求 |
| 存储与资源 | Flash/文件/SD/eMMC 的实际读取方式，拥有与借用关系、卸载时机、失败恢复、配置持久化 |
| 网络 | 可用传输与重连、配网与已有网络的区别；无网络设备可跳过网络能力，但离线安装后端仍须实现 |
| 显示与输入 | 像素格式、画布、旋转、刷新完成、触摸/按键/传感器到逻辑输入的转换 |
| 音频 | PCM 格式、采集/播放、编码与解码、缓冲所有权、打断与安全关闭 |
| 电源与更新 | 背光/休眠/电池的实际能力；区分内容更新、应用更新与系统启动恢复 |

SRAM、PSRAM、DDR 不按名称限制公共算法，但容量足够也不代表可以互换：对齐、连续性、DMA 及缓存约束须由目标适配确认。SD/eMMC 也不是自动支持，须有可用驱动、文件系统和资源生命周期实现。

## 分层与接入约定

- `core/` 保留渲染、动作、帧序列等可复用逻辑，优先由宿主传入时间、输入和缓冲区。
- `link/xiaozhi/` 与 `link/live2d-agent/` 保留各自应用/协议关系；目前仍有平台依赖，不能当作已跨平台 SDK。
- `ports/<平台>/` 处理系统差异；`boards/` 和原工程板类处理具体硬件；`projects/` 保留完整应用的构建配置。
- 包解析和选择规则已逐字节移到 `core/resources`，倾斜算法移到 `core/picture`；旧 include 路径保留兼容链接。`pet_assets/` 的渲染与激活仍混合 ESP 分区/HTTP/NVS，尚未全量解耦。
- 不把 FreeRTOS 连同应用直接打包成 Linux 程序；本框架没有接入 FreeRTOS POSIX，也没有新建 FreeRTOS API 仿制层。
- 不支持的能力必须明确标记，不用返回成功的空函数占位；没有音频或网络也不应阻止独立渲染核心的开发。

## 新适配的完成标准

1. 在该平台说明中登记来源、目标环境、具体板卡或宿主、依赖版本和能力缺口。
2. 从现有实现接通一条真实路径，确认资源寿命、时间、画面输出和输入；再按需接语音、网络或安装功能。
3. 有实际构建命令后才在 `catalog/projects.json` 注册目标，补对应项目的 `INTEGRATION.md`。
4. 分别记录源码检查、主机测试、交叉编译、目标运行和板端确认；一种结果不能替代另一种。

2026-11-03 后续已按用户要求接入现有源码与构建，登记新增兼容链接；原始来源摘要、分区和设备状态保持不变。历史 G01–G13 缺口见 [平台依赖审计](../docs/design/portable-platform/platform-dependency-audit.md)，本次变化以集成与验证记录为准，不能再将六平台全称为纯 README 骨架。
