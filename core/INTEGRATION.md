# 可移植源码层

2026-11-03：新增 `resources/`，逐字节接入现有 PETPAK1 包解析与 BOX3 模型选择规则；现有 `picture_tilt.h` 迁入 `picture/`。旧 ESP include 保留兼容链接。CMake 增加 C++17 头文件目标 `petanything_resources` / `petanything_picture` 及默认开启的 `PA_BUILD_TESTS`；BSP 库接入关闭主机可执行测试。各平台仍需自己的存储/显示/音频等实现，详见 [平台集成记录](../ports/INTEGRATION.md)。下文最初仅 C 源码/帧表的概述属于导入阶段。

这里放已从本机工程中抽出的实际 C 源码。原文件内容未改，构建入口通过相对兼容链接继续使用同一份代码；映射见 `catalog/source-layout.json`。

- `picture/`：当前 73 帧宠物的帧索引、动作行和时序模块。它是实际 EAF 应用使用的模型表；EAF 解码器和硬件刷新仍在 ESP32 适配层，不把这个模型表冒充完整通用播放器。
- `spine/`：OpenSpineSDK 的公共 API、播放器、二进制加载与软件光栅化代码。Spine runtime 依赖另存 `.local`，ESP-IDF 板驱动仍在项目中。
- `live2d/purism/`：三个工程共用的 PurismCore。迁移前逐文件比较确认 ESP32 V1、S31 与 RK 的 37 个核心文件完全一致，现统一到这一份。各自不同的渲染器、模型行为和板级代码保留各自实现。

无模型快速验证：

```sh
cmake -S core -B build/core
cmake --build build/core -j4
ctest --test-dir build/core --output-on-failure
```

默认构建帧模型模块与 Live2D 核心，不需要 ESP-IDF 或角色素材。已恢复本地 Spine runtime 时，可加 `-DPA_BUILD_SPINE=ON` 同时构建 Spine 静态库。三个后端仍保留各自 API；共同事件接口、宠物包自动降级和统一平台 HAL 还需后续设计。

许可证沿用各来源。帧模型沿用现有项目权属状态；PurismCore 保留原 MIT；Spine 相关说明见 `projects/esp32/spine/THIRD_PARTY_NOTICES.md`。没有用单一许可证覆盖全部模块。

