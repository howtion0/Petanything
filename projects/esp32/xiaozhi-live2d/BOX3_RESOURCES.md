# BOX3：三类宠物与独立背景资源

## 2026-11-05 AirPods 广播按钮版（广播正常，iPad 弹窗未通过）

用户选择无配套 App 的耳机弹窗模拟。三角色入口启用 `PET_AIRPODS_DEMO` 后，BOOT 双击改为一次 10 秒 AirPods 广播，替代角色轮换。使用 NimBLE；具体边界与来源见 [广播模块说明](../../../link/xiaozhi/boards/alientek/atk-dnesp32s3-box3-live2d/AIRPODS_DEMO.md)。构建、烧录、iPad 弹窗仍须按本轮证据分别记录，以下三角色轮换为历史行为。

第一版已构建并只写应用 `0x20000`，写入摘要校验通过，启动及六花渲染正常。应用为 3,430,192 字节，4 MiB 槽剩余 764,112 字节。原应用和启动区域 `[0,0x420000)` 已备份；分区表一致，原应用与 11-03 版本一致。最初整片备份因 USB 断连中断，不作为完整备份。NVS、模型和背景未写入。

实板日志确认多次双击启动、约 10 秒后 `advertising active=0`；用户反馈 BOX3 有提示，但 iPad mini A17 Pro / iPadOS 26.5 无弹窗。第一版使用 -12dBm，第二版 0dBm 近距离对照也已完成；用户两次均反馈无弹窗。BLE 初始化后片内空闲约 41KB；完整日志中最低 SRAM 指标为 16 字节（该历史最低指标不能直接归因于 BLE），语音共存尚未验证，不能宣称内存预算足够。证据、镜像和恢复材料在 `.local/validation/box3-airpods-2026-11-05/`。

## 2026-11-03 三角色配置：鲸鱼娘 / ATRI / 六花，双固件槽

用户最终选择三个角色，撤回六角色单固件槽方案。新增独立入口 `esp32-box3-trio`；构建、sdkconfig、分区表独立，旧 `esp32-box3-pets` 保留。此次六花是用户提供 ZIP 中的百合铃骨架换皮版，不是旧内置小 Rikka。

```sh
python3 tools/petctl.py build esp32-box3-trio
python3 tools/petctl.py test esp32-box3-trio
```

命令在仓库根执行，只构建/测试，不烧录。完整素材入口见 [BOX3 素材集合](../../../assets/collections/box3-pets/README.md)。

| 分区 | 偏移 | 容量 | 内容 |
|---|---|---|---|
| `ota_0` | `0x20000` | 4 MiB | 应用 |
| `ota_1` | `0x420000` | 4 MiB | 备用应用，保留固件 OTA 空间 |
| `assets` | `0x820000` | 1 MiB | 原小智资源 |
| `pet0` | `0x920000` | 3 MiB | DS 鲸鱼娘，profile 3，3,102,696 B |
| `pet1` | `0xc20000` | 1.25 MiB | ATRI，profile 2，1,279,456 B |
| `pet2` | `0xd60000` | 2.25 MiB | 六花 Spine，2,296,404 B |
| `bg0` / `bg1` | `0xfa0000` / `0xfd0000` | 各 192 KiB | 原背景双槽迁入 |

BOOT 双击按已安装角色轮换：鲸鱼娘 → ATRI → 六花 → 鲸鱼娘；从上次保存的角色继续。两种 Live2D 分别参与轮换。单击对话、长按配网、音量键逻辑保留。该配置关闭固件内置 Spine，三个角色全部从 Flash 包读取。帧序列代码和比格素材仍保留，但不占用本次三个模型槽。

资源 OTA 在此布局按类型和 profile 匹配已有槽，只更新非当前显示的模型；更新当前角色前先切到另一个角色。没有匹配的空闲槽时返回 409，容量不足返回 413，不覆盖其他已安装角色。旧两模型槽入口保持原更新策略。三个模型槽不是模型 A/B：传输中断可能破坏被更新的非活动模型，仍可使用其他角色并重新上传。背景继续使用原双槽机制。

仅保留双固件槽不等于完成了固件 OTA/回滚验收；以后 OTA 固件也必须匹配这份分区布局，不要推送旧分区预期的固件。

本轮 75 项 unittest、真实 Live2D smoke、真实 Spine 16/8 动作叠加渲染均通过；包含三槽无内置模型链接、两个 Live2D 轮换、持久化、定向上传、损坏模型跳过及无有效模型时的恢复上传。ASan/UBSan 主机检查不等于实物验收。

已重新读出完整 16 MiB Flash 备份，SHA256 `0098e9cf4b307e5b845f4073a19b519e833e38ed2cb4cca896be825bd3362f12`。本轮原始记录位于 `.local/validation/platform-ports-2026-11-03/board/`。下方 10 月记录为历史，不代表本轮三角色验收。

### 本轮写入与启动证据

- ESP-IDF 5.5.5 构建通过；应用 3,292,176 B，4 MiB 槽余 902,128 B。ELF SHA256：`f6b113faed7563485a976a812e9348053a06d6ffffdd2afa7e139844bd619317`。
- 写前整片 Flash 与新读取的备份摘要一致。仅写分区表 `0x8000`、应用 `0x20000`、模型/背景区域 `0x920000..0xffffff`；未使用会重置 OTA 选择的整套默认 flash 命令。
- 写后、启动前，整片 16 MiB 与预期镜像摘要校验通过；NVS、otadata、phy、bootloader、`ota_1`、小智 `assets` 字节保持原样。两份背景完整分区搬迁；原房间包摘要 `599c2036cb54dedeff6bb184faa300edcdb45237aa6bd993dcc796125083228e` 保留。
- 首次启动加载 ATRI（kind 1 / profile 2 / slot 1），持续输出 360 帧；约 71 秒时串口设备连接中断，不能据此断定固件崩溃或宣称长稳通过。期间找不到已保存热点，进入配网模式。
- 重新打开串口发生 `USB_UART_CHIP_RESET`，第二次启动加载 DS 鲸鱼娘（kind 1 / profile 3 / slot 0），持续输出渲染帧；连接 Wi-Fi、MQTT 并进入 idle。两个日志已观察区间未见 Guru、Backtrace 或任务看门狗异常。
- 电脑访问板端 HTTP 状态超时；电脑路由网关与板端热点网关不同，不能把板端联网升级为本轮资源 OTA 验收。保留双固件槽，也未实际执行固件 OTA / 回滚测试。
- 用户后续反馈六花“卡卡的糊糊的”：六花流畅度、清晰度验收未通过，尚未修复。该反馈不能据此认定切换失效，也不等于其他角色、完整循环、背景/触摸或真实语音会话已通过。

### 六花体验问题：待定位

源码确认当前 Spine 从 1024×512 纹理渲染到 224×184，再复制像素为 448×368，由显示层适配物理屏幕。低分辨率中间画布和重复缩放是画质排查点，不是已实测确认的唯一原因；未改动模型或固件。现有板端日志没有六花的耗时样本，不能使用 ATRI/鲸鱼娘数据替代。`render_avg` 包含资源处理、渲染、LVGL 锁与提交，不能当成纯 Spine 耗时或屏幕 FPS。下一步应取得六花待机/动作的分阶段耗时与同尺寸画面对比，再确定最小修正，并保持用户选定的双固件槽与纹理规格。

恢复材料为完整 `before-16m.bin`，迁移清单为 `migration.json`，写后预期为 `expected-16m.bin`。原始备份含私人配置，不能发布。恢复旧布局需要整片恢复或同步恢复旧表/旧资源/旧应用，不能只刷旧应用；本轮没有执行恢复演练。

## 当前固件：Klee / 花园百合铃 / 比格（2026-10-30）

用户确认初版三类切换正常后，指定把内置 Spine 小 Rikka 换成 **花园百合铃**。当前固件 ELF 为 `3bf0d90656cd1536bd0ec6b2d63ab6570103daa85d77569025e9b002e2b26121`，应用4,173,808字节，4 MiB槽剩20,496字节；分区未变。已仅重写应用，并在启动前通过整片16 MiB设备摘要校验，Klee、比格、房间背景及配网数据保留。新的实体画面确认以本节末尾追加的验收为准。

| 当前资源 | 来源 / 规格 | 存放 |
|---|---|---|
| Live2D Klee（可莉） | 原512×512纹理，profile1原动作 | `pet1` |
| Spine 花园百合铃 | 原1024×128纹理、82骨骼、41插槽、8动作 | 固件内置，`pet_source=2` |
| 比格帧序列 | 原192×208透明帧，profile74默认显示96×104 | `pet0` |
| 房间背景 | 原224×184 RGB565包 | `bg0` |

百合铃复用 `projects/esp32/spine/tools/spine21_to_json.py` 将本机原 `.skel` 离线转换为 JSON；固件仍加载有界 JSON 包，不接收任意 `.skel`。原1024×128 RGB565/A8数据逐字节保留，骨骼、权重、Bezier、FFD、绘制顺序、事件及8动作均保留。为满足容量，JSON浮点文本使用9位有效数字并逐值校验binary32位模式不变：JSON由573,288字节变为484,330字节，包882,580字节。没有修改原资产文件或降低纹理分辨率。

命令：`python3 tools/pet_asset_pack.py model yurine --output .local/packages/yurine.pet`。新增真实运行时回归 `tools/tests/test_yurine_runtime.py`：8动作、96帧与压缩前JSON逐像素一致，ASan/UBSan通过，释放后分配归零，主机分配器峰值3,790,391字节。根 `petctl test esp32-box3-pets` 已纳入该测试；本次各项合计74项unittest及真实Live2D smoke通过。

当前三个类型仍双击BOOT轮换，单击对话、长按配网和K1/K2音量保留。内置Spine更新需要更新固件；Live2D/比格和背景继续走资源OTA。仅剩约20KiB应用余量，后续不能假定还能继续嵌入模型或扩展代码。

原始证据在 `.local/validation/box3-yurine/`：独立BIN/ELF/MAP、模型包、主机测试、构建、写前/写后整片设备摘要核对、启动/按键日志及状态。第二次备份基于首次完整快照、已记录Klee写入和新读取128KiB元数据重建，并在写入前通过整片设备摘要匹配；没有把重建文件冒称重新读出了整片Flash。

### 百合铃版启动观察

已核对板端固件完整摘要和原背景摘要；启动日志持续输出渲染帧，观察期未见Guru/Backtrace/任务看门狗异常。新固件已收到一次实际双击切到Klee。百合铃实体画面与新版本完整三类循环尚待用户反馈，不把此前小Rikka版的实物确认沿用到新角色。记录：`.local/validation/box3-yurine/acceptance.json`。

## 2026-10-30 板端追加验收

已按用户明确授权烧录按钮版 `193cc8d98aa8792c06c57ba3bf990f3e0f46f3be499834a7fadc80df18356ecb`，仅写应用分区 `0x20000`。16 MiB 完整备份保存在 `.local/validation/box3-button-install/`；首次921600速率读取中断且未写入，460800重试成功。写后将整片 Flash 与“原备份＋新应用＋擦除扇区尾部”进行设备摘要比对，通过，NVS/分区/原模型/背景保留。

原双槽实际为比格＋六花修正版，缺少 Live2D。用户追加允许更换备用模型槽，并在上传前将鲸鱼娘选择改为 **Klee**。已将 Klee 上传到 `pet1`，保留 `pet0` 比格及房间背景；没有上传鲸鱼娘。随后受控重启正确加载 Klee，串口记录实际双击触发 `kind 1 → 2 → 3 → 1`，用户确认“三种都正常，背景也保留”。本轮未复测真实语音会话，不能升级历史音频结论。

验收原始证据：`.local/validation/box3-button-install/acceptance.json`、`klee-ota.json`、`reboot-and-button-test.log`。该阶段 Spine 是内置小 Rikka；用户随后指定换为花园百合铃，准备过程不改变 Klee、比格与背景槽。

## 2026-10-30：双击 BOOT 初始实现（烧录验收见上方）

用户追加“按按钮切换 Live2D / Spine / 帧序列”。新代码仅启用于 `esp32-box3-pets`：

| 操作 | 行为 |
|---|---|
| BOOT 单击 | 保留小智对话开关 |
| BOOT 双击 | Live2D → Spine → Picture → Live2D，按类型循环 |
| BOOT 长按 | 保留配网 |
| K1 / K2 | 保留音量减 / 加 |

已核对本地 `espressif__button/iot_button.c`：单击与双击在连击窗口结束时按次数互斥分派，双击不是先调用一次单击。手速、实体键去抖、显示与重复对话仍需新固件实板确认。

**三类同时驻留的具体方式：**原有 `pet0/pet1` 只能存两个包，资源固件也没有内置 Klee。复用已有较小的 **Rikka（512×512，821,548 字节）**，在本地构建时通过 `pet_asset_pack.py` 打包并嵌入应用，两个原 Flash 槽用于一份 Live2D 和一份比格。不移动分区、不新增文件系统。内置 Rikka 不是较大的 Rikka/Yurine 修正版；模型仍来自 `.local`，没有将第三方素材复制进公开源码。

使用前，在安装新固件后，依次通过既有 `pet_ota.py` 上传一份 Live2D（Klee 或 DS 鲸鱼娘）和比格。这两次上传让两个槽分别保留这两类资源；之后双击不需要网络或电脑。可生成包的命令见后面的“使用入口”。本轮没有上传、连接或改写设备上的资源。

- 缺少或损坏的类型跳过；成功后屏幕提示 `Pet: Live2D / Spine / Picture`。没有其他可用类型时提示 `No other usable pet`。只有实际加载并试渲染成功才保存选择。
- 背景保持原图；比格仍使用已有缩放、550ms 长按 + 2s 跳跃后拖拽和加速度适配。切换重建运行时，因此动作/拖拽位置重新开始。
- 按钮回调仅排队，由唯一渲染任务销毁/加载模型。上传从接收包头前到提交完成持有同一个操作预约；期间双击被拒绝并提示稍后重试。按钮已排队时上传返回 HTTP 409，不擦除 Flash。不会让按钮激活正在写入的槽。
- NVS 新键 `pet_source`：0/1 是 Flash 槽，2 是内置 Spine。缺键时兼容旧 `pet_slot`；内置模式仍保留最后 Flash 槽用于后续上传。状态 API 新增同名字段；此时 `pet_slot` 不是正在渲染的内置资源位置。
- 加载、试渲染或 NVS 提交失败会尝试恢复原来源，包括内置 Spine；恢复也失败时保留背景和上传恢复入口。没有扩展为断电安全安装系统。
- OTA 的两个 Flash 槽仍是“活动/备用”，不是三个类型各有双备份。**在内置 Spine 上更新 Live2D 或比格，会优先替换相同类型的槽**，保留另一类型。在 Flash 模型上上传仍写另一个槽，可能覆盖另一类型；需要保留三类时，先双击到内置 Spine。额外上传一份 Spine 也会占用 Flash 槽；要重新凑齐三类，可再次依次上传 Live2D、比格。
- 内置 Spine 的内容随固件更新；独立上传的 Spine 仍走既有资源 OTA。此实现适用于当前 BOX3 Demo，不将“内置一个角色”当成社区通用包管理架构。

实现：`ports/esp-bsp/pet_assets/pet_resources.cc`、`include/pet_selection.h`；按键位于 `link/xiaozhi/boards/alientek/atk-dnesp32s3-box3-live2d/atk_box3_live2d.cc`。新测试 `tools/tests/test_pet_switching.py` 编译实际资源服务，替换 SDK/渲染器做生命周期、失败恢复、持久化及上传互斥检查；不是板端或真实图形测试。下文 2026-10-28 的实板记录保留为历史，不能视作按钮版验收。

### 按钮版本轮验证结果

- `petctl test esp32-box3-pets`：72 项 unittest 加真实 Live2D ASan/UBSan smoke 通过；资源切换服务最终源码另跑 sanitizer 通过。SDK/渲染器替身测试仅验证控制逻辑。
- `petctl build esp32-box3-pets`：ESP-IDF 5.5.5 编译通过，应用 4,112,768 字节 / 4,194,304 字节，剩余 81,536 字节（约80 KiB）。首轮编译暴露一个缩进警告，已修正并重新构建通过。分区 CSV 未改。
- ELF SHA256：`193cc8d98aa8792c06c57ba3bf990f3e0f46f3be499834a7fadc80df18356ecb`。
- `doctor` 零缺失；`verify`：3011 个共享链接、7583 个导入源文件，零差异。源码及镜像摘要、原始构建失败与成功日志保存在 `.local/validation/box3-button-2026-10-30.json` 引用的文件中。
- 未刷机、未上传资源、未连接板卡。待验：实体双击/单击/长按分流，三类画面/背景，持续往返切换和重复语音；嵌入式 Flash 并发与断电行为不能由主机替身推断。

这是用户在 Live2D 实物验收后明确追加的开发任务。原 V1 和 BOX3 Live2D 构建保留；新增入口 `esp32-box3-pets`。当前**三后端已安装并完成多项资源 OTA，缩小版比格和加速度体感已上板；重复语音会话修正仍待实物回归**，不要把下面的操作步骤当作已完成记录。

## 最新验收状态（2026-10-28，进行中）

| 要求 | 已有证据 | 还缺什么 |
|---|---|---|
| 正点原子BOX3正确驱动 | ST7789/CHSC/AW9523/音频实板；原Klee画面/触摸用户确认 | 不覆盖其他同名BOX板 |
| 三类宠物资源切换 | Live2D→Spine→比格已实板提交并继续渲染，固件摘要不变 | 当前12KiB栈固件的Spine/鲸鱼娘加载回归通过；实体画面仍需总确认 |
| Klee/鲸鱼娘同类OTA | 旧映射修正版两个方向通过；当前固件Klee→鲸鱼娘通过 | 鲸鱼娘切换后持续渲染，无新缓存异常，栈余量约6.4KiB |
| 独立背景OTA | Spine、比格、Klee都完成测试图片与房间往返，模型不变 | 最终实体显示总确认 |
| 失败保护 | 缺令牌、错接口、超大、坏摘要、截断、无效MOC六项实板拒绝 | 没有写入中断电试验 |
| 比格二维拖拽 | 长按550ms后跳跃2s再抓取；主机测试/构建/烧录校验通过 | 实物四向移动、松手与手感待确认 |
| 比格尺寸/体感 | profile74已OTA；SC7A20H ID、校准、双向倾角日志通过 | 用户确认大小和左右方向；不声称六轴gyro |
| 小智对话 | 修正BOOT后单轮用户确认可用 | 第二轮曾DMA失败；8KiB内存修正版重复会话待验 |
| 重启持久化 | 拖拽版完成受控正常重启，模型/背景槽及摘要与固件摘要保持一致，继续渲染 | 不等于写Flash中断电验证 |
| 原板与源完整性 | V1交叉构建通过，导入verify零差异 | 未重烧V1 |

当前固件ELF：`511a6b510db02a317800ed5e70c66b845688adbbee79bdaf60dfbc9ffbdfa31c`（长按跳跃后二维拖拽版）。此前大模型/三后端背景测试对应 `0cd582ff…`，不能与当前镜像混记。
每次烧录保存精确ELF/BIN/MAP；每次资源更新的`before/after`与耗时保存在`.local/validation/alientek-box3`。以下架构/用法是当前实现，历史问题按阶段列在后面；历史待验描述不替代本表。

## 从素材到屏幕

```mermaid
flowchart LR
  Files[既有模型 / 透明 PNG / 普通背景图片] --> Pack[pet_asset_pack.py 校验并转换]
  Pack --> Private[.local 中的资源包和预览]
  Private --> Upload[pet_ota.py 带本机令牌上传]
  Upload --> Inactive[备用模型槽或背景槽]
  Inactive --> Check[SHA256 / 格式 / 加载 / 试渲染]
  Check --> Commit[NVS 原子提交槽位]
  Commit --> Render[唯一渲染任务]
  Render --> Display[原 BOX3 LVGL 显示和输入]
  Audio[原小智音频与网络任务] --> Render
```

资源 OTA 只更新模型包或背景包，不替换固件。新分区/新引擎需要第一次串口安装；随后同类和跨类型更新使用同一个应用镜像。小智固件 OTA 仍在原 `link/xiaozhi/ota`，启动自动替换策略保持定制版行为。

| 职责 | 实际入口 |
|---|---|
| 本地转换、尺寸/摘要检查、背景预览 | `tools/pet_asset_pack.py` |
| 局域网资源上传、更新前后摘要核对 | `tools/pet_ota.py` |
| 有界包头与分段检查 | `ports/esp-bsp/pet_assets/include/pet_package.h` |
| Flash 双槽、认证 HTTP、加载与切换 | `ports/esp-bsp/pet_assets/pet_resources.cc` |
| Live2D 外部资源 API | `live2d_components/atri_runtime` |
| 多纹理分派 | `core/live2d/renderers/xiaozhi-lvgl`，移用本仓库桌面/RK SDK 的既有方法 |
| Spine 背景叠画 | `core/spine` 新增 `osp_render_over`；原清屏 API 保留 |
| 比格原动作帧号和时序 | `core/picture/pet_model.c` |
| 可移植布局/透明合成、长按跳跃后二维拖拽 | `core/picture/pet_compositor.h`、`pet_drag.h` |

板级驱动仍只有一个初始化者，三类宠物不分别启动 I²C、LCD、音频或第二套 LVGL。包处理和 HTTP 是 ESP-IDF 适配代码，没有塞进可移植核心。

## 当前资源

| 资源 | 源纹理/图片 | BOX3 使用 | 资源包字节 |
|---|---|---|---:|
| Klee | 已有 512×512 RGB565+A8 | 512×512，Klee 原动作曲线 | 1,887,264 |
| ATRI（对照素材） | 已有 512×512 RGB565+A8 | 通用参数跟随，不套 Klee 曲线 | 1,279,456 |
| DS 鲸鱼娘 | 面捕/鼠控两版；2048×2048＋1024×1024 PNG | 面捕模型，512×512＋256×256，两张纹理 | 3,102,696 |
| Rikka | 512×512 | 原骨架、16 个动作 | 821,548 |
| Rikka/Yurine 修正版 | 1024×512 | 原骨架、8 个动作 | 2,296,404 |
| 比格 | 73 张透明 PNG，192×208 | RGB565+A8，每帧单独 deflate | 1,152,012 |
| 当前房间背景 | 240×320 RGB565 | 与旧 Klee 相同整数居中裁剪至224×184 | 82,528 |

共同内部画布224×184，逻辑显示448×368，BOX3物理320×240。模型纹理尺寸与屏幕尺寸不同。图片保留原 192×208 文件；新 profile74 默认显示96×104并靠底部居中，旧profile73兼容154×166。`--scale` 将新尺寸写进资源包，后续可仅靠OTA调整。

鲸鱼娘来源是用户提供的 `DS鲸鱼娘.zip`。原包中 `使用须知.txt` 声明 CC BY-NC-SA 4.0，模型制作署名 B站「氵六青」，形象版权署名「上善无形」与「ZipZipPin」。两份内层包、原纹理、动作、表情、使用说明及导入哈希均保存在 `.local/assets/live2d/ds-whale/`；不纳入公共源码。BOX3 当前通用参数跟随不等于 VTube Studio 面捕/鼠标配置、全部表情热键和物理效果均已移植。

比格的透明帧来自原包 PNG；原 EAF 生成过程合成黑背景，因此本入口没有把 EAF 透明度“变回来”，也不宣称新包是 EAF。原 V2 EAF 工程及完整控制器继续保留。BOX3 适配复用原帧号/时序，提供待机、开机、触摸动作/长按/左右拖动动画；新增 BOX3 SC7A20H 加速度倾斜模式，触摸/对话优先；它与 V2 的 QMI8658 六轴pickup条件不同。V2电源、防烧屏和完整16向凝视控制尚未移入BOX3。

## 使用入口

仓库根执行；所有输出保持本地：

```sh
python3 tools/pet_asset_pack.py model klee --output .local/packages/klee.pet
python3 tools/pet_asset_pack.py model ds-whale --output .local/packages/ds-whale.pet
python3 tools/pet_asset_pack.py model rikka_yurine --output .local/packages/spine.pet
python3 tools/pet_asset_pack.py model beagle --output .local/packages/beagle.pet
python3 tools/pet_asset_pack.py background /实际路径/背景.jpg --output .local/packages/background.pet
python3 tools/pet_asset_pack.py inspect .local/packages/background.pet
python3 tools/petctl.py build esp32-box3-pets
python3 tools/petctl.py test esp32-box3-pets
```

背景支持 Pillow 能读取的普通图片（如 PNG、JPEG、WebP），尊重 EXIF 方向，按画布比例居中裁剪；透明背景图片先合成黑底。转换后同目录有 `.png` 预览和 `.json` 尺寸/摘要，换图无需改 C/C++。当前房间的原始 RGB565 使用 `background <文件> --raw-size 240 320 --output <文件>`，保留旧采样结果。

设备完成首次安装后，以实际局域网 IP 替换示例地址：

```sh
python3 tools/pet_ota.py --host 192.168.1.50 status
python3 tools/pet_ota.py --host 192.168.1.50 upload .local/packages/ds-whale.pet
python3 tools/pet_ota.py --host 192.168.1.50 upload .local/packages/spine.pet
python3 tools/pet_ota.py --host 192.168.1.50 upload .local/packages/beagle.pet
python3 tools/pet_ota.py --host 192.168.1.50 upload .local/packages/background.pet
```

地址只是示例。默认令牌来自 `.local/config/box3-ota-token.txt`，不出现在命令参数或公共文档。HTTP 服务端口8080，不与原配网页面80端口混用。调用方验证设备返回的活动资源摘要。包中没有路径可供设备任意写文件，客户端不跟随重定向。此接口用于受信局域网、已准备的模型；它不是面向互联网未知模型文件的沙箱。

## 更新与失败边界

- 四段二进制资源包采用96字节小端头；SHA256覆盖元数据和补齐后的数据。版本、类型、尺寸、分段长度、帧偏移与解压长度均受限。
- `pet0/pet1` 每槽3 MiB，`bg0/bg1` 每槽192 KiB，模型和背景独立提交。单纹理和鲸鱼娘的双纹理格式有明确 profile；Spine 此入口使用已有 JSON，不接旧无边界 `.skel` 读取器。
- HTTP任务只写备用槽。渲染任务是模型对象的唯一拥有者；校验/试加载通过后提交 NVS 槽位。校验错误、传输中断不提交槽位。
- Spine 大 JSON 主机加载峰值约5 MB。切模型时保留最后一帧、释放旧运行时再加载；旧 Flash 资源槽始终保留。新模型加载/试渲染/提交失败时尝试重载旧模型。音频/网络任务继续存在；没有“零停顿切换”的保证。
- 背景更新直接替换公共画布；当前 Live2D 实例的背景副本同时更新，Spine 和图片下一帧采用新背景。
- 两个应用槽各4 MiB；NVS仍为0x9000/0x4000。首次布局变更前先备份；普通 build/test 不写设备。必须核对生成分区和镜像尺寸，不能拿旧分区只更新 app。
- 备用 Wi-Fi 私有配置由 `prepare_box3_private.py` 生成构建头，仅新 BOX3 三后端构建使用。第一次启动按配置摘要播种到小智 NVS，保留已有网络；相同摘要不每次重写。Wi-Fi与OTA令牌会存在于本地定制镜像中，该镜像不得作为公共固件发布。

## 验证记录

新资源包的截断、溢出、元数据篡改、摘要错误、帧解压和透明度主机检查已通过。鲸鱼娘真实模型 ASan/UBSan 检查通过：加载、触摸/对话输入、换背景、销毁；Spine两模型全部24个动作叠加房间背景并通过 sanitizer 检查，分配释放归零。原Klee运行时回归检查通过。以上均为主机结果。

一次新固件交叉构建已通过，应用约3.28 MB/4 MiB；后续最终镜像及板端结果以 `.local/validation/alientek-box3/` 对应日志为准。实板结果见下方分阶段记录；同类/跨类更新、部分背景和坏包测试已有板端证据，重复对话、正常重启及最终实物验收仍需补齐。原已确认的 Live2D 实物结果见 [BOX3.md](BOX3.md)。

### 首轮板端问题与修正版复测

2026-10-28 初版已安装并联网到维护者指定网络。Klee → DS鲸鱼娘资源提交后发生一次 MMU entry fault，重启后加载鲸鱼娘；因此首轮 OTA 不能计为稳定通过。已定位重复 mmap 的借用生命周期问题并修改为唯一所有权转移。另修复固件摘要被 SDK 日志长度配置截短的问题，并合并 TCP 小块接收再写 Flash。修正版已完成鲸鱼娘 → Klee（26.7 秒）及 Klee → 鲸鱼娘（198.2 秒），两次均保持固件完整 SHA256 不变；后续连续串口渲染未再出现缓存异常，证据见本地 `fixed-*.json` 与 `resource-ota-mapping-fixed.log`。该阶段尚未进行跨类型、背景与坏包测试，后续记录见下文；当时用户明确补充“小智还没有测”，所以没有把此前回复当作语音验收。

### 2026-10-28 BOOT 连接入口修正

用户报告疑似无法连接 Wi-Fi。当前串口显示 baoli805 已连接、DHCP 成功、MQTT 已连接，且实时资源状态请求成功。短按 BOOT 停在 connecting 的原因是板级使用旧 `ToggleChatState()`，没有建立 PET_LIVE2D_SESSION 所需 token。已改为与 V1 相同的 `ToggleDialogueMode()`；这是对话入口修正，真实语音收发尚待实板复测，不记为 Wi-Fi 故障。

该修正已通过 65 项主机测试及 BOX3 交叉构建，已仅写入 0x20000 应用并通过摘要校验。重启后 Wi-Fi/DHCP/MQTT 重新连接成功、鲸鱼娘与原背景槽位保持；固件 ELF SHA256 为 `a13b5f0bedcc62a200cb5449f0df62641ae425f715c31ca796878d2f45162368`。仍等待用户短按 BOOT 后的实际对话复测，不能将服务器登录等同于语音通过。

2026-10-28 最新复测：修正 BOOT 会话入口并重新烧录后，串口记录 `connecting → listening → speaking → listening`，有实际语音识别和服务端回复，退出后回到 idle；用户随后明确确认“小智也可以用了”。此确认对应三后端固件 ELF `a13b5f0bedcc62a200cb5449f0df62641ae425f715c31ca796878d2f45162368`、当时的 Spine 角色。早期“尚未测试”是修正前状态；本次不能扩大为所有后端嘴音同步、长时间音频压力或低电休眠验证。

### 资源失败保护实板检查

同一 `a13b5f…` 固件上，Spine 活动期间完成 6 项拒绝测试：缺少令牌 401、模型/背景接口不匹配 400、超大声明 413、错误 SHA256 422、截断上传断开、格式完整但 MOC 无效 422。每项之后活动模型/背景摘要、槽位、更新计数和固件摘要不变；无效 MOC 触发旧 Spine 重载，串口随后继续渲染。证据为 `.local/validation/alientek-box3/final-spine-negative-retest.json`。未测试写入中断电，因此不声称已验证断电恢复。

测试脚本首次超大请求只发 HTTP 头，没有发正文首字节，IDF 5.5 HTTP 解析器未进入应用处理器便超时 408。已按 SDK `httpd_parse.c` 的实际分派规则修改测试，发送一个正文首字节后才验证 413；原失败记录保留，不把 408 算作尺寸检查通过。

### 体感与尺寸修订（用户实测反馈，待新固件验收）

用户指出比格过大且原帧序列有体感。新增图片 profile 74 保留73张192×208原帧，以包头中心/底边/scale决定显示位置；默认scale=0.5，对应96×104内部像素。原profile73仍兼容154×166。`pet_asset_pack.py model beagle --scale 0.5 --output .local/packages/beagle.pet` 可重新生成尺寸包，新固件首次安装后调大小只需资源OTA。

BOX3的SC7A20H是三轴加速度计，不是QMI8658陀螺仪。适配依据[厂家实验](https://wiki.alientek.com/docs/Boards/IoT/DNESP32S3B3/example-idf/sc7a20h/)读取ID0x11、100Hz/±2g、12位左对齐数据，复用Board唯一I2C及输入任务。读取失败停止体感，不制造gyro读数。启动需静止约1.6秒校准。纯算法在`ports/esp-bsp/pet_assets/include/picture_tilt.h`，复用原pet_motion.c的相对倾角、滤波和有界位置思路；加速度计模式在10度触发、回到7度内400ms释放，没有假称原六轴pickup/放下条件完整保留。触摸/对话优先，旧体感在回到中立前不抢占。屏幕左右轴还需实板成对倾斜验证。原V2完整控制器和QMI8658路径不改。

### 重复语音会话暴露的内存问题

第一次对话用户确认可用；退出后在比格下第二次打开录音，I2S重建DMA缓冲失败，esp_codec_dev错误路径继续启用空DMA描述符并崩溃。精确ELF `pets-boot-session.elf` 对应回溯为 `i2s_tx_channel_start → set_fs → BoxAudioCodec::EnableInput → AudioService::ReadAudioData`。这是实际失败，不能用第一次成功掩盖。模型/背景重启后持久化仍正确，但该次重启不算正常稳定性通过。

针对本入口，渲染栈实测一直至少有约14KiB未用，故由20KiB降至12KiB，归还8KiB片内RAM，并记录DMA可用量/最大连续块。旧入口栈配置保留；没有关闭音频省电或删除会话隔离。此为待重复会话实测的修正，不提前宣称已解决。

尺寸/体感修正版 `0cd582ffaba44d5efb7e59ef8a1250764e5ae1f5b1cec3016e2a3c0a5dc60873` 已烧录并通过写入摘要；实读 SC7A20H 地址0x19、ID0x11，静止校准完成。随后 profile73 → profile74 小尺寸比格资源 OTA 用时45.6秒，固件/背景摘要不变，模型摘要变为 `c1d2a90ad909cd03e4281d63055e232af299077f2f597801075ca47c24bbf742`。仍等待左右方向、尺寸和重复对话的实物反馈。

## 本次架构修正与跳跃后拖拽（2026-10-28）

用户追加“长按进入上下左右拖拽”，随后明确选择“跳跃2s后进入拖拽”。实现为按下宠物矩形并保持约550ms → 播放原跳跃动画并保持2s → 抓取 → 四向移动 → 松手保留位置。提前松手只结束跳跃，短按仍切换原动作；开始长按前移动超过8个内部像素会取消本次抓取。命中使用帧矩形，尚不是透明轮廓检测。

位置保存在当前模型实例的RAM中。背景OTA不重置位置，模型重载或重启回到资源包布局；未增加位置持久化。触摸接管时保存当前可见位置和手指相对偏移，对话取消输入，倾斜需回中立再恢复。逻辑448×368触摸除2后进入224×184画布，四边限制整张帧矩形不越界。

纯布局和RGB565+A8合成由ESP-IDF模块提到 `core/picture/pet_compositor.h`，手势在 `pet_drag.h`。核心不持有板卡、Flash、网络或线程；唯一渲染任务调用它，既有模型帧号/时序保持不变。完整经验与调用链见 [架构复盘](../../../docs/box3-port-lessons.md)。

本轮主机测试通过：既有65项、真实Live2D sanitizer、4项资源包、加速度适配、实际拖拽/透明合成C++ sanitizer。资源固件交叉编译通过，应用3,289,408字节，4MiB槽剩约22%；verify为3011链接/7583导入文件/91项已记录修改/0差异。只改变资源入口的适配与新增纯核心，旧V1调用链没有引入这些头文件；原V1前一轮构建证据保留，未再次烧录V1。

拖拽版已完成app-only烧录、摘要校验、联网和受控正常重启；`picture-drag-acceptance.json`记录重启前后相同资源摘要及持续帧数，无panic/看门狗。实体拖拽与多轮省电后语音重开仍待验。
