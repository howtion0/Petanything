# live2desp32agent 接力文档

日期：2026-07-04

当前仓库状态：

```text
branch: main
HEAD: main, V2 BLE/WiFi gateway coexistence in progress
tag: next release should use a V2 suffix, for example v1.4.2-v2
remote: git@github.com:howtion0/live2desp32agent.git
firmware baseline before this document: clean
current uncommitted changes: V2 BLE/WiFi gateway coexistence and documentation
```

## 当前结论

当前 V1 可用基线是 `v0.1`。当前开发目标是 Waveshare ESP32-S3-Touch-AMOLED-1.8 V2：

- ESP32-S3-Touch-AMOLED-1.8 V2 上运行 ATRI Live2D。
- 背景固定，人物局部刷新。
- 四个 ATRI voice WAV 已转换并嵌入 flash。
- ES8311/I2S 音频播放可用。
- 触摸、IMU、点击动作、摇动动作基础功能可用。

目前主要瓶颈是 CPU1 上的 Live2D 软件渲染，不是 LCD 刷屏，也不是音频。

当前不建议继续做低质量纹理采样/强行降面数优化，因为已经实测会显著损害人物清晰度。

## 硬件和任务分工

硬件：

```text
Board: Waveshare ESP32-S3-Touch-AMOLED-1.8 V2
MCU: ESP32-S3, 240 MHz, dual core
PSRAM: 8 MB, 80 MHz
Flash: 16 MB
Display: CO5300 QSPI AMOLED, physical 368x448
Logical LCD: 448x368 landscape
Touch: CST816 over I2C
IMU: QMI8658 over I2C
Audio codec: ES8311 over I2S
```

V1 硬件不要从文档中删除：V1 是 `SH8601 + FT3168`，2026-05-30 之后 Waveshare 切换为 V2 出货，V2 是 `CO5300 + CST816`。GitHub 后续提交、tag、release 名称必须带 V2 后缀。

当前 V2 固件要求 BLE 与 WiFi/MQTT gateway 都存在；GUI 选择 BLE 时 BLE 连接会暂停 WiFi 重连，BLE 断开后恢复 WiFi 连接。通信层不得再通过暂停 IMU、改触摸轮询或改 I2C timeout 来规避问题，触摸/IMU/显示只在板级硬件层维护。

2026-07-04 追加：WiFi/MQTT gateway 延迟到首帧渲染后启动，NimBLE host 动态内存放到 PSRAM。音频流稳定性优先从 PC sender 背压处理：START 后等 ACK，再按 `free/fill/received/read` 发 DATA，END 后等 drain ACK。

当前任务大致分布：

```text
CPU1:
  Live2D render task
  model update
  parameter update
  software draw

CPU0:
  LCD submit task
  audio flash playback task
  touch polling task
  IMU polling task
  LVGL task/tick
  board peripheral work
```

CPU0 和 CPU1 是并行执行的，但会共享 PSRAM、Flash/cache、内部 SRAM 和外设 DMA 总线。CPU1 已经很忙，后续 BLE 动作命令不能直接在 CPU0 改 Live2D model，必须投递给 CPU1 渲染循环处理。

## 当前性能数据

`v0.1` 回滚验证后的硬件日志大致如下：

```text
frame total average: 165-167 ms/frame
FPS: about 6
model_avg: 17-19 ms
draw_avg: 136-137 ms
swap_avg: about 11 ms
LCD submit avg: 18-26 ms
CPU1 render estimate: 86-87%
CPU0 LCD estimate: 10-13%
SRAM free: about 233 KB
SRAM min free: about 222 KB
SRAM largest block: about 180 KB
PSRAM free: about 6.746 MB
PSRAM largest block: about 6.684 MB
```

解释：

- `draw_avg` 是当前最大的耗时，主要是 Live2D 软件渲染。
- LCD 局部刷新已经降到 20ms 左右，不是主瓶颈。
- CPU0 还有余量，适合放 BLE 接收和音频生产/消费模型。
- 内部 SRAM 不算多，打开 BLE 后会更紧，后续大 buffer 必须放 PSRAM。

## 内存和 DMA 现状

内存用途：

```text
Flash:
  app code
  moc3
  texture RGB565/A8
  background
  embedded voice raw assets

PSRAM:
  Live2D moc/model runtime memory
  render_canvas
  display_canvas
  scratch
  background cache
  future BLE voice ring buffer

Internal SRAM:
  task stacks
  FreeRTOS queues/semaphores
  driver objects
  LCD DMA buffers
  I2S driver/DMA buffers
  small hot state
```

LCD DMA：

```c
#define BOARD_LCD_DMA_ROWS 16
#define BOARD_LCD_DMA_BUFFER_COUNT 2
```

每个 LCD DMA buffer：

```text
448 * 16 * 2 bytes = 14336 bytes
```

两个 buffer 合计约 `28 KB` 内部 DMA SRAM。流程是 CPU0 从 PSRAM display canvas 取局部矩形，旋转/重排到内部 DMA buffer，然后 SPI/QSPI DMA 发给屏幕。

I2S：

- 当前 `audio_tone` 使用 ESP-IDF I2S std driver。
- 应用层每次最多写 `2048 bytes`。
- I2S DMA buffer/descriptor 由 driver 内部管理。
- I2S DMA 负责把小块 PCM 搬到 ES8311，不需要 CPU 按 sample 推。

ESP32-S3 GDMA 资源总体足够。当前主要占用：

```text
SPI/LCD TX DMA: 1
I2S TX DMA: 1
```

真正风险不是 DMA 通道数量，而是 CPU、PSRAM、Flash/cache、内部 SRAM 总线抢占。

## 已完成的音频工作

源文件在工作区根目录曾有：

```text
ATR_b102_015.wav
ATR_b102_016.wav
ATR_b102_017.wav
ATR_b102_018.wav
```

已转换为：

```text
main/assets/atri_voice_015_16k_s16le_stereo.raw
main/assets/atri_voice_016_16k_s16le_stereo.raw
main/assets/atri_voice_017_16k_s16le_stereo.raw
main/assets/atri_voice_018_16k_s16le_stereo.raw
```

格式：

```text
16 kHz
s16le
stereo
raw PCM
```

当前播放路径：

```text
flash raw voice
  -> audio task on CPU0
  -> i2s_channel_write() chunks
  -> I2S DMA
  -> ES8311
  -> speaker
```

因为扬声器音质较差，后续 BLE voice 不需要追求高码率。推荐改成 `16kHz mono s16le`，ESP32 播放时复制成 stereo；如果 BLE 吞吐仍不稳，可降到 `8kHz mono s16le`，ESP32 端重复采样到 16kHz。

码率对比：

```text
16k stereo s16le: 64 KB/s
16k mono s16le: 32 KB/s
8k mono s16le: 16 KB/s
```

## 已完成的显示/刷新工作

`v0.1` 已经把背景固定化，并实现人物局部刷新。

当前刷新思路：

```text
background: 初始化时完整画一次
Live2D character: 每帧只提交动态人物窗口
dirty rect: 当前人物窗口与上一帧窗口取并集
LCD submit: CPU0 task 负责提交
render: CPU1 task 负责软件渲染
```

屏幕驱动中 `openlive2d_board_touch_amoled_1_8_draw_rgb565()` 已支持非全屏矩形，逻辑横屏坐标会映射到 CO5300 物理竖屏坐标。V1 的 SH8601 说明保留在 board 文档中。

注意：如果 IMU 让人物窗口左右移动，dirty rect 会扩大。窗口大幅移动时，LCD 提交面积会变大，但实测主瓶颈仍然是 Live2D draw。

## 已经尝试并回滚的优化

以下实验已经测试过，不建议按原方式继续：

1. 纹理 nearest sampling + RGB565 fast path

```text
性能: about 132.7 ms/frame, about 7.5 FPS
draw_avg: about 105.5 ms
问题: 画质太糊，人物不可用
状态: 回滚
```

2. bilinear fast path

```text
性能: 约 6.7 FPS，有改善但不大
问题: 画质仍不满意
状态: 回滚
```

3. 全局 mesh/triangle 简化

```text
优化内容: 跳过低 opacity / 小面积三角形
性能: 约 7 FPS
问题: 脸部明显变差，整张脸不清楚
状态: 回滚
```

4. 头部保护、身体简化

```text
目标: 头部正常渲染，身体降质量
结果: 收益不明显或更差
状态: 回滚
```

5. IMU 输入优化实验

```text
尝试内容:
  启动均值校准
  deadzone
  慢速低通
  IMU 驱动头/眼/身体
  限制 shake 误触发

问题:
  左右滚时输入容易饱和
  体验不如原版
  用户要求回滚

状态:
  已回滚到 v0.1
```

6. LVGL 管理刷新 + DMA flush 实验

```text
尝试内容:
  board 侧注册 LVGL display driver
  LVGL draw buffer 使用 internal DMA SRAM
  flush_cb 内部仍调用 openlive2d_board_touch_amoled_1_8_draw_rgb565()
  即最终仍然走 SPI/QSPI DMA 到屏幕
  main 侧创建全屏 lv_img，Live2D 写 display_canvas[0]
  每帧只 lv_obj_invalidate_area() dirty rect，并同步 lv_refr_now()

结果:
  draw_avg 仍约 136 ms，没有改善 Live2D 软件渲染
  submit_queue_avg 增到约 102 ms
  total_avg 增到约 266 ms/frame
  SRAM free 从约 233 KB 降到约 208 KB
  app bin 从约 0x2c6aa0 增到约 0x2dbcb0

原因:
  LVGL 路线虽然仍可用 DMA，但多了一层 lv_img 绘制到 LVGL draw buffer 的拷贝/调度
  主要瓶颈 Live2D draw 不变，LCD 提交反而更慢

状态:
  已回滚到 v0.1 原 LCD queue 路径
  设备已重新烧录回原路径
```

## 当前 IMU 状态

当前 IMU 基线逻辑仍然较粗糙：

- QMI8658 task 每 20ms 读取一次。
- 驱动层用 accelerometer 算 `angle_x_deg` / `angle_y_deg`。
- 应用层用这些角度做人物窗口偏移和 shake 检测。

风险点：

- 设备不同摆放姿态下，`angle_y` 可能接近非线性区域。
- 左右滚动时可能快速饱和。
- shake 检测目前比较敏感。

如果后续继续优化 IMU，不建议直接调人物参数。应该先做 IMU 原始数据调试页或串口日志，记录：

```text
acc_x_g, acc_y_g, acc_z_g
gyro_x_dps, gyro_y_dps, gyro_z_dps
angle_x_deg, angle_y_deg, angle_z_deg
sample_count
```

先确认板子安装方向和轴映射，再接回动作/视角参数。

## BLE/APK 方向可行性

用户希望后续写一个 Android APK，通过蓝牙给 ESP32：

- 发送 voice，让 ESP32 播放。
- 发送动作指令，让 Live2D 执行动作。

ESP32 侧可行，推荐先做 BLE GATT peripheral，不急着做 APK。

建议 BLE service：

```text
Device name: Live2D-ATRI

Service:
  cmd characteristic:
    write ASCII action name or small enum

  audio characteristic:
    write binary audio packet
```

动作协议建议：

```text
wave
think
talk
nod
shy
raise_left_hand
raise_right_hand
raise_both_hands
random
```

动作处理必须这样走：

```text
BLE write callback on CPU0/NimBLE
  -> action_queue
  -> CPU1 render loop consumes
  -> start_tap_action()
```

不能在 BLE 回调里直接操作 Live2D model。

## BLE voice 推荐架构

因为扬声器音质不重要，推荐第一版使用：

```text
16kHz mono s16le PCM
```

如果不稳再降为：

```text
8kHz mono s16le PCM
```

推荐生产者消费者模型：

```text
Android BLE write
  -> ESP32 BLE callback
  -> PSRAM audio ring buffer
  -> CPU0 audio task
  -> mono to stereo / 8k to 16k conversion
  -> internal DMA chunk
  -> I2S DMA
  -> ES8311
```

BLE callback 只做轻量工作：

- 校验包头。
- 写入 PSRAM ring buffer。
- 更新 write index。
- notify audio task。

audio task 做：

- 等预缓冲水位。
- 从 ring buffer 读数据。
- 转为 I2S 所需 stereo 16k PCM。
- 分块调用 `i2s_channel_write()`。
- buffer 空时补短静音或停止。

建议 buffer：

```text
PSRAM ring buffer: 128 KB - 512 KB
prebuffer:
  16k mono: 32 KB - 64 KB
  8k mono: 16 KB - 32 KB
I2S chunk: 1024 - 4096 bytes internal/DMA-capable
```

建议 audio packet：

```text
0x01 START
  format
  sample_rate
  total_len optional

0x02 DATA
  sequence_u16
  payload

0x03 END

0x04 CANCEL
```

第一版为了稳定，也可以先做“收完整段到 PSRAM 再播放”。确认 BLE 链路和 Android 端转码正确后，再打开实时 ring buffer 流式播放。

## 建议代码架构

当前 `main/main.c` 已经变大。后续加 BLE 前，建议按职责拆分：

```text
main/
  main.c
  atri_runtime.c
  atri_runtime.h
  atri_actions.c
  atri_actions.h
  atri_audio.c
  atri_audio.h
  atri_remote_ble.c
  atri_remote_ble.h
  atri_protocol.h
  assets/
```

职责：

```text
main.c:
  只负责初始化顺序。

atri_runtime.c:
  Live2D model init、render loop、dirty rect、canvas、参数更新。

atri_actions.c:
  action enum/name mapping、start/apply action。

atri_audio.c:
  ES8311/I2S init、flash clip playback、BLE stream playback、mono/stereo conversion。

atri_remote_ble.c:
  NimBLE GATT server、cmd/audio characteristic、packet parser、queue/ringbuf producer。

atri_protocol.h:
  UUID、packet type、audio format、action enum 等协议常量。
```

原则：

```text
BLE 不碰 Live2D model
BLE 不直接播放 I2S
Live2D 不关心 BLE 来源
Audio 不关心 BLE 来源
大 buffer 进 PSRAM
DMA 小 buffer 进 internal SRAM
跨任务只用 queue / ring buffer / task notify
```

## 后续建议开发顺序

1. 先提交当前 `v0.1` 基线之外的文档改动。
2. 拆出 `atri_actions`，不改行为。
3. 拆出 `atri_audio`，不改行为。
4. 增加 `remote_command_queue`，先用串口/测试 task 模拟动作命令。
5. 启用 NimBLE，验证 BLE 广播和 cmd characteristic。
6. BLE 动作命令接入 action queue。
7. 增加 PSRAM ring buffer。
8. 增加 `16k mono PCM -> 16k stereo PCM` 播放路径。
9. BLE voice 先整段缓存播放。
10. 实测 BLE 吞吐后再做实时流式播放。

## 2026-06-25 远程命令接入进度

本轮已把 BLE command characteristic 从“只打日志”接到轻量协议解析和跨任务 dispatch：

```text
components/remote_protocol:
  解析 ping / wave / speak:<clip> / motion:<motion> / face / look / audio:start / audio:stop

components/remote_dispatch:
  FreeRTOS queue，BLE callback 只入队，不碰 Live2D model 或 I2S

components/remote_wireless:
  BLE write -> remote_protocol_parse_text() -> remote_dispatch_command()

main/main.c:
  render task 每帧最多消费 4 条 remote command
  wave -> 现有 wave tap action
  motion:<action> -> talk/nod/wave/shy/raise_left_hand/raise_right_hand/raise_both_hands/think/random
  speak:<clip> -> 投递给 audio task，clip 支持 ATR_b102_015 或 015 这种短名
```

按用户要求，内置语音已经不再开机自动轮播。音频任务仍会初始化 ES8311/I2S，但只在收到显式 `speak:<clip>` 命令后播放内置 clip。

后续同日补充：新增 BLE audio characteristic，支持 tools Web UI 发送任意音频经 ffmpeg 转出的 `16k mono s16le` PCM。ESP32 端第一版采用整段缓存：

```text
BLE audio characteristic:
  03104c21-e36a-2f97-454c-5a8a2f8f369e

packet:
  0x01 START(total_len, sample_rate=16000, channels=1, format=1)
  0x02 DATA(seq, payload)
  0x03 END
  0x04 CANCEL

storage:
  PSRAM malloc, max 512 KB

playback:
  remote_dispatch_audio_buffer()
  audio task
  audio_tone_play_pcm_s16le_mono_as_stereo()
  I2S/ES8311
```

这不是实时流。下一步如果要实时语音，应该改成 ring buffer + prebuffer 水位，而不是继续整段缓存。

真实联调结果：

```text
BLE MAC:
  3C:DC:75:6F:C2:72

动作命令:
  tools -> motion:think
  ESP32 log:
    remote_wireless: ble cmd type=motion arg0="think"
    openlive2d_atri: remote action think

音频命令:
  tools ffmpeg -> 105600 bytes, 16000 Hz mono s16le
  tools -> BLE audio characteristic
  ESP32 log:
    remote_wireless: audio start bytes=105600
    remote_wireless: audio end bytes=105600 packets=587
    openlive2d_atri: play remote audio bytes=105600 rate=16000 channels=1
    audio_tone: play mono pcm bytes=105600
    audio_tone: mono play done heap_sram=44824 heap_psram=6639492

音频后动作命令:
  tools -> motion:wave
  ESP32 log:
    remote_wireless: ble cmd type=motion arg0="wave"
    openlive2d_atri: remote action wave
```

联调中修复过一个崩溃：

```text
问题:
  audio_tone_play_pcm_s16le_mono_as_stereo() 初版把 2 KB stereo 临时缓冲放在
  atri_audio_cpu0 栈上，播放 remote audio 时触发 stack overflow。

修复:
  将 mono->stereo 写入缓冲改为 audio_tone.c 内静态缓冲
  s_stereo_write_buffer[AUDIO_WRITE_CHUNK_BYTES / 2]

结果:
  同一段 105600 bytes 音频播放完成，不再重启。
```

当前实现和目标架构的对应关系：

```text
BLE/WiFi gateway:
  remote_wireless 当前先实现 BLE command/audio characteristic
  WiFi 已连通但还没有承载音频数据

CPU0 解析:
  NimBLE callback 在 CPU0 host task 内解析 audio packet

生产消费:
  当前是粗粒度生产消费：BLE 收完整段到 PSRAM，END 后把 RemoteAudioBuffer
  投递给 audio task 消费

PSRAM:
  audio buffer 使用 heap_caps_malloc(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)

CPU0 consumer -> I2S:
  atri_audio_cpu0 消费 RemoteAudioBuffer
  audio_tone_play_pcm_s16le_mono_as_stereo()
  i2s_channel_write()
```

本轮接力补充：

```text
BLE advertising:
  advertising payload 只放 flags + complete local name
  scan response 放 128-bit service UUID

原因:
  legacy advertising payload 只有 31 字节，完整设备名和 128-bit UUID
  同时放在 advertising payload 会导致 ble_gap_adv_set_fields rc=4。
```

下一步要做的不是协议再扩，而是把粗粒度 `RemoteAudioBuffer` 换成真正 ring buffer：

```text
BLE/WiFi producer:
  写 PSRAM ring buffer

audio consumer:
  等 low watermark
  分块读 ring buffer
  mono -> stereo
  i2s_channel_write()

异常:
  underflow 补静音或暂停
  overflow 丢弃或 CANCEL stream
```

已验证：

```bash
. scripts/esp-idf/export.sh
idf.py -B build_nogit build
```

构建通过，`live2desp32agent.bin` 约 `0x3769f0`，`0x400000` app 分区剩余约 `0x89610`。

## 常用命令

构建：

```bash
. scripts/esp-idf/export.sh
idf.py -B build_nogit build
```

烧录：

```bash
. scripts/esp-idf/export.sh
idf.py -B build_nogit -p /dev/ttyACM0 flash
```

串口：

```bash
. scripts/esp-idf/export.sh
idf.py -B build_nogit -p /dev/ttyACM0 monitor
```

查看资源：

```text
看日志中的:
  perf frames=...
  sys cpu1_render_est=...
  heap_sram free/min/largest=...
  heap_psram free/min/largest=...
```

## 当前不要踩的坑

- 不要直接恢复之前的 nearest/mesh 简化实验，画质不可接受。
- 不要在 BLE 回调里 malloc/free 大块内存。
- 不要在 BLE 回调里直接调用 I2S 播放。
- 不要在 CPU0 直接改 Live2D model 参数。
- 不要把 voice ring buffer 放内部 SRAM。
- 不要默认 BLE 可以稳定跑 `64 KB/s` stereo PCM。
- 不要把 IMU 左右滚直接映射到大幅人物窗口移动，容易扩大 dirty rect 和产生差体验。
