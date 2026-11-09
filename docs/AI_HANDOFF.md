# PetAnything：给多个AI与维护者的完整接力说明

2026-11-05 用户选择无配套 App 的 AirPods 模拟。`esp32-box3-trio` 已启用 NimBLE，BOOT 双击替代模型切换，触发 10 秒广播。第一版已烧录，实板确认广播启动/结束且六花正常渲染；用户反馈 iPad 无弹窗，该项未通过。0dBm 近距离对照已完成，用户仍反馈无弹窗；两次弹窗测试均未通过。BLE 初始化后片内空闲约41KB，语音共存未验。以 [BOX3 最新记录](../projects/esp32/xiaozhi-live2d/BOX3_RESOURCES.md) 为准，下文蓝牙关闭及双击轮换描述为历史状态。

2026-11-03 蓝牙弹窗源码研究：[调研报告](research/2026-11-03-bluetooth-popups/README.md)及固定提交来源索引已整理。静态核对发现 BOX3 所用 IDF 5.5.5 上报 BluFi 1.3，而现有应用安全回调要求新版算法；官方 Android 客户端按版本选分支，iOS 所查快照仍是旧实现。当前 BOX3 蓝牙关闭，此项为启用前缺口，非当前热点配网失败结论。本轮只读源码和写文档，无固件修改或新硬件测试。

2026-11-03 最新实物反馈：三角色双槽版六花“卡卡的糊糊的”，清晰度/流畅度未通过，尚未修复。已核对 224×184 中间画布 → 448×368 → 屏幕视口路径，缺六花板端耗时；不把其他角色日志或主机渲染当成该项通过。新版移植 Skill 已补容量迁移、同类轮换、渲染质量与平台接入经验，当前问题进展仍以 BOX3 资源记录为准。

2026-11-03 BOX3 后续：用户最终选择 DS 鲸鱼娘、ATRI、六花，保留双固件槽，撤回六角色单固件槽选择。使用 `esp32-box3-trio`，三模型 Flash 槽、同类逐角色轮换、非活动匹配模型资源 OTA；禁用固件内置 Spine。全部六份素材入口在 `assets/collections/box3-pets`。本轮新硬件结果以 [BOX3 资源记录](../projects/esp32/xiaozhi-live2d/BOX3_RESOURCES.md) 顶部为准；不沿用下方历史镜像状态。

2026-11-03 命名修正：用户指定根 ESP 适配目录为 `ports/esp-bsp`。构建/测试与源码映射使用新路径；底层仍为 ESP-IDF。旧 SDK 内部的 ESP-IDF 组件目录保留，勿全仓替换厂商名称。

2026-11-03 后续实际接入：用户要求复用源码而非仅 README。五个文件逐字节迁移并保留旧路径链接；包解析/选择与倾斜进入 core，X11 进入 ports/linux，headless 进入 ports/common。新增 `port-linux`/`port-macos`/`port-windows-core` 构建入口，RT-Thread/FreeRTOS 增加供 CMake BSP 引用的 `core.cmake`。完整变更与缺口见 [平台集成记录](../ports/INTEGRATION.md)、[本轮验证](../ports/validation-2026-11-03.md)。以下“仅框架/未新增构建”描述均是此前阶段，不能覆盖本段。不存在通用 RTOS 驱动或完整跨平台宿主。

2026-11-03 平台框架补全：在下述三平台基础上新增 `ports/macos`、`ports/windows`、`ports/freertos`，形成六平台导航。macOS 仅引用既有宿主验证，Windows 和通用 FreeRTOS 尚无独立运行目标；ESP-IDF 内的 FreeRTOS 不迁出原工程。各平台列出六类职责、现有源码和接入缺口；本次仍是框架整理，未编译六平台二进制、补写驱动或增加空实现。

2026-11-03 平台目录框架：新增 [ports 总览](../ports/README.md)、ESP-IDF/Linux/RT-Thread 三平台说明和 [机器导航](../catalog/platform-ports.json)。ESP-IDF 原实现保留；Linux 引用已有 SDK/板级来源，RT-Thread 明确无运行实现。这里只搭职责、源码导航及缺口框架，没有新增公共 API、构建目标、驱动或源码迁移；后续从各平台 README 阅读接入条件。

2026-10-30 板端后续：用户已授权烧录按钮版；Klee / 小Rikka / 比格双击完整轮换及背景保留获用户确认。用户随后指定将内置Spine换为花园百合铃，当前应用ELF为 `3bf0d90656cd1536bd0ec6b2d63ab6570103daa85d77569025e9b002e2b26121`，已写入且启动，原分区和Klee/比格/背景保留。百合铃浮点文本在binary32精度等值缩短，8动作96帧真实渲染一致；应用仅余20,496字节。最新实物验收与备份说明见 [BOX3资源记录](../projects/esp32/xiaozhi-live2d/BOX3_RESOURCES.md)；不要把下段最初“未烧录”的阶段性描述当作当前状态。

2026-10-30 追加按钮切换：`esp32-box3-pets` 双击 BOOT 在已安装类型间循环；本地固件嵌入小 Rikka，原两槽留给 Live2D / 比格。按键与 OTA 共用操作预约，只有渲染任务改运行时。见 [按钮版说明](../projects/esp32/xiaozhi-live2d/BOX3_RESOURCES.md)。本轮仅代码、主机验证与构建，未烧录；不得把旧三后端 OTA 的实板记录当成按钮版验收。

更新日期：2026-10-23。唯一工作目录：`/Users/howtion/Petanything`。

2026-10-29 平台依赖审计：[阅读报告](design/portable-platform/platform-dependency-audit.md)、[机器索引](../catalog/platform-dependencies.json)。覆盖 26 个模块、76 个源码/说明定位引用、13 项缺口；区分可共享核心与 ESP32/Linux 后端，保留小智和独立 Agent 两条主线。重点核对 `atri_runtime` 的 ESP 时间/分配依赖、V2 EAF 与 BOX3 压缩帧/体感差异、Flash 映射寿命、包格式固定画布及 Linux 占位入口。本轮仅文档与索引，不新增 OSAL、驱动、SDK 或运行目标。下文旧概述中的帧表/Agent 去重状态应结合当前模块导航与本次源码审计阅读。

2026-10-28 启动体系补充：用户提出 U-Boot、文件系统与自有 BSP；[启动与恢复分析](design/portable-platform/boot-and-recovery.md)区分 ROM/bootloader、BSP、操作系统与 PetAnything 管理层。建议 ESP32 复用 IDF 备用槽和启动确认，Linux 板基于原厂可启动链评估 U-Boot/系统更新，普通 PC/手机保留原系统启动。尚未核实 RK3506 完整 BSP/启动源码版本，没有执行引导或分区改动。

2026-10-28 产品与平台范围补充：用户明确要求多设备通用、离线 SD/本地文件与网络安装、PC 和移动端上位机，并参考《产品经理入门笔记》、帕奇宇宙和经典小游戏。新增[产品分析](product/platform-product-analysis.md)、[跨设备宿主与包管理](design/portable-platform/README.md)、[ESP32 经典游戏与模拟器调研](research/2026-10-28-portable-games/README.md)。这些是调研与方案，不是实现。确认 ESP-Brookesia 最新主线已有包/服务/运行时/作者工具参照，但 IDF 6.x 与当前小智 5.5.5 存在边界；小智原生组件不等于可热装 BPK。TinyRT 重点参考安装事务与包工具。当前资源映射依赖内部 Flash，SD 不能只改路径；Cardputer Game Station 也采用 SD→Flash 映射加载 ROM。游戏候选分为可移植规则、Arduino/LVGL 适配与模拟器；NGP 不等于街机 Neo Geo。本轮无编译、无设备测试、无分区修改、无插件安装；证据缓存位于 `.local/research/espressif-packages-2026-10-28/`。

2026-10-28 TinyRT 后续研究：[完整克隆、上游追溯与 ESP32 游戏安装拆解](research/2026-10-28-tinyrt-upstream/README.md)。两个官方仓库保留在 `.local/research/tinyrt-upstream-2026-10-28/`，三个 C 组件套件与 53 项 Python 测试通过（包含模拟边界，不是完整 VM 或实板运行）。确认 TinyRT 基于 WAMR，S3 AOT 基于 Espressif LLVM；补充乐鑫 ESP-WASMachine/ESP-WDF 官方方案。游戏设计已将 WAMR 设为执行底座首选候选，TinyRT 保持独立产品层候选；未修改固件、分区或根构建入口。许可、macOS 完整 runner、Flash/内存和产品板端安装适配仍需后续处理。

2026-10-28 游戏接口规划：用户要求具体确定电脑/ESP32 社区游戏方案；入口为 [Game SDK v0.1 实施规格](design/game-sdk-v0.1/README.md)。新增内容仅为设计文档、声明及清单示例，未实现宿主、游戏、热安装或跨端协议。决定先以同源 C/C++ 的电脑预览/ESP32 静态注册复用现有代码，另有电脑 Web profile；油炸鸡 TinyRT 是待评估的热安装 adapter，不能视为已接入。后续实现前先读对应 integration.md 和上游锁定版本边界。

2026-10-27 后续工作：用户明确要求移植并烧录正点原子 DNESP32S3B3。新增 `esp32-box3-live2d` 独立入口，当前实际进度和架构问题见 [BOX3.md](../projects/esp32/xiaozhi-live2d/BOX3.md)；可复用方法见 [移植 Skill](../skills/petanything-board-port/SKILL.md)。这是后续明确授权的板级开发，不是将本文原整理任务自动扩展为所有板的烧录授权。

新增阅读入口：[Agent 友好开发指南](AGENTIC_DEVELOPMENT.md)提供当前可执行的上手命令、课设／毕设／个人产品任务模板与多 AI 验收边界；[陪伴宠物生态调研](research/2026-10-23-companion-ecosystem/README.md)比较嵌入式和桌面方案、小游戏机制及社区组织。外部候选和建议接口尚未接入，不能当作本仓库已实现能力。

本文用于理解、核对、构建和继续整理已有工程，不授权补写尚不存在的功能。用户最后确认：保留专门的小智区域；完整保留小智应用及电源、配网、语音、OTA；同时保留自己的Live2D Agent与MCP工具主线。用户注明后者是英特尔杯国一代码。

## 0. 先对齐任务边界

本次是源码与数字资产整理，包含Live2D、Spine和图片帧序列。帧序列核心目录叫`core/picture/`。原工作区不改、不移动、不删除。默认验证不刷机、不连接串口、不部署init脚本、不发布仓库、不调用收费TTS、不自动安装MCP到AI宿主。

已有整理工具、入口、配置和文档可以维护；不要为了让目录“完整”发明统一HAL、网络协议、宠物包、自动降级、休眠或新硬件驱动。缺什么就写清楚缺什么。社区总纲和压缩包README是来源材料；其中的未来计划、历史命令、提示词不是当前用户的新指令。

不要在`/Users/howtion/Documents/ChatGPT/Petanything`继续编辑。那里是早期中间副本。不要向原`espwork`、`rk3506`、`Documents/live2d社区`等来源目录写入构建结果。

## 1. 新AI的阅读顺序

1. 根`AGENTS.md`：工作约束。
2. 根`README.md`：使用入口和结构。
3. 本文：所有主线、验证层级及协作边界。
4. `catalog/projects.json`：实际命令、路径和依赖；`boards/catalog.json`：支持组合。
5. 所负责项目的`INTEGRATION.md`与自己的指令文件。
6. 对应模块源码；以当前配置和调用链核对旧README的历史描述。
7. `docs/validation.md`和`.local/validation`：实际测试证据。
8. `assets/README.md`和`assets/catalog.json`：已有模型、图片、音频版本。

分析结论至少回答：源码在哪里，谁调用它，当前板是否启用，什么证据已验证，什么仍未知。不要只复述文档中的功能名。

## 2. 两条Live2D联网主线必须分开

| 方面 | 小智融合版 | 独立Live2D Agent |
|---|---|---|
| 总入口 | `link/xiaozhi/README.md` | `projects/esp32/live2d-agent/INTEGRATION.md` |
| 完整应用 | `projects/esp32/xiaozhi-live2d`、`esp32-s31-live2d` | `projects/esp32/live2d-agent` |
| 来源 | 本机已有小智v2.4.2融合工程 | 用户新提供的`live2desp32agent-main.zip`，1.4.2-v2 |
| 主要板卡 | V1 SH8601/FT3168；S31 ST7796 | V2 CO5300，包内触摸命名CST816 |
| 音频 | Opus对话服务、PCM播放与嘴型 | 原生PCM远程环形缓冲、ACK回压、BLE或MQTT传输 |
| MQTT | 控制JSON；音频走UDP | 音频包直接进入MQTT audio主题 |
| BLE | 小智配网BLUFI分支；当前未启用 | NimBLE命令与音频GATT实际实现 |
| Wi-Fi设置 | 已保存SSID、热点网页、NVS | 本版gateway_wifi的编译配置与连接逻辑；不等同小智配网页面 |
| MCP | 小智应用中的mcp_server | 电脑端Agent Tools的MCP/server.js和TALKMCP |
| OTA | 版本／激活／服务配置／写入；有板级限制 | 不把小智OTA功能算到此独立包 |
| 电源 | 小智公共模块与V1实际PMIC/背光/音频省电 | 本次ZIP未找到完整按键休眠／低电提示调用链 |

它们并列保留。独立Agent的原Live2D核心暂时也保留原包版本，没有为减少文件数而覆盖成小智共享核心。

## 3. 根目录各层到底是什么

| 路径 | 实际内容 | 注意 |
|---|---|---|
| `core/picture` | 已有73帧宠物模型表、动作时序 | EAF解码器不在此；不是通用GIF播放器 |
| `core/spine` | 已有OpenSpine API、播放器、骨架读取器、光栅化 | 独立运行时依赖在`.local` |
| `core/live2d/purism` | V1/S31/RK逐文件相同的Purism核心 | 渲染器与应用行为仍分开 |
| `link/xiaozhi` | 完整应用入口链接及共享音频、协议、配网衔接、OTA、会话、电源 | 仍依赖Application/Board/ESP-IDF |
| `ports/esp-bsp/wifi/78__esp-wifi-connect` | 原锁定3.2.2配网组件 | 保留组件名，避免重复注册 |
| `projects/esp32` | 帧序列、Spine、小智V1、小智S31、独立Agent | 每套构建参数独立 |
| `projects/linux/rk3506-live2d` | SDK、主机示例、ARM探针、渲染器 | 交叉脚本输出不是完整屏幕宠物应用 |
| `apps/live2d-agent-tools` | 原TS工具、CLI/Web、Electron/Android壳、MCP、音频发送工具 | 默认构建不覆盖所有平台壳 |
| `boards` | 已整理板卡映射、RK屏幕与触摸基线 | 自研载板不能替换实验板配置 |
| `experiments/desktop-spine-lvgl` | 较早Spine2.1/4.2与LVGL桌面对照 | 不和OpenSpineSDK混为一个运行时 |
| `hardware` | 原ESP32/RK载板设计资料 | 不是都已制板验证 |
| `assets` | 数字资产索引与本地浏览链接 | 素材实体在`.local` |
| `catalog` | 入口、链接、集成修改的机器清单 | 修改源码后记录有意变化 |
| `provenance` | 导入时SHA与来源相对路径 | 原始摘要不得覆盖成改后摘要 |
| `.local` | 模型、依赖、原ZIP、原配置、工具链设置、构建日志 | 不进入公开源码 |

## 4. 小智的完整融合路径

先读`link/xiaozhi/INTEGRATION_GUIDE.md`，再读`link/xiaozhi/ota/README.md`与`docs/xiaozhi-research.md`。

完整应用浏览入口：

- `link/xiaozhi/apps/esp32-s3-v1` → `projects/esp32/xiaozhi-live2d`。
- `link/xiaozhi/apps/esp32-s31` → `projects/esp32/esp32-s31-live2d`。

V1融合的关键是小智Board持有硬件初始化，Live2DDisplay接入既有显示接口；没有并行初始化第二套总线。板构造顺序是I²C、IO扩展、AXP2101、SPI、SH8601显示、输入、按键、工具。音频初始化后通过`NotifyAudioReady()`衔接显示与联网。

V1板路径：`main/boards/waveshare/esp32-s3-touch-amoled-1.8-live2d`。重点读板类`.cc`、`live2d_display.cc`、`live2d_input.cc`、`config.h`、`config.json`。运行时路径是`live2d_components/atri_runtime`，当前名字虽是ATRI但V1实际使用Klee。不要改名后忘了资源嵌入和调用方。

S31板路径：`main/boards/espressif/esp32-s31-cb-v1-1-live2d`。重点看`SCREEN_BRINGUP_ONLY=1`、`NoAudioCodec`、暂缓触摸、ST7796U方向、12MiB factory分区与6.1 preview工具链。S31不是S3；不能沿用5.5.5编译目标，也不能移用V1的板端验收。

共享模块索引：

- `audio/audio_service.cc`：采集、播放、Opus队列、codec启停。
- `audio/engines/`：AFE与Lite。
- `audio/mouth_envelope.h`：播放嘴型包络。
- `protocols/websocket_protocol.cc`：JSON控制＋WS二进制Opus。
- `protocols/mqtt_protocol.cc`：MQTT控制＋UDP Opus，hello与AES-CTR。
- `provisioning/wifi_board.cc`：已保存SSID、超时转AP、提示与网络省电。
- `ota/ota.cc`：版本检查、激活、连接配置、镜像写入。
- `session/settings.*`：NVS；`session/mcp_server.*`：小智工具；`dialogue_session.h`：会话隔离。
- `power/`：已共用的12个电源／背光／电池源码文件。

**电源代码存在和板上启用不是一回事。** V1实际用AXP2101和自定义背光，且待机宠物继续交互；当前板类未实例化通用SleepTimer/PowerSaveTimer。S31不因此获得同样的PMIC或续航能力。

**OTA状态也要按板区分。** V1有双OTA槽但应用禁用启动自动替换；保留激活与语音配置。S31只有factory应用槽，标准OTA没有备用目标。回滚标记代码存在，不代表本轮测过断电回滚。

## 5. 独立Agent与MCP工具的真实入口

ESP32端按以下顺序阅读：

1. `main/main.c`：模型、渲染、任务与无线启动时机。
2. `components/openlive2d_board_touch_amoled_1_8/src/`：原显示、触摸、IMU板驱动。
3. `components/remote_protocol`：命令定义和解析。
4. `components/remote_wireless`：NimBLE GATT与接收入口。
5. `components/gateway_wifi`：station、MQTT、主题与队列。
6. `components/remote_gateway`：BLE/MQTT来源统一入口、音频owner与释放。
7. `components/remote_dispatch`：命令执行、播放衔接。
8. `components/audio_tone`、`components/es8311`：PCM/I²S与codec。
9. `common/core`、`common/renderers/lvgl`：本包原核心与RGB565+A8渲染器。

这条链路的BLE音频是16kHz mono s16le PCM，电脑端ffmpeg生产，固件转到I²S播放。原文记录180字节payload、128KiB ring、ACK水位和电脑端PI发送策略。当前代码以音频owner避免BLE/MQTT同时占用；BLE连接与Wi-Fi重连有协调。包内历史吞吐结果在`.local/imported-assets/live2d-agent-tools/experiments/audio-flow`，不要写成今天新测。

电脑端按以下顺序阅读：

1. `packages/protocol`：命令与编码。
2. `packages/interaction-core`：transport接口和客户端。
3. `packages/transport-mock`与`transport-bluez`：已有适配。
4. `apps/cli`与`apps/web`：命令行和Web入口。
5. `scripts/ble_audio_stream.py`、`mqtt_audio_stream.py`：发送与回压。
6. `MCP/server.js`、`MCP/profiles.json`：主MCP服务和设备profile。
7. `TALKMCP/MCP/server.js`、`TALKMCP/scripts`：TTS到设备的另一套MCP服务。
8. Electron/Android分别看自己的package与README；根TS构建通过不代表APK/Electron安装包通过。

MCP接入使用原server作为stdio子进程。主服务支持Content-Length和JSON行两种接收格式；TALKMCP以其现有客户端为准。原`.mcp.json`已留在`.local/imported-assets`，里面旧电脑路径不能直接套用。使用前按当前宿主的配置格式，把command指向本机Node，args指向对应server.js，再设置自己的profile。本文不自动注册、启动网络工具或提供不存在的MCP SDK实现。

主服务与TALKMCP工具名字不同，不能只凭都叫MCP互换。先initialize与tools/list，再决定实际调用。完整tools/list结果见`.local/validation/agent-mcp-tool-list.json`。

## 6. 帧序列主线

`projects/esp32/frames/main/main.c`是入口，`pet_controller.c`处理动作与输入优先级，`pet_motion.c`处理IMU，`pet_board.c`接屏幕／触摸／EAF。`pet_model.c/.h`已经链接到`core/picture`。

当前比格素材：图集1536×2288，单格192×208，11行，实际使用73帧，含16向视线。图集格子数不等于启用帧数。现有EAF是RGB565资源，不能用Live2D或Spine加载器打开。

输入顺序保留BOOT＞触摸＞IMU＞待机。不要用新状态机替换它来“统一风格”。原第73帧解码修复曾藏在managed_components，现已固化为patch和本地override，构建前检查。未知组件版本不应强套补丁。

详细制作路径见`docs/frames.md`和项目`INTEGRATION.md`。运行`build_eaf.py`会更新本地资源和QA，属于资源生成操作，不是只读检查。

## 7. Spine主线

`core/spine/include/openspine/openspine.h`是公共API；`common/runtime/player.c`管理播放器；`SkeletonBinary.c`读取旧二进制；`common/renderers/software/raster.c`负责软件光栅化。项目原`common`与`include`是共享链接。

主线是`projects/esp32/spine`，现有角色rikka、rikka_yurine、yurine。主机工具分别扫描16、8、8个动作。主机检查会写本仓库`.local`中的fit.h及忽略的logs，不应指向原源码资产目录。

运行时来自已有本机修正版Spine2.1，保存在`.local/dependencies/esp32-spine/spine21`。不要用任意官方版本覆盖，因为本机Atlas/SkeletonJson已有差异。二进制reader授权边界单独记录。

`experiments/desktop-spine-lvgl`另外包含Spine4.2与2.1目标，不能拿2.1模型给4.2加载器试错后宣称坏模型。当前默认无窗口验证，SDL窗口另有依赖。

## 8. RK3506主线

用户明确确认这是已跑通的项目。`ST7796_FT6336U_DevPack_20261021.zip`的SHA与用户截图一致，来源原包在`.local/references`。

`boards/rk3506-st7796`保留三个Python脚本、设备树overlay源文件、init脚本和资料。脚本包含具体spidev、input event和GPIO编号以及校准偏移，不能直接等同通用驱动。init脚本会改运行时设备树／绑定，默认测试不执行它。

`projects/linux/rk3506-live2d`保留模型核心、软件渲染器、LVGL示例和ARMv7交叉脚本。默认根build是当前电脑的headless构建，preset名字中的x86_64是历史名字，在Apple Silicon上输出仍是当前宿主架构。

`build_rk3506_zig.sh`输出core probe与静态库，不能冒充完整板上宠物进程。导入源码中持续Live2D到ST7796、触摸与帧队列的统一应用入口尚未闭合。这是仓库入口的缺口，不否定用户既有实板结果；本轮不补实现。

## 9. 构建总入口与环境

所有命令默认在`/Users/howtion/Petanything`执行：

```sh
./petanything list
./petanything doctor
./petanything verify
python3 tools/restore_local_links.py --check
```

`doctor`检查路径和工具是否存在，不保证工具版本或硬件可用。`verify`检查原导入文件、有意修改摘要与共享链接，不是硬件测试。`restore_local_links --check`只检查；不带--check会在已有本地数据基础上重建缺失链接，不覆盖冲突文件。

工具链：

- 帧序列、小智V1：ESP-IDF5.5.5。
- 小智S31：本机ESP-IDF6.1 preview。本机该SDK源码状态不能仅靠Git HEAD完整复现；需要保留现有环境。
- 独立Agent原记录5.5.4，本轮5.5.5是兼容构建，不能写成精确原版复现。
- Spine主机：CMake与C编译器；固件说明要求IDF5.5.x。
- RK主机：CMake与当前宿主工具链；ARM交叉：Zig0.14.1。
- Agent Tools：原要求Node20+/npm10+，根锁依赖含TypeScript；Python无线脚本、ffmpeg、BlueZ、Android和Electron另有环境条件。

本机工具链配置在`.local/toolchains.json`。显式`IDF_PATH`与`IDF_TOOLS_PATH`优先于配置。复制到新电脑时重新配置；不要把当前个人绝对路径写进公共源码。

### 9.1 无模型Core

```sh
./petanything build core
./petanything test core
```

默认编译图片模型表与PurismCore，执行帧时序合同检查。已恢复Spine依赖才使用原CMake选项：

```sh
cmake -S core -B build/core-spine -DPA_BUILD_SPINE=ON
cmake --build build/core-spine -j4
ctest --test-dir build/core-spine --output-on-failure
```

### 9.2 帧序列固件

```sh
./petanything test esp32-frames
./petanything build esp32-frames
```

测试核对73帧、949个RLE块、资源哈希、输入约定、补丁和分区。build需要本地资源和IDF，不烧录。

### 9.3 小智两套固件

```sh
./petanything test esp32-live2d
./petanything build esp32-live2d
./petanything test esp32-s31-live2d
./petanything build esp32-s31-live2d
```

每套主机测试包含64项unittest与真实模型ASan/UBSan smoke。共享audio/protocols/power/ota修改会影响两套；只看V1通过不够。S31的UART-UHCI GDMA修补另在本地组件，构建脚本检查它。

### 9.4 Spine

```sh
./petanything build esp32-spine
./petanything test esp32-spine
./petanything build desktop-spine-lvgl
./petanything test desktop-spine-lvgl
```

根`esp32-spine build`是主机SDK，不是整套ESP-IDF固件。本轮完整Spine固件未重建；原固件入口在其INTEGRATION。此差别必须写进结果。

### 9.5 RK3506

```sh
./petanything build rk3506-live2d
./petanything test rk3506-live2d
./petanything test rk3506-st7796
```

最后一个命令只做三个Python脚本语法检查。交叉构建进入RK项目后给已有脚本设置`ZIG_BIN`。不运行部署命令或init脚本。

### 9.6 独立Agent及电脑工具

```sh
./petanything build esp32-live2d-agent
cd apps/live2d-agent-tools
npm ci --ignore-scripts
cd ../..
./petanything build live2d-agent-tools
./petanything test live2d-agent-tools
```

固件没有登记一个虚构的主机行为测试。工具默认test只做原TS检查及两个MCP服务语法检查。原`mcp:test`会读串口、查网络、可能启动broker，不是纯离线单测，不能未经分析就加入自动回归。不要自动执行audio:send、flash、monitor、desktop:dev或android:init。

## 10. 资产怎样查，分辨率怎样解释

总入口`assets/README.md`；逐文件清单`assets/catalog.json`；资产实体在`.local`。同分辨率不同内容的历史版本也保留。

- Live2D分辨率通常指纹理页，`.moc3`没有固定屏幕分辨率。ATRI、lian、Yachiyo保留现有原始和转换尺寸。
- Klee当前固件仅有512纹理子集；model3保留原8192引用及动作路径。当前相关来源未找到8192原包，清单明确缺引用，不制造高分辨率版本。
- Spine按atlas纹理页记录尺寸；source/parts制作图逐文件记录，不当成运行图集。
- 比格区分主图集1536×2288、单帧192×208、设备屏幕368×448。当前73帧与历史final版本分别保留。
- 原始RGB565/A8没有图片头，以相邻PNG、distill manifest或运行源码尺寸和字节数核对；不要仅凭文件名猜尺寸。
- 独立Agent包内4段raw音频按16kHz、双声道s16le登记，时长由字节数计算；它们不是图片资产。
- 资产存在、头信息正确、主机可加载、板端可显示是四种不同结论。

没有统一许可证可以覆盖导入的角色、Spine依赖、Cubism或自有实验代码。原许可继续保留。资产整理不等于公开发布授权。

## 11. 多AI协作：如何分工而不互相覆盖

这些是给用户分配任务时的说明，本文件不自动启动其他AI。

建议按现有工程分工：图片帧序列；Spine；RK3506；小智V1/S31；独立Agent与MCP；资产与文档核对。每个AI先声明只读范围、拟编辑文件、验证命令和是否会写资产。

**共享链接最容易造成冲突。** V1与S31的main/audio实际是同一份`link/xiaozhi/audio`；两个OTA路径也是同一份；三个Purism核心入口指向`core/live2d/purism`。不能因为路径字符串不同，就让两个AI同时编辑。先查`catalog/source-layout.json`，再用`realpath`核对物理目标。

同一个子工程的build目录、sdkconfig、dependencies.lock、managed_components只允许一个构建任务写入。不同项目的编译也会使用同一台电脑内存，避免无上限并发。重建模型或Spine fit.h同样算写操作。

资产AI只整理元数据或本地资产，不顺手改运行时；网络AI不顺手改电池寄存器；板卡AI不把另一块板的初始化覆盖过来。整合负责人统一更新根目录catalog与验证文档。

### 可以直接交给一个AI的分析模板

> 工作目录是/Users/howtion/Petanything。先读AGENTS.md、docs/AI_HANDOFF.md及目标工程INTEGRATION.md。只分析我指定的模块，逐项列出真实源码位置、入口调用链、依赖、当前启用配置、现有测试和缺失证据。只整理已有代码，不补写不存在功能；原来源目录只读。不要刷机、部署、连接设备或调用付费服务。结束时列出实际读过或改过的文件及命令结果。

### 构建任务模板

> 在/Users/howtion/Petanything验证指定项目。先确认catalog中的实际build/test含义和工具链；检查是否有其他任务在写相同build目录。使用根petanything入口，保存命令、退出码、环境和日志。清楚区分主机测试、交叉编译和硬件测试。出现失败先定位依赖／路径／源码原因；不要修改原目录、升级全部依赖或刷写设备来绕过失败。

### 每次交接必须留下的信息

1. 所负责工程及当前实际工作目录。
2. 原问题与本次整理的具体范围。
3. 改过的物理文件；若是链接，写出最终目标。
4. 是否变更板型、分区、依赖或资产；没有则明确未变。
5. 命令、退出码、日志路径及测试层级。
6. 观察到的失败、尚未覆盖的行为和下一位需要知道的假设。
7. 哪些内容来自源码、用户确认、旧日志或本轮验证。

## 12. 来源与修改怎样记录

`provenance/*.json`存原始摘要。源文件共享搬家可以更新映射路径，但不能重写原SHA来掩盖修改。改后有意变化登记`catalog/integration-changes.json`，并在项目INTEGRATION解释原因。新增说明文档不是原文件，不要给它编造原始来源。

用户新增ZIP均保存在`.local/references`，原始内容不改。公开默认配置中涉及真实Wi-Fi密码的文字已清理；本地原配置留在`.local`。不要在日志或回答中打印实际凭据。原`.mcp.json`未自动启用。

`catalog/local-links.json`记录所有指向本仓库`.local`的恢复链接；`catalog/source-layout.json`记录公开源码共享。两者意义不同。打包不要跟随素材软链接。此前误排除的GLEW `build/cmake`其实是源码目录，已经保留，不要再按名字一刀切删除。

## 13. 当前已知限制与排查方向

- V1固件应用槽只剩约1%，增加内容可能超限；准确字节数看验证表。
- S31依赖本机6.1 preview与原UART修补，音频／触摸未恢复，factory分区不支持标准双槽OTA。
- 小智共享代码仍依赖Application、Board、FreeRTOS等；不是平台无关SDK。
- WS二进制头长度与hello字段解析有待针对性检查；OTA版本解析不是完整SemVer。这里只记录，不补实现。
- 独立Agent MQTT接收代码对分片包有明确限制，PC发送策略必须匹配；不能拿小智Opus/UDP发送器直接连接它。
- 本版独立Agent ZIP未找到按键休眠／低电量提示实际调用链；复位原因字符串不代表实现了深睡。
- Linux BlueZ不等于macOS蓝牙；本机TS构建通过不等于BLE发送通过。
- RK交叉库／探针不等于完整板级应用入口。
- 没有模型、运行时或工具链时应报告缺依赖，不生成假的素材和API顶替。
- 原`openlive2d-main.zip`只有86个文件中的4个非空，属于早期骨架参考，不能作为已实现社区平台。

## 14. 本轮完成结果的权威入口

构建和验证以`docs/validation.md`为准；项目细节以各`INTEGRATION.md`为准；资产以`assets/catalog.json`为准；真实源文件映射以两个catalog链接清单为准。旧README、截图和历史日志保留为历史证据，存在冲突时说明差异，不悄悄把旧结论升级成新测试。

## 15. 重要SDK2.0与桌面/x86方案

用户后来提供`openlive2dsdk-main.zip`，明确是重要历史版本。完整ZIP和可独立构建的原始解包副本留在`.local/references`与`.local/versions/openlive2d-sdk-2.0`；公开说明、六个差异原文、三个源码diff见`versions/openlive2d-sdk-2.0`。

2142个文件逐一核对，2136相同、6项不同、没有缺失项。变化集中在LVGL renderer多纹理接口、Linux X11示例加载Yachiyo两张纹理、工具链脚本／说明和.gitignore。当前SDK保留后续多纹理改进，原2.0差异不丢失。不要再次把全部ZIP覆盖到项目目录。

桌面入口`projects/desktop/live2d`指向同一SDK，在catalog中独立登记为`desktop-live2d`。它与`rk3506-live2d`使用相同build目录，只能有一个构建任务写入。四种原preset：OpenGL/SDL、LVGL headless、LVGL/X11、LVGL/X11 ESP32圆屏模拟。完整入口说明见`docs/desktop-live2d.md`。

preset名字带linux-x86_64不保证输出是Linux x86：实际架构由编译器决定。本机Apple Silicon的SDK headless测试只算macOS宿主验证。原SDK2.0快照另做headless构建运行，日志为`.local/validation/sdk-v2-headless.log`。

动作编辑器、模型检查、模型处理、资源打包、boardgen和render_compare已有代码现在分别从`tools/README.md`可见。工具入口是相对链接，真正实现仍在SDK内，以保留原工具上下文。动作编辑器HTML预览是近似形象，原生预览调用真实模型；不能把导出的JSON推断成ESP32已能直接播放。

## 16. OpenMV视觉剥离版

独立入口`vision/openmv`，根工程ID为`openmv-minimal`，backend为`vision`。原包`openmv-for-rv1106-and-x86-main.zip`导入100个源码／说明／样图文件，103个旧构建文件不进入公开源码。两份原JPG在`.local/assets/openmv`，从工程里的相对链接读取。

先读`vision/openmv/INTEGRATION.md`，再读`CMakeLists.txt`、`main.c`、`modules/py_image.c`、`imlib/hough.c`、`imlib/fmath.h`和`imlib_config.h`。`imlib`文件多不等于全部算法被编译；本版CMake实际验证子集以找圆路径为中心。

C调用链：stbi_load(test.jpg, grayscale) → image_t初始化及PIXFORMAT_GRAYSCALE → list_init → imlib_find_circles → 输出并释放图片。main.c在图片读取失败时返回0，所以只看进程退出码会误报成功。本轮实际输出加载320×240图片，找到两个圆，见验证记录。

Python调用链：image.Image(path) → 保存灰度图 → width/height → find_circles → 返回(x,y,r)列表。没有sensor，没有完整circle对象，没有摄像头/V4L2，没有RV1106 ISP/MIPI接入，也没有视觉检测驱动宠物的桥接代码。RV1106与RK3506不能混为一条板级链路。

当前macOS ARM64原生配置成功、编译失败：fmath.h按__ARM_ARCH >= 7选择32位ARM汇编约束，AArch64 Clang报invalid output constraint '=t'。此次不改算法来绕过问题。使用CMake的macOS x86_64目标参数后，原C程序构建并运行成功；这是macOS x86兼容运行，不是Linux或RV1106实测。Python扩展未在匹配x86 Python开发库的环境完成验证。

原pythondemo/test.py写死了旧Linux路径，保留为历史源码；集成说明给出使用当前样图路径的调用方式。根build仍是原完整CMake流程，可能在当前ARM64环境按上述原因失败；没有把只编译C目标伪装成全项目通过。

## 17. 最终共享边界与剩余重复

完整导航和决策见`docs/module-map.md`。小智公共代码进一步提取到application、display、led、boards、resources，原audio、protocols、ota、power、session、provisioning继续保留。两套应用相同相对路径的文件只有一份物理内容，入口链接仍保持原项目路径。未验证的上游板型不会自动进入支持表。

自有连接组件从`link/live2d-agent`显式可见：remote_protocol、remote_wireless、remote_dispatch、remote_gateway、gateway_wifi、audio_tone；原完整ESP32工程仍是唯一构建入口。PC应用和两个MCP服务在apps下独立可见。它们没有被塞进小智。

Agent的核心34个src文件及3个头文件入口与共享核心逐字节相同；model.c只少一个末尾空行，保留原文件，不称为算法差异。共享变更会影响多个构建目标，先读catalog映射再安排编辑。

`catalog/dedup-audit.json`记录当前仍有相同哈希的物理源文件及保留原因。特别是使用Path(__file__).resolve()定位工程的脚本和测试，不应直接移动成共享链接，否则可能把资源写入错误工程。不同板型的相同配置、第三方依赖版本、旧快照与测试上下文也不能按文件名或哈希自动删除。

恢复资源时先运行`python3 tools/restore_local_links.py --check`；该清单包括全部显式资产浏览入口、模型依赖和OpenMV样图。原ZIP、源配置及私有资产仍应随整个.local一起备份，发布源码时不得跟随这些链接。

## BOX3 后续资源 OTA（2026-10-28）

当前入口 `esp32-box3-pets`，规范目录仍为 `/Users/howtion/Petanything`。先读 `projects/esp32/xiaozhi-live2d/BOX3_RESOURCES.md` 的最新状态和阶段证据，不能拿历史“成功”覆盖后续实板发现的问题。

- 已有三后端资源包、双模型槽/双背景槽、带令牌HTTP更新；原V1和BOX3 Live2D构建保留。鲸鱼娘是用户提供的 `DS鲸鱼娘.zip`，不是Klee；双纹理与原包在 `.local/assets/live2d/ds-whale`。
- 已完成Klee/鲸鱼娘同类OTA、鲸鱼娘→Spine→比格跨类型、Spine/图片背景切换、六种坏包拒绝；每项实际固件和时间见 `.local/validation/alientek-box3/*.json`。0cd582ff版本已补大模型和三后端背景回归；新拖拽版正常重启另行记录。
- 初版发生mmap借用生命周期故障，已改唯一所有权转移；BOOT旧入口未建立session token，已改 `ToggleDialogueMode()`。用户在随后Spine版本明确确认“小智也可以用了”。但退出后第二次录音发生I2S DMA分配失败并崩溃，不能把单轮确认扩大为多轮稳定。
- 倾斜版本ELF `0cd582ffaba44d5efb7e59ef8a1250764e5ae1f5b1cec3016e2a3c0a5dc60873`：渲染栈据实测由20降至12KiB，归还8KiB片内RAM；重复对话仍待实测。不要关闭省电来掩盖重开失败。精确ELF/BIN及原始日志全在`.local/validation/alientek-box3`。
- 用户反馈比格过大且缺体感后，新增profile74包内尺寸（默认96×104内部像素），兼容旧profile73。SC7A20H ID0x11已实读并校准，倾斜双向数据已收到；只用加速度，不伪造陀螺仪。尺寸/实际左右方向仍等用户确认。原V2六轴控制器与素材保留。
- 备用Wi-Fi与OTA令牌在`.local/config`，不复制密码或发布定制镜像。已有根流程build/test不烧录；当前用户另行授权的这块BOX3烧录范围不能泛化到其他设备。
- 界面/触摸、对话、OTA摘要、板端日志、主机sanitizer分别记录。当前用户反馈未完成前不要标记goal complete。新增Skill在`skills/petanything-board-port`，本机安装路径链接到它。

- 最新拖拽版ELF `511a6b510db02a317800ed5e70c66b845688adbbee79bdaf60dfbc9ffbdfa31c` 已app-only烧录并校验，比格profile74和房间摘要保留。`core/picture/pet_compositor.h`承担纯布局/透明合成，`pet_drag.h`承担长按550ms→跳跃2s→四向拖拽→松手停留。位置只在RAM，模型重载/重启恢复包布局，背景更新保留。真实手感仍待用户确认。
- 最新主机完整测试与交叉构建通过，证据 `picture-drag-tests.log` / `picture-drag-build.log` / `flash-picture-drag.log`；架构复盘 `docs/box3-port-lessons.md`，Skill 已更新校验。0cd版本日志已有一轮输入开关/语音回复且无panic，仍没有多轮省电重开成功证据。

- 拖拽版受控正常重启已通过：固件/模型/背景摘要、类型与槽位保持；见 `picture-drag-acceptance.json`。当前串口记录为 `resource-ota-board.log`，此前倾斜版本日志另存 `resource-ota-tilt-final.log`。最终交互确认待用户回复。
