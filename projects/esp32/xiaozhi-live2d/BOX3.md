# 正点原子 BOX3 / PetAnything Live2D 移植

目标板：DNESP32S3B3 / ATK-DNESP32S3-BOX3，ESP32-S3、16 MB Flash、8 MB PSRAM。
与乐鑫 ESP32-S3-BOX-3 不同。资料入口：[正点原子官方目录](https://wiki.alientek.com/docs/Boards/IoT/DNESP32S3B3/TOC/)。

## 当前状态

2026-10-27：Live2D 迁移固件已构建、烧录并连续采集运行300秒。2026-10-28 用户确认 Klee 动画、方向/颜色和触摸拖动可用；用户随后明确小智尚未测试，对话及声音仍待验证；这是用户实物观察，不是新一轮串口测试。

| 项目 | 证据 |
|---|---|
| 构建/主机检查 | ESP-IDF 5.5.5 构建通过；65项主机测试及真实模型ASan/UBSan通过 |
| 写入 | esptool摘要校验通过；目标与原16 MiB备份设备身份一致，未全擦/NVS未列入写入范围 |
| 外设初始化 | AW9523B ID=0x23及方向读回通过，CHSC类型=0x05，ES8311/ES7210初始化完成 |
| 运行 | Klee加载；Wi-Fi连接、MQTT连接及激活后进入idle；约300秒累计1050次渲染 |
| 稳定性窗口 | 修正版300秒日志：0次看门狗告警、0次panic/abort；仅首次USB触发的启动标记 |
| 资源 | 稳态内部空闲111,363–111,387字节，PSRAM空闲6,137,344字节；此窗口未见持续下降 |
| 耗时 | 稳态每帧渲染与提交274–275ms，含显示锁等待，不称为屏幕实测刷新率 |
| 原板回归 | 最终共享显示接口与功能开关修改后，微雪V1完整交叉构建通过；未重新烧录V1 |
| 用户实物确认（2026-10-28） | Klee 活动、方向/颜色、触摸拖动可用；小智对话、声音和嘴音同步仍待验证 |

当前应用5,107,744字节，6 MiB槽剩余1,183,712字节；资源923,405字节。
应用SHA256：`1d990c3306eab988d4c15cabac93938f82fe575cd4aaf29b5f41619a4b29811d`。
原Flash、当前应用副本和验证摘要在`.local/validation/alientek-box3/`。
这证明当前日志窗口内启动和渲染运行，不是长期稳定性或完整人机交互认证。

## 代码如何组合

```mermaid
flowchart LR
    Board[PetBox3 / 唯一硬件初始化] --> I2C[共享 I2C]
    I2C --> Touch[CHSC5432 输入快照]
    I2C --> Codec[BoxAudioCodec]
    I2C --> Power[AW9523B 电源与背光]
    Codec <--> Audio[既有 AudioService]
    Audio -->|嘴型包络| Display[PetLive2DDisplay]
    Touch -->|屏幕坐标| Display
    Display -->|视口逆映射后的输入| Runtime[既有 atri_runtime / Klee]
    Runtime -->|448x368 RGB565| Display
    Display --> LVGL[SpiLcdDisplay / LVGL port]
    LVGL --> LCD[ST7789V2 / 320x240]
```

- 完整应用仍为本工程的小智 2.4.2；网络、Opus 音频、MCP、激活沿用 `link/xiaozhi`。
- 新板入口为 `link/xiaozhi/boards/alientek/atk-dnesp32s3-box3-live2d`，工程旧布局中的对应目录为相对链接。
- Board 持有唯一 I²C/SPI 初始化，音频 codec 共享 I²C；ES8311/ES7210 使用原 BoxAudioCodec。
- AW9523B 使用自己的寄存器，初始化验证 ID 和方向读回；不沿用 TCA95xx 方向寄存器。
- CHSC5432 轮询按下/释放，输入快照映射到屏幕横坐标；渲染适配再逆映射到原 448×368 模型画布。
- `link/xiaozhi/display/pet_live2d_display.*` 复用原 V1 的模型渲染与对话覆盖层逻辑，显示传输使用现有 SpiLcdDisplay/LVGL port；`pet_viewport.h` 独立计算等比视口。
- 既有 `atri_runtime` 及 Klee 模型未改。内部渲染 224×184，逻辑画布 448×368，物理屏 320×240，视口 290×238。
- `PET_LIVE2D_SESSION` 功能开关覆盖会话隔离、音频嘴型与定制 OTA 策略；V1 和 BOX3 启用，S31 保持默认关闭。
- 音频初始化后允许模型分配，不等 Wi-Fi 连接完成才显示宠物。

BOOT 短按使用宠物会话入口 `ToggleDialogueMode()`（2026-10-28 修正旧入口导致 Connecting 停留的问题），长按进入配网；K1/K2 调整音量。背光只支持 AW GPIO 开关，非零亮度值均为开启，不能宣称 PWM 调光。充电控制、充电状态和外扩引脚保持输入，未实现电池电量、低电关机/休眠控制。IMU 暂不可用，不伪造数据；摄像头未初始化。

## 独立构建

仓库根入口：

```sh
python3 tools/petctl.py doctor esp32-box3-live2d
python3 tools/petctl.py build esp32-box3-live2d
python3 tools/petctl.py test esp32-box3-live2d
```

工具链为 ESP-IDF 5.5.5，来源沿用 `.local/toolchains.json` 或显式环境变量。新入口调用 `build-box3.sh`，使用 `build-box3/` 和 `sdkconfig.box3`；微雪 V1 仍用原入口和配置。两者共享依赖锁和生成资源，不并行构建。

本入口只构建，不烧录。不要用本工程原 `build-live2d.sh` 构建 BOX3。固件包含本地模型资源，公开克隆仍需按 `INTEGRATION.md` 准备。

新分区 `partitions/box3-live2d-16m.csv` 保留原 NVS、otadata、phy 地址，两个应用槽各 6 MiB，资源分区位于 0xc20000、大小 0x3e0000。必须依据生成镜像/flash 参数检查所有范围后写入；旧 assets 地址不同，不能只更新 app。

此次首次写入使用生成的 `build-box3/flash_args`：bootloader 位于0x0，partition-table位于0x8000，ota_data_initial位于0xd000，应用位于0x20000，资源位于0xc20000。修正任务调度时，逐项确认其他镜像摘要未变，才只更新0x20000的应用。设备标识在烧录前与完整备份日志核对一致；未执行全擦。

## 验证与边界

主机检查新增 CHSC 数据有效性、释放与坐标边界，以及完整视口逆映射；复用原模型 sanitizer 和音频会话测试。它们不证明屏幕方向、触摸手感、真实音频或网络服务。

架构仍有待解耦之处：模型画布与 PSRAM 分配是既有 ESP32 运行时约束；新的 SPI 显示适配尚未回迁到 V1 的专用旋转/刷新实现；UI 与小智 Application 仍有关联。此次不声称建立了统一三后端跨平台 HAL。

官方板上加速度计为 [SC7A20H](https://wiki.alientek.com/docs/Boards/IoT/DNESP32S3B3/example-idf/sc7a20h/)，不是原 V1 的 QMI8658 六轴器件。当前适配没有启动它，输入中的 IMU 标记为不可用；不得声称已保留原板的全部姿态互动。

架构判断：现有模型核心和小智连接/音频确实可复用，但原板宏、固定屏幕变换和任务核绑定会阻碍直接换板。本次通过功能配置、独立 Board、视口映射和可选任务核配置处理了这几个实际问题。完整平台解耦仍未完成；本轮只验证 Live2D 路径，Spine/帧序列未移植到 BOX3。

原 Flash 与本次日志保存在 `.local/validation/alientek-box3/`，包含设备私有状态，不公开。

## 调度问题修正记录

初版渲染与 LVGL 均绑定 CPU 1；实板启动联网阶段 IDLE1 两次看门狗告警。
SPI 显示构造函数新增可选任务核参数，默认值保持原行为；BOX3 显示选择 CPU 0，模型渲染仍在 CPU 1。
没有关闭看门狗或延长超时。修正版已重新构建和烧录；300秒新日志未再出现告警，稳态渲染与提交从约343–364ms降至274–275ms。初版告警日志保留，没有覆盖成成功记录。

## 后续验证任务（2026-10-28）

用户要求继续验证 BOX3 的 Spine、图片帧序列、同类/跨类模型 OTA，以及独立背景更新。当前房间图作为初始背景，后续普通图片应可转换使用。这些新增项目仍待实现与实测，不由上述 Live2D 验收覆盖。

备用 Wi-Fi 由维护者提供，私有配置保存在仓库 `.local/config/box3-wifi.json`（权限 0600）。后续授权烧录/配网时读取此文件并保留已有网络；不要把口令复制进源码、Skill、公开日志或命令参数。仅保存此文件不会改变设备 NVS；设备端写入和实际连接要另行记录。现有小智按扫描信号强度选择已保存网络，“备用”表示额外可用网络，不代表已有严格主备优先级。

2026-10-28 验收澄清：用户随后明确表示“小智还没有测”。上文对早先“都可以”回复的对话/音频推断撤回；画面/触摸确认不扩大为小智语音通过。当前新固件的小智对话、实际声音仍待用户测试。
