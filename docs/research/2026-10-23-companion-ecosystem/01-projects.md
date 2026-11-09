# 开源陪伴宠物：项目比较与筛选

核对日期：2026-10-23。范围同时包含屏幕宠物、实体桌面机器人、纯桌面宠物和相邻的动作机器人。目标是找到能长期借鉴的工程，而不是列出所有叫“AI 宠物”的产品。

## 1. 用什么标准筛选

**社区活跃度与完整性分开看，先检查开源范围。** Star 只反映关注度；派生仓库可能继承上游全部提交与贡献者，不能用这些数字证明自己的社区活跃。

用户补充的第三个目标是 **Agent 友好**：新人把源码交给编程 AI 后，能定位、构建、修改并验收，服务于课设、毕设和个人产品。应额外检查真实可执行命令、局部文档、依赖锁定、测试入口和可机器解析的工程信息，不能仅凭仓库里有 `AGENTS.md` 就判定达标。落实到本仓库的指南见 [Agent 友好开发](../../AGENTIC_DEVELOPMENT.md)。

| 维度 | 核对项 | 不应误判为 |
|---|---|---|
| 持续维护 | 默认分支提交、正式版／预发布、依赖更新、停更／归档情况 | 最近一次 push 就说明核心代码健康 |
| 协作能力 | 近期不同贡献者、PR 合并与评审、Issue 有实际回应、维护入口 | 总 Fork 数、机器人提交、群人数 |
| 工程完整性 | 源码、构建配置、锁定依赖、使用说明、示例、测试／CI、可下载发行物 | 有视频、有二进制、有一份 README |
| 产品闭环 | 安装、配网／配置、交互、退出／恢复、升级、内容导入 | 会显示角色或能接 LLM 就是完整宠物 |
| 可扩展性 | 模型／动作／应用接口、插件生命周期、协议文档、兼容版本 | 源码里“可以自行修改” |
| 可持续接入 | 代码与素材授权清晰、平台匹配、维护者可识别 | 仓库公开就能整包再发布 |

建议以后每个候选都形成一张“维护证据 + 完整性缺口 + 接入成本”卡片。暂不计算看似精确的综合分：本轮没有全量 PR 响应统计，也没有实测各项目。当前优先级是有证据支持的工程判断。[活跃度抽样与限制](activity.md)单独记录。

## 2. ESP32 与嵌入式：不止小智和喵伴

| 项目与原始来源 | 工程形态／完整性 | 值得 PetAnything 研究的部分 | 取舍与边界 |
|---|---|---|---|
| [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) | ESP-IDF 语音终端；设备协议、配网、音频、OTA、众多板级实现 | 对话状态、电源与联网恢复、设备 MCP、板级扩展 | 近期维护强；它首先是对话底座，不等于完整养成系统。保留现有专区和锁定版本，不能因上游升级而自动替换本机已验证分支 |
| [ESP-Brookesia](https://github.com/espressif/esp-brookesia) + [ESP-VoCat／喵伴](https://docs.espressif.com/projects/esp-dev-kits/zh_CN/latest/esp32s3/esp-vocat/index.html) | 官方开发板、BSP 与应用框架组合；喵伴是设备，Brookesia 是软件框架 | 服务／应用分层、GUI 生命周期、音频服务、应用分发 | 厂商持续维护，适合研究平台组织。主分支与稳定分支能力不同，不把新主线的 JS／Lua／WASM 等能力当作旧喵伴固件现成功能 |
| [原版 Stack-chan](https://github.com/stack-chan/stack-chan) | ESP32／M5Stack；固件、MOD、网页工具、外壳和原理图 | 机器人表现、JS／TS MOD、创作与分享、设备兼容信息 | 近期有正式发行和社区讨论；是独立于小智的路线。当前固件与 M5Stack 出厂固件不可混为一版 |
| [M5Stack StackChan](https://github.com/m5stack/StackChan) | 固件、遥控器、手机 App、服务端的产品工程集合 | 完整设备到 App 链路；Mooncake 应用生命周期与 LVGL 资源管理 | README 明示源码更新可能滞后已发布产品。固件目录有 MIT，不能把根目录未识别许可证解释成全部目录同一许可 |
| [OpenCat ESP32](https://github.com/PetoiCamp/OpenCatEsp32-Quadruped-Robot) | BiBoard／ESP32 动作机器人固件；与老 NyBoard／AVR 路线不同 | 动作技能、舵机调度、校准、传感器输入与控制接口 | 有近期维护与长期产品生态；是实体动作参考，不能直接当屏幕桌宠 UI 底座 |
| [Catode32](https://github.com/moonbench/catode32) | 小屏虚拟宠物；行为、状态、商店、小游戏、环境与养成相互作用 | **小游戏结果回写宠物状态**、自主行为选择、小屏交互闭环 | 最近提交活跃但主要单人维护；代码 MIT，插画另有 CC BY-NC-ND 条件。适合玩法研究，不能原样打包其美术 |
| [TamaBouchi](https://github.com/benda95280/TamaBouchi) | ESP32 养成宠物，PlatformIO／EDGE 场景结构，含 FlappyTuck | 场景管理、按键监听、碰撞／得分、疲劳和奖励 | 默认分支最近提交为 2025-07，作为源码案例降权；GPL-3.0 工程，不能不加区分地复制进拟宽松授权代码 |

喵伴相关来源应分层登记：官方 [ESP-VoCat BSP](https://github.com/espressif/esp-bsp/tree/master/bsp/esp_vocat)、Brookesia 应用框架、第三方 [EchoEar 小智移植](https://github.com/aihwmakers/xiaozhi-esp32-echoear) 是不同维护主体。另有 [ESP-VoCat-S31 方案](https://docs.espressif.com/projects/esp-adf/zh_CN/latest/solution-center/ai-companion.html)，不能与本仓库 ESP32-S31/ST7796 工程合并成同一板卡。

ESP32 候选应覆盖至少五种独立技术方向：语音终端、应用平台、可编程机器人、传统养成宠物、动作控制。不是搜到十个小智 fork 就有十种技术路线。对于 [xiaozhi-esp32-pet](https://github.com/hpy666666/xiaozhi-esp32-pet) 等派生工程，可单独研究舵机／表情增量，但应先和上游比较新增提交与实际维护者，再讨论是否纳入长期参考。

## 3. Windows／macOS／Linux 桌面与 Linux 硬件

平台栏是上游当前文档或发行包的支持声明，不是本轮实测。Web 能打开、服务能跑、透明桌宠窗口能用、GPU 能加速，是四种不同的兼容性。

| 项目 | 平台与完成形态 | 最值得借鉴的能力 | 维护与接入判断 |
|---|---|---|---|
| [AIRI](https://github.com/moeru-ai/airi) | Web；桌面重点 Windows／macOS；Live2D／VRM、语音与外部服务 | 角色表现与服务解耦、跨端组件、Minecraft 等游戏服务 | 多人近期提交与发行记录，列为重点。README 仍描述部分插件能力在开发；Linux 浏览器可用不等于 Linux 原生桌宠已同等验收 |
| [VPet](https://github.com/LorisYounger/VPet/blob/main/README_en.md) | Windows／WPF，Steam 发行、独立核心库、MOD 制作工具 | **帧动画养成、存档、物品、动作、创意工坊和插件** | 内容生态和产品闭环值得重点学习；源码可复用不代表 WPF 可直接迁移到 ESP32 或 Linux；默认动画授权单列 |
| [OpenPets](https://github.com/OpenPetsHQ/openpets) | Windows、macOS Intel／ARM、Linux AppImage；帧动画桌宠与插件平台 | 插件清单、权限、宿主 UI、定时／存储、测试工具、养成插件 | 与“轻量宠物 + 社区扩展”高度匹配。官方文档完整，但本轮近期 API 样本不足，维护置信度须保留。旧 `alvinunreal/openpets` 已是兼容镜像 |
| [N.E.K.O.](https://github.com/Project-N-E-K-O/N.E.K.O) | 官方仓库给出 Windows／macOS／Linux 启动入口与 Linux 部署；Python 服务、桌面界面、插件 | 对话、角色、记忆、主动陪伴与插件的整合 | 有近期仓库活动和正式／nightly 发行；不要把 README 愿景中的跨设备生态全部当成已验证能力。Linux 服务部署不代表所有桌面交互等价 |
| [BongoCat](https://github.com/ayangweb/BongoCat) | 当前 README 主张 Windows／macOS；输入驱动 Live2D 桌宠 | 鼠标／按键与角色动作映射、模型更换、轻量无对话陪伴 | 近期有多人提交；功能聚焦但闭环清楚。旧 Linux 标签不足以证明当前 Linux 版本支持；适合交互组件参考 |
| [Open-LLM-VTuber](https://open-llm-vtuber.github.io/en/docs/intro/) | 官方说明 Web 与桌面模式，覆盖 Win／Mac／Linux；语音、视觉、Live2D | ASR／LLM／TTS 服务适配、打断、透明窗口、角色配置 | 架构与文档仍有价值；默认分支最新提交为 2026-05，GitHub 正式版为 2025-08，按当前活跃度降一档；模型与 SDK 许可需单独核对 |
| [PPet](https://github.com/zenghongtu/PPet) | Electron Live2D；历史三平台发行包 | 本地模型导入、窗口置顶、点击穿透、托盘与模型配置 | [最新列出的正式版为 2022 年](https://github.com/zenghongtu/PPet/releases)，适合历史实现参考，不优先作为新平台主底座 |
| [Reachy Mini](https://github.com/pollen-robotics/reachy_mini) | Linux 独立硬件与 PC 连接型号、SDK、daemon、模拟器、应用生态 | **设备 daemon 与应用进程分离**、应用启动／停止、硬件会话 | 近期多人维护与连续版本；非常适合 RK／Linux 路线借鉴。Lite 和 Wireless 运行位置不同，PC 支持也应按 SDK 版本检查 |
| [Mini Pupper](https://github.com/mangdangroboticsclub/mini_pupper) | Linux／ROS 四足机器人生态、多仓库组件 | BSP、机器人应用与硬件资料独立维护 | 属于相邻生态，适合硬件社区组织参考；本轮未深入抽样近期维护，不作主底座推荐 |

### 需要单列的“公开资料／受限源码”

- [DOLY](https://github.com/robotdoly/DOLY-DIY) 提供 DIY 资料与 SDK，但仓库声明 CC BY-NC-SA 4.0。应登记为带非商业限制的参考，不能和 MIT／Apache 项目视作同一可复用等级。
- [Vector 源码](https://github.com/digital-dream-labs/vector/blob/main/LICENSE) 不是简单的“完全闭源”，也不是无条件开源。其自定义许可将用途限制在 Covered Products 等条件内；本轮已读取原文，不能将整套代码移到任意宠物硬件。
- [Cozmo SDK](https://github.com/anki/cozmo-python-sdk) 有实际游戏示例，但 SDK 开放不等于机器人固件、云端与全部资产开放。可研究事件式玩法，不把它宣传成完整开放硬件底座。

## 4. 哪些优先深入

**第一批：按各自职责深入，而不是选一个赢家替换所有代码。**

| 目标 | 先研究 | 要拿到的具体结果 |
|---|---|---|
| ESP32 语音、配网、OTA、电源 | 已有小智融合版 + 上游差异 | 保留完整链路，明确当前配置／未启用能力与版本升级代价 |
| ESP32 第三方应用与机器人扩展 | Stack-chan、M5Stack StackChan、Brookesia | MOD／应用进入退出、硬件能力声明、UI／音频资源归属 |
| 传统宠物与小游戏 | Catode32 + VPet | 状态、行为、游戏结果、奖励和存档如何形成闭环 |
| 桌面角色与服务 | AIRI + N.E.K.O. | 桌面宿主、角色渲染、语音服务、记忆和外部工具之间的边界 |
| 社区扩展包 | OpenPets + VPet | 内容包与代码插件如何分别发现、安装、卸载、升级 |
| Linux／RK 应用隔离 | Reachy Mini | daemon、应用进程、停止信号、资源释放与异常恢复 |
| 有舵机的实体宠物 | OpenCat | 动作技能与设备控制契约，不引入不需要的整套 UI |

“功能全”不是“代码多”。对 PetAnything 最有价值的是独立可复现、边界清楚、能持续跟上上游的模块。完整性还应区分源码完整、分发完整和服务完整：开源固件依赖的在线服务未必随仓库一起开放。

## 5. 接回现有仓库的方式

本轮建议，尚未实施：

1. 当前 `core/picture`、`core/spine`、`core/live2d` 管表现；不用它们承载商城、网络、记忆或全部游戏逻辑。
2. `link/xiaozhi` 保持完整专区；自有 `link/live2d-agent` 协议独立。外部方案按“适配器 + 锁定上游版本 + 集成说明”接入，不拆到失去原生构建能力。
3. `projects/desktop` 与 `projects/linux` 保留明确入口。桌面宿主的透明窗口、托盘、输入权限不能藏进 ESP32 板级目录。
4. 外部项目先登记为 `researched`，复现构建后才标 `build-verified`，实际设备或 OS 操作通过才标 `runtime-verified`。这些是建议的新记录状态，当前 CLI 尚未实现它们。
5. 每个外部项目记录原仓库、commit、许可证范围、补丁、维护人、版本兼容与验证证据。只因文件同名或功能类似，不能删除有独立协议和行为的实现。

现状映射参见 [模块导航](../../module-map.md)、[资产清单](../../../assets/README.md)、[小智融合说明](../../../link/xiaozhi/INTEGRATION_GUIDE.md)。
