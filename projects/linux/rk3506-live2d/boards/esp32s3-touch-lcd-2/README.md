# esp32s3-touch-lcd-2

Board profile for Waveshare ESP32-S3-Touch-LCD-2.

Source documents checked:

- https://docs.waveshare.net/ESP32-S3-Touch-LCD-2/
- https://docs.waveshare.net/ESP32-S3-Touch-LCD-2/Resources-And-Documents/
- https://docs.waveshare.net/ESP32-S3-Touch-LCD-2/Development-Environment-Setup-ESP-IDF/

## Hardware Summary

```text
Vendor: Waveshare
Board: ESP32-S3-Touch-LCD-2
MCU: ESP32-S3R8, Xtensa 32-bit LX7 dual-core, up to 240 MHz
Wireless: 2.4 GHz Wi-Fi 802.11 b/g/n, Bluetooth 5 LE, onboard antenna
Memory: 512 KB SRAM, 384 KB ROM, 8 MB PSRAM, 16 MB external Flash
USB: USB Type-C for power, download, and debug
Display: 2.0 inch IPS LCD, 240 x 320, 262K colors
LCD driver: ST7789T3 over SPI
Touch: CST816D capacitive touch over I2C
IMU: QMI8658 6-axis IMU, 3-axis accelerometer plus 3-axis gyroscope
Storage: Micro SD card slot
Battery: 3.7 V MX1.25 lithium battery charge/discharge connector
Camera: 24-pin camera connector, compatible with OV2640 and OV5640 class modules
GPIO expansion: 22 GPIO pins broken out
```

## ESP-IDF Baseline

Waveshare's current ESP-IDF page says this board needs ESP-IDF `V5.5.0` or newer. Use the local `v5.5.4` installation before trying `v6.0`, because it is inside the documented major/minor range and avoids v6 compatibility noise while the SDK ESP-IDF port is still being shaped.

Local IDF candidates found during handoff:

```text
/home/howtion/.espressif/v5.5.4/esp-idf
/home/howtion/.espressif/v5.5.4/esp-idf-nogit
/home/howtion/.espressif/v6.0/esp-idf
/home/howtion/.esp/v5.4.3/esp-idf
/home/howtion/esp/esp-idf
```

`v5.4.3` is below the documented requirement for this board.
Use the SDK entry point for the current verified baseline:

```bash
. scripts/esp-idf/export.sh
idf.py --version
```

`third_party/esp-idf` is a local ignored copy of `/home/howtion/.espressif/v5.5.4/esp-idf-nogit`. The git checkout at `/home/howtion/.espressif/v5.5.4/esp-idf` was incomplete locally and attempted to fetch missing Wi-Fi libraries during configure.

## Waveshare ESP-IDF Example Coverage

The documentation lists these ESP-IDF examples:

```text
01_sd_card_test      SD card read/write test
02_lvgl_qmi8658     LVGL display of QMI8658 IMU data
03_lvgl_brightness  LVGL screen brightness control
04_lvgl_battery     LVGL battery voltage / ADC display
05_lvgl_camera      LVGL camera image display, OV5640 on the 24-pin connector
06_lvgl_example     LVGL demo widgets/examples with touch operation
```

SDK component impact:

```text
Display output: common/display/esp_lcd plus ESP-IDF esp_lcd panel IO
UI/render target: lib/vendor/lvgl/lvgl and common/display/lvgl
Live2D software renderer: common/renderers/lvgl
Touch input: drivers/touch, CST816D over I2C
Backlight: drivers/backlight, PWM/LEDC board binding
Storage/assets: drivers/storage, SD over SPI/SDSPI for examples and future assets
IMU: drivers sensor binding for QMI8658, I2C
Battery: board ADC channel binding
Camera: esp_camera-compatible board binding for OV2640/OV5640
```

Keep the ESP-IDF port board-neutral. Pin numbers, panel reset sequence, touch interrupt/reset, SD CS, backlight PWM, ADC channel, and camera pins belong in this board profile or an `esp_lcd` board variant.

## Local File Check

The local `/home/howtion/桌面/esp/waveshare_demo.zip` was inspected first. It is not the matching package for this board documentation: its ESP-IDF directory is `ESP-IDF-v5.3.2` and it contains examples such as `AXP2101`, `PCF85063`, `I2SCodec`, and AMOLED-oriented firmware. Do not use it as the hardware source for this profile.

The matching Waveshare package name from the current documentation is:

```text
ESP32-S3-Touch-LCD-2-Demo.zip
```

Download target used only after the local search did not find a matching copy:

```text
_downloads/waveshare/ESP32-S3-Touch-LCD-2-Demo.zip
```

## Intended SDK Variant

```text
port: esp-idf
core: purism
renderer: lvgl
display: esp_lcd + lvgl
panel: ST7789T3 SPI, 240x320 RGB565
touch: CST816D I2C
storage: Micro SD via SDSPI
default asset tier: 512 texture edge for the accepted 1.0 hardware build
```

The first hardware bring-up validated plain LVGL display/touch before enabling the Live2D renderer. The accepted 1.0 Live2D path uses the distilled `ATRI_lvgl_512` package because `ATRI_lvgl_256` and low-resolution canvas scaling were visibly blurry on the real screen.

## OpenLive2D ATRI Touch Example

The SDK now contains an ESP-IDF example at:

```text
examples/esp32s3_touch_lcd_2_atri
```

This example keeps board bring-up code in `boards/esp32s3-touch-lcd-2/esp-idf/components/openlive2d_board_touch_lcd_2`, OpenLive2D ESP-IDF components in `ports/esp-idf/components`, and the application-specific ATRI wiring in the example directory.

Touch is not a placeholder: the board component registers the CST816D as an LVGL pointer input device and also exposes the latest touch state through `openlive2d_board_touch_lcd_2_get_touch()`. The ATRI example maps touch position into Live2D look parameters:

```text
ParamAngleX
ParamAngleY
ParamBodyAngleX
ParamEyeBallX
ParamEyeBallY
```

The board component now also initializes the QMI8658 over the same I2C bus and
keeps a cached IMU state available through
`openlive2d_board_touch_lcd_2_get_imu()`. Touch and IMU I2C accesses share a
mutex. The ATRI example uses the cached IMU state for body sway without doing
I2C reads inside the render loop.

Build command:

```bash
cd openlive2dsdk
. scripts/esp-idf/export.sh
cd examples/esp32s3_touch_lcd_2_atri
idf.py set-target esp32s3 build
```

## Verified Build Baseline

Host SDK:

```text
openlive2dsdk preset linux-x86_64-lvgl_headless: build success
```

Waveshare ESP-IDF examples under `_downloads/waveshare/ESP32-S3-Touch-LCD-2-Demo/ESP-IDF`:

```text
06_lvgl_example: build/lvgl_example.bin, 0x95480 bytes, 0x6ab80 bytes free in app partition
01_sd_card_test: build/sd_card.bin, 0x4b7a0 bytes, 0xb4860 bytes free in app partition
02_lvgl_qmi8658: build/lvgl_example.bin, 0x75b30 bytes, 0x8a4d0 bytes free in app partition
03_lvgl_brightness: build/lvgl_example.bin, 0x74f10 bytes, 0x8b0f0 bytes free in app partition
04_lvgl_battery: build/lvgl_example.bin, 0x7ba30 bytes, 0x845d0 bytes free in app partition
05_lvgl_camera: build/lvgl_example.bin, 0x88000 bytes, 0x78000 bytes free in app partition
```

Managed ESP-IDF components proven by these examples:

```text
lvgl/lvgl ~8.4.0
espressif/esp_lcd_touch_cst816s ^1.0.3
espressif/esp_lcd_touch 1.1.2
espressif/esp32-camera ^2.0.15 for camera example
```

SDK ATRI example:

```text
examples/esp32s3_touch_lcd_2_atri:
  build success with SDK-local ESP-IDF v5.5.4
  flashed on /dev/ttyACM0
  app binary size 0x1d91a0
  custom factory app partition 0x400000, 0x226e60 free
  asset profile: ATRI_lvgl_512, RGB565+A8
  canvas: 240x320 RGB565
  quality: bilinear texture filter, static RGB565 room background, no edge-smooth
  CPU: 240 MHz
  upper-body framing: ATRI_VIEW_SCALE=1.55, ATRI_VIEW_CENTER_Y=0.68
  initial Live2D render verified in monitor logs
  CST816S touch verified with press/release coordinates in monitor logs
  QMI8658 IMU body sway verified with imu_samples in monitor logs
  performance: total_avg about 210.4ms/frame, submit_avg about 3.30ms/frame
```
