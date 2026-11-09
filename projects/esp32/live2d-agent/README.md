# Live2D ESP32 Agent

Version: `1.4.2-v2`

Standalone ESP-IDF product project for the Waveshare ESP32-S3-Touch-AMOLED-1.8 V2 Live2D ATRI agent.

This repository is split out from `openlive2dsdk` 3.0 work. It keeps only the ESP32 product build environment needed for this board: the application, board drivers, Live2D core component, LVGL software renderer, resources, and ESP-IDF build configuration.

Current handoff notes are in [docs/HANDOFF.zh.md](docs/HANDOFF.zh.md).

## Hardware

- Board: Waveshare ESP32-S3-Touch-AMOLED-1.8 V2
- MCU: ESP32-S3, 240 MHz
- PSRAM: 8 MB, 80 MHz
- Flash: 16 MB
- Display: CO5300 QSPI AMOLED, physical `368x448`
- Logical display: landscape `448x368`
- Touch: CST816 over I2C
- IMU: QMI8658 over I2C

Waveshare changed shipments after 2026-05-30: V1 hardware used SH8601 + FT3168, while V2 hardware uses CO5300 + CST816. The current firmware target and GitHub release naming use the V2 suffix. V1 notes are kept in the board documentation for reference.

Wireless runtime: BLE audio and WiFi/MQTT gateway are both built into the V2 firmware. The remote gateway keeps one audio owner at a time; BLE connection pauses WiFi reconnect attempts, and WiFi reconnect resumes after BLE disconnect. WiFi/MQTT startup is deferred until after the first render path is live, and sender-side ACK/status backpressure controls the DATA flow.

## Current Rendering Profile

```text
model: ATRI_lvgl_512
texture: RGB565+A8
internal render canvas: 224x184 RGB565
display canvas: 448x368 RGB565, nearest 2x scale-up
background: room/window RGB565, cover/crop full screen
view: upper body
IMU: horizontal character placement with clamped boundaries
touch: face/eye/body follow and tap actions
task split: CPU0 peripherals/LCD submit/LVGL task, CPU1 Live2D model/action/software render
```

## Build And Flash

```bash
. scripts/esp-idf/export.sh
idf.py -B build_nogit set-target esp32s3
idf.py -B build_nogit build
idf.py -B build_nogit -p /dev/ttyACM0 flash monitor
```

The helper script uses `OPENLIVE2D_IDF_PATH` when set and otherwise falls back to the local ESP-IDF 5.5.4 install at `/home/howtion/.espressif/v5.5.4/esp-idf-nogit`. Use the separate `build_nogit/` directory when the default `build/` cache was previously configured with a different ESP-IDF path.

The project tracks `sdkconfig` and `sdkconfig.defaults` for this product version. Generated directories such as `build/`, `build_nogit/`, and `managed_components/` are intentionally ignored.

## Repository Layout

```text
main/                         Product application and embedded ATRI assets.
components/
  openlive2d_core/            ESP-IDF wrapper for PurismCore-compatible core.
  openlive2d_renderer_lvgl/   ESP-IDF wrapper for the LVGL RGB565 renderer.
  openlive2d_board_touch_amoled_1_8/
                               Board driver glue for display, touch, IMU, LVGL task.
  audio_tone/                  Minimal ES8311/I2S flash PCM playback smoke test.
  es8311/                      ES8311 codec driver for the board audio path.
  esp_lcd_sh8601/             Legacy V1 SH8601 panel component retained for reference.
common/
  core/                       Minimal Live2D-compatible core source.
  renderers/lvgl/             RGB565+A8 software renderer.
scripts/esp-idf/              ESP-IDF environment helper.
docs/                         Board and porting notes copied from the SDK handoff.
```

## Runtime Stats From 0.0

Recent hardware sample:

```text
CPU1 render estimate: 94%
CPU0 LCD submit estimate: 56%
render total average: about 197.7ms/frame
model average: about 23.5ms
draw average: about 160.3ms
scale/swap average: about 13.8ms
LCD submit average: about 117.7ms
SRAM free/min/largest: 244816 / 227596 / 184320 bytes
PSRAM free/min/largest: 6746644 / 6746644 / 6684672 bytes
render task stack high-water mark: 14964 words
LCD task stack high-water mark: 2756 words
```

The CPU percentages are lightweight estimates from task active time and frame interval, not FreeRTOS scheduler runtime statistics.

## Audio Smoke Test

Current audio bring-up embeds four converted ATRI voice clips in flash as `16 kHz`, `16-bit`, stereo raw PCM and plays them from CPU0 through ES8311/I2S. It deliberately avoids MP3 decode and large ring buffers so the first test measures the codec/I2S path without adding much SRAM or PSRAM pressure.

Source WAV files were converted from `48 kHz` mono PCM with:

```bash
ffmpeg -y -i ATR_b102_015.wav -ac 2 -ar 16000 -f s16le main/assets/atri_voice_015_16k_s16le_stereo.raw
ffmpeg -y -i ATR_b102_016.wav -ac 2 -ar 16000 -f s16le main/assets/atri_voice_016_16k_s16le_stereo.raw
ffmpeg -y -i ATR_b102_017.wav -ac 2 -ar 16000 -f s16le main/assets/atri_voice_017_16k_s16le_stereo.raw
ffmpeg -y -i ATR_b102_018.wav -ac 2 -ar 16000 -f s16le main/assets/atri_voice_018_16k_s16le_stereo.raw
```

Verified on hardware after flashing `build_nogit`:

```text
ES8311/I2S init: OK
flash PCM playback: four voice clips, 384K / 256K / 256K / 256K raw asset sizes
render during playback: continues normally
SRAM free/min/largest during test: about 233120 / 222280 / 180224 bytes
PSRAM free/min/largest during test: about 6746104 / 6745912 / 6684672 bytes
CPU1 render estimate: 94%
CPU0 LCD submit estimate: 56%
```

## Remote BLE Audio Protocol 1.0

ESP32 固件当前支持 Live2D-ATRI BLE 音频流。电脑端可以用 `live2dagenttools` 把 MP3 通过 ffmpeg 实时解码为 PCM，再通过 BLE 写入 ESP32。

完整链路：

```text
PC ffmpeg streaming producer
  -> PC sender consumes ffmpeg stdout
  -> watermark ACK 或 PC-side PI 控制 BLE 发送速度
  -> BLE DATA write
  -> ESP32 NimBLE GATT receives on CPU0
  -> remote_wireless parses START/DATA/END/CANCEL
  -> remote_dispatch writes PCM into remote audio ring
  -> ESP32 status notify returns ACK/credit
  -> audio task consumes ring on CPU0
  -> mono s16le expands to stereo s16le
  -> i2s_channel_write()
  -> I2S DMA
  -> ES8311
  -> speaker
```

GATT：

```text
device name: Live2D-ATRI
service:     01104c21-e36a-2f97-454c-5a8a2f8f369e
command:     02104c21-e36a-2f97-454c-5a8a2f8f369e
audio write: 03104c21-e36a-2f97-454c-5a8a2f8f369e
status ACK:  04104c21-e36a-2f97-454c-5a8a2f8f369e
```

音频格式：

```text
16 kHz
mono
s16le PCM
BLE DATA payload: 180 bytes
remote audio ring: 128 KiB
playback low watermark: 64 KiB
ES8311 volume: 65
PCM software gain: 1/1
```

状态 ACK 包：

```text
byte 0       : 0x10
byte 1..4    : free_le_u32
byte 5..8    : fill_le_u32
byte 9..12   : received_le_u32
byte 13..16  : read_le_u32
byte 17..20  : high_water_le_u32
byte 21      : active
byte 22      : finished
```

PC 端可以使用两种控制策略：

```text
watermark:
  effective_free = free - (sent - received)
  effective_free 足够时发送，否则等待

pi:
  保留 watermark 硬保护
  额外用 target_fill - fill 的 PI 控制器调 send_budget_per_tick
```

`03.mp3` 完整测试结果：

```text
watermark: 8387334 bytes / 46597 packets / 260.46 s
pi:        8387334 bytes / 46597 packets / 260.69 s
```

PI 版本吞吐基本不变，但把平均 ring fill 从约 121 KiB 降到约 99 KiB，降低了缓存延迟和高水位压力。
