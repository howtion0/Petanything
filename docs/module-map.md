# 全项目编排、独立入口与去重依据

目标是让既有代码按“表现、连接、平台、资产、制作、视觉”查找，并且仍能回到原来可构建的整套应用。这里描述实际组织，不把社区总纲中的未来平台当成已实现产品。

2026-10-29：[平台依赖审计](design/portable-platform/platform-dependency-audit.md)按实际调用区分共享源码、可共享候选、混合依赖与平台实现，并登记缺口。源码已去重不代表已跨系统；`core/picture` 已包含 C++ 拖拽/合成，不能继续只按早期帧表概述理解。

## 1. 从能力找入口

平台环境入口见 [ports 总览](../ports/README.md)：ESP-IDF 直接使用抽取后的公共资源头文件；Linux/macOS 新入口实际编译现有 SDK；Windows 接公共核心构建；RT-Thread/通用 FreeRTOS 提供 CMake BSP 公共库接线。缺少的系统服务与目标运行验证仍标明，实际构建目标以 `catalog/projects.json` 为准；[迁移记录](../ports/INTEGRATION.md)列明旧路径与单份源码关系。

| 独立能力 | 第一入口 | 编译／完整应用入口 | 为什么单独保留 |
|---|---|---|---|
| 图片／帧序列 | [core/picture](../core/picture)、[使用说明](frames.md) | [ESP32 frames](../projects/esp32/frames/INTEGRATION.md) | 比格是 EAF 帧动画，不能归作 Live2D 或 Spine |
| Spine | [core/spine](../core/spine) | [SDK](../projects/esp32/spine/INTEGRATION.md)、[桌面对照](../experiments/desktop-spine-lvgl/INTEGRATION.md) | 版本、骨架格式与第三方运行时需明确区分 |
| Live2D 核心 | [core/live2d/purism](../core/live2d/purism) | 小智 V1、S31、独立 Agent、SDK | 相同核心集中维护，渲染／屏幕／应用策略各自保留 |
| 小智完整应用 | [link/xiaozhi](../link/xiaozhi/README.md) | 专区 apps 下 V1 与 S31 入口 | 保留 Application、Board、协议、电源、OTA 的完整调用关系 |
| 自有 Agent 连接 | [link/live2d-agent](../link/live2d-agent/README.md) | [独立 ESP32 Agent](../projects/esp32/live2d-agent/INTEGRATION.md) | 与小智协议不同，用户注明的获奖版本独立可追溯 |
| PC 控制、MCP、TTS | [apps/live2d-agent-tools](../apps/live2d-agent-tools/INTEGRATION.md) | 原 npm 工作区、两个 MCP 服务 | Android、Electron、CLI、Web 保留各自入口，不能藏进固件 |
| x86／桌面 Live2D | [projects/desktop](../projects/desktop/README.md) | [桌面方案](desktop-live2d.md) | 与 RK 共用 SDK，但桌面是单独用途和构建选择 |
| RK3506 屏幕触摸 | [boards/rk3506-st7796](../boards/rk3506-st7796/INTEGRATION.md) | [RK Live2D SDK](../projects/linux/rk3506-live2d/INTEGRATION.md) | 用户确认的板级基线与 SDK 探针是两种证据 |
| OpenMV 视觉 | [vision/openmv](../vision/openmv/INTEGRATION.md) | 原 CMake 的 C／Python 目标 | 感知算法独立于宠物渲染；RV1106 不等于 RK3506 |
| 模型／动作制作工具 | [tools](../tools/README.md) | 原 SDK 各工具 | 已有编辑与处理能力显式列出；不冒称完整 Studio |
| 数字资产 | [assets](../assets/README.md) | [逐文件清单](../assets/catalog.json) | 保留角色、分辨率、同尺寸不同内容版本、来源与本地实体 |
| 硬件设计 | [hardware](../hardware) | 原 ESP32 与 RK 载板资料 | 原理图／PCB 资料和固件板型分别管理 |
| SDK 2.0 版本 | [versions/openlive2d-sdk-2.0](../versions/openlive2d-sdk-2.0/README.md) | 原始快照在 .local，公开差异在 versions | 重要原版可复核，避免用旧版覆盖后续多纹理改进 |

## 2. 哪些确实去重了

1. V1、S31 与 RK SDK 的相同 PurismCore 源文件集中在 `core/live2d/purism`。独立 Agent 的逐字节相同核心文件也接入这里；其 `model.c` 仅末尾空行不同，原字节仍保留在 Agent 工程。
2. 帧序列模型表、Spine common/include 从具体设备工程提出，各自旧路径是相对源码链接。
3. 两套小智的音频、协议、会话、OTA、配网衔接、电源代码共享。进一步逐文件核对，将 1,445 个相同的应用、显示、LED、板级与资源文件集中到小智专区。原目录结构和构建引用仍可追踪；不同的 main.cc、CMake、Kconfig、依赖声明保留在各工程。两套小智相同的LVGL renderer另集中到 `core/live2d/renderers/xiaozhi-lvgl`。
4. Wi-Fi 基础组件是锁定的 `78/esp-wifi-connect 3.2.2`，两个小智入口实际通过 override 使用同一份组件。ESP-IDF 需要组件目录名 `78__esp-wifi-connect`，不能随意简化。
5. 新 SDK 2.0 压缩包的 2,142 个文件与已有 SDK 逐一比对，2,136 项相同，6 项不同。相同部分引用已有源码和本地资产，6 项原文与 3 份 C/H 差异单独保存。
6. 桌面／RK、制作工具、Agent 连接区都是明确登记的浏览入口，指向实际实现，不另存一份源码。`catalog/source-layout.json` 可查每一个链接。

## 3. 哪些不能为了减少文件数而混合

| 保留项 | 依据 |
|---|---|
| 小智与自有 Agent 两套网络、音频、MCP | MQTT/UDP Opus 与 MQTT/BLE PCM 不同，服务角色也不同 |
| V1、V2、S31、RK3506、RV1106 板级配置 | 屏幕、触摸、管脚、工具链、Flash 分区和运行系统不同 |
| 小智工程中的路径敏感脚本和测试 | 多个脚本用 `Path(__file__).resolve()` 取所在工程；盲目变链接会把资源写错位置。保留原入口及原字节，后续真正参数化才可合并 |
| 相同内容但不同上游板型的配置 | 当前相同不代表应该绑定以后演进；只合并两个快照相同相对路径，不合并不同板型身份 |
| LVGL、Spine、SDK 自带的第三方辅助文件 | 按原依赖版本和许可维护，不凭同名或某个相同文件拆散第三方发行包 |
| 当前模型和历史模型版本 | 尺寸相同也可能是不同表情、绑定、修复结果；保留完整清单 |
| SDK 2.0 与后续多纹理版本 | 原版是重要历史基线，有明确行为差异，保存差异而不是覆盖 |

去重不是删除所有哈希重复文件。保留的重复应有上下文原因，机器清单见 `catalog/dedup-audit.json`；其中每组按真实物理目标计算，已有软链接不会重复计数。该清单用于复查，不是自动删除列表。

## 4. 共享代码怎样编排进已有应用

构建仍从完整应用开始。小智融合的硬件初始化、状态控制、触摸和嘴型如何协作，见[融合说明](../link/xiaozhi/INTEGRATION_GUIDE.md)。独立 Agent 从其 main.c 接入自身 remote/audio 组件，PC 工具使用对应协议。桌面与 RK SDK 通过原 CMake preset 选择平台、渲染器和示例。

最初整理没有增加新的运行时调度器。2026-10-28 用户另行授权的 BOX3 移植增加了板级三后端选择和资源包，入口为 `esp32-box3-pets`，实现与验证见 [BOX3 资源说明](../projects/esp32/xiaozhi-live2d/BOX3_RESOURCES.md)。这套 ESP-IDF 适配不代表跨平台统一宠物包已经完成。跨设备身份、视觉到宠物事件、网络协议互转、自动模型降级、Hub 和完整 Studio 仍未实现。

## 5. 如何验证没有整理坏

`./petanything verify` 检查导入摘要、已记录修改和共享链接；`doctor` 检查实际依赖；各项目 `build` 和 `test` 验证构建及已有测试。所有本轮证据与例外汇总在[验证记录](validation.md)。链接必须在仓库内，资产链接只指向本仓库 `.local`，发布归档不可跟随它们。

共享变更至少验证受影响的实际应用；不能只测 core 就声称全部固件通过。原源目录只读。多 AI 的阅读顺序、分工、写入冲突和交接模板见[详细接力说明](AI_HANDOFF.md)。

2026-10-28 BOX3架构修正：图片布局/透明合成和用户追加的长按跳跃后二维拖拽放入 `core/picture`；硬件传感器、资源槽和HTTP仍在适配层。调用链与验证边界见 [复盘](box3-port-lessons.md)。
