> 历史接力记录；当前路径、依赖覆盖及本次验证以 [INTEGRATION.md](INTEGRATION.md) 为准。

# 比格多栋 ESP32-S3 宠物项目接力文档

更新时间：2026-08-02（Asia/Shanghai）  
工程状态：显示残影/锯齿/三角碎片及右上角绿色块、IMU 10° 门限/原地停驻、触摸优先、左右有符号倾角、EAF 末帧修复、动画速度调整及 CST820 启动重试均已编译烧录并通过主要实屏/串口验证；2026-08-02 19:17 又加入约 4 秒一次的待机眨眼，以及 GPIO0/BOOT 实体按钮按住跳跃、松开立即回常态且高于触摸的逻辑，已构建和完整烧录。实体按下/松开、按钮覆盖触摸/IMU及旧运动抑制均已由实时串口多轮证明；完整五点/16 向记录与不受操作打断的 30 分钟稳定性仍未完成。

## 1. 项目目标与固定范围

在 Waveshare `ESP32-S3-Touch-AMOLED-1.8 V2` 上运行“比格多栋”桌面宠物：

- 只使用 ESP-IDF SDK，不使用 Arduino，也不依赖 VS Code 工程。
- V2 硬件固定为 ESP32-S3R8、16 MB Flash、8 MB Octal PSRAM、368 × 448 CO5300、CST820 和 QMI8658。
- 宠物按 192 × 208 原尺寸显示，默认左上角 `(88,120)`，纯黑背景，不缩放。
- 按用户后续明确要求，交互优先级固定为：开机欢迎 > GPIO0/BOOT 实体按钮 > 触摸（长按/视线/短按）> IMU 移动 > 待机。触摸高于 IMU、按钮又高于触摸，均有意覆盖资源包原始建议。
- Row 7 为保留测试动画，生产状态机永远不进入。

不要混入 V1 的 SH8601、FT3168 或旧引脚配置。

## 2. 路径、工具链与设备

| 内容 | 路径/值 |
|---|---|
| 当前工程 | `<original-workspace>/pet` |
| 原始资源与移植方案 | `<original-workspace>/比格多栋_ESP32-S3_AMOLED-1.8_V2_EAF_移植包` |
| 工作区规则 | `<original-workspace>/AGENTS.md` |
| ESP-IDF | `<original-workspace>/.tools/esp-idf`，v5.5.5 |
| 当前串口 | `/dev/cu.usbmodem1201` |
| BSP | `waveshare/esp32_s3_touch_amoled_1_8` 2.0.3 |
| IMU 驱动 | `waveshare/qmi8658` 2.0.0 |
| 动画 | `espressif2022/esp_emote_gfx` 3.0.5 |
| 资源映射 | `espressif/esp_mmap_assets` 2.0.0 |

继续开发前至少阅读：

1. `<original-workspace>/AGENTS.md`
2. 资源包的 `README_先看.md`
3. 资源包的 `docs/AI_HANDOFF.md`
4. 资源包的 `docs/比格多栋_ESP32-S3_AMOLED-1.8_V2_EAF_移植方案.md`
5. 本文件。

## 3. 当前已经完成

### 资源与显示链

- 资源包 `CHECKSUMS.sha256` 全部通过。
- 人工检查过原始 `qa/contact-sheet.png`，11 行身份一致；Row 4 为四条腿、一条尾巴。
- 已生成 73 帧、192 × 208、RGB565 还原路径的 EAF：`assets/bigeduodong.eaf`。
- 已生成并检查回读接触表：`qa/eaf-roundtrip-contact-sheet.png`，未见裁切、黑块、错行或明显色带。
- EAF 已放进 4 MB 只读 mmap 资源分区，烧录地址 `0x510000`。
- CO5300 使用 RGB565 QSPI，ESP Emote GFX 使用单个 `368 × 16` 内部 DMA 条带并逐次等待 QSPI 完成，背景为纯黑。
- 板级初始化顺序固定为：CO5300 面板 → CST820 探测并由 BSP 设置最终 16 px X gap → GFX。创建显示、注册 DMA 完成回调和设置黑色背景期间持有渲染锁，避免首帧抢跑。
- 帧切换和位置变化均从屏幕原点无效化整屏，渲染器仍按 `368 × 16` 条带发送。曾用于修残影的 `y=118、368 × 212` 中间横带已删除：它与从 `y=120` 开始的 EAF 16 行块错位，是右上角荧光绿窗口残留的触发路径。原点整屏条带在大幅左右移动后由用户回复“现在好了”确认，无绿色块、横行或三角碎片。
- 诊断期间曾在 CST820 最终 X gap 生效后显示可触摸退出的全白画面，用户确认整屏均匀，排除了 AMOLED 烧坏；随后扫描每次提交给 CO5300 的 RGB565 DMA 数据也未出现荧光绿，证明绿色是错位窗口刷新伪影而非素材像素。两项临时诊断均已从正式版删除。
- 所有不等长帧时序由固件逐帧计时，不使用固定 FPS 近似，因此末帧停顿得到保留。按用户最终要求，Row 1/2 左右拖动与 Row 4 跳跃保留资源包速度，其余 Row 的每帧时长统一乘 2（播放帧率减半），基础时序表仍保持资源包原值。

### 交互

- Row 3 开机欢迎播放 3 圈后进入 Row 0。
- Row 0 的闭眼帧为 local frame 3；有效时序改为 `[1200,400,400,160,400,1440] ms`，每轮正好 4 秒、闭眼 160 ms。资源包基础时序仍原样保留，便于追溯。
- BSP 声明无应用按键服务，但 BOOT 键是未被 CO5300/CST820/QMI8658 占用的 GPIO0。当前按 active-low 输入和内部上拉读取，30 ms 消抖；按住后立即循环 Row 4，松开立即 Row 0。按钮会消费正在进行的触摸并冻结当前宠物位置，松开后继续抑制旧 IMU 位移直到收到一次静止样本。
- 宠物内短按仅随机 Row 5/6/8；与上一次相同会重抽一次。
- 宠物内按住 500 ms 进入 Row 4；松手完成当前循环，整次触摸已消费，不补短按。
- 宠物外触摸稳定 120 ms 后进入 16 向视线；0° 为上方，顺时针，扇区 22.5°、边界迟滞 4°；松手保持 150 ms。
- `esp_emote_gfx 3.0.5` EAF 适配层原先把文件头帧数错误减一，导致第 73 帧（全局 72、sector 15）越界；本工程已修正为返回完整帧数，并由 `tools/validate_project.py` 防回归。
- 一次实机复位捕获到 CST820 首次 I²C 探测瞬时 NACK，旧代码因此 panic 后重启。当前在共享 LCD/触控复位后先等待 100 ms，并只对 `ESP_ERR_NOT_FOUND` 做最多 8 次、间隔 100 ms 的有限重试；连续 5 次软件复位均一次成功初始化，无 panic。
- QMI8658 独立任务约 100 Hz 采样，上电静止校准失败会自动重试。
- IMU 先对三轴重力向量低通并计算相对上电姿态角；只有姿态变化 `>=10°`，且 `0.18g / 40°/s` 动态门限持续 80 ms，才允许进入提起/移动状态。小于 10° 不触发屏幕比格被提起；左右切换迟滞 120 ms；放稳条件为 `0.08g / 8°/s` 持续 400 ms。
- 真机同一零点成对标轴记录为：左倾 `body-Y=+7.51 m/s²`，右倾 `body-Y=-3.94 m/s²`。屏幕水平角固定为相对零点的 `-body-Y` 重力倾角；3° 方向死区，位置按 2 px/° 直接映射并低通到 ±80 px，不再做加速度/速度积分，因此没有累计漂移。
- IMU 移动中触摸会立即冻结当前宠物位置作为新休息点，重置 IMU 位移基准并进入对应触摸语义；触摸期间持续丢弃/重基 IMU 位移，结束后只响应新的 IMU 位移。串口已多次记录 `touch overrides IMU`。
- 倾角连续低于 10° 80 ms 时在宠物当前位置直接进入 Row 0，不回中心；若仍大于 10° 但稳定 400 ms，则按旧规则在 400 ms 内缓动回休息点。对象位置独立于 EAF 帧切换，以约 30 FPS、每次最多 4 px 提交且永不越屏。
- 默认亮度 50%；5 分钟无活动降到 20%，30 分钟关闭 AMOLED；触控或 IMU 会唤醒。
- 待机每 75 秒沿 8 点路径微移 1 px，降低固定像素老化。

### 构建、烧录与串口

- 2026-08-02 已用 ESP-IDF v5.5.5 构建成功。
- 2026-08-02 已烧录到 `/dev/cu.usbmodem1201`，App 和 2.51 MB 资源分区的写入哈希均由 esptool 验证通过。
- 2026-08-02 18:02 又将显示修复及 IMU 10° 门限的 App 单独烧录；写入后 SHA 由 esptool 验证，启动日志确认新门限生效。
- 2026-08-02 后续已将触摸优先、`<10°` 原地停驻、成对实测的 `-body-Y` 左右倾角映射及 EAF 第 73 帧修复烧入应用分区；esptool 写入 SHA 校验通过。
- 最终又加入非拖动/非跳跃动画半速覆盖并烧录；欢迎三圈实测由约 2.1 秒变为约 4.2 秒后正常进入 Row 0。此后 Row 0 被用户新增的高频眨眼规则单独覆盖为 4 秒一轮；Row 1/2/4 保持基础速度，其余非待机动画仍为基础时长 2 倍。
- 2026-08-02 18:58 构建右上角绿色块正式修复版：删除白屏/像素扫描诊断，保留最终 X gap 后启动 GFX及原点整屏 `368 × 16` 条带。自动合同检查 PASS，应用大小 426,896 B，SHA-256 为 `41f63c95a67ffe0ed9465af98933f39e8668dbdec07355c7df449f15d19a4902`。
- 2026-08-02 19:17 构建并完整烧录按钮/眨眼版：App 428,688 B，SHA-256 `3fbfd619b9c37c579334a92db52d754461fde2f1e35d2b59dc2fe6fe350b5a69`；esptool 对 App 与资源写入均完成哈希验证。启动日志确认 `BOOT button ready: GPIO0 active-low` 和新优先级。随后多轮实按捕获 `button overrides touch/IMU -> state=button row=4 -> button released -> state=idle row=0`；其中多次在已有触摸/IMU 状态下仍由按钮接管，输入优先级通过。
- 半速版稳定性预跑发现一次 CST820 首探测瞬时失败后，已加入上述重试并重新烧录。随后的 30 分钟测试尝试因用户操作与两次 USB 断开/重连而作废，不能当作 A02 证据；需在连接稳定且无人操作时重新计时。
- 最新修复版连续串口压力观察约 3 分钟：多次提起/放下、左右切换、IMU 期间触摸及至少 33 次宠物短按均无 panic 或显示提交错误；内部 RAM 历史最低值稳定为 256,264 B，PSRAM 保持 8,384,960 B，控制任务栈余量 5,076 B。
- IMU 实测进入角包括 10.2°、14.8°、17.8°、20.8°、22.0°、25.5°、57.0°，未观察到 `<10°` 进入日志；最贴边的 10.2° 证明硬门限位置正确。
- `<10°` 原地停驻已由串口多次证明，例如 `motion parked: tilt=8.2deg` 后 `idle parked at current position (8,120)`，没有先回中心。
- 最新左右映射串口已得到 `body-Y=-3.77 → horizontal=+20.3° → Row 1/right` 与 `body-Y=+3.16 → horizontal=-19.0° → Row 2/left`；两侧不再同号。用户最终目视方向结论尚待写入。
- 固件每 60 秒输出内部 RAM、PSRAM、历史最小余量和控制任务栈余量，供 30 分钟 A02 稳定性对比。
- 真机启动确认 16 MB Flash、8 MB 80 MHz Octal PSRAM、CO5300、CST820 兼容协议、QMI8658、EAF 73 帧均正常。

关键启动日志：

```text
boot.esp32s3: SPI Flash Size : 16MB
esp_psram: Found 8MB PSRAM device
mmap_assets: MMAP Assets [pet_assets] mounted successfully
pet_board: asset mapped: bigeduodong.eaf, 2509025 bytes
pet_board: CO5300 panel ready: 368x448 RGB565, brightness=50%
ESP32-S3-Touch-AMOLED-1.8: Touch CST816S 0x15 found
CST816S: IC id: 183
pet_board: CST820 ready: 368x448, native BSP coordinate transform
pet_board: BOOT button ready: GPIO0 active-low
pet_board: GFX ready after final CST820/CO5300 X-gap selection
pet_board: EAF decoder ready: 73 frames, canvas=192x208, pos=(88,120)
QMI8658: QMI8658 initialized successfully
pet_motion: QMI8658 task ready: 100Hz sampling, >=10deg + 0.18g/40dps enter, 400ms placed
pet_controller: interaction task ready: 10ms tick, priority boot>button>touch(long/gaze/tap)>IMU>idle
pet_controller: A01: welcome completed three loops
pet_controller: state=idle row=0(idle)
pet_motion: calibration ready: gravity=9.680 m/s2, ...
pet_motion: screen-X mapping: relative body-Y inclination * -1, ... paired A08/A09 axis record
pet_controller: AMOLED pixel shift: x=89 y=120
```

`CST816S` 是 Waveshare BSP 对 CST820 所用的兼容驱动名，不代表误用了 V1 触控芯片。

## 4. 当前文件结构与职责

```text
pet/
├── AI_HANDOFF.md                    本接力文档
├── CMakeLists.txt                   ESP-IDF 根工程
├── idf.sh                           自动激活本地 ESP-IDF 5.5.5
├── partitions.csv                   5 MB App + 4 MB 只读资源分区
├── sdkconfig.defaults               S3、16 MB QIO、8 MB Octal PSRAM、240 MHz
├── assets/
│   ├── bigeduodong.eaf              真机播放资源
│   └── bigeduodong-eaf.json         资源生成元数据
├── qa/
│   └── eaf-roundtrip-contact-sheet.png
├── tools/
│   ├── build_eaf.py                 可复现 EAF 生成和完整回读校验
│   └── validate_project.py          平台、资源、状态机和本地补丁合同检查
├── managed_components/
│   └── espressif2022__esp_emote_gfx/.../gfx_anim_decoder_eaf.c
│                                      修正 EAF 总帧数 off-by-one；勿被依赖重装覆盖
└── main/
    ├── main.c                       NVS、板级、队列和任务启动
    ├── pet_board.c/.h               mmap、CO5300、CST820、EAF、亮度/开关
    ├── pet_model.c/.h               Row 0–10 帧索引和精确时序
    ├── pet_motion.c/.h              QMI8658 校准、滤波、移动/放下、水平偏移
    ├── pet_controller.c/.h          统一优先级、手势、动画和防烧屏状态机
    ├── CMakeLists.txt
    └── idf_component.yml            固定依赖范围
```

`build/`、`sdkconfig` 和生成头文件不应提交。注意：本工程对 `managed_components/espressif2022__esp_emote_gfx/.../gfx_anim_decoder_eaf.c` 有一行必要补丁；若依赖重装，必须恢复该补丁并运行 `python3 tools/validate_project.py`。若进入版本管理，应把该补丁变成可复现的本地 component override 或补丁文件。

## 5. 可复现资源与产物

| 产物 | 大小 | SHA-256 |
|---|---:|---|
| `assets/bigeduodong.eaf` | 2,509,025 B | `bff7be4bc77f4e6f370d487c680919bc470d415f97164144ea2ab1937ab10575` |
| `build/mmap_build/assets/pet_assets/pet_assets.bin` | 2,509,087 B | `9c448fae9e777720167047b3e7ada26cdab36b23935545c95c82b2153113bc25` |
| `build/bigeduodong_pet.bin` | 428,688 B | `3fbfd619b9c37c579334a92db52d754461fde2f1e35d2b59dc2fe6fe350b5a69` |
| `qa/eaf-roundtrip-contact-sheet.png` | 1,250,857 B | `7bb53f5311f5eca6aa5284cea97f6f2fe298a34c912f52a08c704c3c750e188e` |

原始图集 SHA-256：

```text
d9c55c947d9f70b575836cf9c0b5b73baf988d9c1666719a02ae546725a049de
```

EAF 构建器依据 `esp_emote_gfx 3.0.5` 的公开解码格式生成 `_S` 索引帧：每帧 BGRA 调色板、8-bit 索引、16 行 RLE 块，外层校验为帧表与帧数据字节和。脚本会完整回读 73 帧并比较 RGB565 结果。官方 Packer 是浏览器工具；本次环境没有可控制的浏览器，因此使用可审计的本地确定性构建器，并在 JSON 中记录生成参数。

重新生成：

```zsh
cd <original-workspace>/pet
python3 tools/build_eaf.py
```

4 MB 资源分区当前剩余 1,685,217 B，约 40.2%，满足至少 25% 余量要求。

## 6. 常用命令

```zsh
cd <original-workspace>/pet

# 编译
./idf.sh build

# 自动合同检查（当前为 PASS）
python3 tools/validate_project.py

# 烧录（包含 App 与 pet_assets）
./idf.sh -p /dev/cu.usbmodem1201 flash

# 串口监视
./idf.sh -p /dev/cu.usbmodem1201 monitor

# 合并使用
./idf.sh -p /dev/cu.usbmodem1201 flash monitor
```

退出监视器使用 `Ctrl-]`。如果端口变化，先执行：

```zsh
ls /dev/cu.usbmodem*
```

## 7. 动画合同

| Row | 用途 | 帧数 | 时序 |
|---:|---|---:|---|
| 0 | 待机/眨眼 | 6 | 有效 `[1200,400,400,160,400,1440] ms`；4 秒一轮，闭眼帧 160 ms |
| 1 | 向屏幕右移动 | 8 | `[120×7,220] ms` 循环 |
| 2 | 向屏幕左移动 | 8 | `[120×7,220] ms` 循环 |
| 3 | 开机挥手 | 4 | 有效 `[280,280,280,560] ms`，仅 3 圈（基础时序 ×2） |
| 4 | 长按跳跃 | 5 | `[140,140,140,140,280] ms` 循环 |
| 5 | 短按反应 A | 8 | 有效 `[280×7,480] ms`，1 圈（基础时序 ×2） |
| 6 | 短按反应 B | 6 | 有效 `[300×5,520] ms`，1 圈（基础时序 ×2） |
| 7 | 保留 | 6 | 生产不可触发；若测试则基础时序 ×2 |
| 8 | 短按反应 C | 6 | 有效 `[300×5,560] ms`，1 圈（基础时序 ×2） |
| 9 | 视线 0°–157.5° | 8 | 静态帧 |
| 10 | 视线 180°–337.5° | 8 | 静态帧 |

任何改动都必须保持一次触摸只有一个最终语义；不要从触控/IMU/显示完成回调直接切换动画。

## 8. 最重要的未完成实机验收

固件功能已经写入，但以下项目必须由人手触摸或移动板子，串口无法替代。下一位应保持串口监视并逐项操作：

1. 五点触控：依次点左上、右上、右下、左下、中心，记录 `touch down: x=... y=...`；目标误差约 ±5 px。
2. 已连续短按宠物至少 33 次：日志只出现 Row 5/6/8 且三种均覆盖；仍可按需要人工观察动作画面是否与资源一致。
3. 宠物内长按：约 500 ms 日志进入 Row 4，抬手后出现 `loop finished without tap`，不能出现短按日志。
4. 宠物外沿圆周测试 16 个方向：日志 sector 应按 0–15 顺时针变化，画面不能镜像。
5. 先轻微倾斜小于 10°：不得进入 Row 1/2；再倾斜超过 10°：右倾应为 Row 1 且 `x` 增加，左倾应为 Row 2 且 `x` 减少。串口数值及用户目视均已通过。
6. 移动过程中触摸：触摸必须立即覆盖 IMU，正常进入 gaze/tap/long，不得被 IMU 消费；串口已证明 gaze 与 long 可覆盖，仍建议逐项目视。
7. 回到 `<10°`：应在当时位置进入 Row 0，不得回中心；若在 `>=10°` 姿态下静止 400 ms，才执行 400 ms 回休息点。
8. 桌面轻敲、插拔线轻晃：不能误进入 Row 1/2。
9. 完整待机 30 分钟，记录无崩溃、无明显内存下降、无残影；画面会在 5 分钟降到 20%，到 30 分钟才熄屏。
10. 实体 BOOT 键：正常启动后按住约 2 秒，应立即循环 Row 4；同时触摸不能覆盖；松开应立即 Row 0，并且旧 IMU 状态不能马上抢回。串口已通过多轮实按和触摸/IMU竞争验证；注意复位时一直按住 BOOT 会进入下载模式，这是 ESP32-S3 正常启动带行为。

IMU 屏幕 X 当前集中配置在 `main/pet_motion.c`：

```c
#define PET_SCREEN_RIGHT_FROM_BODY_Y_SIGN -1.0f
```

当前依据同一零点的成对实测采用 `screen right = relative body-Y inclination × -1`。不要再切回线性加速度积分，也不要在状态机里交换 Row 1/2 掩盖轴错误。若用户目视确认整体左右反向，只改上述符号；若更换板型，必须重新记录一左一右的滤波三轴。

## 9. A01–A16 状态

| 编号 | 当前状态 | 证据/下一步 |
|---|---|---|
| A01 | 已通过串口 | Row 3 三圈后自动 Row 0 |
| A02 | 部分通过 | 旧版约 3 分钟高频交互稳定；最终版连续 5 次复位成功，但首轮 30 分钟尝试被触摸/移动和 USB 重连打断，仍需一轮干净记录 |
| A03 | 已通过串口 | 最新版至少 33 次短按只触发 Row 5/6/8，三种均覆盖 |
| A04 | 逻辑已实现，待人工 | 保存上次动作，相同时重抽一次 |
| A05 | 逻辑已实现，待人工 | 500 ms、松手完成循环、不补短按 |
| A06 | 部分通过 | 宠物外触摸已只进入 gaze；仍需更多点位 |
| A07 | 部分通过 | 旧 monitor 已捕获 `state=gaze sector=15 angle=337.5deg row=10 col=7`，证明末帧补丁真机生效；仍需在同一轮操作中连续覆盖并记录 0–15 |
| A08 | 已通过串口与用户目视 | `body-Y=-3.77 → +20.3° → Row 1/right`，用户回复“可以了”确认方向正确 |
| A09 | 已通过串口与用户目视 | `body-Y=+3.16 → -19.0° → Row 2/left`，用户回复“可以了”确认方向正确 |
| A10 | 部分通过 | 最新版最小进入角 10.2°，未见 `<10°` 进入；仍需人工看屏确认轻敲体验 |
| A11 | 用户要求覆盖原合同，串口已通过 | 当前为触摸高于 IMU；多次记录 `touch overrides IMU`，且成功进入 gaze/long；还需最终目视 |
| A12 | 已通过串口 | `<10°` 连续 80 ms 在当前位置直接 Row 0；`>=10°` 稳定 400 ms 才回休息点 |
| A13 | 已通过实屏与串口 | X/Y 限幅；原点整屏 `368×16` 单 DMA 条带；白屏均匀排除烧屏；大幅左右移动无绿块、横行、三角碎片，用户回复“现在好了”；无 panic/flush 错误 |
| A14 | 已通过资源 QA | EAF 回读接触表中 Row 4 正确 |
| A15 | 已通过代码审计 | 状态机没有 Row 7 入口 |
| A16 | 已通过 | 源图、EAF、分区镜像、工具参数和 SHA-256 均可追溯 |

## 10. 已知风险和调参入口

- 首次真机校准因板子轻微运动得到 `gyro_bias=0.151 rad/s` 而被拒绝，自动重试后通过。这是预期保护；上电时尽量保持 1.6 秒静止。
- 上电零点取决于用户当时姿态，曾记录到重力接近 body X、Y 或 Z 的不同姿态；拿起门限使用三维向量夹角，左右方向则使用已成对实测的相对 body-Y 倾角。标定期间移动或触摸会导致拒绝并自动重试。
- 当前问题照片位于 `<original-workspace>/问题照片/2764338717e68ae75839991202c60dbd.jpg`，记录了右上角约 16 px 宽的荧光绿楔形块。白屏诊断均匀、DMA 数据无绿色；删除错位 `y=118` 中间横带并改用原点整屏条带后，用户大幅移动复验回复“现在好了”。不要重新引入任意非原点固定横带；若以后优化带宽，必须先完成资源包阶段 B 的静态帧清除/重绘和边缘压力测试。
- 10° 姿态角是相对每次上电静止校准姿态，不是相对桌面绝对水平；若上电姿态歪斜，后续门限也以该姿态为零点。
- QMI8658 是六轴器件，不能提供长期绝对位移。当前宠物不再二次积分加速度，而是把有符号倾角直接映射为受限水平偏移；这消除了累计漂移，但表现语义是“倾斜拖动”而不是真实空间位移。
- `esp_emote_gfx 3.0.5` 本地 EAF 帧数补丁若被 Component Manager 重建覆盖，sector 15 会再次报 `start frame is out of range`；自动合同检查会明确失败。
- `bsp_touch_new()` 会按 CST820 兼容探测设置显示 X gap；不要再手工叠加 16 px 偏移。
- 若触控坐标五点不合格，优先修正 BSP 坐标交换/镜像，不要在宠物命中测试中写魔法偏移。
- 官方 EAF Packer 尚未在本机浏览器环境复测；如果以后能使用官方 Packer，必须比较其真机画面、大小、帧数和 SHA，并重跑 A01–A16。

调参位置：

- 触控阈值、视线迟滞、电源时间：`main/pet_controller.c` 文件顶部宏。
- IMU 门限、滤波、屏幕轴：`main/pet_motion.c`。
- 动画帧索引和时序：`main/pet_model.c`，不要随意修改，资源包是唯一真源。
- 用户播放速度覆盖在 `main/pet_model.c::pet_row_frame_duration_ms()`：Row 0 使用独立 4 秒眨眼时序；Row 1/2/4 保持 1×；其他 Row 为 2× 帧时长。
- 默认位置和尺寸：`main/pet_model.h`。

## 11. 建议下一步

保持当前显示路径不变，接下来完成五点触摸与 0–15 连续方向记录。最后跑一轮无人触摸、USB 不断开的 30 分钟待机，把起止时间与每分钟健康日志补进本文件；这些门禁通过后才能宣布最终验收完成。
