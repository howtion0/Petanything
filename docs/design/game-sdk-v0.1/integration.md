# 现有代码复用与实现拆分

本文件所有“新增”位置是规划，尚未创建运行时。保持原始来源目录只读；不改变 provenance 导入摘要；实现时在集成说明记录有意修改。

## 1. 复用地图

| 现有真实入口 | 原样保留 | 最小新增/调整 | 验证重点 |
|---|---|---|---|
| [AgentTransport](../../../apps/live2d-agent-tools/packages/interaction-core/src/agent-transport.ts) | scan/connect/disconnect/write 和状态模型 | 独立 GameSession 包封装能力协商/事件；新 transport 适配器，不给旧命令解析器塞 JSON | 旧 CLI、Web、MCP 命令仍可用 |
| [MockTransport](../../../apps/live2d-agent-tools/packages/transport-mock/src/index.ts) | 无设备发现/写入模拟 | 新游戏 mock 加接收事件、断线、超时；现有 mock 只有 writes 等基础能力 | 不能把已有 mock 描述成完整网络回环 |
| [Live2DAgentClient](../../../apps/live2d-agent-tools/packages/interaction-core/src/live2d-agent-client.ts) | ping/wave/speak/motion | 旧 Agent 适配器仅映射已支持动作，未提供的输入能力返回不支持 | BLE/MQTT PCM 协议不混同小智 |
| [PetLive2DDisplay::RenderLoop](../../../link/xiaozhi/display/pet_live2d_display.cc) | 唯一送帧路径、双 buffer、LVGL 锁、音频就绪后分配顺序 | 根据当前场景取得宠物或游戏命令快照；统一由此处/同一 owner 提交画面 | 禁止新线程直接改 lv_image 或释放模型 |
| [pet_resources](../../../ports/esp-bsp/pet_assets/pet_resources.cc) | 模型所有权、mmap 生命周期、资源槽和验证 | 增加受控场景入口；把日常触摸动作与画面合成拆开，游戏取得输入时不再触发日常手势 | 同类/异类模型、背景 OTA 回归 |
| [Picture 合成](../../../core/picture/pet_compositor.h)、[拖拽](../../../core/picture/pet_drag.h)、[动作表](../../../core/picture/pet_model.h) | Fit/Composite、73 帧与时序、日常跳跃后拖拽 | adapter 负责语义动作映射；游戏拥有输入时挂起日常 drag/tilt | 不修改旧动画行号含义；不把已有 tap 动作擅称 happy |
| [OpenSpine](../../../core/spine/include/openspine/openspine.h) | osp_play/update/render_over/bounds | 查询实际动作并建每个模型的语义映射，宿主管生命周期 | 模型缺动作时返回 unsupported |
| [Live2D runtime](../../../projects/esp32/xiaozhi-live2d/live2d_components/atri_runtime/include/atri_runtime.h) | 现有资源/渲染/嘴型 | 先适配固定场景；任意位置透明合成另立能力，不能直接承诺 | 双纹理鲸鱼娘、Klee 与嘴型隔离 |
| [BOX3 板输入](../../../link/xiaozhi/boards/alientek/atk-dnesp32s3-box3-live2d/atk_box3_live2d.cc) | I²C、CHSC5432、SC7A20H、硬件方向、音量/BOOT | PollInput 同时输出有序边沿与最新快照；输入路由器选择游戏或日常宠物 | 极短点击、同 tick 按下松开、取消与黑边 |
| [小智应用区](../../../link/xiaozhi/README.md) | 对话、音频、配网、电源、OTA | 显式游戏暂停/恢复钩子；沿 Application 调度跨任务请求 | 不初始化第二套音频或关闭省电掩盖问题 |
| [桌面入口](../../../projects/desktop/README.md) | 原 OpenLive2D/Spine 主机代码及验证 | 先无模型画布验证规则，再接匹配渲染后端；SDL 窗口适配单独完成 | 原 Linux/x86 方案不算 Windows/macOS 均已验证 |

当前 BOX3 表现层 `FrameIntervalMs()` 对非 Live2D 为 40ms，对 Live2D 为 100ms。不能把游戏逻辑塞进这段渲染循环后声称拥有稳定 50Hz 输入/物理。

## 2. 计划新增的模块边界

```text
core/game/                      可移植生命周期、输入规范、预算、场景命令
sdk/game/include/               经过样例验证后发布的 C 源接口
games/examples/                真正可运行的两个标准游戏（现在没有）
ports/esp-bsp/game/             FreeRTOS 任务/队列、存储、与已有宠物 owner 衔接
ports/desktop/game/             原生进程、预览窗口/无窗口画布
apps/live2d-agent-tools/packages/game-session/   会话与设备能力
apps/live2d-agent-tools/packages/game-web/       Web 生命周期与受限消息桥
catalog/games.json              游戏构建选择和社区条目入口
```

这是未来实现位置，不是为凑架构现在创建空文件夹。现有 build/test 入口仍以 catalog/projects.json 为准。

TinyRT 若通过评估，单独放在 runtime adapter 区，并用锁定依赖链接到 `.local/dependencies` 或符合许可的依赖获取流程。不要把依赖的 store、BLE、NVS 或 EEBadge BSP 整体复制进小智。

## 3. 任务与缓冲所有权

1. **板输入任务**只采集、变换坐标并写有界输入队列；不得直接执行游戏或操作 LVGL。
2. **GameHost 任务/PC 子进程**串行运行游戏回调，生成有界绘图命令和效果请求；不持有模型对象。
3. **现有渲染 owner**消费最后一个完整、验证通过的命令帧，执行宠物合成并送帧。绘图帧双缓冲，引用资产在该帧消费完之前保持有效；只能跳过未开始消费的旧帧。
4. **存储/网络服务**处理持久化和 IO，结果回到宿主事件队列；不在 update/render 里做 Flash 写入、HTTP 或 BLE 等待。
5. **Application/系统协调器**管理前台游戏、对话、OTA、退出和省电。一次只授权一个游戏的输入/场景占用。

停止顺序：阻止新输入 → cancel → 健康实例请求 checkpoint → 有限等待存档完成或返回错误 → stop → 撤销排队效果 → 等待渲染 owner 确认不再引用游戏帧/资源 → 释放 arena/资产 → 恢复日常场景。

异步消息携带 game instance generation；旧实例的存档结果、音效和帧不得作用到下一游戏。错误退出跳过 checkpoint，不能用坏状态覆盖旧档。调用 game stop 也必须受宿主状态控制，不无限递归重试。

## 4. 内存和存储准入

BOX3 现有 16MB Flash 分区有双固件槽、双模型槽和背景槽，见[分区表](../../../projects/esp32/xiaozhi-live2d/partitions/box3-pets-16m.csv)。不能照搬 TinyRT 默认约 4.9MB store，不能未经设计挤占原 OTA 槽。

后续完整克隆研究见 [TinyRT/官方上游拆解](../../research/2026-10-28-tinyrt-upstream/README.md)。保留下述 128KiB game_save 后，理论剩余 384KiB 游戏包区，扣除 TinyRT 两目录后数据区 376KiB；原子升级需同时放下旧/新包。此为小包验证候选，不是已创建分区或已通过缩小配置测试。执行底座优先评估 WAMR，TinyRT 包/管理层与乐鑫平台组件分别核对，避免绑定到一套未经产品验证的完整框架。

原生基线首批模板申请游戏 state+scratch 64KiB；这是模板预算，不是所有游戏固定值。游戏资产、绘图命令、持久化工作区和宿主渲染 buffer 分别计账；不得只算游戏 state 就声称有空间。

**BOX3 游戏存档选择独立 NVS 分区，不复用 Wi-Fi 所在的默认 NVS。** 当前分区表最后一个背景槽结束于 0xf80000；拟议的新游戏构建表在该地址预留 0x20000（128KiB）作为 game_save，其他已有槽偏移不变，仍须验证目标 Flash 实际为16MiB及末尾没有其他产品数据。此分区尚未创建/烧录，不能拿现有设备直接写该区域。

存档 adapter 用 ESP-IDF 的独立 NVS 分区 API，双记录加 revision/摘要，启动选最新完整记录；先限制最多 4 个存档命名空间、每个 payload 4096 字节，并按真实条目开销/剩余空间准入。失败返回 IO/NO_MEMORY，不调用会触发 ESP_ERROR_CHECK 终止的旧 Settings 写入路径。assets 分区由小智 Assets 管理，不能因分区 subtype 写着 spiffs 就当作空闲游戏目录。后续 TinyRT store 是另一项分区设计，不挤占上述区域或原模型槽。

224×184 RGB565 单帧为 82,432 字节；现有输出路径还有更大的 448×368 帧及双缓冲。应优先复用已分配的后备画面而非再叠加几套全屏 buffer，具体能否复用由并发所有权决定。

启动前记录片内空闲/最大连续块、DMA 空闲/最大连续块、PSRAM 空闲/最大连续块、任务栈余量和模型占用。内存不足时拒绝游戏，或在用户选择的 fullscreen 模式下明确卸载宠物后运行；不得悄悄关闭语音省电或降低固件保护。

TinyRT 固定源码的 runtime tracked heap 上限 2MiB，可选图形池另有 1152KiB，宿主帧缓冲另计。这些是上限而非必然驻留量，也不保证 8MB PSRAM 同时装下大模型、语音和游戏。必须按实际 profile 测峰值、碎片和多次切换。

## 5. 社区作者的实际工作量

原生游戏目录只需 game.json、实现回调的源文件、资源及许可说明。生成器读取 manifest 的 symbol 生成注册表，编译器分别产出桌面和 ESP-IDF 目标；不要要求作者手改小智 Board 或 RenderLoop。

运行方式必须有不同按钮：电脑“本地运行/安装 Web 包”，设备 builtin“加入固件构建”，未来 TinyRT“安装应用包”。UI 不把“构建成功”显示为“设备安装成功”。

开发工具准备好后才发布真实命令和模板 ZIP。当前没有 `petctl game new/run/install`，本方案不虚构可执行命令。

## 6. 实施验收清单

| 阶段 | 必须提供的证据 | 未通过时怎么办 |
|---|---|---|
| 文档契约（本轮） | JSON Schema、示例结构、C/TS 声明静态检查、本地链接检查 | 修规格，不冒称游戏已运行 |
| 无模型主机 | 两个独立游戏共用宿主；输入边沿、固定步进、暂停、存档升级与错误路径 | 不接设备 |
| 电脑平台 | Windows/macOS/Linux 分别记录构建与运行，键鼠/模拟倾斜可测 | 缺失平台保留未验证标签 |
| ESP32 交叉构建 | 独立 BOX3 游戏目标；原三后端/无游戏入口回归 | 不替换现有入口 |
| 实板独立游戏 | 拔掉电脑可玩，触摸方向、短按、退出、低内存拒绝、连续切换 | 固件支持表不升级 |
| 小智共存 | 多轮游戏→对话→退出→继续游戏，含省电重开；无 DMA 分配失败/崩溃 | 游戏模式不得标为稳定可发布 |
| 跨端会话 | 实际设备输入、断线 cancel、重连不重放、身份/能力不匹配拒绝 | 暂停协同发布 |
| 热安装候选 | TinyRT 源码许可边界、锁定构建、恶意/坏包拒绝、安装中断和多次装卸、真机峰值 | adapter 保持关闭，原生基线仍可用 |

现有拖拽/语音历史日志不是本接口的新验收。普通 build/test 不烧录；后续实板工作再按用户明确范围执行。
