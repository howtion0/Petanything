# PetAnything

万物皆可为匣。面向嵌入式数字宠物的源码与工具整合，包含 **图片帧序列、Spine、Live2D** 三条主线，整理自已有 ESP32、RK3506、桌面 SDK、Agent 工具与 OpenMV 工程。

当前是可继续开发的本机整合基线：可移植源码集中在 `core/`，硬件差异保留在板级工程，使用统一命令选择、构建和检查。角色素材及部分独立许可依赖保存在 `.local/`。代码仓库：[howtion0/Petanything](https://github.com/howtion0/Petanything)。

完整拆分与去重说明见[模块导航](docs/module-map.md)；交给其他 AI 分析或构建前先读[详细接力说明](docs/AI_HANDOFF.md)。

准备跨 ESP32／Linux／RTOS 复用代码时，先读[平台依赖审计](docs/design/portable-platform/platform-dependency-audit.md)：26 个模块的共享边界、源码证据与 13 项缺口；对应[机器索引](catalog/platform-dependencies.json)。这份审计没有新增平台实现或支持承诺。

希望借助编程 AI 做课设、毕设或个人项目，先看 [Agent 友好开发指南](docs/AGENTIC_DEVELOPMENT.md)：包含当前可执行的入门命令、任务模板和验收方式。外部方案选择见[陪伴宠物生态调研](docs/research/2026-10-23-companion-ecosystem/README.md)，覆盖 ESP32、Linux、Windows、macOS、小游戏及社区组织；调研候选不等于已接入支持。

移植已有宠物到新开发板，可使用 [petanything-board-port Skill](skills/petanything-board-port/SKILL.md)。包含硬件核对、复用边界、独立构建、授权烧录和分层验收方法；附 BOX3 调查与实施记录，实测状态单独标注。

后续社区平台规划见[产品与 PC/移动端上位机分析](docs/product/platform-product-analysis.md)、[跨设备包管理](docs/design/portable-platform/README.md)、[启动恢复与 BSP](docs/design/portable-platform/boot-and-recovery.md)和[经典游戏调研](docs/research/2026-10-28-portable-games/README.md)。这些是待实现方案及来源研究，不扩展当前支持声明。

蓝牙发现、宠物卡片与配网见[源码调研报告](docs/research/2026-11-03-bluetooth-popups/README.md)：拆解 CAPod、AirPodsDesktop、podctl 和乐鑫 BluFi，记录 BOX3 安全版本兼容缺口；尚未接入或进行新板测。

## 先跑起来

```sh
cd ~/Petanything
./petanything list

# 无开发板、无角色素材：编译共享核心并检查73帧动作索引和时序
./petanything build core
./petanything test core

# 本机已保留帧序列素材与工具链：检查并构建ESP32-S3 V2固件
./petanything test --board waveshare-amoled-v2 --backend frames
./petanything build --board waveshare-amoled-v2 --backend frames
```

命令不会自动烧录。根入口仅依赖 Python 3.9+；Core 主机构建还需 CMake 和 C 编译器。ESP32 构建需要对应 ESP-IDF。当前电脑的工具链位置已配置在 `.local/toolchains.json`；换电脑时按子工程说明设置 `IDF_PATH` / `IDF_TOOLS_PATH`，调用方环境变量优先。

## 按要做的事找代码

| 要做什么 | 入口 |
|---|---|
| 图片／帧序列宠物 | [使用与制作流程](docs/frames.md)、[core/picture](core/picture)、[ESP32 EAF 应用](projects/esp32/frames/INTEGRATION.md) |
| Spine 骨骼宠物 | [core/spine](core/spine)、[OpenSpineSDK](projects/esp32/spine/INTEGRATION.md) |
| Live2D 宠物 | [共享 PurismCore](core/live2d/purism)、[ESP32 V1](projects/esp32/xiaozhi-live2d/INTEGRATION.md)、[S31](projects/esp32/esp32-s31-live2d/INTEGRATION.md)、[RK3506 SDK](projects/linux/rk3506-live2d/INTEGRATION.md) |
| x86／桌面 Live2D | [桌面入口](projects/desktop/README.md)、[四种已有构建方案](docs/desktop-live2d.md) |
| 独立 Live2D Agent 与 MCP | [获奖固件基线](projects/esp32/live2d-agent/INTEGRATION.md)、[控制端、MCP 与 TALKMCP](apps/live2d-agent-tools/INTEGRATION.md) |
| OpenMV 视觉算法 | [独立视觉区](vision/openmv/INTEGRATION.md)：C 与 Python 接口、RV1106 计划边界 |
| 皮套、图片、音频和分辨率 | [数字资产目录](assets/README.md)、[逐文件元数据](assets/catalog.json) |
| 重要 SDK 2.0 历史版本 | [原版差异与当前合并关系](versions/openlive2d-sdk-2.0/README.md) |
| 语音传输与配网 | [小智模块](link/xiaozhi/README.md)、[配网组件](ports/esp-bsp/wifi/INTEGRATION.md)、[源码研究](docs/xiaozhi-research.md) |
| 选择或适配开发板 | [板卡表](boards/README.md)、[机器可读板卡配置](boards/catalog.json) |
| RK3506 已跑通基线 | [ST7796 + FT6336U 代码与资料](boards/rk3506-st7796/INTEGRATION.md) |
| 查来源、验证情况、后续路线 | [来源对照](docs/source-map.md)、[验证记录](docs/validation.md)、[架构](docs/architecture.md)、[后续顺序](docs/roadmap.md) |

## 目录

```text
Petanything/
├── core/
│   ├── picture/       图片帧序列：实际帧模型与动作时序
│   ├── spine/         Spine API、播放器、软件渲染
│   └── live2d/        ESP32 / RK 共用的 PurismCore
├── link/xiaozhi/      完整应用入口；音频、配网、OTA、电源、显示与板级共用代码
├── ports/             平台适配入口（见 ports/README.md）
│   ├── esp-bsp/       已有配网与 BOX3 宠物资源组件
│   ├── common/        已有 headless 源码与共享构建接线
│   ├── linux/         真实 X11 源码、SDK headless/X11 构建
│   ├── macos/         独立 SDK headless 构建与模型 probe
│   ├── windows/       公共库构建入口，原生编译待验
│   ├── rt-thread/     CMake BSP 公共库接线，驱动待适配
│   └── freertos/      非 ESP-IDF 的 CMake BSP 公共库接线
├── projects/
│   ├── esp32/         EAF、Spine、小智Live2D V1和S31完整应用入口
│   ├── linux/         RK3506 Live2D SDK、主机工具与交叉构建
│   └── desktop/       桌面Live2D独立入口，共用SDK
├── apps/              自有Agent控制端、MCP与TALKMCP
├── vision/openmv/     OpenMV算法剥离版与Python接口
├── assets/            已有数字资产及所有现存分辨率索引
├── versions/          重要历史基线的原始差异与说明
├── boards/            板卡选择表、RK3506屏幕与触摸代码
├── experiments/       旧Spine/LVGL桌面验证工程
├── hardware/          自研ESP32/RK载板设计资料
├── tools/             统一命令行与本地资源恢复
├── catalog/           工程注册、源码共享映射、集成修改记录
├── provenance/        导入来源与原文件SHA-256
├── docs/              上手、架构、制作、移植与验证说明
└── .local/            本机素材、独立依赖、工具链配置和验证日志
```

原工程中的源码路径保留相对兼容链接，实际编译使用 `core/` 的单份源码。这样既能集中维护，也保留原工程的构建、测试与板级配置。`catalog/source-layout.json` 记录映射；不同渲染器和不同硬件配置没有未经比对就合并。

平台适配从 [ports 总览](ports/README.md) 开始：ESP-IDF、Linux、macOS、Windows、RT-Thread、FreeRTOS 六类环境共用职责划分，具体实现状态分别标记；建立目录不等于新增运行支持。机器导航见 [platform-ports.json](catalog/platform-ports.json)。

2026-11-03 已接入可复用源码：[迁移与构建记录](ports/INTEGRATION.md)。Linux/macOS 新入口使用各自输出目录，Windows 仅构建公共库，RTOS 只接现有库；未实现的系统后端仍明确缺失。实际验证见 [验证记录](ports/validation-2026-11-03.md)。

## 常用命令

```sh
./petanything list --backend frames
./petanything info esp32-spine
./petanything doctor
./petanything verify
./petanything build --board waveshare-amoled-v2 --backend spine
./petanything test esp32-spine
./petanything build rk3506-live2d
./petanything test rk3506-live2d
./petanything build esp32-live2d --dry-run
python3 tools/restore_local_links.py --check
```

`esp32-spine` 默认构建主机 SDK，固件命令见其集成说明；`rk3506-live2d` 默认构建本机无窗口程序，ARMv7 命令见其集成说明。命令和依赖集中登记在 `catalog/projects.json`，没有实现的板卡／后端组合会报错。

目前三个后端保留各自 API。统一事件、资源包、跨设备身份、独立 Link、Studio 和 Hub 属于后续工作；不会把社区规划写成已经实现的功能。当前不提供任意模型自动降级或一键跨芯片运行的承诺。

完整本机工作区需要同时备份 `.local/`；公开克隆不会自动拥有角色素材。原许可证保留，整体尚无统一授权，详见[素材与许可边界](docs/assets-and-licenses.md)。开发约定见 [CONTRIBUTING.md](CONTRIBUTING.md)。
