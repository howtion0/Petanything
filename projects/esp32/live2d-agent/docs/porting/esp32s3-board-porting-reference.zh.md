# ESP32-S3 新板移植参考

本文记录将 OpenLive2D SDK 移植到一块新的 ESP32-S3 系列板子的推荐流程。目标是下次拿到一块新板时，按本文顺序阅读硬件资料、建立板级组件、接入例程、验证显示和交互，尽量一次改通。

本文基于两个实机移植经验：

- `boards/esp32s3-touch-lcd-2`：已有 ESP32-S3 触摸 LCD 参考板。
- `boards/esp32s3-touch-amoled-1-8`：Waveshare ESP32-S3-Touch-AMOLED-1.8。V2 是 CO5300 QSPI AMOLED、CST816 触摸、QMI8658 IMU；V1 参考为 SH8601 + FT3168。

## 基本原则

不要把新硬件逻辑塞进 SDK core 或通用 renderer。

推荐边界如下：

```text
common/core/                 模型更新、参数、MOC 生命周期，不放板级代码
common/renderers/            通用软件渲染器，例如 RGB565 + A8，不放 GPIO/I2C/SPI
ports/esp-idf/components/    SDK 在 ESP-IDF 下的通用组件封装
boards/<board>/              板级配置、板级 ESP-IDF 组件、显示/触摸/IMU/背光
examples/<board>_<model>/    模型资产、任务编排、交互规则、画布策略
```

移植时优先复用 SDK 已有 ESP32-S3 例程的模型更新和交互规则。新板通常只应该替换外设层、分辨率、画布策略和提交路径。

## 第一步：读硬件资料

先把硬件信息整理成表格。没有这些信息不要开始写代码。

必填项：

```text
芯片型号          ESP32-S3 具体模组，Flash/PSRAM 容量
屏幕控制器        ST7789 / SH8601 / CO5300 / 其他
屏幕接口          SPI / QSPI / RGB / MIPI 类封装
物理分辨率        例如 368x448
像素格式          RGB565 / RGB888 / 控制器实际接收格式
触摸芯片          CST816 / FT3168 / GT911 / 无触摸
IMU               QMI8658 / MPU6050 / 无 IMU
电源复位          GPIO 直连或 IO expander
背光              GPIO / LEDC PWM / AMOLED 亮度命令
引脚              LCD、I2C、触摸中断、复位、背光、SD 卡冲突
```

本次 AMOLED 1.8 的关键硬件事实：

```text
LCD: CO5300 QSPI AMOLED, physical 368x448
LCD QSPI: CS GPIO12, PCLK GPIO11, DATA0..3 GPIO4..7
Touch: CST816 over I2C, address 0x15
IMU: QMI8658 over I2C, address 0x6B
I2C: SCL GPIO14, SDA GPIO15
Power/reset: V2 display/touch path does not depend on the V1 IO expander reset flow
PSRAM: 8MB
```

V1 参考：SH8601-class QSPI AMOLED、FT3168 touch `0x38`、IO expander `0x20`。

## 第二步：建 board profile

新增目录：

```text
boards/<board-name>/
  README.md
  board.config.md
  esp-idf/components/<board-component>/
  variants/<renderer-or-display-backend>/
```

`README.md` 写硬件摘要和用途。`board.config.md` 写默认分辨率、像素格式、renderer、依赖组件和内存预期。`boards/README.md` 加一行索引。

Board profile 只描述板子，不承担运行时逻辑。运行时逻辑放到 `esp-idf/components/<board-component>`。

## 第三步：建板级 ESP-IDF 组件

建议组件接口保持小而稳定：

```c
esp_err_t openlive2d_board_<name>_init(void);
bool openlive2d_board_lvgl_lock(int timeout_ms);
void openlive2d_board_lvgl_unlock(void);
OpenLive2DBoardTouchState openlive2d_board_<name>_get_touch(void);
OpenLive2DBoardImuState openlive2d_board_<name>_get_imu(void);
void openlive2d_board_<name>_set_brightness(uint8_t level);
esp_err_t openlive2d_board_<name>_draw_rgb565(
    int x_start, int y_start, int x_end, int y_end, const uint16_t* pixels);
```

板级组件负责：

- GPIO/I2C/SPI/QSPI/RGB 总线初始化。
- 屏幕控制器初始化。
- 背光或 AMOLED 亮度。
- 触摸采样，缓存为最新状态。
- IMU 采样，缓存为最新状态。
- LCD framebuffer 提交。
- LVGL tick 和 `lv_timer_handler()` 所在任务。

板级组件不负责：

- MOC 解析。
- 模型参数规则。
- Live2D draw order。
- texture 解码。
- 具体角色动作。

## 第四步：显示先跑通纯 framebuffer

先不要上 Live2D。显示链路必须按以下顺序验证：

1. 控制器初始化成功。
2. 纯色满屏。
3. 彩条或棋盘格，确认行列和字节序。
4. 小块局刷，确认窗口坐标。
5. 全帧提交，确认 DMA 不报错。
6. 再接入 SDK renderer 输出。

ESP32-S3 上最常见的问题不是模型，而是 LCD DMA 生命周期。

### DMA buffer 生命周期

`esp_lcd_panel_draw_bitmap()` 在 SPI/QSPI 场景下可能只是排队传输。函数返回不代表 DMA 已经读完你的 color buffer。必须用 `on_color_trans_done` 回调确认传输完成后，才能复用 buffer。

错误写法：

```c
memcpy(flush_buf, src, len);
esp_lcd_panel_draw_bitmap(panel, x0, y0, x1, y1, flush_buf);
memcpy(flush_buf, next_src, len); // 可能覆盖仍在 DMA 读取的数据
```

正确做法：

```c
static bool lcd_done_cb(esp_lcd_panel_io_handle_t io,
                        esp_lcd_panel_io_event_data_t* data,
                        void* user_ctx)
{
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(done_sem, &woken);
    return woken == pdTRUE;
}

memcpy(flush_buf, src, len);
ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel, x0, y0, x1, y1, flush_buf));
xSemaphoreTake(done_sem, pdMS_TO_TICKS(1000));
```

为了兼顾速度和安全，推荐双 DMA buffer：

```text
buffer 0 submit row chunk N
buffer 1 submit row chunk N+1
等待一个 done
复用已完成的 buffer
```

本次 AMOLED 条纹问题就是单个内部 DMA buffer 被过早复用导致的。修复点在板级 `draw_rgb565()`，而不是 renderer。

### PSRAM 和 DMA

大 framebuffer 可以放 PSRAM。SPI/QSPI DMA flush buffer 应放 internal DMA-capable memory：

```c
heap_caps_malloc(size, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT);
```

不要把整帧 PSRAM framebuffer 直接丢给 QSPI panel IO，ESP-IDF 可能需要分配内部私有 TX buffer，导致：

```text
spi_master: Failed to allocate priv TX buffer
panel_io_spi_tx_color: spi transmit color failed
```

解决办法是按若干行分块复制到 internal DMA buffer 后提交。

### 区域对齐

部分屏控要求偶数边界或特定窗口对齐。出现局部乱码、边缘脏块、条纹时，检查：

- `x_start/y_start/x_end/y_end` 是否满足控制器要求。
- QSPI/SPI `max_transfer_sz` 是否匹配分块大小。
- `bits_per_pixel` 是否和实际提交格式一致。
- `data_endian` 和 `LV_COLOR_16_SWAP` 是否重复交换。

## 第五步：像素格式策略

SDK 的 ESP32-S3 优化路径推荐保留：

```text
texture_00.rgb565 + texture_00.a8
OpenLive2DLVGLTexture.format = OPENLIVE2D_LVGL_TEXTURE_RGB565_A8
canvas = RGB565
```

不要轻易改成 RGBA8888。ESP32-S3 软件渲染的瓶颈主要是三角填充和纹理采样，RGBA8888 会增加内存带宽和容量压力。

RGB565 字节序要一次性定义清楚：

```text
LV_COLOR_16_SWAP=y 时，例程提交前可 byte swap。
panel data_endian=LCD_RGB_DATA_ENDIAN_BIG 时，确认是否还需要 swap。
```

判断方法：

- 全屏红/绿/蓝错位：RGB/BGR 或 565 bit layout 错。
- 画面有内容但颜色怪：字节序或 `LV_COLOR_16_SWAP` 错。
- 全屏条纹：更可能是 DMA buffer 生命周期、stride、窗口宽度，而不是颜色。

## 第六步：触摸和 IMU

触摸和 IMU 不要在渲染任务里直接阻塞 I2C。推荐做法：

```text
CPU0 touch task: 周期读取触摸，缓存最新 state
CPU0 imu task: 周期读取 IMU，缓存最新 state
render task: 只读取缓存，不访问 I2C
```

缓存用 `portMUX_TYPE` 或 mutex 保护，结构体小的话直接临界区复制。

触摸坐标必须在板级完成旋转和裁剪。例程应只看到“逻辑屏幕坐标”。例如物理屏是 `368x448`，逻辑横屏是 `448x368`：

```c
logical_x = (logical_width - 1) - physical_y;
logical_y = physical_x;
```

这样例程里的交互规则不需要知道屏幕是否横放。

IMU 规则也建议继承已有 SDK 例程：

- 触摸按下时触摸优先，IMU 权重降为 0。
- 未触摸时 IMU 驱动头部、身体、眼球。
- 抖动动作做阈值、方向交替和 cooldown，避免误触发。

## 第七步：CPU 任务分工

ESP32-S3 双核建议：

```text
CPU0:
  main_task
  I2C touch poll
  I2C IMU poll
  LVGL tick / lv_timer_handler
  LCD submit / SPI-QSPI DMA queue

CPU1:
  Live2D model update
  action update
  software renderer draw
```

不要让 `lv_timer_create()` 直接承载 Live2D 渲染，除非你明确知道 LVGL task 固定在哪个核。否则很容易变成：

```text
LVGL handler + Live2D render 都在 CPU1
```

推荐例程自己创建 `atri_render_cpu1`：

```c
xTaskCreatePinnedToCore(render_task, "atri_render_cpu1", stack, ctx, prio, NULL, 1);
```

渲染任务每帧后必须留出 CPU1 idle 时间，否则会触发 task watchdog：

```c
xTaskDelayUntil(&wake, pdMS_TO_TICKS(render_period_ms));
vTaskDelay(pdMS_TO_TICKS(10)); // 给 idle 和系统任务喘息
```

不要第一选择关闭 WDT。WDT 报警说明任务分工或 render period 不合理。只有在明确设计允许 CPU1 长时间满载时，才考虑调整 WDT 策略。

## 第八步：画布尺寸和屏幕方向

不要把屏幕物理分辨率等同于 Live2D 渲染分辨率。ESP32-S3 软件 renderer 的成本近似随像素数增长。

本次 AMOLED 1.8 的实测：

```text
竖屏全分辨率 368x448: 约 525 ms/frame
横屏半分辨率 224x184 后 2x 放大到 448x368: 约 160 ms/frame
```

因此新板建议按以下顺序试：

1. 先用物理分辨率全帧验证显示清晰。
2. 若帧率不足，降低内部 render canvas。
3. 用整数倍放大优先，例如 1/2 render 后 2x nearest 放大。
4. 模型细节需要更好时，再尝试 3/4 render canvas。
5. 横屏/竖屏优先在板级做逻辑坐标抽象，例程只面对逻辑屏幕。

画布策略示例：

```text
physical panel: 368x448
logical screen: 448x368 landscape
render canvas: 224x184
display canvas: 448x368
panel submit: board rotates display canvas to physical 368x448
```

## 第九步：例程接入顺序

从已有 ESP32-S3 例程复制一个最接近的例程，然后替换：

```text
CMakeLists.txt                 添加新 board component
main/CMakeLists.txt            嵌入新模型和纹理资产
main/main.c                    include 新 board header
sdkconfig.defaults             Flash/PSRAM/LVGL/partition 配置
partitions.csv                 确认 app 分区足够
README.md                      写清硬件和构建方法
```

建议先保留原交互规则：

- tap action。
- IMU head/body/eye 参数映射。
- shake action。
- RGB565 + A8 texture。
- PSRAM canvas。

先改显示尺寸、坐标和提交路径。不要同时改模型、动作、renderer 和外设，否则很难定位问题。

## 第十步：验证清单

每次移植至少跑完以下检查：

```text
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyACM0 flash
idf.py -p /dev/ttyACM0 monitor
```

串口日志应确认：

```text
PSRAM detected and tested OK
LCD panel create success
touch task started or known optional failure
IMU ready or known optional disabled
MOC consistency passed
model initialized
canvas buffers allocated
initial render complete
```

重点看错误：

```text
Failed to allocate priv TX buffer     LCD 提交太大或 DMA buffer 错
panel draw chunk timeout              on_color_trans_done 没回来，IO 配置或队列错
task_wdt IDLE1                        CPU1 渲染任务太满
Guru Meditation / LoadProhibited      framebuffer 生命周期或指针越界
触摸坐标超范围                         旋转/裁剪错
画面条纹                               DMA buffer 复用、stride、窗口坐标错
颜色错乱                               RGB/BGR、endian、LV_COLOR_16_SWAP 错
```

性能日志建议包含：

```text
total_avg
model_avg
draw_avg
finish_avg
swap_avg
submit_queue_avg
imu_samples
```

这样可以判断瓶颈：

```text
draw_avg 高          软件 renderer 像素数或模型三角太多
swap_avg 高          旋转/放大/字节序转换耗时
submit_queue 高      LCD DMA 队列堵塞
model_avg 高         MOC 解算复杂，需蒸馏模型
```

## 常见决策

### 要不要蒸馏模型

如果 `model_avg` 很高，优先蒸馏模型或减少参数/网格复杂度。如果 `draw_avg` 很高，优先降低 render canvas 或减少 overdraw。

本次 ATRI 半分辨率后 `draw_avg` 仍约 120 ms，说明主要瓶颈是软件三角填充。继续蒸馏模型会有帮助，但降低 render canvas 收益更直接。

### 要不要横屏

横屏适合以下情况：

- 物理屏竖向很长，但模型在竖屏中占比不自然。
- 用户交互更像桌面摆件或横向设备。
- 半分辨率渲染后 2x 放大仍能接受。

横屏最好由板级提供逻辑坐标。例程不应该到处写 `physical_x/physical_y`。

### 要不要用 24bit

如果屏控原工程使用 RGB888/24bit，而 SDK 路径要求 RGB565 + A8，先保留 SDK 内部 RGB565 + A8。必要时只在板级提交阶段把 RGB565 转 RGB888。

不要把 texture 和 renderer 全部改成 24bit，除非确认内存和性能足够。

### 要不要直接复用厂商 LVGL DisplayManager

可以参考厂商初始化命令、引脚、电源顺序和 flush buffer 策略，但不要把完整 UI manager 搬进 SDK。SDK 板级组件只需要提供稳定 framebuffer submit、touch、IMU、brightness。

## 推荐文件模板

新增板子时至少准备：

```text
boards/<board>/
  README.md
  board.config.md
  esp-idf/components/<board_component>/
    CMakeLists.txt
    include/<board_component>.h
    src/<board_component>.c
    README.md
  variants/lvgl_esp_lcd/README.md

examples/<board>_<model>/
  CMakeLists.txt
  partitions.csv
  sdkconfig.defaults
  main/
    CMakeLists.txt
    idf_component.yml
    main.c
    assets/
```

## 一次改通的工作顺序

推荐严格按这个顺序提交和验证：

1. 建 board profile 和空组件，能被 CMake 找到。
2. I2C + 电源/复位初始化，确认外设地址。
3. LCD 纯色满屏，确认 DMA buffer 生命周期。
4. 触摸轮询，确认逻辑坐标。
5. IMU 轮询，确认缓存状态。
6. 移植已有 ESP32-S3 例程，先用最小 render canvas。
7. 接入 RGB565 + A8 texture。
8. 加背景缩放，不用纯色背景做最终效果。
9. 调 CPU0/CPU1 分工。
10. 调 render period、view scale、view center。
11. 长时间 monitor，看 WDT、timeout、内存和帧耗时。

只要显示链路和任务分工先稳住，后续换模型、调尺寸、蒸馏资产都会简单很多。
