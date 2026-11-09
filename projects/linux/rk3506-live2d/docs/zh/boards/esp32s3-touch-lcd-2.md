# Waveshare ESP32-S3-Touch-LCD-2 接力开发记录

资料来源：

- https://docs.waveshare.net/ESP32-S3-Touch-LCD-2/
- https://docs.waveshare.net/ESP32-S3-Touch-LCD-2/Resources-And-Documents/
- https://docs.waveshare.net/ESP32-S3-Touch-LCD-2/Development-Environment-Setup-ESP-IDF/

## 硬件参数

| 项目 | 参数 |
| --- | --- |
| 开发板 | Waveshare ESP32-S3-Touch-LCD-2 |
| 主控 | ESP32-S3R8 |
| CPU | Xtensa 32 位 LX7 双核，最高 240 MHz |
| 无线 | 2.4 GHz Wi-Fi 802.11 b/g/n，Bluetooth 5 LE，板载天线 |
| 内存 | 512 KB SRAM，384 KB ROM，8 MB PSRAM |
| Flash | 外接 16 MB Flash |
| USB | USB Type-C，供电、下载、调试 |
| 屏幕 | 2.0 英寸 IPS LCD，240 x 320，262K 色 |
| LCD 驱动 | ST7789T3，SPI 通信 |
| 触摸 | CST816D 电容触摸，I2C 通信 |
| IMU | QMI8658 六轴 IMU，三轴加速度计 + 三轴陀螺仪 |
| 存储 | Micro SD 卡槽 |
| 电池 | 3.7 V MX1.25 锂电池充放电接口 |
| 摄像头 | 24-pin 摄像头接口，兼容 OV2640、OV5640 等 |
| GPIO | 引出 22 个 GPIO |

## ESP-IDF 要求

Waveshare 当前文档明确要求 ESP-IDF `V5.5.0` 以上。当前机器上已发现：

```text
/home/howtion/.espressif/v5.5.4/esp-idf
/home/howtion/.espressif/v5.5.4/esp-idf-nogit
/home/howtion/.espressif/v6.0/esp-idf
/home/howtion/.esp/v5.4.3/esp-idf
/home/howtion/esp/esp-idf
```

接力建议优先用 SDK 内入口：

```bash
cd openlive2dsdk
. scripts/esp-idf/export.sh
idf.py --version
```

当前 `openlive2dsdk/third_party/esp-idf` 是从 `/home/howtion/.espressif/v5.5.4/esp-idf-nogit` 复制来的本地副本，已被 `.gitignore` 忽略。该副本满足文档要求，并且比 v6.0 更接近 Waveshare 当前示例环境。`/home/howtion/.espressif/v5.5.4/esp-idf` 的 `components/esp_wifi/lib` 不完整，配置阶段会尝试联网拉取 `esp32-wifi-lib`，本次未作为验证基线。

注意：当前盘不支持 symlink/hardlink，ESP-IDF 副本复制时已展开链接，目录约 `4.1G`；`~/.espressif/tools` 工具链约 `13G`，没有搬进 SDK。

## 文档列出的 ESP-IDF 示例

| 示例 | 作用 | SDK 接入关注点 |
| --- | --- | --- |
| `01_sd_card_test` | 测试 SD 卡读写 | `drivers/storage`，SDSPI，后续资源加载 |
| `02_lvgl_qmi8658` | LVGL 显示 QMI8658 数据 | LVGL、I2C、IMU board service |
| `03_lvgl_brightness` | LVGL 控制/显示屏幕亮度 | `drivers/backlight`，LEDC/PWM |
| `04_lvgl_battery` | LVGL 显示电池电压/ADC | board ADC channel |
| `05_lvgl_camera` | LVGL 显示摄像头图像 | `esp_camera`，OV5640/OV2640，PSRAM 压力 |
| `06_lvgl_example` | 运行 LVGL demo，支持触摸操作 | ST7789T3 + CST816D + LVGL 基线 |

## SDK 分层建议

板级 profile 已放在：

```text
openlive2dsdk/boards/esp32s3-touch-lcd-2/
```

建议默认组合：

```text
port: esp-idf
core: purism
renderer: lvgl
display: esp_lcd + lvgl
panel: ST7789T3 SPI, 240x320 RGB565
touch: CST816D I2C
storage: Micro SD / SDSPI
asset: 默认使用 ATRI_lvgl_512
```

注意边界：

- `ports/esp-idf` 只放 ESP-IDF 平台服务，如 heap、tick、log、mutex、task、asset source。
- ST7789T3 初始化、CST816D 引脚、SD CS、背光 PWM、电池 ADC、摄像头引脚属于 board profile 或 display/touch/storage driver 绑定。
- Waveshare 示例用于硬件探针，不直接作为 SDK 架构分层样板。

## 本机文件调查

已按“优先寻找本机”检查：

```text
/home/howtion/桌面/esp/waveshare_demo.zip
```

该 zip 不是当前文档对应的 ESP32-S3-Touch-LCD-2 示例包。它包含 `ESP-IDF-v5.3.2`，示例名有 `AXP2101`、`PCF85063`、`I2SCodec`，并带 AMOLED 1.8 固件；与当前文档里的 `01_sd_card_test` 到 `06_lvgl_example` 不匹配。

当前文档对应包名为：

```text
ESP32-S3-Touch-LCD-2-Demo.zip
```

本机未找到完全匹配副本后，才使用 Waveshare 文档链接下载到：

```text
_downloads/waveshare/ESP32-S3-Touch-LCD-2-Demo.zip
```

## 构建顺序

推荐接力构建顺序：

1. `06_lvgl_example`：先确认 ST7789T3、CST816D、LVGL tick/flush 基线。
2. `01_sd_card_test`：确认 SD 卡挂载，后续 Live2D 资源加载会用到。
3. `02_lvgl_qmi8658`：确认 I2C 传感器链路。
4. `03_lvgl_brightness` 与 `04_lvgl_battery`：补齐背光和电池服务。
5. `05_lvgl_camera`：摄像头会占 PSRAM/带宽，建议放在 Live2D 基线之后单独测。

构建环境：

```bash
. scripts/esp-idf/export.sh
idf.py --version
idf.py set-target esp32s3
idf.py build
```

## 已验证构建

主 SDK host baseline 已通过：

```bash
cd openlive2dsdk
cmake --preset linux-x86_64-lvgl_headless
cmake --build --preset linux-x86_64-lvgl_headless
```

Waveshare 示例包内已验证：

| 示例 | 产物 | 结果 |
| --- | --- | --- |
| `06_lvgl_example` | `build/lvgl_example.bin` | 成功，`0x95480`，app 分区剩余 `0x6ab80` |
| `01_sd_card_test` | `build/sd_card.bin` | 成功，`0x4b7a0`，app 分区剩余 `0xb4860` |
| `02_lvgl_qmi8658` | `build/lvgl_example.bin` | 成功，`0x75b30`，app 分区剩余 `0x8a4d0` |
| `03_lvgl_brightness` | `build/lvgl_example.bin` | 成功，`0x74f10`，app 分区剩余 `0x8b0f0` |
| `04_lvgl_battery` | `build/lvgl_example.bin` | 成功，`0x7ba30`，app 分区剩余 `0x845d0` |
| `05_lvgl_camera` | `build/lvgl_example.bin` | 成功，`0x88000`，app 分区剩余 `0x78000` |

组件解析结果：

| 示例范围 | ESP-IDF managed components |
| --- | --- |
| `02_lvgl_qmi8658`、`03_lvgl_brightness`、`04_lvgl_battery`、`06_lvgl_example` | `lvgl/lvgl ~8.4.0`，`espressif/esp_lcd_touch_cst816s ^1.0.3`，传递依赖 `espressif/esp_lcd_touch 1.1.2` |
| `05_lvgl_camera` | 以上组件，加 `espressif/esp32-camera ^2.0.15` |
| `01_sd_card_test` | 无 managed component manifest，使用 ESP-IDF 内置 SD/MMC、FATFS、VFS、SPI/GPIO 组件 |

注意：`01_sd_card_test` 示例生成的 flash 命令里仍是 `--flash_size 2MB`，与本板 16 MB Flash 不一致；`06_lvgl_example` 和 `05_lvgl_camera` 已生成 `--flash_size 16MB`。正式作为 SDK 板级配置时需要统一 flash size。

## SDK ATRI 触摸示例

新增示例：

```text
openlive2dsdk/examples/esp32s3_touch_lcd_2_atri
```

分层：

| 路径 | 责任 |
| --- | --- |
| `ports/esp-idf/components/openlive2d_core` | 把 `common/core/purism` 包成 ESP-IDF component |
| `ports/esp-idf/components/openlive2d_renderer_lvgl` | 把 `common/renderers/lvgl` 包成 ESP-IDF component |
| `boards/esp32s3-touch-lcd-2/esp-idf/components/openlive2d_board_touch_lcd_2` | ST7789T3、CST816D、LVGL tick/task/flush、背光 |
| `examples/esp32s3_touch_lcd_2_atri/main` | ATRI 资源嵌入、Live2D model 初始化、渲染循环、触摸到参数映射 |

触摸已经接入，不是空壳：

- 板级组件用 `esp_lcd_touch_cst816s` 初始化 CST816D。
- LVGL 注册 pointer input device，触摸坐标进入 LVGL input 系统。
- `openlive2d_board_touch_lcd_2_get_touch()` 暴露最新触摸状态。
- 示例把触摸坐标平滑映射到 `ParamAngleX`、`ParamAngleY`、`ParamBodyAngleX`、`ParamEyeBallX`、`ParamEyeBallY`，用于手指拖动时控制 ATRI 视线/头部方向。

构建命令：

```bash
cd openlive2dsdk
. scripts/esp-idf/export.sh
cd examples/esp32s3_touch_lcd_2_atri
idf.py fullclean
rm -f sdkconfig
idf.py set-target esp32s3 build
```

已验证结果：

```text
构建成功
IDF_PATH: openlive2dsdk/third_party/esp-idf
ESP-IDF: v5.5.4
目标芯片: esp32s3
固件: build/openlive2d_esp32s3_touch_lcd_2_atri.bin
固件大小: 0x1b27c0
factory app 分区: 0x400000
剩余 app 分区空间: 0x24d840
```

该示例带独立 `partitions.csv`，因为内嵌 ATRI `.moc3` 和 512 `RGB565 + A8` 纹理后固件超过默认 1MB app 分区。当前认可的 1.0 真机版本使用 `ATRI_lvgl_512`，不是 `ATRI_lvgl_256`，因为 256 贴图和低分辨率 canvas 在 2 寸屏上明显发糊。

ATRI `.moc3` 作为 flash 二进制资源嵌入，但运行时会先复制到满足 `csmAlignofMoc` 对齐要求、且可由 PSRAM-capable heap 分配的缓冲区，再执行 `csmHasMocConsistency()` 和 `csmReviveMocInPlace()`。model memory、canvas、scratch buffer 也走 PSRAM-capable 分配。这样 ESP32-S3 的内存约束留在示例/板级移植层，不改通用 core。

当前默认显示为 ATRI 上半身构图：

```text
ATRI_VIEW_SCALE=1.55
ATRI_VIEW_CENTER_Y=0.68
ATRI_TEXTURE_EDGE=512
canvas=240x320 RGB565
texture_filter=bilinear
background=room_window_240x320.rgb565
edge_aa=bitmap background 下关闭
CPU=240MHz
```

## 1.2 IMU 晃动映射

当前 1.2 版本保留 1.1 的房间背景和上半身构图，重点调了 QMI8658 到 Live2D 参数的手感：

```text
中立点: 第一次有效 QMI8658 angle_x / angle_y
imu_x: (angle_y - neutral_y) / 6
imu_y: -(angle_x - neutral_x) / 6
范围: clamp 到 -1..1
平滑: x/y 0.40，gyro_z 0.28
```

参数映射：

```text
ParamAngleX = touch_x * 30 + imu_x * 48
ParamAngleY = -touch_y * 24 - imu_y * 36
ParamBodyAngleX = touch_x * 10 + imu_x * 72 + gyro_z * 0.30 - imu_y * 45
ParamEyeBallX = touch_x + imu_x * 0.20
ParamEyeBallY = -touch_y - imu_y * 0.16
```

说明：

- 上下方向已经反向修正，板子上/下倾斜和画面方向一致。
- 当前 1.4 使用约 `3.5` 度相对中立姿态就能把输入打到满幅，比早期 `/6` 更灵敏，适合手持倾斜交互。
- 目标值可能超过模型参数范围，最终会按 Cubism Core 给出的 min/max clamp，这是有意的。

烧录状态：

```text
已通过 /dev/ttyACM0 烧录成功。
芯片识别为 ESP32-S3 QFN56 rev v0.2。
PSRAM 识别为 8MB。
Flash 识别为 16MB。
USB 模式为 USB-Serial/JTAG。
MAC: 80:b5:4e:d9:2a:00。
烧录命令使用 --flash_size 16MB，写入 bootloader、partition table 和 app image。
```

运行状态：

```text
openlive2d_board: initialize SPI LCD bus
openlive2d_board: initialize CST816D/CST816S touch over I2C
CST816S: IC id: 182
cpu_start: cpu freq: 240000000 Hz
openlive2d_atri: ATRI assets: moc=492928 rgb565=524288 a8=262144
openlive2d_atri: MOC consistency passed
Sakura2D Purism Core version 1.0.1 (compat 6.0.1)
openlive2d_atri: MOC revived
openlive2d_atri: model memory size=138720
openlive2d_atri: model initialized
openlive2d_atri: canvas buffers allocated
openlive2d_atri: core0 LCD submit task ready
openlive2d_atri: core1 LVGL render path ready
openlive2d_atri: ATRI runtime ready
openlive2d_atri: initial render complete
main_task: Returned from app_main()
```

当前 1.4 任务分工：

```text
core0: qmi8658 IMU 采样、touch_poll CST816 采样、atri_lcd_cpu0 屏幕提交
core1: openlive2d_lvgl、模型参数/动作更新、RGB565 软件渲染、byte-swap
IMU 倾斜满幅: 相对中立姿态约 3.5 度
摇晃触发阈值: normalized imu_y 约 0.34
触摸随机动作: talk / nod / wave / shy / raise_left_hand / raise_right_hand / raise_both_hands
```

Core 使用图：

```text
core0 / PRO CPU                         core1 / APP CPU
-------------------------------         ---------------------------------
main_task 初始化                        openlive2d_lvgl 定时任务
qmi8658 IMU 后台采样                    触摸/IMU/动作参数计算
touch_poll 触摸后台采样                 csmUpdateModel
atri_lcd_cpu0 屏幕提交队列              RGB565+A8 软件渲染
SPI DMA 事务归属                        RGB565 全帧 byte-swap
```

当前认可版本的性能日志：

```text
openlive2d_atri: perf frames=30 total_avg=258264 us model_avg=17358 us draw_avg=229402 us finish_avg=8 us swap_avg=11358 us submit_queue_avg=120 us imu_samples=439 ...
```

LCD 提交已经从 core1 渲染路径解耦到 core0 队列任务。板级 SPI bus 仍使用 `SPI_DMA_CH_AUTO` 初始化，core0 任务调用 `esp_lcd_panel_draw_bitmap()` 提交 RGB565 全帧。当前 `submit_queue_avg` 约 `0.12 ms/frame`，表示 core1 投递队列的开销，不是完整 SPI DMA 传输耗时。慢主要仍在 CPU 软件 rasterizer 和全帧 RGB565 byte-swap。

当前拖慢速度的主因：

```text
model update       约  17.4 ms
software raster    约 229.4 ms  <-- 最大瓶颈
byte-swap          约  11.4 ms
submit queue       约   0.12 ms
```

当前渲染周期为 `300ms`。这是按真实板上约 `258ms/frame` 的软件渲染吞吐设置的；继续用旧的 `66ms` 目标会让 core1 追赶过期帧并触发 IDLE1 task watchdog。

当前示例需要 `CONFIG_ESP_MAIN_TASK_STACK_SIZE=16384`。默认主任务栈可以跑到板级和触摸初始化，但在 Live2D MOC/model 初始化阶段会崩溃。增大主任务栈后，串口监视 18 秒内未再出现 panic。最新烧录版本已经切换为对齐 PSRAM 副本上做 MOC consistency check，串口验证同样完成 MOC revive、model init 和 canvas 分配。

示例层带触摸事件日志，按下和松开时会输出。当前已在真实板子上捕获到触摸坐标：

```text
openlive2d_atri: touch press x=49 y=101
openlive2d_atri: touch release
openlive2d_atri: touch press x=238 y=25
openlive2d_atri: touch release
openlive2d_atri: touch press x=164 y=218
openlive2d_atri: touch release
openlive2d_atri: touch press x=57 y=122
openlive2d_atri: touch release
```

板级组件已迁移到 `esp_lcd_touch_get_data()` 读取触摸点，不再使用已废弃的 `esp_lcd_touch_get_coordinates()`。
