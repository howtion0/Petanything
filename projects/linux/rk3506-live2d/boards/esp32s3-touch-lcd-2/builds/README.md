# Builds

Build notes for Waveshare ESP32-S3-Touch-LCD-2.

## 2026-06-19 Local Handoff Check

Local-first search:

```text
Found: /home/howtion/桌面/esp/waveshare_demo.zip
Rejected for this board: package content targets an ESP-IDF-v5.3.2 / AMOLED-style demo set, not the current ESP32-S3-Touch-LCD-2 ESP-IDF examples.
Found: /home/howtion/.espressif/v5.5.4/esp-idf
Found: /home/howtion/.espressif/v5.5.4/esp-idf-nogit
Found: /home/howtion/.espressif/v6.0/esp-idf
Selected baseline: openlive2dsdk/third_party/esp-idf, copied from /home/howtion/.espressif/v5.5.4/esp-idf-nogit
```

The current Waveshare documentation requires ESP-IDF `V5.5.0` or newer. Use the SDK entry point:

```bash
. scripts/esp-idf/export.sh
idf.py --version
```

The git checkout at `/home/howtion/.espressif/v5.5.4/esp-idf` was not used for the verified builds because its `components/esp_wifi/lib` content was missing and CMake attempted to clone `esp32-wifi-lib` during configure. The `esp-idf-nogit` install has the prepopulated Wi-Fi libraries and completed the builds offline after managed components were present.

`openlive2dsdk/third_party/esp-idf` is an ignored local copy of the verified IDF source. This filesystem does not support symlinks/hardlinks, so the copy was made with dereferenced links and currently occupies about `4.1G`. The 13G `~/.espressif/tools` toolchain was not moved into the SDK.

SDK-local IDF smoke test:

```bash
cd openlive2dsdk
. scripts/esp-idf/export.sh
cd ../_downloads/waveshare/ESP32-S3-Touch-LCD-2-Demo/ESP-IDF/01_sd_card_test
idf.py fullclean set-target esp32s3 build
```

Result: success. The regenerated CMake component paths point at `openlive2dsdk/third_party/esp-idf/components/...`.

Host SDK baseline:

```bash
cd openlive2dsdk
cmake --preset linux-x86_64-lvgl_headless
cmake --build --preset linux-x86_64-lvgl_headless
```

Result: success. Built `OpenLive2DDisplayLVGL`, `OpenLive2DLinuxLVGLHeadless`, `Live2DCubismCore`, `OpenLive2DRendererLVGL`, and `openlive2d_core_probe`.

Verified Waveshare example builds:

```bash
. /home/howtion/.espressif/v5.5.4/esp-idf-nogit/export.sh
cd _downloads/waveshare/ESP32-S3-Touch-LCD-2-Demo/ESP-IDF/06_lvgl_example
idf.py set-target esp32s3
idf.py build
```

```text
06_lvgl_example: build/lvgl_example.bin, size 0x95480, app partition 0x100000, 0x6ab80 free.
```

```bash
cd _downloads/waveshare/ESP32-S3-Touch-LCD-2-Demo/ESP-IDF/02_lvgl_qmi8658
idf.py set-target esp32s3
idf.py build
```

```text
02_lvgl_qmi8658: build/lvgl_example.bin, size 0x75b30, app partition 0x100000, 0x8a4d0 free.
```

```bash
cd _downloads/waveshare/ESP32-S3-Touch-LCD-2-Demo/ESP-IDF/03_lvgl_brightness
idf.py set-target esp32s3
idf.py build
```

```text
03_lvgl_brightness: build/lvgl_example.bin, size 0x74f10, app partition 0x100000, 0x8b0f0 free.
```

```bash
cd _downloads/waveshare/ESP32-S3-Touch-LCD-2-Demo/ESP-IDF/04_lvgl_battery
idf.py set-target esp32s3
idf.py build
```

```text
04_lvgl_battery: build/lvgl_example.bin, size 0x7ba30, app partition 0x100000, 0x845d0 free.
```

```bash
cd _downloads/waveshare/ESP32-S3-Touch-LCD-2-Demo/ESP-IDF/01_sd_card_test
idf.py set-target esp32s3
idf.py build
```

```text
01_sd_card_test: build/sd_card.bin, size 0x4b7a0, app partition 0x100000, 0xb4860 free.
```

```bash
cd _downloads/waveshare/ESP32-S3-Touch-LCD-2-Demo/ESP-IDF/05_lvgl_camera
idf.py set-target esp32s3
idf.py build
```

```text
05_lvgl_camera: build/lvgl_example.bin, size 0x88000, app partition 0x100000, 0x78000 free.
```

Managed component coverage observed from the examples:

```text
02_lvgl_qmi8658 / 03_lvgl_brightness / 04_lvgl_battery / 06_lvgl_example:
  lvgl/lvgl ~8.4.0
  espressif/esp_lcd_touch_cst816s ^1.0.3
  transitive espressif/esp_lcd_touch 1.1.2

05_lvgl_camera adds:
  espressif/esp32-camera ^2.0.15

01_sd_card_test:
  no managed component manifest; uses ESP-IDF built-ins for SD/MMC, FATFS, VFS, SPI, GPIO.
```

## 2026-06-19 OpenLive2D ATRI Touch Build

SDK example:

```text
openlive2dsdk/examples/esp32s3_touch_lcd_2_atri
```

Command:

```bash
cd openlive2dsdk
. scripts/esp-idf/export.sh
cd examples/esp32s3_touch_lcd_2_atri
idf.py fullclean
rm -f sdkconfig
idf.py set-target esp32s3 build
```

Result:

```text
Build success.
IDF_PATH: openlive2dsdk/third_party/esp-idf
ESP-IDF: v5.5.4
Target: esp32s3
Binary: build/openlive2d_esp32s3_touch_lcd_2_atri.bin
App size: 0x1b27c0
Factory app partition: 0x400000
Free app partition space: 0x24d840
```

The example uses a local `partitions.csv` because the embedded ATRI MOC and texture assets exceed the default 1MB factory app partition. The accepted 1.0 profile embeds `ATRI_lvgl_512` with `RGB565 + A8` raw textures. The touch path is included in the built firmware through `esp_lcd_touch_cst816s`, LVGL pointer input, and Live2D look-parameter mapping in `main/main.c`.

The default ATRI composition is an upper-body framing profile:

```text
ATRI_VIEW_SCALE=1.55
ATRI_VIEW_CENTER_Y=0.68
ATRI_TEXTURE_EDGE=512
canvas=240x320 RGB565
texture_filter=bilinear
edge_aa=edge-smooth
CPU=240MHz
```

The embedded ATRI MOC is copied from flash into a `csmAlignofMoc`-aligned PSRAM-capable buffer before `csmHasMocConsistency()` and `csmReviveMocInPlace()`. Model memory, canvas, and scratch buffers are also allocated from PSRAM-capable heaps. This keeps the ESP-IDF memory requirements local to the example/board port instead of changing the shared SDK core.

Flash status:

```text
Flashed successfully on /dev/ttyACM0.
Detected chip: ESP32-S3 QFN56 rev v0.2.
Detected PSRAM: 8MB.
Detected flash: 16MB.
USB mode: USB-Serial/JTAG.
MAC: 80:b5:4e:d9:2a:00.
Flash command wrote bootloader, partition table, and app image with --flash_size 16MB.
Runtime monitor confirmed CST816S touch IC id 182 and ATRI model initialization.
```

Runtime status from monitor:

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
openlive2d_atri: ATRI runtime ready
openlive2d_atri: initial render complete
main_task: Returned from app_main()
```

Performance status from the accepted 1.0 build:

```text
openlive2d_atri: perf frames=150 render_avg=252054 us submit_avg=3267 us
```

The LCD submit path is already direct `esp_lcd_panel_draw_bitmap()` on an SPI bus initialized with `SPI_DMA_CH_AUTO`. The measured submit cost is about `3.27 ms/frame`, so the remaining visible speed limit is CPU software rasterization and smoothing.

`CONFIG_ESP_MAIN_TASK_STACK_SIZE=16384` is required for the current example. The earlier default main task stack reached the board and touch initialization path, then crashed during the Live2D MOC/model bring-up. The latest flashed build was monitored after switching MOC consistency checking to the aligned PSRAM copy and completed the same bring-up path without panic.

The flashed example also logs touch transitions from the app layer:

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

The board component uses `esp_lcd_touch_get_data()` for touch reads. The older `esp_lcd_touch_get_coordinates()` API is no longer used, so the deprecated touch API build warning is gone.

Build notes:

- ESP-IDF component manager rewrote the extracted example `dependencies.lock` files from the package's older lock context to IDF `5.5.4` resolution inside `_downloads`.
- Some Kconfig warnings come from the sample defaults being older than IDF `5.5.4`; the verified builds still completed.
- `06_lvgl_example` and `05_lvgl_camera` emit flash commands with `--flash_size 16MB`, matching the board hardware. `01_sd_card_test` emits `--flash_size 2MB` from its sample config, so update that before treating it as a production flash profile.

Bring-up command pattern:

```bash
cd _downloads/waveshare/ESP32-S3-Touch-LCD-2-Demo/ESP-IDF/06_lvgl_example
idf.py set-target esp32s3
idf.py build
```

If the extracted directory names differ, build the LVGL example first, then SD, then QMI8658. This order proves display/UI, storage, and I2C sensor paths separately before OpenLive2D integration.
