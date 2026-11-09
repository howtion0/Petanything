# 现有小智 + ESP32 + Live2D 融合说明

本文是现有实现的导读，不是一份待实现的新架构。只根据仓库中的实际代码说明如何融合、如何构建和哪些能力尚未验证。两个完整工程通过本专区`apps/`进入，物理位置仍是根目录`projects/esp32/`。

## 1. 从什么入口开始

| 目的 | 文件／目录 |
|---|---|
| 已有V1融合版 | [apps/esp32-s3-v1](apps/esp32-s3-v1) |
| S31显示移植版 | [apps/esp32-s31](apps/esp32-s31) |
| 启动与对话状态机 | 各工程`main/application.cc`、`application.h`、`device_state_machine.cc` |
| V1板卡 | `apps/esp32-s3-v1/main/boards/waveshare/esp32-s3-touch-amoled-1.8-live2d/` |
| S31板卡 | `apps/esp32-s31/main/boards/espressif/esp32-s31-cb-v1-1-live2d/` |
| 模型行为层 | 各工程`live2d_components/atri_runtime/` |
| 已共用音频、协议 | [audio](audio)、[protocols](protocols) |
| 激活／升级 | [ota](ota)、[OTA说明](ota/README.md) |
| 电源与显示亮度公共代码 | [power](power) |
| 配网与网络省电衔接 | [provisioning/wifi_board.cc](provisioning/wifi_board.cc) |
| 基础Wi-Fi组件 | [78__esp-wifi-connect](../../ports/esp-bsp/wifi/78__esp-wifi-connect) |

这里保留完整小智应用的显示、工具、语言资源、状态机、配置和上游板卡目录。上游板卡数量不代表PetAnything已经适配这些板卡。本轮验证范围是项目注册表中的V1、S31等入口。

## 2. 已有融合方式：小智持有硬件，Live2D作为显示与行为层

V1板类继承`WifiBoard`，构造顺序为：

1. `InitializeCodecI2c()`创建I²C总线。
2. `InitializeTca9554()`处理IO扩展和复位时序。
3. `InitializeAxp2101()`在同一I²C总线上创建PMIC实例。
4. `InitializeSpi()`创建屏幕SPI总线。
5. `InitializeSH8601Display()`创建panel IO、panel、`Live2DDisplay`和自定义亮度对象，恢复保存亮度。
6. `InitializeInput()`创建使用共享I²C的触摸／IMU输入。
7. `InitializeButtons()`和`InitializeTools()`注册按键与已有工具。

板类提供`GetDisplay()`、`GetAudioCodec()`、`GetBacklight()`、`GetBatteryLevel()`等小智既有接口。Live2D没有另建第二套I²C、SPI或音频硬件所有权。

`GetAudioCodec()`返回板级ES8311适配；应用完成音频初始化再请求联网，板级`StartNetwork()`先调用`display_->NotifyAudioReady()`，随后进入`WifiBoard::StartNetwork()`。这是当前融合版保留的启动衔接。

`Live2DDisplay`自身建立LVGL显示、RGB565 strip buffer与flush，处理屏幕方向／坐标与界面叠加。代码明确保留显示唤醒事件和LVGL锁。替换角色不需要再初始化一套屏幕驱动；调整flush和旋转属于板级改动，必须与当前显示路径一起检查。

`atri_runtime`历史名字保留，但V1当前嵌入Klee的`kelit.moc3`、512纹理和烘焙动作。不能根据目录名认定正在播放ATRI。共享PurismCore只处理模型核心；渲染器与行为层并不因此在ESP32和Linux之间完全一致。

## 3. 对话怎样进入宠物表现

读取顺序是`Application` → `AudioService`／协议 → 板级`Live2DDisplay` → `atri_runtime`。

- `AudioService`维护采集、编解码与输出任务；PCM输出计算嘴型包络。
- 显示层接收应用／音频状态，将嘴型、对话令牌与输入状态交给已有运行时。
- 对话取消和播放代次用于隔离旧音频、旧嘴型；触摸抢占与IMU是否参与由已有对话逻辑决定。
- 真实模型主机smoke覆盖动作变化、嘴型、IMU、对话输入隔离、held-touch过渡、逐帧无分配和分配失败清理。它不替代麦克风、扬声器或网络实测。
- 原始动作曲线由现有`prepare_klee_motions.py`转换到本地`klee_motions.h`；该生成资产没有变成共享开源代码的一部分。

完整语音和配网流程见[源码研究](../../docs/xiaozhi-research.md)。当前帧序列与Spine固件没有因为本次整理而获得语音连接能力。

## 4. 电源管理：存在什么，当前板实际用了什么

### 4.1 公共源码

V1和S31中以下12个文件逐字节相同，集中到了`power/`；原`main/boards/common/`路径通过相对链接继续编译：

| 文件组 | 现有职责 | 不能据此推断的能力 |
|---|---|---|
| `power_save_timer.cc/.h` | 周期计时、检查`Application::CanEnterSleepMode()`、睡眠／关机回调、可配置CPU省电与音频输入／唤醒处理 | 代码存在不表示当前板实例化或启用它 |
| `sleep_timer.cc/.h` | light/deep sleep计时与回调，LVGL暂停／恢复，定时唤醒，IDF5/6唤醒原因分支 | 不表示每块板已有正确GPIO唤醒线路 |
| `backlight.cc/.h` | 亮度状态、保存与恢复；由板级实现实际输出 | AMOLED命令不能当成所有LCD的PWM控制 |
| `adc_battery_monitor.cc/.h` | ADC电池监测基础实现 | 不适用于所有板的分压或电量曲线 |
| `axp2101.cc/.h` | AXP2101寄存器访问、电量／充电状态等 | 不代表S31使用同一PMIC |
| `sy6970.cc/.h` | 另一种电源芯片的上游实现 | 在当前V1中并非AXP2101的替代品 |

### 4.2 V1实际连接

- 板级`Pmic : Axp2101`使用I²C地址`0x34`，原代码设置电源轨、PWR长按关机及充电寄存器。
- `GetBatteryLevel()`读取PMIC充电、放电与电量状态。
- 自定义背光通过SH8601命令`0x51`调节，调用时使用显示锁。
- 板类`SetPowerSaveLevel()`调用`WifiBoard`网络省电映射；注释明确待机角色继续交互、PWR继续控制PMIC。
- 当前板类没有创建`SleepTimer`或`PowerSaveTimer`实例。因此不能把公共sleep代码描述成这个Live2D版本已经自动熄屏或深睡。
- PMIC的部分注释与寄存器值解释存在不一致，本文只记录现有代码，不替代原理图／芯片手册，也未改变充电设置。

### 4.3 音频与网络省电

`AudioService`还拥有自己的音频电源计时器和输入／输出活动时间，控制codec输入输出的启停。输入关闭由采集任务协调，避免在timer线程直接关codec；输出还考虑DMA尾部播放时间。这与整机light sleep是不同机制。

`WifiBoard::SetPowerSaveLevel()`将应用的性能／低功耗等级映射到Wi-Fi组件。应用在对话、资源操作、升级等路径切换等级；升级失败会恢复音频和低功耗等级。代码存在与实际耗电量下降是两种证据，本轮没有测量电流或续航。

### 4.4 S31边界

S31当前`SCREEN_BRINGUP_ONLY=1`，使用`NoAudioCodec`，触摸初始化暂缓；保留其ST7796U、320MHz、PSRAM与12MiB应用配置。不能把V1的AXP2101、触摸、音频和充电行为直接套过来。

## 5. 配网、激活、OTA怎样共存

没有保存SSID或首次连接超时进入网页配网；Wi-Fi基础组件管理station／AP／DNS／HTTP／SSID，`WifiBoard`管理应用提示与状态。当前未启用BLUFI。

配网高级页可以设置OTA地址。该地址在当前小智实现中也负责激活和语音服务配置；V1禁用自动固件替换，但仍需要设备引导。S31保留OTA代码，却没有备用OTA应用分区。具体版本策略、下载写入、回滚标记与限制见[OTA说明](ota/README.md)。

因此，现有融合版的做法是保留引导与对话流程，在板级和显示层接入Live2D，并保留V1的固件替换保护。整理过程中没有开启升级或改分区。

## 6. 按已有实现复现融合时的阅读步骤

这里给的是对现有实现的复现顺序，不是已经替新硬件完成的适配：

1. 先选V1或S31工程；读各自`INTEGRATION.md`、板级`config.h`与`config.json`。
2. 沿板类构造顺序读硬件初始化，记下总线、屏幕、codec、PMIC和输入的唯一持有者。
3. 阅读板级`live2d_display.cc`，确认LVGL生命周期、flush、旋转、锁与语音就绪通知。
4. 阅读`live2d_input.cc`与`atri_runtime`，确认坐标、动作、嘴型、对话隔离和当前模型资源。
5. 阅读`Application`启动、协议初始化、对话状态和升级入口，再查看本专区相应模块；不要将它们视为无依赖库。
6. 对照manifest与分区；保持已锁组件和工具链，先做主机测试再编译固件。
7. 如果将来另做新板，缺的驱动／唤醒／音频能力先记录为缺失。当前整理任务没有替新板实现这些功能。

## 7. 构建入口

在仓库根目录执行：

```sh
./petanything doctor esp32-live2d
./petanything test esp32-live2d
./petanything build esp32-live2d

./petanything doctor esp32-s31-live2d
./petanything test esp32-s31-live2d
./petanything build esp32-s31-live2d
```

V1使用ESP-IDF5.5.5，S31使用本机6.1 preview。统一入口加载`.local/toolchains.json`，显式环境变量优先。`apps`链接用于浏览，构建注册表使用`projects`物理路径，避免多个别名各自建立混乱缓存。命令不会烧录。

改共享音频、协议、OTA或电源文件会同时影响两套固件。共享源码调整后两套工程都需要相关回归；改某块板的引脚和显示初始化只应在对应板中进行。多个AI的协作方式见[AI交接总说明](../../docs/AI_HANDOFF.md)。
