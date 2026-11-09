# 小智语音传输与配网研究

依据本机已整理源码，而非泛指所有小智版本。研究对象是当前 V1/S31 两条分支的共用部分；S31 当前板级返回 `NoAudioCodec`，不能用源码存在或编译通过声称其真实麦克风／扬声器已工作。

## 数据如何流动

```mermaid
flowchart LR
  Mic[麦克风 / AudioCodec] --> Input[AudioInputTask]
  Input --> AFE[AFE 或 Lite 引擎]
  AFE --> PCM[16 kHz 单声道 PCM]
  PCM --> Opus[Opus 编码 / 60 ms帧]
  Opus --> Send[发送队列]
  Send --> Protocol[WebSocket 或 MQTT加UDP]
  Protocol --> Decode[Opus 解码 / 必要时重采样]
  Decode --> Output[AudioOutputTask]
  Output --> Speaker[AudioCodec / 扬声器]
  Output --> Mouth[嘴型包络回调]
  Mouth --> Pet[应用映射到宠物显示]
```

实现入口：[audio_service.cc](../link/xiaozhi/audio/audio_service.cc)、[audio_service.h](../link/xiaozhi/audio/audio_service.h)、[引擎说明](../link/xiaozhi/audio/README.md)。

- 采集、播放、Opus 编解码各有任务。输入由一个 AudioEngine 消费；S3/P4/S31 使用 AFE，较小目标使用 Lite，具体由构建宏选择。
- 上行声明 16 kHz、单声道 Opus、60 ms 帧。服务端下行采样率／帧长来自 hello；不是把所有音频都固定成同一硬件采样率。
- 编码、发送、解码、播放队列分开；发送队列满时丢掉最旧实时包，避免旧语音拖住采集。唤醒缓存、AEC 和 VAD 的启用还取决于构建与运行状态。
- 播放侧按 PCM 计算嘴型包络，通过回调进入应用，再由显示层驱动角色；语音模块本身不直接调用 Live2D 内核。对话令牌和播放代次用于避免已取消会话的旧音频／嘴型重新生效。

## 两条传输方案

| 项目 | WebSocket | MQTT + UDP |
|---|---|---|
| 控制消息 | 同一连接的 JSON 文本 | MQTT 发布 JSON |
| 音频 | WebSocket 二进制帧中的 Opus | UDP 数据报中的 Opus |
| 建连 | 需要音频通道时建立 WS，等待 hello | 先 MQTT，hello 返回 UDP 地址／端口／密钥信息，再建 UDP |
| 二进制格式 | v2 为16字节头，v3为4字节头，其他分支发送原始负载 | 16字节头：type、flags、长度、ssrc、timestamp、sequence |
| 配置 | NVS `websocket` 的 url/token/version | NVS `mqtt` 的 endpoint/client_id/username/password/topic 等 |
| 音频包保护 | 是否 TLS 取决于 URL 与底层网络实现 | 此实现用 AES-128-CTR；序号用于旧包／重复包处理 |
| 重连／超时 | 连接关闭回调交给应用；hello 等待10秒 | MQTT 定时重连且检查应用空闲态；hello 等待10秒 |

实现入口：[websocket_protocol.cc](../link/xiaozhi/protocols/websocket_protocol.cc)、[mqtt_protocol.cc](../link/xiaozhi/protocols/mqtt_protocol.cc)、[protocol.h](../link/xiaozhi/protocols/protocol.h)。MQTT 不负责把语音作为消息正文发送；不能把这一方案笼统描述为“MQTT音频流”。

协议选择目前发生在应用 `InitializeProtocol()`：OTA 响应有 MQTT 配置时优先 MQTT，否则有 WS 配置则选 WS，无配置时走 MQTT 默认分支。[ota.cc](../link/xiaozhi/ota/ota.cc) 同时承担激活、服务配置和固件更新；服务配置写入相应 NVS 命名空间。社区后续 `Link` 配置应把“服务发现／激活”“语音传输”“固件升级”分别表达，不能为了换语音服务端连固件升级策略一起替换。

## 配网方案与生命周期

1. [`WifiBoard::StartNetwork`](../link/xiaozhi/provisioning/wifi_board.cc) 初始化 WifiManager，设置 `Xiaozhi` 热点前缀、语言与高级配置选项。
2. 有已保存 SSID 就启动 station，同时设置60秒连接超时；无 SSID 则稍作启动展示后进入配网。连接超时会停止 station 并进入配网。
3. 当前两条构建未启用 BLUFI，使用热点网页流程。代码保留 BLUFI 条件分支，但本轮没有验证蓝牙配网。
4. [`wifi_configuration_ap.cc`](../ports/esp-bsp/wifi/78__esp-wifi-connect/wifi_configuration_ap.cc) 建立开放 AP，提供 `http://192.168.4.1`、DNS 与 captive portal。页面包括扫描、提交 Wi-Fi、已保存网络管理、退出与高级选项。
5. 提交后先尝试连接，成功后 [`SsidManager`](../ports/esp-bsp/wifi/78__esp-wifi-connect/ssid_manager.cc) 将凭据保存到 NVS `wifi`，最多10组；退出配网后重新走 station 连接。
6. [`wifi_station.cc`](../ports/esp-bsp/wifi/78__esp-wifi-connect/wifi_station.cc) 扫描后按 RSSI 匹配已保存网络；包含最多5次快速重连和后续扫描退避。应用的初次连接超时与组件内部重连是两个不同层次。

Wi-Fi 密码是运行时写入 NVS 的数据；本次没有提取设备凭据。组件采用开放热点和 HTTP 的事实需要在产品配网体验中明示，不能把它标成加密蓝牙配网。高级页还允许设置 OTA 地址、发射功率、BSSID 记忆和休眠，这些属于产品策略，后续可从品牌配置注入。

## 拆分后的复用边界

| 层 | 现在的落点 | 接下来要替换的耦合 |
|---|---|---|
| Wi-Fi底层 | `ports/esp-bsp/wifi`，原生IDF组件 | 移植到Linux时另实现，不把ESP API塞入Core |
| 配网提示与入口 | `link/xiaozhi/provisioning` | Application 状态切换、语言提示、显示和声音 |
| 音频服务 | `link/xiaozhi/audio` | AudioCodec硬件实现、应用回调与资源 |
| 语音协议 | `link/xiaozhi/protocols` | Board网络工厂、Settings、调度与错误显示 |
| 激活／配置／MCP | `link/xiaozhi/session` | OTA职责拆分、独立事件接口、MCP传输接口 |

本次完成的是可构建源码拆分与研究。没有伪造一个“零依赖通用Link”，也没有给帧序列／Spine固件强行加入网络和语音。它们以后可以消费同样的“聆听、思考、说话、情绪”事件，继续保持离线可用。

进一步抽成可接收任意服务端数据的通用库前，需要补协议解析测试：例如当前 WS v2/v3 分支直接读取二进制头，未像 UDP 分支一样完整核对负载长度；hello 字段类型也应统一检查。这是本地源码发现的具体待办，本轮结构整理未顺带改变协议行为。
