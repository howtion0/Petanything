# 三类宠物核心

| 后端 | 源码入口 | 使用说明 |
|---|---|---|
| 图片帧序列 | [picture](picture) | [比格 73 帧、EAF 与素材制作](../docs/frames.md) |
| Spine | [spine](spine) | [完整 SDK 与 ESP32 工程](../projects/esp32/spine/INTEGRATION.md) |
| Live2D | [PurismCore](live2d/purism) | [桌面方案](../docs/desktop-live2d.md)、[小智融合](../link/xiaozhi/INTEGRATION_GUIDE.md)、[独立 Agent](../projects/esp32/live2d-agent/INTEGRATION.md) |

默认 `./petanything build core` 和 `./petanything test core` 不需要角色素材。三种后端继续使用原有 API，未编造统一资源包或运行时。

显示渲染器、动作工具、硬件与传输入口见[模块导航](../docs/module-map.md)，不会因提取核心而丢弃完整应用。
