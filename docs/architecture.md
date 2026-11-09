# 社区理念对应的实际代码结构

当前目标是让宠物表现、连接能力和硬件组合各有入口，并保留已有可运行工程。社区总纲作为方向参考；本文按实际代码区分已拆分部分与未来接口。

```mermaid
flowchart TB
  CLI[petanything / 工程与板卡目录] --> Apps[ESP32 与 Linux 应用]
  Apps --> Core[core: picture / spine / live2d]
  Apps --> Link[link/xiaozhi: 音频、协议、会话与配网提示]
  Link --> Wifi[ports/esp-bsp/wifi: station、热点、网页与SSID]
  Apps --> Boards[板级驱动: V1 / V2 / S31 / RK3506]
  Assets[.local: 模型、图集、独立依赖] --> Apps
```

## 现在怎样使用和维护

| 代码层 | 已有实现与边界 |
|---|---|
| `core/picture` | 真实73帧模型表、动作行和时序；EAF解码／屏幕刷新仍在ESP32适配中；不是通用GIF播放器 |
| `core/spine` | OpenSpineSDK C99 API、播放器、骨架读取与软件光栅化；运行时另在`.local` |
| `core/live2d/purism` | V1、S31、RK三份逐文件相同的37个核心源文件已合并；不同渲染器仍各自保留 |
| `link/xiaozhi` | V1/S31相同的语音、WS、MQTT+UDP、会话、MCP与WifiBoard源码；仍依赖小智Application／Board |
| `ports/esp-bsp/wifi` | 从锁定组件拆出的配网基础实现；两套小智工程通过本地override实际编译它 |
| `projects` | 可构建应用入口、各自的板型选择／分区／工具链；兼容路径链接到共享源码 |
| `boards` | 板卡与后端支持表、RK3506 ST7796／FT6336U已跑通基线代码与资料 |
| `experiments` | 旧Spine/LVGL桌面对照，不替代独立SDK主线 |

每个项目的入口、依赖和无烧录构建命令由`catalog/projects.json`定义。`boards/catalog.json`只列本次整理的组合；小智上游包含的其他板卡不等于PetAnything验证过。`catalog/source-layout.json`记录共享源码的相对链接，`verify`同时检查链接去向与导入文件摘要。

RK3506保留用户确认已跑通的工程基线。本轮验证了SDK的主机探针、ARMv7库与屏幕／触摸脚本语法；导入的交叉构建脚本只产生探针和静态库，持续Live2D到ST7796显示的统一应用入口尚未在本仓库闭合。两种证据分别记录，见对应集成说明。

## 后续统一接口

三个动画后端目前各自API继续有效。下一步从真实交互提取`touch`、`drag`、`shake`、`listen`、`think`、`speak`和`notify`事件，将动作请求映射到各后端动作名。图片、Spine与Live2D应通过资源清单明确声明类型和预算。

Core负责角色与动画，Port负责平台能力，Board负责具体硬件组合，Link负责外部服务适配。共享不要求每个文件被多个后端使用；要求职责清楚、依赖显式、能按适用条件验证。小智语音和配网的进一步去耦见[研究记录](xiaozhi-research.md)。

统一宠物包、自动降级、跨设备身份、独立MCP Bridge、Studio、Hub与Steam星跃均属于后续设计，不列入本次实现。

## 新归入的独立能力

完整独立能力、共享源码与保留重复的理由见[模块导航](module-map.md)。自有Agent连接组件显式位于`link/live2d-agent`，PC/MCP位于`apps/live2d-agent-tools`；桌面Live2D有`projects/desktop`独立入口；视觉算法在`vision/openmv`；已有制作工具从`tools/README.md`可见。它们与小智并列，不依附于某个板型。

小智专区还集中两套应用相同的application、display、led、boards、resources。原启动main.cc、构建文件和芯片配置保留各自版本。独立Agent只共享逐字节相同的核心文件，自有BLE/MQTT/PCM组件保持完整。没有新建运行时调度器或协议转换层。

数字资产、现存尺寸和历史修复版本从`assets`统一查看，重要SDK2.0的差异保存在`versions`。OpenMV保持视觉算法定位，尚未与宠物事件接通。完整验证分层见[验证记录](validation.md)。
