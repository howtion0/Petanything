# 先选板卡，再选动画后端

| 板卡 ID | 硬件组合 | 已整理后端 | 工程 ID |
|---|---|---|---|
| `waveshare-amoled-v2` | ESP32-S3、CO5300、CST820、368×448 | **帧序列 EAF**、Spine | `esp32-frames` / `esp32-spine` |
| `waveshare-amoled-v1` | ESP32-S3、SH8601、FT3168 | Live2D + 小智 | `esp32-live2d` |
| `alientek-box3` | 正点原子 DNESP32S3B3、ST7789V2、CHSC5432、AW9523B、320×240 | Live2D + 小智，实板交互验收进行中 | `esp32-box3-live2d`；[记录](../projects/esp32/xiaozhi-live2d/BOX3.md) |
| `esp32-s31-st7796` | ESP32-S31、ST7796U、480×320 | Live2D 显示实验 | `esp32-s31-live2d` |
| `rk3506-st7796` | Luckfox RK3506B、ST7796、FT6336U | 用户确认已跑通的显示／触摸基线；关联 Live2D 库 | `rk3506-st7796` / `rk3506-live2d` |
| `host` | 当前开发电脑 | Core 静态库与帧时序、Spine 无窗口验证 | `core` / `desktop-spine-lvgl` |

```sh
./petanything list --backend frames
./petanything build --board waveshare-amoled-v2 --backend frames
./petanything test --board waveshare-amoled-v2 --backend frames
```

命令中的 build 不会烧录；RK 的默认 build 是主机构建，交叉构建见其说明。选择没有适配的板卡／后端组合会明确报错，不会偷偷降级到另一种动画。

机器可读定义在 `boards/catalog.json`，用于命令行选择；引脚和驱动配置仍以各工程现有 BSP 为准。此表不把小智上游支持的所有板子算成 PetAnything 已验证板子。`hardware/` 中两份自研板草案也不计入完成适配的板卡。


## 独立Agent与桌面／视觉入口

V2还有用户提供的独立Live2D Agent应用，根ID为`esp32-live2d-agent`。该包使用CO5300，触摸在自身代码／文档里称CST816；不得以其他V2工程的CST820名称改写它。板级配置与自己的BLE/MQTT/PCM方案一同保留，使用工程ID明确选择，避免把同一屏幕等同同一固件。

桌面Live2D独立ID是`desktop-live2d`，与RK共用SDK；OpenMV是`openmv-minimal`，其中RV1106只属于原计划，未加入实板支持表。详见各工程INTEGRATION。
