# Live2D ESP32 WiFi/MQTT Gateway 施工文档

版本：`1.4.2-v2`
前置版本：BLE audio streaming firmware `v1.0`
硬件目标：Waveshare ESP32-S3-Touch-AMOLED-1.8 V2 (`CO5300 + CST816`)。V1 (`SH8601 + FT3168`) 记录保留但不是当前出货硬件。

## 目标

给 ESP32 固件加入 WiFi/MQTT gateway，同时保持现有 BLE、remote_dispatch 环形缓冲、ACK/status、压降法、PI 控制法和 I2S DMA 播放链路不变。

运行时规则：

- BLE 和 WiFi/MQTT 两条入口解耦。
- 同一时间只允许一个入口拥有音频会话。
- V2 固件中 BLE 和 WiFi/MQTT 都会初始化；由 `remote_gateway` 做会话 owner 互斥。
- BLE 已连接时暂停 WiFi 重连；BLE 断开后恢复 WiFi 连接，避免两个入口反复抢资源。
- BLE 已开始工作时，MQTT 不接管。
- MQTT 已开始工作时，BLE 不接管。
- 当前 owner 结束、取消、断线或播放 drain 完成后释放。

## WiFi 配置

开发测试 WiFi：

```text
ssid: kyle
password: SET_LOCALLY
```

实现要求：

- 凭据走 Kconfig 或构建配置。
- 协议处理代码不直接硬编码密码。
- 串口启动日志打印 SSID 和 MQTT broker，但不打印密码。

建议 Kconfig：

```text
CONFIG_LIVE2D_WIFI_ENABLED=y
CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM=8
CONFIG_LIVE2D_WIFI_SSID="kyle"
CONFIG_LIVE2D_WIFI_PASSWORD="SET_LOCALLY"
CONFIG_LIVE2D_MQTT_BROKER_URI="mqtt://192.168.135.73:1883"
CONFIG_LIVE2D_MQTT_DEVICE_ID="live2d-atri"
```

V2 同时启用 BLE、WiFi/MQTT、LVGL 和 Live2D 运行时后，内部 SRAM 更紧张；WiFi 静态 RX buffer 固定为 `8`，避免启动 WiFi 时 `malloc buffer fail`。
NimBLE host 动态内存放到 PSRAM，WiFi/MQTT gateway 延迟到首帧渲染后启动，避免开机显示路径被无线栈抢内部 SRAM。

## MQTT Topic

```text
live2d/{device}/cmd          PC -> ESP32，文本命令
live2d/{device}/audio/in     PC -> ESP32，二进制 START/DATA/END/CANCEL
live2d/{device}/audio/status ESP32 -> PC，二进制 ACK/status
live2d/{device}/state        ESP32 -> PC，在线/会话状态 JSON
```

## 复用协议

MQTT `audio/in` 的 payload 和 BLE audio characteristic 完全一致：

```text
START  0x01 + total_hint/u32 + sample_rate/u16 + channels/u8 + format/u8
DATA   0x02 + seq/u16 + PCM payload
END    0x03
CANCEL 0x04
```

MQTT `audio/status` 的 payload 和 BLE status notify 完全一致：

```text
0x10 + free/u32 + fill/u32 + received/u32 + read/u32 + high_water/u32 + active/u8 + finished/u8
```

## 组件边界

```text
components/remote_dispatch
  owns audio ring / command queue / status callback
  不关心 BLE 或 MQTT

components/remote_gateway
  owns audio packet parser state machine
  owns current transport owner
  exports status encoder

components/remote_wireless
  owns BLE GATT only
  on write -> remote_gateway
  on status callback -> BLE notify

components/gateway_wifi
  owns WiFi STA + MQTT client
  on MQTT cmd -> remote_protocol + remote_dispatch
  on MQTT audio/in -> remote_gateway
  on status callback -> MQTT publish
```

## ESP32 开发步骤

1. 新增 `remote_gateway`，迁移 BLE 音频包解析状态机。
2. `remote_wireless` 改成薄 BLE adapter，不改变 UUID 和包格式。
3. 新增 `gateway_wifi`，先只连 WiFi 并打印 IP。
4. 加 MQTT connect/subscribe/state publish。
5. MQTT `cmd` topic 接入现有命令调度。
6. MQTT `audio/in` 接入 `remote_gateway`。
7. status callback 同时支持按 owner 发 BLE notify 或 MQTT publish。
8. 加互斥 owner 和断线 cancel/release。
9. 编译、烧录、串口日志检查。
10. 跑 3 秒和完整 `03.mp3` watermark/pi WiFi 测试。

## 测试计划

BLE 回归：

```text
3 秒 03.mp3 watermark
3 秒 03.mp3 pi
完整 03.mp3 watermark
完整 03.mp3 pi
```

WiFi/MQTT 新增：

```text
3 秒 03.mp3 watermark
3 秒 03.mp3 pi
完整 03.mp3 watermark
完整 03.mp3 pi
```

互斥：

```text
BLE owner active -> MQTT START rejected
MQTT owner active -> BLE START rejected
MQTT disconnect -> remote audio cancel and owner released
BLE disconnect -> remote audio cancel and owner released
```

串口必须看到：

```text
wifi connected ip=...
mqtt connected broker=...
mqtt subscribed topic=...
audio stream start source=mqtt
audio rx progress ...
audio stream end ...
remote audio stream play done ...
```

## 开发日志

### 2026-06-25 22:xx

- 已确认 BLE 固件当前入口在 `components/remote_wireless`。
- 已确认音频环形缓冲和 ACK 数据源在 `components/remote_dispatch`。
- 施工方向：新增 `remote_gateway` 复用音频解析，新增 `gateway_wifi` 处理 WiFi/MQTT。
- 保持 BLE GATT UUID、status 包、DATA 包格式不变。

### 2026-06-25 22:xx remote_gateway

- 新增 `components/remote_gateway`。
- 把 START/DATA/END/CANCEL 解析状态机从 BLE 入口抽到 gateway。
- 新增 `RemoteGatewaySource` owner，当前支持 `ble` 和 `mqtt`。
- status encoder 统一为 `remote_gateway_encode_status_packet()`。
- `remote_wireless` 改为 BLE GATT adapter，UUID 和包格式不变。

### 2026-06-25 22:xx gateway_wifi

- 新增 `components/gateway_wifi`。
- 新增 WiFi STA 配置项：`CONFIG_LIVE2D_WIFI_SSID` / `CONFIG_LIVE2D_WIFI_PASSWORD`。
- 新增 MQTT 配置项：`CONFIG_LIVE2D_MQTT_BROKER_URI` / `CONFIG_LIVE2D_MQTT_DEVICE_ID`。
- MQTT `cmd` topic 复用 `remote_protocol_parse_text()`。
- MQTT `audio/in` topic 接入 `remote_gateway_audio_packet(REMOTE_GATEWAY_SOURCE_MQTT, ...)`。
- `remote_dispatch` status callback 通过 gateway fan-out 给 BLE notify 和 MQTT publish。

### 2026-06-25 22:xx build

- 执行 `. scripts/esp-idf/export.sh && idf.py -B build_nogit build`。
- 构建通过。
- 输出固件：`build_nogit/live2desp32agent.bin`。
- app size：`0x398740`，最小 app partition `0x400000`，剩余 `0x678c0`，约 10%。

### 2026-06-25 23:xx IMU / MQTT pacing / docs

- 用户反馈陀螺仪左右方向反了。
- 只修正 `main/main.c` 中水平 X 映射：
  - `imu_x = -(angle_y - origin_x) / scale`
  - `view_imu_x = -(angle_y - origin_x) / scale`
- 初版只改水平映射，后续完整 WiFi 音频测试发现旧 I2C driver 在高负载下会 WDT，因此增加了 I2C 稳定性保护。
- 重新构建通过：`live2desp32agent.bin` size `0x36dfa0`，app 分区剩余约 14%。
- 已烧录到 ESP32。
- 串口启动确认：
  - `QMI8658 ready`
  - `imu ready ...`
  - `imu_samples` 持续增长
  - `wifi connected ssid=FMai ip=192.168.167.46`
  - `mqtt connected broker=mqtt://192.168.167.73:1883`
  - `mqtt subscribed topic=live2d/live2d-atri/audio/in`
- 新增对接文档：`docs/WIFI_MQTT_TO_ESP32.zh.md`。
- 烧录后 WiFi/MQTT 3 秒 watermark 小样通过：
  - `bytes=96000`
  - `packets=534`
  - `finalFill=0`
  - `finalReceived=96000`
  - `finalRead=96000`
  - `drainComplete=true`

### 2026-06-26 00:xx I2C stability / full WiFi tests

- 串口定位到两类 interrupt WDT：
  - `touch_task -> ft3168_read_regs -> i2c_master_write_read_device`
  - `qmi8658_task -> qmi8658_read_state -> i2c_master_write_read_device`
- V1 旧记录：FT3168 启动 probe 失败时曾不启动触摸轮询；这个策略不能用于 V2。
- V2 当前硬件层使用 CST816 `0x15`，触摸轮询保持在板级组件内，不改 gateway/协议层。
- 历史记录：曾尝试在远程音频 stream active 时暂停 IMU I2C 采样，并调整 I2C timeout / sample period。
- 当前 V2 要求：gateway 层不再改触摸/IMU 行为；触摸、IMU、显示只在板级硬件层适配 CO5300/CST816/QMI8658，通信层只处理 BLE/WiFi/MQTT owner 互斥。
- 构建通过：`live2desp32agent.bin` size `0x36e0d0`，app 分区剩余约 14%。
- 已烧录到 ESP32。
- 启动稳定性确认：
  - V1 旧日志：`FT3168 touch polling not started because probe failed`
  - V2 预期日志：`initialize CO5300 QSPI AMOLED V2 ...`、`initialize CST816 touch over I2C`
  - `QMI8658 ready`
  - `imu_samples` 持续增长
  - `wifi connected ssid=FMai ip=192.168.167.46`
  - `mqtt connected broker=mqtt://192.168.167.73:1883`
- WiFi/MQTT 完整 `03.mp3` watermark 通过：
  - `bytes=8387334`
  - `packets=46597`
  - `durationSeconds=263.3834548750019`
  - `averageBytesPerSecond=31844.57430699476`
  - `statusUpdates=2051`
  - `finalFill=0`
  - `finalReceived=8387334`
  - `finalRead=8387334`
  - `highWater=88228`
  - `drainComplete=true`
- WiFi/MQTT 完整 `03.mp3` PI 通过：
  - `bytes=8387334`
  - `packets=46597`
  - `durationSeconds=263.55114474499715`
  - `averageBytesPerSecond=31824.31253757327`
  - `statusUpdates=2051`
  - `finalFill=0`
  - `finalReceived=8387334`

### 2026-07-04 V2 BLE + WiFi/MQTT coexist

- 发布版本：`1.4.2-v2`，GitHub tag 使用 V2 后缀。
- V2 硬件层保持 CO5300 + CST816 + QMI8658，不再引入 V1 的 SH8601/FT3168 workaround。
- `app_main` 同时启动 BLE gateway 和 WiFi/MQTT gateway。
- `remote_gateway` 继续作为统一 owner；BLE 和 MQTT audio packet 都进入同一 parser/state machine。
- BLE 连接成功时断开 WiFi，并暂停 WiFi 自动重连；BLE 断开时恢复 WiFi connect。
- WiFi 断线时如果 BLE 仍连接，则不立刻重连，避免 GUI 选择 BLE 时 WiFi 反复抢内部 SRAM 和无线资源。
- `CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM=8` 写入 `sdkconfig.defaults`，解决 BLE + WiFi 同启时 WiFi 初始化内存不足。
- `CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_EXTERNAL=y` 写入 `sdkconfig.defaults`，把 NimBLE host 动态分配移到 PSRAM。
- WiFi/MQTT gateway 延迟 8 秒启动；串口确认 `initial render complete` 先于 `wifi mqtt gateway starting`。
- 数据流控制从 PC sender 入手：BLE/MQTT sender 都先等 START status ACK，再根据 `free/fill/received/read` 背压发送 DATA，END 后等待 drain ACK。
  - `finalRead=8387334`
  - `highWater=66780`
  - `drainComplete=true`

### 2026-07-05 V2 local BLE/WiFi batch validation

- 当前测试 WiFi：`kyle` / `SET_LOCALLY`。
- 当前 MQTT broker：`mqtt://192.168.135.73:1883`。
- BLE 长流式 `03.mp3` 已通过：
  - `bytes=8387334`
  - `packets=46597`
  - `finalFill=0`
  - `finalReceived=8387334`
  - `finalRead=8387334`
  - `drainComplete=true`
- BLE 断开后 WiFi 自动恢复：
  - `wifi connected ssid=kyle ip=192.168.135.159`
  - `mqtt connected broker=mqtt://192.168.135.73:1883`
- 当前测试目录 4 个 WAV 已分别通过 BLE 和 MQTT batch sender：
  - `ATR_b102_015.wav`
  - `ATR_b102_016.wav`
  - `ATR_b102_017.wav`
  - `ATR_b102_018.wav`
- 测试期间触摸/IMU 日志持续存在，`touch press/release` 和 `imu_samples` 正常增长；没有引入“音频期间暂停触摸/IMU”的策略。
