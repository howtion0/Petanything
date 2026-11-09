# TinyRT 源码拆解、上游追踪与 PetAnything 接入方案

核对日期：2026-10-28。**两个作者官方仓库已完整克隆；本机组件测试通过；尚未接入 PetAnything 固件、编译 ESP32 目标或进行新实板测试。** 本文是源码研究与接入设计，不是已完成安装器的使用说明。

结论：TinyRT 实际使用 **WAMR 2.4.5** 执行 Wasm，ESP32-S3 AOT 工具链使用 **Espressif LLVM**。它在这些上游之上增加游戏 ABI、包校验、安装事务、资源预算和 SDK。没有找到足以认定它抄袭某个完整项目的证据。“使用谁的底层”可以确认，“全部代码源自谁”不能凭名称、相似界面或 GitHub 非 fork 标记断言。

更上游的参考组合是 **WAMR + 乐鑫 ESP-WASMachine + ESP-WDF**。WAMR 是执行引擎；乐鑫两个项目分别提供设备环境与应用开发环境。TinyRT 更贴近有界小游戏的产品层。不要把三者当成互斥的完整宠物方案。

## 1. 克隆位置和证据边界

本地研究目录：`/Users/howtion/Petanything/.local/research/tinyrt-upstream-2026-10-28/`。

| 仓库 | 固定提交 | 本地子目录 | 状态 |
|---|---|---|---|
| [No-Chicken/tinyrt](https://github.com/No-Chicken/tinyrt/tree/350787e0f2367352f9bd974e1875860afe48a6a2) | `350787e0f2367352f9bd974e1875860afe48a6a2` | `tinyrt/` | 完整历史，25 个 HEAD 可达提交，工作树干净 |
| [No-Chicken/tinyrt-sdk](https://github.com/No-Chicken/tinyrt-sdk/tree/e8467e53f4961e9f18f0142d67043cb2be335aed) | `e8467e53f4961e9f18f0142d67043cb2be335aed` | `tinyrt-sdk/` | 完整历史，44 个 HEAD 可达提交，工作树干净 |

二者 `git fsck --connectivity-only` 均通过；SDK 的 `contracts/source.json` 指向本次 core 提交。构建输出位于研究目录的 `validation/`，没有写入上游源码树。锁定来源、根提交、参考文件 SHA256 记录在同目录 `research-provenance.json`；本次测试摘要见本文旁的 [validation.json](validation.json)。`.local` 不进入公开发布包。

没有下载或构建完整 WAMR/LLVM 依赖链。克隆完整 Git 历史不等于已安装所有工具链。其他官方项目本轮采用远程源码查阅与选定文件抓取，不冒称全部已克隆。

## 2. 它复用了谁，证据是什么

```mermaid
flowchart TD
    S[社区游戏源码] --> SDK[TinyRT SDK：构建、打包、安装客户端]
    SDK --> P[签名 trpkg 应用包]
    P --> T[TinyRT：包验证、存储事务、游戏 ABI、资源限制]
    T --> W[WAMR：Wasm 解释器 / AOT 执行]
    L[Espressif LLVM + wamrc + TinyRT 补丁] --> A[ESP32-S3 AOT 编译产物]
    A --> P
    W --> B[产品适配：Flash、输入、显示、音频、ESP-IDF]
```

### 已确认的依赖关系

- [dependencies.lock.json](https://github.com/No-Chicken/tinyrt/blob/350787e0f2367352f9bd974e1875860afe48a6a2/dependencies.lock.json) 固定 WAMR `2.4.5` / `25bd7eb63e828e4bd242cc9b38d260b4b31c6605`。
- [runtime/wasm/tinyrt_runtime.c](https://github.com/No-Chicken/tinyrt/blob/350787e0f2367352f9bd974e1875860afe48a6a2/runtime/wasm/tinyrt_runtime.c) 真正调用 `wasm_runtime_load`、`wasm_runtime_instantiate`、`wasm_runtime_call_wasm` 和指令预算接口。Wasm 虚拟机不是 TinyRT 从零实现的。
- [tools/toolchain/source-lock.json](https://github.com/No-Chicken/tinyrt/blob/350787e0f2367352f9bd974e1875860afe48a6a2/tools/toolchain/source-lock.json) 固定 Espressif LLVM `xtensa_release_18.1.2` / `344b928e67bfc1d07cb150609c55548e86a9bf19`。S3 AOT 不是普通桌面 LLVM 产物，也不能当作跨芯片通用二进制。
- TinyRT 的 `patches/wamr/` 和 `tools/toolchain/loop-poll.patch` 涉及取消执行、AOT 写入/映射预算、ESP-IDF 栈及循环轮询；`scripts/patch_wamr.py` 校验锁定源树和补丁结果。因此不能任意升级 WAMR 再声称 AOT 兼容。
- TinyRT 的 WAMR 配置关闭 JIT、WASI 等通用能力，保留受限宿主调用、指令计量和跟踪分配。这是具体的产品策略，不能简单归纳成“换个名字”。

WAMR 现官方仓库为 [wasm-micro-runtime/wasm-micro-runtime](https://github.com/wasm-micro-runtime/wasm-micro-runtime)，旧 Bytecode Alliance 地址会重定向。官方维护者名单涵盖 Intel 等多家企业，不能将当前项目称为英特尔独占项目。

### 历史能证明和不能证明的事

TinyRT 根提交 `67c833c914b04a9dd291fca29059e18928d6fb1d` 一次导入主要核心；SDK 根提交 `792e6541da721e2363373a6a95e1b40405b7e9b6` 已带契约与示例。这只能追踪公开仓库的起点，不能还原导入前的全部开发历史。

未发现证据证明 TinyRT 整体复制了 ESP-WASMachine 或 WAMR app-framework。后两者可以作为更早、官方的同类机制参考，不能画成已证实的直接代码继承关系。TinyRT 示例素材另有来源声明，素材来源不等于执行引擎来源。

## 3. 两个仓库应该怎样拆着读

以下路径均相对对应上游克隆。按表中顺序读，比从演示画面往回猜更快。

| 层 | 源码入口 | 已有能力 | PetAnything 复用边界 |
|---|---|---|---|
| 作者契约 | core `contracts/guest-v1.h`、`abi-v1.json` | init/event/render/stop、受限 imports、预算 | 保留版本；不能直接冒充我们的 portable-c-v1 |
| 包格式与校验 | core `runtime/package/package.c` | TRPKG001、段表、摘要、P-256 签名、AOT 兼容检查 | 可评估独立复用；需实际密码后端与受信密钥配置 |
| 持久存储 | core `runtime/store/`、`runtime/include/tinyrt_store.h` | 两份目录、提交、断电恢复、旧包保留、损坏包隔离 | 通过 NOR read/program/erase/sync 适配独立分区 |
| 生命周期 | core `runtime/manager/tinyrt_manager.c` | 安装、查询、卸载、启动、事件、退出、存档回调 | 单一 owner 串行调用；不能在网络回调中直接并发执行 |
| 执行器 | core `runtime/wasm/tinyrt_runtime.c` | WAMR 装载、实例、回调预算、资源回收 | 和板级显示分开；锁定依赖/补丁 |
| 图形 | core `runtime/gfx/`、`tinyrt_runtime.h` | 有界命令/资源、RGB565 等绘图能力 | 转成现有合成路径；不是让游戏接管 LVGL |
| ESP-IDF 端口 | core `ports/esp-bsp/` | AOT 执行内存、执行保护及对应测试 | 不包含完整 Board、产品菜单、BLE 安装服务 |
| 管理报文 | core `protocol/tinyrt_transport.*` | 请求/响应分片与重组 | 不是完整 BLE GATT 或 Flash 接收器 |
| SDK 命令 | SDK `tools/tinyrt.py`、`templates/game/` | new/build/run/pack/validate/release | 可参考一条命令作者流程；466×466 模板需明确适配 |
| 包与发布 | SDK `tools/package.py`、`release_bundle.py` | 应用包、发行资料包、封面/截图/元数据检查 | 外层 ZIP 不等于设备执行包 |
| 安装客户端 | SDK `protocol/client.py`、`tools/ble_install.py` | 协商、空间检查、安装、重连查询、启动/卸载 | 借鉴事务语义；当前 PetAnything 没有对应板端服务 |
| 主机预览 | SDK `tools/preview.py`、core `cmake/HostWamr.cmake` | Windows runner 路线 | 不能声称当前 Mac 已可运行整套预览 |

上游 README 明确把 EEBadge 的 Board、BLE、UI、NVS 适配留在产品仓库。因此这两个仓库有可复用核心和客户端，**没有构成可以直接给 BOX3 烧录的完整成品**。

## 4. ESP32 安装小游戏的真实链路

这里的“安装”是在已含执行宿主的固件中新增数据分区内的程序包，不是每次重新烧整个 ESP32 固件。第一次引入宿主仍需要新固件；后续符合宿主 ABI/能力的游戏才可独立安装。

```text
作者：游戏源码 → Wasm（可选目标 AOT）→ 签名 .trpkg
电脑：HELLO → QUERY 精确身份 → STORAGE → PREPARE
传输：START(target=2) → 数据块 + CRC32 → FINISH
设备：验签/兼容检查 → 提交目录 → 重新 QUERY 确认
使用：LAUNCH → 有界回调与绘制 → STOP / UNINSTALL
```

[SDK client.py](https://github.com/No-Chicken/tinyrt-sdk/blob/e8467e53f4961e9f18f0142d67043cb2be335aed/protocol/client.py) 中的关键细节：

1. 包身份包含 `app_id + uint32 version + SHA256`。先 QUERY 完整身份；已安装同一份数据就无需重传。不能只比较名字。
2. HELLO 核对 ABI、大小与能力；设备声明 CAP_STORAGE 时，安装前读可用空间及**最大连续空闲区**。总空闲足够但碎片化仍可能无法安装；不声明该能力时客户端跳过此预检，设备仍必须检查实际容量。
3. PREPARE 允许设备请求物理确认，客户端轮询确认状态；不能把这一协议机制误解为当前研究需要用户另行授权。
4. 数据通道 START 的 `target=2` 是应用包目标。管理分片头与数据分片是两套机制，不是把游戏混进原固件 OTA。
5. 数据按 32768 字节块校验，块内再按 BLE 写入长度分片；CRC32 负责传输差错，不能替代签名。块完成后核对写入水位。
6. FINISH 后再次 QUERY 精确身份；一次 ACK 不足以证明包已持久提交。连接中断时重连查询，避免最后 ACK 丢失造成重复安装。
7. 最多两次完整传输尝试，之后只查询结果；不是任意偏移的断点续传。未提交的包可能从头重传。

### 为什么旧游戏不会在写新包时直接被覆盖

`tinyrt_store` 在新连续区写包，校验后切换目录。目录有两份扇区、generation、CRC 与提交标记。恢复选择有效目录；单个包损坏按包隔离，不把整个库存倒退。升级因此需要同时容纳旧包和新包，不能用“最大单包大小”估算可升级容量。

这些机制依赖真实 NOR 端口正确实现擦除、写入边界和同步。本机假 Flash 测试通过，不等于真实掉电、Flash 加密、磨损和异常供电已验证。

### 包、存档、固件和宠物模型分开

- `.trpkg`：可执行游戏程序及相关资源；自身校验与兼容约束。
- 外层发行 ZIP：说明、截图、许可、元数据和应用包；不整体送到运行时执行。
- TinyRT 存档：每应用 16 个 i32；不是我们规格中的 4096 字节 JSON checkpoint。
- 现有 PETPAK1 模型/背景：继续原加载路径；不能上传到游戏区或冒称为游戏包。
- 固件 OTA：更新宿主和板端能力；游戏安装不授予游戏修改宿主固件的权限。

## 5. 更成熟的上游怎么选

| 官方项目 | 这次确认的能力 | 对 PetAnything 的价值 | 限制 |
|---|---|---|---|
| [WAMR](https://github.com/wasm-micro-runtime/wasm-micro-runtime) | 多平台 Wasm/AOT 引擎，含 ESP-IDF/Xtensa 与桌面端支持 | 长期执行底座的第一候选，避免自行写 VM | VM 本身不是宠物游戏商店，不自动提供我们的事务/输入/渲染接口 |
| [ESP-WASMachine](https://github.com/espressif/esp-wasmachine) | WAMR 设备环境、native bindings、VFS、shell、应用管理与 TCP 接入 | 官方 ESP32 适配参考，复用组件思路 | 官方仍标 Preview；示例板不等于正点原子 BOX3 |
| [ESP-WDF](https://github.com/espressif/esp-wdf) | 应用构建、Wasm/AOT 产物、LVGL 等绑定、远程 host_tool | 与 ESP-WASMachine 配套，值得对照 TinyRT SDK | 同为 Preview；官方接口集合不是跨 PC/ESP32 的宠物语义接口 |
| [WAMR app-framework](https://github.com/wasm-micro-runtime/wamr-app-framework) | app-manager、远程安装/卸载、IoT 应用示例 | 追溯应用管理机制的正式上游 | API 快照最后 push 为 2024-05-13，活跃度不能套用 WAMR core |
| [乐鑫 elf_loader 2.0.0](https://components.espressif.com/components/espressif/elf_loader/versions/2.0.0/readme) | 动态装载目标原生 ELF、调用入口 | 可信高性能扩展的备选 | 原生目标/ABI 耦合，不提供 Wasm 式内存隔离，不宜作为任意社区游戏默认路线 |

2026-10-28 GitHub API 快照：WAMR core 近期仍更新；ESP-WASMachine 和 ESP-WDF 最后 push 为 2026-03-19，未归档。活跃仓库、官方品牌、完整产品三者不能划等号。没有基于 Star 数替代代码检查。

### 乐鑫到底怎样安装应用

固定查阅 ESP-WASMachine `a07f7c29205a8d668b84163baa4d8ebda2d768b0` 与 ESP-WDF `7925a6c4e5c0a308c8e7c6dafd5b67b4550b7819`：

- [wm_wamr_app_mgr.c](https://github.com/espressif/esp-wasmachine/blob/a07f7c29205a8d668b84163baa4d8ebda2d768b0/components/wasmachine_core/src/wm_wamr_app_mgr.c) 把 TCP 收到的数据送给 `aee_host_msg_callback`，通过 `app_manager_startup` 启动 WAMR 应用管理器。这是明确的调用关系。
- [组件清单](https://github.com/espressif/esp-wasmachine/blob/a07f7c29205a8d668b84163baa4d8ebda2d768b0/components/wasmachine_core/idf_component.yml) 依赖 `wasm-micro-runtime ==2.*`、IDF >=5.1 及本项目的 VFS/native/shell 组件。不是复制一个 `.c` 就能独立运行。
- [ESP-WDF README](https://github.com/espressif/esp-wdf/blob/7925a6c4e5c0a308c8e7c6dafd5b67b4550b7819/README.md) 提供构建 `.wasm`/`.aot` 的流程，以及 `host_tool.py -i/-u/-q` 远程安装、卸载、查询入口。
- 上述 TCP 适配文件本身没有 TinyRT 式 TRPKG001 验签和双目录事务。不能据此断言整个官方栈没有其他保护，也不能认为这套示例已提供社区产品所需的完整安装保障。
- 直接暴露大量 ESP-IDF/LVGL API 会使游戏绑在硬件宿主上。PetAnything 可参考绑定实现，但公共游戏接口仍应限制为输入、绘图、音效、存档、宠物反馈。

## 6. 接进 PetAnything 的具体安排

### 6.1 采用决定修正

保留 [Game SDK v0.1](../../design/game-sdk-v0.1/README.md) 的同源 C 静态游戏基线。热安装路线由“优先 TinyRT”调整为：**WAMR 是执行引擎首选候选；乐鑫项目核对平台适配；TinyRT 作为独立产品层候选，评估包、存储、管理器与工具的可复用性。** 不同时装入两套完整应用管理框架。

若采用 TinyRT，使用它的锁定 WAMR 版本与补丁，通过 adapter 接宿主；若选择官方 WAMR/乐鑫路线，也不能声称 `.trpkg` 自动兼容。两条路线共用 PetAnything 的产品接口目标，不混用二进制 ABI、签名格式和 AOT 缓存。

### 6.2 现有代码复用映射

| 当前 PetAnything 入口 | 可以复用什么 | 仍需实现/验证什么 |
|---|---|---|
| `apps/live2d-agent-tools/` | 电脑工具工作区、已有设备管理组织 | 游戏列表、能力查询、包安装进度；不能假设原协议支持 TinyRT |
| `ports/esp-bsp/pet_assets/pet_resources.cc` | 现有 HTTP 服务的组织和认证思路、更新交接模式 | 独立游戏端点及串行事务；当前仅 `/pet/status`、`/pet/model`、`/pet/background` |
| `link/xiaozhi/display/pet_live2d_display.cc` | 单一渲染 owner、显示缓冲、LVGL 同步 | 游戏命令转绘制；工作线程提交有界帧，不能直接跨线程动 LVGL |
| BOX3 board/input | 现有触摸、按键和 SC7A20H 加速度 | 保序按下/释放事件、坐标转换、输入占用/归还；不把加速度称为陀螺仪 |
| `core/picture/`、`core/spine/` | 图片透明合成/布局、Spine 合成入口 | 按实际能力支持宠物反馈；避免游戏与日常长按拖拽抢输入 |
| 小智 audio/application | 已有音频设备、对话优先级和生命周期 | 游戏音效仲裁、对话时暂停/降载；不创建第二套 I²S |

TinyRT 头文件要求运行时 owner 为 ESP32 pthread，因为 WAMR 端口使用 `pthread_self()`。建议一个游戏 owner 线程串行管理安装/运行；网络入队，游戏产出经过校验且所有权清楚的帧交给已有显示 owner。游戏退出、安装、模型更新、休眠之间需要明确互斥与资源释放顺序。这是待实现的适配设计。

首个热安装实验建议沿现有 Wi-Fi 控制路径增加独立入口，降低额外 BLE 栈的集成变量；仍保留 TinyRT 的包验证和存储事务。若以后直接复用 SDK BLE 安装器，必须补齐板端管理 GATT 与数据通道，并处理小智配网/既有蓝牙配置冲突。HTTP 实验并不等于已兼容 TinyRT BLE 协议。

### 6.3 BOX3 Flash 预算：只适合先证明小包安装

依据当前 [box3-pets-16m.csv](../../../projects/esp32/xiaozhi-live2d/partitions/box3-pets-16m.csv)，最后背景槽结束于 `0xf80000`，16MiB 上限为 `0x1000000`，表面剩余 **512KiB**。TinyRT 默认 store `0x4e0000` = **4.875MiB**，不能直接放下。

延续已有方案中拟议的 128KiB 游戏存档区，可形成以下**未实施候选**：

| 区域 | 起点 | 大小 | 用途 |
|---|---|---|---|
| game_save | `0xf80000` | `0x20000` = 128KiB | 隔离游戏存档，不混入 Wi-Fi NVS |
| 游戏包区 | `0xfa0000` | `0x60000` = 384KiB | 缩小配置后的 TinyRT store 或另行验证的存储适配 |

TinyRT 两份目录占 8KiB，剩余数据 376KiB；仅一个应用且无其他占用时，旧包和等大新包同时存在的粗略上限为 **每包 188KiB**（还要满足扇区对齐及连续空间）。这不是任意游戏的保证容量。大封面、音效与 AOT 会迅速消耗空间。

因此首个实验选小型、无大贴图的现有可授权测试 guest，先验证 Wasm 安装/升级/卸载，再谈 AOT。不能为了演示安装侵占双固件、双模型、背景区。缩小 store 配置尚未构建测试；Flash 实际容量和尾部是否存在其他数据必须在实施时核实。大容量游戏库以后需要独立容量方案，不能由这份分区草案冒充已解决。

### 6.4 不能用 adapter 掩盖的差异

| 项目 | TinyRT 当前契约 | PetAnything 规格 | 处理 |
|---|---|---|---|
| 游戏标识 | 最多 31 字节有效 ID，固定 32 字节字段 | 更长社区 ID | 显式后端 ID 映射及冲突检查，不能截断 |
| 版本 | uint32 | 语义版本 | 发布时明确数字 build 对应，不猜转换 |
| 存档 | 16×i32 | 4096 字节 JSON checkpoint | 独立 profile；未扩展前不宣称迁移存档 |
| 画布 | 示例模板强制 466×466 | BOX3 首批逻辑模板 224×184 | 改适配/模板并重编游戏，不能只缩显示图 |
| 宠物调用 | 未含本项目语义 imports | pet_react、可选 draw_pet | 先独立全屏游戏；扩展另版本化 |
| 桌面预览 | 上游 Windows runner/BCrypt | 用户当前 macOS | WAMR 可跨平台不代表 TinyRT runner 已跨平台 |
| AOT | 编译器、目标、compat_id 严格匹配 | PC、S3、S31 等不同目标 | 每目标单独产物；有 Wasm 才能考虑合法回退 |

TinyRT 跟踪的 runtime heap 上限 2MiB，可选图形池另有 1152KiB；宿主显示缓冲、音频、模型等还要单独核算。游戏线性内存页数是另一层约束，不能把已由 runtime allocator 统计的分配再重复相加。需要实测总峰值与内部 RAM/PSRAM 分配；只看 manifest 页数或“板上有 PSRAM”不能判断可运行。

## 7. 社区作者最终应看到什么

这是产品目标，不是现有可执行命令：作者准备独立游戏目录、声明目标/能力/预算、通过桌面预览和包校验，发布带来源与版本的包；用户在电脑端选择设备，先查看兼容性/剩余空间，再安装、启动、更新或卸载。游戏不改 Board、不改小智主循环、不知道原始 Flash 地址。

对外 SDK 以 PetAnything 名义定义稳定、少量的语义接口；运行时 profile 明示“内置原生 / Wasm 热安装 / 电脑 Web”。不要求普通作者理解 WAMR 补丁或分区表。社区页面展示真实测试板型、固件最低版本、内存需求和资产来源，而不是只显示一个“支持 ESP32”的标签。

下一阶段验收顺序：主机真实 WAMR 加载和限制 → 小包存储异常注入 → 隔离的 BOX3 交叉构建 → 获得明确板端任务授权后实测安装/断连/重启/升级 → 与小智对话、三类宠物、休眠共存。当前不跳过中间层直接宣布“支持安装小游戏”。

## 8. 许可和发布边界

WAMR 锁文件声明 Apache-2.0 WITH LLVM-exception，乐鑫查阅的 wasmachine_core 有 Apache-2.0 LICENSE。**这些不能自动覆盖 TinyRT 自有代码。** TinyRT README 明确未赋予整树新许可；SDK 的 [Flappy LICENSES.md](https://github.com/No-Chicken/tinyrt-sdk/blob/e8467e53f4961e9f18f0142d67043cb2be335aed/examples/flappy/LICENSES.md) 也指出 guest/转换代码没有单独登记分发许可，素材含原 Flappy Bird 来源与未确认权利项。

本轮保留原文并本地研究，不将其代码或演示素材复制进公开 core、游戏模板或发行包。实际复用时逐项记录源码许可、依赖许可、素材许可与修改。公开可克隆不能替代明确分发授权；也不能把 WAMR 的许可写成整个 PetAnything 的许可。

## 9. 本轮验证结果与可复查入口

| 检查 | 结果 | 实际覆盖 |
|---|---|---|
| 两仓库完整克隆与连接性 | 通过，工作树干净 | 源码与可达 Git 对象 |
| core `tests/store` | CTest 1/1 通过 | 假 NOR 存储、恢复/安装边界；包校验有测试替身 |
| core `tests/manager` | CTest 1/1 通过 | 管理器与模拟 runtime/crypto；不是实际 Wasm 游戏运行 |
| core `tests/transport` | CTest 1/1 通过 | C 管理报文分片/重组 |
| SDK `tests/transport` | Python 50 项通过 | 模拟 BLE 对端、重连、查询等；未打开真实蓝牙 |
| SDK `test_package_sections.py` | Python 3 项通过 | 实际 Python 密码库参与包封装校验；不证明 AOT 语义有效 |
| 完整主机 runner、ESP32 交叉编译、板上测试 | 未执行 | 无此层验收结论 |

本机为 macOS ARM64，C 套件使用 Apple Clang。完整上游 host suite 仍有 Windows BCrypt 限制；本轮只构建可独立运行的三个子套件。

复查命令（在本地研究目录执行，不会烧录）：

```sh
cmake -S tinyrt/tests/store -B validation/store -DCMAKE_BUILD_TYPE=Debug
cmake --build validation/store -j 2
ctest --test-dir validation/store --output-on-failure
# manager、transport 同样分别替换源目录与构建目录。
```

SDK 测试在 `tinyrt-sdk/` 执行，使用带 cryptography/Pillow 的 Python 3.12：

```sh
python3 -B -m unittest discover -s tests/transport -v
python3 -B -m unittest discover -s tests/package -p test_package_sections.py -v
```

本轮没有变更根 `catalog/projects.json`、现有固件、分区表或导入摘要；研究对象还不是支持的构建入口。现有工程继续使用根 `petctl` 工作流。
