# 小智专区：完整应用与已整理模块

完整V1应用入口见[apps/esp32-s3-v1](apps/esp32-s3-v1)，完整S31应用入口见[apps/esp32-s31](apps/esp32-s31)。这两个入口是指向projects下完整应用的相对链接，包含启动、状态机、显示、板驱动、配置、构建、语言资源与上游模块，不是只剩语音的裁剪包。

这里另集中两条小智固件中逐文件相同的语音、通信、配网与电源公共源码。ESP32 V1 与 S31 工程通过相对源码链接引用这一份；当前仍由各自 ESP-IDF 工程编译，不是已经脱离小智应用的独立 SDK。

| 模块 | 内容 | 当前依赖 |
|---|---|---|
| `application/` | 两套应用逐字节一致的Application、状态机与系统信息 | 启动main.cc、Kconfig、CMake和板型配置仍由完整应用控制 |
| `display/`、`led/` | 小智显示层、LVGL界面、GIF/JPEG辅助与LED实现 | 保留原API、板型选择与依赖 |
| `boards/` | 两个导入版本相同的上游板卡和公共驱动 | 此目录的存在不等于这些板卡经过PetAnything验证 |
| `resources/` | 两条分支相同的语言与提示资源 | 保留各原工程相对路径；生成文件仍在原构建位置 |
| `power/` | 电源计时器、休眠、背光、ADC电池、AXP2101与SY6970 | ESP-IDF、Application、Board、I²C；实际启用取决于板卡 |
| `audio/` | Codec、PCM 输入输出、AFE/Lite 引擎、Opus 队列、唤醒与嘴型包络 | ESP-IDF、FreeRTOS、esp-sr、esp_audio_codec、板级 AudioCodec |
| `protocols/` | Protocol 抽象、WebSocket、MQTT 控制 + UDP 音频、字体能力 | Board 网络接口、Settings、Application 调度、cJSON、PSA Crypto |
| `provisioning/` | WifiBoard 与应用状态／提示音的配网衔接 | `ports/esp-bsp/wifi`、Application、显示和语言资源 |
| `ota/` | 版本检查、激活、服务配置与固件升级 | ESP-IDF OTA、HTTP、Board；策略仍在应用 |
| `session/` | NVS Settings、对话令牌、小智 MCP | 既有应用与网络接口；不是独立通用 MCP Bridge |

**配网基础组件**在 [`ports/esp-bsp/wifi`](../../ports/esp-bsp/wifi)，是原锁定版本 `78/esp-wifi-connect 3.2.2`，包含热点、网页、DNS、连接和 SSID 管理。它没有宠物渲染依赖，可作为 ESP-IDF 移植的起点。WifiBoard 则保留在此处，因为它仍调用小智应用与提示界面。

研究记录见 [语音传输与配网](../../docs/xiaozhi-research.md)。两个应用的 `INTEGRATION.md` 说明板卡与构建限制。模块拆分保留源码字节内容与原 MIT 声明，映射见 `catalog/source-layout.json`。

验证入口：

```sh
./petanything test esp32-live2d
./petanything test esp32-s31-live2d
./petanything build esp32-live2d
./petanything build esp32-s31-live2d
```

具体已有融合方式见[融合与电源管理说明](INTEGRATION_GUIDE.md)。本轮不实现新的通用协议、状态机或平台HAL；未实现部分只记录现状。
