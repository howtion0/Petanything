# PetAnything 蓝牙发现、宠物弹窗与配网调研报告

调研日期：2026-11-03。对象：PetAnything 社区维护者、上位机开发者、ESP32 开发者及参与分析的 AI。

**本报告完成了项目筛选、关键源码调用链核对和现有工程兼容性分析。没有实现新的弹窗、修改固件、安装后台服务或进行手机／板端测试。** 文中“建议”均为后续方案，不是已经存在的产品能力。

## 1. 结论与建议

PetAnything 要实现的体验是：宠物进入配网模式，手机或电脑发现它，展示用户自己的角色图案，确认后完成配网，随后进入日常互动。这里至少包含三个独立问题：**发现设备、显示卡片、建立配网会话**。一个项目能弹出耳机图片，并不代表它能识别我们的宠物、传输 Wi-Fi 凭据或支持所有操作系统。

建议采用“自有客户端卡片 + 平台发现适配 + 独立配网适配”的路线：

1. Android 优先参考 CAPod 的扫描、状态变化、弹窗生命周期；Windows 参考 AirPodsDesktop 的卡片与动画；Linux 参考 podctl 的后台服务与界面拆分。
2. ESP32 配网优先复用现有小智和乐鑫客户端路径，但先解决本报告发现的 **BluFi 安全版本不一致**。现有 BOX3 配置没有启用蓝牙配网。
3. iPhone／iPad 参考 Apple AccessorySetupKit 的应用发起式系统选择界面；不能承诺未安装 App 的附近苹果设备都自动弹出任意宠物图案。
4. Google Fast Pair、Windows Swift Pair 作为可选的平台发现能力。它们不替代 Wi-Fi 配网，也不具有同等的图片定制能力。
5. HyperOS 模块和 AppleJuice 等保留为研究参照，不作为普通社区用户的安装前提。

第一阶段应交付“一台设备 + 一个客户端 + 一条已验证的安全配网链路”。不应同时引入多个蓝牙栈、多个 Wi-Fi 管理器和跨系统弹窗依赖。

## 2. 项目地图：各自解决哪一层

```mermaid
flowchart TD
    A[设备进入配网模式] --> B[附近发现]
    B --> C[客户端自绘卡片]
    B --> D[平台系统界面]
    C --> C1[CAPod：Android]
    C --> C2[AirPodsDesktop：Windows]
    C --> C3[podctl：Linux]
    D --> D1[Fast Pair：Android 生态]
    D --> D2[Swift Pair：Windows]
    D --> D3[AccessorySetupKit：App 发起的苹果附件设置]
    C1 -. 待适配 .-> E[用户确认及配网会话]
    C2 -. 待适配 .-> E
    C3 -. 待适配 .-> E
    D1 -. 另接业务流程 .-> E
    D2 -. 另接业务流程 .-> E
    D3 -. 另接业务流程 .-> E
    E --> F[BluFi 或另一种匹配的配网协议]
    F --> G[设备连接 Wi-Fi 并回传结果]
```

图中的连接是建议的职责关系；这些上游项目没有现成的 PetAnything 连接器。

| 项目／方案 | 主要职责 | PetAnything 借鉴点 | 主要边界 | 本轮证据 |
|---|---|---|---|---|
| [CAPod](https://github.com/d4rken-org/capod) | Android 耳机发现和卡片 | 状态驱动、弹窗冷却、前台抑制、生命周期 | 设备模型与解析器绑定耳机；需应用及权限 | 固定提交关键源码 |
| [AirPodsDesktop](https://github.com/SpriteOvO/AirPodsDesktop) | Windows 耳机卡片、托盘、动画 | 扫描／状态／界面分层、动画失败回退 | 当前构建要求 Windows x64 + MSVC；不是跨平台 Qt 成品 | 固定提交关键源码 |
| [podctl](https://github.com/Rockykln/podctl) | Linux 设备后台、CLI、托盘、弹窗 | 一个后台维护状态，多个界面订阅 | Apple 协议需替换；桌面后端能力不同 | 固定提交关键源码 |
| [EspBlufi Android](https://github.com/EspressifApp/EspBlufiForAndroid)／[iOS](https://github.com/EspressifApp/EspBlufiForiOS) | BLE 配网和自定义数据 | GATT、分包、协商、配网及结果回调 | 两端安全实现不等价；授权文本限定乐鑫设备用途 | Android 浅克隆；iOS 固定提交源码 |
| [ESP-IDF Unified Provisioning](https://github.com/espressif/esp-idf-provisioning-android) | BLE／SoftAP 配网、二维码等 | 另一套官方配网实现 | 与 BluFi 协议不同；本轮未深入拆解 | 官方仓库文档 |
| [ESP++ GFPS](https://esp-cpp.github.io/espp/ble/gfps_service.html) | ESP32 Google Fast Pair 服务 | 嵌入式快速配对候选 | 社区项目；不是乐鑫官方实现；自有产品需注册认证 | 项目文档与组件示例 |
| [Swift Pair / Infineon 示例](https://github.com/Infineon/mtb-example-btstack-freertos-cyw20829-mouse) | Windows 原生附近配对提示 | 不依赖自有客户端的初次配对入口 | 需兼容的主机设置／硬件；不是任意图片卡片 | 厂商示例与微软规范 |
| [AccessorySetupKit 官方示例](https://developer.apple.com/documentation/accessorysetupkit/setting-up-and-authorizing-a-bluetooth-accessory) | iPhone／iPad 附件发现与授权 | 应用提供名称／图片，系统呈现 | 示例由 App 内操作发起；不是 Mac 通用弹窗 SDK | 官方示例说明 |
| [HuaweiPods](https://github.com/Nshpiter/HuaweiPods)／[OppoPods](https://github.com/Leaf-lsgtky/OppoPods) | HyperOS 系统界面接入 | 状态映射到厂商界面 | 特定 ROM 和 Xposed／LSPosed；不等于华为手机通用接口 | 仓库文档 |
| [AppleJuice](https://github.com/ECTO-1A/AppleJuice)／[BLE-Advertise](https://github.com/kamalesh404/BLE-Advertise) | 模拟配件广播 | 理解系统提示触发机制 | 已知产品模板；没有 PetAnything 完整配网闭环 | 前轮源码／仓库研究 |
| [AirBattery](https://github.com/lihaoyun6/AirBattery)／[OpenFreebuds](https://github.com/melianmiko/OpenFreebuds)／[LibrePods](https://github.com/librepods-org/librepods) | 状态、电量与设备控制 | Mac 常驻界面、设备管理参考 | 不统一承诺首次发现弹窗、无 Root 或全平台能力 | 仓库文档 |

这里不按 Star 数排列成熟度。源码可用、能编译、有发行包、真实机型覆盖、可直接用于 PetAnything，是不同层级的证据。

## 3. 核对版本与材料位置

| 深入对象 | 固定提交 | 获取方式 |
|---|---|---|
| CAPod | `b6c3208eaca66b291377598b0b4202b95450983a` | Git 克隆超时后，按提交获取关键文件 |
| AirPodsDesktop | `56b04001f75044dbd15507303a9438c71e93c6e4` | 同上 |
| podctl | `2d835ff8d73a461d1c322e763363c4fca18998c2` | 同上 |
| EspBlufiForAndroid | `b98ac52aed274414993b040e09255fed5a5fd268` | 深度 1 的 Git 克隆，工作树干净 |
| EspBlufiForiOS | `995a1be7771c9007a0149db452c19b8ea5e61dd9` | 按提交获取关键文件 |

本地材料在 `.local/research/bluetooth-popups-2026-11-03/`。`source-snapshots/` 是**选定文件快照，不是完整可构建仓库**；不要在未完成的克隆目录中直接执行构建。Android 完整浅克隆位于 `EspBlufiForAndroid/`。

[来源清单](sources.json)记录 53 份上游来源文件、提交、SHA-256 和固定源码链接，其中 44 份快照另外按 GitHub 树中的 Git blob SHA-1 核对一致。它也记录本地 PetAnything 和 SDK 的关键文件摘要。原仓库的 `provenance/` 导入摘要没有改写。

## 4. CAPod：适合拆的是弹窗策略，不是 AirPods 协议

### 4.1 实际调用链

```text
BleScanner.scan()
    → BLE 结果进入设备监控和耳机状态模型
    → DeviceMonitor.primaryDeviceByTier
    → PopUpReaction.monitor()
    → MonitorService 收到 PopupShow / PopupHide
    → 切到主线程
    → PopUpWindow.show() / close()
    → Compose 的 PopUpContent
```

关键入口：

- `common/bluetooth/BleScanner.kt:44`：Android BLE 扫描，包含扫描过滤、批处理／回调路径、取消时停止扫描。
- `reaction/core/popup/PopUpReaction.kt:80`：按设备／profile 冷却；开盖逻辑默认 10 秒冷却，另有广播过期关闭逻辑。
- `monitor/core/worker/MonitorService.kt:369`：真正消费弹窗事件并调用窗口。不要只看 `ReactionHub` 就认定显示链路已经闭合。
- `reaction/ui/popup/PopUpWindow.kt:40`：使用 `TYPE_APPLICATION_OVERLAY`；窗口已显示时更新设备状态，主界面可见时抑制弹窗。
- `reaction/ui/popup/PopUpContent.kt`：接收 `PodDevice`，依赖耳机型号、电池等 UI 内容。

上述路径均相对 `app/src/main/java/eu/darken/capod/`。[弹窗窗口固定源码](https://github.com/d4rken-org/capod/blob/b6c3208eaca66b291377598b0b4202b95450983a/app/src/main/java/eu/darken/capod/reaction/ui/popup/PopUpWindow.kt)、[事件消费者](https://github.com/d4rken-org/capod/blob/b6c3208eaca66b291377598b0b4202b95450983a/app/src/main/java/eu/darken/capod/monitor/core/worker/MonitorService.kt#L369)。

### 4.2 可以参考与必须替换的部分

可以参考“设备状态 → 展示决策 → 主线程窗口”结构、前台抑制、关闭和更新逻辑。必须替换 Apple 广播解析、耳机 profile、开盖事件语义、图片资源，以及界面里的左右耳／充电盒字段。

对宠物更合适的触发是“进入待配网状态”或“用户主动添加设备”。不能把扫描到同一广播的每一次回调都变成弹窗。RSSI 可以辅助展示远近趋势，不能单独作为设备所有权或精确距离证明。

直接抽几个 Kotlin 文件还会牵涉 Compose、Hilt、Flow、设置、日志和生命周期依赖。评估时应区分“参考结构重新接入现有客户端”与“按 GPL 条款复用代码”，不能把这些文件视为无依赖的窗口 SDK。

## 5. AirPodsDesktop：界面可参考，连接后端高度 Windows／音频化

### 5.1 实际调用链

```text
Bluetooth_win.cpp：WinRT AdvertisementWatcher
    → AirPodsAdvertisement：筛选 Apple 厂商数据并解码
    → AirPodsStateManager：缓存、合并左右耳广播，产生状态变化
    → AirPods.cpp：计算盒盖变化，发出 LidToggled
    → Application.cpp：连接 Qt 信号
    → MainWindow 的 ShowSafely / HideSafely
    → AnimationPlayback + AnimationView
```

可直接阅读：[扫描入口](https://github.com/SpriteOvO/AirPodsDesktop/blob/56b04001f75044dbd15507303a9438c71e93c6e4/Source/Core/Bluetooth_win.cpp#L279)、[广播解码](https://github.com/SpriteOvO/AirPodsDesktop/blob/56b04001f75044dbd15507303a9438c71e93c6e4/Source/Core/AirPodsAdvertisement.cpp#L27)、[界面信号接线](https://github.com/SpriteOvO/AirPodsDesktop/blob/56b04001f75044dbd15507303a9438c71e93c6e4/Source/Application.cpp#L277)。

### 5.2 对自定义宠物图片的启发

`MainWindowPresentation.cpp::GetAnimationPresentation()` 把设备型号映射到本地 Qt 资源中的 AVI，`FallbackResource()` 再映射到 PNG。`AnimationPlayback` 处理视频帧未到达等失败状态；`AnimationView` 负责展示和缩放。

这说明图片／动画是客户端资源策略的一部分，不需要把整张图片塞进 BLE 广播。PetAnything 可以采用“角色标识 → 已安装资源包中的卡片预览”的策略，但该映射、包字段和加载器目前尚未实现。卡片预览也不必在第一版就启动完整 Live2D／Spine 渲染器。

### 5.3 不能直接搬的部分

- 当前 `CMakeLists.txt:51` 明确拒绝非 Windows／非 MSVC 环境，并要求 x64；使用 Qt 不代表现工程已支持 Linux 和 macOS。
- `QuickConnect_win.cpp` 通过 Windows 音频端点和拓扑处理重连；它不是通用 BLE GATT 配网连接器。
- `MainWindow::BindDevice()` 选择耳机设备；“绑定耳机”“蓝牙配对”“给 ESP32 下发网络配置”不是同一个操作。
- 模型枚举、双耳合并和电量推测不能直接成为宠物身份管理规则。

因此优先参考窗口、动画回退和事件接线；BLE 设备识别与配网会话要接到 PetAnything 自己的设备流程。

## 6. podctl：最值得参考后台与界面的分离

### 6.1 实际模块关系

`Cargo.toml` 声明四个独立程序：`podctl`、`podctld`、`podctl-tray`、`podctl-popup`。后台维护实时设备状态和事件，客户端通过本机 Unix socket 请求或订阅；弹窗通过 `WatchRole::Popup` 声明自己的角色。

```text
podctld：设备状态及连接生命周期
    → Unix socket 请求／事件流
        ├─ podctl：命令行
        ├─ podctl-tray：托盘
        └─ podctl-popup：独立卡片进程
```

[后台入口](https://github.com/Rockykln/podctl/blob/2d835ff8d73a461d1c322e763363c4fca18998c2/src/bin/podctld.rs)、[IPC 服务](https://github.com/Rockykln/podctl/blob/2d835ff8d73a461d1c322e763363c4fca18998c2/src/bin/daemon/server.rs)、[弹窗事件订阅](https://github.com/Rockykln/podctl/blob/2d835ff8d73a461d1c322e763363c4fca18998c2/src/bin/popup/mod.rs#L1054)。

### 6.2 有价值的实现细节

- 弹窗有单实例锁，避免服务和手工启动各弹一次；事件处理区分重复连接、盒盖关闭、电量更新和主动展示。
- 图形后端包含 GNOME 扩展路径、Wayland layer-shell、X11 和通知回退；不能承诺每个桌面都有完全相同的浮层。
- `src/ble.rs` 包含基于 IRK 的地址解析和 Apple 广播字段解析。这体现“识别自己的设备”与“附近存在某类广播”是不同问题；PetAnything 应设计自己的身份及确认流程，不能复制 Apple 字段冒充身份。
- 桌面卡片绘制与真实设备传输分离，便于以后用离线事件回放检查 UI。

现有实现使用 Rust、Tokio、Linux 蓝牙／桌面能力。ESP32 不应运行这套 Linux 后台；应借鉴职责划分，在已有 FreeRTOS 应用中维持明确的连接与渲染所有权。

## 7. 乐鑫 BluFi：配网客户端的复用与版本陷阱

### 7.1 Android 已有的链路

```text
MainActivity：BLE 扫描、选择设备
    → BlufiActivity：创建 BlufiClient 并连接
    → GATT 服务与通知特征准备
    → 查询设备 BluFi 版本
    → 安全协商
    → Wi-Fi 扫描／configure(params)
    → 配网状态查询或设备状态回调
```

`lib-blufi` 已经从 Demo UI 分成 Android library（当前文件声明 2.5.1）。公开入口包括 `negotiateSecurity()`、`requestDeviceWifiScan()`、`configure()`、`requestDeviceStatus()`、`postCustomData()`。

这组 API 可以作为 ESP32 专用配网适配的候选，但 Demo 的按钮式界面不等于完整产品流程。`onPostConfigureParams()` 表示配置数据发送结果，不能单独当成设备联网成功；需要等待设备连接状态和失败原因。

[公开 API](https://github.com/EspressifApp/EspBlufiForAndroid/blob/b98ac52aed274414993b040e09255fed5a5fd268/lib-blufi/src/main/java/blufi/espressif/BlufiClient.java)、[实现](https://github.com/EspressifApp/EspBlufiForAndroid/blob/b98ac52aed274414993b040e09255fed5a5fd268/lib-blufi/src/main/java/blufi/espressif/BlufiClientImpl.java)。

### 7.2 Android 与 iOS 不能视为同版本实现

| 核对项 | Android 固定快照 | iOS 固定快照 |
|---|---|---|
| 安全版本选择 | 设备版本低于 `0x0104` 选 V1，否则选 V2 | 已审阅的客户端链路走旧实现 |
| V1 路径 | MD5 派生、AES-CFB | `negotiateSecurity` 调用 MD5；加解密使用 CFB |
| V2 路径 | ffdhe3072、SHA-256、AES-CTR | 已审阅入口未见对应 V2 协商分支 |
| 直接接当前小智新回调 | 需先解决设备版本报告和 SDK 支持问题 | 不能据 Android 的 V2 支持推断 iOS 也支持 |

证据：[Android 版本选择](https://github.com/EspressifApp/EspBlufiForAndroid/blob/b98ac52aed274414993b040e09255fed5a5fd268/lib-blufi/src/main/java/blufi/espressif/BlufiClientImpl.java#L840)、[iOS 协商](https://github.com/EspressifApp/EspBlufiForiOS/blob/995a1be7771c9007a0149db452c19b8ea5e61dd9/BlufiLibrary/Response/BlufiClient.m#L989)、[iOS 加密实现](https://github.com/EspressifApp/EspBlufiForiOS/blob/995a1be7771c9007a0149db452c19b8ea5e61dd9/BlufiLibrary/Security/BlufiSecurity.m)。这不是手机实测结论，也不覆盖商店应用或其他分支。

## 8. PetAnything 现有代码的具体发现

### 8.1 已存在的可复用实现

- [WifiBoard](../../../link/xiaozhi/provisioning/wifi_board.cc) 的 `StartWifiConfigMode()` 负责进入应用配网状态，并按编译配置选择热点或 BluFi。
- [Blufi](../../../link/xiaozhi/boards/common/blufi.cpp) 接收 SSID／密码，`ESP_BLUFI_EVENT_REQ_CONNECT_TO_AP` 将凭据交给已有 `SsidManager` 和 `WifiManager`，再回报结果。
- [Wi-Fi 组件](../../../ports/esp-bsp/wifi/INTEGRATION.md) 已负责 station、AP、NVS 等基础能力；没有必要再启动第二个 Wi-Fi 管理器。
- 独立 Live2D Agent 的 NimBLE 音频／命令路径是另一条协议主线，不是小智 BluFi 的现成替代品。

### 8.2 当前 BOX3 尚未启用 BLE 配网

本轮只提取 `sdkconfig.box3-trio` 的以下非敏感开关：

```text
CONFIG_USE_HOTSPOT_WIFI_PROVISIONING=y
# CONFIG_USE_ESP_BLUFI_WIFI_PROVISIONING is not set
# CONFIG_BT_ENABLED is not set
```

`StartWifiConfigMode()` 使用 `#ifdef HOTSPOT` / `#elif BLUFI`，两种开关不能被解释成运行时自动择优。当前蓝牙被关闭，因此下述协议问题不是对当前热点配网失败的归因。

### 8.3 发现：SDK 上报版本与应用安全回调不一致

静态证据链如下：

1. 本地 `build-box3-trio/project_description.json` 标明使用 ESP-IDF `v5.5.5`；这只是现存构建描述，不是本轮新编译。
2. 该 SDK 的 `components/bt/common/btc/profile/esp/blufi/include/blufi_int.h` 定义版本 **1.3**；`blufi_protocol.c` 的版本回复直接发送这两个版本字节。
3. 官方 Android 客户端 `getSecurityVersion()` 对 `0x0103` 选择 **V1**。
4. PetAnything 的 `blufi.cpp` 协商回调要求 3072 位 DH 字段，随后使用 SHA-256 和 AES-CTR；`Kconfig.projbuild` 也明确描述采用 IDF 6 的安全协议。

**由源码可推断：沿用这个 SDK 和回调组合直接开启 BluFi，会出现客户端安全分支与设备回调不匹配的风险。** 尚未验证该配置能完整编译，也未测实际握手。不能仅改版本号、禁用安全协商或更换广告名称就宣布解决。

后续需选择一致的固件／客户端协议组合，复核 PSA Crypto 能力、双向 IV／计数器、分片、断连重连及状态回报。若考虑升级 SDK，必须单独评估现有音频、屏幕、内存与资源 OTA 回归，不能顺手全量升级小智。

### 8.4 接入前需要继续处理的具体事项

| 问题 | 源码事实／缺口 | 下一步证据 |
|---|---|---|
| 配网成功判定 | 当前回调保存输入凭据后启动 station，再以 `WifiManager::IsConnected()` 判成功；还可能存在其他已保存网络 | 验证当前连接的 SSID 是否就是本次目标，不能只看到任意网络已连上 |
| 凭据日志 | `blufi.cpp` 接收密码事件中有明文日志格式 | 启用 BLE 前移除该日志并检查失败路径；本轮未输出真实凭据 |
| 成功后生命周期 | 源码成功后会断开 BLE，并存在释放路径 | 检查客户端先收到成功报告；检查退出配网后语音／宠物恢复 |
| 图片与设备身份 | 未找到 PetAnything 通用发现标识及卡片资源协议 | 定义最小身份、能力及资源引用，不把任意 MAC 或名称当作绑定证明 |
| 内存和固件槽 | BOX3 同时承载模型、音频、资源 OTA；当前无新增 BLE 预算结果 | 新配置编译后测镜像大小、片内 heap、DMA 内存及反复配网／对话 |

这些是研究结论和待办，没有在本轮修改上述实现。

## 9. 跨平台方案应该如何编排

建议保留四个明确边界，不在本次创建空接口或新产品代码：

| 边界 | 职责 | 对现有仓库的安排建议 |
|---|---|---|
| 设备发现 | 扫描、过滤、发现／消失、待配网状态 | 各上位机平台适配；ESP32 端由现有应用管理广播生命周期 |
| 设备会话 | 用户确认、连接、取消、超时、结果 | 与 UI 分离；不要让窗口直接拥有 Wi-Fi 全局状态 |
| 卡片展示 | 名称、角色预览、按钮、进度、错误 | 放在客户端；参考 CAPod／AirPodsDesktop／podctl，不塞进 `core/live2d` |
| 配网后端 | BluFi 或其他协议、加密、分包、状态回传 | 小智应用衔接仍在 `link/xiaozhi`，ESP Wi-Fi 基础仍在 `ports/esp-bsp/wifi` |

社区资源包可以未来提供 `preview`、角色标识等元数据，但具体字段和 ABI 尚未确定。首次配网时设备没有 Wi-Fi，客户端必须能使用内置／已缓存的通用卡片；若资源包尚未安装，不应阻止配网。模型本体、卡片预览和背景图应分开，避免为显示一个发现提示就下载完整皮套。

“设备发现”“显示弹窗”“完成蓝牙配对”“建立 GATT 会话”“Wi-Fi 已联网”“小智服务可用”应是不同状态。小游戏、宠物流转及第二屏幕会话也不应塞进配网状态机。

## 10. 系统原生弹窗的边界

- **Google Fast Pair**：设备型号需注册，正式产品需通过相应流程；示例可编译不等于自己的型号已获准显示。数据设备可研究 Data-Only 模式，但需核对产品类型与适用要求。[型号注册](https://developers.google.com/nearby/fast-pair/specifications/service/modelregistration)、[认证说明](https://developers.google.com/nearby/fast-pair/landing-page)。
- **Windows Swift Pair**：系统可显示设备名称和按类别映射的图标，依赖主机支持及设置。自定义宠物动画需另行客户端实现。[微软规范](https://learn.microsoft.com/en-us/windows-hardware/design/component-guidelines/bluetooth-swift-pair)。
- **Apple AccessorySetupKit**：本报告研究的官方示例通过 App 内添加按钮发起发现，App 提供名称和图片。该机制不应被描述成全平台无 App 自动弹窗。[官方示例](https://developer.apple.com/documentation/accessorysetupkit/setting-up-and-authorizing-a-bluetooth-accessory)。
- **小米／华为**：HuaweiPods、OppoPods 的 HyperOS 集成不能推导为普通华为手机、HarmonyOS 或华为 PC 的通用入口。厂商正式产品接入和系统修改模块是两条不同路线。
- **macOS**：AirBattery 可作常驻设备界面参考；本轮没有确认一个能直接接 PetAnything、完整支持首次发现与 Wi-Fi 配网的现成 Mac 弹窗项目。

本报告不是所有系统所有版本的接口穷举；平台特殊地区／产品准入方案也需单独核验。不能从某款耳机的成功演示推断任意宠物都有同样权限。

## 11. 许可证与素材复用记录

以下是本次下载版本的许可文本观察，不赋予整个 PetAnything 仓库统一许可。

| 对象 | 已核对文本 | 集成时要保留的边界 |
|---|---|---|
| CAPod | 代码 GPL v3；README 明确排除其图标、动画、文档、翻译等内容 | 不将代码许可自动扩大到角色图片和宣传素材 |
| AirPodsDesktop | GPL v3；另有 Qt、字体等依赖许可 | 抽源码时保留出处及适用条款；素材单独核对 |
| podctl | `Cargo.toml` 声明 MIT OR Apache-2.0，附两份许可 | 字体和其他资源按各自来源处理 |
| EspBlufi Android／iOS | 名称为 ESPRESSIF MIT License，正文限定 ESP8266／ESP32 用途或连接 | 不能直接称为不受设备范围限制的标准 MIT 通用配网 SDK |
| Apple／Infineon 示例 | 官方可获取的示例源码 | 本轮未逐文件完成全部再分发授权核对，不把“公开源码”统称为同一种开源许可 |

许可原文随快照／克隆保存，定位见 [sources.json](sources.json)。当前没有向公开源码目录复制上游实现或图片。

## 12. 实施顺序与验收要求

| 阶段 | 有界任务 | 验收证据 | 不应提前宣称 |
|---|---|---|---|
| P0：协议一致 | 确定 SDK、安全版本、Android／iOS 客户端组合 | 编译结果、协议向量／握手及版本选择记录 | “打开开关即可使用” |
| P1：一端闭环 | Android 主动添加设备，复用匹配配网库 | 正确／错误密码、超时、取消、重复进入、连接目标一致 | “所有手机都会自动弹窗” |
| P2：宠物卡片 | 绑定自己的设备身份与本地角色预览 | 权限拒绝、多设备、过期广播、连续广播不重复弹、缺素材回退 | “卡片展示成功就是配网成功” |
| P3：板端共存 | 配网退出后恢复宠物和小智 | 内存、音频反复打开、触摸、模型切换、OTA 回归 | “历史板测覆盖新 BLE 配置” |
| P4：扩平台 | Windows／Linux／苹果分别接会话与界面 | 各平台单独构建和实机记录 | “Qt／Rust 项目天然全平台” |
| P5：原生发现 | 按产品需要评估 Fast Pair／Swift Pair 等 | 平台准入、系统设置、实际机型测试 | “广播模拟等于正式产品接入” |

没有给出未经验证的 RAM、耗时、成功率或开发天数。每项实际测量需记录硬件、系统版本、固件／客户端提交和失败日志。

## 13. 给其他 AI 的继续分析任务

先读根 `AGENTS.md`、`docs/AI_HANDOFF.md`、本报告和所涉及工程的 `INTEGRATION.md`，从 [sources.json](sources.json) 固定版本开始。

可独立安排的工作包是：Android 展示与生命周期、Windows 设备会话与卡片、Linux 后台／IPC、ESP32 BluFi 兼容性、iOS 官方发现界面与配网适配。每个工作包须区分参考源码、拟复用代码和实际新增实现，不用占位类伪装成集成完成。

优先交给固件／配网分析者的问题：

1. 当前 SDK 是否能编译现有 PSA BluFi 回调？缺哪些配置或符号？
2. 版本上报与安全算法如何保持一致？Android 和 iOS 各自选择什么受支持组合？
3. station 是否可能连上其他已保存网络而误报本次配网成功？
4. 配网退出是否释放资源，并保留宠物渲染、语音 DMA 和 OTA 所需内存？

本报告不自动授权烧录、部署服务、发布第三方素材或修改原 SDK 目录。

## 14. 本轮检查结果

机器可读结果见 [validation.json](validation.json)；来源和内容摘要见 [sources.json](sources.json)。

- 44 份固定提交文件的 SHA-256 与 Git blob 哈希核对通过；来源清单共记录 53 份上游文件。
- `python3 tools/petctl.py verify` 返回 0：检查 3016 个共享源码链接、7583 个导入源文件（91 个已记录修改），跳过 938 个本地依赖，0 项差异。
- 未执行 Android、Windows、Linux、iOS 客户端构建；未做 ESP32 交叉编译、BLE 握手、弹窗或硬件测试。
- 未修改固件、配网开关、板型、分区、模型、背景、Wi-Fi 凭据或原来源目录。
- 获取记录和原始检查日志位于 `.local/research/bluetooth-popups-2026-11-03/`；公开目录只增加报告、来源索引和导航。

导入完整性检查通过只说明本次研究没有改变登记的原始实现，不证明候选方案的运行兼容性。
