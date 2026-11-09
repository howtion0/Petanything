# 自有 Live2D Agent 连接模块

与[小智专区](../xiaozhi/README.md)并列保留。这里的入口指向[获奖版完整 ESP32 应用](../../projects/esp32/live2d-agent/INTEGRATION.md)的真实组件，没有复制第二套源码。

| 入口 | 原有职责 |
|---|---|
| [remote_protocol](remote_protocol) | 命令、音频协议结构与编解码 |
| [remote_wireless](remote_wireless) | NimBLE GATT、无线命令与音频接收 |
| [remote_dispatch](remote_dispatch) | 命令分发到宠物运行时 |
| [remote_gateway](remote_gateway) | Wi-Fi/MQTT 通道和音频接收 |
| [gateway_wifi](gateway_wifi) | 此版自己的 Wi-Fi 初始化和连接配置 |
| [audio_tone](audio_tone) | 本地/远程 PCM 播放、缓冲与音频资源管理 |
| [电脑端与 MCP](../../apps/live2d-agent-tools/INTEGRATION.md) | TS 核心、CLI/Web、主 MCP、TALKMCP、平台壳 |

这些仍是原 ESP-IDF 应用组件，不能当作已脱离硬件的跨平台 SDK。原板级驱动、main.c、渲染器与配置继续在完整工程内。不同模块如何串联、协议差异和实际构建命令见[AI 接力说明](../../docs/AI_HANDOFF.md)。

本协议的 MQTT PCM 音频与小智的 MQTT 控制＋UDP Opus 音频不同，不能互换。没有找到的按键休眠／低电量实现不补写。
