# esp32s3-touch-amoled-1-8

Board profile for Waveshare ESP32-S3-Touch-AMOLED-1.8.

This profile is for integrating the 1.8 inch AMOLED board into the SDK without
changing shared SDK layers. Runtime logic should stay in `common/`, `ports/`,
or examples. Board-specific pins, reset sequencing, panel selection, touch,
IMU, PMU, and asset storage policy belong here or in this board's ESP-IDF
component.

## Hardware Summary

```text
Vendor: Waveshare
Board: ESP32-S3-Touch-AMOLED-1.8
MCU: ESP32-S3R8, Xtensa 32-bit LX7 dual-core, up to 240 MHz
Memory: 512 KB SRAM, 8 MB PSRAM, 16 MB external Flash
USB: USB Type-C for power, download, and debug
Display: 1.8 inch AMOLED, 368 x 448
LCD driver: SH8601-class AMOLED over 4-line QSPI panel IO
Touch: FT3168 capacitive touch over I2C
IMU: QMI8658 6-axis IMU over I2C
RTC: PCF85063 over I2C
PMU: AXP2101 over I2C
Audio codec: ES8311 over I2C control plus I2S data
Storage: Micro SD card slot, SDMMC 1-bit preferred by Waveshare BSP
IO expander: TCA/TCAL9534-compatible 8-bit expander over I2C
Battery: 3.7 V MX1.25 lithium battery connector
```

## ESP-IDF Baseline

Use ESP-IDF `5.5.x` for the first SDK port. The related Waveshare material and
the current SDK ESP32-S3 example are already aligned around ESP-IDF 5.5.

```bash
cd openlive2dsdk
. scripts/esp-idf/export.sh
idf.py --version
```

## Pin and Bus Summary

### I2C

```text
I2C host: I2C_NUM_0
SCL: GPIO14
SDA: GPIO15
Speed: 400 kHz initial target
```

Known devices:

```text
FT3168 touch:      0x38
QMI8658 IMU:       0x6B
PCF85063 RTC:      0x51
AXP2101 PMU:       0x34
ES8311 codec:      0x18
IO expander:       0x20
```

### Display

```text
Panel: SH8601-class AMOLED
Resolution: 368 x 448
Bus: QSPI through ESP-IDF esp_lcd SPI panel IO
LCD_CS: GPIO12
LCD_PCLK: GPIO11
LCD_DATA0: GPIO4
LCD_DATA1: GPIO5
LCD_DATA2: GPIO6
LCD_DATA3: GPIO7
LCD_TE: GPIO13
LCD_RST: IO expander bit 0
Panel power enable: IO expander bit 1
```

The SH8601 driver supports 16-bit RGB565 mode through `COLMOD=0x55`. Keep the
SDK ESP32 renderer path unchanged: model textures are `RGB565 + A8`, the render
canvas is RGB565, and the board component submits RGB565 directly to the panel.

### Touch

```text
Touch controller: FT3168
I2C address: 0x38
INT: GPIO21
RST: IO expander bit 2
```

Some Waveshare BSP code also supports a CO5300/CST816 variant. This profile is
for the product-page FT3168 version first. If hardware probing finds `0x15`
instead of `0x38`, add a variant rather than overloading this profile silently.

### IMU

```text
Sensor: QMI8658
I2C address: 0x6B
Initial policy: background polling, cached state, no I2C reads in render loop
```

### Audio

```text
Codec: ES8311
I2C address: 0x18
I2S_MCLK: GPIO16
I2S_BCLK: GPIO9
I2S_LRCK: GPIO45
I2S_DOUT: GPIO8
I2S_DIN: GPIO10
AMP_EN: GPIO46
```

Audio is not part of the first Live2D board bring-up, but the pins are recorded
because this board is intended for interactive display/audio products.

### Storage

```text
SD_CMD: GPIO1
SD_CLK: GPIO2
SD_D0: GPIO3
SD_CS: IO expander bit 7
```

Initial SDK examples should embed the ATRI 512 assets in flash. SD card asset
loading can be added after the panel and touch path are stable.

## Intended SDK Variant

```text
port: esp-idf
core: purism
renderer: lvgl RGB565 software path
display: esp_lcd RGB565 panel submit through a board component
panel: SH8601-class QSPI AMOLED, 368x448
touch: FT3168 I2C
imu: QMI8658 I2C cached sampler
asset tier: ATRI_lvgl_512 for first visual validation
initial render canvas: 368x448 RGB565
```

## Component Boundary

The board-specific ESP-IDF component should live under:

```text
boards/esp32s3-touch-amoled-1-8/esp-idf/components/openlive2d_board_touch_amoled_1_8/
```

It should expose the same kind of narrow API as the current Touch LCD 2 board
component, but with AMOLED-specific names:

```text
openlive2d_board_touch_amoled_1_8_init()
openlive2d_board_touch_amoled_1_8_get_touch()
openlive2d_board_touch_amoled_1_8_get_imu()
openlive2d_board_touch_amoled_1_8_draw_rgb565()
openlive2d_board_touch_amoled_1_8_set_brightness()
openlive2d_board_lvgl_lock()
openlive2d_board_lvgl_unlock()
```

Do not place Live2D model/action logic in the board component. That belongs in
an example such as:

```text
examples/esp32s3_touch_amoled_1_8_atri/
```

## Bring-Up Order

1. Create the board component with I2C, IO expander, SH8601 panel init, and
   `draw_rgb565()` conversion/submission.
2. Build a minimal ATRI example that renders a static first frame at
   `368x448`.
3. Add a render timer around `300 ms` and log per-frame model/draw/submit time.
4. Add FT3168 cached touch and map touch to `ParamAngleX`, `ParamAngleY`,
   `ParamBodyAngleX`, `ParamEyeBallX`, and `ParamEyeBallY`.
5. Add QMI8658 cached IMU body sway.
6. Only after real-board validation, consider higher canvas sizes or full-screen
   composition.
