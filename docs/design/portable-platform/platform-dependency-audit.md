# PetAnything 现有代码的平台依赖审计

日期：2026-10-29。范围：现有登记工程的源码、调用点、构建入口与平台占位目录。**本轮只增加审计资料和导航，没有修改产品源码、驱动、构建配置或来源摘要，没有实现新的 SDK/OSAL。**

机器索引：[catalog/platform-dependencies.json](../../../catalog/platform-dependencies.json)。该文件是审计索引，不是组件注册表、安装清单或新的支持声明；实际入口仍以 [projects.json](../../../catalog/projects.json) 为准。源码链接关系以 [source-layout.json](../../../catalog/source-layout.json) 为准。

共登记 26 项：5 项已有共享源码、4 项可共享候选、10 项混合依赖、5 项平台/板级实现、2 项缺失能力；另按问题归并为 G01–G13 共 13 项缺口。76 个证据引用对应 62 个实际文件。这些数字是本次审阅条目数，不是源码占比或整个仓库的模块总数。

## 1. 先读结论

1. **可共享的部分已经存在。** PurismCore、Spine 播放/软件光栅化、picture 帧表及拖拽/合成不需要为了 Linux 强制引入 FreeRTOS。
2. **已经去重不等于已经跨系统。** 小智共享目录中仍有 FreeRTOS、ESP-IDF、Board 和设备依赖；它目前不是可直接链接到 Linux 的完整服务库。
3. **目录名不能决定依赖。** `pet_package.h` 和 `picture_tilt.h` 在 `ports/esp-bsp` 下，但主要依赖标准 C++；`atri_runtime` 在主机测试中靠 ESP stub 运行，不等于已有正式 Linux 实现。
4. **picture 有两条实现。** 原 V2 用 EAF 与 QMI8658；BOX3 用打包的压缩帧、miniz 和 SC7A20H。共享时序不等于共享解码器，加速度倾斜不等于六轴体感。
5. **Linux 已有源码片段，缺统一接入。** X11/headless、ARM Core probe、RK 屏幕/触摸基线各有入口；当前没有登记集三后端、小智和资源安装于一体的 Linux 宿主。
6. **上游驱动支持不计作 PetAnything 支持。** RT-Thread/Zephyr 仍是占位；FreeRTOS POSIX 尚未接入本仓库应用；Game SDK、通用安装器和跨端状态迁移仍属方案。

“可共享”仅表示源码依赖有复用基础，不保证任意编译器、大小端、模型版本、内存容量或并发条件。C/C++ 源码分别编译成各目标产物，不能混用 Xtensa、RISC-V、ARM 和 x86 的静态库。

## 2. 分类与证据口径

| 标记 | 含义 |
|---|---|
| 已有共享源码 | 已有独立核心/共用源码入口；列明外部运行时和资源要求 |
| 可共享候选 | 定向审阅未见目标 OS 直接依赖，但尚无完整跨平台 SDK 入口 |
| 混合依赖 | 同一模块同时包含可保留业务与必须适配的系统调用 |
| 平台/板级实现 | 作为后端保留，不能整文件替换另一操作系统 |
| 缺实现 | 在登记入口及本次审阅范围内未找到完整接入，或明确是占位/设计 |

本次按注册表、集成说明和实际源文件审阅主要边界，未递归审计所有上游板、第三方库或每个条件编译分支。没有把 include 检索结果当成完整链接依赖图。缺失结论限定于本仓库登记路径，不否定用户原先在其他目录跑通的工程。

以下每项给出定位文件和符号。后续修改须继续查看其头文件、调用者、构建条件及对应板型，不能仅按表搬文件。

## 3. 模块逐项清单

### C01 · Live2D PurismCore — 已有共享源码

同一份 C 核心已被 ESP32 与宿主构建引用；输入内存与模型对齐由调用方保证。

- ESP32：已有 IDF core 组件。
- Linux：已有宿主及 ARM core probe 构建，不能推导完整 Linux 应用。
- 登记入口：`core`。缺口：无新增平台接口缺口；仍需目标构建与运行验证。
- 源码证据：[core.c](../../../core/live2d/purism/src/core.c)（`private.h`）；[CMakeLists.txt](../../../projects/linux/rk3506-live2d/ports/esp-idf/components/openlive2d_core/CMakeLists.txt)（`idf_component_register`）；[CMakeLists.txt](../../../core/CMakeLists.txt)（`add_subdirectory(live2d/purism)`）。

### C02 · 小智 Live2D 软件渲染器 — 已有共享源码

计算 RGB565/A8 的渲染代码与物理显示不同；不把 SDK 另一版本 renderer 强行去重。

- ESP32：由现有运行时调用。
- Linux：源码具备复用条件；应匹配其 Core API、纹理及像素约定。
- 登记入口：`esp32-live2d`、`esp32-s31-live2d`、`esp32-box3-pets`。缺口：G02。
- 源码证据：[lvgl_renderer.c](../../../core/live2d/renderers/xiaozhi-lvgl/src/lvgl_renderer.c)（`#include <math.h>`）；[lvgl_renderer.h](../../../core/live2d/renderers/xiaozhi-lvgl/include/openlive2d/renderers/lvgl_renderer.h)（`Live2DCubismCore.h`）。

### C03 · Spine 播放与软件光栅化 — 已有共享源码

C 核心接收内存资产和 delta；依赖本地 Spine 2.1 runtime；分配器是进程全局配置。

- ESP32：现有 IDF/BOX3 调用；保留运行时版本。
- Linux：已有主机库路径；须提供资源生命周期和画面输出。
- 登记入口：`esp32-spine`、`esp32-box3-pets`。缺口：G02、G03。
- 源码证据：[openspine.h](../../../core/spine/include/openspine/openspine.h)（`osp_set_allocator`）；[player.c](../../../core/spine/common/runtime/player.c)（`osp_create`）；[raster.c](../../../core/spine/common/renderers/software/raster.c)（`#include <math.h>`）。

### C04 · picture 帧表与时序 — 已有共享源码

pet_model 是帧号和时序，不含解码与设备控制。

- ESP32：原 EAF 与 BOX3 都复用。
- Linux：可复用；完整播放器还缺相应宿主。
- 登记入口：`core`、`esp32-frames`、`esp32-box3-pets`。缺口：G04。
- 源码证据：[pet_model.c](../../../core/picture/pet_model.c)（`#include "pet_model.h"`）；[CMakeLists.txt](../../../core/CMakeLists.txt)（`petanything_frames_model`）。

### C05 · picture 拖拽、布局与透明合成 — 已有共享源码

C++ 头文件算法；时间、坐标、像素由外部传入，不能把 core 全称纯 C。

- ESP32：BOX3 资源渲染路径已调用。
- Linux：可共享算法；需接输入与渲染循环。
- 登记入口：`esp32-box3-pets`。缺口：G02、G04。
- 源码证据：[pet_drag.h](../../../core/picture/pet_drag.h)（`pet_compositor.h`）；[pet_compositor.h](../../../core/picture/pet_compositor.h)（`#include <algorithm>`）；[pet_resources.cc](../../../ports/esp-bsp/pet_assets/pet_resources.cc)（`picture::Drag`）。

### C06 · PETPAK1 头与分段解析 — 可共享候选

标准 C++ 解析，无 IDF include；硬编码 73 帧、192×208、224×184、槽容量及 profile；摘要校验另做。结构体 memcpy 不能当跨端规范化序列化。

- ESP32：现有 BOX3 格式及测试保留。
- Linux：可复用同格式校验；通用包规格与文件安装器缺失。
- 登记入口：`esp32-box3-pets`。缺口：G03、G10。
- 源码证据：[pet_package.h](../../../ports/esp-bsp/pet_assets/include/pet_package.h)（`ParseHeader`）；[pet_package.h](../../../ports/esp-bsp/pet_assets/include/pet_package.h)（`BindSections`）；[test_pet_asset_pack.py](../../../tools/tests/test_pet_asset_pack.py)（`pet::BindSections`）。

### C07 · PictureTilt 加速度算法 — 可共享候选

标准 C++ 数学与外部时间输入；位置在 esp-idf 目录不等于依赖 IDF。保留当前标定、单位和逻辑画布假设。

- ESP32：BOX3 SC7A20H 输入桥接。
- Linux：算法可用；没有对应 Linux 传感器接入。
- 登记入口：`esp32-box3-pets`。缺口：G04。
- 源码证据：[picture_tilt.h](../../../ports/esp-bsp/pet_assets/include/picture_tilt.h)（`TiltSample Update`）；[pet_resources.cc](../../../ports/esp-bsp/pet_assets/pet_resources.cc)（`static PictureTilt`）。

### C08 · 嘴型包络与会话 token — 可共享候选

MouthEnvelope 只处理 PCM；DialogueSession 用 C++ atomic；可复用但保留采样节奏、会话取消语义。

- ESP32：已进入小智音频/会话。
- Linux：可作为共享小模块，不代表 AudioService 可整体移植。
- 登记入口：`esp32-live2d`、`esp32-box3-pets`。缺口：G05。
- 源码证据：[mouth_envelope.h](../../../link/xiaozhi/audio/mouth_envelope.h)（`float Process`）；[dialogue_session.h](../../../link/xiaozhi/session/dialogue_session.h)（`class DialogueSession`）。

### M01 · Live2D atri_runtime 行为层 — 混合依赖

模型行为可复用；时间、PSRAM/对齐分配、日志、生成动作和嵌入资源有 ESP/构建依赖。

- ESP32：保留现有 runtime 与资源 profile。
- Linux：测试 stubs 已有；正式 Linux 生命周期/分配与时间后端未接。
- 登记入口：`esp32-live2d`、`esp32-box3-pets`。缺口：G01、G03。
- 源码证据：[atri_runtime.c](../../../projects/esp32/xiaozhi-live2d/live2d_components/atri_runtime/atri_runtime.c)（`heap_caps_aligned_alloc`）；[atri_runtime.c](../../../projects/esp32/xiaozhi-live2d/live2d_components/atri_runtime/atri_runtime.c)（`esp_timer_get_time`）；[esp_timer.h](../../../projects/esp32/xiaozhi-live2d/live2d_components/atri_runtime/tests/stubs/esp_timer.h)（`esp_timer_get_time`）。

### M02 · V2 EAF 应用与六轴体感 — 混合依赖

行为策略与 QMI8658 采样、FreeRTOS 队列、时间、随机、BSP/EAF 显示混合。

- ESP32：CO5300/CST820/QMI8658 原链路，依赖修补后的 esp_emote_gfx。
- Linux：没有完整 EAF+体感播放器；不能用 BOX3 加速度算法宣称等价。
- 登记入口：`esp32-frames`。缺口：G04。
- 源码证据：[pet_motion.c](../../../projects/esp32/frames/main/pet_motion.c)（`xQueueOverwrite`）；[pet_controller.c](../../../projects/esp32/frames/main/pet_controller.c)（`esp_timer_get_time`）；[pet_board.c](../../../projects/esp32/frames/main/pet_board.c)（`init_graphics`）。

### M03 · BOX3 三后端、背景及资源激活 — 混合依赖

同一源文件混有 miniz 帧解码、模型选择、绘制、esp_partition mmap、HTTP、NVS 和任务请求交接。

- ESP32：现有 pet0/pet1/bg0/bg1 路径；模型持有映射生命周期。
- Linux：缺文件/SD资源后端、更新交接及完整宿主，不能仅改路径。
- 登记入口：`esp32-box3-pets`。缺口：G03、G04、G10。
- 源码证据：[pet_resources.cc](../../../ports/esp-bsp/pet_assets/pet_resources.cc)（`bool Load(const esp_partition_t* partition)`）；[pet_resources.cc](../../../ports/esp-bsp/pet_assets/pet_resources.cc)（`bool DecodeFrame`）；[pet_resources.cc](../../../ports/esp-bsp/pet_assets/pet_resources.cc)（`void ProcessUpdates`）；[CMakeLists.txt](../../../ports/esp-bsp/pet_assets/CMakeLists.txt)（`idf_component_register`）。

### P01 · ESP 显示、触摸与板级硬件 — 平台/板级实现

Board 持有总线和 codec；PetLive2DDisplay 持有渲染任务、LVGL port、刷新与资源交接。

- ESP32：按 V1/V2/S31/正点原子 BOX3 分别保留配置。
- Linux：画布/坐标约定可参考；显示提交、输入驱动、锁与任务另接。
- 登记入口：`esp32-live2d`、`esp32-box3-pets`、`esp32-s31-live2d`。缺口：G02、G04。
- 源码证据：[pet_live2d_display.cc](../../../link/xiaozhi/display/pet_live2d_display.cc)（`pet::ProcessUpdates`）；[pet_live2d_display.cc](../../../link/xiaozhi/display/pet_live2d_display.cc)（`xTaskCreatePinnedToCore`）；[atk_box3_live2d.cc](../../../link/xiaozhi/boards/alientek/atk-dnesp32s3-box3-live2d/atk_box3_live2d.cc)（`GetAudioCodec()`）。

### L01 · Linux/桌面 Live2D 示例 — 平台/板级实现

有 X11、LVGL、文件加载、单调时钟和无窗口 flush；对应示例不是统一 Linux 平台服务。

- ESP32：仅复用核心/像素逻辑，不引入 X11。
- Linux：已有可读入口；headless 不等于模型显示，默认宿主构建不等于 Linux 实测。
- 登记入口：`rk3506-live2d`、`desktop-live2d`。缺口：G02。
- 源码证据：[main.c](../../../projects/linux/rk3506-live2d/examples/linux_lvgl_x11/src/main.c)（`clock_gettime`）；[main.c](../../../projects/linux/rk3506-live2d/examples/linux_lvgl_x11/src/main.c)（`X11/Xlib.h`）；[main.c](../../../projects/linux/rk3506-live2d/examples/linux_lvgl_headless/src/main.c)（`static void flush_cb`）。

### L02 · RK3506 板级脚本与交叉构建 — 平台/板级实现

板脚本通过 spidev ioctl 和 input event 操作；交叉脚本生成 Core probe 和库。用户确认过板级运行，当前统一应用衔接仍缺。

- ESP32：不复用 Linux ioctl 到 ESP 驱动。
- Linux：已有硬件基线；需连接 SDK 帧与触摸，复核设备节点和显示生命周期。
- 登记入口：`rk3506-st7796`、`rk3506-live2d`。缺口：G02。
- 源码证据：[st7796_test.py](../../../boards/rk3506-st7796/st7796_test.py)（`fcntl.ioctl`）；[st7796_touch_demo.py](../../../boards/rk3506-st7796/st7796_touch_demo.py)（`/dev/input/event1`）；[build_rk3506_zig.sh](../../../projects/linux/rk3506-live2d/scripts/build_rk3506_zig.sh)（`TARGET=`）；[README.md](../../../projects/linux/rk3506-live2d/examples/linux_fbdev/README.md)（`Initial purpose`）。

### M04 · 小智主循环、状态机和 MCP — 混合依赖

Application 依赖事件组/Board/Display；状态机有 esp_log；MCP 工具直连 Board、显示、应用与 ESP 线程配置。

- ESP32：保持现有应用入口和硬件所有权。
- Linux：可共享状态/协议语义；缺 Linux 应用集成和按能力注册工具的实现。
- 登记入口：`esp32-live2d`、`esp32-box3-pets`、`esp32-s31-live2d`。缺口：G01、G08。
- 源码证据：[application.cc](../../../link/xiaozhi/application/application.cc)（`xEventGroupWaitBits`）；[device_state_machine.cc](../../../link/xiaozhi/application/device_state_machine.cc)（`esp_log.h`）；[mcp_server.cc](../../../link/xiaozhi/session/mcp_server.cc)（`esp_pthread.h`）。

### M05 · 小智 WebSocket/MQTT/UDP — 混合依赖

消息/会话语义可复用；连接经 Board.GetNetwork，配置经 Settings，握手用事件组，MQTT 重连用 esp_timer。

- ESP32：保留当前网络实现和消息版本。
- Linux：缺对现有接口的 Linux 网络、配置、握手/回调适配。
- 登记入口：`esp32-live2d`、`esp32-box3-pets`、`esp32-s31-live2d`。缺口：G01、G06。
- 源码证据：[websocket_protocol.cc](../../../link/xiaozhi/protocols/websocket_protocol.cc)（`GetNetwork()`）；[websocket_protocol.cc](../../../link/xiaozhi/protocols/websocket_protocol.cc)（`xEventGroupWaitBits`）；[mqtt_protocol.cc](../../../link/xiaozhi/protocols/mqtt_protocol.cc)（`esp_timer_create`）。

### M06 · 小智音频流水线 — 混合依赖

C++ deque/mutex/condition_variable 与 FreeRTOS/esp_timer、esp_opus、重采样/AFE/唤醒及 I²S 混合；Stop 不能推导安全热卸载。

- ESP32：沿用 AudioService、板级 codec 和现有输入输出所有权。
- Linux：缺录放音/Opus包装/可选算法后端、任务退出及嘴型时序的真实运行集成。
- 登记入口：`esp32-live2d`、`esp32-box3-pets`。缺口：G01、G05。
- 源码证据：[audio_service.h](../../../link/xiaozhi/audio/audio_service.h)（`condition_variable`）；[audio_service.h](../../../link/xiaozhi/audio/audio_service.h)（`esp_opus_enc.h`）；[audio_service.cc](../../../link/xiaozhi/audio/audio_service.cc)（`void AudioService::Stop`）；[audio_codec.h](../../../link/xiaozhi/audio/audio_codec.h)（`driver/i2s_std.h`）。

### P02 · 配置与 Wi-Fi 配网 — 平台/板级实现

Settings 直接 NVS；WifiBoard 接已有 Wi-Fi 组件/AP配置/省电，不是通用连接服务。

- ESP32：保留 78__esp-wifi-connect 版本和 override。
- Linux：缺配置后端、设备身份来源、网络管理与对应配网 UX。
- 登记入口：`esp32-live2d`、`esp32-box3-pets`、`esp32-s31-live2d`。缺口：G06。
- 源码证据：[settings.cc](../../../link/xiaozhi/session/settings.cc)（`nvs_open`）；[wifi_board.cc](../../../link/xiaozhi/provisioning/wifi_board.cc)（`#include`）；[wifi_station.cc](../../../ports/esp-bsp/wifi/78__esp-wifi-connect/wifi_station.cc)（`#include`）。

### P03 · 小智固件 OTA 与激活 — 混合依赖

版本/激活/服务发现与 eFuse/HMAC/esp_ota 分区更新同处；不能禁用所有 OTA 流程后仍假定语音激活可用。

- ESP32：分区及是否自动替换按板配置。
- Linux：激活协议可参考；缺设备身份适配和 Linux 程序升级机制。
- 登记入口：`esp32-live2d`、`esp32-box3-pets`、`esp32-s31-live2d`。缺口：G06、G07。
- 源码证据：[ota.cc](../../../link/xiaozhi/ota/ota.cc)（`Ota::CheckVersion`）；[ota.cc](../../../link/xiaozhi/ota/ota.cc)（`esp_ota_begin`）；[ota.cc](../../../link/xiaozhi/ota/ota.cc)（`Ota::GetActivationPayload`）。

### P04 · 小智电源与电池 — 平台/板级实现

通用计时策略与 esp_sleep/esp_pm/LVGL/PMIC、ADC 混合。存在模块不等于当前板启用。

- ESP32：按实际 PMIC、背光、codec 和唤醒线路绑定。
- Linux：缺电池/亮度/休眠能力适配；不能把 MCU deep sleep 直接映射成整机关机。
- 登记入口：`esp32-live2d`、`esp32-box3-pets`、`esp32-s31-live2d`。缺口：G08。
- 源码证据：[sleep_timer.cc](../../../link/xiaozhi/power/sleep_timer.cc)（`esp_sleep.h`）；[power_save_timer.cc](../../../link/xiaozhi/power/power_save_timer.cc)（`esp_pm_configure`）；[axp2101.cc](../../../link/xiaozhi/power/axp2101.cc)（`#include`）。

### C09 · 独立 Agent 文本命令解析 — 可共享候选

remote_protocol.c/h 只依赖标准 C，可作为独立协议解析候选；不是小智协议。

- ESP32：现有 remote_wireless/gateway 调用。
- Linux：可复用解析源码；未登记独立 Linux 设备端构建目标。
- 登记入口：`esp32-live2d-agent`。缺口：G09。
- 源码证据：[remote_protocol.c](../../../projects/esp32/live2d-agent/components/remote_protocol/remote_protocol.c)（`remote_protocol_parse_text`）；[remote_protocol.h](../../../projects/esp32/live2d-agent/components/remote_protocol/include/remote_protocol.h)（`#include <stdbool.h>`）。

### P05 · 独立 Agent 无线、队列和 PCM — 混合依赖

NimBLE/esp_wifi/esp_mqtt、FreeRTOS 队列、PSRAM 环形缓冲、I²S PCM；保留 ACK/回压语义。

- ESP32：独立于小智的原获奖基线。
- Linux：缺 Linux 设备端传输/队列/PCM backend；PC 客户端不能冒充此服务端。
- 登记入口：`esp32-live2d-agent`。缺口：G09。
- 源码证据：[remote_wireless.c](../../../projects/esp32/live2d-agent/components/remote_wireless/remote_wireless.c)（`host/ble_gatt.h`）；[remote_dispatch.c](../../../projects/esp32/live2d-agent/components/remote_dispatch/remote_dispatch.c)（`xQueueCreate`）；[gateway_wifi.c](../../../projects/esp32/live2d-agent/components/gateway_wifi/gateway_wifi.c)（`esp_mqtt_client_init`）；[audio_tone.c](../../../projects/esp32/live2d-agent/components/audio_tone/audio_tone.c)（`i2s_channel_write`）。

### T01 · Agent 上位机与 MCP/TTS 工具 — 混合依赖

TS protocol/interaction-core 可在兼容 JS 环境复用；BlueZ transport 依赖 Node 子进程、Python dbus、Linux BlueZ；Electron/Android 分别构建。

- ESP32：通过设备协议交互，不编入 MCU 核心。
- Linux：已有 Linux 控制端 transport；不是通用手机 BLE 或 Linux 小智宿主。
- 登记入口：`live2d-agent-tools`。缺口：G09。
- 源码证据：[index.ts](../../../apps/live2d-agent-tools/packages/transport-bluez/src/index.ts)（`node:child_process`）；[index.ts](../../../apps/live2d-agent-tools/packages/transport-bluez/src/index.ts)（`import dbus`）；[agent-transport.ts](../../../apps/live2d-agent-tools/packages/interaction-core/src/agent-transport.ts)（`AgentTransport`）。

### V01 · OpenMV 剥离算法与 Python 模块 — 混合依赖

CMake 仅编译算法子集；Python 开发依赖和 ARM 条件汇编影响移植；未接宠物行为。

- ESP32：无已登记 ESP32 视觉集成。
- Linux：有宿主样图入口；RV1106摄像头/交叉链与 AArch64 分支仍有缺口。
- 登记入口：`openmv-minimal`。缺口：G11。
- 源码证据：[CMakeLists.txt](../../../vision/openmv/CMakeLists.txt)（`find_package(Python3`）；[fmath.h](../../../vision/openmv/imlib/fmath.h)（`#if (__ARM_ARCH >= 7)`）；[INTEGRATION.md](../../../vision/openmv/INTEGRATION.md)（`未实现 sensor`）。

### Z01 · 通用 OS 适配与额外 RTOS 后端 — 缺实现

当前没有可发布的统一 OS adapter；SDK ports 多处仅 README，RT-Thread/Zephyr 明确 placeholder。

- ESP32：ESP-IDF 原生工程可用不等于抽象层已完成。
- Linux：Linux 示例不等于通用 ports/linux 实现；FreeRTOS POSIX 未接入本仓库应用。
- 登记入口：无对应已实现入口。缺口：G01、G12。
- 源码证据：[README.md](../../../projects/linux/rk3506-live2d/ports/README.md)（`placeholder`）；[README.md](../../../projects/linux/rk3506-live2d/ports/rtthread/README.md)（`placeholder`）；[README.md](../../../projects/linux/rk3506-live2d/ports/zephyr/README.md)（`placeholder`）。

### Z02 · 通用游戏宿主与动态包执行 — 缺实现

现有游戏 SDK 为规格/声明；通用运行宿主、动态安装与跨端迁移未实现。

- ESP32：静态游戏接入也需真实实现验证。
- Linux：PC/Web 宿主亦未实现；候选调研代码不算产品入口。
- 登记入口：无对应已实现入口。缺口：G10、G13。
- 源码证据：[README.md](../../../docs/design/game-sdk-v0.1/README.md)（`本目录示例仅验证清单与声明`）；[README.md](../../../docs/design/portable-platform/README.md)（`未实现通用安装器`）。

## 4. 三条实际调用链

### BOX3 三类宠物与背景更新

`atk_box3_live2d.cc` 创建硬件与 `PetLive2DDisplay`；其 render loop 在 `CONFIG_PET_RESOURCE_OTA` 分支中调用 `pet::ProcessUpdates()` 和 `pet::Render()`，默认开关见 [sdkconfig.defaults.box3-pets](../../../projects/esp32/xiaozhi-live2d/sdkconfig.defaults.box3-pets)。

`pet_resources.cc` 负责 Flash 映射、模型对象、帧解压、背景、HTTP 更新请求和 NVS 活动槽。下游才分别调用 `atri_runtime`、`osp_*`、`pet_model`/`picture::Drag`。因此不能将整个 `pet_resources.cc` 移到 core 后就称为统一运行时。

HTTP 写备用槽并把切换请求交给渲染任务；模型创建/销毁与映射寿命必须一致。Linux 将来读取文件也要保留这一所有权约束。共享算法提取与存储事务适配是两个工作项。

### 小智会话与宠物表现

`Application` → `AudioService` / `WebsocketProtocol` 或 `MqttProtocol` → 板级 codec / network；对话状态和 PCM 嘴型进入 display/runtime。

音频队列已经部分使用 C++ deque/mutex/condition_variable。保留 FreeRTOS POSIX 并不能自动解决 ESP Opus、I²S、AFE、定时器与回调线程的问题；Linux 适配必须保留取消 token、播放 generation 和尾音完成语义。详细风险见 [FreeRTOS 迁移分析](freertos-to-linux.md)。

### 独立 Live2D Agent

`remote_wireless` / `gateway_wifi` → `remote_protocol` → `remote_dispatch` → 模型命令或 `audio_tone`。其 BLE/MQTT PCM、ACK/回压与小智的 Opus 会话不同。

PC 工具的 BlueZ transport 是客户端，并不是 Linux 版 `remote_wireless` 或小智服务。两条协议主线继续独立；本次没有新增协议转换。

## 5. 由现有依赖反推的平台边界

下表是待适配职责，**不是新 API 声明**。

| 边界 | 现有 ESP32 实现 | 已有 Linux 片段 / 缺口 | 必须保留的语义 |
|---|---|---|---|
| 时间 | esp_timer、FreeRTOS tick | X11 示例有 CLOCK_MONOTONIC；统一入口缺 | 单位、单调性、暂停/恢复与超时 |
| 任务/同步 | FreeRTOS 与 C++ 同步混用 | 小智原生 OS adapter / POSIX 目标均未接 | any/all 清位、持久等待条件、取消、退出等待、回调所属线程 |
| 内存 | heap_caps、PSRAM、内部/DMA、aligned_alloc | 宿主分配分散在示例 | 对齐、峰值、所有权；PSRAM 总量不能替代 DMA 可用块 |
| 资源读取 | 嵌入符号、Flash mmap、EAF、本地素材 | SDK 有文件加载；无统一资源对象 | 借用指针保持有效、边界与解码失败清理 |
| 显示 | esp_lcd、esp_lvgl_port、渲染任务 | X11/headless 和 RK SPI 脚本分离 | RGB565 字节序、A8、步幅、刷新完成、单一屏幕持有者 |
| 输入/IMU | 板级触摸、按键、QMI8658/SC7A20H | RK input 脚本；未接统一逻辑输入 | 坐标旋转/缩放、down/up/cancel、单位、缺传感器能力 |
| 音频 | I²S/codec、esp_opus、AFE | 对现有小智接口无 Linux 音频实现 | 格式/帧长、打断、背压、设备关闭与尾音 |
| 网络/配置 | Board.GetNetwork、ESP Wi-Fi、NVS | PC BlueZ 是另一角色；设备后端缺 | 重连、身份、凭据存储、握手先到/后等、不阻塞接收循环 |
| 更新 | esp_ota 与 pet 资源双槽各自存在 | 通用 Linux 文件安装/应用更新缺 | 固件与数据分开、校验、激活、失败保留与恢复 |
| 电源 | PMIC/ADC/背光、esp_sleep/esp_pm | 缺对应 PetAnything 服务接入 | 平台能力、音频/显示协调，不把服务退出当整机关机 |

### 包格式的可移植性边界

[打包器](../../../tools/pet_asset_pack.py) 使用 `struct.Struct('<8s9I3f2I32s')`；C++ 端通过 `memcpy` 读到 `Header`，仅静态断言总大小。当前读法不能自动视为任意大小端/布局通用协议。未来扩展平台应明确小端、浮点表示及字段解码；本次没有改格式或解析器。

当前 Picture profile 固定 192×208、73 帧，背景固定 224×184；解析器存在不意味着任意分辨率和图片可直接输入。导出/转换工具与设备解码支持需一起核对。现有 SD 设计不等于已有 SD 资源实现。

## 6. 缺口登记

待适配不等于本轮实现任务。没有为填表新增桩函数、空接口、虚假返回值或平台目录。

| ID | 缺口 | 当前状态及证据 | 后续必要工作 |
|---|---|---|---|
| G01 | OS 服务与生命周期 | **混合依赖待拆**：FreeRTOS、esp_timer、C++ 同步混用，未登记统一 OS adapter。 | 明确时间单位、事件清位、取消、线程归属和销毁；不实现整套 RTOS 仿制层。 |
| G02 | Linux 画面与输入闭环 | **已有碎片，缺统一接入**：X11/headless、RK SPI/input 脚本与 ARM probe 分离。 | 连接模型画面和逻辑输入；确认像素字节序、旋转、刷新完成与取消。 |
| G03 | 资源读取与所有权 | **平台实现待适配**：Model 借用 Mapping 数据，文件缓冲不能直接替代 Flash mmap。 | 明确分配对齐、拥有/借用、释放时机、峰值和失败恢复；文件/SD 后端尚缺。 |
| G04 | picture 播放与体感 | **部分共享，完整 Linux 接入缺失**：V2 EAF+QMI8658 与 BOX3 miniz+SC7A20H 两条链并存。 | 分别适配解码/传感器/坐标，缺陀螺仪时不宣称六轴等价。 |
| G05 | Linux 小智音频 | **后端与生命周期缺失**：ESP I²S/codec、esp_opus、AFE/唤醒、任务管理尚未接 Linux。 | 验证 PCM、编码、一条协议、打断代次、尾音与安全退出。 |
| G06 | 连接、身份与配置 | **后端缺失**：Board.GetNetwork、Settings/NVS、Wi-Fi AP 与身份依赖 ESP。 | 分别接网络、配置、设备身份，保留握手先到/后等与重连语义。 |
| G07 | Linux 程序更新 | **缺实现**：esp_ota 写镜像与激活/服务发现混合，不能作为 Linux 安装器。 | 保留激活，分离程序更新、内容更新与启动恢复。 |
| G08 | MCP 与电源能力 | **工具/驱动适配缺失**：MCP 直连 Board/Display，电源依赖 esp_sleep/esp_pm/PMIC。 | 按真实设备能力接系统服务；不把 deep sleep 直接等同整机关机。 |
| G09 | 独立 Agent 与上位机 | **部分已有，设备后端不全**：文本解析/TS 客户端可复用，BLE/MQTT/PCM 设备端仍依赖 ESP；BlueZ 是客户端。 | 保留独立协议、ACK/回压；设备与控制端、手机与桌面分别验收。 |
| G10 | SD/文件/网络统一安装 | **ESP 已有资源更新，通用实现缺失**：PETPAK1 固定 profile/尺寸；HTTP 到 Flash 槽与 NVS 活动记录已存在。 | 缺文件后端、离线依赖、统一事务/恢复与兼容判断；本轮只登记。 |
| G11 | OpenMV 架构与摄像头 | **已知兼容问题及接入缺失**：CMake 编译算法子集/Python 模块；AArch64 分支有历史失败，未接宠物。 | 确认目标架构构建，摄像头及事件链另做；RV1106 与 RK3506 分开。 |
| G12 | 额外 RTOS 与 POSIX 运行目标 | **未接入**：RT-Thread/Zephyr 为 placeholder；注册表无对应应用或 FreeRTOS POSIX 入口。 | 成熟 BSP 加实际构建/测试/板级验收之后才能声明支持。 |
| G13 | 游戏宿主与跨端迁移 | **仅设计**：Game SDK 有声明/清单示例，未登记可运行宿主或安装游戏。 | 先验证真实回调、存档与退出；不新增假样例。 |

## 7. 后续顺序与维护边界

1. 先验证已有共享核心与模型数据约定，再明确时间、资源所有权、显示提交和逻辑输入。
2. 从现有 ESP-IDF、Linux 示例各接一条真实路径；补齐 RK 统一入口时核对用户已跑通工程和当前导入链路，不否认历史板端结果。
3. 小智与独立 Agent 分开适配；先处理网络/音频生命周期，不先搭完整 FreeRTOS API 仿制层。
4. 一个成熟 BSP 的额外 RTOS 接到相同边界之后再验收；没有 build/test/板级证据前仍标待接入。
5. 安装事务、游戏宿主、跨端状态迁移继续作为独立方案，不因本次审计升级为已实现功能。

不合并 V1 SH8601/FT3168、V2 CO5300/CST820（独立 Agent 原包触摸命名另核）、S31 ST7796、正点原子 BOX3 ST7789V2/CHSC5432/SC7A20H、RK3506 ST7796/FT6336U 的配置。小智 V1/BOX3 为 IDF 5.5.5，S31 为现有 6.1 preview 入口，不能只因都使用 FreeRTOS 就共用 sdkconfig。

不要求所有模块创建线程。picture/Spine/模型计算优先由宿主传入时间/输入并调用；确有并发需求的服务才接任务与同步。不能为统一接口抹掉像素格式、存储寿命、设备能力和内存属性。

## 8. 本轮验证与限制

- 已执行 `python3 tools/petctl.py list`，核对登记入口；没有新增支持项。
- 已执行 `python3 tools/petctl.py doctor`，工具/本地路径 0 项缺失。它不验证工具链版本、编译成功、Linux 运行或硬件状态。
- 静态一致性检查通过：26 个条目、13 项缺口、76 个文件/定位符引用均有效；项目 ID 均可在注册表查到，5 份涉及文档中的 171 个本地链接有效。
- `python3 tools/petctl.py verify` 通过：3,011 个共享源码链接、7,583 个导入文件（91 项既有集成修改），跳过 938 项本地依赖，0 项差异。这是完整性核对，不是运行或硬件认证。
- 逐引用的实际路径、定位行与审阅时 SHA-256 保存于 `.local/validation/platform-dependency-audit-2026-10-29.json`，作为本轮静态审阅快照，不覆盖任何导入 provenance。
- 本轮未执行新的主机构建、运行测试、交叉编译或板端测试。旧报告的成功/失败仅作历史背景。
- 模型、第三方运行时和私有配置仍在本仓库 `.local`；未复制配网值到报告，未修改 `provenance`。源码证据按仓库内真实路径定位，避免把软链接别名误算为多套实现。

关联资料：[模块导航](../../module-map.md)、[BOX3 复盘](../../box3-port-lessons.md)、[平台设计](README.md)、[游戏规格](../game-sdk-v0.1/README.md)。如本文与更早的目录概述冲突，以当前源文件和这次限定范围的审阅为准，并在后续实际修改时更新对应集成说明。

