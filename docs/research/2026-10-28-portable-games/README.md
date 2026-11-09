# ESP32 可用的经典小游戏与复古游戏生态调研

日期：2026-10-28。目标：为 PetAnything 选择可复用代码和社区接口样板，覆盖 C/C++ 小游戏、既有游戏生态、模拟器。**本轮做了上游文档与选定源码检查，没有编译或刷机，也没有导入商业游戏 ROM。**

上层产品见[产品分析](../../product/platform-product-analysis.md)，包/平台边界见[架构方案](../../design/portable-platform/README.md)。ESP32 是芯片家族，C3、经典 ESP32、S3、P4 等不能共享未经验证的性能结论。

## 1. 先给出选型

建议第一批从 **俄罗斯方块、贪吃蛇、2048/记忆配对、打砖块/Pong** 中选样板。它们覆盖方向输入、离散按键、触摸、固定步进、暂停、分数和存档，足够检验接口，却不必先引入整套模拟器。

第二批参考 Arduboy 的较完整游戏生态。NES/Game Boy 模拟器作为另一个运行 profile 研究，用于马里奥、魂斗罗、早期宝可梦这类对应版本。街机《拳皇》不能用“已支持 Neo Geo Pocket”作为可运行证据。

很多“C 语言小游戏大全”实际依赖 Windows 控制台、EasyX、Win32、SDL 或 Arduino C++。检查规则模块与显示/输入/时钟的耦合，比统计游戏数量更有意义。未找到一个既许可清楚、又社区成熟、又能原样替代全部 PetAnything 游戏接口的合集。

## 2. 主要项目比较

| 项目 | 内容与技术路线 | ESP32 证据层级 | 建议用途 |
|---|---|---|---|
| [0xjmux/tetris](https://github.com/0xjmux/tetris) | C 游戏规则、棋盘数组、Linux 驱动和单测 | 作者给出配套 ESP-IDF LED 矩阵项目；本轮未运行 | 首个规则/平台分离样板 |
| [ARCADE-C3](https://github.com/workbyank/ARCADE-C3) | Arduino C++、U8g2，13 款小游戏 | README 指定 ESP32-C3、128×64 OLED；源码有游戏注册表 | 贪吃蛇/方块/Pong/打砖块候选，研究简洁注册接口 |
| [Mini-Games-for-ESP32-Supermini](https://github.com/nturmose21/Mini-Games-for-ESP32-Supermini) | C++、Adafruit GFX，8 款小游戏 | 作者的 ESP32 OLED 工程；本轮检查 manager、snake、tetris | 玩法与解耦参照，许可/文档先核实 |
| [lv_lib_100ask](https://github.com/100askTeam/lv_lib_100ask) | C + LVGL；2048、记忆配对，另有 NES 示例 | 源码为 LVGL 通用实现；不视为本板 ESP32 验证 | 与现有 LVGL 路径关联较近；需剥离 UI 依赖或做宿主内置页 |
| [ESP32_Arduboy](https://github.com/tonym128/ESP32_Arduboy) | Arduboy C++ 游戏的 ESP32 适配与合集 | 上游适配说明，含显示/存储/音频限制 | 借成熟社区内容和作者方式；逐游戏核验 |
| [Retro-Go](https://github.com/ducalex/retro-go) | ESP32 多模拟器与 launcher | 上游设备目标、发布和移植文档 | NES/GB/GBC 与菜单/存档/按键架构的重点参照 |
| [Cardputer Game Station](https://github.com/geo-tp/Cardputer-Game-Station-Emulators) | Cardputer 多模拟器，含 NGP、SD 目录 | 上游兼容表与 main.cpp 加载路径 | 研究无 PSRAM/低内存思路、延迟分配、ROM Flash 缓存 |
| [TIC-80](https://github.com/nesbox/TIC-80) | 开发、分享小型游戏的虚拟主机与卡带生态 | 本轮没有核实可直接复用的 ESP32 官方目标 | 参考制作工具/卡带体验，不列入已确认 ESP32 方案 |

这些证据都不等于本项目已测。低星小仓库可以提供合适的小模块，但不应被描述成活跃成熟社区。按完整性与生态优先研究 Retro-Go、Arduboy；按首次适配成本优先小型规则模块，两种排序不同。

## 3. C/C++ 源码到底怎么复用

### 3.1 俄罗斯方块：0xjmux/tetris

作者把游戏逻辑从 ESP32 LED 矩阵工程拆到独立仓库，提供 `TetrisGame`、`tg_tick` 与二维棋盘，另有 Linux ncurses 驱动、状态记录和 Unity 测试。配套设备项目是 [esp32-neopixel-tetris](https://github.com/0xjmux/esp32-neopixel-tetris)，使用 ESP-NOW 遥控。

适合复用的是规则和测试方法：输入枚举 → 推进规则 → 读取棋盘 → 由宿主画图。无需把 LED/I²S、ESP-NOW 或 ncurses 驱动塞进 PetAnything。仓库标明 MIT；仍需保留版权并复核依赖。本轮只读源码资料，未执行其测试。

它尚不是我们的 portable-c-v1 插件：内存分配、随机源、时间、存档表示仍需对齐契约；不能因主要是 C 就断言现在已经适合 Wasm 或所有 MCU。

锁定 `25f2f0d421b9340f36a6647810e802a4fc53a279` 的 `tetris/tetris.h` 还包含 `sys/time.h`，且用 `ESP_PLATFORM` 选择不同棋盘列数（ESP 为 8，其他为 16）。要做同规则跨端对照，必须显式统一游戏配置，不能只使用各自默认编译结果。

### 3.2 ARCADE-C3：最容易看清“新增一款游戏”

锁定版本的 `GameConsole/games.h` 有 `Game` 结构与 `GAMES[]`，注册 `init/update/draw/icon`、帮助文案和显示名称。这证明可以用很小的注册层组织多个游戏；它是静态编译注册，不是动态安装。

`game_snake.h` 直接使用 `millis()`、U8g2、分数接口及全局状态。接入时应将时间/输入/绘图/持久化替换为宿主接口，状态归入游戏实例。不能仅在 include 外面包一个函数就声称完成隔离。

其 MIT 文件已读取，但项目仍小，未进行完整编译与质量审计。适合选择少量游戏逐个适配，不整包复制全部 UI、硬件和菜单。

### 3.3 Mini-Games：有内容，但 manager 不适合原样扩大

包含 Snake、Tetris、Flappy、2048、Breakout、Frogger、Helicopter、Pac-Man 类玩法。`gamemanager.cpp` 按 currentGame 写 switch，分别调用 update/draw 与结束判断。扩大社区贡献时容易反复改中央文件，宜改为由清单生成的注册表。

README 声称 MIT，但本轮锁定树没有找到完整 LICENSE 文件；README 克隆地址也指向不同命名的仓库。故暂列参考候选，公开纳入前补齐来源与许可确认，不把 README 的一句话当完整授权链。

### 3.4 百问网 LVGL 游戏：C 源码不等于 UI 无关

实际读到 `lv_100ask_2048.c` 与 `lv_100ask_memory_game.c`。2048 使用 LVGL 对象/按钮矩阵/事件，随机初始化涉及 `srand(time(NULL))`。可用于已有 LVGL 宿主内置页面的适配参考；若要做桌面与 MCU 一致的游戏逻辑，应拆出棋盘/规则，让随机种子和时钟由宿主提供。

根 MIT 许可不替代对目录内第三方模拟器的逐项检查。LVGL API 版本也要与目标工程锁定，不能把原代码当成 v8/v9 全兼容。其包含 NES 示例不代表已验证 BOX3 上的 NES 游戏。

## 4. 马里奥、魂斗罗、拳皇分别怎么看

| 用户提到的游戏 | 适合研究的版本/路径 | 当前可以说到哪一步 |
|---|---|---|
| 马里奥 | FC/NES 早期版本 → NES core | 上游 ESP32 模拟器支持 NES；具体 ROM/mapper/声音/手柄仍需逐项测试 |
| 魂斗罗 | FC/NES 版本 → NES core | 同样是合理候选，不将街机或后期 3D 版本混入 |
| 早期宝可梦 | Game Boy / Game Boy Color → 对应 core | 可研究电池存档与即时存档；不能默认跨模拟器格式相同 |
| 拳皇 | 先研究 Neo Geo Pocket 的 KOF R-2 | NGP core 存在；具体游戏尚未在本轮测试 |
| 拳皇 97/98 等街机版 | Neo Geo MVS/AES 或对应平台模拟器 | 本轮没有取得其在目标 ESP32 稳定运行的充分证据，不承诺支持 |

KOF R-2 的原平台由 [SNK 官方资料](https://www.snk-corp.co.jp/us/press/2020/080801/)确认。它与街机 Neo Geo 不同；小游戏规则可移植、模拟器可编译、某款 ROM 可流畅运行是三个独立判断。

模拟器代码、游戏程序、人物图像/声音和 BIOS 是不同资产。社区示例优先使用作者明确可分发的原创/homebrew 内容；商业游戏名称可以用于说明兼容目标，不能因此把 ROM 打进公开包。这里仅记录项目分发边界，不提供 ROM 来源。

## 5. 两个模拟器项目的关键差别

### Retro-Go

上游支持 NES、GB/GBC 等，并将 SNES 标为 slow；提供收藏、封面、即时存档、按键/显示适配及 Wi-Fi 文件管理。移植文档要求 PSRAM，构建文档声明的 IDF 范围与当前 PetAnything 5.5.5 并不完全重合，不能直接替换工程依赖。

根项目为 GPL-2.0，内部多个模拟器来源各异。适合拆解 port 层和前台生命周期，作为独立研究目标；采用前逐核心核对许可与依赖。其打包固件/应用方式不是现成 PetAnything Wasm 插件格式。

来源：[README](https://github.com/ducalex/retro-go/blob/4ced120669750ca7228fd0414211430c1d923166/README.md)、[PORTING](https://github.com/ducalex/retro-go/blob/4ced120669750ca7228fd0414211430c1d923166/PORTING.md)、[BUILDING](https://github.com/ducalex/retro-go/blob/4ced120669750ca7228fd0414211430c1d923166/BUILDING.md)。

### Cardputer Game Station

上游兼容表包含 NGP，说明重型游戏存在降速、SNES 为实验状态。项目宣称针对很小的 RAM 预算优化，这属于上游说明，不能当作 PetAnything 加上小智/模型后的实测内存。

本轮 `src/main.cpp` 明确显示：SD 选择 ROM → 找名为 spiffs 的 ROM 分区 → 复制文件到 Flash → 映射读取 → 按机器类型进入 core。**它的 SD 主要是内容库，选中 ROM 的运行路径仍依赖内部 Flash。** 对没有该 Flash 空间的平台需要另作加载适配。

上游还提供更改分区以支持更大 ROM 的流程。本项目绝不能随普通游戏安装自动执行这种流程，现有 OTA/模型槽可能被破坏。本轮没有执行任何分区修改。

根 LICENSE 为 MIT，不代表所有内置 core 自动变 MIT；README 列出了 Nofrendo、Snes9x、GnuBoy、RACE 等不同来源，需逐项核对。优先借鉴内存与资源装载策略，暂不整体并入。

源码：[锁定版本 main.cpp](https://github.com/geo-tp/Cardputer-Game-Station-Emulators/blob/74b47763c3f2ccbaed6505b83ef0ef37c2deac82/src/main.cpp)。

## 6. Arduboy：比随机“小游戏大全”更值得研究的社区

ESP32_Arduboy 从 Arduboy/ESPboy 适配而来，包含平台跳跃、冒险、塔防等作品。它列出一些需要修改的 EEPROM、底层总线和音频库限制。因此它有内容规模与参考价值，但不是无修改运行所有 Arduboy 游戏的保证。

可优先逐个审查 README 标为宽松许可的 Mystic Balloon、Arduventure、MicroTD 等；同一合集也标有 GPL、Proprietary、UNKNOWN 的游戏，不能整包宣布可自由商用。ESPboy 主平台是 ESP8266，不可因为名字像 ESP32 就拿它的性能做 ESP32 实测。

建议先维护一个 Arduboy adapter 实验入口，验证输入、位图绘制、音频和存档的最小公共面，再决定是否值得支持整个生态。不让每个游戏自己重新初始化屏幕与总线。

## 7. 给社区作者的接入标准

| 现有游戏写法 | 接入 PetAnything 时的边界 |
|---|---|
| `digitalRead` / 扫触摸 | 宿主给方向、动作键、指针和取消事件；失连释放按键 |
| `millis` / `delay` / 自己的死循环 | 固定步进/单调时钟，允许暂停退出；模拟器另用专门 adapter |
| U8g2 / Adafruit / LVGL 直接调用 | 选择宿主内置适配或绘图接口，不直接拥有设备驱动 |
| EEPROM / 任意文件 | 游戏自己的版本化存档空间，迁移失败保留旧档 |
| GPIO 蜂鸣器 / I²S | 音频请求交给宿主，不能抢小智 codec |
| 全局变量 / malloc | 确认实例状态、预算和清理；不符合首版 arena 约束的代码需要适配 |
| Arduino setup/loop | 提取规则与生命周期；运行环境依赖不能靠文件后缀判断 |
| 自带 OTA / 改分区 | 从普通内容包剥离，系统升级单独处理 |

保留逻辑分辨率，适配屏幕时保持比例并转换输入坐标。触摸板未必支持多点同时按下，“虚拟方向键 + 跳跃”不能默认可用；需要实体键、外接手柄、手机遥控或专门玩法适配。格斗/动作游戏尤其需要验证组合键与端到端延迟。

游戏包还应说明本地独立运行还是需要 PC、是否暂停语音、是否必须 SD、最大存档大小，以及退出方式。上位机遥控属于输入适配；视频第二屏是另一个性能需求。

## 8. 建议验证顺序

1. 一款 C 规则游戏：桌面预览与一块 ESP32 同源，验证输入、绘图、暂停、存档。
2. 第二款轻游戏：检查新增游戏是否只加独立目录/清单，避免 SDK 被首款游戏绑死。
3. 一款 LVGL 或 Arduboy 游戏：检验不同作者生态的适配成本。
4. 一个 NES/GB core 的独立实验：记录帧时间、音频、内存及小智暂停/恢复，不先承诺共存。
5. 再评估 NGP、动态 Wasm 与更复杂游戏；没有性能证据时保持候选标签。

首批游戏功能都应来自已有代码，适配时记录改动与来源。本轮没有编写这些缺失实现，也没有把候选伪装成已经安装的游戏。

## 9. 可复核来源与活跃度快照

以下为 2026-10-28 GitHub API 读取的默认分支快照。push 时间只能说明仓库更新，star 只能辅助观察关注度，不证明维护质量、活跃用户或某款游戏性能。

| 仓库 | commit | push 日期 | star |
|---|---|---|---:|
| ducalex/retro-go | `4ced120669750ca7228fd0414211430c1d923166` | 2026-01-19 | 1406 |
| geo-tp/Cardputer-Game-Station-Emulators | `74b47763c3f2ccbaed6505b83ef0ef37c2deac82` | 2026-06-01 | 257 |
| tonym128/ESP32_Arduboy | `898706f6f8d5aa6b366b31cf97304de0ce615c6c` | 2024-07-31 | 34 |
| 100askTeam/lv_lib_100ask | `33c54d6345952ed1c6fca6854a67f17fbf3ae93e` | 2024-10-11 | 139 |
| workbyank/ARCADE-C3 | `ab4b4672978710aa9ca3657c703b57ae349e8ecc` | 2026-10-07 | 1 |
| nturmose21/Mini-Games-for-ESP32-Supermini | `a5fe1869fcedc7fc18e07af09c38f7cdd544b3e8` | 2025-12-11 | 3 |
| nesbox/TIC-80 | `8ca95dc87fed93515dd0a369f57d927a8ab93296` | 2026-10-28 | 6178 |

本地选定文件、树清单与 SHA256 位于 `.local/research/espressif-packages-2026-10-28/games/`，不进入产品发布包。它们是选择性缓存，不是完整克隆。没有运行上游 README 中的烧录命令。主机测试、交叉编译、目标板性能和玩法验收均留给后续明确范围的实现任务。
