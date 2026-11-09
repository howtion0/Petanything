# ESP BSP 适配入口（基于 ESP-IDF）

根目录按用户要求命名为 `ports/esp-bsp`；Wi-Fi 组件和 BOX3 资源实现仍使用 ESP-IDF，未改动厂商 SDK 名称或各板配置。

状态：已有部分实现，完整应用从 `projects/esp32/` 构建；本目录不是独立固件。平台职责与验收规则见 [ports 总览](../README.md)。

## 已有模块

| 模块 | 作用 | 实际入口 |
|---|---|---|
| 配网 | Station、AP、HTTP/DNS 配网、NVS SSID 管理 | [wifi/INTEGRATION.md](wifi/INTEGRATION.md) |
| 宠物资源 | 模型/背景包、Flash 槽、HTTP 更新、NVS 选择和逐角色轮换 | [pet_assets/pet_resources.cc](pet_assets/pet_resources.cc)、[BOX3 集成与验证](../../projects/esp32/xiaozhi-live2d/BOX3_RESOURCES.md) |

`wifi/78__esp-wifi-connect` 保留原组件名及锁定版本，不改名以免重复注册。配网提示和进入配网的应用逻辑仍在 [小智 provisioning](../../link/xiaozhi/provisioning)。

`pet_assets/` 当前为 ESP-IDF 组件，包头解析/模型选择已迁入 `core/resources`，倾斜算法迁入 `core/picture`，构建直接引用公共目录，旧 include 保留兼容链接。资源生命周期、渲染切换和分区/HTTP/NVS 仍耦合；这不是通用 SD/文件安装器。小智应用镜像更新另见 [小智 OTA](../../link/xiaozhi/ota/README.md)。

## 其余平台职责在哪里

| 职责 | 当前实现位置与后续边界 |
|---|---|
| 时间、任务、内存 | 各 runtime、显示与音频服务中直接使用 ESP/FreeRTOS；尚无统一 OS 适配接口 |
| 显示与输入 | [小智显示](../../link/xiaozhi/display)、[板类](../../link/xiaozhi/boards)、原帧序列工程；板类继续持有总线和驱动 |
| 网络 | [小智协议](../../link/xiaozhi/protocols)与独立 Agent 分开保留；配网组件不是整个网络协议栈 |
| 音频 | [小智音频](../../link/xiaozhi/audio)及各板 codec；独立 Agent 的 PCM 通道保留原入口 |
| 电源 | [小智电源](../../link/xiaozhi/power)与板级 PMIC；代码存在不等于每块板启用 |

## 构建与边界

从仓库根目录使用已有命令，例如：

```sh
python3 tools/petctl.py list
python3 tools/petctl.py build esp32-box3-pets
python3 tools/petctl.py test esp32-box3-pets
# 鲸鱼娘 / ATRI / 六花，双固件槽，独立分区配置
python3 tools/petctl.py build esp32-box3-trio
python3 tools/petctl.py test esp32-box3-trio
```

构建需要对应模型、依赖、私有配置与工具链。不同板型独立选择配置：V1、V2、S31、正点原子 BOX3 不能共用一套 sdkconfig。源码接入回归见 [验证记录](../validation-2026-11-03.md)，用户授权的最新 BOX3 烧录与验收见上方 BOX3 集成记录，不沿用历史结论。
