# 宠物小游戏：玩法与真实接入机制

核对日期：2026-10-23。本文件包含上游现有实现和面向 PetAnything 的建议，分别标明。**当前 PetAnything 尚无本文件建议的通用小游戏框架。**

## 1. 小游戏怎样真正增强陪伴

优先选择 20 秒到几分钟、可随时退出、宠物会参与和回应的玩法。单纯在屏幕上运行另一个游戏，未必能增强与宠物的关系。可以让宠物成为对手、队友、被照料的对象，或在结束后保留一条可理解的状态变化。

建议的互动闭环是：用户或宠物发起 → 明确输入规则 → 短回合 → 宠物情绪／动作反馈 → 结算与保存 → 回到日常。分数、随机数、碰撞和奖励由可测试规则处理；LLM 可以负责解说与角色台词，不替代确定性计分。

## 2. 已存在的源码是怎样做的

### Catode32：场景与养成状态连接

当前默认分支目录有 Rust `crates/core/`，也保留 `micropython/`。搜索索引和 README 的 MicroPython 描述不能代表整个最新源码结构。本轮下载并检查了 `crates/core/src/game.rs`、`scenes/memory_scene.rs`，以及旧 Python 场景管理代码。

记忆游戏通过 `update(..., buttons, dt)` 接受输入和时间，返回目标场景；结束处理会根据完成情况修改 `GameContext` 中的智力、专注等状态及金币。因此，小游戏不是孤立演示，它能影响后续养成。值得借鉴的是共享上下文与明确的场景退出，而非照搬具体属性数值。来源：[当前记忆游戏源码](https://github.com/moonbench/catode32/blob/master/crates/core/src/scenes/memory_scene.rs)、[历史 Python 场景管理](https://github.com/moonbench/catode32/blob/master/micropython/src/scene_manager.py)。

### TamaBouchi：小型 C++ 游戏场景

`FlappyTuckScene` 继承游戏场景，包含 `init`、`onEnter`、`update(deltaTime)`、`draw`，通过输入管理器注册按键回调；按键改变纵向速度，逐帧更新运动与障碍物，处理计分、疲劳暂停和结束。适合研究如何把小游戏接入已有主循环、渲染器和养成数据。维护活跃度较低，不建议直接依赖其后续维护。来源：[FlappyTuckScene.cpp](https://github.com/benda95280/TamaBouchi/blob/main/src/Scenes/Games/FlappyTuck/FlappyTuckScene.cpp)、[场景声明](https://github.com/benda95280/TamaBouchi/blob/main/src/Scenes/Games/FlappyTuck/FlappyTuckScene.h)。

### M5Stack StackChan：应用生命周期与 LVGL 归属

实际模板提供 `onCreate`、`onOpen`、`onRunning`、`onClose`。打开时在 LVGL 锁内创建 UI，运行时处理应用逻辑，关闭时释放按钮。小游戏可作为设备应用，必须明确进入／退出时的资源所有权，不能一直占着宠物画面或遗留定时器。来源：[app_template.cpp](https://github.com/m5stack/StackChan/blob/main/firmware/main/apps/app_template/app_template.cpp)。

### 原版 Stack-chan：MOD 与固件兼容

MOD 是运行在宿主固件上的用户程序，采用 JS／TS 与 manifest 组织；现有说明提供构建、加载与示例入口。其 MOD Gallery 还考虑设备与运行时兼容。这个模式适合“固件稳定、行为应用可换”，但依赖 Moddable／XS，不能直接当作小智的现成插件 API。来源：[MOD 开发文档](https://github.com/stack-chan/stack-chan/blob/develop/firmware/mods/README.md)。

### VPet：内容 MOD 与代码插件分开

MOD 可增加宠物动画、物品、工作、对话、主题；更复杂功能通过代码插件实现。核心已有 `GameSave`、`IGraph`、`PetLoader` 等职责分离。它证明帧动画宠物也能形成丰富内容生态，不必先用 Live2D 才能做养成。WPF 插件不能直接搬到 MCU，默认动画也不随代码 Apache 许可自动放开。来源：[架构与 MOD 说明](https://github.com/LorisYounger/VPet/blob/main/README_en.md)。

### OpenPets：宿主提供能力的桌面插件

官方文档描述 SDK v3：插件声明权限，通过宿主提供的事件、定时、存储和 UI 能力构建交互；自带 Virtual Pet 等插件，提供测试 harness 来模拟时间和事件。适合借鉴“小游戏逻辑使用窄接口，UI 和系统资源归宿主管理”。本轮是文档核对，未审计沙箱实现，不能承诺第三方插件绝对安全。来源：[插件平台与测试说明](https://github.com/OpenPetsHQ/openpets)。

### Reachy Mini：Linux 应用进程与设备 daemon

应用使用 Python 包与 entry point 登记；daemon 负责启动应用进程，传入设备对象和停止事件，应用结束后释放会话。适合把小游戏逻辑与设备常驻服务分开。进程分离有利于生命周期管理，但共享 Python 环境并不等于安全沙箱。来源：[官方应用文档](https://huggingface.co/docs/reachy_mini/SDK/apps)、[应用基类](https://github.com/pollen-robotics/reachy_mini/blob/main/src/reachy_mini/apps/app.py)。

其社区有 [石头剪刀布示例](https://huggingface.co/spaces/trtd56/rock_paper_scissors/blob/main/README.md)，使用摄像头／手势判断与机器人反馈。本轮只核对该应用说明，未运行视觉模型。

### Cozmo Quick Tap：让宠物成为对手

官方示例监听方块敲击事件，以异步回合处理颜色与抢答，根据结果计分并播放机器人动画。玩法本身很小，实体反应却能产生“在和它玩”的感觉。来源：[quick_tap.py](https://github.com/anki/cozmo-python-sdk/blob/master/examples/apps/quick_tap.py)。这只是 SDK 示例开放，不代表整个 Cozmo 产品栈都开放。

### AIRI：宠物去玩现有游戏

仓库有独立 [Minecraft 服务目录](https://github.com/moeru-ai/airi/tree/main/services/minecraft)，与角色前端分别组织。它对应另一条路线：让角色成为已有游戏里的参与者。接口、游戏版本、推理成本、响应延迟比本地小游戏复杂，不应当成 ESP32 第一批功能。

## 3. 适合 PetAnything 的玩法清单

下表全部是**建议选题，尚未实现**。优先级按现有输入、三种动画后端、短回合与端侧成本判断。

| 顺序 | 玩法 | 宠物的参与方式 | 最小输入／画面 | 适合平台与前提 |
|---|---|---|---|---|
| P0 | 喂食接球／接零食 | 它接住、吃掉、失误后做动作 | 按键／触摸／鼠标，简单位置与碰撞 | ESP32、RK、桌面；先确认所选板触摸已启用 |
| P0 | 表情记忆／Simon 顺序 | 它示范表情，用户复述顺序 | 几个区域或方向按钮 | 三端；图片帧、Spine、Live2D 都可呈现 |
| P0 | 反应挑战／红灯别拍 | 它出题、抢答、庆祝或耍赖 | 一个按钮／触摸，计时 | ESP32 尤其合适；借鉴 Quick Tap 的回合反馈 |
| P1 | 翻牌记忆 | 它提示或一起找配对 | 网格与选中框 | RK／桌面、合适尺寸的 ESP32 屏幕 |
| P1 | 摇晃平衡／滚珠迷宫 | 保持它站稳或护送回家 | IMU 或方向键替代 | 有 IMU 的板；没有 IMU 不虚构摇晃能力 |
| P1 | 小跳跃／障碍躲避 | 宠物作为主角 | 一键跳跃、速度、碰撞 | 三端；适合研究 TamaBouchi 的场景结构 |
| P1 | 猜拳／猜数字／井字棋 | 宠物是有反应的对手 | 按钮或菜单，确定性规则 | 三端；摄像头识别是另一个后续版本 |
| P1 | 小花园／照料挑战 | 它陪你种植，记录小变化 | 定时、菜单、持久存档 | RTC／时间来源和存储可靠后加入 |
| P1 | 专注任务与短休息挑战 | 完成专注后一起玩一局 | 定时器与状态显示 | 桌面优先；不需要读取用户键入内容 |
| P2 | 摄像头寻物／手势猜拳 | 它找目标、回应手势 | 摄像头、识别模型、推理预算 | Linux／桌面优先；现有 OpenMV 找圆不是手势识别 |
| P2 | 两只宠物合作／串门小游戏 | 双端合作与互相回应 | 配对、消息、断线恢复、状态归属 | 先定义协议与离线行为，不能假设 ESP-NOW 跨所有端通用 |
| P2 | Minecraft 等游戏陪玩 | 它在外部游戏里行动 | 独立游戏服务／工具接口 | 桌面／服务器；ESP32 可作表现终端 |

**建议第一批研究“接零食、表情记忆、反应挑战”**：输入少，规则可以脱离硬件测试，三种表现后端都能受益，也能自然连接触摸和情绪动作。不是本轮要求开始编写这三个游戏。

## 4. 如何接入现有三种表现后端

建议把游戏规则、平台输入、渲染／宠物反馈分开。游戏报告“用户选了什么、这一局结束了、结果是什么”；适配层再调用当前后端已经支持的动作。图片帧序列使用已有动作索引和时序，Spine 使用已有动画轨道，Live2D 使用模型实际具备的参数或动作。缺少对应动作时明确降级为现有反馈，不生成并不存在的素材。

| 层 | 建议职责 | 现有基础／待补部分 |
|---|---|---|
| 游戏规则 | 计时、随机种子、回合、胜负、得分 | 通用框架待设计；不写入三个 renderer 内部 |
| 输入映射 | 按键／触摸／鼠标／IMU 到语义动作 | 复用实际已启用输入；不同板型分别核对 |
| 表现 | 画面、提示音、宠物动作 | 复用 `core/picture`／`spine`／`live2d`；尚无统一后端接口 |
| 宿主管理 | 开始、暂停、退出、回到宠物 | 需结合既有应用状态机，不让两个循环同时控制屏幕 |
| 结果与存档 | 一局只结算一次、版本与迁移 | 统一宠物存档尚未实现，不能承诺跨端同步 |

ESP32 第一阶段更适合少量静态编译场景，先验证 RAM、栈、CPU、Flash 与音频并发；不要为追求“插件化”立即引入整套脚本 VM。现有 V1 固件记录只剩约 1% 应用分区空间，这一事实要求先测容量，不能直接承诺再塞多个游戏。[本机验证记录](../../validation.md)

Linux／桌面可研究独立进程或受控插件宿主；但“单独进程”“有 manifest”“MCP 可调用”都不自动构成安全隔离。具体文件、网络、输入和音频权限需要宿主实际执行约束。

## 5. 加入一个游戏时应提交什么

这是后续游戏贡献的建议验收清单，不是已存在的 SDK：

1. 游戏规则、输入映射、退出路径、支持平台、资源尺寸和依赖。
2. 一局从进入到结算的可复现演示；无模型或替代素材条件下的规则测试。
3. 计时与随机测试可固定；暂停后不会偷偷累计奖励，重复结束事件不会重复结算。
4. 退出后释放 UI、回调、定时器、音频与输入占用；重新进入没有旧状态残留。
5. 语音唤醒、休眠、低电量、OTA 与游戏冲突时有明确优先级，尊重已有应用的中断流程。
6. 图片／音频／字体的作者、来源和授权；游戏代码许可单独记录。
7. 验证说明区分规则主机测试、固件编译、桌面运行与实板运行。不得用旧照片替代新版本验收。
